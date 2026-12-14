"""Create an editable native DataTable; never overwrite artist edits."""
from pathlib import Path
import unreal

PACKAGE = "/Game/Equipment/DT_EquipmentCatalog"
def prepare_equipment_catalog(repo):
    lib = unreal.EditorAssetLibrary
    row_struct = unreal.load_object(None, "/Script/MGRemaster.MGEquipmentCatalogRow")
    if not row_struct:
        raise RuntimeError("Compile MGRemaster before creating equipment catalog")
    if not lib.does_asset_exist(PACKAGE):
        factory = unreal.DataTableFactory()
        factory.set_editor_property("struct", row_struct)
        table = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            "DT_EquipmentCatalog", "/Game/Equipment", unreal.DataTable, factory)
        if not table:
            raise RuntimeError("Unable to create native equipment table")
        csv = str(Path(repo) / "assets/equipment/equipment_catalog.csv")
        if not unreal.DataTableFunctionLibrary.fill_data_table_from_csv_file(table, csv, row_struct):
            # Remove only the newly created failed import, never an existing artist asset.
            lib.delete_asset(PACKAGE)
            raise RuntimeError("Equipment catalog import failed")
        if not lib.save_loaded_asset(table):
            raise RuntimeError("Equipment catalog save failed")
    table = lib.load_asset(PACKAGE)
    if not isinstance(table, unreal.DataTable):
        raise RuntimeError("Wrong asset type: " + PACKAGE)
    if table.get_editor_property("row_struct") != row_struct:
        raise RuntimeError("Wrong equipment DataTable row structure: " + PACKAGE)
    import csv
    with (Path(repo) / "assets/equipment/equipment_catalog.csv").open(encoding="utf-8", newline="") as source:
        expected = {r["Name"] for r in csv.DictReader(source)}
    actual = {str(n) for n in unreal.DataTableFunctionLibrary.get_data_table_row_names(table)}
    if not expected <= actual:
        # Existing asset is artist-owned. Export, merge only missing rows, then import.
        # Do not overwrite edits: missing IDs are actionable rather than silently reset.
        missing = sorted(expected - actual)
        unreal.log_warning("Add missing catalogue rows in Content Drawer: " + str(missing))
        raise RuntimeError("Equipment table missing stable IDs: " + str(missing))
    unreal.log("Equipment catalog validated: " + str(len(actual)) + " rows")
