import json
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import check_glsl as glsl

ROOT = glsl.ROOT
PASS_FIELDS = {"name", "shader", "scale", "inputs", "params", "filter", "prev"}
SIDECAR_TYPES = {
    "bool",
    "int",
    "float",
    "texture",
    "vec2",
    "vec3",
    "vec4",
    "color",
    "floats",
}
UNIFORM = re.compile(r"\buniform\s+(?:(?:lowp|mediump|highp)\s+)?(\w+)\s+([^;]+);")


class Failure(Exception):
    pass


def number(value):
    return isinstance(value, (int, float)) and not isinstance(value, bool)


def fits_json(kind, size, value):
    if size > 1:
        return isinstance(value, list) and all(number(v) for v in value)
    lanes = {"vec2": 2, "vec3": 3, "vec4": 4}
    if kind == "bool":
        return isinstance(value, bool)
    if kind == "int":
        return isinstance(value, int) and not isinstance(value, bool)
    if kind == "float":
        return number(value)
    if kind in lanes:
        return (
            isinstance(value, list)
            and len(value) == lanes[kind]
            and all(number(v) for v in value)
        )
    return False


def uniforms_of(source):
    found = {}
    for kind, names in UNIFORM.findall(glsl.strip_comments(source)):
        for part in names.split(","):
            m = re.match(r"\s*(\w+)\s*(?:\[\s*(\w+)\s*\])?", part)
            if m:
                found[m.group(1)] = (kind, 2 if m.group(2) else 1)
    return found


class Shader:
    def __init__(self, path, source):
        code = glsl.strip_comments(source)
        self.material = re.search(r"\bvec4\s+material\s*\(", code) is not None
        self.effect = re.search(r"\bvec4\s+effect\s*\(", code) is not None
        self.uniforms = uniforms_of(source)
        self.uses_prev = re.search(r"\bu_prev\b|\bprevAt\s*\(", code) is not None
        self.sidecar = {}
        sidecar = Path(str(path) + ".json")
        if sidecar.exists():
            self.sidecar = self.read_sidecar(sidecar)

    def read_sidecar(self, sidecar):
        data = json.loads(sidecar.read_text(encoding="utf-8"))
        if not isinstance(data, dict):
            raise Failure(f"{sidecar.name}: root is not an object")
        out = {}
        for key, entry in data.items():
            if not isinstance(entry, dict):
                raise Failure(f"{sidecar.name}: {key}: entry is not an object")
            kind = entry.get("type")
            if kind not in SIDECAR_TYPES:
                raise Failure(f"{sidecar.name}: {key}: bad type {kind}")
            if key not in self.uniforms:
                raise Failure(f"{sidecar.name}: {key}: not an active uniform")
            out[key] = kind
        return out


