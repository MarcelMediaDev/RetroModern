# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Tests/ScreenReview.py
#  Description: Exercise the three cabinet documents in a hidden Dev world and capture their sampled animation.
# ======================================================================================================================

"""Run from an x64 VS 2022 developer prompt after building windows-dev.
With no options this captures the three RmlUi surfaces on thin boxes at four times.
After board_export.py, use --models for three shots of the set or --preview to write
an interactive review scene under Build/CrazyWheelStudioPreview/Rehearsal.
"""
import argparse
import copy
import json
from pathlib import Path
import shutil
import subprocess
import tempfile
import uuid


GAME = Path(__file__).resolve().parents[1]
ROOT = GAME.parents[3]
DEV = ROOT / "Build/windows-dev"
PREVIEW = ROOT / "Build/CrazyWheelStudioPreview"
SCREENS = {"Vault": (1260, 1512), "Payday": (800, 1200), "PinkSlip": (1300, 1600)}
SHOTS = ("025", "075", "", "225")


def header(path, role, prefix):
    return "\n".join([prefix+" "+"="*(119-len(prefix)),
                      prefix+"  RetroModern Engine",
                      prefix+" "+"-"*(119-len(prefix)),
                      prefix+"  Author:      Marcel Ratajewski",
                      prefix+"  Date:        2026-12-26",
                      prefix+"  File:        "+path.relative_to(ROOT).as_posix(),
                      prefix+"  Description: "+role,
                      prefix+" "+"="*(119-len(prefix)), ""])


CONTROLLER = """
local Board = require("Boards")
local displays = {
@DISPLAYS@
}
local shots = {@SHOTS@}
return {
    onStart=function(self)
        self.shot = 1
        self.seconds = 0
        self.panels = {}
        for i, item in ipairs(displays) do
            local surface = assert(rm.scene.findByGuid(item[1]))
            self.panels[i] = surface
            assert(Board.open(surface, item[2]))
        end
    end,
    onUpdate=function(self, dt)
        if #shots>1 and (rm.input.wasKeyPressed("C") or rm.input.wasMousePressed("Left")) then
            rm.scene.findByGuid(shots[self.shot]):setProperty("Camera","primary",false)
            self.shot = self.shot % #shots + 1
            rm.scene.findByGuid(shots[self.shot]):setProperty("Camera","primary",true)
        end
        self.seconds = self.seconds + dt
        for i, item in ipairs(displays) do
            Board.update(self.panels[i], item[2], self.seconds)
        end
    end
}
"""


ORDER = ("PinkSlip","Vault","Payday")


