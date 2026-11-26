import argparse
import os
import re
from pathlib import Path

CODE = {".c", ".cc", ".cpp", ".cxx", ".h", ".hh", ".hpp", ".hxx", ".inl", ".m", ".mm"}
SHADERS = {".fsh", ".vsh", ".glsl", ".frag", ".vert"}
SKIP = {".git", "graphify-out", "_deps", "node_modules"}
PRELUDE = (
    "#version 100",
    "#version 110",
    "GL_FRAGMENT_PRECISION_HIGH",
    "#define highp",
)

BANNED_CODE = {
    "GLEW symbol": r"\bGLEW_[A-Z0-9_]+\b",
    "extension GL entry point": r"\bgl[A-Za-z0-9_]+(?:ARB|APPLE|EXT|OES)\b",
    "extension GL enum": r"\bGL_[A-Z0-9_]+_(?:ARB|APPLE|EXT|OES)\b",
    "separate read/draw framebuffer": r"\bGL_(?:READ|DRAW)_FRAMEBUFFER(?:_BINDING)?\b",
    "framebuffer blit": r"\bglBlit(?:Named)?Framebuffer\b",
    "framebuffer copy": r"\b(?:glCopyTexImage[12]D|glCopyTexSubImage[123]D|glCopyTextureSubImage[123]D|glCopyImageSubData)\b",
    "framebuffer readback": r"\b(?:glReadn?Pixels|glGetn?(?:Compressed)?TexImage|glGet(?:Compressed)?Texture(?:Sub)?Image)\b",
    "framebuffer fetch": r"\b(?:GL_[A-Za-z0-9]+_shader_framebuffer_fetch(?:_non_?coherent)?|gl_LastFrag(?:Data|ColorARM))\b",
    "framebuffer sRGB": r"\bGL_(?:FRAMEBUFFER_SRGB|SRGB[A-Z0-9_]*)\b",
    "sized texture format": r"\bGL_(?:R8|RG8|RGB8|RGBA8|LUMINANCE8|LUMINANCE8_ALPHA8)\b",
    "texture-level query": r"\b(?:glGetTexLevelParameter(?:f|i)v|GL_TEXTURE_(?:WIDTH|HEIGHT))\b",
    "vertex array object": r"\b(?:gl(?:Bind|Delete|Gen)VertexArrays?|GL_VERTEX_ARRAY_BINDING)\b",
    "buffer mapping": r"\bgl(?:MapBuffer|UnmapBuffer)\b",
    "immutable texture storage": r"\bglTexStorage[23]D\b",
}

BANNED_SHADER = {
    "#version, the prelude is added for you": r"^\s*#\s*version\b",
    "GLSL 1.30 texture(), use texture2D": r"\btexture\s*\(",
    "textureLod, texelFetch or textureSize": r"\b(?:textureLod|texelFetch|textureSize)\b",
    "global in/out, use varying": r"^\s*(?:in|out)\s+\w+\s+\w+\s*;",
    "layout qualifier": r"\blayout\s*\(",
    "unsigned type": r"\b(?:uint|uvec[234])\b",
    "precision statement, the prelude sets precision": r"^\s*precision\b",
    "switch": r"\bswitch\b",
    "const after the type, GLSL needs const first": r"\b(?:float|int|bool|[biu]?vec[234]|mat[234])\s+const\b",
    "bit or modulo operator, use mod()": r"<<|>>|(?<!\^)\^(?!\^)|~|(?<!&)&(?!&)|(?<!\|)\|(?!\|)|%",
}


def collect(paths):
    found = set()
    for path in paths:
        if path.is_file():
            found.add(path)
            continue
        for directory, subdirs, names in os.walk(path):
            subdirs[:] = [
                d for d in subdirs if d not in SKIP and not d.startswith("build")
            ]
            found.update(Path(directory) / name for name in names)
    return sorted(found)


def shader_names(root, files):
    names = {}
    for path in files:
        if root not in path.parents:
            continue
        for suffix in (".glsl.json", ".fx.json", ".glsl"):
            if path.name.endswith(suffix):
                names.setdefault(path.name.removesuffix(suffix), set()).add(path.parent)
                break
    return [
        f"{root.as_posix()}: shader name {name} is in {len(dirs)} folders, resources copy flat"
        for name, dirs in sorted(names.items())
        if len(dirs) > 1
    ]


def strip_comments(text):
    text = re.sub(
        r"/\*.*?\*/", lambda m: "\n" * m.group(0).count("\n"), text, flags=re.DOTALL
    )
    return re.sub(r"//[^\n]*", "", text)


def scan(path, text, patterns, allowed=()):
    for label, pattern in patterns.items():
        for match in re.finditer(pattern, text, re.MULTILINE):
            if match.group(0) not in allowed:
                line = text.count("\n", 0, match.start()) + 1
                yield f"{path.as_posix()}:{line}: {label}: {match.group(0).strip()}"


def main():
    parser = argparse.ArgumentParser(
        description="GLES2 and GLSL ES 1.00 portability check for Geode mods."
    )
    parser.add_argument("paths", nargs="+", type=Path, help="files or folders to scan")
    parser.add_argument(
        "--allow", action="append", default=[], help="GL name to allow, repeatable"
    )
    parser.add_argument(
        "--prelude",
        type=Path,
        help="only file allowed to hold #version and GEODE_IS_* branches",
    )
    parser.add_argument(
        "--platform",
        type=Path,
        action="append",
        default=[],
        help="extra file allowed to hold GEODE_IS_* branches, repeatable",
    )
    parser.add_argument(
        "--effect",
        action="store_true",
        help=".glsl files are imeslib effects or includes, no main()",
    )
    args = parser.parse_args()

    failures = [f"{p.as_posix()}: path not found" for p in args.paths if not p.exists()]
    files = collect(p for p in args.paths if p.exists())
    code = [p for p in files if p.suffix in CODE]
    shaders = [p for p in files if p.suffix in SHADERS]
    prelude = args.prelude.resolve() if args.prelude else None
    platform = {p.resolve() for p in args.platform}

    for root in (p for p in args.paths if p.is_dir() and p.name == "resources"):
        failures += shader_names(root, files)

    for path in code:
        text = path.read_text(encoding="utf-8")
        failures += scan(path, text, BANNED_CODE, args.allow)
        if prelude and path.resolve() != prelude:
            pattern = (
                r"#version"
                if path.resolve() in platform
                else r"#version|\bGEODE_IS_[A-Z0-9_]+\b"
            )
            failures += scan(path, text, {"prelude outside the prelude file": pattern})

    if prelude:
        text = prelude.read_text(encoding="utf-8")
        failures += [
            f"{args.prelude.as_posix()}: prelude missing {p}"
            for p in PRELUDE
            if p not in text
        ]

    for path in shaders:
        text = strip_comments(path.read_text(encoding="utf-8"))
        failures += scan(path, text, BANNED_SHADER)
        if args.effect and path.suffix == ".glsl":
            failures += scan(
                path, text, {"main() is owned by imeslib": r"\bvoid\s+main\s*\("}
            )

    if failures:
        print("Portability check failed:")
        for failure in failures:
            print(f"  {failure}")
        return 1

    print(f"Portability check passed ({len(code)} code files, {len(shaders)} shaders).")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
