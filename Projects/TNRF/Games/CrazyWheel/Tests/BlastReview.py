# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Tests/BlastReview.py
#  Description: Check the Blast Off threshold, dial and return in a hidden Dev world.
# ======================================================================================================================

"""Exercise the bridge crossing and all three launch pointers in the rendered studio."""

import argparse
from math import acos, cos, degrees, dist, hypot, isfinite, pi, radians, sin
from pathlib import Path
import subprocess
import tempfile

from ScreenReview import GAME, PREVIEW, ROOT, build
from StudioReview import EPILOGUE, PROLOGUE, check_layout, fixture

# Each draw and shortened betting window is confined to a temporary test project.
DRAWS = (
    ("Table.new(self)", "math.randomseed(365)\n    Table.new(self)"),
    ("Reels.draw(self.session and self.session.savedPocket)", "1, 0"),
    ("math.random(Reels.symbols), math.random(Reels.multipliers)", "7, 2"),
    ("if Table.input(self,dt) then", "if self.left>2 then self.left=1.26 end\n    if Table.input(self,dt) then"),
    ("self.bonus = BlastOff.start()", "self.bonus = BlastOff.start() self.bonus.stop=({15,4,12})[self.book.round] self.bonus.fallback=3"),
)

RUNNER = "#include <glm/trigonometric.hpp>\n#include <iostream>\n" + PROLOGUE + r"""
    const auto jacket = world.liveScene()->findByGuid(*rm::Guid::parse("cc25e45df6105f2da53422dbe9b0bdac"));
    const auto prize = world.liveScene()->findByGuid(*rm::Guid::parse("b912274444895dcaaa44674fa1e33574"));
    const auto prompt = world.liveScene()->findByGuid(*rm::Guid::parse("6959e4c9aaa5532091902e1ffb5e8d5e"));
    const auto emerald = world.liveScene()->findByGuid(*rm::Guid::parse("48a552e4cffa58e78c4b8c81b1343a76"));
    const auto aqua = world.liveScene()->findByGuid(*rm::Guid::parse("d45d0b14096250e9bb4a9bba23dc73a0"));
    const auto gold = world.liveScene()->findByGuid(*rm::Guid::parse("01231dc7857c5e33a58c5fd62604f462"));
    const auto front = world.liveScene()->findByGuid(*rm::Guid::parse("0db339b3da0255d8985e61ee4583b58c"));
    const auto back = world.liveScene()->findByGuid(*rm::Guid::parse("9cb9e8265d4c55aaa3ff6f1b88f81a96"));
    const auto button = world.liveScene()->findByGuid(*rm::Guid::parse("05af32ec6abc5aaa83a3c733a707324d"));
    const auto dial = world.liveScene()->findByGuid(*rm::Guid::parse("69cef481df815ba9be38ddecce947c10"));
    const auto sky = world.liveScene()->findByGuid(*rm::Guid::parse("18f5c49819195dd5b64a8a258c17f933"));
    if (!jacket.isValid() || !prize.isValid() || !prompt.isValid() || !front.isValid() || !back.isValid()
        || !button.isValid() || !dial.isValid() || !sky.isValid()
        || !emerald.isValid() || !aqua.isValid() || !gold.isValid()) return 6;
    std::ofstream trace(folder / "blast.txt");
    trace.precision(9);
    rm::InputState input;
    for (int round = 1; round <= 3; ++round)
    {
        // Sixteen extra steps at three contacts per second, in both directions.
        constexpr int crossing = 160;
        for (int tick = 1; tick <= 1923; ++tick)
        {
            const int age = tick - 469;
            input.beginFrame();
            const bool down = tick == 19 || (age == 298 + crossing && round < 3);
            input.setMouseButton(rm::MouseButton::Left, down);
            const auto pointer = glm::vec2{64.f + 92.f * (round - 1),550.f};
            const auto cursor = rm::scriptPointerAt(world.renderSettings(), 1280, 720, age < 0 ? glm::vec2{890,578} : pointer, down);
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
                const auto name = "LiveBlast" + std::to_string(round) + shot + ".png";
                return image && rm::saveCapture(folder / name, *image);
            };
            if (round==1 || age==310+crossing || age==698+crossing || age==729+crossing)
            {
                const auto snap = [&](int t,const char* name){return age != t || capture(name);};
                const auto stage = [&](int t,const char* name){return snap(t+crossing,name);};
                const auto home = [&](int t,const char* name){return snap(t+2*crossing,name);};
                if (!snap(32,"Start") || !snap(89,"Cross") || !snap(108,"Aisle") || !snap(141,"Open") ||
                    !snap(157,"Entry") || !snap(184,"Tunnel") || !snap(205,"Inside") || !snap(246,"Bridge") ||
                    !snap(313,"Approach") || !snap(350,"Pad") || !stage(249,"Walk") || !stage(290,"Pick") ||
                    !stage(310,"Chosen") || !stage(387,"Count") || !stage(444,"Reach") || !stage(462,"Press") ||
                    !stage(499,"Flight") || !stage(598,"Dial") || !stage(698,"Stop") || !stage(714,"Flash") ||
                    !stage(729,"Win") || !stage(772,"Cheer") || !stage(811,"StepOff") || !snap(1108,"BridgeBack") ||
                    !home(831,"Exit") || !home(870,"Return") || !home(899,"Out") || !home(915,"Right") ||
                    !home(958,"WalkIn") || !home(982,"CrossBack") || !home(1040,"Settle") || !home(1128,"Home")) return 9;
            }
            const auto axis = dial.worldMatrix()[1];
            const auto& camera = frame.camera;
            const auto& q = camera.rotation;
            if (camera.position.x > 50.f)
            {
                // Trace all four corners against the scaled orbital backdrop.
                // A centre ray misses gaps exposed by a bank or a wide lens.
                const auto plane = sky.worldMatrix();
                const auto half = glm::tan(camera.verticalFov * .5f);
                for (float u : {-1.f, 1.f})
                    for (float v : {-1.f, 1.f})
                    {
                        const auto ray = q * glm::vec3{u * half * frame.width / frame.height, v * half, -1.f};
                        const float depth = (plane[3].x - camera.position.x) / ray.x;
                        const auto corner = camera.position + depth * ray - glm::vec3{plane[3]};
                        if (!(sky.isActive() && depth > camera.nearPlane && depth < camera.farPlane &&
                              corner.y > -95.f * plane[1].y && corner.y < 22.5f * plane[1].y &&
                              glm::abs(corner.z) < 40.f * plane[2].z))
                        {
                            std::cerr << "Camera sees beyond the orbital backdrop at frame " << age << '\n';
                            return 10;
                        }
                    }
            }
            auto centre = jacket.worldMatrix()[3];
            // Remove the projection offset using the camera, independently of the presenter.
            if (frame.camera.position.x > 50.f) centre.x -= 80.f;
            const auto& stats = renderer.stats();
            trace << round << ' ' << age << ' ' << centre.x << ' ' << centre.y << ' ' << centre.z << ' '
                  << frame.camera.position.x << ' ' << balance.getComponent<rm::UiTextComponent>().text << ' '
                  << stake.getComponent<rm::UiTextComponent>().text << ' ' << stats.textureBytes + stats.bufferBytes
                  << ' ' << stats.drawCalls << ' ' << stats.gpuMilliseconds << ' '
                  << front.worldMatrix()[3].z << ' ' << back.worldMatrix()[3].z << ' '
                  << button.worldMatrix()[3].y << ' ' << dial.isActive() << ' '
                  << axis.y << ' ' << axis.z << ' ' << camera.position.y << ' ' << camera.position.z << ' '
                  << q.x << ' ' << q.y << ' ' << q.z << ' ' << q.w << ' ' << camera.verticalFov << ' '
                  << (emerald.isActive() + 2*aqua.isActive() + 4*gold.isActive()) << '|'
                  << (prompt.isActive() ? prompt.getComponent<rm::UiTextComponent>().text : "") << '|'
                  << prize.getComponent<rm::UiTextComponent>().text << '|'
                  << returned.getComponent<rm::UiTextComponent>().text << '|'
                  << net.getComponent<rm::UiTextComponent>().text << '\n';
        }
    }
""" + EPILOGUE


