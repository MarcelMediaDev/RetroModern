# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Tests/PaydayReview.py
#  Description: Exercise four presenter-led Payday rounds in a temporary, deterministic copy of the Dev studio.
# ======================================================================================================================

"""Run with python -B from an x64 VS developer prompt after building windows-dev.
Pass --project path/to/CrazyWheel.rmproject to review staged assets before integration.
"""

import argparse
from math import atan2, degrees, dist
from pathlib import Path
import subprocess
import tempfile

from ScreenReview import GAME, PREVIEW, ROOT, build
from StudioReview import EPILOGUE, PROLOGUE, check_layout, fixture


# Only the temporary copy receives these draws. Keep the real pointer input,
# wheel motion, cabinet, boost calculation and accounting throughout.
DRAWS = (
    ("Reels.draw(self.session and self.session.savedPocket)", "self.book.round % 2 == 1 and 19 or 40, 0"),
    ("math.random(Reels.symbols), math.random(Reels.multipliers)", "1, 2"),
    ("self.bonus = Payday.new()", "self.bonus = Payday.new(2, false, self.pocket == 19 and 1 or 2)"),
)

# Share StudioReview's hidden renderer, project startup, error sink and authored
# GUID checks. Only the input, camera captures and measurements differ here.
RUNNER = PROLOGUE + r"""
    const auto coin = world.liveScene()->findByGuid(*rm::Guid::parse("fc49791379655ce6a6a3acc3739bd24e"));
    const auto base = world.liveScene()->findByGuid(*rm::Guid::parse("2540c1f06219522ca5fb24f94a03c050"));
    const auto grip = world.liveScene()->findByGuid(*rm::Guid::parse("5716f3722d1e50d7b5bd41e9efe99970"));
    const auto footL = world.liveScene()->findByGuid(*rm::Guid::parse("8e9a962b5f41592a87231b31a8e34a2f"));
    const auto footR = world.liveScene()->findByGuid(*rm::Guid::parse("945ee95733ee597ebb219077bc2d0bb5"));
    const auto prompt = world.liveScene()->findByGuid(*rm::Guid::parse("6959e4c9aaa5532091902e1ffb5e8d5e"));
    const auto receipt = world.liveScene()->findByGuid(*rm::Guid::parse("ef790762c54358a7a2a07a4fd2f72e6b"));
    if (!coin.isValid() || !base.isValid() || !grip.isValid() || !footL.isValid() || !footR.isValid()
        || !prompt.isValid() || !receipt.isValid())
        return 6;
    rm::InputState input;
    uint64_t previousBytes = 0;
    std::ofstream trace(folder / "payday.txt");
    std::ofstream walking(folder / "walk.txt");
    for (int round = 1; round <= 4; ++round)
    {
        const std::string face = round % 2 ? "Red" : "Blue";
        // At 30 Hz the host presses the remote at 6.65 s, between frames
        // 199 and 200. Run 18 frames into the next slip to capture her return.
        constexpr int launch = 200;
        for (int tick = round == 1 ? 1 : 19; tick <= 1175; ++tick)
        {
            // The overhead begins on the last frame of the full 12 s countdown.
            const int age = tick - (360 + 132 + 300 - 1);
            input.beginFrame();
            // The old shortcuts and both former button targets must leave the
            // countdown and host's timing alone. Round two is the control.
            input.setKey(rm::Key::Space, round == 1 && (tick == 31 || age == 185));
            const bool button = round >= 3 && age == 185;
            const bool down = tick == 19 || button;
            input.setMouseButton(rm::MouseButton::Left, down);
            const glm::vec2 flip = round == 3 ? glm::vec2{640, 606} : glm::vec2{402, 453};
            const glm::vec2 pos = button ? flip : down ? glm::vec2{730, 486} : glm::vec2{980, 420};
            const auto cursor = rm::scriptPointerAt(world.renderSettings(), 1280, 720, pos, down);
            world.fixedUpdate(1.f / 60.f);
            world.fixedUpdate(1.f / 60.f);
            if (!cursor || world.update(1.f / 30.f, input, cursor))
                return 7;
            rm::FrameView frame{.width = 1280, .height = 720, .output = rm::FrameOutput::Texture};
            world.render(frame, renderer, input, 1.f, 1.f);
            renderer.render(frame);
            if (errors || !frame.hasDocumentSurface)
                return 8;
            const auto capture = [&](const char* shot)
            {
                if (round > 2)
                    return true;
                const auto image = renderer.capture("output/0");
                return image && rm::saveCapture(folder / ("LivePayday" + face + shot + ".png"), *image);
            };
            const int flight = age - launch;
            // The host owns the remote. Only the brief settled receipt
            // belongs over this shot, even when the old targets are clicked.
            if (prompt.isActive() || (flight == 60 && !receipt.isActive()) || (age == 330 && receipt.isActive()))
                return 11;
            if ((tick == 175 && !capture("Master")) || (tick == 489 && !capture("Grip")) ||
                (tick == 499 && !capture("Windup")) || (tick == 510 && !capture("Pull")) ||
                (tick == 513 && !capture("Release")) ||
                (age == 0 && !capture("Stop")) || (age == 44 && !capture("Pass")) ||
                (age == 65 && !capture("Approach")) || (age == 106 && !capture("Pickup")) ||
                (age == 117 && !capture("Shuffle")) || (age == 131 && !capture("FirstLock")) ||
                (age == 155 && !capture("BothLocked")) || (age == 171 && !capture("Ready")) ||
                (age == 196 && !capture("Remote")) || (age == launch && !capture("Press")) ||
                (flight == 12 && !capture("Flight")) ||
                (flight == 26 && !capture("Bounce")) || (flight == 44 && !capture("Reveal")) ||
                (flight == 60 && !capture("Receipt")) || (age == 272 && !capture("Dock")) ||
                (age == 319 && !capture("Return")) || (tick == 1175 && !capture("Reopened")))
                return 9;
            // Warm both receipt lengths before checking repeated visits. UiPass
            // grows its quad buffer on first use of the longer three-digit win.
            if (tick == 1175)
            {
                const auto& stats = renderer.stats();
                const uint64_t bytes = stats.textureBytes + stats.bufferBytes;
                if (round > 2 && bytes > previousBytes)
                {
                    RM_LOG_ERROR("Review", "Payday grew from {} to {} bytes", previousBytes, bytes);
                    return 10;
                }
                previousBytes = bytes;
            }
            const auto& token = coin.getComponent<rm::TransformComponent>();
            const auto& wheel = rotor.getComponent<rm::TransformComponent>().rotation;
            const auto& left = symbols.getComponent<rm::TransformComponent>().rotation;
            const auto& right = multiplier.getComponent<rm::TransformComponent>().rotation;
            const auto sun = token.rotation * glm::vec3{0.f, 1.f, 0.f};
            const auto centre = base.worldMatrix()[3];
            const auto hand = grip.worldMatrix() * glm::vec4{0.f, -.103f, 0.f, 1.f};
            walking << centre.x << ' ' << centre.y << ' ' << centre.z << ' ' << footL.worldMatrix()[3].y << ' '
                    << footR.worldMatrix()[3].y << ' ' << grip.isActive() << ' ' << hand.y << '\n';
            trace << token.position.y << ' ' << frame.camera.position.x << ' '
                  << wheel.z << ' ' << wheel.w << ' ' << left.x << ' ' << left.w << ' ' << right.x << ' ' << right.w
                  << ' ' << sun.y << ' ' << balance.getComponent<rm::UiTextComponent>().text << ' '
                  << stake.getComponent<rm::UiTextComponent>().text;
            if (flight == 60)
                trace << ' ' << returned.getComponent<rm::UiTextComponent>().text << ' '
                      << net.getComponent<rm::UiTextComponent>().text;
            trace << '\n';
        }
    }
""" + EPILOGUE