def project(folder,lens=None,cycle=False):
    config = json.loads((GAME / "CrazyWheel.rmproject").read_text(encoding="utf8"))
    source = Path(config["data"]["startupScene"])
    if source.is_absolute() or source.drive or source.root or ".." in source.parts:
        raise ValueError("Expected a project-relative startup scene")
    scene = json.loads((GAME / source).read_text(encoding="utf8"))
    camera = next(o for o in scene["data"]["objects"] if "Camera" in o["components"])
    components = camera["components"]
    components["Script"] = {"script": "Scripts/Lua/Review.lua", "values": {}}
    components["Camera"]["verticalFov"] = .82
    components["Transform"].update(position=[0,0,4], rotation=[0,0,0,1])
    width,height = 1600,900
    models = PREVIEW / "Models"
    meshes = {}
    material = "726d6275696c74000000000000000065"
    if lens:
        shots = json.loads((models / "cameras.json").read_text(encoding="utf-8-sig"))
        shot = shots[lens]
        width,height = shot.get("width",width),shot.get("height",height)
        components["Transform"].update(position=shot["position"],rotation=shot["rotation"])
        components["Camera"]["verticalFov"] = shot["verticalFov"]
        target = folder / "Assets"
        (target / "Models").mkdir(parents=True)
        (target / "Materials").mkdir()
        for suffix in ("",".meta"):
            shutil.copy2(models / ("Cabinets.glb"+suffix),target / "Models")
            shutil.copy2(GAME / "Assets/Materials" / ("Marquee.rmmat"+suffix),target / "Materials")
        meshes = json.loads((models / "Cabinets.glb.meta").read_text(encoding="utf-8-sig"))["data"]["subAssets"]
        path = target / "Materials/Marquee.rmmat.meta"
        material = json.loads(path.read_text(encoding="utf-8-sig"))["data"]["id"]
    scene["data"]["objects"] = [camera]
    views = [camera["id"]]
    if cycle:
        for label in ORDER[1:]:
            extra = copy.deepcopy(camera)
            extra["id"] = uuid.uuid5(uuid.NAMESPACE_URL,"tnrf/crazy-wheel/review/camera/"+label).hex
            views.append(extra["id"])
            parts = extra["components"]
            del parts["Script"]
            parts["Metadata"]["name"] = label+" lens"
            parts["Camera"].update(verticalFov=shots[label]["verticalFov"],primary=False)
            parts["Transform"].update(position=shots[label]["position"],rotation=shots[label]["rotation"])
            scene["data"]["objects"].append(extra)
    rows = []
    parts = list(SCREENS)
    if lens:
        parts.append("Set")
    for i,name in enumerate(parts):
        guid = uuid.uuid5(uuid.NAMESPACE_URL,"tnrf/crazy-wheel/review/"+name).hex
        if lens:
            mesh = meshes["mesh/"+name]
            xyz,scale = [0,0,0],[1,1,1]
        else:
            w,h = SCREENS[name]
            mesh = "726d6275696c74000000000000000001"
            xyz,scale = [1.935*(i-1),0,0],[2.4*w/h,2.4,.005]
        surface = dict(Metadata=dict(name=name,active=True),
                       Transform=dict(position=xyz,rotation=[0,0,0,1],scale=scale),
                       MeshRenderer=dict(mesh=mesh,material=material))
        scene["data"]["objects"].append(dict(id=guid,parent=None,components=surface))
        if name in SCREENS:
            rows.append(f'    {{"{guid}", "{name}"}},')
    (folder / source).parent.mkdir(parents=True)
    (folder / source).write_text(json.dumps(scene),encoding="utf8")
    (folder / "CrazyWheel.rmproject").write_text(json.dumps(config),encoding="utf8")
    shutil.copytree(GAME / "Interfaces",folder / "Interfaces")
    script = folder / "Scripts/Lua/Review.lua"
    script.parent.mkdir(parents=True)
    shutil.copy2(GAME / "Scripts/Lua/Boards.lua",script.parent)
    shutil.copy2(GAME / "Scripts/Lua/Vault.lua",script.parent)
    shutil.copy2(GAME / "Scripts/Lua/PinkSlip.lua",script.parent)
    lua = CONTROLLER.replace("@DISPLAYS@", "\n".join(rows)).replace("@SHOTS@", ",".join(map(json.dumps,views)))
    destination = PREVIEW / "Rehearsal/Scripts/Lua/Review.lua" if cycle else script
    script.write_text(header(destination,"Drive the cabinet sequence for the review camera.","--")+lua,encoding="utf8")
    return width,height