# Frame numbers are relative to the landing on Blast Off at 30 Hz.
CROSSING = 160
HOME = CROSSING * 2
RESET = 1134 + HOME
PRESS, REVEAL = 462 + CROSSING, 708 + CROSSING
PROJECTED = range(200,817 + HOME)
VISIBLE = range(97,928 + HOME)


def verify_flight(frames, round_id):
    # The projection stage is translated by 80 m. Match the measured camera
    # back into studio space and test both sides of each handover together.
    fps = 30
    poses = {}
    rates = {}
    for t in range(-1,RESET+1):
        data = frames[t][0]
        x = data[3]
        projected = x > 50
        if projected != (t in PROJECTED) or bool(data[12]) != (t in VISIBLE):
            raise RuntimeError(f"Round {round_id}, frame {t}: camera or station missed the transfer")
        pos = (x-80 if projected else x, data[15], data[16])
        if not projected and 2.72 < x < 3.31 and (data[9] < .825 or abs(pos[2]-1.67) > .62):
            raise RuntimeError(f"Round {round_id}, frame {t}: blast door blocks camera")
        q, fov = data[17:21], data[21]
        norm = hypot(*q)
        if not all(map(isfinite,pos)) or not 0 < fov < pi or not abs(norm-1) < .001:
            raise RuntimeError(f"Round {round_id}, frame {t}: invalid camera pose")
        q = tuple(v/norm for v in q)
        poses[t] = pos,q,fov
        if t < 0:
            continue
        previous,rot,angle = poses[t-1]
        # Opposite quaternion signs represent the same orientation.
        dot = abs(sum(a*b for a,b in zip(q,rot)))
        rates[t] = (fps*dist(pos,previous), fps*degrees(2*acos(min(1,dot))), fps*abs(fov-angle))

    def check_rates(window, limits):
        for i,(unit,limit) in enumerate(zip(("m/s","degrees/s","FOV rad/s"),limits)):
            peak,t = max((rates[t][i],t) for t in window)
            if peak > limit:
                raise RuntimeError(f"Round {round_id}, frame {t}: camera {peak:.3f} {unit} exceeds {limit}")

    check_rates(range(RESET+1),(27,100,1.6))
    for centre in (PRESS,REVEAL):
        check_rates(range(centre-1,centre+3),(1,5,.10))
    if poses[PRESS][0][1] > 3 or poses[REVEAL][0][1] < 20:
        raise RuntimeError("Missed the button close-up or the high pointer reveal")
    stage = [poses[t][0] for t in PROJECTED]
    spans = [max(axis)-min(axis) for axis in zip(*stage)]
    if spans[1]<17 or spans[2]<.5:
        raise RuntimeError(f"Missing height or lateral travel in flyover {spans}")
    print("Camera peak m/s, degrees/s, FOV rad/s", *(round(max(v),3) for v in zip(*rates.values())),
          "lateral span", round(spans[2],3))


