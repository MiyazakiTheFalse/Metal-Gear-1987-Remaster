"""Recover a known encoding defect in existing embedded character GLBs.

This is a maintenance tool, not an exporter. It only reverses the exact
observed literal substitutions, verifies the existing binary against intact
matching motion/skin data, and writes new copies to a separate directory.
"""
from __future__ import annotations

import argparse
import base64
import hashlib
import json
import math
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "unreal/MGRemaster/Content/Python"))
from glb_integrity import GLBIntegrityError, inspect_glb

SOURCE = ROOT / "unreal/MGRemaster/Content/SourceAssets/Characters"


def digest(raw):
    return hashlib.sha256(raw).hexdigest()


def payload(raw):
    length = struct.unpack_from("<I", raw, 12)[0]
    return raw[28 + length:]


def reverse_tokens(raw):
    """Return the original candidate bytes; never trim or add BIN bytes."""
    encoded = base64.b64encode(raw)
    undefined = encoded.count(b"undefined")
    nan = encoded.count(b"NaN")
    if not undefined or not nan or b"/" in encoded:
        raise ValueError("Not the confirmed historical two-token encoding defect")
    fixed = encoded.replace(b"undefined", b"/").replace(b"NaN", b"//")
    fixed += b"=" * (-len(fixed) % 4)
    recovered = base64.b64decode(fixed, validate=True)
    if base64.b64encode(recovered) != fixed:
        raise ValueError("Noncanonical recovered base64")
    return recovered, {"undefined_tokens": undefined, "nan_tokens": nan}


def shared_signature(doc, raw):
    """Identify the existing identical animation/skin block, not a replacement."""
    skins = doc["skins"]
    if len(skins) != 1:
        raise ValueError("Expected one skin")
    indices = {s[k] for a in doc["animations"] for s in a["samplers"]
               for k in ("input", "output")}
    indices.add(skins[0]["inverseBindMatrices"])
    accessors = doc["accessors"]
    views = doc["bufferViews"]
    starts = [views[accessors[i]["bufferView"]].get("byteOffset", 0)
              + accessors[i].get("byteOffset", 0) for i in indices]
    start = min(starts)
    # Geometry must end before the shared block. Keep every original mesh byte.
    for mesh in doc["meshes"]:
        for primitive in mesh["primitives"]:
            geometry_indices = set(primitive["attributes"].values())
            if "indices" in primitive:
                geometry_indices.add(primitive["indices"])
            for i in geometry_indices:
                view = views[accessors[i]["bufferView"]]
                if view.get("byteOffset", 0) + view["byteLength"] > start:
                    raise ValueError("Geometry overlaps purported shared block")
    layout = []
    for i in sorted(indices):
        a = accessors[i]
        v = views[a["bufferView"]]
        layout.append([i, a, {**v, "byteOffset": v.get("byteOffset", 0) - start}])
    contract = {"animations": doc["animations"], "skins": skins,
                "joints": [doc["nodes"][i] for i in skins[0]["joints"]],
                "layout": layout}
    return digest(json.dumps(contract, sort_keys=True, separators=(",", ":")).encode()), digest(payload(raw)[start:])


