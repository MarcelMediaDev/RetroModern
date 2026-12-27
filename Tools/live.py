# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-20
#  File:        Tools/live.py
#  Description: CLI and MCP stdio adapter for the RetroModern Developer Bridge.
# ======================================================================================================================

"""Inspect a RetroModern development host from the CLI or an MCP stdio client."""

import argparse
import base64
import ctypes
from ctypes import wintypes
import json
import msvcrt
import os
import queue
import re
import struct
import sys
import threading
import time
import uuid


ROOT = "\\\\.\\pipe\\"
PREFIX = "RetroModern.Live.v1."
LIMIT = 1048576
KERNEL = ctypes.WinDLL("kernel32", use_last_error=True)
OPEN = KERNEL.CreateFileW
OPEN.argtypes = [wintypes.LPCWSTR, wintypes.DWORD, wintypes.DWORD, ctypes.c_void_p,
                 wintypes.DWORD, wintypes.DWORD, wintypes.HANDLE]
OPEN.restype = wintypes.HANDLE
SERVER_PID = KERNEL.GetNamedPipeServerProcessId
SERVER_PID.argtypes = [wintypes.HANDLE, ctypes.POINTER(wintypes.DWORD)]
SERVER_PID.restype = wintypes.BOOL
KERNEL.CloseHandle.argtypes = [wintypes.HANDLE]
KERNEL.OpenProcess.argtypes = [wintypes.DWORD, wintypes.BOOL, wintypes.DWORD]
KERNEL.OpenProcess.restype = wintypes.HANDLE
KERNEL.QueryFullProcessImageNameW.argtypes = [
    wintypes.HANDLE, wintypes.DWORD, wintypes.LPWSTR, ctypes.POINTER(wintypes.DWORD)]
KERNEL.GetFinalPathNameByHandleW.argtypes = [
    wintypes.HANDLE, wintypes.LPWSTR, wintypes.DWORD, wintypes.DWORD]


def capture_image(pid, path):
    process = KERNEL.OpenProcess(0x1000, False, pid)  # PROCESS_QUERY_LIMITED_INFORMATION
    if not process:
        raise ctypes.WinError(ctypes.get_last_error())
    try:
        buffer = ctypes.create_unicode_buffer(32768)
        size = wintypes.DWORD(len(buffer))
        if not KERNEL.QueryFullProcessImageNameW(process, 0, buffer, ctypes.byref(size)):
            raise ctypes.WinError(ctypes.get_last_error())
        filename = os.path.basename(path)
        if not re.fullmatch(r"[0-9a-fA-F]{32}\.png", filename):
            raise ValueError("Unexpected capture filename")
        expected = os.path.join(os.path.dirname(buffer.value), "Logs", "Captures", filename)
        if os.path.normcase(path) != os.path.normcase(expected):
            raise ValueError("Unexpected capture directory")
        with open(expected, "rb") as stream:
            handle = msvcrt.get_osfhandle(stream.fileno())
            length = KERNEL.GetFinalPathNameByHandleW(handle, buffer, len(buffer), 0)
            if not 0 < length < len(buffer) or os.path.normcase(buffer.value) != os.path.normcase("\\\\?\\" + expected):
                raise ValueError("Redirected capture path")
            image = stream.read(16777217)
        if len(image) > 16777216 or not image.startswith(b"\x89PNG\r\n\x1a\n"):
            raise ValueError("Expected a PNG no larger than 16 MiB")
        return dict(type="image", mimeType="image/png", data=base64.b64encode(image).decode("ascii"))
    finally:
        KERNEL.CloseHandle(process)


def discover():
    pattern = re.compile(re.escape(PREFIX) + r"([1-9][0-9]{0,9})")
    return sorted(int(match[1]) for name in os.listdir(ROOT) if (match := pattern.fullmatch(name)))


def connect(pid):
    deadline = time.monotonic() + 1
    while True:
        # Limit impersonation to identification. Never send a command to another PID.
        handle = OPEN(ROOT + PREFIX + str(pid), 0xC0000000, 0, None, 3, 0x110000, None)
        if handle != ctypes.c_void_p(-1).value:
            break
        error = ctypes.get_last_error()
        if error != 231 or time.monotonic() >= deadline:
            raise ctypes.WinError(error)
        time.sleep(0.02)
    try:
        actual = wintypes.DWORD()
        if not SERVER_PID(handle, ctypes.byref(actual)) or actual.value != pid:
            raise PermissionError("Unexpected pipe server PID")
        fd = msvcrt.open_osfhandle(handle, os.O_RDWR | os.O_BINARY)
    except Exception:
        KERNEL.CloseHandle(handle)
        raise
    return os.fdopen(fd, "r+b", buffering=0)


def receive(pipe, length):
    data = bytearray()
    while len(data) < length:
        part = pipe.read(length - len(data))
        if not part:
            raise EOFError("Host disconnected mid-response")
        data.extend(part)
    return data


