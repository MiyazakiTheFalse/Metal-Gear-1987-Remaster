"""Structural checks for embedded GLB v2 source assets; no Unreal required.

Only normalise legacy NUL JSON padding in memory. Never trim unexplained
binary data, rebuild missing geometry, or overwrite a source file.
"""
from __future__ import annotations

import argparse
import base64
import hashlib
import json
import struct
from pathlib import Path


class GLBIntegrityError(ValueError):
    def __init__(self, message, details):
        super().__init__(message)
        self.details = details


def _reject(message, details):
    details["status"] = "invalid"
    raise GLBIntegrityError(message, details)


def _encoding_diagnosis(raw):
    # Historical malformed blobs contain a literal "undefined" instead of
    # the '/' sextet in their base64 representation. Even when reversing
    # that substitution restores a plausible header, it is NOT sufficient
    # evidence of integrity. Report it; never feed this candidate to Unreal.
    encoded = base64.b64encode(raw)
    count = encoded.count(b"undefined")
    if not count or b"/" in encoded:
        return {}
    nan_count = encoded.count(b"NaN")
    signature = "undefined_slash_nan_double_slash" if nan_count else "undefined_slash"
    candidate = encoded.replace(b"undefined", b"/")
    if nan_count:
        candidate = candidate.replace(b"NaN", b"//")
        candidate += b"=" * (-len(candidate) % 4)
    try:
        decoded = base64.b64decode(candidate, validate=True)
    except ValueError:
        return {"suspected_encoding": signature, "substitutions": count,
                "nan_tokens": nan_count, "candidate_decode_valid": False}
    result = {"suspected_encoding": signature, "substitutions": count,
              "nan_tokens": nan_count, "candidate_decode_valid": True, "candidate_bytes": len(decoded)}
    if len(decoded) >= 12 and decoded[:4] == b"glTF":
        version, declared = struct.unpack_from("<II", decoded, 4)
        result.update(candidate_version=version, candidate_declared_bytes=declared,
                      candidate_length_delta=len(decoded) - declared)
    return result


def inspect_glb(raw: bytes):
    """Return (document, normalised bytes, findings), or raise with findings.

    Enforces the self-contained JSON/BIN envelope and buffer-view bounds.
    Does not validate every glTF accessor or predict editor/render success.
    """
    details = {"actual_bytes": len(raw), "sha256": hashlib.sha256(raw).hexdigest()}
    if len(raw) >= 12:
        magic, version, declared = struct.unpack_from("<4sII", raw)
        details.update(magic=magic.hex(), version=version, declared_bytes=declared)
    else:
        magic, version, declared = b"", None, None
    if magic != b"glTF" or version != 2 or declared != len(raw):
        details.update(_encoding_diagnosis(raw))
        _reject("Invalid GLB v2 header or declared file length; obtain an intact source", details)
    if len(raw) < 28:
        _reject("Missing JSON/BIN chunk headers", details)
    cursor = 12
    chunks = []
    while cursor < len(raw):
        if len(raw) - cursor < 8:
            _reject(f"Incomplete chunk header at byte {cursor}", details)
        size, kind = struct.unpack_from("<I4s", raw, cursor)
        start = cursor + 8
        end = start + size
        if size % 4 or end > len(raw):
            _reject(f"Unaligned or truncated chunk at byte {cursor}", details)
        chunks.append((kind, start, end))
        cursor = end
    if [chunk[0] for chunk in chunks] != [b"JSON", b"BIN\x00"]:
        _reject("Expected exactly one JSON chunk followed by one embedded BIN chunk", details)
    _, json_start, json_end = chunks[0]
    _, bin_start, bin_end = chunks[1]
    json_chunk = raw[json_start:json_end]
    # NUL is illegal JSON padding. Accept a trailing run only, not embedded
    # NULs; preserve the chunk size and every byte of the BIN payload.
    cleaned = json_chunk.rstrip(b"\x00")
    nul_count = len(json_chunk) - len(cleaned)
    details.update(json_bytes=len(json_chunk), bin_bytes=bin_end - bin_start,
                   json_nul_padding=nul_count)
    if nul_count > 3:
        _reject("More than three bytes of NUL JSON padding", details)
    try:
        doc = json.loads(cleaned.decode("utf-8"))
    except (ValueError, UnicodeError) as exc:
        _reject(f"Invalid JSON chunk: {exc}", details)
    if not isinstance(doc, dict) or not isinstance(doc.get("asset"), dict) or doc["asset"].get("version") != "2.0":
        _reject("JSON asset version is not glTF 2.0", details)
    buffers = doc.get("buffers")
    if not isinstance(buffers, list) or len(buffers) != 1 or not isinstance(buffers[0], dict) or "uri" in buffers[0]:
        _reject("Expected one embedded buffer with no external URI", details)
    payload_size = buffers[0].get("byteLength")
    bin_size = bin_end - bin_start
    if type(payload_size) is not int or not 0 < payload_size <= bin_size or bin_size - payload_size > 3:
        _reject("Embedded buffer length disagrees with BIN chunk", details)
    if any(raw[bin_start + payload_size:bin_end]):
        _reject("Nonzero BIN padding", details)
    views = doc.get("bufferViews", [])
    if not isinstance(views, list):
        _reject("Invalid bufferViews array", details)
    for i, view in enumerate(views):
        if not isinstance(view, dict) or type(view.get("buffer")) is not int or view["buffer"] != 0:
            _reject(f"Invalid buffer reference in bufferView {i}", details)
        offset, size = view.get("byteOffset", 0), view.get("byteLength")
        if type(offset) is not int or type(size) is not int or offset < 0 or size <= 0 or offset + size > payload_size:
            _reject(f"Out-of-range bufferView {i}", details)
    normalised = raw
    if nul_count:
        normalised = raw[:json_start] + cleaned + b" " * nul_count + raw[json_end:]
    details.update(status="valid_with_padding_fix" if nul_count else "valid",
                   buffer_views=len(views), normalised_sha256=hashlib.sha256(normalised).hexdigest())
    return doc, normalised, details


def audit_directory(directory: Path):
    findings = {}
    for source in sorted(directory.glob("*.glb")):
        try:
            _, _, details = inspect_glb(source.read_bytes())
        except GLBIntegrityError as exc:
            details = {**exc.details, "status": "invalid", "error": str(exc)}
        except OSError as exc:
            details = {"status": "invalid", "error": str(exc)}
        findings[source.name] = details
    if not findings:
        raise ValueError(f"No .glb files found in {directory}")
    return findings


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--directory", type=Path, default=Path(__file__).resolve().parents[1] / "SourceAssets" / "Characters")
    parser.add_argument("--report-only", action="store_true", help="Exit successfully even when invalid files are found")
    args = parser.parse_args()
    try:
        results = audit_directory(args.directory)
    except ValueError as exc:
        parser.error(str(exc))
    invalid = sum(row["status"] == "invalid" for row in results.values())
    print(json.dumps({"total": len(results), "invalid": invalid,
                      "rendering_verified": False, "files": results}, indent=2))
    return 1 if invalid and not args.report_only else 0


if __name__ == "__main__":
    raise SystemExit(main())
