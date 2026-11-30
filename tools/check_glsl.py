import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PROGRAM = ROOT / "src/shader/Program.cpp"
MODS = [m for m in (ROOT, ROOT / "imeslibtester") if (m / "mod.json").exists()]
STUB = "vec4 effect(vec4 s, vec2 uv) { return s; }\n"
BUILTINS = set(
    "radians degrees sin cos tan asin acos atan pow exp log exp2 log2 sqrt inversesqrt abs sign "
    "floor ceil fract mod min max clamp mix step smoothstep length distance dot cross normalize "
    "faceforward reflect refract any all not round trunc roundEven sinh cosh tanh asinh acosh "
    "atanh modf isnan isinf determinant inverse transpose outerProduct texture half fixed input "
    "output filter sample active common partition".split()
)


def find_glslang():
    found = shutil.which("glslangValidator") or shutil.which("glslang")
    sdk = os.environ.get("VULKAN_SDK")
    if not found and sdk:
        found = shutil.which("glslangValidator", path=str(Path(sdk) / "Bin"))
    if not found:
        sys.exit(
            "glslangValidator not found, install the Vulkan SDK or glslang and put it on PATH"
        )
    return found


def literal(text):
    return (
        "".join(re.findall(r'"((?:[^"\\]|\\.)*)"', text))
        .encode()
        .decode("unicode_escape")
    )


def engine_strings():
    text = PROGRAM.read_text(encoding="utf-8")
    raw = dict(re.findall(r'string_view (\w+) = R"\((.*?)\)";', text, re.DOTALL))
    pairs = {"version": [], "precision": []}
    for m in re.finditer(
        r'string_view (version|precision)\s*=\s*((?:"(?:[^"\\]|\\.)*"\s*)+);', text
    ):
        pairs[m.group(1)].append(literal(m.group(2)))
    for name in (
        "fragmentHeader",
        "fragmentMain",
        "materialFragmentHeader",
        "materialFragmentMain",
    ):
        if name not in raw:
            sys.exit(f"{PROGRAM}: {name} not found")
    if any(len(v) != 2 for v in pairs.values()):
        sys.exit(f"{PROGRAM}: version or precision blocks not found")
    return raw, pairs


def mod_ids():
    return {
        json.loads((m / "mod.json").read_text(encoding="utf-8"))["id"]: m / "resources"
        for m in MODS
    }


def strip_comments(text):
    text = re.sub(r"/\*.*?\*/", " ", text, flags=re.DOTALL)
    return re.sub(r"//[^\n]*", "", text)


def locate(name, mod, mods):
    owner, _, base = name.rpartition("/")
    owner = owner or mod
    base = base.rsplit("/", 1)[-1]
    folder = mods.get(owner)
    matches = list(folder.rglob(base)) if folder else []
    return (matches[0].resolve(), owner) if matches else (None, owner)


def expand(path, mod, mods, files, out):
    index = len(files)
    files.append(path)
    if index > 0:
        out.append(f"#line 0 {index}\n")
    for number, line in enumerate(path.read_text(encoding="utf-8").split("\n"), 1):
        directive = line.lstrip(" \t")
        if not directive.startswith("#include"):
            out.append(line + "\n")
            continue
        quoted = re.match(r'#include\s*"([^"]*)"', directive)
        if not quoted:
            raise ValueError(f"{path.name}:{number}: bad #include")
        target, owner = locate(quoted.group(1), mod, mods)
        if not target:
            raise ValueError(
                f"{path.name}:{number}: include {quoted.group(1)} not found"
            )
        if target in files:
            out.append("\n")
            continue
        expand(target, owner, mods, files, out)
        out.append(f"#line {number} {index}\n")


def assemble(path, mod, mods, strings, es):
    raw, pairs = strings
    files, out = [], []
    expand(path.resolve(), mod, mods, files, out)
    source = "".join(out)
    code = strip_comments(source)
    material = re.search(r"\bvec4\s+material\s*\(", code) is not None
    if not material and not re.search(r"\bvec4\s+effect\s*\(", code):
        source += STUB
    prefix = "materialFragment" if material else "fragment"
    i = 0 if es else 1
    text = (
        pairs["version"][i]
        + pairs["precision"][i]
        + raw[prefix + "Header"]
        + source
        + raw[prefix + "Main"]
    )
    return text, files


def run(glslang, text, files, label, tmp, es):
    target = Path(tmp) / "check.frag"
    target.write_text(text, encoding="utf-8")
    done = subprocess.run(
        [glslang, "-S", "frag", str(target)], capture_output=True, text=True
    )
    if done.returncode == 0:
        return []

    def named(match):
        index = int(match.group(2))
        line = int(match.group(3)) + (1 if es else 0)
        return f"{match.group(1)}{files[index].name if index < len(files) else 'engine'}:{line}:"

    lines = [
        re.sub(r"^(ERROR: )(\d+):(\d+):", named, line)
        for line in done.stdout.splitlines()
        if line.startswith("ERROR")
    ]
    return [f"{label}: {line}" for line in lines or done.stdout.splitlines()[:3]]


def main():
    glslang = find_glslang()
    strings = engine_strings()
    mods = mod_ids()
    failures = []
    count = 0
    with tempfile.TemporaryDirectory() as tmp:
        for mod, folder in mods.items():
            for path in sorted(folder.rglob("*.glsl")):
                if folder.parent.name == "imeslibtester" and path.name.startswith(
                    "bad"
                ):
                    continue
                source = strip_comments(path.read_text(encoding="utf-8"))
                for name in re.findall(r"\buniform\s+\w+\s+(\w+)", source):
                    if name in BUILTINS:
                        failures.append(
                            f"{path.relative_to(ROOT).as_posix()}: uniform {name} is a GLSL builtin or reserved word"
                        )
                for es in (True, False):
                    label = f"{path.relative_to(ROOT).as_posix()} ({'ES 100' if es else '110'})"
                    try:
                        text, files = assemble(path, mod, mods, strings, es)
                    except ValueError as error:
                        failures.append(f"{label}: {error}")
                        continue
                    count += 1
                    failures += run(glslang, text, files, label, tmp, es)
    if failures:
        print("GLSL compile check failed:")
        for failure in failures:
            print(f"  {failure}")
        return 1
    print(f"GLSL compile check passed ({count} compiles).")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