def validate_character_payload(doc, raw):
    """Check this exporter’s packed, embedded data (no numpy/Unreal required)."""
    data = payload(raw)
    formats = {5121: "B", 5123: "H", 5125: "I", 5126: "f"}
    components = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}
    arrays = []
    for i, a in enumerate(doc["accessors"]):
        if "sparse" in a or a["componentType"] not in formats or a["type"] not in components:
            raise ValueError(f"Unsupported accessor layout: {i}")
        v = doc["bufferViews"][a["bufferView"]]
        fmt = "<" + formats[a["componentType"]] * components[a["type"]]
        size = struct.calcsize(fmt)
        count = a["count"]
        offset = a.get("byteOffset", 0)
        if v.get("byteStride", size) != size or type(count) is not int or count <= 0:
            raise ValueError(f"Expected packed positive-length accessor: {i}")
        if offset < 0 or offset + count * size > v["byteLength"]:
            raise ValueError(f"Accessor out of range: {i}")
        start = v.get("byteOffset", 0) + offset
        rows = list(struct.iter_unpack(fmt, data[start:start + count * size]))
        if len(rows) != count:
            raise ValueError(f"Truncated accessor: {i}")
        if a["componentType"] == 5126 and not all(math.isfinite(x) for row in rows for x in row):
            raise ValueError(f"Nonfinite float in accessor: {i}")
        for key, fn in (("min", min), ("max", max)):
            if key in a:
                if len(a[key]) != components[a["type"]] or not all(
                    math.isclose(fn(row[k] for row in rows), expected, abs_tol=1e-5, rel_tol=1e-6)
                    for k, expected in enumerate(a[key])
                ):
                    raise ValueError(f"Accessor {key} mismatch: {i}")
        arrays.append(rows)

    skin = doc["skins"][0]
    joints = len(skin["joints"])
    if len(arrays[skin["inverseBindMatrices"]]) != joints:
        raise ValueError("Inverse-bind matrix count mismatch")
    for mesh in doc["meshes"]:
        for primitive in mesh["primitives"]:
            attrs = primitive["attributes"]
            count = len(arrays[attrs["POSITION"]])
            if any(len(arrays[i]) != count for i in attrs.values()):
                raise ValueError("Vertex attribute count mismatch")
            if "indices" in primitive and any(not 0 <= row[0] < count for row in arrays[primitive["indices"]]):
                raise ValueError("Mesh index out of range")
            if any(not 0 <= index < joints for row in arrays[attrs["JOINTS_0"]] for index in row):
                raise ValueError("Skin joint index out of range")
            if any(any(not 0 <= x <= 1 for x in row) or abs(sum(row) - 1) > 1e-3
                   for row in arrays[attrs["WEIGHTS_0"]]):
                raise ValueError("Invalid skin weights")
    for animation in doc["animations"]:
        for channel in animation["channels"]:
            sampler = animation["samplers"][channel["sampler"]]
            times = arrays[sampler["input"]]
            outputs = arrays[sampler["output"]]
            if sampler.get("interpolation", "LINEAR") not in {"LINEAR", "STEP"} or len(times) != len(outputs):
                raise ValueError("Unsupported or mismatched animation samples")
            if any(a[0] >= b[0] for a, b in zip(times, times[1:])):
                raise ValueError("Animation time samples not increasing")
            if channel["target"]["path"] == "rotation" and any(
                abs(sum(x*x for x in row) - 1) > 1e-3 for row in outputs
            ):
                raise ValueError("Non-unit animation quaternion")
    return {"accessors": len(arrays), "clips": len(doc["animations"]), "joints": joints}


def recover_directory(source, destination):
    """Require at least two intact, independently stored matching assets."""
    if destination.exists():
        raise ValueError("Recovery destination already exists; refusing overwrite")
    good = {}
    damaged = {}
    for path in sorted(source.glob("*.glb")):
        raw = path.read_bytes()
        try:
            doc, _, _ = inspect_glb(raw)
        except GLBIntegrityError:
            damaged[path.name] = raw
            continue
        validate_character_payload(doc, raw)
        good.setdefault(shared_signature(doc, raw), []).append(path.name)
    if not damaged:
        raise ValueError("No damaged GLBs found")
    recovered = {}
    report = {}
    for name, raw in damaged.items():
        decoded, tokens = reverse_tokens(raw)
        doc, normalised, details = inspect_glb(decoded)
        numbers = validate_character_payload(doc, decoded)
        signature = shared_signature(doc, decoded)
        matches = good.get(signature, [])
        if len(matches) < 2:
            raise ValueError(f"{name}: no independent corroboration of full shared block")
        # JSON-space normalisation may differ, but the complete recovered BIN
        # payload is immutable. No geometry/animation copied from another file.
        if payload(decoded) != payload(normalised):
            raise ValueError("Unexpected BIN change during normalisation")
        recovered[name] = normalised
        report[name] = {
            "original_bytes": len(raw), "original_sha256": digest(raw),
            **tokens, "recovered_bytes": len(normalised),
            "decoded_sha256": digest(decoded), "recovered_sha256": digest(normalised),
            "json_nul_padding_normalised": details["json_nul_padding"],
            "shared_motion_skin_sha256": signature[1], "matching_intact_sources": matches,
            **numbers,
        }
    destination.mkdir(parents=True)
    for name, data in recovered.items():
        (destination / name).write_bytes(data)
    (destination / "recovery_manifest.json").write_text(
        json.dumps({"files": report, "native_import_verified": False}, indent=2) + "\n",
        encoding="utf-8")
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, default=SOURCE)
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args()
    result = recover_directory(args.source, args.output)
    print(f"Recovered and structurally/numerically checked {len(result)} existing GLBs; Editor import not run.")


if __name__ == "__main__":
    main()