# RuntimeApplication shows its window once a scene starts. Drive its ProjectWorld directly
# with the Dev SDK and a silent mixer to keep the desktop untouched and the timeline fixed.
RUNNER = r"""
#include "Engine/Application/ProjectWorld.h"
#include "Engine/Assets/HeightmapIO.h"
#include "Engine/Audio/AudioWorld.h"
#include "Engine/Core/Log.h"
#include "Engine/Input/InputState.h"
#include "Engine/Platform/Platform.h"
#include "Engine/Platform/Window.h"
#include "Engine/Renderer/Renderer.h"

#include <array>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <string>

// Both captures use a bottom-left origin. Compare the projected document with both
// vertical orientations on the actual cube front, allowing for minification.
bool upright(const rm::CapturedFrame& view, const rm::CapturedFrame& page, size_t index)
{
    const double density = view.height / (2*std::tan(.41)*(4-.0025));
    const double cx = .5*view.width + (double(index)-1)*1.935*density;
    const double h = 2.4*density;
    double error[2]{};
    for (int row=0; row<64; ++row)
        for (int col=0; col<64; ++col)
        {
            const double u = (col+.5)/64;
            const double v = (row+.5)/64;
            const auto x = size_t(cx+(u-.5)*h*page.width/page.height);
            const auto y = size_t(.5*view.height+(v-.5)*h);
            const auto actual = view.pixels.at(y*view.width+x);
            for (int flip=0; flip<2; ++flip)
            {
                const auto pos = size_t((flip ? 1-v : v)*page.height)*page.width+size_t(u*page.width);
                const auto expected = page.pixels.at(pos);
                for (int shift : {0,8,16})
                    error[flip] += std::abs(int((actual>>shift)&255)-int((expected>>shift)&255));
            }
        }
    return error[0]<error[1];
}

int main(int argc, char** argv)
{
    if (argc != 5)
        return 1;
    const bool model = std::string(argv[2])=="set";
    const bool cycle = std::string(argv[2])=="cycle";
    const auto width = static_cast<uint32_t>(std::stoul(argv[3]));
    const auto height = static_cast<uint32_t>(std::stoul(argv[4]));
    unsigned errors = 0;
    rm::Log::setConsoleOutputEnabled(true);
    const auto sink = rm::Log::addSink([&](const rm::LogMessage& msg)
    {
        if (msg.level >= rm::LogLevel::Error || (msg.level == rm::LogLevel::Warn && msg.category == "Screen"))
            ++errors;
    });
    auto platform = rm::Platform::initialize();
    if (!platform)
        return 2;
    auto window = rm::Window::create(rm::WindowDesc{.title="Cabinet review", .width=64, .height=64, .hidden=true});
    if (!window)
        return 3;
    auto device = rm::Renderer::create(rm::RendererDesc{
        .loadProc=&rm::Window::getGLProcAddress, .shaderDirectory="Engine/Renderer/Shaders"});
    if (!device)
        return 4;
    auto& renderer = **device;
    const std::filesystem::path dir(argv[1]);
    rm::ProjectWorld world;
    auto started = world.start(dir/"CrazyWheel.rmproject",renderer,rm::AudioOutput::None);
    if (!started)
    {
        std::puts(started.error().message.c_str());
        return 5;
    }
    rm::InputState input;
    const std::array<std::string,3> names{"Vault","Payday","PinkSlip"};
    std::ofstream lenses;
    if (cycle)
        lenses.open(dir/"lenses.txt");
    const int duration = cycle ? 96 : (model ? 90 : 135);
    for (int tick = 1; tick <= duration; ++tick)
    {
        input.beginFrame();
        if (cycle)
        {
            input.setKey(rm::Key::C,tick==91 || tick==95);
            input.setMouseButton(rm::MouseButton::Left,tick==93);
        }
        world.fixedUpdate(1.f/60.f);
        static_cast<void>(world.update(1.f/60.f,input));
        rm::FrameView frame{.width=width, .height=height, .output=rm::FrameOutput::Texture};
        world.render(frame,renderer,input,1.f,1.f);
        renderer.render(frame);
        if (errors)
            return 6;
        if (cycle)
        {
            if (tick>=90 && tick%2==0)
            {
                const auto& c = frame.camera;
                lenses << c.position.x << ' ' << c.position.y << ' ' << c.position.z << ' ' << c.verticalFov << '\n';
                if (!renderer.capture("document/2"))
                    return 12;
            }
            continue;
        }
        if ((model && tick!=90) || (tick!=15 && tick!=45 && tick!=90 && tick!=135))
            continue;
        const std::string suffix = tick==15 ? "025" : tick==45 ? "075" : tick==90 ? "" : "225";
        const auto scene = renderer.capture("output/0");
        if (!scene)
            return 7;
        for (size_t i=0; i<names.size(); ++i)
        {
            auto page = renderer.capture("document/"+std::to_string(i));
            if (!page || !rm::saveCapture(dir/(names[i]+suffix+".png"), *page))
                return 8;
            if (!model && tick==90 && !upright(*scene,*page,i))
            {
                std::fprintf(stderr,"%s image orientation mismatch\n",names[i].c_str());
                return 9;
            }
        }
        if (tick==90 && !rm::saveCapture(dir/"Cabinets.png", *scene))
            return 10;
    }
    world.stop();
    rm::Log::removeSink(sink);
    return errors ? 11 : 0;
}
"""


