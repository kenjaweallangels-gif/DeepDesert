import unreal as u
for n in ('Titanium','Graphite'):
 a=u.load_asset('/Game/'+n)
 a.set_editor_property('used_with_instanced_static_meshes',True)
 u.MaterialEditingLibrary.recompile_material(a)
 assert u.EditorAssetLibrary.save_loaded_asset(a,False)