def exchange(pid, method, params):
    request = dict(version=1, id=uuid.uuid4().hex, method="engine." + method, params=params)
    data = json.dumps(request, allow_nan=False).encode()
    if len(data) > 65536:
        raise ValueError("Request exceeds 64 KiB")
    with connect(pid) as pipe:
        packet = struct.pack("<I", len(data)) + data
        if pipe.write(packet) != len(packet):
            raise OSError("Incomplete write")
        length, = struct.unpack("<I", receive(pipe, 4))
        if not 0 < length <= LIMIT:
            raise ValueError("Response size out of bounds")
        reply = json.loads(receive(pipe, length))
    if not isinstance(reply, dict) or reply.get("id") != request["id"] or reply.get("version") != 1:
        raise ValueError("Mismatched bridge version or request identifier")
    if "error" in reply:
        error = reply["error"]
        raise RuntimeError(f"{error['code']}: {error['message']}")
    if not isinstance(reply.get("result"), dict):
        raise ValueError("Expected a result object")
    return reply["result"]


# A hung or incompatible server must not stall the MCP process or spawn unbounded threads.
SLOTS = threading.BoundedSemaphore(2)


def call(pid, method, params):
    if not SLOTS.acquire(blocking=False):
        raise TimeoutError("Previous connections still pending")
    responses = queue.Queue(maxsize=1)

    def send():
        try:
            responses.put(exchange(pid, method, params))
        except Exception as exc:
            responses.put(exc)
        finally:
            SLOTS.release()

    threading.Thread(target=send, daemon=True).start()
    try:
        response = responses.get(timeout=7)
    except queue.Empty:
        raise TimeoutError("No response. Inspect state before retrying writes.") from None
    if isinstance(response, Exception):
        raise response
    return response


PID = dict(type="integer", minimum=1, maximum=4294967295, description="Host process ID from discover")
WORLD = dict(type="string", enum=["host", "guest"])
GUID = dict(type="string", minLength=1)
TEXT = dict(type="string")
NUMBER = dict(type="number")
BOOL = dict(type="boolean")
PAGE = dict(world=WORLD, offset=dict(type="integer", minimum=0, maximum=4294967295))
OBJECT = dict(world=WORLD, guid=GUID)
STATUS = dict(host=TEXT, protocol=PID, frame=NUMBER, paused=BOOL, automatic=BOOL, project=BOOL)
ARRAY = dict(type="array")
CHECKS = dict(checks=ARRAY)
TOOLS = {}


def tool(name, description, out, inputs=None, required=()):
    properties = {} if name == "discover" else dict(pid=PID, **(inputs or {}))
    TOOLS[name] = dict(name=name, description=description,
                       inputSchema=dict(type="object", properties=properties,
                                        required=list(required), additionalProperties=False),
                       outputSchema=dict(type="object", properties=out))


tool("discover", "List local development pipe PIDs. Use get_status to confirm the selected host.",
     dict(instances=dict(type="array", items=PID)))
tool("get_status", "Check connection, project, frame and pause state.", STATUS)
tool("get_version", "Read host name and bridge protocol version.", STATUS)
tool("get_capabilities", "List methods supported by this host.", dict(methods=ARRAY))
tool("get_logs", "Read recent host log entries.", dict(entries=ARRAY))
tool("get_errors", "Read recent errors logged by the host.", dict(entries=ARRAY))
tool("get_profiler", "Inspect the current CPU, GPU and draw statistics.", dict(cpuMs=NUMBER, gpuMs=NUMBER))
tool("list_worlds", "List active host and guest worlds.", dict(worlds=ARRAY))
tool("list_scenes", "Read active scene names by world.", dict(worlds=ARRAY))
tool("list_entities", "Page through active scene objects.", dict(entities=ARRAY), PAGE)
tool("list_scripts", "Page through objects with script components.", dict(entities=ARRAY), PAGE)
tool("inspect_entity", "Read registered components of one entity.", dict(components=dict(type="object")),
     OBJECT, ["guid"])
tool("inspect_component", "Read a named component's properties.", dict(properties={}),
     dict(**OBJECT, component=TEXT), ["guid", "component"])
tool("get_component_property", "Read one property by its registered name.", dict(value={}),
     dict(**OBJECT, component=TEXT, property=TEXT), ["guid", "component", "property"])
tool("inspect_resource", "Read the asset catalogue record for a GUID.", dict(path=TEXT), OBJECT, ["guid"])
tool("get_reload_history", "Read completed checks with IDs, counts and timings.", CHECKS)
for scope in ("all_changed", "shader", "script", "module", "ui", "asset", "configuration"):
    tool("reload_" + scope, f"Request a {scope} check. Project checks cover all changed project resources. "
         "Inspect failed counts and errors.", CHECKS)
