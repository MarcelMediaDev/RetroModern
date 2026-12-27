# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/foley.py
#  Description: Synthesise Crazy Wheel's mechanical sounds offline and check their source files and import sidecars.
# ======================================================================================================================

"""Create missing wheel and reel sounds with NumPy. Use --check for a read-only comparison."""

import argparse
import io
import json
from pathlib import Path
import tempfile
import uuid
import wave

import numpy as np


RATE = 48000
AUDIO = Path(__file__).resolve().parents[1] / "Assets" / "Audio"

# Frequency in Hz, relative amplitude and decay time in seconds. The blade,
# the pin and the hollow drum pass different parts of the same impact.
BLADE = ((438, .41, .010), (862, .81, .007), (1894, .63, .005), (3290, .33, .003))
PIN = ((2370, .30, .014), (4163, .36, .008), (6574, .17, .006), (8189, .10, .003))
DRUM = ((86, .67, .046), (141, .62, .030), (228, .38, .025), (381, .29, .017), (647, .14, .010))
SPRING = ((695, .28, .018), (1417, .34, .027), (1444, .23, .022), (3105, .15, .014), (5251, .12, .009))

# The two narrow reels share a sheet-metal enclosure. The drive pawl has a
# light, dry contact while the locking bar excites the entire steel housing.
PAWL = ((614, .41, .005), (1280, .76, .004), (2122, .57, .003), (3848, .36, .002))
DETENT = ((1358, .49, .016), (2013, .31, .009), (3511, .36, .013), (5912, .13, .006))
CASE = ((113, .91, .039), (204, .69, .031), (317, .54, .022), (522, .33, .026), (909, .18, .024))


def clock(seconds):
    return np.arange(round(seconds * RATE)) / RATE


def rms(x):
    return np.sqrt(np.mean(x * x))


def band(rng, t, centre, octaves=.75):
    """Periodic surface grain with a broad peak centred on one frequency."""
    frequencies = np.fft.rfftfreq(len(t), 1 / RATE)
    weights = np.exp(-.5 * (np.log2(np.maximum(frequencies, 1.) / centre) / octaves) ** 2)
    weights[frequencies < 40] = 0
    x = np.fft.irfft(np.fft.rfft(rng.standard_normal(len(t))) * weights, n=len(t))
    return x / rms(x)


def strike(rng, t, modes, pitch=1., relax=0.):
    """Excite a material at t=0. Slight differences in contact change modes and damping."""
    age = np.maximum(t, 0.)
    phase = 2 * np.pi * pitch * (age + relax * .014 * (1. - np.exp(-age / .014)))
    result = np.zeros_like(t)
    for hz, level, decay in modes:
        wavelet = np.sin(phase * hz * rng.uniform(.994, 1.006))
        result += level * rng.uniform(.74, 1.23) * wavelet * np.exp(-age / (decay * rng.uniform(.88, 1.11)))
    return result * (1. - np.exp(-age / .00018))


def studio(x):
    # Short reflections from the housing, floor and set. Leave a dry attack.
    reflected = np.convolve(x, [.1, .25, .3, .25, .1], mode="same")
    for delay, gain in ((.0036, .16), (.0077, -.12), (.0134, .09), (.0221, .057), (.0328, -.028)):
        n = round(delay * RATE)
        x[n:] += reflected[:-n] * gain
    # Roll off subsonic pressure below 40 Hz before mixing adjacent impacts.
    low = np.exp(-2 * np.pi * 40 * clock(.032))
    x -= np.convolve(x, low / low.sum())[:len(x)]
    x[-480:] *= np.linspace(1., 0., 480)
    return x


def peg(take):
    rng = np.random.default_rng(1930 + take)
    t = clock(.112)
    pitch = rng.uniform(.962, 1.038)
    flex = strike(rng, t, BLADE, pitch)
    pin = strike(rng, t, PIN, rng.uniform(.985, 1.015))
    scrape = band(rng, t, 3420) * np.exp(-t / .0023) * (1. - np.exp(-t / .00008))
    bounce = strike(rng, t - rng.uniform(.0021, .0042), BLADE, pitch)
    return studio(flex + pin + .48 * scrape + .18 * bounce + .12 * strike(rng, t, DRUM))


