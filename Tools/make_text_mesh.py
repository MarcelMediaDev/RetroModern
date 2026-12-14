# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-14
#  File:        Tools/make_text_mesh.py
#  Description: Turns lettering from a local font into a closed, extruded OBJ mesh for art authoring.
# ======================================================================================================================

"""Bake mesh lettering with Pillow. The OBJ faces the positive Z axis."""

import argparse
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont


def runs(values):
    start = None
    for index, filled in enumerate([*values, False]):
        if filled and start is None:
            start = index
        elif not filled and start is not None:
            yield start, index
            start = None


def rectangles(rows):
    active = {}
    for y, row in enumerate([*rows, []]):
        spans = set(runs(row))
        for span in sorted(active.keys() - spans):
            yield *span, active.pop(span), y
        for span in sorted(spans - active.keys()):
            active[span] = y


def make_mesh(text, font_path, resolution, depth):
    font = ImageFont.truetype(str(font_path), resolution)
    left, top, right, bottom = font.getbbox(text)
    if left >= right or top >= bottom:
        raise ValueError("The text must have visible glyphs.")
    mask = Image.new("L", (right - left, bottom - top))
    ImageDraw.Draw(mask).text((-left, -top), text, font=font, fill=255)
    width, height = mask.size
    pixels = list(mask.tobytes())
    rows = [[value >= 128 for value in pixels[y * width:(y + 1) * width]] for y in range(height)]
    vertices = {}
    faces = []

    def quad(corners):
        points = []
        for x, y, z in corners:
            point = ((x - width / 2) / height, (height / 2 - y) / height, z)
            points.append(vertices.setdefault(point, len(vertices) + 1))
        faces.append(points)

    for left, right, top, bottom in rectangles(rows):
        quad([(left, bottom, 0), (right, bottom, 0), (right, top, 0), (left, top, 0)])
        quad([(left, top, -depth), (right, top, -depth), (right, bottom, -depth), (left, bottom, -depth)])

    empty = [False] * width
    for y, (above, below) in enumerate(zip([empty, *rows], [*rows, empty])):
        for left, right in runs([b and not a for a, b in zip(above, below)]):
            quad([(left, y, 0), (right, y, 0), (right, y, -depth), (left, y, -depth)])
        for left, right in runs([a and not b for a, b in zip(above, below)]):
            quad([(right, y, 0), (left, y, 0), (left, y, -depth), (right, y, -depth)])

    columns = [list(column) for column in zip(*rows)]
    empty = [False] * height
    for x, (left, right) in enumerate(zip([empty, *columns], [*columns, empty])):
        for top, bottom in runs([r and not l for l, r in zip(left, right)]):
            quad([(x, top, 0), (x, bottom, 0), (x, bottom, -depth), (x, top, -depth)])
        for top, bottom in runs([l and not r for l, r in zip(left, right)]):
            quad([(x, bottom, 0), (x, top, 0), (x, top, -depth), (x, bottom, -depth)])

    if not faces:
        raise ValueError("The chosen font and resolution produce no visible pixels.")
    lines = ["# Extruded lettering", "o Lettering"]
    lines.extend(f"v {x:.6f} {y:.6f} {z:.6f}" for x, y, z in vertices)
    lines.extend(f"f {a} {b} {c} {d}" for a, b, c, d in faces)
    return "\n".join(lines) + "\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("text")
    parser.add_argument("font", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--resolution", type=int, default=48, help="Font size in pixels before extrusion")
    parser.add_argument("--depth", type=float, default=0.18, help="Depth relative to the final lettering height")
    args = parser.parse_args()
    if not 8 <= args.resolution <= 256 or not 0 < args.depth <= 2:
        parser.error("Use a resolution of 8–256 and a depth above 0 and up to 2.")
    try:
        mesh = make_mesh(args.text, args.font, args.resolution, args.depth)
        args.output.write_text(mesh, encoding="ascii", newline="\n")
    except (OSError, ValueError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
