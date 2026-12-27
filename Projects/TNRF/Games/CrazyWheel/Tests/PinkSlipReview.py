# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Tests/PinkSlipReview.py
#  Description: Check the Pink Slip ascent, release and return in a hidden Dev world.
# ======================================================================================================================

"""Exercise the extreme and centre chutes in the actual rendered studio."""

import argparse
from math import cos, dist, radians, sin
from pathlib import Path
import subprocess
import tempfile

from ScreenReview import GAME, PREVIEW, ROOT, build
from StudioReview import EPILOGUE, PROLOGUE, fixture

# Each draw and shortened betting window is confined to a temporary test project.
DRAWS = (
    ("Table.new(self)", "math.randomseed(365)\n    Table.new(self)"),
    ("Reels.draw(self.session and self.session.savedPocket)", "10, 0"),
    ("math.random(Reels.symbols), math.random(Reels.multipliers)", "5, 2"),
    ("if Table.input(self,dt) then", "if self.left>2 then self.left=1.26 end\n    if Table.input(self,dt) then"),
    ("self.bonus = PinkSlip.start()", "self.bonus = PinkSlip.start(({7,1,13})[self.book.round])"),
)

RUNNER = PROLOGUE + r"""
    const auto jacket = world.liveScene()->findByGuid(*rm::Guid::parse("cc25e45df6105f2da53422dbe9b0bdac"));
    const auto right = world.liveScene()->findByGuid(*rm::Guid::parse("945ee95733ee597ebb219077bc2d0bb5"));
    const auto left = world.liveScene()->findByGuid(*rm::Guid::parse("8e9a962b5f41592a87231b31a8e34a2f"));
    const auto prize = world.liveScene()->findByGuid(*rm::Guid::parse("b912274444895dcaaa44674fa1e33574"));
    const auto title = world.liveScene()->findByGuid(*rm::Guid::parse("cbf2c00063465fbf964ca323f023f026"));
    const auto receipt = world.liveScene()->findByGuid(*rm::Guid::parse("ef790762c54358a7a2a07a4fd2f72e6b"));
    const auto prompt = world.liveScene()->findByGuid(*rm::Guid::parse("6959e4c9aaa5532091902e1ffb5e8d5e"));
    const auto ball = world.liveScene()->findByGuid(*rm::Guid::parse("9d13581af08d5671827dfd868baaa7d1"));
    const auto sign = world.liveScene()->findByGuid(*rm::Guid::parse("f5c2c7d268705207aa43dc98ed4e23d6"));
    if (!jacket.isValid() || !right.isValid() || !left.isValid() || !prize.isValid() ||
        !prompt.isValid() || !ball.isValid() || !sign.isValid() || !title.isValid() || !receipt.isValid()) return 6;
    std::ofstream trace(folder / "pink.txt");
    rm::InputState input;
    for (int round = 1; round <= 3; ++round)
    {
        for (int tick = 1; tick <= 1127; ++tick)
        {
            const int elapsed = tick - 469;
            const int age = elapsed + (elapsed >= 27 ? 93 : 0) + (elapsed >= 567 ? 60 : 0);
            input.beginFrame();
            const bool down = tick == 19;
            input.setMouseButton(rm::MouseButton::Left, down);
            const auto cursor = rm::scriptPointerAt(world.renderSettings(), 1280, 720, {895,485}, down);
            world.fixedUpdate(1.f / 60.f);
            world.fixedUpdate(1.f / 60.f);
            if (!cursor || world.update(1.f / 30.f, input, cursor)) return 7;
            rm::FrameView frame{.width = 1280, .height = 720, .output = rm::FrameOutput::Texture};
            world.render(frame, renderer, input, 1.f, 1.f);
            renderer.render(frame);
            if (errors || !frame.hasDocumentSurface) return 8;
            const auto capture = [&](const char* shot)
            {
                const auto image = renderer.capture("output/0");
                const auto name = "LivePink" + std::to_string(round) + shot + ".png";
                return image && rm::saveCapture(folder / name, *image);
            };
            if ((age == 120 && !capture("Entrance")) || (age == 152 && !capture("Arrival")) ||
                (age == 196 && !capture("Stairs")) || (age == 248 && !capture("Turn")) ||
                (age == 258 && !capture("Pivot")) || (age == 271 && !capture("Stride")) ||
                (age == 286 && !capture("Deck")) || (age == 356 && !capture("Reach")) ||
                (age == 365 && !capture("Lift")) || (age == 375 && !capture("Carry")) ||
                (age == 382 && !capture("Aim")) || (age == 393 && !capture("LetGo")) ||
                (age == 395 && !capture("Clear")) ||
                (age == 390 && !capture("Release")) || (age == 397 && !capture("Top")) ||
                (age == 453 && !capture("Flight")) || (age == 570 && !capture("Prize")) ||
                (age == 747 && !capture("Return")) || (age == 811 && !capture("Home"))) return 9;
            const auto marble = ball.worldMatrix()[3];
            // The skirt pivot tilts as she gathers the hem. Sample the
            // independent jacket and both shoes for actual body motion.
            const auto centre = jacket.worldMatrix()[3];
            const glm::vec4 toe{0.f, -.112f, .145f, 1.f};
            const auto l = left.worldMatrix() * toe;
            const auto r = right.worldMatrix() * toe;
            const auto& stats = renderer.stats();
            trace << round << ' ' << age << ' ' << centre.x << ' ' << centre.y << ' ' << centre.z << ' '
                  << frame.camera.position.x << ' ' << balance.getComponent<rm::UiTextComponent>().text << ' '
                  << stake.getComponent<rm::UiTextComponent>().text << ' ' << stats.textureBytes + stats.bufferBytes
                  << ' ' << stats.drawCalls << ' ' << stats.gpuMilliseconds << ' '
                  << marble.x << ' ' << marble.y << ' ' << marble.z << ' ' << sign.worldMatrix()[3].y << ' '
                  << ball.isActive() << ' ' << r.x << ' ' << r.y << ' ' << r.z << ' '
                  << l.x << ' ' << l.y << ' ' << l.z << '|'
                  << prompt.isActive() << '|'
                  << (receipt.isActive() ? title.getComponent<rm::UiTextComponent>().text : "") << ' '
                  << (receipt.isActive() ? prize.getComponent<rm::UiTextComponent>().text : "") << '|'
                  << returned.getComponent<rm::UiTextComponent>().text << '|'
                  << net.getComponent<rm::UiTextComponent>().text << '\n';
        }
    }
""" + EPILOGUE


