import unreal as u
edit=u.MaterialEditingLibrary
assets=u.AssetToolsHelpers.get_asset_tools()
name='Haboob'
path='/Game/'+name
asset=u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else assets.create_asset(name,'/Game',u.Material,u.MaterialFactoryNew())
edit.delete_all_material_expressions(asset)
asset.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
asset.set_editor_property('two_sided',True)
asset.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
def node(t,x,y):
 return edit.create_material_expression(asset,t,x,y)
uv=node(u.MaterialExpressionTextureCoordinate,-850,0)
tint=node(u.MaterialExpressionVertexColor,-850,300)
body="""
struct Field {
 float hash(float2 p){float3 q=frac(p.xyx*float3(.1031,.103,.0973)); q+=dot(q,q.yzx+33.33); return frac((q.x+q.y)*q.z);}
 float n(float2 p){
 float2 i=floor(p),f=frac(p); f=f*f*(3-2*f);
 return lerp(lerp(hash(i),hash(i+float2(1,0)),f.x),lerp(hash(i+float2(0,1)),hash(i+1),f.x),f.y);
 }
 float fb(float2 p){
  float2 r=float2(.8*p.x+.6*p.y,-.6*p.x+.8*p.y);
  return .49*n(p)+.26*n(r*2.21)+.14*n(p*4.76)+.07*n(r*9.54)+.04*n(p*19.06);
 }
};
Field h;
float2 p=UV*float2(1.46,2.1);
float a=h.fb(p*.65);
float2 warped=p+.88*float2(a,h.n(p*1.63+13.8));
float billow=h.fb(warped*1.79);
float fleck=h.fb(warped*5.7+billow*.6);
float top=.62+.29*a+.24*billow+.089*fleck;
float thickness=saturate((top-UV.y)*8);
float density=smoothstep(.04,.68,.55*billow+.30*fleck+.15*a);
float lighting=saturate(.07+.38*billow+.25*fleck+.41*smoothstep(.19,.97,UV.y)+.11*density);
"""
def custom(code,vec,y):
 n=node(u.MaterialExpressionCustom,-480,y)
 arg=u.CustomInput()
 arg.set_editor_property('input_name','UV')
 n.set_editor_property('inputs',[arg])
 n.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3 if vec else u.CustomMaterialOutputType.CMOT_FLOAT1)
 n.set_editor_property('code',body+'\nreturn '+code+';')
 assert edit.connect_material_expressions(uv,'',n,'UV')
 return n
def mul(a,x,b,y):
 m=node(u.MaterialExpressionMultiply,-190,y)
 assert edit.connect_material_expressions(a,x,m,'A')
 assert edit.connect_material_expressions(b,'',m,'B')
 return m
depth=node(u.MaterialExpressionDepthFade,-450,640)
depth.set_editor_property('fade_distance_default',830.)
opacity=custom('thickness*(.72+.28*density)',False,380)
soft=mul(tint,'A',opacity,440)
assert edit.connect_material_property(mul(soft,'',depth,670),'',u.MaterialProperty.MP_OPACITY)
color=custom('lerp(float3(.041,.016,.009),float3(.69,.362,.155),lighting*lighting)*(.67+.52*density)',True,0)
assert edit.connect_material_property(color,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
edit.recompile_material(asset)
assert u.EditorAssetLibrary.save_loaded_asset(asset,False)
