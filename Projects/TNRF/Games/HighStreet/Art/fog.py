# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-20
#  File:        Projects/TNRF/Games/HighStreet/Art/fog.py
#  Description: Install a feathered world visibility layer below the arena HUD.
# ======================================================================================================================

import io
import json
import math
import runpy
from pathlib import Path

from PIL import Image

root = Path(__file__).resolve().parent
packed = runpy.run_path(str(root / 'packed.py'))
guid, save = packed['guid'], packed['save']
canvas = guid('sight')
texture = guid('Match/Sight.png')


def mask():
    # Fog.lua overlaps three tiles per axis. Split optical depth, rather than alpha,
    # so uniformly dark terrain has no grid lines after source-over blending.
    size = 64
    weights = [math.cos(math.pi * ((i + .5) / size - .5)) ** 2 for i in range(size)]
    image = Image.new('RGBA', (size, size))
    image.putdata([(255, 255, 255, round(255 * (1 - .46 ** (x * y))))
                   for y in weights for x in weights])
    stream = io.BytesIO()
    image.save(stream, format='PNG')
    return stream.getvalue()


def nodes():
    transform = dict(position=[0, 0, 0], rotation=[0, 0, 0, 1], scale=[1, 1, 1])
    yield dict(id=canvas, parent=None, components=dict(
        Metadata=dict(name='Sight', active=True), Transform=transform,
        UiCanvas=dict(scaleMode='FitScreen', referenceHeight=720, sortOrder=-20, interactionPrompt=False)))
    for row in range(13):
        for column in range(21):
            slot = row * 21 + column
            yield dict(id=canvas[:-3] + f'{slot:03x}', parent=canvas, components=dict(
                Metadata=dict(name=f'Mist {column} {row}', active=False), Transform=transform,
                UiRect=dict(anchorX=column / 20, anchorY=row / 12, pivotX=.5, pivotY=.5,
                            x=0, y=0, width=128, height=120, stretch=False),
                UiImage=dict(texture=texture, smooth=True, tint=[.0015, .005, .014], opacity=0)))


def install():
    target = root.parent / 'Assets/Match/Sight.png'
    sidecar = target.with_suffix('.png.meta')
    if not sidecar.exists():
        save(sidecar, dict(format='rm.meta', version=1, data=dict(
            id=texture, importer='texture', importerVersion=1, settings=dict(srgb=False), subAssets={})))
    assert json.loads(sidecar.read_bytes())['data']['id'] == texture
    save(target, mask())
    scene = root.parent / 'Scenes/HighStreet.rmscene'
    raw = scene.read_bytes()
    existing = {o['id']: o for o in json.loads(raw)['data']['objects']}
    additions = [o for o in nodes() if o['id'] not in existing]
    if not additions:
        return
    # Preserve the exact original scene text and all hand-authored overrides.
    at = raw.rindex(b']')
    at = len(raw[:at].rstrip())
    newline = b'\r\n' if b'\r\n' in raw else b'\n'
    fragment = b''.join(b',' + newline + b'      ' + json.dumps(o, separators=(',', ':')).encode()
                        for o in additions)
    output = raw[:at] + fragment + raw[at:]
    assert len(json.loads(output)['data']['objects']) == len(existing) + len(additions)
    assert scene.read_bytes() == raw, 'Concurrent scene edit'
    save(scene, output)


if __name__ == '__main__':
    install()
