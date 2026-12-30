"""Non-destructive, offline UE generation of the sand and sandstone materials."""
from pathlib import Path
import unreal as u
edit=u.MaterialEditingLibrary
db=u.EditorAssetLibrary
prop=u.MaterialProperty
scripts=Path(__file__).parent
sand='Dune19 Sediment19 Windbed36 Crescent29 Fan22 Winnow26 Fan28 Quartz21'.split()
rock='Stone19 Strata34 Crag26 Strata22 Scarp23 Alcove33 Flake35'.split()

def link(material,slot,location,code,y,scalar=False):
    parent=edit.get_material_property_input_node(material,slot)
    assert parent
    node=edit.create_material_expression(material,u.MaterialExpressionCustom,-150,y)
    args=[]
    for name in ('Inherited42','Surface42'):
        inp=u.CustomInput()
        inp.set_editor_property('input_name',name)
        args.append(inp)
    node.set_editor_property('inputs',args)
    kind=u.CustomMaterialOutputType
    node.set_editor_property('output_type',kind.CMOT_FLOAT1 if scalar else kind.CMOT_FLOAT3)
    node.set_editor_property('code',code)
    assert edit.connect_material_expressions(parent,'',node,'Inherited42')
    assert edit.connect_material_expressions(location,'',node,'Surface42')
    assert edit.connect_material_property(node,'',slot)

bump="""
float3 tangent42=cross(xy42,n42),bitangent42=cross(n42,xx42);
float jac42=dot(tangent42,xx42);
float3 slope42=sign(jac42)*(ddx(relief42)*tangent42+ddy(relief42)*bitangent42)/max(1.e-10,abs(jac42));
return normalize(lerp(n42,Inherited42.rgb,.78)-slope42*min(1.,.43/max(.0001,length(slope42))));
"""
for name in sand+rock:
    path='/Game/M42_'+name
    if db.does_asset_exist(path):
        u.log('SURFACE42 existing '+name)
        continue
    asset=db.duplicate_asset('/Game/M39_'+name,path)
    assert asset
    code=(scripts/'relief42.hlsl').read_text()+(scripts/('sand42.hlsl' if name in sand else 'rock42.hlsl')).read_text()
    pos=edit.create_material_expression(asset,u.MaterialExpressionWorldPosition,-640,1410)
    link(asset,prop.MP_BASE_COLOR,pos,code+'return saturate(Inherited42.rgb*albedo42);',0)
    link(asset,prop.MP_ROUGHNESS,pos,code+'return clamp(Inherited42+rough42,.36,.973);',360,True)
    if not asset.get_editor_property('tangent_space_normal') and edit.get_material_property_input_node(asset,prop.MP_NORMAL):
        link(asset,prop.MP_NORMAL,pos,code+bump,710)
    edit.recompile_material(asset)
    assert db.save_loaded_asset(asset,False)
    u.log('SURFACE42 saved '+name+' tangent='+str(asset.get_editor_property('tangent_space_normal')))