def build(folder, runner=RUNNER):
    source = folder / "Screens.cpp"
    source.write_text(header(source,"Run the Dev project without showing an OS window.","//")+runner,encoding="utf8")
    commands = json.loads((DEV / "compile_commands.json").read_text(encoding="utf8"))
    compile_line = next(o["command"] for o in commands if Path(o["file"]).name == "ProjectWorld.cpp")
    compiler = compile_line.split(" /Fo")[0].split(" @Engine")[0]
    targets = subprocess.check_output(["ninja","-t","commands","RetroModernRuntime"],cwd=DEV,text=True)
    libs = targets.splitlines()[-1].split("/subsystem:console",1)[1].split(" &&",1)[0]
    (folder / "link.rsp").write_text(libs,encoding="utf8")
    executable = folder / "Screens.exe"
    obj = folder / "Screens.obj"
    subprocess.run(f'{compiler} /Fo"{obj}" /c "{source}"',cwd=DEV,check=True,
                   creationflags=subprocess.CREATE_NO_WINDOW)
    subprocess.run(["link","/nologo",f"/out:{executable}",str(obj),"@"+str(folder / "link.rsp")],
                   cwd=DEV,check=True,creationflags=subprocess.CREATE_NO_WINDOW)
    return executable


def run(exe,game,mode,width,height):
    result = subprocess.run([exe,game.relative_to(ROOT),mode,str(width),str(height)],
                            cwd=ROOT,timeout=60,capture_output=True,text=True,
                            creationflags=subprocess.CREATE_NO_WINDOW)
    if result.returncode:
        print(result.stdout,result.stderr)
        result.check_returncode()


def rehearsal(exe,folder):
    staged = folder / "Rehearsal"
    width,height = project(staged,ORDER[0],cycle=True)
    game = folder / "Probe"
    shutil.copytree(staged,game)
    run(exe,game,"cycle",width,height)
    shots = json.loads((PREVIEW / "Models/cameras.json").read_text(encoding="utf-8-sig"))
    rows = (game / "lenses.txt").read_text().splitlines()
    for name,row in zip((*ORDER,ORDER[0]),rows,strict=True):
        shot = shots[name]
        expected = [*shot["position"],shot["verticalFov"]]
        if any(abs(a-b)>.0001 for a,b in zip(expected,map(float,row.split()),strict=True)):
            raise RuntimeError(f"Wrong camera for {name}: {row}")
    dest = PREVIEW / "Rehearsal"
    for src in staged.rglob("*"):
        if src.is_file():
            target = dest / src.relative_to(staged)
            target.parent.mkdir(parents=True,exist_ok=True)
            src.replace(target)
    print("Verified C, left-click, C through",*ORDER,ORDER[0])
    print(dest / "CrazyWheel.rmproject")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    modes = parser.add_mutually_exclusive_group()
    modes.add_argument("--models",action="store_true",help="Use exported display geometry and camera shots.")
    modes.add_argument("--preview",action="store_true",help="Create and verify the local cabinet rehearsal.")
    args = parser.parse_args()
    PREVIEW.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="Boards-",dir=PREVIEW) as temp:
        folder = Path(temp)
        exe = build(folder)
        if args.preview:
            rehearsal(exe,folder)
            return
        for lens in (SCREENS if args.models else [None]):
            game = folder / (lens or "Test")
            width,height = project(game,lens)
            run(exe,game,"set" if lens else "test",width,height)
            if lens:
                (game / "Cabinets.png").replace(PREVIEW / f"Cabinets{lens}.png")
                print(lens,width,height,"model capture",flush=True)
                continue
            for name,size in SCREENS.items():
                shots = [game / f"{name}{key}.png" for key in SHOTS]
                images = [p.read_bytes() for p in shots]
                assert all((int.from_bytes(data[16:20],"big"),int.from_bytes(data[20:24],"big")) == size
                           for data in images), name
                if len(set(images))<2:
                    raise RuntimeError(f"{name} stayed static for the entire review")
                print(name,size,len(set(images)),"distinct captures")
            for shot in game.glob("*.png"):
                shot.replace(PREVIEW / shot.name)


if __name__=="__main__":
    main()

