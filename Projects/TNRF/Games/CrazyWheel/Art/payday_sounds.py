# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/payday_sounds.py
#  Description: Build the mechanical cues for Payday's multiplier machine and coin toss.
# ======================================================================================================================

"""Synthesize Payday's six one-shots. Use --stage for rehearsal assets and --check to verify existing files."""

import argparse
import json
import uuid

import numpy as np

from foley import AUDIO, CASE, DETENT, DRUM, PAWL, SPRING, band, clock, publish, strike, studio, wav
from table_sounds import BRASS, DECK, grain


# The broad token rings freely in the air. The pad damps its rim as soon as it lands.
TOKEN = ((1326, .44, .154), (2260, .53, .131), (2282, .24, .105), (3907, .35, .106),
         (5057, .31, .064), (7364, .15, .035))
MUTED = tuple((hz, amp, decay * .18) for hz, amp, decay in TOKEN)


def shuffle():
    rng = np.random.default_rng(1309)
    t = clock(1.8)
    # The rollers spin up together. The follower rides over each tooth, with a
    # slightly heavier strike once per revolution as the seam comes round.
    phase = 8*t + 5*t*t
    belt = .16*band(rng, t, 169, .47) + .08*band(rng, t, 470) + .047*band(rng, t, 1470)
    belt *= 1 + .13*np.sin(np.pi*phase/3)
    tap = clock(.062)
    for tooth, start in enumerate(np.flatnonzero(np.diff(np.floor(phase)))):
        edge = strike(rng, tap, PAWL, rng.uniform(.68, .86)) + .34*grain(rng, tap, 1750, .0002, .005)
        edge += .45*strike(rng, tap-.006, DETENT, .75)
        n = min(len(tap), len(t)-start)
        belt[start:start+n] += edge[:n] * (.74 if tooth % 6 == 0 else .53)
    ease = np.minimum(t/.055, 1) * np.minimum((1.8-t)/.045, 1)
    return studio(belt * ease * (.69 + .21*t))


def latch(blue):
    rng = np.random.default_rng(9201 if blue else 9200)
    t = clock(.32 if blue else .26)
    pitch = .84 if blue else 1.13
    # Short-throw catch on the red side, heavier carriage on the blue.
    tooth = .74*strike(rng, t, DETENT, pitch) + .44*grain(rng, t, 2270, .0003, .007)
    body = t - (.025 if blue else .015)
    stop = strike(rng, body, CASE, pitch, .15) + .74*strike(rng, body+.003, DECK, pitch)
    stop += .68*strike(rng, body, SPRING, pitch)
    return studio(tooth + stop + .38*strike(rng, body-(.052 if blue else .035), PAWL, pitch))


def launch():
    rng = np.random.default_rng(3604)
    t = clock(.67)
    # A valve opens, the piston hits its stop, then the free metal rim
    # alternately faces the listener and turns edge-on as the coin tumbles.
    air = .48*grain(rng, t, 1210, .004, .043) + .22*grain(rng, t-.012, 3590, .014, .076)
    piston = strike(rng, t, DRUM, 1.12, .34) + .71*strike(rng, t-.009, CASE, .97)
    flip = t-.017
    token = strike(rng, flip, TOKEN) * (.82 + .18*np.cos(2*np.pi*11*flip))
    return studio(air + piston + .82*token)


def land():
    rng = np.random.default_rng(1911)
    t = clock(.48)
    # First a corner hits the pad. The last few taps merge as the coin lies flat.
    pad = strike(rng, t, DECK, .87, .26) + .46*grain(rng, t, 910, .0004, .012)
    for n, onset in enumerate((0., .093, .155, .201, .236, .261, .279, .292, .301)):
        age = t - onset
        edge = .87*strike(rng, age, MUTED, .99 + .02*(n % 2))
        edge += .64*strike(rng, age-.003, DECK, 1.2) + .19*grain(rng, age, 3202, .0002, .008)
        pad += .76**n * edge
    return studio(pad)


def shine():
    rng = np.random.default_rng(6722)
    t = clock(.6)
    # A bright scattering of glancing contacts across the ridged edge.
    gleam = .13*grain(rng, t, 5017, .034, .057) + .29*strike(rng, t, SPRING)
    for onset in (0., .017, .052, .101, .124, .195):
        gleam += .52*strike(rng, t-onset, BRASS, rng.uniform(.89, 1.16))
    return studio(gleam + .62*strike(rng, t-.065, TOKEN, 1.16))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--check', action='store_true')
    mode.add_argument('--replace', action='store_true')
    parser.add_argument('--stage', action='store_true')
    args = parser.parse_args()
    dest = AUDIO.parents[5] / 'Build/CrazyWheelStudioPreview/PaydayAssets/Audio' if args.stage else AUDIO
    if not args.check:
        dest.mkdir(parents=True, exist_ok=True)
    clips = {'Shuffle': (shuffle(), .040), 'Red': (latch(False), .068), 'Blue': (latch(True), .068),
             'Launch': (launch(), .062), 'Land': (land(), .061), 'Shine': (shine(), .056)}
    for name, (signal, level) in clips.items():
        content = wav(signal, level)
        path = dest / ('Payday' + name + '.wav')
        uid = uuid.uuid5(uuid.NAMESPACE_URL, 'RetroModern/TNRF/Games/CrazyWheel/Assets/Audio/' + path.name).hex
        meta = dict(format='rm.meta', version=1,
                    data=dict(id=uid, importer='audio', importerVersion=1, settings={}, subAssets={}))
        publish(path.with_suffix('.wav.meta'), (json.dumps(meta, indent=2)+'\n').encode(), args.check)
        publish(path, content, args.check, args.replace)
        print(path.name, uid)


if __name__ == '__main__':
    main()