def verify(folder):
    rounds = {i: {} for i in range(1,4)}
    for line in (folder / "pink.txt").read_text().splitlines():
        data, label, title, paid, net = line.replace(",", "").split("|")
        r, t, *v = map(float, data.split())
        rounds[r][t] = (v, bool(int(label)), title.strip(), paid, net)
    credits = 1000
    angle = radians(-37.7)
    # With seed 365 the centre and two edge feeds reach these trays, base
    # awards and 30 Hz landing frames. The receipt shows the boosted total.
    drops = ((7,11,5,517), (1,3,6,516), (13,13,12,514))
    for r, (chute,tray,profit,landing) in enumerate(drops, start=1):
        frames = rounds[r]
        if len(frames) != 1127:
            raise RuntimeError("Incomplete rehearsal")
        info, _, title, paid, net = frames[570]
        print(r, "chute", chute, title, paid, net, info)
        total = profit*3
        if title.split() != ["PINK","SLIP","3x","BOOST","TRAY",str(tray),f"{total}x"]:
            raise RuntimeError(f"Expected the boosted receipt for tray {tray}, got {title}")
        if int(paid) != 5*(1+total) or int(net) != total*5:
            raise RuntimeError("Incorrect boosted receipt")
        if any(v[4:6] != [credits-5 if t<landing else credits+int(net),5]
               for t,(v,*_) in frames.items() if 465<=t<=570):
            raise RuntimeError("Expected exactly one payment on landing")
        credits += int(net)
        if frames[811][0][4:6] != [credits,0] or dist(frames[0][0][:3],frames[811][0][:3]) > .01:
            raise RuntimeError("Did not return to the wheel before bets reopened")
        if any(prompt for _,prompt,*_ in frames.values()):
            raise RuntimeError("Pink Slip should use the physical chute light without a choice prompt")
        if frames[landing-1][2] or frames[659][2]:
            raise RuntimeError("Pink Slip receipt outlasted the collector shot or appeared before landing")
        centre = 1.22+(tray-8)*.11*cos(angle)+sin(angle)
        detail = .066+{1:-.23,7:-.05,13:.43}[chute]*cos(angle)
        for first,last,x in ((0,26,.2084),(120,265,-1.38),(266,395,detail),(396,492,-1.23681),
                             (555,659,centre),(720,811,-.24)):
            if any(abs(frames[t][0][3]-x)>.001 for t in range(first,last+1)):
                raise RuntimeError(f"Unexpected cutaway in shot {first}..{last}")
        if any((120<=t<660) != bool(v[0][13]) for t,v in frames.items()):
            raise RuntimeError("Ball appeared outside the cabinet shot")
        if any(abs(frames[t][0][12]-.56)>.001 for t in (245,389,521)) or frames[785][0][12]:
            raise RuntimeError("Marquee failed to clear the presenter or reset")
        for i in range(1,7):
            t = round(30*(5.56+.42*i+.12))
            column = 14 if i%2 else 17
            shoe = frames[t][0][column:column+3]
            x,y,z = shoe
            front = -5.13+.285*(6-i)
            if not (-.403<x<.16 and front-.285<z<front and abs(y-.162*i-.006)<.001):
                raise RuntimeError(f"Missed step {i} at {shoe}")
            if dist(shoe,frames[t+5][0][column:column+3])>.001:
                raise RuntimeError(f"Support shoe slid on step {i}")
        x = (chute-7)*.13
        release = (1.22+x*cos(angle)+.343*sin(angle), 2.49, -4.54-x*sin(angle)+.343*cos(angle))
        if any(dist(release,frames[t][0][9:12])>.006 for t in (389,390)):
            raise RuntimeError("Pearl missed the assigned feed")
        cx, cy, cz = info[9:12]
        if abs((cx-1.22)*cos(angle)-(cz+4.54)*sin(angle)-(tray-8)*.11)>.001 or cy>.24:
            raise RuntimeError("Paid a different collector from the visible ball")
        jump = max(dist(frames[t-1][0][:3],frames[t][0][:3]) for t in frames if t>0 and t-1 in frames)
        print(f"Peak travel {jump:.3f} m/frame. End bytes {frames[811][0][6]}. Peak draws {max(f[0][7] for f in frames.values())}.")
        if jump>.095 or (r>2 and info[6]>rounds[2][570][0][6]):
            raise RuntimeError("Presenter jumped or renderer grew after warmup")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--project", type=Path, default=GAME / "CrazyWheel.rmproject")
    source = parser.parse_args().project.resolve(strict=True)
    PREVIEW.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="Pink-", dir=PREVIEW) as tmp:
        folder = Path(tmp)
        project = fixture(source, folder / "Game", DRAWS)
        exe = build(folder, RUNNER)
        result = subprocess.run([exe, project.relative_to(ROOT), folder], cwd=ROOT, timeout=180,
                                creationflags=subprocess.CREATE_NO_WINDOW, capture_output=True, text=True)
        if result.returncode:
            print(result.stdout, result.stderr)
            result.check_returncode()
        for shot in folder.glob("LivePink*.png"):
            shot.replace(PREVIEW / shot.name)
        (PREVIEW / "PinkTrace.txt").write_bytes((folder / "pink.txt").read_bytes())
        verify(folder)
