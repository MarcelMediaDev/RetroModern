# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-20
#  File:        Tools/check_live_cycle.py
#  Description: Checks live edits, guest rendering, input and screenshots in one Runtime session.
# ======================================================================================================================

"""Run against a new private copy of Debug Runtime. Keep the logs and PNGs under Build."""

import ctypes
from ctypes import wintypes
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import time

from live import call, discover

ROOT = Path(__file__).resolve().parents[1]
RUNTIME = ROOT / "Build/windows-debug/Runtime"
SOURCE = ROOT / "Projects/Sandbox"
SCRIPT = """return {
    onCreate=function(self)
        self.ticks=0
        self.id=rm.events.on("pressed",function() print("input accepted",self.ticks) end)
    end,
    onAfterReload=function(self,old,subscribe)
        self.id=subscribe("pressed",function() print("input accepted",self.ticks) end)
    end,
    onStart=function(self)
        assert(rm.screen.open(self.gameObject,"index.rml",320,180))
        assert(rm.screen.show(self.gameObject,'<div id="panel"/>'))
        assert(rm.guest.start("Trial"))
    end,
    onUpdate=function(self)
        self.ticks=self.ticks+1
        if rm.input.wasKeyPressed("Space") then rm.events.emit("pressed") end
        if rm.input.wasKeyPressed("F2") then
            collectgarbage("collect")
            collectgarbage("collect")
            print("live KiB",collectgarbage("count"))
        end
    end
}"""
PAGE = """<rml><head><link type="text/rcss" href="live.rcss"/></head>
<body><div id="content"/></body></rml>"""
STYLE = "#panel { display:block; width:320px; height:180px; background-color:#168080; }"


def fixture(root):
    scene = json.loads((SOURCE / "Scenes/Main.rmscene").read_text(encoding="utf8"))
    objects = scene["data"]["objects"]
    camera = next(o for o in objects if "Camera" in o["components"])
    camera["parent"] = None
    screen = json.loads(json.dumps(camera))
    screen["id"] = "bcb0d0fcfc91472a87aafa89032f013a"
    parts = screen["components"]
    del parts["Camera"]
    parts["Metadata"]["name"] = "Display"
    parts["Transform"]["position"] = [0, 1.6, -3]
    parts["Transform"]["scale"] = [3.2, 1.8, .1]
    parts["MeshRenderer"] = dict(mesh="726d6275696c74000000000000000001",
                                  material="726d6275696c74000000000000000065")
    alternate = json.loads(json.dumps(camera))
    alternate["id"] = "bcb0d0fcfc91472a87aafa89032f013b"
    alternate["components"]["Metadata"]["name"] = "Alternate"
    alternate["components"]["Transform"]["position"] = [7, 1.6, 0]
    alternate["components"]["Camera"]["primary"] = False
    scene["data"]["objects"] = [objects[0], camera, alternate, screen]
    guest = root / "Games/Trial"
    for folder in [guest, root]:
        (folder / "Scenes").mkdir(parents=True)
        shutil.copyfile(SOURCE / "Sandbox.rmproject", folder / "Trial.rmproject")
        if folder == root:
            parts["Script"] = dict(script="Scripts/Lua/Trial.lua", values={})
        (folder / "Scenes/Main.rmscene").write_text(json.dumps(scene), encoding="utf8")
    script = root / "Scripts/Lua/Trial.lua"
    script.parent.mkdir(parents=True)
    script.write_text(SCRIPT)
    ui = root / "Interfaces"
    ui.mkdir()
    (ui / "index.rml").write_text(PAGE)
    (ui / "live.rcss").write_text(STYLE)
    return script, ui


def process_sample(pid):
    # PROCESS_MEMORY_COUNTERS_EX reports private commit separately from resident working set.
    class Counters(ctypes.Structure):
        _fields_ = [("cb", wintypes.DWORD), ("faults", wintypes.DWORD),
                    ("working_set_and_quotas", ctypes.c_size_t * 8), ("private", ctypes.c_size_t)]

    kernel = ctypes.WinDLL("kernel32", use_last_error=True)
    kernel.OpenProcess.restype = wintypes.HANDLE
    handle = wintypes.HANDLE(kernel.OpenProcess(0x410, False, pid))
    if not handle:
        raise ctypes.WinError(ctypes.get_last_error())
    try:
        info = Counters()
        info.cb = ctypes.sizeof(info)
        handles = wintypes.DWORD()
        if not kernel.K32GetProcessMemoryInfo(handle, ctypes.byref(info), info.cb):
            raise ctypes.WinError(ctypes.get_last_error())
        if not kernel.GetProcessHandleCount(handle, ctypes.byref(handles)):
            raise ctypes.WinError(ctypes.get_last_error())
        return info.private, handles.value
    finally:
        kernel.CloseHandle(handle)