def verify(folder, strips):
    rows = (folder / "payday.txt").read_text().splitlines()
    walk = (folder / "walk.txt").read_text().splitlines()
    # Stop at 791, pay at 7.90 seconds (+237), reopen 4.30 seconds later (+129).
    # The 2.8-second receipt clears before the presenter reaches the wheel.
    stop_tick, launch = 791, 200
    period = stop_tick + 237 + 129
    if len(rows) != 4*period+18 or len(walk) != len(rows):
        raise RuntimeError("Incomplete Payday run")
    credits = 1000
    for index in range(4):
        offset = index*period
        face, sector, award = ("Blue",40,30) if index%2 else ("Red",19,3)
        frames = {tick - stop_tick: line.replace(",", "").split()
                  for tick, line in enumerate(rows[offset:offset+period+18], 1)}
        stop = frames[0]
        path = {tick-stop_tick: list(map(float,line.split()))
                for tick,line in enumerate(walk[offset:offset+period+18], 1)}
        # Measure the grip inside the actual parent chain, including the wrist and torso.
        lift = [path[t][6] for t in range(-300,-279) if path[t][5]]
        if (len(lift) < 20 or abs(lift[0]-1.611) > .004 or not .027 < max(lift)-lift[0] < .036
                or lift[0]-lift[-1] < .39 or path[-278][5]):
            raise RuntimeError(f"{face} expected a high catch, wind-up and downward throw, got {lift}")
        # Both shoes must lift in each direction. Continuous hip travel includes the
        # transition to the new slip so a last-frame snap back fails as well.
        jump = max(dist(path[t-1][:3],path[t][:3]) for t in range(1,385))
        if jump>.09 or path[108][0]>-2.8 or path[280][0]>-2.8 or dist(path[0][:3],path[366][:3])>.01:
            raise RuntimeError(f"{face} missed a mark or jumped {jump:.3f} m in a frame")
        for first,last in ((27,105),(282,366)):
            for foot in (3,4):
                heights = [path[t][foot] for t in range(first,last)]
                if max(heights)-min(heights)<.04 or min(heights)<.10:
                    raise RuntimeError(f"{face} missing step or floor penetration from {first} on foot {foot}")

        def visible(column, name):
            strip = strips[name]
            angle = degrees(2 * atan2(float(stop[column]), float(stop[column+1])))
            return round(angle * len(strip) / 360) % len(strip)

        pocket = visible(2, "pockets")
        symbol = strips["symbols"][visible(4, "symbols")]
        boost = strips["multipliers"][visible(6, "multipliers")]
        if (pocket+1, strips["pockets"][pocket], symbol, boost) != (sector, "Payday", "Payday", 3):
            raise RuntimeError(f"{face} wheel or overhead mismatch: {stop}")
        if any(abs(float(frames[t][1])+2.975) > .01 for t in (28, 65, 106, 155, 196, launch+12, launch+60, 319)):
            raise RuntimeError(f"{face} missed the automatic cabinet camera")
        moving = [t for t in range(28, launch+41) if float(frames[t][0]) > .98]
        apex = max(float(frames[t][0]) for t in moving) if moving else 0
        if not (1.73 < apex < 1.76 and moving[0] == launch and moving[-1] < 237):
            raise RuntimeError(f"{face} unexpected flight at {moving}, peak {apex} m")
        if float(frames[launch+39][8]) * (1 if face == "Red" else -1) < .99:
            raise RuntimeError(f"{face} coin landed on the opposite face")
        reserved = credits - 5
        paid = 5 * (1 + boost*award)
        credits = reserved + paid
        for age, expected in ((-432, [reserved, 5]), (236, [reserved, 5]),
                              (237, [credits, 5]), (launch+60, [credits, 5, paid, paid-5]),
                              (384, [credits, 0])):
            if list(map(int, frames[age][9:])) != expected:
                raise RuntimeError(f"{face} at {age}: expected {expected}, found {frames[age][9:]}")
        print(f"{face} sector {sector}, {boost}x boost, coin peak {apex:.3f} m, returned {paid}, balance {credits}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--project", type=Path, default=GAME / "CrazyWheel.rmproject")
    source = parser.parse_args().project.resolve(strict=True)
    strips = check_layout(source)
    PREVIEW.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="Payday-", dir=PREVIEW) as tmp:
        folder = Path(tmp)
        project = fixture(source, folder / "Game", DRAWS)
        exe = build(folder, RUNNER)
        result = subprocess.run([exe, project.relative_to(ROOT), folder], cwd=ROOT, timeout=180,
                                creationflags=subprocess.CREATE_NO_WINDOW, capture_output=True, text=True)
        if result.returncode:
            print(result.stdout, result.stderr)
            result.check_returncode()
        for shot in folder.glob("LivePayday*.png"):
            shot.replace(PREVIEW / shot.name)
        verify(folder, strips)


if __name__ == "__main__":
    main()
