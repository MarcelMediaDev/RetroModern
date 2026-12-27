# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/table_sounds.py
#  Description: Build the ceramic chip, ticket printer and coin tray sounds for the Crazy Wheel betting table.
# ======================================================================================================================

"""Synthesize seven dry contact sounds. Use --stage for the Build rehearsal and --check to verify existing files."""

import argparse
import json
import uuid

import numpy as np

from foley import AUDIO, CASE, DETENT, PAWL, SPRING, band, clock, publish, strike, studio, wav


# Inharmonic modes of a broad clay disc, a thin metal token and the felt-covered deck.
CHIP = ((754, .34, .006), (1481, .61, .012), (2332, .51, .009), (4067, .44, .006), (5831, .21, .005))
BRASS = ((2304, .43, .047), (2568, .50, .066), (4372, .55, .054), (6819, .22, .028), (8347, .19, .021))
DECK = ((174, .85, .022), (312, .61, .014), (486, .30, .008), (981, .29, .007))


def grain(rng, t, hz, rise, decay):
    age = np.maximum(t, 0.)
    return band(rng, t, hz) * (1 - np.exp(-age/rise)) * np.exp(-age/decay)


def pick():
    rng = np.random.default_rng(865)
    t = clock(.129)
    # The edge lifts from the stack. The finger damps the second clink.
    flick = .37*grain(rng, t, 3100, .0003, .005) + .65*strike(rng, t, CHIP, 1.17)
    touch = .51*strike(rng, t-.026, CHIP, 1.06) + .21*strike(rng, t-.027, PAWL)
    return studio(flick + touch + .16*strike(rng, t, DECK))


def drop(rng, t):
    pitch = rng.uniform(.94, 1.06)
    # The chip lands on its rim before rocking over onto the felt.
    edge = strike(rng, t, CHIP, pitch) + .39*grain(rng, t, 2084, .0002, .002)
    flat = t - rng.uniform(.009, .016)
    thud = .84*strike(rng, flat, DECK, pitch, .25) + .49*strike(rng, flat, CHIP, pitch*.87)
    return edge + thud + .19*strike(rng, flat-.025, CHIP, pitch)


def land(group):
    rng = np.random.default_rng(7734 if group else 7735)
    t = clock(.288 if group else .164)
    times = (0., .037, .079, .128) if group else (0.,)
    return studio(sum(drop(rng, t-onset) for onset in times))


def undo():
    rng = np.random.default_rng(1207)
    t = clock(.203)
    slide = grain(rng, t, 987, .029, .041) * (1 + .15*band(rng, t, 73))
    hand = .43*strike(rng, t-.003, DECK, 1.1) + .32*strike(rng, t-.008, CHIP, .92)
    rim = .58*strike(rng, t-.091, CHIP, 1.17) + .28*strike(rng, t-.108, CHIP, .96)
    return studio(hand + .62*slide + rim)


def lock():
    rng = np.random.default_rng(757)
    t = clock(.378)
    # Paper crosses the guide, the platen bites and the bail lifts away.
    feed = .36*grain(rng, t, 1174, .031, .044) + .13*grain(rng, t, 3456, .024, .04)
    for offset in (.002, .018, .032, .047):
        feed += .18*strike(rng, t-offset, PAWL, .76)
    close = t-.081
    stamp = strike(rng, close, CASE, 1.14, .17) + .64*strike(rng, close+.002, DECK)
    stamp += .47*grain(rng, close, 1871, .0007, .007) + .48*strike(rng, close, DETENT, .83)
    release = .32*strike(rng, t-.152, SPRING, .85) + .34*strike(rng, t-.146, CASE)
    return studio(feed + stamp + release)


def pay():
    rng = np.random.default_rng(3588)
    t = clock(.815)
    # Scatter loose tokens with their own rebound intervals and tray resonance.
    result = .65*strike(rng, t, CASE) + .47*strike(rng, t-.016, DETENT)
    for onset in (.013, .049, .062, .108, .136, .197, .208, .254, .314, .397, .486):
        gain = rng.uniform(.65, 1.1) * np.exp(-onset*1.09)
        pitch = rng.uniform(.73, 1.18)
        contact = t - onset
        bounce = contact - rng.uniform(.021, .081)
        metal = strike(rng, contact, BRASS, pitch) + .38*strike(rng, bounce, BRASS, pitch)
        tray = .32*strike(rng, contact, DECK) + .26*strike(rng, bounce, CHIP)
        scrape = grain(rng, contact, 3705, .0002, .004)
        result += gain*(.59*metal + tray + .22*scrape)
    return studio(result)


def tick():
    rng = np.random.default_rng(2006)
    t = clock(.083)
    body = .35*strike(rng, t, DECK, 1.51) + .23*grain(rng, t, 1810, .00014, .004)
    return studio(body + strike(rng, t, PAWL, .91) + .32*strike(rng, t-.008, PAWL, .62))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--check', action='store_true')
    mode.add_argument('--replace', action='store_true')
    parser.add_argument('--stage', action='store_true')
    args = parser.parse_args()
    dest = AUDIO.parents[5] / 'Build/CrazyWheelStudioPreview/BetGame/Assets/Audio' if args.stage else AUDIO
    if not args.check:
        dest.mkdir(parents=True, exist_ok=True)
    clips = {'Pick': (pick(), .048), 'Land': (land(False), .064), 'Group': (land(True), .064),
             'Undo': (undo(), .051), 'Lock': (lock(), .068), 'Pay': (pay(), .070), 'Time': (tick(), .036)}
    for name, (signal, level) in clips.items():
        content = wav(signal, level)
        path = dest / ('Bet' + name + '.wav')
        uid = uuid.uuid5(uuid.NAMESPACE_URL, 'RetroModern/TNRF/Games/CrazyWheel/Assets/Audio/' + path.name).hex
        meta = dict(format='rm.meta', version=1,
                    data=dict(id=uid, importer='audio', importerVersion=1, settings={}, subAssets={}))
        publish(path.with_suffix('.wav.meta'), (json.dumps(meta, indent=2)+'\n').encode(), args.check)
        publish(path, content, args.check, args.replace)
        print(path.name, uid)


if __name__ == '__main__':
    main()