def verify(folder):
    rounds = {i: {} for i in range(1,4)}
    for line in (folder / "blast.txt").read_text().splitlines():
        data, label, title, paid, net = line.replace(",", "").split("|")
        r, t, *v = map(float, data.split())
        rounds[r][t] = (v, label, title, paid, net)
    credits = 1000
    for r,(rocket,stop,award) in enumerate((("EMERALD",15,100),("AQUA",4,10),("GOLD",12,50)),1):
        frames = rounds[r]
        if len(frames)!=469+RESET:
            raise RuntimeError("Incomplete Blast Off round")
        verify_flight(frames,r)
        offer = frames[290+CROSSING]
        if offer[0][22] != 7 or offer[1].split() != ["Pick", "a", "colour", "3s"]:
            raise RuntimeError("Missing horizontal pointer choice or selection countdown")
        # Choose the first two colours manually. Gold is the timeout fallback.
        for t in (310+CROSSING if r<3 else PRESS-2, REVEAL+21):
            if frames[t][0][22] != 1 << (r-1) or frames[t][1]:
                raise RuntimeError("Expected just the chosen pointer through the reveal")
        if frames[811+CROSSING][0][22]:
            raise RuntimeError("Pointer remained on the return crossing")
        entry,exit = [],[]
        for t in range(RESET):
            v=frames[t][0]
            if abs(v[9]+v[10])>.001 or not 0<=v[9]<=.831:
                raise RuntimeError("Mismatched door travel")
            if 2.72<v[0]<3.31:
                if abs(v[2]-1.67)>.18 or v[9]<.825:
                    raise RuntimeError(f"Blocked passage at {t}")
                (entry if t<PRESS else exit).append(v[0])
            if 3.5<v[0]<9.1 and abs(v[2]-1.67)>.26:
                raise RuntimeError(f"Presenter strayed from the bridge at {t}")
            if t>0 and dist(v[:3],frames[t-1][0][:3])>.090:
                raise RuntimeError(f"Host jumped at {t}")
        if len(entry)<10 or len(exit)<10 or entry[0]>=entry[-1] or exit[0]<=exit[-1]:
            raise RuntimeError("Host did not cross threshold twice")
        if not (5.6<frames[246][0][0]<6.8 and 5.6<frames[1108][0][0]<6.8
                and abs(frames[PRESS][0][0]-11.62)<.55):
            raise RuntimeError("Missed either bridge crossing or the extended launch pad")
        if (frames[911+HOME][0][0]<1.7 or frames[911+HOME][0][2]<1.25 or abs(frames[982+HOME][0][0])>.2
            or frames[982+HOME][0][2]<.9 or dist(frames[0][0][:3],frames[RESET-1][0][:3])>.005):
            raise RuntimeError("Missed the walk from the door across the front of the wheel")
        if frames[RESET][0][5] or frames[RESET][0][12] or frames[RESET][0][9]:
            raise RuntimeError("Station did not reset on the next round")
        if abs(frames[PRESS][0][11]+.042)>.001 or frames[PRESS+18][0][11]:
            raise RuntimeError("Launch button did not travel and rebound")
        if not frames[PRESS-2][0][12] or dist(frames[PRESS-2][0][13:15],(11,0))>.001:
            raise RuntimeError("Early launch or missing stage")
        win,_,receipt,paid,net=frames[REVEAL+21]
        angle=radians(6*(1-stop))
        if dist(win[13:15],(11*cos(angle),11*sin(angle)))>.001:
            raise RuntimeError("Dial and booked stop disagree")
        if receipt.split()!=[rocket,f"{3*award}x"] or int(paid)!=5*(1+3*award) or int(net)!=15*award:
            raise RuntimeError(f"Wrong rocket payout: {receipt} {paid} {net}")
        if frames[REVEAL-1][0][4]!=credits-5 or frames[REVEAL][0][4]!=credits+int(net):
            raise RuntimeError("Early or missing settlement")
        credits+=int(net)
        if frames[RESET][0][4]!=credits or (r==3 and win[6]>rounds[2][REVEAL+21][0][6]):
            raise RuntimeError("Repeated payment or growing renderer")
        print(receipt,paid,"balance",credits,"draws",max(f[0][7] for f in frames.values()),
              "end bytes",frames[RESET][0][6])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--project", type=Path, default=GAME / "CrazyWheel.rmproject")
    source = parser.parse_args().project.resolve(strict=True)
    check_layout(source)
    PREVIEW.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="Blast-", dir=PREVIEW) as tmp:
        folder = Path(tmp)
        project = fixture(source, folder / "Game", DRAWS)
        exe = build(folder, RUNNER)
        result = subprocess.run([exe, project.relative_to(ROOT), folder], cwd=ROOT, timeout=180,
                                creationflags=subprocess.CREATE_NO_WINDOW, capture_output=True, text=True)
        if result.returncode:
            print(result.stdout, result.stderr)
            result.check_returncode()
        for shot in folder.glob("LiveBlast*.png"):
            shot.replace(PREVIEW / shot.name)
        (PREVIEW / "BlastTrace.txt").write_bytes((folder / "blast.txt").read_bytes())
        verify(folder)
