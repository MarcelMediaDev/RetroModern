# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-20
#  File:        Tools/check_live_match.py
#  Description: Checks cooldown replacement and state continuity in an embedded match.
# ======================================================================================================================

"""Exercise an actual High Street guest in a temporary copy, leaving the original match files untouched."""

from pathlib import Path
import shutil
import subprocess
import tempfile
import time

from check_live_cycle import ROOT, RUNTIME, fixture
from live import call, discover


def match_fixture(folder):
    script, _ = fixture(folder / "Probe")
    game = folder / "Probe/Games/HighStreet"
    source = ROOT / "Projects/TNRF/Games/HighStreet"
    for name in ("Assets", "Scenes", "Scripts"):
        shutil.copytree(source / name, game / name)
    shutil.copy2(source / "HighStreet.rmproject", game)
    host = script.read_text().replace('start("Trial")', 'start("HighStreet")')
    script.write_text(host.replace("self.ticks=self.ticks+1", """self.ticks=self.ticks+1
        rm.guest.focus(true)
        if rm.guest.running() and not self.sent then
            rm.guest.send("playArena",true)
            self.sent=true
        end"""))

    # Bring the first wave forward in the fixture so reload has to preserve active rigs.
    arena = game / "Scripts/Lua/Arena.lua"
    match = arena.with_name("Match.lua")
    match.write_text(match.read_text(encoding="utf8").replace("s.drill.nextSpawn=30,30", "s.drill.nextSpawn=0,0"),
                     encoding="utf8")
    update = "    Hud.update(self,dt)"
    source = arena.read_text(encoding="utf8")
    assert source.count(update) == 1
    arena.write_text(source.replace(update, update + """
    local lead=self.drill.pool[1]
    assert(lead.active and lead==self.drill.units[1] and lead.rig)
    print("MatchProbe",self.time,self.abilities.Q.duration,self.gold,self.camera.position.y,
          self.hud.revision or 0,lead.distance)
"""), encoding="utf8")
    return game / "Scripts/Lua/Definitions/Abilities.lua"


def main():
    print("Existing instances", discover())
    folder = Path(tempfile.mkdtemp(prefix="LiveMatch-", dir=ROOT / "Build"))
    print(folder, flush=True)
    for file in [RUNTIME / "RetroModernRuntime.exe", *RUNTIME.glob("*.dll")]:
        shutil.copy2(file, folder)
    ability = match_fixture(folder)
    original = ability.read_text(encoding="utf8")
    assert "Q=5," in original, "Update this regression test for the new baseline cooldown"
    startup = subprocess.STARTUPINFO()
    startup.dwFlags |= subprocess.STARTF_USESHOWWINDOW
    startup.wShowWindow = subprocess.SW_HIDE
    host = subprocess.Popen([folder / "RetroModernRuntime.exe", "--project", "Probe/Trial.rmproject",
                             "--profile-frames", "350"], cwd=folder, startupinfo=startup,
                            stdout=subprocess.DEVNULL)
    log = folder / "Logs/RetroModernRuntime.log"

    def observe(predicate):
        deadline = time.monotonic() + 45
        while host.poll() is None and time.monotonic() < deadline:
            if log.exists():
                rows = [line.split("\t") for line in log.read_text(encoding="utf8", errors="replace").splitlines()
                        if "MatchProbe\t" in line]
                for row in reversed(rows):
                    if len(row) == 7:
                        sample = tuple(map(float, row[1:]))
                        if predicate(sample):
                            return sample
            time.sleep(.05)
        raise TimeoutError(f"Missing completed match update. Check {log}")

    def send(name, **params):
        return call(host.pid, name, params)

    try:
        before = observe(lambda row: row[1] == 5)
        assert any(world["world"] == "guest" for world in send("list_worlds")["worlds"])
        send("set_reload_mode", automatic=False)
        print(send("capture_screenshot", target="output/131072"))
        ability.write_text(original.replace("Q=5,", "Q=3,"), encoding="utf8")
        checks = send("reload_configuration")["checks"]
        assert sum(c["applied"] for c in checks) == 1 and not any(c["failed"] for c in checks), checks
        after = observe(lambda row: row[1] == 3)
        assert before[1] == 5 and after[1] == 3 and after[0] > before[0] and after[2] == before[2], (before, after)
        print("Match time, cooldown and gold", before, after)
        print(send("capture_screenshot", target="output/131072"))
        errors = send("get_errors")["entries"]
        assert not errors, errors

        # Reject a broken dependency and prove the previous callbacks still finish frames.
        lua = ability.parent.parent
        combat = lua / "Combat.lua"
        source = combat.read_text(encoding="utf8")
        combat.write_text(source + "\nlocal = broken", encoding="utf8")
        checks = send("reload_script")["checks"]
        assert any(c["failed"] for c in checks) and not any(c["applied"] for c in checks), checks
        rejected = observe(lambda row: True)
        running = observe(lambda row: row[0] > rejected[0] and row[1] == 3)
        send("set_reload_mode", automatic=True)
        combat.write_text(source.replace("a.duration=cooldowns[k]", "a.duration=2*cooldowns[k]"), encoding="utf8")
        repaired = observe(lambda row: row[1] == 6)

        # Exercise both a direct behaviour swap and a shared presentation dependency.
        arena = lua / "Arena.lua"
        camera = arena.read_text(encoding="utf8").replace("height(self.cx)", "height(self.cx)+1", 1)
        arena.write_text(camera, encoding="utf8")
        moved = observe(lambda row: row[3] > repaired[3] + .9)
        hud = lua / "Hud.lua"
        view = hud.read_text(encoding="utf8").replace("function Hud.update(s,dt)",
                                                       "function Hud.update(s,dt)\n    s.hud.revision=1")
        hud.write_text(view, encoding="utf8")
        displayed = observe(lambda row: row[4] == 1)
        assert running[0] < repaired[0] < moved[0] < displayed[0]
        assert displayed[1:4] == moved[1:4] == (6, before[2], moved[3])
        assert running[5] < repaired[5] < moved[5] < displayed[5]
        print(send("capture_screenshot", target="output/131072"))
        print("After recovery, camera and HUD edits", repaired, moved, displayed)
    finally:
        exit_code = host.wait(timeout=90)
        assert exit_code == 0

    # Frame probes can evict the expected rejection from the bridge's rolling history.
    errors = [line for line in log.read_text(encoding="utf8", errors="replace").splitlines()
              if "[Error]" in line]
    assert len(errors) == 1 and "[Live] Lua reload rejected for Scripts/Lua/Combat.lua" in errors[0], errors


if __name__ == "__main__":
    main()
