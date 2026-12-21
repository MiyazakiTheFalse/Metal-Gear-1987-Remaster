"""Check native package presence without claiming Unreal loadability."""
import argparse
import json
from pathlib import Path
from content_catalog import load, plan, ROOT


def audit(content, manifest):
    content = Path(content)
    selection = plan(manifest, profile="package")
    missing, empty, present = [], [], []
    expected = set()
    for row in selection["required"]:
        relative = row["package"][len("/Game/"):] + row["extension"]
        expected.add(relative.casefold())
        path = content / relative
        if not path.is_file():
            missing.append(relative)
        elif path.stat().st_size == 0:
            empty.append(relative)
        else:
            with path.open("rb") as stream:
                prefix = stream.read(128)
            if prefix.startswith(b"version https://git-lfs.github.com/spec/v1"):
                missing.append(relative + " (unresolved Git LFS pointer)")
            else:
                present.append(relative)
    extras = sorted(p.relative_to(content).as_posix()
                    for p in content.rglob("*")
                    if p.is_file() and p.suffix.lower() in (".uasset", ".umap")
                    and p.relative_to(content).as_posix().casefold() not in expected)
    return {"required": len(expected), "present": present, "missing": missing,
            "empty": empty, "unregistered": extras,
            "disk_complete": not missing and not empty,
            "engine_verified": False}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--content", type=Path, default=ROOT / "unreal/MGRemaster/Content")
    parser.add_argument("--manifest", type=Path)
    args = parser.parse_args()
    result = audit(args.content, load(args.manifest) if args.manifest else load())
    print(json.dumps(result, indent=2))
    return 0 if result["disk_complete"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
