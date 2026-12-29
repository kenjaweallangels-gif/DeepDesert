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
 float vol(float3 p){
  float z=floor(p.z),w=frac(p.z);
  float2 q=p.xy+float2(17,61)*fmod(z,73.);
  return lerp(n(q),n(p.xy+float2(17,61)*fmod(z+1,73.)),w*w*(3-2*w));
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
  if name!='Dune19' and prop==u.MaterialProperty.MP_BASE_COLOR:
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
 k=node(u.MaterialExpressionConstant,-165,525)
 k.set_editor_property('r',.16 if name!='Stone19' else .23)
 assert edit.connect_material_property(k,'',pr.MP_SPECULAR)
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
# Sand. Interference between two drifting wave trains makes crests die or fork.
sand=geo+"""
float2 p=pos.xy,q=float2(.84*p.x+.543*p.y,.84*p.y-.543*p.x);
float2 warp=float2(h.n(q*.255+7),h.n(q*.393-6));
float2 st=q+1.15*(warp-.5);
float sheet=h.n(st*float2(.073,.29)+h.n(q*.13));
float fan=h.n(st*float2(.47,1.42)+.47*h.n(2.45*p));
float oxide=h.n(p*.126+.53*warp);
float drift=h.n(q*float2(.115,.061)+.53*warp);
float speck=h.n(p*3.76+.25*warp);
float streak=h.n(st*float2(.81,5.1)+.57*speck);
float sorting=smoothstep(.43,.88,.61*streak+.39*fan+.16*(sheet-.45));
float loose=smoothstep(.18,.83,.44*sheet+.38*fan+.18*warp.y);
float layer=h.n(p*.022)*.49+.30*drift+.21*oxide;
float lee=smoothstep(.03,.61,dot(N.xy,float2(.84,.543)));
float coverage=(1-.81*lee)*loose*(1-smoothstep(.014,.081,pixel));
float phase=st.x*21+4.4*h.n(st*float2(.67,1.3))+2.7*st.y+1.13*fan;
float side=st.x*26.7-2.7*st.y+8*h.n(st*.51);
float blend=smoothstep(.22,.74,h.n(st*float2(.46,.79)));
float wind=lerp(sin(phase)+.27*sin(2*phase-.84),sin(side)+.19*sin(side*2-.45),blend);
float ridge=coverage*wind;
float ore=h.n(p*float2(8.7,12.4)+.47*fan);
float soft=1-smoothstep(.004,.032,pixel);
float grit=(h.n(81*q)-.5)*(1-smoothstep(.004,.022,pixel));
float coarse=(h.n(p*194+warp)-.5)*(1-smoothstep(.0018,.009,pixel));
float micro=(h.n(p*691)-.5)*(1-smoothstep(.00052,.0036,pixel));
float grains=(h.hash(floor(st*1076))-.5)*(1-smoothstep(.00038,.00195,pixel));
float basalt=smoothstep(.74,.97,h.n(p*121+3.1))*(.21+.79*sorting)*soft;
float chips=smoothstep(.76,.97,h.n(p*31.7+speck*.22))*sorting*(1-smoothstep(.012,.049,pixel));
float swale=(h.n(st*float2(1.38,8.35))-.5)*(1-smoothstep(.03,.19,pixel));
float streaks=h.n(float2(q.x*.033,q.y*.245)+warp*.51+.22*sheet);
float3 pigment=lerp(float3(.278,.120,.046),float3(.699,.483,.282),saturate(layer+.24*(sheet-.5)+.22*(streaks-.5)));
pigment=lerp(pigment,float3(.275,.141,.064),sorting*.35);
float shade=.944+.082*ridge+.104*swale+.126*(speck-.5)+.136*(ore-.5)*soft+.12*(fan-.5)-.38*chips-.44*basalt;
float relief=.0046*ridge+.003*swale+.00097*soft*ore+.00157*grit+.001*coarse+.00031*micro+.00013*grains+.0015*chips+.00078*basalt;
"""
for name in ['Dune19','Sediment19']:
 surface(name,sand,'pigment*(shade+.235*grit+.33*coarse+.38*micro+.23*grains)','clamp(.922+.078*(fan-.5)+.074*coarse-.07*basalt,.81,.99)',bump)

# Layered, fissured sandstone. Density noise uses all three coordinates.
rock=geo+"""
float3 p=pos;
float3 coarse=p*.54;
float stain=h.vol(coarse+41.);
float facet=h.vol(p*1.52+.22*stain);
float crust=h.vol(p*5.87+facet*.32);
float stratum=p.z+.08*p.x+.024*p.y+.24*h.vol(p*.28)+.043*facet+.012*crust;
float layer=h.n(float2(stratum*2.35,.17*p.x+.21*p.y));
float bed=h.n(float2(stratum*8.15,.85*p.x-.72*p.y)+.08*facet);
float thin=h.n(float2(stratum*37.2,p.x*2.17+p.y*1.83)+.39*crust)-.5;
float joint=h.vol(float3(.81*p.x,.94*p.y,.145*stratum)+.12*facet+.034*crust);
float fissure=(1-smoothstep(.001,.022+min(.035,pixel*.21),abs(joint-.51)))*smoothstep(.24,.71,stain+.19*bed);
float seam=1-smoothstep(.11,.29,bed+.15*layer);
float pits=h.vol(p*19.7+.51*crust);
float holes=(1-smoothstep(.15,.36,pits+.14*facet))*smoothstep(.28,.67,bed);
float pore=(h.vol(p*110)-.5)*(1-smoothstep(.003,.019,pixel));
float flake=thin*(1-smoothstep(.009,.051,pixel));
float dust=smoothstep(.47,.95,N.z)*smoothstep(.21,.82,facet+.12*crust);
float3 oxide=lerp(float3(.075,.032,.019),float3(.419,.243,.126),saturate(.34*stain+.39*layer+.27*facet));
float3 color=oxide*(.725+.28*bed+.215*flake+.21*(crust-.5)+.235*pits+.19*pore)*(1-.66*fissure)*(1-.43*seam)*(1-.52*holes);
float relief=.033*facet+.017*crust+.009*bed+.0045*flake-.024*fissure-.013*seam-.007*holes+.0037*pits+.0015*pore;
"""
surface('Stone19',rock,'lerp(color,float3(.466,.285,.138)*(.71+.5*crust),.68*dust)','clamp(.89-.079*stain+.106*crust+.07*pore,.75,.98)',bump)
