# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-09
#  File:        Tools/check_includes.py
#  Description: Enforces module boundaries by scanning #include directives for forbidden dependency
#               directions and third-party headers used outside their owning module. Run by CTest.
# ======================================================================================================================

"""Enforces RetroModern module boundaries by scanning #include directives.

Rules are defined in .cursor/rules/architecture.mdc and ENGINE_ARCHITECTURE.md. Run with --root <repo> to scan,
or --self-test to verify the checker itself. Exit code 1 means violations were found.
"""

from __future__ import annotations

import argparse
import re
import sys
from dataclasses import dataclass
from pathlib import Path

SCANNED_DIRS = ("Engine", "Editor", "Runtime", "Tests")
SOURCE_SUFFIXES = {".h", ".hpp", ".cpp", ".inl"}
FIRST_PARTY_ROOTS = ("Engine/", "Editor/", "Runtime/", "Tests/", "Tools/")
INCLUDE_PATTERN = re.compile(r'^\s*#\s*include\s*([<"])([^>"]+)[>"]')

# First-party include direction: files under a prefix may include only the listed prefixes.
# The most specific matching prefix wins.
ALLOWED_FIRST_PARTY = {
    "Engine/Core/": ("Engine/Core/",),
    "Engine/Platform/": ("Engine/Core/", "Engine/Platform/", "Engine/Input/"),
    "Engine/Input/": ("Engine/Core/", "Engine/Platform/", "Engine/Input/"),
    "Engine/Renderer/": ("Engine/Core/", "Engine/Platform/", "Engine/Renderer/"),
    # Geometry produces its own mesh types; converting them to renderer data happens in Engine/Scene.
    "Engine/Geometry/": ("Engine/Core/", "Engine/Geometry/"),
    "Engine/": ("Engine/",),
    "Runtime/": ("Engine/", "Runtime/"),
    "Editor/": ("Engine/", "Runtime/", "Editor/"),
}

# Third-party header prefix -> directories allowed to include it; the first matching prefix decides. Tests are exempt.
THIRD_PARTY_OWNERS = {
    "SDL3/": ("Engine/Platform/", "Engine/Input/", "Editor/UI/Backend/"),
    "glad/": ("Engine/Renderer/Backend/OpenGL/",),
    "GL/": ("Engine/Renderer/Backend/OpenGL/",),
    "KHR/": ("Engine/Renderer/Backend/OpenGL/",),
    "Jolt/": ("Engine/Physics/",),
    "miniaudio.h": ("Engine/Audio/",),
    "sol/": ("Engine/Scripting/",),
    "lua.h": ("Engine/Scripting/",),
    "lua.hpp": ("Engine/Scripting/",),
    "lualib.h": ("Engine/Scripting/",),
    "lauxlib.h": ("Engine/Scripting/",),
    "imgui": ("Editor/",),
    "ImGuizmo": ("Editor/",),
    "nlohmann/": ("Engine/Serialization/",),
    # miniaudio decodes OGG Vorbis through stb_vorbis compiled in the same file; checked before the other stb headers.
    "stb_vorbis": ("Engine/Audio/",),
    "stb_": ("Engine/Assets/",),
    "fastgltf/": ("Engine/Assets/",),
    "tiny_obj_loader.h": ("Engine/Assets/",),
    "windows.h": ("Engine/Platform/",),
    "Windows.h": ("Engine/Platform/",),
}

# EnTT is part of the scene vocabulary but must stay out of the lowest layers.
ENTT_FORBIDDEN = ("Engine/Core/", "Engine/Platform/", "Engine/Input/", "Engine/Renderer/", "Engine/Geometry/")


@dataclass(frozen=True)
class Violation:
    path: str
    line: int
    message: str

    def __str__(self) -> str:
        return f"{self.path}({self.line}): {self.message}"


def _most_specific(prefixes, path: str):
    matches = [p for p in prefixes if path.startswith(p)]
    return max(matches, key=len) if matches else None


