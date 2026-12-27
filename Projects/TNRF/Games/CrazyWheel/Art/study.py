# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/study.py
#  Description: Apply the approved Crazy Wheel finishes and preserve the coloured model alongside the clay.
# ======================================================================================================================

from pathlib import Path

import bpy


def enamel(name, colour, metal=0, rough=.4, emission=0):
    def linear(x):
        c = x/255
        return c/12.92 if c <= .04045 else ((c+.055)/1.055)**2.4

    rgb = tuple(linear(v) for v in bytes.fromhex(colour)) + (1,)
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = rgb
    if not mat.node_tree:
        mat.use_nodes = True
    inputs = mat.node_tree.nodes.get("Principled BSDF").inputs
    inputs["Base Color"].default_value = rgb
    inputs["Roughness"].default_value = rough
    inputs["Metallic"].default_value = metal
    inputs["Emission Color"].default_value = rgb
    inputs["Emission Strength"].default_value = emission
    return mat


def finish(obj, *materials):
    # The wedge and both plaques share their geometry across all the pockets.
    for slot, mat in zip(obj.material_slots, materials, strict=True):
        slot.link = 'OBJECT'
        slot.material = mat


def apply(scene, rotor):
    objects = scene.objects
    brass = enamel("Brass", "E9AA54", .83, .245)
    gilt = enamel("Gold leaf", "FFCB5A", .38, .3, .23)
    brown = enamel("Bronze", "A75416", .72, .29)
    dark = enamel("Black lacquer", "150D1A", .42, .26)
    shadow = enamel("Oxblood", "4A0B1A", .22)
    white = enamel("Ivory", "FFF9E8", .045, .35, .45)
    pearl = enamel("Marquee glass", "FFF0C7", .06, .27, 3.2)
    light = enamel("Rim light", "FFF2D2", .04, .31, .92)
    red = enamel("Ruby", "BD1128", .29, .24)
    steel = enamel("Nickel", "E5D3C4", .85, .21)
    trim = enamel("Wire", "825233", .6, .33)
    mount = enamel("Pin seat", "A77E5D", .91, .195)
    icons = {
        "Payday": (gilt, brown, white, white),
        "Blast Off": (gilt, white, red, enamel("Window", "135A9A", .15)),
        "Pink Slip": (enamel("Blush", "F78294"), gilt, white, red),
        "The Vault": (gilt, enamel("Door", "253545"), white, brown)
    }
    for o in objects:
        if o.type != 'MESH':
            continue
        if o.name.startswith("Clicker |"):
            finish(o, red if o.name.endswith("Blade") else
                   (steel if "screw" in o.name or "Spring" in o.name else brass))
        elif o.name.startswith("Hub |"):
            if o.name.endswith("medallion"):
                finish(o, red, enamel("Sunburst", "ED3235", .24), brass, dark)
            elif o.name.endswith("Bulbs"):
                finish(o, pearl, brass)
            elif o.name.endswith("Face"):
                finish(o, gilt if "CRAZY" in o.name else white, brown)
            elif o.name.endswith("Shadow"):
                finish(o, shadow)
            else:
                finish(o, gilt)
        elif o.name == "Seamless":
            finish(o, enamel("Backdrop", "281E33", 0, .76))
        elif o.name == "Diffuser":
            finish(o, light)
        elif o.name in ("Plinth","Front shoe","Fixed rim","Inner race","Header","Base cap"):
            finish(o, brass)
        elif not o.parent or o.parent == rotor:
            finish(o, dark)

    palette = {
        "1": ("91D5E4", "163C50"), "2": ("FFB623", "593825"),
        "5": ("F9ACBD", "753350"), "10": ("AA9CE3", "372D62"),
        "Payday": ("1446AB", "0F235F"), "Pink Slip": ("C91782", "701749"),
        "The Vault": ("00865C", "004438"), "Blast Off": ("E81F37", "802134")
    }
    paints = {k: (enamel(k+" paint", a, .05, .48, .25), enamel(k+" inset", b, .23, .4))
              for k, (a,b) in palette.items()}
    for sector in rotor.children:
        if sector.type != 'EMPTY':
            continue
        kind = sector.name.split('/')[-1].strip()
        panel, inset = paints[kind]
        for part in sector.children:
            name = part.data.name
            if name == "Wedge":
                finish(part, panel)
            elif name == "Pin backing":
                finish(part, mount)
            elif name in icons:
                finish(part, *icons[name])
            elif name == "Mushroom pin":
                finish(part, steel)
            elif name == "Fine divider":
                finish(part, trim)
            elif name == "Ticket edge":
                finish(part, brass if kind.isdigit() else gilt)
            elif name == "Ticket face" or name.startswith("Keyline"):
                finish(part, inset)
            elif name.startswith("Ink"):
                finish(part, gilt)
            else:
                finish(part, white)

    scene.view_settings.look = 'None'
    scene.view_settings.view_transform = 'Standard'
    scene.view_settings.exposure = -.58
    objects["Bounce"].data.energy = 230
    objects["Bounce"].data.color = (.92, .96, 1)


def save_copy(path):
    """Keep the source maquette and any subsequent hand edits intact."""
    temp = path.with_suffix(".work.blend")
    if path.exists() or temp.exists():
        raise FileExistsError(f"Choose a fresh output folder before rebuilding {path.name}.")
    bpy.context.preferences.filepaths.file_preview_type = 'NONE'
    result = bpy.ops.wm.save_as_mainfile(filepath=str(temp), compress=True, copy=True)
    if 'FINISHED' not in result:
        raise RuntimeError(f"Failed to save {path.name}.")
    temp.rename(path)


def save_colour(scene, rotor, folder):
    apply(scene, rotor)
    # Match the approved front render even when the builder last rendered the clicker.
    scene.frame_set(1)
    scene.camera = scene.objects["01   Broadcast"]
    scene.render.resolution_x = scene.render.resolution_y = 1440
    scene.render.filepath = "//Review/"
    save_copy(folder / "CrazyWheel-Colour.blend")


if __name__ == "__main__":
    if not bpy.app.background:
        raise RuntimeError("Run this finish pass in background Blender only.")
    art = Path(__file__).resolve().parent
    bpy.ops.wm.open_mainfile(filepath=str(art / "CrazyWheel-Clay.blend"))
    scene = bpy.context.scene
    save_colour(scene, scene.objects["SPIN   /   clockwise Y"], art)
