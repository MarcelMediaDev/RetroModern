# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/broadcast_audio.py
#  Description: Install mastered show audio and verify the scene, source IDs and presenter timing sheet.
# ======================================================================================================================

"""Install with --install <AudioProduction>. Use --check without a production workspace."""

import argparse
import hashlib
import json
from pathlib import Path
import re
import uuid
import wave

from foley import AUDIO, publish

GAME = AUDIO.parents[1]
SCENE = GAME / "Scenes/CrazyWheel.rmscene"
BANK = GAME / "Scripts/Lua/AudioBank.lua"
SHEET = GAME / "Art/air_sheet.json"
# Preserve authored references on the wheel, reels, table, cabinet and hangar.
ORIGINAL = dict(spin="Bearing", grip="Pull", recoil="Recoil", settle="Settle",
                select="BetPick", chip1="BetLand", confirm="BetGroup", undo="BetUndo",
                timer="BetTime", close="BetLock", number1="BetPay", shuffle="PaydayShuffle",
                shutter1="PaydayRed", shutter2="PaydayBlue", flip="PaydayLaunch", coin="PaydayLand",
                payday_win="PaydayShine", doors="BlastAirlock", ignition="BlastIgnition", blast_win="BlastBurst")
for prefix, old, count in (("tick", "Peg", 6), ("reelMotor", "ReelMotor", 2),
                            ("reelTick", "ReelTick", 2), ("latch", "ReelStop", 2)):
    ORIGINAL.update({prefix + str(i): old + str(i) for i in range(1, count + 1)})
FOLDERS = {"fx": "Effects", "beds": "Music", "lines": "Voice"}
LOOPS = {"spin", "orbit", "reelMotor1", "reelMotor2"}


def encode(data):
    return (json.dumps(data, ensure_ascii=False, indent=2) + "\n").encode()


def guid(key):
    return uuid.uuid5(uuid.NAMESPACE_URL, "RetroModern/TNRF/Games/CrazyWheel/" + key).hex


def target(group, key):
    if group == "fx" and key in ORIGINAL:
        return AUDIO / (ORIGINAL[key] + ".wav")
    return AUDIO / FOLDERS[group] / (key + ".wav")


def inspect(path, group):
    with wave.open(str(path)) as sound:
        if (sound.getframerate(), sound.getsampwidth(), sound.getnchannels()) != (48000, 2, 1 if group == "lines" else 2):
            raise ValueError(f"Expected mastered 48 kHz PCM: {path}")
        n = sound.getnframes()
        if not n or len(sound.readframes(n)) != n * 2 * sound.getnchannels():
            raise ValueError(f"Truncated WAV: {path}")
    return dict(frames=n, sha256=hashlib.sha256(path.read_bytes()).hexdigest())


def collect(stage):
    manifest = {line["id"]: line for line in json.loads((stage / "manifest.json").read_bytes())}
    sheet = {}
    for group in FOLDERS:
        tracks = sheet[group] = {}
        for path in sorted((stage / group).glob("*.wav")):
            key = path.stem
            if not re.fullmatch(r"[A-Za-z0-9_-]+", key):
                raise ValueError(path)
            if group == "fx" and key == "reels":
                continue  # The engine drives two independent drums.
            track = tracks[key] = inspect(path, group)
            if group == "lines":
                track["text"] = manifest[key]["text"]
                if track["frames"] > manifest[key]["limit"] * 48000 + 1:
                    raise ValueError(f"Overruns speech slot: {key}")
    if len(sheet["lines"]) < 312 or set(sheet["beds"]) != {"wheel", "payday", "pink", "vault", "blast", "room"}:
        raise ValueError("Incomplete broadcast")
    if not set(ORIGINAL) <= sheet["fx"].keys() or len(sheet["fx"]) != 67:
        raise ValueError("Incomplete effects kit")
    return sheet


