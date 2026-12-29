import unreal as u
edit=u.MaterialEditingLibrary
assets=u.AssetToolsHelpers.get_asset_tools()
noise="""
struct Field {
 float hash(float2 p){
  float3 q=frac(p.xyx*float3(.1031,.103,.0973));
  q+=dot(q,q.yzx+33.33);
  return frac((q.x+q.y)*q.z);
 }
 float n(float2 p){
  float2 i=floor(p),f=frac(p);
  f=f*f*(3-2*f);
  return lerp(lerp(hash(i),hash(i+float2(1,0)),f.x),lerp(hash(i+float2(0,1)),hash(i+1),f.x),f.y);
 }
};
Field h;
"""
def surface(name,body,albedo,rough,normal,metal='0',local=False):
 path='/Game/'+name
 a=u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else assets.create_asset(name,'/Game',u.Material,u.MaterialFactoryNew())
 edit.delete_all_material_expressions(a)
 a.set_editor_property('tangent_space_normal',local)
 if local:a.set_editor_property('used_with_instanced_static_meshes',True)
 def node(t,x,y):return edit.create_material_expression(a,t,x,y)
 src=node(u.MaterialExpressionTextureCoordinate if local else u.MaterialExpressionWorldPosition,-990,0)
 def channel(prop,expr,y,vector=False):
  n=node(u.MaterialExpressionCustom,-510,y)
  inp=u.CustomInput()
  inp.set_editor_property('input_name','UV' if local else 'P')
  n.set_editor_property('inputs',[inp])
  n.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3 if vector else u.CustomMaterialOutputType.CMOT_FLOAT1)
  n.set_editor_property('code',noise+body+'\nreturn '+expr+';')
  assert edit.connect_material_expressions(src,'',n,'UV' if local else 'P')
  assert edit.connect_material_property(n,'',prop)
 pr=u.MaterialProperty
 channel(pr.MP_BASE_COLOR,albedo,0,True)
 channel(pr.MP_ROUGHNESS,rough,320)
 channel(pr.MP_NORMAL,normal,660,True)
 if metal!='0':channel(pr.MP_METALLIC,metal,980)
 edit.recompile_material(a)
 assert u.EditorAssetLibrary.save_loaded_asset(a,False)
 u.log('SURFACE '+name)

# Cylindrical coordinates stay anchored to the rest pose as the neck flexes.
body="""
float2 p=UV*float2(213,128);
float hue=h.n(p*.27);
float chips=h.n(p*3.1);
float cuts=h.n(float2(p.x*3,p.y*.65)+.39*chips);
float scale=h.n(float2(p.x*1.6,p.y*.24)+.34*hue);
float pit=h.n(p*13);
float edge=1-smoothstep(.03,.13,abs(cuts-.43));
float stain=smoothstep(.23,.74,scale*.37+hue*.3+chips*.33);
float ridge=.53+.24*pit+.19*chips+.26*cuts-.23*edge;
"""
for name,dark,light in [('Crown',(.036,.017,.013),(.265,.123,.052)),('Plates',(.058,.027,.014),(.335,.184,.078)),('Gullet',(.018,.006,.003),(.19,.041,.016))]:
 surface(name,body,'lerp(float3'+str(dark)+',float3'+str(light)+',stain)*ridge','.79+.13*pit-.08*hue','float3(0,0,1)',local=True)
