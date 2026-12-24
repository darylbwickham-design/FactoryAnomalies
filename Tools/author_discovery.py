"""Cook-ready editor import of the recovered discovery preview."""

import json
from pathlib import Path
import unreal as ue

owner = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())) / "Mods/FactoryAnomalies"
source = owner / "Developer/MercerSphere.png"
task = ue.AssetImportTask()
task.set_editor_property("filename", str(source))
task.set_editor_property("destination_path", "/FactoryAnomalies/Discovery")
task.set_editor_property("automated", True)
task.set_editor_property("replace_existing", True)
task.set_editor_property("save", True)
ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
texture = ue.EditorAssetLibrary.load_asset("/FactoryAnomalies/Discovery/MercerSphere")
if texture is None:
    raise RuntimeError("Mercer Sphere artwork did not import")
texture.set_editor_property("lod_group", ue.TextureGroup.TEXTUREGROUP_UI)
texture.set_editor_property("never_stream", True)
if not ue.EditorAssetLibrary.save_loaded_asset(texture, only_if_is_dirty=False):
    raise RuntimeError("Could not save the discovery preview")
finish_path = "/FactoryAnomalies/Discovery/M_MercerAlloy"
if ue.EditorAssetLibrary.does_asset_exist(finish_path):
    finish = ue.EditorAssetLibrary.load_asset(finish_path)
else:
    finish = ue.AssetToolsHelpers.get_asset_tools().create_asset(
        "M_MercerAlloy", "/FactoryAnomalies/Discovery", ue.Material, ue.MaterialFactoryNew()
    )
    library = ue.MaterialEditingLibrary
    color = library.create_material_expression(finish, ue.MaterialExpressionConstant3Vector, -280, -70)
    color.set_editor_property("constant", ue.LinearColor(0.36, 0.38, 0.41, 1.0))
    library.connect_material_property(color, "", ue.MaterialProperty.MP_BASE_COLOR)
    for y, prop, value in ((40, ue.MaterialProperty.MP_METALLIC, 0.93),
                           (130, ue.MaterialProperty.MP_ROUGHNESS, 0.25)):
        node = library.create_material_expression(finish, ue.MaterialExpressionConstant, -280, y)
        node.set_editor_property("r", value)
        library.connect_material_property(node, "", prop)
    library.recompile_material(finish)
    if not ue.EditorAssetLibrary.save_loaded_asset(finish, only_if_is_dirty=False):
        raise RuntimeError("Could not save the metallic appearance")
registry = ue.AssetRegistryHelpers.get_asset_registry()
registry.scan_paths_synchronous(["/FactoryAnomalies/Discovery"], True)
options = ue.AssetRegistryDependencyOptions(include_soft_package_references=True,
                                            include_hard_package_references=True)
references = {}
for package in ("/FactoryAnomalies/Discovery/MercerSphere", finish_path):
    dependencies = [str(dep) for dep in registry.get_dependencies(package, options) or []]
    if any(not dep.startswith(("/Script/", "/Engine/")) for dep in dependencies):
        raise RuntimeError(f"Unexpected dependencies for {package}: {dependencies}")
    references[package] = dependencies
(owner / "Developer/editor-references.json").write_text(json.dumps(references, indent=2), encoding="utf-8")
ue.log("Factory Anomalies discovery preview authored")
