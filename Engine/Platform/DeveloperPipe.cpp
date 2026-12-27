// =====================================================================================================================
//  RetroModern Engine
// ---------------------------------------------------------------------------------------------------------------------
//  Author:      Marcel Ratajewski
//  Date:        2026-12-20
//  File:        Engine/Platform/DeveloperPipe.cpp
//  Description: Serves bounded local requests without blocking the frame thread.
// =====================================================================================================================

#include "Engine/Platform/DeveloperPipe.h"

#if defined(RM_ENABLE_ASSERTS)
#include "Engine/Core/Log.h"

#include <windows.h>

#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <exception>
#include <format>
#include <mutex>
#include <thread>
#include <utility>

namespace rm
{
namespace
{
using Handle = std::unique_ptr<void, decltype(&CloseHandle)>;
using Clock = std::chrono::steady_clock;
constexpr uint32_t kMaxBytes = 1024 * 1024;
constexpr auto kTimeout = std::chrono::seconds(5);

HANDLE createLocalPipe(const char* name)
{
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token))
    {
        return nullptr;
    }
    const Handle closeToken(token, CloseHandle);
    alignas(TOKEN_USER) std::array<unsigned char, sizeof(TOKEN_USER) + SECURITY_MAX_SID_SIZE> user{};
    DWORD size = 0;
    if (!GetTokenInformation(token, TokenUser, user.data(), static_cast<DWORD>(user.size()), &size))
    {
        return nullptr;
    }
    auto* sid = reinterpret_cast<TOKEN_USER*>(user.data())->User.Sid;
    alignas(DWORD) std::array<unsigned char, sizeof(ACL) + sizeof(ACCESS_ALLOWED_ACE) + SECURITY_MAX_SID_SIZE> acl{};
    auto* list = reinterpret_cast<ACL*>(acl.data());
    SECURITY_DESCRIPTOR descriptor{};
    if (!InitializeAcl(list, static_cast<DWORD>(acl.size()), ACL_REVISION) ||
        !AddAccessAllowedAce(list, ACL_REVISION, GENERIC_READ | GENERIC_WRITE, sid) ||
        !InitializeSecurityDescriptor(&descriptor, SECURITY_DESCRIPTOR_REVISION) ||
        !SetSecurityDescriptorDacl(&descriptor, TRUE, list, FALSE))
    {
        return nullptr;
    }
    SECURITY_ATTRIBUTES security{sizeof(SECURITY_ATTRIBUTES), &descriptor, FALSE};
    HANDLE pipe = CreateNamedPipeA(name, PIPE_ACCESS_DUPLEX | FILE_FLAG_FIRST_PIPE_INSTANCE | FILE_FLAG_OVERLAPPED,
                                   PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT | PIPE_REJECT_REMOTE_CLIENTS, 1,
                                   65536, 65536, 500, &security);
    return pipe == INVALID_HANDLE_VALUE ? nullptr : pipe;
}

// Keep OVERLAPPED, event and buffers alive through completion, including on cancellation.
bool complete(HANDLE pipe, OVERLAPPED& operation, HANDLE stop, DWORD timeout, DWORD& bytes)
{
    const HANDLE signals[] = {stop, operation.hEvent};
    if (WaitForMultipleObjects(2, signals, FALSE, timeout) != WAIT_OBJECT_0 + 1)
    {
        CancelIoEx(pipe, &operation);
        GetOverlappedResult(pipe, &operation, &bytes, TRUE);
        return false;
    }
    return GetOverlappedResult(pipe, &operation, &bytes, FALSE) != FALSE;
}

struct Channel
{
    HANDLE pipe;
    HANDLE stop;
    HANDLE event;
    Clock::time_point deadline{};

    bool connect() const
    {
        OVERLAPPED operation{};
        operation.hEvent = event;
        ResetEvent(event);
        if (ConnectNamedPipe(pipe, &operation))
        {
            return true;
        }
        const DWORD error = GetLastError();
        DWORD unused = 0;
        return error == ERROR_PIPE_CONNECTED ||
               (error == ERROR_IO_PENDING && complete(pipe, operation, stop, INFINITE, unused));
    }

