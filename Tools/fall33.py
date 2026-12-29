import unreal as u
edit=u.MaterialEditingLibrary
assets=u.AssetToolsHelpers.get_asset_tools()
name='Fall33'
path='/Game/'+name
asset=u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else assets.create_asset(name,'/Game',u.Material,u.MaterialFactoryNew())
edit.delete_all_material_expressions(asset)
asset.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
asset.set_editor_property('two_sided',True)
asset.set_editor_property('shading_model',u.MaterialShadingModel.MSM_DEFAULT_LIT)
asset.set_editor_property('translucency_lighting_mode',u.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL)
def node(t,x,y):
 return edit.create_material_expression(asset,t,x,y)
uv=node(u.MaterialExpressionTextureCoordinate,-850,0)
tint=node(u.MaterialExpressionVertexColor,-850,300)
n=node(u.MaterialExpressionCustom,-470,100)
args=[]
for key in ('UV','Fade'):
 a=u.CustomInput()
 a.set_editor_property('input_name',key)
 args.append(a)
n.set_editor_property('inputs',args)
n.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT1)
n.set_editor_property('code',"""
struct Field {
 float hash(float2 p){float3 q=frac(p.xyx*float3(.1031,.103,.0973)); q+=dot(q,q.yzx+33.33); return frac((q.x+q.y)*q.z);}
 float n(float2 p){
 float2 i=floor(p),f=frac(p); f=f*f*(3-2*f);
 return lerp(lerp(hash(i),hash(i+float2(1,0)),f.x),lerp(hash(i+float2(0,1)),hash(i+1),f.x),f.y);
 }
};
Field h;
float2 p=UV*2-1;
float2 q=p+.17*float2(h.n(4*p),h.n(4*p+19));
float c=.40*h.n(q*2.7)+.32*h.n(q*6)+.19*h.n(q*13)+.09*h.n(q*33);
return saturate(Fade*pow(saturate(1-dot(p,p)),1.9)*saturate(c*1.54-.075));
""")
assert edit.connect_material_expressions(uv,'',n,'UV')
assert edit.connect_material_expressions(tint,'A',n,'Fade')
depth=node(u.MaterialExpressionDepthFade,-450,530)
depth.set_editor_property('fade_distance_default',2.4)
soft=node(u.MaterialExpressionMultiply,-210,320)
assert edit.connect_material_expressions(n,'',soft,'A')
assert edit.connect_material_expressions(depth,'',soft,'B')
assert edit.connect_material_property(soft,'',u.MaterialProperty.MP_OPACITY)
assert edit.connect_material_property(tint,'',u.MaterialProperty.MP_BASE_COLOR)
edit.recompile_material(asset)
assert u.EditorAssetLibrary.save_loaded_asset(asset,False)
