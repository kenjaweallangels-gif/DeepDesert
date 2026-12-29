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

# Each tooth is unwrapped root to tip. Integer offsets distinguish adjacent teeth.
body="""
float f=frac(UV.y);
float2 p=UV*float2(35,12);
float stria=h.n(p*float2(2.4,.61)+.31*h.n(p*.48));
float lamina=h.n(p*float2(.35,6.1)+.26*stria);
float chalk=h.n(p*float2(.23,.71));
float pore=h.n(p*7.9);
float root=smoothstep(.03,.46,f+.16*chalk-.13*stria);
float tip=smoothstep(.48,.96,f);
float erosion=1-smoothstep(.012,.065,abs(stria-.41));
float patina=.67+.17*lamina+.15*chalk+.08*pore-.19*erosion*(1-tip);
float3 shade=lerp(float3(.114,.042,.016),float3(.65,.46,.24),root);
shade=lerp(shade,float3(.84,.72,.52),tip);
"""
surface('Dentine',body,'shade*patina','.34+.18*stria+.12*lamina-.11*tip','float3(0,0,1)',local=True)
