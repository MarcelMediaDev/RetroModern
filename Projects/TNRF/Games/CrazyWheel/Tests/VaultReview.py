# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Tests/VaultReview.py
#  Description: Check the Vault walk, safe selection and prize in a hidden Dev world.
# ======================================================================================================================

"""Prove the physical Vault wall, ticket selection, payout and camera return in Dev."""

import argparse
from math import dist
from pathlib import Path
import re
import subprocess
import tempfile

from ScreenReview import GAME, PREVIEW, ROOT, build
from StudioReview import EPILOGUE, PROLOGUE, fixture

# Each draw and shortened betting window is confined to a temporary test project.
DRAWS = (
    ("Reels.draw(self.session and self.session.savedPocket)", "31, 0"),
    ("math.random(Reels.symbols), math.random(Reels.multipliers)", "3, 2"),
    ("if Table.input(self,dt) then", "if self.left>2 then self.left=1.26 end\n    if Table.input(self,dt) then"),
    ("self.bonus = Vault.start()", "self.bonus = Vault.start()\n                self.bonus.fallback=108"),
)

RUNNER = PROLOGUE + r"""
    const auto base = world.liveScene()->findByGuid(*rm::Guid::parse("2540c1f06219522ca5fb24f94a03c050"));
    const auto prize = world.liveScene()->findByGuid(*rm::Guid::parse("b912274444895dcaaa44674fa1e33574"));
    const auto title = world.liveScene()->findByGuid(*rm::Guid::parse("cbf2c00063465fbf964ca323f023f026"));
    const auto prompt = world.liveScene()->findByGuid(*rm::Guid::parse("6959e4c9aaa5532091902e1ffb5e8d5e"));
    const auto coin = world.liveScene()->findByGuid(*rm::Guid::parse("fc49791379655ce6a6a3acc3739bd24e"));
    if (!base.isValid() || !prize.isValid() || !title.isValid() || !prompt.isValid() || !coin.isValid()) return 6;
    std::ofstream trace(folder / "vault.txt");
    rm::InputState input;
    for (int round = 1; round <= 4; ++round)
    {
        for (int tick = 1; tick <= 1151; ++tick)
        {
            const int elapsed = tick - 469;
            const int age = elapsed + (elapsed >= 27 ? 102 : 0) + (elapsed >= 614 ? 72 : 0);
            input.beginFrame();
            const bool choose = round % 2 == 1 && (age == 370 || age == 396);
            const bool down = tick == 19 || (age >= 295 && age <= 305) || choose;
            input.setMouseButton(rm::MouseButton::Left, down);
            const glm::vec2 pos = tick == 19 ? glm::vec2{730,575} : age >= 395 ? glm::vec2{700,455} : glm::vec2{639,350};
            const auto cursor = rm::scriptPointerAt(world.renderSettings(), 1280, 720, pos, down);
            world.fixedUpdate(1.f / 60.f);
            world.fixedUpdate(1.f / 60.f);
            if (!cursor || world.update(1.f / 30.f, input, cursor)) return 7;
            rm::FrameView frame{.width = 1280, .height = 720, .output = rm::FrameOutput::Texture};
            world.render(frame, renderer, input, 1.f, 1.f);
            renderer.render(frame);
            if (errors || !frame.hasDocumentSurface || coin.isActive()) return 8;
            const auto capture = [&](const char* shot)
            {
                if (round > 1 && age != 558) return true;
                const auto image = renderer.capture("output/0");
                return image && rm::saveCapture(folder / ("LiveVault" + std::string(shot) + ".png"), *image);
            };
            if ((age == 129 && !capture("Cut")) || (age == 143 && !capture("Entry")) ||
                (age == 154 && !capture("Approach")) || (age == 218 && !capture("Preview")) ||
                (age == 277 && !capture("Shuffle")) || (age == 347 && !capture("Pick")) ||
                (age == 397 && !capture("Locked")) || (age == 558 && !capture(round == 1 ? "Open" : "Auto")) ||
                (age == 591 && !capture("Reveal")) || (age == 649 && !capture("Receipt")) ||
                (age == 711 && !capture("Exit")) || (age == 788 && !capture("WheelCut")) ||
                (age == 815 && !capture("Return")) || (age == 856 && !capture("Home"))) return 9;
            const auto centre = base.worldMatrix()[3];
            const auto& stats = renderer.stats();
            trace << round << ' ' << age << ' ' << centre.x << ' ' << centre.y << ' ' << centre.z << ' '
                  << frame.camera.position.x << ' ' << balance.getComponent<rm::UiTextComponent>().text << ' '
                  << stake.getComponent<rm::UiTextComponent>().text << ' ' << stats.textureBytes + stats.bufferBytes
                  << ' ' << stats.drawCalls << ' ' << stats.gpuMilliseconds << '|'
                  << (prompt.isActive() ? prompt.getComponent<rm::UiTextComponent>().text : "") << '|'
                  << title.getComponent<rm::UiTextComponent>().text << ' ' << prize.getComponent<rm::UiTextComponent>().text << '|'
                  << returned.getComponent<rm::UiTextComponent>().text << '|'
                  << net.getComponent<rm::UiTextComponent>().text << '\n';
        }
    }
""" + EPILOGUE


