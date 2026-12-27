# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/studio_finish_install.py
#  Description: Assign the studio atlas to the draw groups carrying painted UVs, retaining each original shader.
# ======================================================================================================================

"""Run after exporting both Studio.glb and CrazyWheel.glb from the finished studio."""

from hashlib import sha256
import json
from pathlib import Path
import uuid

from table import encode, put


GAME = Path(__file__).resolve().parents[1]
PREVIEW = GAME.parents[3] / "Build/CrazyWheelStudioPreview"
ASSETS = GAME / "Assets"
TEXTURE = ASSETS / "Textures/StudioFinish.png"
SCENE = GAME / "Scenes/CrazyWheel.rmscene"

# Use the original shader and culling flags for each batch. In particular,
# never replace Marquee globally. The screens and lamp chases also use it.
GROUPS = {
    "Studio": {
        "Marquee": ("Set", "Loft", "Reels", "BlastFront", "BlastBack"),
    },
    "CrazyWheel": {
        "Enamel": ("Housing", "Logo", "Rotor"),
        "Polish": ("Blade", "HousingMetal", "LogoMetal", "RotorMetal"),
    },
}


def metadata(path):
    return json.loads(path.with_name(path.name + ".meta").read_bytes())["data"]


def identity(path, importer, settings, pending):
    sidecar = path.with_name(path.name + ".meta")
    if sidecar.exists():
        data = metadata(path)
        if data["importer"] != importer or data["settings"] != settings:
            raise ValueError(f"Unexpected import settings in {sidecar}")
        return data["id"]
    if path != TEXTURE and path.exists():
        raise FileNotFoundError(f"Restore {sidecar} before rebuilding the finish")
    uid = uuid.uuid5(uuid.NAMESPACE_URL, "tnrf/crazy-wheel/studio/" + path.name).hex
    data = dict(id=uid, importer=importer, importerVersion=2 if importer == "material" else 1,
                settings=settings, subAssets={})
    pending[sidecar] = dict(format="rm.meta", version=1, data=data)
    return uid


def install():
    if not TEXTURE.is_file():
        raise FileNotFoundError(TEXTURE)
    pending = {}
    texture = identity(TEXTURE, "texture", {"srgb": True}, pending)
    scene = json.loads(SCENE.read_bytes())
    renderers = {}
    for obj in scene["data"]["objects"]:
        renderer = obj["components"].get("MeshRenderer")
        if renderer:
            renderers.setdefault(renderer["mesh"], []).append(renderer)

    for model, groups in GROUPS.items():
        file = ASSETS / "Models" / (model + ".glb")
        mesh_ids = metadata(file)["subAssets"]
        manifest = json.loads((PREVIEW / (model + "Finish.json")).read_bytes())
        if manifest["model"] != sha256(file.read_bytes()).hexdigest():
            raise ValueError(f"Re-export {model} before assigning its materials")
        painted = set(manifest["parts"])
        if not painted.issubset(set().union(*groups.values())):
            raise ValueError(f"Unknown painted group in {model}")
        for shader, parts in groups.items():
            source = ASSETS / "Materials" / (shader + ".rmmat")
            target = ASSETS / "Materials" / ("StudioFinish" + shader + ".rmmat")
            original = metadata(source)
            if not painted.intersection(parts) and not target.exists():
                continue
            material = identity(target, "material", original["settings"], pending)
            if target.exists():
                if json.loads(target.read_bytes())["data"]["texture"] != texture:
                    raise ValueError(f"Existing texture override on {target}")
            else:
                doc = json.loads(source.read_bytes())
                doc["data"]["texture"] = texture
                pending[target] = doc
            for part in parts:
                mesh = mesh_ids["mesh/" + part]
                for renderer in renderers[mesh]:
                    if renderer["material"] not in (original["id"], material):
                        if part in painted:
                            raise ValueError(f"Existing material override on {model}/{part}")
                        continue
                    renderer["material"] = material if part in painted else original["id"]
        print(model, "painted groups", sorted(painted))

    for path, doc in pending.items():
        put(path, encode(doc))
    put(SCENE, encode(scene))


if __name__ == "__main__":
    install()