def new_source(group, key, sound):
    voice = group == "lines"
    bed = group == "beds"
    bus = "Voice" if voice else "Music" if bed and key != "room" else "Effects"
    source = dict(sound=sound, volume=1.0 if voice else 0.0 if bed else .85, pitch=1.0,
                  loop=bed or key in LOOPS, playOnStart=voice, spatial=False,
                  minDistance=1.0, maxDistance=25.0, bus=bus)
    return dict(id=guid("Show/" + group + "/" + key), parent=None, components=dict(
        Metadata=dict(name="On air | " + key, active=not voice),
        Transform=dict(position=[0, 0, 0], rotation=[0, 0, 0, 1], scale=[1, 1, 1]), AudioSource=source))


def install(stage):
    check = stage is None
    sheet = json.loads(SHEET.read_bytes()) if check else collect(stage)
    scene = json.loads(SCENE.read_bytes())
    objects = scene["data"]["objects"]
    sources = {c["AudioSource"]["sound"]: o for o in objects if "AudioSource" in (c := o["components"])}
    ids = {o["id"] for o in objects}
    bank = (Path(__file__).read_text(encoding="utf-8").splitlines()[:8])
    bank = ["--" + row[1:120] if row[2:3] not in "=-" else "-- " + row[2] * 117 for row in bank]
    bank[5] = "--  File:        Projects/TNRF/Games/CrazyWheel/Scripts/Lua/AudioBank.lua"
    bank[6] = "--  Description: Show source references and clip lengths generated by Art/broadcast_audio.py."
    bank.extend(["", "return {"])
    used = set()
    for group, tracks in sheet.items():
        bank.append("    " + group + "={")
        for key, info in tracks.items():
            path = target(group, key)
            if check:
                actual = inspect(path, group)
                if any(info[k] != v for k, v in actual.items()):
                    raise ValueError(f"Master changed: {key}")
            else:
                path.parent.mkdir(parents=True, exist_ok=True)
            meta = path.with_suffix(".wav.meta")
            legacy = group == "fx" and key in ORIGINAL
            if legacy:
                uid = json.loads(meta.read_bytes())["data"]["id"]
                obj = sources[uid]
                source = obj["components"]["AudioSource"]
                if source["loop"] != (key in LOOPS) or source["bus"] != "Effects" or source["playOnStart"]:
                    raise ValueError(f"Unexpected existing source: {key}")
            else:
                uid = guid(path.relative_to(GAME).as_posix())
                sidecar = dict(format="rm.meta", version=1, data=dict(id=uid, importer="audio", importerVersion=1,
                                                                     settings={}, subAssets={}))
                publish(meta, encode(sidecar), check)
                obj = new_source(group, key, uid)
                if uid in sources:
                    if sources[uid] != obj:
                        raise ValueError(f"Preserving authored changes to {key}")
                elif obj["id"] in ids or check:
                    raise ValueError(f"Missing or conflicting source: {key}")
                else:
                    objects.append(obj)
                    ids.add(obj["id"])
            if uid in used:
                raise ValueError(f"Duplicate sound: {key}")
            used.add(uid)
            if not check:
                publish(path, (stage / group / (key + ".wav")).read_bytes(), False, replace=True, broadcast=True)
            value = json.dumps(obj["id"])
            if group == "lines":
                value = '{guid=%s,duration=%.6f,text=%s}' % (value, info["frames"]/48000,
                                                             json.dumps(info["text"], ensure_ascii=False))
            bank.append('        ["%s"]=%s,' % (key, value))
        bank.append("    },")
    bank.extend(["}", ""])
    if len(ids) != len(objects) or len(used) != sum("AudioSource" in o["components"] for o in objects):
        raise ValueError("Duplicate or unexpected audio sources in studio")
    publish(BANK, "\n".join(bank).encode(), check, replace=True)
    if not check:
        publish(SHEET, encode(sheet), False, replace=True)
        publish(SCENE, encode(scene), False, replace=True)
    print("Crazy Wheel:", {group: len(tracks) for group, tracks in sheet.items()}, len(used), "sources")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--install", type=Path)
    mode.add_argument("--check", action="store_true")
    install(parser.parse_args().install)
