# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Art/orbital_model.py
#  Description: Assemble the orbital set meshes in stage metres for the Blender clay and UV passes.
# ======================================================================================================================

"""Use --study for a partial preview. Bake the final surfaces from the UV master."""
from pathlib import Path
import sys
import blast_stage as stage
import orbital_bridge
import orbital_craft

ROOT = Path(__file__).parent
WORK = stage.BUILD / "Orbit"


def model(study):
    groups = {}

    def mesh(name):
        groups[name] = ({}, [])
        return groups[name]

    materials = vars(stage)
    stage.blast_world.platform(materials,mesh("Podium"))
    orbital_bridge.build(materials, mesh('Gangway'), mesh('Crystal'), [mesh(f'Guide{i}') for i in range(3)])
    orbital_craft.build(materials, mesh("Comet"), mesh("Relay"), mesh("Basalt"), mesh("Streak"))
    if not study or (ROOT / 'orbital_station.py').exists():
        import orbital_station
        orbital_station.build(materials, mesh('Station'))
    return groups


if __name__ == '__main__':
    WORK.mkdir(exist_ok=True, parents=True)
    groups = model('--study' in sys.argv)
    stage.PACK['pack'](WORK / 'Foundry.glb', groups)
    print({key: len(v[1]) // 3 for key, v in groups.items()})