def check_source(path: str, text: str) -> list[Violation]:
    """Returns boundary violations for one file. `path` is repository-relative with forward slashes."""
    violations: list[Violation] = []
    is_test = path.startswith("Tests/")
    for number, line in enumerate(text.splitlines(), start=1):
        match = INCLUDE_PATTERN.match(line)
        if not match:
            continue
        bracket, target = match.groups()

        if bracket == '"':
            if target.startswith("."):
                violations.append(Violation(path, number, f'relative include "{target}"; include from the repository root'))
                continue
            if not target.startswith(FIRST_PARTY_ROOTS):
                violations.append(Violation(path, number, f'"{target}" is not a repository-root path; use <...> for third-party headers'))
                continue
            owner = _most_specific(ALLOWED_FIRST_PARTY, path)
            if owner is not None and not target.startswith(ALLOWED_FIRST_PARTY[owner]):
                violations.append(Violation(path, number, f'"{target}" is outside the modules {owner} may depend on'))
            continue

        if is_test:
            continue
        if target.startswith("entt/") and path.startswith(ENTT_FORBIDDEN):
            violations.append(Violation(path, number, f"<{target}> (EnTT) is not allowed in this module"))
            continue
        for prefix, owners in THIRD_PARTY_OWNERS.items():
            if target.startswith(prefix):
                if not path.startswith(owners):
                    violations.append(Violation(path, number, f"<{target}> may only be included from {', '.join(owners)}"))
                break
    return violations


def scan(root: Path) -> list[Violation]:
    violations: list[Violation] = []
    for directory in SCANNED_DIRS:
        base = root / directory
        if not base.is_dir():
            continue
        for file in sorted(base.rglob("*")):
            if file.suffix in SOURCE_SUFFIXES and file.is_file():
                relative = file.relative_to(root).as_posix()
                violations.extend(check_source(relative, file.read_text(encoding="utf-8", errors="replace")))
    return violations


def self_test() -> int:
    cases = [
        ("Engine/Core/Log.cpp", '#include "Engine/Core/Log.h"', 0),
        ("Engine/Core/Log.cpp", '#include "Engine/Renderer/Renderer.h"', 1),
        ("Engine/Scene/Scene.cpp", '#include "Editor/Selection.h"', 1),
        ("Runtime/Player/Player.cpp", '#include "Editor/Gizmo.h"', 1),
        ("Editor/Viewport/Viewport.cpp", '#include "Runtime/Player/Player.h"', 0),
        ("Engine/Renderer/Renderer.cpp", '#include "Engine/Scene/Scene.h"', 1),
        ("Engine/Renderer/Renderer.cpp", "#include <entt/entt.hpp>", 1),
        ("Engine/Scene/Scene.h", "#include <entt/entt.hpp>", 0),
        ("Engine/Renderer/Renderer.cpp", "#include <glad/glad.h>", 1),
        ("Engine/Renderer/Backend/OpenGL/GLBuffer.cpp", "#include <glad/glad.h>", 0),
        ("Engine/Scene/Scene.cpp", "#include <Jolt/Jolt.h>", 1),
        ("Editor/UI/Theme.cpp", "#include <imgui.h>", 0),
        ("Runtime/GameUI/Hud.cpp", "#include <imgui.h>", 1),
        ("Engine/Scene/Scene.cpp", '#include "../Core/Log.h"', 1),
        ("Engine/Scene/Scene.cpp", '#include "Scene.h"', 1),
        ("Tests/Dependencies/Smoke.cpp", "#include <Jolt/Jolt.h>", 0),
        ("Engine/Core/Log.cpp", "#include <vector>", 0),
        ("Engine/Audio/AudioDecoder.cpp", "#include <stb_vorbis.c>", 0),
        ("Engine/Assets/TextureImporter.cpp", "#include <stb_vorbis.c>", 1),
        ("Engine/Audio/AudioDecoder.cpp", "#include <stb_image.h>", 1),
        ("Engine/Geometry/Triangulate.cpp", '#include "Engine/Core/Result.h"', 0),
        ("Engine/Geometry/Triangulate.cpp", '#include "Engine/Geometry/PolyMesh.h"', 0),
        ("Engine/Geometry/Triangulate.cpp", '#include "Engine/Renderer/RenderTypes.h"', 1),
        ("Engine/Geometry/Shapes.cpp", '#include "Engine/Scene/Scene.h"', 1),
        ("Engine/Geometry/Shapes.cpp", "#include <entt/entt.hpp>", 1),
        ("Engine/Scene/GeometryConversion.cpp", '#include "Engine/Geometry/Triangulate.h"', 0),
    ]
    failures = 0
    for path, line, expected in cases:
        actual = len(check_source(path, line))
        if actual != expected:
            failures += 1
            print(f"FAIL: {path}: {line!r} -> {actual} violations, expected {expected}")
    print(f"{len(cases) - failures}/{len(cases)} self-test cases passed")
    return 1 if failures else 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parent.parent)
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()

    if args.self_test:
        return self_test()

    violations = scan(args.root.resolve())
    for violation in violations:
        print(violation)
    print(f"Include boundary check: {len(violations)} violation(s)")
    return 1 if violations else 0


if __name__ == "__main__":
    sys.exit(main())
