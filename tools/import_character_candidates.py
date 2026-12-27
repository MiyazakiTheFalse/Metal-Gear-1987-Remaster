"""Opt-in import of reviewed-in-studio, anonymous character studies (UE editor only).

Source package is separate from the runtime asset pack. This never creates,
modifies or approves the runtime DataAsset or overwrites artist assets.
"""
import hashlib
import json
import sys
from pathlib import Path

STEMS = ("Guard", "Operative")
CLIPS = {"Idle", "Walk", "Run", "CrouchWalk"}
ROOT = "/Game/CharacterReview/Candidates/V1"
MARKER = "MGCharacterCandidateSourceSHA256"


def checked_file(root, relative, manifest):
    path = root / relative
    digest = hashlib.sha256(path.read_bytes()).hexdigest()
    if manifest.get("sha256", {}).get(relative) != digest:
        raise ValueError("Candidate source is absent from manifest or changed: " + relative)
    return path, digest


def validate_sources(root, repo):
    """Verify embedded binary envelopes, exact clip names and source hashes."""
    sys.path.insert(0, str(repo / "unreal/MGRemaster/Content/Python"))
    from glb_integrity import inspect_glb
    manifest = json.loads((root / "CandidateManifest.json").read_text(encoding="utf-8"))
    if manifest.get("schema") != 1 or manifest.get("runtime_approved") is not False:
        raise ValueError("Expected the unapproved candidate release manifest")
    result = {}
    for stem in STEMS:
        rel = f"{stem}/{stem}Candidate.glb"
        path, digest = checked_file(root, rel, manifest)
        doc, normalised, findings = inspect_glb(path.read_bytes())
        if findings["status"] != "valid" or len(doc.get("skins", [])) != 1:
            raise ValueError("Invalid embedded source or skin count: " + stem)
        skin = doc["skins"][0]
        if len(skin["joints"]) != 47:
            raise ValueError("Expected the shared 47-joint prototype rig: " + stem)
        if {a.get("name") for a in doc.get("animations", [])} != CLIPS:
            raise ValueError("Unexpected source take inventory: " + stem)
        if not doc.get("images") or any("uri" in im for im in doc["images"]):
            raise ValueError("Missing embedded PBR images: " + stem)
        if not any(m.get("normalTexture") for m in doc["materials"]):
            raise ValueError("Missing normal maps: " + stem)
        lods = [checked_file(root, f"{stem}/SK_{stem}Candidate_LOD{i}.fbx", manifest)[0]
                for i in (0, 1, 2)]
        for clip in CLIPS:
            checked_file(root, f"{stem}/Animations/{clip}.fbx", manifest)
        result[stem] = dict(glb=path, sha256=digest, lods=lods)
    return result


def import_candidates(root, repo, project):
    import unreal
    sources = validate_sources(Path(root), Path(repo))
    lib = unreal.EditorAssetLibrary
    editor = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem)
    reports = []
    for stem, source in sources.items():
        folder = ROOT + "/" + stem
        target = f"{folder}/SK_{stem}Candidate"
        row = {"role": stem, "status": "unverified", "runtime_approved": False,
               "rendering_verified": False, "source_sha256": source["sha256"]}
        try:
            if lib.does_asset_exist(target):
                mesh = lib.load_asset(target)
                if lib.get_metadata_tag(mesh, MARKER) != source["sha256"]:
                    raise RuntimeError("Existing candidate differs or is not owned; preserving " + target)
            else:
                if lib.does_directory_exist(folder) and lib.list_assets(folder, recursive=True, include_folder=False):
                    raise RuntimeError("Existing partial/artist content; review folder without overwriting " + folder)
                task = unreal.AssetImportTask()
                for k, v in dict(filename=str(source["glb"]), destination_path=folder,
                                 destination_name=f"SK_{stem}Candidate",
                                 automated=True, replace_existing=False, save=True).items():
                    task.set_editor_property(k, v)
                unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
                paths = list(task.get_editor_property("imported_object_paths") or [])
                meshes = [p for p in paths if isinstance(lib.load_asset(p), unreal.SkeletalMesh)]
                if len(meshes) != 1:
                    raise RuntimeError(f"Expected one native SkeletalMesh; imported {paths}")
                if not lib.does_asset_exist(target) and not lib.rename_asset(meshes[0], target):
                    raise RuntimeError("Cannot organize imported candidate mesh")
                mesh = lib.load_asset(target)
                lib.set_metadata_tag(mesh, MARKER, source["sha256"])
                lib.save_asset(target, only_if_is_dirty=False)
            if not isinstance(mesh, unreal.SkeletalMesh):
                raise RuntimeError("Wrong native candidate type")
            skeleton = mesh.get_editor_property("skeleton")
            if skeleton is None:
                raise RuntimeError("No native Skeleton")
            row["mesh"] = target
            row["native_lods"] = editor.get_lod_count(mesh)
            # Attempt only missing LODs; never modify reviewed existing ones.
            for i in (1, 2):
                if editor.get_lod_count(mesh) <= i:
                    if editor.import_lod(mesh, i, str(source["lods"][i])) != i:
                        row.setdefault("issues", []).append(f"LOD {i} requires manual FBX/skeleton review")
                        break
            lib.save_asset(target, only_if_is_dirty=False)
            row["native_lods"] = editor.get_lod_count(mesh)
            row["materials"] = []
            for slot in mesh.get_editor_property("materials"):
                mat = slot.get_editor_property("material_interface")
                row["materials"].append(mat.get_path_name() if mat else None)
            found = {}
            paths = lib.list_assets(folder, recursive=True, include_folder=False)
            for p in paths:
                anim = lib.load_asset(p)
                if isinstance(anim, unreal.AnimSequence) and anim.get_editor_property("skeleton") == skeleton:
                    name = anim.get_name().casefold()
                    for clip in CLIPS:
                        if name == clip.casefold() or name.endswith("_" + clip.casefold()) or name.endswith("candidate" + clip.casefold()):
                            found.setdefault(clip, []).append(str(p))
            row["clips"] = found
            row["missing_or_ambiguous_clips"] = sorted(c for c in CLIPS if len(found.get(c, [])) != 1)
            if row["missing_or_ambiguous_clips"]:
                row.setdefault("issues", []).append("Import missing named take FBXs against verified compatible skeleton; never substitute stand-ins")
            if not row["materials"] or any(not m for m in row["materials"]):
                row.setdefault("issues", []).append("Unassigned material slot")
            row["status"] = "native_candidate_staged" if not row.get("issues") else "native_candidate_needs_review"
        except Exception as exc:
            row.update(status="native_import_error", error=str(exc))
            unreal.log_warning(f"Character candidate {stem}: {exc}")
        reports.append(row)
    report = Path(project) / "Saved" / "CharacterCandidateImport.json"
    report.parent.mkdir(parents=True, exist_ok=True)
    report.write_text(json.dumps({"candidates": reports, "runtime_approved": False}, indent=2), encoding="utf-8")
    unreal.log("Optional character candidate intake: " + str(report))
    return reports
