"""Optional production packs: inspect native structure without claiming visual approval."""
import json
from pathlib import Path

PACKAGES = {
    "player": "/Game/ProductionCharacters/Player/DA_Player",
    "guard": "/Game/ProductionCharacters/Guard/DA_Guard",
}


def audit(project, editor=None):
    if editor is None:
        import unreal as editor
    rows = []
    for role, package in PACKAGES.items():
        row = {"role": role, "package": package, "status": "awaiting_assets",
               "native_structure_verified": False, "visual_verified": False}
        try:
            if editor.EditorAssetLibrary.does_asset_exist(package):
                asset = editor.EditorAssetLibrary.load_asset(package)
                expected_role = getattr(editor.MGProductionRole, role.upper())
                if not isinstance(asset, editor.MGProductionCharacterPack):
                    row.update(status="rejected", issue="Incorrect data asset class")
                elif asset.get_editor_property("role") != expected_role:
                    row.update(status="rejected", issue="Incorrect role")
                else:
                    issue = asset.get_validation_issue()
                    row["issue"] = issue
                    if issue:
                        row["status"] = "rejected"
                    else:
                        approved = (asset.get_editor_property("approved_for_runtime")
                                    and asset.get_editor_property("reviewed_by").strip())
                        row.update(status="reviewed_runtime_candidate" if approved
                                   else "candidate_structurally_ready",
                                   native_structure_verified=True)
        except Exception as exc:
            row.update(status="audit_error", issue=str(exc))
        if row["status"] in ("rejected", "audit_error"):
            editor.log_warning("MG character intake: {}: {}".format(package, row.get("issue")))
        rows.append(row)
    report = Path(project) / "Saved" / "ProductionCharacterAudit.json"
    report.parent.mkdir(parents=True, exist_ok=True)
    report.write_text(json.dumps({"packs": rows, "rendering_verified": False,
                                  "packaged_playtest_verified": False}, indent=2), encoding="utf-8")
    editor.log("MG production character audit: " + str(report))
    return rows