tool("set_reload_mode", "Enable or disable automatic checking.", dict(automatic=BOOL),
     dict(automatic=BOOL), ["automatic"])
for action in ("pause", "resume", "step_frame"):
    tool(action, f"Change simulation state using {action}.", dict(paused=BOOL, nextUpdate=NUMBER))
tool("list_render_targets", "List available capture targets.", dict(targets=ARRAY))
tool("list_cameras", "List scene camera GUIDs, names and primary flags in the selected world.",
     dict(cameras=ARRAY), PAGE)
tool("capture_screenshot", "Capture a retained target, or use target camera with a camera GUID and "
     "optional world for a new scene-only render. Returns PNG path and metadata.",
     dict(path=TEXT, width=NUMBER, height=NUMBER, target=TEXT, frame=NUMBER, timestamp=NUMBER, world=TEXT,
          camera=GUID), dict(target=TEXT, camera=GUID, world=WORLD))
tool("simulate_input", "Send temporary input. Buttons use a control and x=1 or 0. Movement uses x,y. "
     "Axis requires control and x. Use reset to release. Paused input advances an update.",
     dict(frame=NUMBER, update=NUMBER),
     dict(kind=dict(type="string", enum=["key", "mouse", "gamepad", "move", "delta", "wheel", "axis", "reset"]),
          control=TEXT, x=NUMBER, y=NUMBER), ["kind"])


def run(name, arguments, default_pid, images=None):
    if name not in TOOLS or not isinstance(arguments, dict):
        raise ValueError("Unknown tool or invalid arguments")
    schema = TOOLS[name]["inputSchema"]
    params = arguments.copy()
    if not set(schema["required"]) <= params.keys():
        raise ValueError(f"Required parameters: {schema['required']}")
    for key, value in params.items():
        rule = schema["properties"].get(key)
        if not rule:
            raise ValueError(f"Unexpected parameter: {key}")
        types = {"integer": (int,), "number": (int, float), "string": (str,), "boolean": (bool,)}
        if (type(value) not in types[rule["type"]] or ("enum" in rule and value not in rule["enum"])
                or ("minimum" in rule and not rule["minimum"] <= value <= rule["maximum"])
                or ("minLength" in rule and not value)):
            raise ValueError(f"Invalid {key}")
    if name == "discover":
        return dict(instances=discover())
    pid = params.pop("pid", default_pid)
    if pid is None:
        hosts = discover()
        if len(hosts) != 1:
            raise ValueError(f"Select a PID explicitly. Available hosts: {hosts}")
        pid = hosts[0]
    if type(pid) is not int or not 1 <= pid <= 4294967295:
        raise ValueError("Invalid PID")
    result = call(pid, name, params)
    if name == "capture_screenshot" and images is not None:
        images.append(capture_image(pid, result["path"]))
    return result


def handle(message, pid):
    reply = dict(jsonrpc="2.0", id=message.get("id"))
    method = message.get("method")
    params = message.get("params", {})
    if message.get("jsonrpc") != "2.0" or not isinstance(method, str):
        return dict(reply, error=dict(code=-32600, message="Invalid Request"))
    if "id" not in message:
        return None
    if not isinstance(params, dict):
        return dict(reply, error=dict(code=-32602, message="Expected an object"))
    if method == "initialize":
        result = dict(protocolVersion="2025-06-18", capabilities=dict(tools=dict(listChanged=False)),
                      serverInfo=dict(name="RetroModern", version="1.0.0"))
    elif method == "ping":
        result = {}
    elif method == "tools/list":
        result = dict(tools=list(TOOLS.values()))
    elif method == "tools/call":
        try:
            images = []
            output = run(params.get("name"), params.get("arguments", {}), pid, images)
            result = dict(structuredContent=output, content=[dict(type="text", text=json.dumps(output)), *images])
        except Exception as exc:
            result = dict(isError=True, content=[dict(type="text", text=str(exc))])
    else:
        return dict(reply, error=dict(code=-32601, message="Method not found"))
    return dict(reply, result=result)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--pid", type=int, help="Target PID from discover")
    parser.add_argument("method", choices=["mcp", *TOOLS])
    parser.add_argument("arguments", nargs="?", default="{}", help="JSON object or - for stdin")
    args = parser.parse_args()
    if args.method == "mcp":
        for line in sys.stdin.buffer:
            try:
                message = json.loads(line)
                response = handle(message if isinstance(message, dict) else {}, args.pid)
            except (ValueError, RecursionError):
                response = dict(jsonrpc="2.0", id=None, error=dict(code=-32700, message="Parse error"))
            if response:
                print(json.dumps(response), flush=True)
    else:
        try:
            params = json.loads(sys.stdin.buffer.read() if args.arguments == "-" else args.arguments)
            print(json.dumps(run(args.method, params, args.pid)))
        except Exception as exc:
            parser.exit(1, json.dumps(dict(error=str(exc))) + "\n")


if __name__ == "__main__":
    main()