def pull():
    rng = np.random.default_rng(176)
    t = clock(.432)
    # A hand closing around the rim, followed by a brief scuff as the load shifts.
    grip = strike(rng, t, DRUM, .98, .15) + .44 * strike(rng, t - .029, DRUM, .93)
    pressure = np.sin(np.pi * np.minimum(t / .335, 1.)) ** 2
    friction = .23 * band(rng, t, 308) + .09 * band(rng, t, 1370)
    scuff = pressure * friction * (1. + .33 * band(rng, t, 59, .4))
    return studio(grip + scuff + .18 * strike(rng, t - .176, DRUM, 1.12))


def recoil():
    rng = np.random.default_rng(264)
    t = clock(.174)
    pivot = .38 * strike(rng, t, BLADE, .76)
    wire = strike(rng, t, SPRING, relax=.037) + .23 * strike(rng, t - .016, SPRING, .98)
    return studio(pivot + wire + .19 * band(rng, t, 2690) * np.exp(-t / .005) * np.minimum(t / .0002, 1.))


def settle():
    rng = np.random.default_rng(924)
    t = clock(.336)
    # The last contact transfers the load to the housing. Two progressively
    # softer taps follow as the blade comes back against the stop.
    catch = strike(rng, t, BLADE, .87) + strike(rng, t, PIN) + .89 * strike(rng, t, DRUM)
    stop = .41 * strike(rng, t - .024, BLADE, .81) + .47 * strike(rng, t - .024, SPRING)
    return studio(catch + stop + .19 * strike(rng, t - .066, BLADE, .85))


def bearing():
    rng = np.random.default_rng(308)
    t = clock(2.56)
    # All modulation completes whole cycles across the buffer. The noise
    # bands are circular too, so the loop plays through the seam at full level.
    phase = 2 * np.pi * np.arange(len(t)) / len(t)
    load = 1. + .13 * np.sin(phase * 3) + .08 * np.sin(phase * 7 + .8)
    race = .74 * band(rng, t, 109, .38) + .38 * band(rng, t, 216, .50)
    texture = .20 * band(rng, t, 512) + .067 * band(rng, t, 1560)
    grit = 1. + .22 * np.sin(phase * 31) + .18 * band(rng, t, 71, .47)
    x = load * (race + texture * grit)
    # Start and stop the loop near a quiet zero crossing without fading a dip into every turn.
    seam = np.argmin(np.abs(x) + np.abs(np.roll(x, 1)))
    return np.roll(x, -seam)


def reel_motor(side):
    rng = np.random.default_rng(541 + side)
    t = clock((1.84, 2.04)[side])
    # Whole turns of the shaft in each take. Loading the tooth flank varies
    # the gear whine a little, keeping it attached to the rolling paper noise.
    phase = 2 * np.pi * (5 + side) * np.arange(len(t)) / len(t)
    belt = 1 + .12 * np.sin(phase) + .05 * np.sin(phase * 2 + .37)
    axle = .68 * band(rng, t, (158, 181)[side], .40) + .32 * band(rng, t, 296, .32)
    mesh = phase * (89 - side * 12) + .55 * np.sin(phase) + .15 * np.cos(phase * 4)
    teeth = .29 * np.sin(mesh) + .12 * np.sin(2 * mesh + .32)
    paper = .24 * band(rng, t, 723, .68) + .077 * band(rng, t, 2180)
    x = belt * (axle + teeth + paper * (1 + .16 * np.cos(mesh) + .2 * band(rng, t, 84)))
    x -= x.mean()
    # Pick a quiet join, with the surrounding ten milliseconds on each
    # side at normal level so the same sample can repeat under pitch bends.
    energy = np.cumsum(np.pad(x * x, (481, 479), mode="wrap"))
    local = np.sqrt((energy[960:] - energy[:-960]) / 960) / rms(x)
    error = np.abs(x) + np.abs(np.roll(x, 1))
    seam = np.argmin(np.where(np.abs(local - 1) < .16, error, np.inf))
    return np.roll(x, -seam)


def reel_tick(side):
    rng = np.random.default_rng(649 + side)
    t = clock(.054)
    pitch = (1.09, .91)[side]
    # The small tongue slides over one tooth and springs into the notch.
    flick = band(rng, t, 2480) * np.exp(-t / .0016) * np.minimum(t / .00013, 1.)
    contact = strike(rng, t, PAWL, pitch, .042)
    tap = strike(rng, t - (.0037 + .001 * side), DETENT, pitch)
    return studio(contact + .27 * flick + .32 * tap + .13 * strike(rng, t, CASE, pitch))


