# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Tests/StudioReview.py
#  Description: Check ticket reservations, reel stops, wheel handoff, studio cameras and receipts in a hidden Dev world.
# ======================================================================================================================

"""Run with python -B from an x64 VS developer prompt after building windows-dev.
Pass --project path/to/CrazyWheel.rmproject to review a staged copy under Build.
Each run shortens the betting windows and fixes draws only in a disposable copy.
"""

import argparse
import ast
from math import atan2, degrees, dist, remainder
from pathlib import Path
import re
import shutil
from statistics import median
import subprocess
import tempfile

from ScreenReview import GAME, PREVIEW, ROOT, SCREENS, build


def fixture(source, destination, draws):
    # Keep the real input, wheel motion, camera director and ledger. Give each
    # native review its own project so the live show's script never changes.
    destination.mkdir()
    project = destination / source.name
    shutil.copy2(source, project)
    for name in ("Assets", "Interfaces", "Scripts", "Scenes"):
        shutil.copytree(source.parent / name, destination / name)
    show = destination / "Scripts/Lua/Show.lua"
    lua = show.read_text(encoding="utf-8-sig")
    for draw, fixed in draws:
        if lua.count(draw) != 1:
            raise RuntimeError(f"Expected one fixture anchor in Show.lua: {draw}")
        lua = lua.replace(draw, fixed)
    show.write_text(lua, encoding="utf8")
    return project


# Match 5 at 3x with both groups staked. Then land on 1 while the overhead
# shows 10 at 5x, checking that the second ticket receives its base prize only.
STUDIO_DRAWS = (
    # At 30 Hz the first countdown expires at tick 38. After the first receipt
    # shorten round two at tick 631, leaving 90 frames until the tick 720 cut.
    ("Table.new(self)", "Table.new(self)\n    self.left=1.26"),
    ("if Table.input(self,dt) then",
     "if self.book.round==2 and self.clock>=21.02 and self.left>3 then self.left=2.99 end\n"
     "    if Table.input(self,dt) then"),
    ("Reels.draw(self.session and self.session.savedPocket)", "self.book.round == 1 and 22 or 2, 0.5"),
    ("math.random(Reels.symbols), math.random(Reels.multipliers)",
     "self.book.round == 1 and 4 or 2, self.book.round == 1 and 2 or 3"),
)


def check_layout(project):
    # Read only the literal strip descriptions. Importing the artwork would
    # start a Blender build and would require bpy in the Dev prompt.
    strips = {}
    for script, file, tables in (
        ("Reels.lua", "wheel.py", {"stops": "pockets"}),
        ("Reels.lua", "drum_export.py", {"OUTCOMES": "symbols", "MULTIPLIERS": "multipliers"}),
        ("BlastOff.lua", "blast_stage.py", {"PRIZES": "awards"}),
    ):
        lua = (project.parent / "Scripts/Lua" / script).read_text(encoding="utf-8-sig")
        source = GAME / "Art" / file
        tree = ast.parse(source.read_text(encoding="utf-8-sig"), filename=str(source))
        literals = {target.id: ast.literal_eval(node.value)
                    for node in tree.body if isinstance(node, ast.Assign)
                    for target in node.targets if isinstance(target, ast.Name) and target.id in tables}
        for field, name in tables.items():
            matches = re.findall(rf"^\s*local\s+{name}\s*=\s*\{{([^{{}}]+)\}}", lua, re.MULTILINE)
            if len(matches) != 1 or field not in literals:
                raise RuntimeError(f"Expected one literal {script} {name} and {file} {field}")
            if ast.literal_eval("(" + matches[0] + ")") != literals[field]:
                raise RuntimeError(f"{script} {name} differs from {file} {field}")
            strips[name] = literals[field]
    print("Both wheels and both reel strips match the artwork.")
    return strips


