"""Pure Python content dependency resolver; no Unreal imports required."""
import argparse
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / "unreal/MGRemaster/Content/ContentManifest.json"
KINDS = {"material": "MaterialInterface", "mesh": "StaticMesh", "production_mesh": "StaticMesh",
         "audio": "SoundWave", "map": "World", "data_table": "DataTable", "title_texture": "Texture2D", "production_texture": "Texture2D"}


def load(path=MANIFEST):
    return json.loads(Path(path).read_text(encoding="utf-8"))


def plan(manifest, modules=None, profile="full_test"):
    specs = manifest["modules"]
    by_id = {m["id"]: m for m in specs}
    if not by_id or len(by_id) != len(specs):
        raise ValueError("Missing or duplicate module IDs")
    for m in specs:
        if m["kind"] not in KINDS or not set(m["depends"]) <= by_id.keys():
            raise ValueError("Unknown module kind or dependency: " + m["id"])
    paths = set()
    counts = dict.fromkeys(by_id, 0)
    for row in manifest["required"]:
        package, module = row["package"], row["module"]
        if not package.startswith("/Game/") or ".." in package.split("/") or package.casefold() in paths:
            raise ValueError("Invalid or duplicate native path: " + package)
        paths.add(package.casefold())
        if module not in by_id or row["type"] != KINDS[by_id[module]["kind"]]:
            raise ValueError("Invalid module asset: " + package)
        if row["extension"] != (".umap" if row["type"] == "World" else ".uasset"):
            raise ValueError("Incorrect native package extension: " + package)
        counts[module] += 1
    if not all(counts.values()):
        raise ValueError("Required module has no assets")
    ordered, visiting, visited = [], set(), set()
    def visit(key):
        if key not in by_id:
            raise ValueError("Unknown module: " + key)
        if key in visiting:
            raise ValueError("Cyclic content dependency: " + key)
        if key in visited:
            return
        visiting.add(key)
        for dep in by_id[key]["depends"]:
            visit(dep)
        visiting.remove(key)
        visited.add(key)
        ordered.append(key)
    # Validate even unselected modules.
    for key in by_id:
        visit(key)
    all_ids = set(ordered)
    for profile_name, roots in manifest["profiles"].items():
        if not roots:
            raise ValueError("Empty profile: " + profile_name)
        ordered.clear(); visited.clear()
        for key in roots:
            visit(key)
        if profile_name in ("full_test", "package") and visited != all_ids:
            raise ValueError("Incomplete full profile: " + profile_name)
    if profile not in manifest["profiles"]:
        raise ValueError("Unknown profile: " + profile)
    roots = manifest["profiles"][profile] if modules is None else modules
    if not roots:
        raise ValueError("No modules selected")
    ordered.clear(); visited.clear()
    for key in roots:
        visit(key)
    rows = [row for key in ordered for row in manifest["required"] if row["module"] == key]
    return {"modules": [by_id[key] for key in ordered], "required": rows,
            "complete": visited == all_ids}


def audio_names(selection):
    return [r["package"].rsplit("/", 1)[1] for r in selection["required"]
            if r["type"] == "SoundWave"]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--modules", help="Comma-separated module IDs; default full test")
    parser.add_argument("--profile", default="full_test")
    parser.add_argument("--require-complete", action="store_true")
    args = parser.parse_args()
    selection = plan(load(), args.modules.split(",") if args.modules else None, args.profile)
    if args.require_complete and not selection["complete"]:
        parser.error("Launch/package requires complete content dependency closure")
    print(json.dumps(selection))


if __name__ == "__main__":
    main()