def reel_stop(side):
    rng = np.random.default_rng(770 + side)
    t = clock((.239, .294)[side])
    pitch = (1.07, .89)[side]
    # The arm drops first, followed by the weight of the cylinder landing
    # in the brake. The right reel seats more heavily and rebounds later.
    seat = t - (.012, .017)[side]
    rebound = t - (.036, .052)[side]
    bolt = strike(rng, t, PAWL, pitch) + .62 * strike(rng, t, DETENT, pitch)
    brake = band(rng, t, 1730) * np.minimum(t / .001, 1.) * np.exp(-t / .009)
    body = strike(rng, seat, CASE, pitch, .21) + .59 * strike(rng, seat, DRUM, pitch)
    lock = .51 * strike(rng, seat, DETENT, pitch) + .45 * strike(rng, seat, SPRING, pitch)
    bounce = strike(rng, rebound, PAWL, pitch) + .45 * strike(rng, rebound, CASE, pitch)
    return studio(.79 * bolt + .31 * brake + body + lock + .31 * bounce)


def wav(signal, level, loop=False):
    # Match energy across strikes and leave headroom for overlapping transients.
    x = np.tanh(signal * (level / rms(signal)))
    x *= min(1., .66 / np.max(np.abs(x)))
    samples = np.rint(x * 32767)
    if not .9 * level <= rms(samples) / 32767 <= 1.01 * level or abs(samples.mean()) > 8:
        raise ValueError("Check cue level or DC offset")
    if loop:
        seam = np.concatenate((samples[-480:], samples[:480]))
        if abs(samples[-1] - samples[0]) > 4 or not .8 <= rms(seam) / rms(samples) <= 1.25:
            raise ValueError("Check the level at the bearing loop seam")
    elif samples[0] != 0 or samples[-1] != 0:
        raise ValueError("Impact needs a clean onset and tail")
    output = io.BytesIO()
    with wave.open(output, "wb") as stream:
        stream.setparams((1, 2, RATE, 0, "NONE", ""))
        stream.writeframes(samples.astype("<i2").tobytes())
    return output.getvalue()


def publish(path, content, check, replace=False, *, broadcast=False):
    if path.exists():
        current = path.read_bytes()
        if current == content or (path.suffix == ".meta" and json.loads(current) == json.loads(content)):
            return
        if not broadcast and path.parent == AUDIO and path.suffix == ".wav" and (AUDIO / "Music/wheel.wav").exists():
            raise ValueError("The rehearsal sounds have been retired. Use broadcast_audio.py for the live mix.")
        if not replace:
            raise ValueError(f"Existing file differs, preserving {path}")
    if check:
        raise ValueError(f"Missing or changed file: {path}")
    temp = tempfile.NamedTemporaryFile(dir=path.parent, delete=False)
    try:
        with temp:
            temp.write(content)
        Path(temp.name).replace(path)
    finally:
        Path(temp.name).unlink(missing_ok=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--check", action="store_true", help="Verify the current assets without writing.")
    mode.add_argument("--replace", action="store_true", help="Replace changed WAV files, preserving metadata.")
    parser.add_argument("--stage-reels", action="store_true", help="Use the separate Build rehearsal for reels only.")
    args = parser.parse_args()
    destination = AUDIO
    sounds = {}
    if args.stage_reels:
        destination = AUDIO.parents[5] / "Build/CrazyWheelStudioPreview/ReelAssets/Audio"
    else:
        sounds.update({f"Peg{i}": wav(peg(i), .056) for i in range(1, 7)})
        sounds.update(Pull=wav(pull(), .080), Recoil=wav(recoil(), .047),
                      Settle=wav(settle(), .071), Bearing=wav(bearing(), .060, loop=True))
    for side in (0, 1):
        sounds[f"ReelMotor{side+1}"] = wav(reel_motor(side), .046, loop=True)
        sounds[f"ReelTick{side+1}"] = wav(reel_tick(side), .041)
        sounds[f"ReelStop{side+1}"] = wav(reel_stop(side), .071)
    if not args.check:
        destination.mkdir(parents=True, exist_ok=True)
    for name, content in sounds.items():
        path = destination / (name + ".wav")
        uid = uuid.uuid5(uuid.NAMESPACE_URL, "RetroModern/TNRF/Games/CrazyWheel/Assets/Audio/" + path.name).hex
        meta = dict(format="rm.meta", version=1,
                    data=dict(id=uid, importer="audio", importerVersion=1, settings={}, subAssets={}))
        publish(path.with_suffix(".wav.meta"), (json.dumps(meta, indent=2) + "\n").encode(), args.check)
        publish(path, content, args.check, args.replace)
        print(name, uid)


if __name__ == "__main__":
    main()