    bool transfer(void* buffer, DWORD length, bool writing) const
    {
        auto* cursor = static_cast<char*>(buffer);
        while (length)
        {
            const auto remaining = std::chrono::ceil<std::chrono::milliseconds>(deadline - Clock::now()).count();
            if (remaining <= 0)
            {
                return false;
            }
            OVERLAPPED operation{};
            operation.hEvent = event;
            ResetEvent(event);
            DWORD count = 0;
            const BOOL done = writing ? WriteFile(pipe, cursor, length, &count, &operation)
                                      : ReadFile(pipe, cursor, length, &count, &operation);
            if (!done && (GetLastError() != ERROR_IO_PENDING ||
                          !complete(pipe, operation, stop, static_cast<DWORD>(remaining), count)))
            {
                return false;
            }
            if (!count)
            {
                return false;
            }
            cursor += count;
            length -= count;
        }
        return true;
    }
};
} // namespace

struct DeveloperPipe::State
{
    struct Request
    {
        std::string input;
        std::string output;
        Clock::time_point deadline;
        std::atomic<bool> done{false};
    };

    std::string path = std::format(R"(\\.\pipe\RetroModern.Live.v1.{})", GetCurrentProcessId());
    Handle pipe{createLocalPipe(path.c_str()), CloseHandle};
    Handle stop{CreateEventW(nullptr, TRUE, FALSE, nullptr), CloseHandle};
    Handle event{CreateEventW(nullptr, TRUE, FALSE, nullptr), CloseHandle};
    std::mutex mutex;
    std::shared_ptr<Request> pending;
    std::jthread worker;

    void serve(const Channel& channel)
    {
        uint32_t size = 0;
        if (!channel.transfer(&size, sizeof(size), false) || size == 0 || size > kMaxBytes)
        {
            return;
        }
        auto request = std::make_shared<Request>();
        request->input.resize(size);
        request->deadline = channel.deadline;
        if (!channel.transfer(request->input.data(), size, false))
        {
            return;
        }
        {
            const std::lock_guard lock(mutex);
            pending = request;
        }
        while (!request->done.load())
        {
            if (Clock::now() >= channel.deadline || WaitForSingleObject(stop.get(), 1) != WAIT_TIMEOUT ||
                !PeekNamedPipe(pipe.get(), nullptr, 0, nullptr, nullptr, nullptr))
            {
                const std::lock_guard lock(mutex);
                pending.reset();
                return;
            }
        }
        auto& output = request->output;
        if (output.empty() || output.size() > kMaxBytes)
        {
            return;
        }
        size = static_cast<uint32_t>(output.size());
        if (channel.transfer(&size, sizeof(size), true) && channel.transfer(output.data(), size, true))
        {
            // Disconnect discards unread bytes. Wait for client close, bounded by the same deadline.
            char ignored = 0;
            channel.transfer(&ignored, 1, false);
        }
    }

    void run()
    {
        Channel channel{pipe.get(), stop.get(), event.get()};
        while (WaitForSingleObject(stop.get(), 0) == WAIT_TIMEOUT)
        {
            if (channel.connect())
            {
                channel.deadline = Clock::now() + kTimeout;
                serve(channel);
            }
            DisconnectNamedPipe(pipe.get());
        }
    }
};

DeveloperPipe::DeveloperPipe()
    : m_state(std::make_unique<State>())
{
    if (!m_state->pipe || !m_state->stop || !m_state->event)
    {
        RM_LOG_ERROR("Live", "Failed to create a protected development pipe {}", m_state->path);
        m_state->path.clear();
        return;
    }
    m_state->worker = std::jthread([state = m_state.get()] { state->run(); });
    RM_LOG_INFO("Live", "Local developer pipe {}", m_state->path);
}

DeveloperPipe::~DeveloperPipe()
{
    if (m_state->stop)
    {
        SetEvent(m_state->stop.get());
    }
    if (m_state->worker.joinable())
    {
        m_state->worker.join();
    }
}

std::string_view DeveloperPipe::name() const
{
    return m_state->path;
}

void DeveloperPipe::poll(const std::function<std::string(std::string_view)>& dispatch)
{
    std::shared_ptr<State::Request> request;
    {
        const std::unique_lock lock(m_state->mutex, std::try_to_lock);
        if (!lock || !m_state->pending)
        {
            return;
        }
        request = std::move(m_state->pending);
    }
    if (Clock::now() < request->deadline)
    {
        try
        {
            request->output = dispatch(request->input);
        }
        catch (const std::exception& error)
        {
            RM_LOG_ERROR("Live", "Request failed: {}", error.what());
        }
    }
    request->done.store(true);
}
} // namespace rm
#endif
