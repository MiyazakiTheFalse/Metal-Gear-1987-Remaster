"""Create optional, versioned in-place native gait clips from supplied poses."""
from crouch_gait import BONES, CrouchGait

import unreal

VERSION = "crouch-gait-v1"
TAG = "MGGeneratedMotion"
LIB = unreal.EditorAssetLibrary


def read_pose(sequence, mesh):
    transforms = unreal.AnimationLibrary.get_bone_poses_for_time(
        sequence, list(BONES), 0.0, False, mesh)
    if len(transforms) != len(BONES):
        raise RuntimeError("Incomplete native pose")
    result = {}
    for name, transform in zip(BONES, transforms):
        t, q, s = transform.translation, transform.rotation, transform.scale3d
        if max(abs(s.x-1), abs(s.y-1), abs(s.z-1)) > .002:
            raise RuntimeError("Non-unit leg scale requires rig-specific authoring")
        result[name] = ((t.x, t.y, t.z), (q.x, q.y, q.z, q.w))
    return result


def prepare_clip(mesh, source_path, idle_path, target):
    source, idle = LIB.load_asset(source_path), LIB.load_asset(idle_path)
    skeleton = mesh.get_editor_property("skeleton")
    if not all(isinstance(a, unreal.AnimSequence) and a.get_editor_property("skeleton") == skeleton
               for a in (source, idle)):
        raise RuntimeError("Crouch gait requires matching source sequences")
    pose = read_pose(source, mesh)
    gait = CrouchGait(pose, read_pose(idle, mesh))
    count = source.get_editor_property("number_of_sampled_keys")
    duration = source.get_editor_property("sequence_length")
    if count < 3 or duration <= 0:
        raise RuntimeError("Crouch pose has invalid animation sampling")
    # Calculate every key before touching assets, including loop closure.
    frames = [gait.frame(i/(count-1)) for i in range(count)]
    frames[-1] = frames[0]
    # Match quaternion signs throughout the curve, avoiding interpolation flips.
    for i in range(1, count):
        for name in BONES:
            if sum(a*b for a, b in zip(frames[i-1][name], frames[i][name])) < 0:
                frames[i][name] = tuple(-v for v in frames[i][name])
    if LIB.does_asset_exist(target):
        clip = LIB.load_asset(target)
        if not isinstance(clip, unreal.AnimSequence) or clip.get_editor_property("skeleton") != skeleton:
            raise RuntimeError("Existing gait asset is incompatible: " + target)
        if LIB.get_metadata_tag(clip, TAG) != VERSION:
            raise RuntimeError("Preserving unowned animation: " + target)
        return {"asset": target, "status": "existing_generated", "travel_cm_per_cycle": gait.travel_per_cycle}
    clip = LIB.duplicate_asset(source_path, target)
    if not isinstance(clip, unreal.AnimSequence):
        raise RuntimeError("Could not duplicate crouch source")
    try:
        controller = clip.get_editor_property("controller")
        tracks = {str(n) for n in clip.get_editor_property("animation_track_names")}
        if not set(BONES) <= tracks:
            raise RuntimeError("Missing leg animation tracks: " + str(set(BONES)-tracks))
        controller.open_bracket("Generate grounded crouch motion", False)
        try:
            for name in BONES:
                # The upper body/aim remains the authored clip. Only the
                # pelvis and two leg chains use the grounded gait adaptation.
                if not controller.set_bone_track_keys(
                    name, [unreal.Vector(*pose[name][0]) for _ in frames],
                    [unreal.Quat(*frame[name]) for frame in frames],
                    [unreal.Vector(1, 1, 1) for _ in frames], False):
                    raise RuntimeError("Cannot write bone track: " + name)
        finally:
            controller.close_bracket(False)
        clip.set_editor_property("enable_root_motion", False)
        clip.set_editor_property("force_root_lock", False)
        # At player rate 1.0, a gait covers 100 cm/s. Runtime scales that rate
        # by actual planar speed, independent of frame count or stride length.
        clip.set_editor_property("rate_scale", 100.0 * duration / gait.travel_per_cycle)
        LIB.set_metadata_tag(clip, TAG, VERSION)
        if not LIB.save_loaded_asset(clip, only_if_is_dirty=False):
            raise RuntimeError("Cannot save generated gait")
    except Exception:
        # Only remove the package just duplicated in this invocation; never
        # delete an existing artist animation or the original imported clip.
        LIB.delete_asset(target)
        raise
    return {"asset": target, "status": "generated", "travel_cm_per_cycle": gait.travel_per_cycle,
            "key_count": count, "rendering_verified": False}


def prepare_player_gaits(mesh, clips, animation_root):
    report = {}
    for base, name in (("Crouch", "CrouchWalk"), ("CrouchAim", "CrouchAimWalk")):
        target = f"{animation_root}_{name}_GeneratedV1"
        try:
            report[name] = prepare_clip(mesh, clips[base], clips["Idle"], target)
        except Exception as exc:
            report[name] = {"error": str(exc), "rendering_verified": False}
            unreal.log_warning(f"MG crouch gait {name}: {exc}")
    return report
