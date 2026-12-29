"""Rest-space mineral layers for broken slabs. Height derivatives use live world tangents."""
from pathlib import Path
src=(Path(__file__).parent/'sediment19.py').read_text()
exec(src[:src.index('def surface(')])
body=geo=src.split('geo="""')[1].split('"""')[0]
body+=(Path(__file__).parent/'surfaces34.py').read_text().split('body=geo+"""')[1].split('"""')[0].replace('pos+float3(570,662,5.2)','float3(Seat,Height.x)*.01')
def rock_material():
 name='Flake35'
 m=u.load_asset('/Game/'+name) if u.EditorAssetLibrary.does_asset_exist('/Game/'+name) else assets.create_asset(name,'/Game',u.Material,u.MaterialFactoryNew())
 edit.delete_all_material_expressions(m)
 m.set_editor_property('tangent_space_normal',False)
 def node(t,x,y):return edit.create_material_expression(m,t,x,y)
 nodes=[node(u.MaterialExpressionWorldPosition,-990,-150)]
 for i in range(2):
  n=node(u.MaterialExpressionTextureCoordinate,-990,i*185+15);n.set_editor_property('coordinate_index',i);nodes.append(n)
 pr=u.MaterialProperty
 for j,(prop,expr) in enumerate([(pr.MP_BASE_COLOR,'tone'),(pr.MP_NORMAL,'normalize(N-sign(det)*(ddx(relief)*U+ddy(relief)*V)/max(1e-10,abs(det)))'),(pr.MP_ROUGHNESS,'clamp(.895-.24*lacquer+.061*grit+.058*pores,.64,.988)')]):
  shader=node(u.MaterialExpressionCustom,-580,j*263-142)
  inputs=[]
  for key in ['P','Seat','Height']:
   pin=u.CustomInput();pin.set_editor_property('input_name',key);inputs.append(pin)
  shader.set_editor_property('inputs',inputs)
  shader.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3 if j!=2 else u.CustomMaterialOutputType.CMOT_FLOAT1)
  shader.set_editor_property('code',noise+body+'\nreturn '+expr+';')
  for source,k in zip(nodes,['P','Seat','Height']):assert edit.connect_material_expressions(source,'',shader,k)
  if not j:
   paint=node(u.MaterialExpressionVertexColor,-395,-280)
   mul=node(u.MaterialExpressionMultiply,-187,-191)
   assert edit.connect_material_expressions(shader,'',mul,'A')
   assert edit.connect_material_expressions(paint,'',mul,'B')
   shader=mul
  assert edit.connect_material_property(shader,'',prop)
 spec=node(u.MaterialExpressionConstant,-165,315);spec.set_editor_property('r',.16)
 assert edit.connect_material_property(spec,'',pr.MP_SPECULAR)
 edit.recompile_material(m);assert u.EditorAssetLibrary.save_loaded_asset(m,False)
rock_material()