PROLOGUE = r"""
#include "Engine/Application/ProjectWorld.h"
#include "Engine/Assets/HeightmapIO.h"
#include "Engine/Audio/AudioWorld.h"
#include "Engine/Core/Log.h"
#include "Engine/Input/InputState.h"
#include "Engine/Platform/Platform.h"
#include "Engine/Platform/Window.h"
#include "Engine/Renderer/Renderer.h"
#include "Engine/Scene/GameObject.h"
#include "Engine/Scene/UiComponents.h"
#include "Engine/Scripting/ScriptWorld.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <filesystem>
#include <fstream>
#include <string>

int main(int argc, char** argv)
{
    if (argc != 3)
        return 1;
    std::atomic_uint errors{0};
    rm::Log::setConsoleOutputEnabled(true);
    const auto sink = rm::Log::addSink(
        [&](const rm::LogMessage& msg)
        {
            if (msg.level >= rm::LogLevel::Error || (msg.level == rm::LogLevel::Warn && (msg.category == "Screen" || msg.category == "UI")))
                ++errors;
        });
    auto platform = rm::Platform::initialize();
    if (!platform)
        return 2;
    auto window =
        rm::Window::create(rm::WindowDesc{.title = "Studio review", .width = 64, .height = 64, .hidden = true});
    if (!window)
        return 3;
    auto device = rm::Renderer::create(
        rm::RendererDesc{.loadProc = &rm::Window::getGLProcAddress, .shaderDirectory = "Engine/Renderer/Shaders"});
    if (!device)
        return 4;
    auto& renderer = **device;
    rm::ProjectWorld world;
    if (auto result = world.start(argv[1], renderer, rm::AudioOutput::None); !result)
    {
        RM_LOG_ERROR("Review", "{}", result.error().message);
        return 5;
    }
    const auto rotor = world.liveScene()->findByGuid(*rm::Guid::parse("3c4f328c2cde5c348a8019a2ef76f133"));
    const auto blade = world.liveScene()->findByGuid(*rm::Guid::parse("7e6353c3298f5c0782e20349245e0da2"));
    const auto symbols = world.liveScene()->findByGuid(*rm::Guid::parse("86009e6a02bf581db9efbbf1592d0a7a"));
    const auto multiplier = world.liveScene()->findByGuid(*rm::Guid::parse("ae02d8202ed753bebfd4e39d07b1eacc"));
    if (!rotor.isValid() || !blade.isValid() || !symbols.isValid() || !multiplier.isValid())
        return 6;
    const auto balance = world.liveScene()->findByGuid(*rm::Guid::parse("ffd050ae06015f49bd10e81944242194"));
    const auto stake = world.liveScene()->findByGuid(*rm::Guid::parse("fd3f142e55a453268bcd08348b2a0cbb"));
    const auto returned = world.liveScene()->findByGuid(*rm::Guid::parse("6b9c49dd6d165b7683ec50703ba6ef08"));
    const auto net = world.liveScene()->findByGuid(*rm::Guid::parse("d0f533cbf37f58eda347e5cd922b2b3c"));
    for (const auto& label : {balance, stake, returned, net})
        if (!label.isValid() || !label.hasComponent<rm::UiTextComponent>())
        {
            RM_LOG_ERROR("Review", "Missing ticket or receipt label");
            return 6;
        }
    const std::filesystem::path folder(argv[2]);
"""

EPILOGUE = r"""
    world.stop();
    rm::Log::removeSink(sink);
    return errors ? 12 : 0;
}
"""