def verify(folder):
    rounds = {i: {} for i in range(1,5)}
    for line in (folder / "vault.txt").read_text().splitlines():
        data, label, title, paid, net = line.replace(",", "").split("|")
        r, t, *v = map(float, data.split())
        rounds[r][t] = (v, label, title, paid, net)
    credits = 1000
    for r, frames in rounds.items():
        if len(frames) != 1151:
            raise RuntimeError("Incomplete rehearsal")
        info, _, title, paid, net = frames[625]
        print(r, frames[340][1], frames[404][1], title, paid, net, info)
        receipt = re.fullmatch(r"THE VAULT\s+3x BOOST SAFE (\d+)\s+(\d+)x",title)
        if not receipt:
            raise RuntimeError(f"Missing boosted safe on the receipt: {title}")
        safe, total = map(int,receipt.groups())
        if total%3 or not 6<=total<=600 or int(paid) != 5*(1+total) or int(net) != total*5:
            raise RuntimeError("Incorrect boosted receipt")
        if frames[569][0][4:6] != [credits-5,5] or frames[570][0][4:6] != [credits+int(net),5]:
            raise RuntimeError("Expected one payment at reveal")
        credits += int(net)
        if frames[856][0][4:6] != [credits,0] or dist(frames[0][0][:3],frames[856][0][:3]) > .01:
            raise RuntimeError("Did not return to the wheel before bets reopened")
        if frames[340][1].split() != ["Pick","a","safe","7s"] or (r % 2 == 0 and safe != 108):
            raise RuntimeError("A held click was accepted or auto pick was lost")
        if r % 2 == 1 and (safe != 41 or frames[404][1]):
            raise RuntimeError("The cabinet missed the pick or the prompt covered the locked safe")
        if r % 2 == 0 and frames[404][1].split() != ["Pick","a","safe","5s"]:
            raise RuntimeError("The prompt vanished before the automatic pick")
        if frames[558][1] or frames[625][1]:
            raise RuntimeError("Selection prompt persisted after the lock")
        for first,last,x in ((0,26,.2084),(129,715,-.26),(788,856,-.24)):
            if any(abs(frames[t][0][3]-x)>.001 for t in range(first,last+1)):
                raise RuntimeError("Unexpected cutaway during Vault")
        jump = max(dist(frames[t-1][0][:3],frames[t][0][:3]) for t in frames if t>0 and t-1 in frames)
        print(f"Peak travel {jump:.3f} m per frame. End bytes {frames[856][0][6]}. Peak draws {max(f[0][7] for f in frames.values())}.")
        if jump > .095:
            raise RuntimeError("Host skipped a step")
        if r>2 and info[6] > rounds[2][625][0][6]:
            raise RuntimeError("Renderer grew after warming both safe number sizes")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--project", type=Path, default=GAME / "CrazyWheel.rmproject")
    source = parser.parse_args().project.resolve(strict=True)
    PREVIEW.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="Vault-", dir=PREVIEW) as tmp:
        folder = Path(tmp)
        project = fixture(source, folder / "Game", DRAWS)
        exe = build(folder, RUNNER)
        result = subprocess.run([exe, project.relative_to(ROOT), folder], cwd=ROOT, timeout=180,
                                creationflags=subprocess.CREATE_NO_WINDOW, capture_output=True, text=True)
        if result.returncode:
            print(result.stdout, result.stderr)
            result.check_returncode()
        for shot in folder.glob("LiveVault*.png"):
            shot.replace(PREVIEW / shot.name)
        (PREVIEW / "VaultTrace.txt").write_bytes((folder / "vault.txt").read_bytes())
        verify(folder)
