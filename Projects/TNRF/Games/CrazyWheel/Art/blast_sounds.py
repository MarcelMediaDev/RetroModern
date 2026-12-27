# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/blast_sounds.py
#  Description: Build Blast Off's pneumatic doors, rocket exhaust and pyrotechnic reveal on the show effects bus.
# ======================================================================================================================

"""Run after blast_install.py. Pass --check for a deterministic read-only comparison."""

import argparse
import json
import uuid

import numpy as np

from foley import AUDIO, CASE, DETENT, DRUM, PAWL, RATE, band, clock, publish, strike, studio, wav
from table_sounds import DECK, grain


def airlock():
    rng = np.random.default_rng(78812)
    t = clock(.9)
    # Solenoid, a short escape of air, then rollers running into rubber stops.
    bolt = .50*strike(rng,t,DETENT,.76) + .70*strike(rng,t-.012,CASE,.82)
    hiss = .40*grain(rng,t-.024,1920,.018,.15) + .19*grain(rng,t-.046,4250,.032,.094)
    travel = np.sin(np.pi*np.clip((t-.054)/.74,0,1))
    wheel = (.24*band(rng,t,143,.46) + .09*band(rng,t,495,.65))*travel
    wheel *= 1+.17*np.sin(2*np.pi*(19*t+21*t*t))+.06*band(rng,t,71)
    finish = .95*strike(rng,t-.772,DRUM,.89) + .61*strike(rng,t-.789,CASE,.77)
    finish += .29*strike(rng,t-.794,PAWL,.78) + .13*grain(rng,t-.708,1240,.023,.06)
    return studio(bolt+hiss+wheel+finish)


def ignition():
    rng = np.random.default_rng(81744)
    t = clock(2)
    # Physical push, valve flare and the turbulent wake, with the bright
    # part of the plume dying away first to leave room for the ratchet.
    switch = .7*strike(rng,t,DECK,.92)+.44*strike(rng,t-.007,DETENT,.75)
    light = .48*grain(rng,t-.026,1790,.007,.14)+1.18*grain(rng,t-.047,101,.009,.18)
    age = np.maximum(0,t-.068)
    pressure = (1-np.exp(-age/.132))*np.exp(-age/.65)
    rumble = .89*band(rng,t,86,.43)+.54*band(rng,t,158,.58)+.29*band(rng,t,376,.54)
    flutter = .13*np.sin(2*np.pi*(22*age+17*age*age))+.17*band(rng,t,62,.38)
    rasp = .38*band(rng,t,962,.69)+.19*band(rng,t,2130,.82)
    thrust = (rumble+rasp*np.exp(-age/.62))*pressure*(1+flutter)
    return studio((switch+light+thrust)*np.clip((2-t)/.46,0,1))


def burst():
    rng = np.random.default_rng(82145)
    t = clock(1.6)
    # Three aerial shells open in sequence. Each cloud has its own grain
    # density, with the last sparse embers falling back into the room.
    mix = np.zeros_like(t)
    spark = clock(.056)
    for onset,level in ((.0,1.),(.205,.68),(.457,.87)):
        age = t-onset
        report = grain(rng,age,155,.002,.086)+.58*grain(rng,age,560,.001,.045)
        report += .34*grain(rng,age,2140,.0005,.019)+.22*grain(rng,age-.039,2920,.044,.18)
        mix += level*report
        for _ in range(53):
            delay = rng.uniform(.017,.95)**2
            i = round(RATE*(onset+.041+delay))
            snap = grain(rng,spark,rng.uniform(1500,4800),.00024,rng.uniform(.002,.009))
            snap += .36*grain(rng,spark,660,.00045,.014)
            mix[i:i+len(spark)] += level*np.exp(-delay/.48)*rng.uniform(.16,.61)*snap
    return studio(mix)


def install(check,replace):
    game = AUDIO.parents[1]
    scene = game/"Scenes/CrazyWheel.rmscene"
    doc = json.loads(scene.read_bytes())
    objects = doc["data"]["objects"]
    existing = {o["id"]:o for o in objects}
    refs = {}
    cues = (("Airlock",airlock,.056,.52),("Ignition",ignition,.061,.62),("Burst",burst,.052,.54))
    for name,make,level,volume in cues:
        path = AUDIO/f"Blast{name}.wav"
        uid = uuid.uuid5(uuid.NAMESPACE_URL,"RetroModern/TNRF/Games/CrazyWheel/Assets/Audio/"+path.name).hex
        meta = dict(format="rm.meta",version=1,
                    data=dict(id=uid,importer="audio",importerVersion=1,settings={},subAssets={}))
        publish(path.with_suffix(".wav.meta"),(json.dumps(meta,indent=2)+"\n").encode(),check)
        publish(path,wav(make(),level),check,replace)
        key = refs[name] = uuid.uuid5(uuid.NAMESPACE_URL,"tnrf/crazy-wheel/blast/sound/"+name).hex
        if key in existing:
            assert existing[key]["components"]["AudioSource"]["sound"] == uid
            continue
        objects.append(dict(id=key,parent=None,components=dict(
            Metadata=dict(name="Blast Off | "+name,active=True),
            Transform=dict(position=[0,0,0],rotation=[0,0,0,1],scale=[1,1,1]),
            AudioSource=dict(sound=uid,volume=volume,pitch=1,loop=False,playOnStart=False,
                             spatial=False,minDistance=1,maxDistance=25,bus="Effects"))))
    lua = game/"Scripts/Lua"
    header = (lua/"BlastRefs.lua").read_text(encoding="utf8").splitlines()[:8]
    header[5] = "--  File:        Projects/TNRF/Games/CrazyWheel/Scripts/Lua/BlastSounds.lua"
    header[6] = "--  Description: Blast Off foley sources generated by Art/blast_sounds.py."
    lines = header+["","return {"]+[f'    {k}="{v}",' for k,v in refs.items()]+["}",""]
    publish(lua/"BlastSounds.lua","\n".join(lines).encode(),check)
    if len(objects)!=len(existing):
        publish(scene,(json.dumps(doc,indent=2,ensure_ascii=False)+"\n").encode(),check,replace=True)
    print("Verified Blast Off effects and scene sources:",", ".join(refs))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--check",action="store_true")
    mode.add_argument("--replace",action="store_true",help="Replace generated WAVs while preserving their metadata.")
    args = parser.parse_args()
    install(args.check,args.replace)