RUNNER = PROLOGUE + r"""
    const auto guide = world.liveScene()->findByGuid(*rm::Guid::parse("1808e087195c5918abf05310818f4c93"));
    if (!guide.isValid())
        return 6;
    std::ofstream trace(folder / "trace.txt");
    std::ofstream credits(folder / "credits.txt");
    trace << renderer.info().device << '\n';
    rm::InputState input;
    constexpr std::array<const char*, 10> shots{"Auto",  "Wheel", "PinkSlip", "Payday", "Reels",
                                                "Vault", "Door",  "Screen",   "Wide",   "Plan"};
    std::array<rm::CapturedFrame, 3> pages;
    glm::quat previous = rotor.getComponent<rm::TransformComponent>().rotation;
    int held = 0;
    for (int tick = 1; tick <= 1350; ++tick)
    {
        input.beginFrame();
        // Let each countdown expire naturally. Inspect all nine lenses after the first result,
        // then cut to Payday during the next pre-spin and cycle C while the wheel moves.
        const int cut = tick >= 660 && tick <= 714 && tick % 6 == 0 ? ((tick - 660) / 6 + 1) % 10 : -1;
        // Visit the orbital station in both rounds. Its first use allocates
        // extra render storage. A second visit must reuse that storage.
        const int key = tick == 25 ? 7 : tick == 31 ? 0 : tick == 744 ? 3 : tick == 759 ? 0 : cut;
        for (int i = 0; i <= 9; ++i)
            input.setKey(static_cast<rm::Key>(int(rm::Key::Num0) + i), i == key);
        input.setKey(rm::Key::V, tick == 315 || tick == 365);
        // Use the host's window-to-scene conversion and release each click on the next frame.
        // Cover all four bonuses, then all four numbers. Round two uses a one-credit chip on 1.
        const bool down = tick == 3 || tick == 11 || tick == 17 || tick == 23 || tick == 120 || tick == 260 ||
                          tick == 715 || tick == 717;
        input.setMouseButton(rm::MouseButton::Left, down);
        const glm::vec2 pos = tick == 3 || tick == 11 ? glm::vec2{1244, 35} : tick == 715 || tick == 716 ? glm::vec2{587, 669}
                             : tick == 717 || tick == 718 ? glm::vec2{367, 485}
                             : tick == 23 || tick == 24 ? glm::vec2{468, 533}
                             : down || tick == 18 ? glm::vec2{812, 533} : glm::vec2{980, 420};
        const auto cursor = rm::scriptPointerAt(world.renderSettings(), 1280, 720, pos, down);
        input.setKey(rm::Key::C, tick == 890 || tick == 941 || tick == 997);
        world.fixedUpdate(1.f / 60.f);
        world.fixedUpdate(1.f / 60.f);
        if (!cursor || world.update(1.f / 30.f, input, cursor))
            return 7;
        rm::FrameView frame{.width = 1280, .height = 720, .output = rm::FrameOutput::Texture};
        world.render(frame, renderer, input, 1.f, 1.f);
        renderer.render(frame);
        if (guide.isActive() != (tick >= 3 && tick < 11))
        {
            RM_LOG_ERROR("Review", "Pay table did not follow the toolbar at tick {}", tick);
            return 12;
        }
        if (errors || !frame.hasDocumentSurface)
        {
            RM_LOG_ERROR("Review", "No live screen or an engine error at tick {}", tick);
            return 8;
        }
        // A changing document texture alone could still be missing from its physical mesh.
        for (uint32_t slot = 0; slot < pages.size(); ++slot)
        {
            const auto material = renderer.documents().material(slot);
            if (!material.isValid() || std::ranges::count(frame.draws, material, &rm::DrawItem::material) != 1)
            {
                RM_LOG_ERROR("Review", "Expected one cabinet for document {} at tick {}", slot, tick);
                return 9;
            }
            if (tick != 15 && tick != 45 && tick != 705)
                continue;
            auto page = renderer.capture("document/" + std::to_string(slot));
            if (!page || page->pixels == pages[slot].pixels)
            {
                RM_LOG_ERROR("Review", "Document {} missing or frozen at tick {}", slot, tick);
                return 10;
            }
            pages[slot] = std::move(*page);
        }
        const auto capture = [&](const char* name)
        {
            const auto image = renderer.capture("output/0");
            return image && rm::saveCapture(folder / ("Live" + std::string(name) + ".png"), *image);
        };
        if ((cut >= 0 && !capture(shots[cut])) || (tick == 15 && !capture("Opening")) ||
            (tick == 8 && !capture("Rules")) || (tick == 35 && !capture("Bets")) || (tick == 719 && !capture("NextBets")) ||
            (tick == 39 && !capture("ReelStart")) || (tick == 177 && !capture("Windup")) ||
            (tick == 90 && !capture("ReelMotion")) || (tick == 106 && !capture("FirstLatch")) ||
            (tick == 117 && !capture("FirstStop")) || (tick == 133 && !capture("SecondLatch")) ||
            (tick == 135 && !capture("SecondStop")) || (tick == 137 && !capture("ReelHold")) ||
            (tick == 139 && !capture("Handoff")) || (tick == 165 && !capture("Grip")) ||
            (tick == 186 && !capture("Pull")) || (tick == 190 && !capture("Release")) ||
            (tick == 270 && !capture("Master")) || (tick == 340 && !capture("Floor")) ||
            (tick == 455 && !capture("Close")) || (tick == 659 && !capture("Rest")) ||
            (tick == 750 && !capture("Cutaway")) || (tick == 780 && !capture("Resume")) ||
            (tick == 819 && !capture("NextHold")) || (tick == 988 && !capture("Manual")))
            return 11;
        const auto& camera = frame.camera;
        const auto position = camera.position;
        const auto forward = camera.forward();
        const auto rotation = rotor.getComponent<rm::TransformComponent>().rotation;
        held = rotation == previous ? held + 1 : 0;
        previous = rotation;
        if (held == 56 &&
            ((tick > 465 && tick < 650 && !capture("FirstResult")) || (tick > 1150 && !capture("SecondResult"))))
            return 11;
        if (tick == 35 || tick == 719)
            credits << "Slip " << balance.getComponent<rm::UiTextComponent>().text << ' '
                    << stake.getComponent<rm::UiTextComponent>().text << '\n';
        if (held == 72 && ((tick > 465 && tick < 650) || tick > 1150))
        {
            if (!capture(tick < 650 ? "Receipt" : "NextReceipt"))
                return 11;
            credits << "Receipt " << balance.getComponent<rm::UiTextComponent>().text << ' '
                    << returned.getComponent<rm::UiTextComponent>().text << ' '
                    << net.getComponent<rm::UiTextComponent>().text << '\n';
        }
        const auto pointer = blade.getComponent<rm::TransformComponent>().rotation;
        const auto left = symbols.getComponent<rm::TransformComponent>().rotation;
        const auto right = multiplier.getComponent<rm::TransformComponent>().rotation;
        const auto& stats = renderer.stats();
        trace << position.x << ' ' << position.y << ' ' << position.z << ' ' << forward.x << ' ' << forward.y << ' '
              << forward.z << ' ' << camera.verticalFov << ' ' << rotation.z << ' ' << rotation.w << ' ' << pointer.z
              << ' ' << stats.drawCalls << ' ' << stats.triangles << ' ' << stats.textureBytes + stats.bufferBytes
              << ' ' << stats.cpuMilliseconds << ' ' << stats.gpuMilliseconds << ' ' << left.x << ' ' << left.w << ' '
              << right.x << ' ' << right.w << '\n';
    }
    for (const auto& page : pages)
        trace << page.width << ' ' << page.height << '\n';
""" + EPILOGUE


