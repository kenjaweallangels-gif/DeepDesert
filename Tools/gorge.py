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
  if name=='Aeolian' and prop==u.MaterialProperty.MP_BASE_COLOR:
   paint=node(u.MaterialExpressionVertexColor,-440,-190)
   mul=node(u.MaterialExpressionMultiply,-210,-50)
   assert edit.connect_material_expressions(n,'',mul,'A')
   assert edit.connect_material_expressions(paint,'',mul,'B')
   n=mul
  assert edit.connect_material_property(n,'',prop)
 pr=u.MaterialProperty
 channel(pr.MP_BASE_COLOR,albedo,0,True)
 channel(pr.MP_ROUGHNESS,rough,320)
 channel(pr.MP_NORMAL,normal,660,True)
 if metal!='0':channel(pr.MP_METALLIC,metal,980)
 edit.recompile_material(a)
 assert u.EditorAssetLibrary.save_loaded_asset(a,False)
 u.log('SURFACE '+name)

# Filter each frequency band before generating screen-space height derivatives.
geo="""
float3 pos=P*.01;
float3 dx=ddx(pos),dy=ddy(pos),N=normalize(Parameters.TangentToWorld[2]);
float pixel=max(length(dx),length(dy));
float3 U=cross(dy,N),V=cross(N,dx);
float det=dot(dx,U);
"""
bump="normalize(N-sign(det)*(ddx(relief)*U+ddy(relief)*V)/max(1e-10,abs(det)))"
sand=geo+"""
float2 p=pos.xy,q=float2(.78*p.x+.63*p.y,-.63*p.x+.78*p.y);
float patch=h.n(p*.047)*.52+h.n(p*.29)*.27+h.n(p*1.1)*.14+h.n(p*5)*.07;
float mottle=h.n(p*3.1);
float band=h.n(float2(q.x*7,q.y*.7)+1.2*mottle);
float fine=1-smoothstep(.0012,.006,pixel);
float grit=(h.hash(floor(float2(.8*p.x+.6*p.y,.8*p.y-.6*p.x)*820))-.5)*fine;
float grains=(h.n(152*p)-.5)*(1-smoothstep(.002,.016,pixel));
float sweep=h.n(q*float2(23,3)+mottle)*(1-smoothstep(.012,.065,pixel));
float crust=smoothstep(.38,.93,h.n(p*1.23)+.23*(band-.6));
float iron=smoothstep(.62,.95,h.n(float2(q.x*1.65,q.y*.36)+mottle*.47))*crust;
float relief=.00075*grit+.0018*grains+.0014*sweep+.0014*band;
float3 pigment=lerp(float3(.32,.147,.054),float3(.74,.49,.263),patch);
"""
surface('Aeolian',sand,'pigment*(.90+.098*band+.07*sweep+.25*grains+.33*grit-.27*iron)','saturate(.81+.1*grit+.08*grains-.09*crust)',bump)
cliff=geo+"""
float2 p=float2(pos.x+.61*pos.y,pos.z+.37*pos.y);
float m=h.n(p*.29);
float pits=h.n(p*13.7+.31*h.n(p*3.8));
float bed=pos.z+.08*pos.x+.024*pos.y+.16*h.n(pos.xy*.31)+.032*h.n(p*2.7);
float vein=h.n(float2(p.x*.43,bed*4.8));
float flake=h.n(float2(p.x*3.7,bed*51+.61*pits))*(1-smoothstep(.007,.034,pixel));
float split=h.n(float2(pos.x*.63-pos.y*.39+.04*pos.z,bed*.21)+.126*h.n(p*1.5)+.031*pits);
float crack=(1-smoothstep(.002,.022,abs(split-.53)))*smoothstep(.26,.64,m+.13*vein);
float crossbed=sin(95*bed+7*h.n(p*.6)+.4*pits)*(1-smoothstep(.008,.05,pixel));
float patina=h.n(float2(p.x*.87,bed*.08)+.15*vein);
float pore=(h.n(p*114)-.5)*(1-smoothstep(.002,.019,pixel));
float dust=smoothstep(.54,.94,N.z)*smoothstep(.18,.84,m+.13*pits);
float relief=.025*vein+.0047*flake+.002*pore-.024*crack+.0016*crossbed+.008*pits;
"""
surface('Escarpment',cliff,'lerp(lerp(float3(.085,.028,.015),float3(.49,.227,.091),.45*vein+.31*m+.24*patina)*(.73+.24*pits+.19*flake+.09*crossbed+.28*pore)*(1-.68*crack),float3(.47,.263,.116)*(.65+.44*pits),dust*.78)','.83+.083*pore-.086*patina',bump)