def exercise(pid, script, ui):
    def request(name, **params):
        return call(pid, name, params)

    deadline = time.monotonic() + 15
    while pid not in discover():
        if time.monotonic() >= deadline:
            raise TimeoutError("No bridge")
        time.sleep(.025)
    subprocess.run([sys.executable, "-B", str(ROOT / "Tools/check_live.py"), "--pid", str(pid), "--capture"], check=True)
    subprocess.run([sys.executable, "-B", str(ROOT / "Tools/live.py"), "--pid", str(pid), "get_status"], check=True)
    request("set_reload_mode", automatic=False)
    request("pause")
    assert len(request("list_worlds")["worlds"]) == 2
    display = request("list_scripts")["entities"][0]["guid"]
    assert request("inspect_component", guid=display, component="Metadata")["properties"]["name"] == "Display"
    targets = request("list_render_targets")["targets"]
    print("Targets", targets, flush=True)
    assert {"window", "document/0", "output/131072"} <= set(targets)
    for target in ["window", "output/131072"]:
        print(request("capture_screenshot", target=target), flush=True)

    for world in ["host", "guest"]:
        cameras = request("list_cameras", world=world)["cameras"]
        assert {c["primary"] for c in cameras} == {True, False}
        images = []
        for camera in cameras:
            result = request("capture_screenshot", target="camera", world=world, camera=camera["guid"])
            assert result["camera"] == camera["guid"] and result["world"] == world
            assert (result["width"], result["height"]) == (1280, 720)
            images.append(Path(result["path"]).read_bytes())
            print(result, flush=True)
        assert images[0] != images[1]
        assert request("list_cameras", world=world)["cameras"] == cameras
    assert set(request("list_render_targets")["targets"]) == set(targets)
    try:
        request("capture_screenshot", target="camera", camera=display)
        raise AssertionError("Accepted a non-camera entity")
    except RuntimeError as error:
        assert "not_found" in str(error)

    def capture():
        path = Path(request("capture_screenshot", target="document/0")["path"])
        print(path, flush=True)
        return path.read_bytes()

    def edit(path, source):
        tmp = path.with_suffix(".tmp")
        tmp.write_text(source)
        tmp.replace(path)
        result = request("reload_all_changed")["checks"]
        print(result, flush=True)
        assert sum(c["applied"] for c in result) > 0 and not any(c["failed"] for c in result)

    original = capture()
    edit(ui / "live.rcss", STYLE.replace("#168080", "#d77421"))
    assert original != capture()
    edit(ui / "index.rml", PAGE.replace('id="content"', 'id="content" style="margin-left:20px"'))
    edit(script, SCRIPT.replace("input accepted", "updated input accepted"))
    # Warm the allocator and bounded diagnostic queues before examining retained resources.
    samples = []
    baseline = request("get_profiler")
    for version in range(384):
        script.write_text(SCRIPT.replace("input accepted", "updated input accepted") + f"\n-- {version}\n")
        checks = request("reload_script")["checks"]
        assert sum(item["applied"] for item in checks) == 1 and not any(item["failed"] for item in checks)
        if (version+1) % 64 == 0:
            request("simulate_input", kind="key", control="F2", x=1)
            request("simulate_input", kind="reset")
            messages = request("get_logs")["entries"]
            heap = next(line["message"] for line in reversed(messages) if line["message"].startswith("live KiB"))
            samples.append((*process_sample(pid), float(heap.split()[-1])))
            print("reloads, private bytes, handles, Lua KiB", version+1, *samples[-1], flush=True)
    # These are noisy process-level observations. Flag sustained growth beyond the warm baseline.
    for index, tolerance in enumerate((16 * 1024 * 1024, 8, 32)):
        assert max(row[index] for row in samples[-2:]) <= samples[1][index] + tolerance, samples
    assert len(request("get_reload_history")["checks"]) == 64
    final = request("get_profiler")
    for key in ["textureBytes", "bufferBytes"]:
        assert baseline[key] == final[key], (baseline, final)
    print("384 reloads. GPU resources", final, flush=True)
    before = request("get_status")["updates"]
    request("simulate_input", kind="key", control="Space", x=1)
    assert request("get_status")["updates"] == before + 1
    request("simulate_input", kind="reset")
    logs = request("get_logs")["entries"]
    assert sum("updated input accepted" in line["message"] for line in logs) == 1, logs[-6:]
    errors = request("get_errors")["entries"]
    assert not errors, errors
    print("Live edit, reload, input, inspection and capture passed", flush=True)


def main():
    print("Existing instances", discover())
    folder = Path(tempfile.mkdtemp(prefix="LiveCycle-", dir=ROOT / "Build"))
    print(folder, flush=True)
    for file in [RUNTIME / "RetroModernRuntime.exe", *RUNTIME.glob("*.dll")]:
        shutil.copy2(file, folder)
    script, ui = fixture(folder / "Probe")
    startup = subprocess.STARTUPINFO()
    startup.dwFlags |= subprocess.STARTF_USESHOWWINDOW
    startup.wShowWindow = subprocess.SW_HIDE
    host = subprocess.Popen([folder / "RetroModernRuntime.exe", "--project", "Probe/Trial.rmproject",
                             "--profile-frames", "3000"], cwd=folder, startupinfo=startup, stdout=subprocess.DEVNULL)
    try:
        exercise(host.pid, script, ui)
    finally:
        if host.poll() is None and host.pid in discover():
            call(host.pid, "resume", {})
        exit_code = host.wait(timeout=90)
        assert exit_code == 0


if __name__ == "__main__":
    main()