def verify(folder, strips):
    lines = (folder / "trace.txt").read_text().splitlines()
    if sorted(tuple(map(int, line.split())) for line in lines[-3:]) != sorted(SCREENS.values()):
        raise RuntimeError("Unexpected virtual screen sizes")
    frames = {tick: list(map(float, row.split())) for tick, row in enumerate(lines[1:-3], 1)}
    if len(frames) != 1350:
        raise RuntimeError("Incomplete run")
    credits = (folder / "credits.txt").read_text(encoding="utf8").splitlines()
    if len(credits) != 4:
        raise RuntimeError(f"Expected two slips and two receipts, found {credits}")

    def lens(tick):
        return frames[tick][:7]

    def moving(start, end):
        return sum(frames[t][7:9] != frames[t - 1][7:9] for t in range(start, end + 1))

    def check_round(start, end, balance, stakes, payouts):
        # At 30 Hz the left reel latches at 2.28s, the right at 3.18s. Allow the
        # spring return to finish before measuring pitch and the stationary hold.
        def check_drum(column, step, first, stop):
            def angle(t):
                row = frames[t]
                return degrees(2 * atan2(row[column], row[column + 1]))

            changes = [t for t in range(start, end + 1)
                       if abs(remainder(angle(t) - angle(t - 1), 360)) > .001]
            if not changes or changes[0] < start + first - 1 or changes[0] > start + first + 4:
                raise RuntimeError(f"Unexpected start for the {step} degree drum in round at {start}")
            if changes[-1] > start + stop + 1 or changes[-1] < start + stop - 10:
                raise RuntimeError(f"Unexpected stop for the {step} degree drum at tick {changes[-1]}")
            if abs(remainder(angle(end), step)) > .01:
                raise RuntimeError(f"Reel did not stop on a whole {step} degree mark")
            return changes

        left = check_drum(15, 45, 5, 75)
        right = check_drum(17, 36, 8, 102)
        if len(left) < 48 or len(right) < 67 or right[-1] - left[-1] < 17:
            raise RuntimeError("Expected continuous reel movement and two independent latches")
        # The director cuts back to the presenter's reach 3.35 s into the
        # 4.4 s reel phase. The wheel remains still until she has the peg.
        wheel = start + 132
        if dist(lens(start+99), lens(678)) > .001 or any(
                dist(lens(t), lens(15)) > .001 for t in range(start+100, wheel+1)):
            raise RuntimeError(f"Missing the reach before the wheel pull at tick {wheel}")
        if moving(start, wheel - 2) or moving(wheel - 1, wheel + 3) < 2:
            raise RuntimeError(f"Expected reel-to-wheel handoff at tick {wheel}")
        if moving(wheel + 5, wheel + 270) < 260 or moving(wheel + 365, end):
            raise RuntimeError("Expected a 10–12 second wheel spin and clean stop")
        # A positive world-Z rotation carries the left peg down. Unwrap the
        # actual rotor so the second round can start from any resting sector.
        def rotor(t):
            return degrees(2 * atan2(*frames[t][7:9]))

        turns = [remainder(rotor(t) - rotor(t-1), 360) for t in range(wheel-1, end+1)]
        lift = min(remainder(rotor(t) - rotor(wheel-2), 360) for t in range(wheel, wheel+11))
        release = remainder(rotor(wheel+20) - rotor(wheel-2), 360)
        if not (-1.7 < lift < -1.5 and 20 < release < 36 and 719.99 < sum(turns) < 1080):
            raise RuntimeError(f"Expected a short lift then a downward throw, got {lift}, {release}, {sum(turns)} degrees")
        blade = [frames[t][9] for t in range(wheel, end+1)]
        if min(blade) >= -.15 or max(blade) > 0 or blade[-1]:
            raise RuntimeError("Pointer must swing left with passing pegs and settle upright")
        # Derive the winning pair from the three visible rotations and the art,
        # independently of the game controller and the broadcast camera.
        def visible(name, column):
            strip = strips[name]
            angle = degrees(2 * atan2(*frames[end][column:column + 2]))
            return strip[round(angle * len(strip) / 360) % len(strip)]

        result = visible("pockets", 7)
        symbol = visible("symbols", 15)
        multiplier = visible("multipliers", 17)
        expected_stop = (5, 5, 3) if start == 38 else (1, 10, 5)
        if (result, symbol, multiplier) != expected_stop:
            raise RuntimeError(f"Expected {expected_stop} at {start}, saw {(result, symbol, multiplier)}")
        stopped = max(t for t in range(wheel, end + 1) if frames[t][7:9] != frames[t - 1][7:9])
        # The same static close shot covers the last 3.65 s and the first
        # 1.65 s of the result for hits and misses. No second overhead replay.
        if any(dist(lens(t), lens(988)) > .001 for t in range(stopped-106, stopped+48)):
            raise RuntimeError(f"Pointer close-up did not hold around stop at {stopped}")
        if any(dist(lens(t), lens(15)) > .001 for t in (wheel+12, stopped-113, stopped+53, stopped+72)):
            raise RuntimeError(f"Expected wheel master before and after close-up at {stopped}")
        # Recompute from visible symbols, without using the game's ledger or requested wheel target.
        stake = sum(stakes.values())
        factor = multiplier if symbol == result else 1
        returned = stakes[result] * (1 + payouts[result] * factor) if result in stakes else 0
        available = balance - stake
        expected = [f"Slip {available:,} {stake:,}",
                    f"Receipt {available + returned:,} {returned:,} {returned-stake:+,d}"]
        actual = credits[:2] if start == 38 else credits[2:]
        if actual != expected:
            raise RuntimeError(f"Unexpected credits for {result} at {factor}x. Expected {expected}, found {actual}")
        print(f"Round at {start}, reels stopped at {left[-1]} / {right[-1]}, "
              f"wheel due {wheel}, {symbol} at {multiplier}x, landed on {result}, factor {factor}x, {actual}")
        return available + returned

    if moving(2, 37) or any(frames[t][15:19] != frames[1][15:19] for t in range(2, 38)):
        raise RuntimeError("Expected a stationary opening")
    both_groups = {ticket: 5 for ticket in (1, 2, 5, 10, "Payday", "Pink Slip", "The Vault", "Blast Off")}
    balance = check_round(38, 719, 1000, both_groups, {5: 5})
    check_round(720, 1350, balance, {1: 1}, {1: 1})
    if dist(lens(15), lens(659)) > .01 or dist(lens(15), lens(1350)) > .01:
        raise RuntimeError("Automatic camera did not return to the opening view")
    cuts = {tuple(lens(t)) for t in range(660, 714, 6)}
    if dist(lens(26), lens(696)) > .001 or dist(lens(32), lens(15)) > .001:
        raise RuntimeError("Did not visit and leave the same orbital camera on both rounds")
    if len(cuts) != 9 or dist(lens(714), lens(15)) > .01:
        raise RuntimeError("Expected nine distinct studio shots and Num0 to return to auto")
    if any(dist(lens(t), lens(678)) > .001 for t in range(39, 138)):
        raise RuntimeError("Expected a stationary overhead shot through the reel hold")
    if dist(lens(750), lens(672)) > .01 or dist(lens(780), lens(98)) > .01:
        raise RuntimeError("Payday override must return to the ongoing pre-spin")
    if dist(lens(934), lens(660)) > .001 or dist(lens(934), lens(988)) < .5:
        raise RuntimeError("C must switch between the wide and close lenses")
    if dist(lens(340), lens(320)) > .001 or dist(lens(340), lens(375)) < 1 or dist(lens(375), lens(15)) > .001:
        raise RuntimeError("V must hold the floor view and return to the wheel master")
    if frames[1350][12] > frames[659][12]:
        growth = [(t, int(frames[t][12] - frames[t-1][12])) for t in range(660,1351)
                  if frames[t][12] != frames[t-1][12]]
        raise RuntimeError(f"Renderer memory grew across the second spin, bytes by frame {growth[:20]}")
    print(lines[0], "1280x720", len(frames), "frames. Two spins, all cameras and three live screens verified.")
    print("Peak draw calls, triangles and allocated bytes",
          *(int(max(f[i] for f in frames.values())) for i in (10, 11, 12)))
    print("Median renderer CPU and GPU milliseconds",
          *(round(median(f[i] for f in frames.values()), 3) for i in (13, 14)))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--project", type=Path, default=GAME / "CrazyWheel.rmproject")
    source = parser.parse_args().project.resolve(strict=True)
    strips = check_layout(source)
    PREVIEW.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="Studio-", dir=PREVIEW) as tmp:
        folder = Path(tmp)
        project = fixture(source, folder / "Game", STUDIO_DRAWS)
        exe = build(folder, RUNNER)
        result = subprocess.run([exe, project.relative_to(ROOT), folder], cwd=ROOT, timeout=120,
                                creationflags=subprocess.CREATE_NO_WINDOW,
                                capture_output=True, text=True)
        if result.returncode:
            print(result.stdout, result.stderr)
            result.check_returncode()
        for shot in folder.glob("Live*.png"):
            shot.replace(PREVIEW / shot.name)
        verify(folder, strips)
