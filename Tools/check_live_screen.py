# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-20
#  File:        Tools/check_live_screen.py
#  Description: Checks live desktop fragment and font replacement in a running document.
# ======================================================================================================================

"""Exercise real desktop templates and fonts in a disposable project and verify rendered PNGs."""

from pathlib import Path
import shutil
import subprocess
import tempfile
import time

from check_live_cycle import ROOT, RUNTIME, fixture
from live import call, discover

SOURCE = ROOT / "Projects/TNRF"
CONTROLLER = """local view=require("DeskView")
return {
    onStart=function(self)
        assert(rm.screen.open(self.gameObject,"index.rml",320,180))
    end,
    onUpdate=function(self)
        if view.load() then
            assert(rm.screen.show(self.gameObject,view.html("blank",{badge="ready"})))
            print("template rendered",rm.screen.templateRevision())
        end
    end
}"""


def exercise(pid, blank, font):
    def request(name, **args):
        return call(pid, name, args)

    def capture():
        reply = request("capture_screenshot", target="document/0")
        path = Path(reply["path"])
        print(path, flush=True)
        return path.read_bytes()

    deadline = time.monotonic() + 20
    while pid not in discover() or "document/0" not in request("list_render_targets")["targets"]:
        if time.monotonic() > deadline:
            raise TimeoutError("No rendered desktop")
        time.sleep(.05)
    request("set_reload_mode", automatic=False)
    request("pause")

    def replace(path, content, reject=False):
        temp = path.with_suffix(".tmp")
        temp.write_bytes(content)
        temp.replace(path)
        checks = request("reload_ui")["checks"]
        assert any(check["failed"] for check in checks) == reject, checks
        if not reject:
            assert any(check["applied"] for check in checks), checks
        request("step_frame")
        return capture()

    initial = capture()
    edited = blank.read_bytes().replace(b"DisplayPort 1", b"Live desktop")
    current = replace(blank, edited)
    assert current != initial, request("get_logs")["entries"][-10:]
    assert replace(blank, edited.replace(b"{badge}", b"{unsupported}")) == current
    assert replace(blank, edited) == current
    assert not request("get_errors")["entries"]
    original = font.read_bytes()
    bold = replace(font, (SOURCE / "Interfaces/Fonts/Lato-Bold.ttf").read_bytes())
    assert bold != current
    assert replace(font, b"broken", reject=True) == bold
    assert replace(font, original) == current
    print("Desktop template, rollback, font replacement and restoration passed")


def main():
    print("Existing instances", discover())
    folder = Path(tempfile.mkdtemp(prefix="LiveScreen-", dir=ROOT / "Build"))
    print(folder, flush=True)
    for file in [RUNTIME / "RetroModernRuntime.exe", *RUNTIME.glob("*.dll")]:
        shutil.copy2(file, folder)
    script, ui = fixture(folder / "Probe")
    script.write_text(CONTROLLER)
    shutil.copy2(SOURCE / "Scripts/Lua/DeskView.lua", script.parent)
    (ui / "Desktop").mkdir()
    for path in (SOURCE / "Interfaces/Desktop").glob("*.html"):
        shutil.copy2(path, ui / "Desktop")
    (ui / "Fonts").mkdir()
    font = ui / "Fonts/Lato-Regular.ttf"
    shutil.copy2(SOURCE / "Interfaces/Fonts/Lato-Regular.ttf", font)
    (ui / "live.rcss").write_text(
        "body { font-family: Lato; font-size: 24px; color: #ffffff; background-color: #103453; }"
        ".luInput {display:block; margin: 32px;}")
    startup = subprocess.STARTUPINFO()
    startup.dwFlags |= subprocess.STARTF_USESHOWWINDOW
    startup.wShowWindow = subprocess.SW_HIDE
    host = subprocess.Popen([folder / "RetroModernRuntime.exe", "--project", "Probe/Trial.rmproject",
                             "--profile-frames", "1500"], cwd=folder, startupinfo=startup,
                            stdout=subprocess.DEVNULL)
    try:
        exercise(host.pid, ui / "Desktop/blank.html", font)
    finally:
        if host.poll() is None and host.pid in discover():
            call(host.pid, "resume", {})
        exit_code = host.wait(timeout=90)
        assert exit_code == 0


if __name__ == "__main__":
    main()