class Checker:
    def __init__(self):
        self.mods = glsl.mod_ids()
        self.cache = {}

    def shader(self, name, mod):
        owner, _, base = name.rpartition("/")
        owner = owner or mod
        if owner not in self.mods:
            raise Failure(f"unknown shader {name}")
        if next(self.mods[owner].rglob(base + ".fx.json"), None):
            raise Failure("graphs cannot be passes")
        key = (owner, base)
        if key in self.cache:
            return self.cache[key]
        path, _ = glsl.locate(f"{owner}/{base}.glsl", owner, self.mods)
        if not path:
            raise Failure(f"unknown shader {name}")
        files, out = [], []
        try:
            glsl.expand(path, owner, self.mods, files, out)
        except ValueError as error:
            raise Failure(str(error))
        self.cache[key] = Shader(path, "".join(out))
        return self.cache[key]

    def read_pass(self, item, index, count, mod, done):
        if not isinstance(item, dict):
            raise Failure("not an object")
        extra = set(item) - PASS_FIELDS
        if extra:
            raise Failure(f"unknown field {sorted(extra)[0]}")
        name = str(index)
        if "name" in item:
            if (
                not isinstance(item["name"], str)
                or not item["name"]
                or "." in item["name"]
            ):
                raise Failure("bad name")
            name = item["name"]
        earlier = [d["name"] for d in done]
        if name in earlier:
            raise Failure("duplicate pass name")
        if not isinstance(item.get("shader"), str) or not item["shader"]:
            raise Failure("missing shader")
        shader = self.shader(item["shader"], mod)
        if shader.material:
            raise Failure("material shaders cannot be passes")
        if not shader.effect:
            raise Failure("shader does not define effect")
        scale = item.get("scale", 1.0)
        if not number(scale):
            raise Failure("scale is not a number")
        if not (0 < scale <= 1):
            raise Failure("scale is outside (0, 1]")
        if index + 1 == count and scale != 1:
            raise Failure("last pass scale must be 1")
        if "filter" in item and item["filter"] not in ("linear", "nearest"):
            raise Failure(f"unknown filter {item['filter']}")
        if "prev" in item and (not isinstance(item["prev"], str) or not item["prev"]):
            raise Failure("bad prev")
        inputs = item.get("inputs", {})
        if not isinstance(inputs, dict):
            raise Failure("inputs is not an object")
        for uniform, producer in inputs.items():
            if not isinstance(producer, str):
                raise Failure(f"input {uniform} is not a string")
            if shader.uniforms.get(uniform) != ("sampler2D", 1):
                raise Failure(f"input {uniform} is not an active sampler2D")
            if producer not in earlier:
                raise Failure(f"input {uniform} reads {producer}, not an earlier pass")
        kinds = dict(shader.sidecar)
        params = item.get("params", {})
        if not isinstance(params, dict):
            raise Failure("params is not an object")
        for key, value in params.items():
            if key in inputs:
                raise Failure(f"{key}: is a graph input")
            declared = shader.uniforms.get(key)
            if not declared:
                raise Failure(f"{key}: not an active uniform")
            if declared[0] == "sampler2D" or not fits_json(
                declared[0], declared[1], value
            ):
                raise Failure(f"{key}: value does not match the uniform")
            kinds[key] = "floats" if declared[1] > 1 else declared[0]
        return {
            "name": name,
            "scale": scale,
            "shader": shader,
            "kinds": kinds,
            "item": item,
        }

    def check_prev(self, passes):
        for current in passes:
            prev = current["item"].get("prev")
            if prev is None:
                continue
            label = f"pass {current['name']}"
            source = next((p for p in passes if p["name"] == prev), None)
            if not source:
                raise Failure(f"{label}: prev {prev} is not a pass")
            if not current["shader"].uses_prev:
                raise Failure(f"{label}: prev needs u_prev")
            if source["scale"] != current["scale"]:
                raise Failure(f"{label}: prev {prev} has a different scale")

    def check_aliases(self, aliases, keys):
        if not isinstance(aliases, dict):
            raise Failure("aliases is not an object")
        for name, targets in aliases.items():
            if name in keys:
                raise Failure(f"alias {name}: name is already a param")
            if not isinstance(targets, list) or not targets:
                raise Failure(f"alias {name}: not a non-empty array")
            first = None
            for target in targets:
                if target not in keys:
                    raise Failure(f"alias {name}: {target} is not a param")
                first = keys[target] if first is None else first
                if keys[target] != first:
                    raise Failure(f"alias {name}: {target} has a different type")

    def check(self, path, mod):
        data = json.loads(path.read_text(encoding="utf-8"))
        if not isinstance(data, dict):
            raise Failure("root is not an object")
        extra = set(data) - {"passes", "aliases"}
        if extra:
            raise Failure(f"unknown field {sorted(extra)[0]}")
        items = data.get("passes")
        if not isinstance(items, list):
            raise Failure("passes is not an array")
        if not items:
            raise Failure("no passes")
        done = []
        for index, item in enumerate(items):
            label = str(index)
            if isinstance(item, dict) and isinstance(item.get("name"), str):
                label = item["name"]
            try:
                done.append(self.read_pass(item, index, len(items), mod, done))
            except Failure as error:
                raise Failure(f"pass {label}: {error}")
        self.check_prev(done)
        keys = {}
        for p in done:
            for key, kind in p["kinds"].items():
                keys[f"{p['name']}.{key}" if len(done) > 1 else key] = kind
        if "aliases" in data:
            self.check_aliases(data["aliases"], keys)
            for name in data["aliases"]:
                keys[name] = None


def graph_files(bad):
    for mod, folder in glsl.mod_ids().items():
        tester = folder.parent.name == "imeslibtester"
        for path in sorted(folder.rglob("*.fx.json")):
            if (tester and "bad" in path.name) == bad:
                yield mod, path


def main():
    expect_bad = "--expect-bad" in sys.argv[1:]
    checker = Checker()
    failures = []
    count = 0
    for mod, path in graph_files(expect_bad):
        count += 1
        label = path.relative_to(ROOT).as_posix()
        try:
            checker.check(path, mod)
            error = None
        except (Failure, ValueError, OSError) as e:
            error = str(e)
        if expect_bad:
            print(f"  {label}: {error or 'ACCEPTED'}")
            if error is None:
                failures.append(label)
        elif error:
            failures.append(f"{label}: {error}")
    if expect_bad:
        return 1 if failures else 0
    if failures:
        print("Graph check failed:")
        for failure in failures:
            print(f"  {failure}")
        return 1
    print(f"Graph check passed ({count} graphs).")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
