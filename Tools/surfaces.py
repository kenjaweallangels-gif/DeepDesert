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
float wind=h.n(q*float2(.47,1.14));
float phase=q.x*24+5*wind+14*h.n(q*.24)+1.4*sin(q.y*2.7+q.x*.8);
float breakup=h.n(q*float2(.33,.86)+wind);
float exposed=1-smoothstep(.01,.21,abs(pos.z))*WORKED;
float crest=(sin(phase)+.29*sin(2*phase+.65))*(1-smoothstep(.024,.121,pixel))*(.10+.91*smoothstep(.15,.83,breakup))*exposed;
float grit=(h.hash(floor(p*505))-.5)*(1-smoothstep(.001,.009,pixel));
float sandgrain=(h.n(p*92)-.5)*(1-smoothstep(.006,.025,pixel));
float vein=h.n(q*float2(.36,6.1)+wind*1.6);
float dark=WORKED*smoothstep(.01,.51,-pos.z);
// Secondary ripples remain visible from a low pass even when grains are filtered.
float lee=smoothstep(.04,.51,dot(N.xy,float2(.78,.63)));
float stream=h.n(float2(q.x*.072,q.y*.84)+h.n(q*.095)*1.6);
float braid=sin(q.x*5.45+5*h.n(q*.57)+4*stream)*(1-smoothstep(.08,.47,pixel))*exposed*(1-lee)*smoothstep(.2,.8,stream);
float relief=.012*braid+.0065*crest+.0014*grit+.0043*sandgrain+.002*vein;
float3 pigment=lerp(float3(.32,.147,.054),float3(.74,.49,.263),saturate(patch+.19*(stream-.5)-.12*lee+.042*braid));
"""
for name,w in [('WindSand','0.'),('WorkedSand','1.')]:
 surface(name,sand.replace('WORKED',w),'pigment*(.891+.103*crest+.045*(h.n(q*19)-.25)+.38*grit+.24*sandgrain+.18*vein)*lerp(float3(1,1,1),float3(.61,.46,.39),dark)','saturate(.79+.16*grit+.08*sandgrain-.12*dark)',bump)
rock=geo+"""
float2 p=float2(pos.x+.63*pos.y,pos.z+.37*pos.y);
float a=h.n(p*.21),b=h.n(p*1.6),c=h.n(p*7.9);
float bed=pos.z+.08*pos.x+.024*pos.y+.42*a+.091*b+.023*c;
float layer=h.n(float2(p.x*.11,bed*2.8));
float flakes=h.n(float2(p.x*1.33,bed*19))*(1-smoothstep(.014,.092,pixel));
float pore=(h.n(p*79)-.5)*(1-smoothstep(.004,.029,pixel));
float fault=h.n(float2(pos.x-.63*pos.y+.13*pos.z,bed*.33)*.57+.24*b+.053*c);
float joint=(1-smoothstep(.003,.031,abs(fault-.51)))*smoothstep(.26,.64,a+.14*c);
float seam=(1-smoothstep(.01,.079,abs(h.n(float2(p.x*.093,bed*.86)+.023*c)-.39)))*smoothstep(.24,.76,b);
float rind=h.n(p*.076+.15*a);
float ledge=smoothstep(.46,.93,N.z)*smoothstep(.13,.74,b);
float stain=smoothstep(.54,.91,h.n(float2(p.x*1.14,bed*.13)+.18*b))*rind;
float relief=.027*layer+.006*flakes+.002*pore-.014*joint-.014*seam+.013*c;
"""
surface('Strata',rock,'lerp(lerp(float3(.102,.043,.023),float3(.48,.259,.126),.51*layer+.31*a+.18*b)*(.79+.18*c+.27*flakes+.37*pore)*(1-.47*joint)*(1-.38*seam)*(1-.41*stain),float3(.54,.316,.145)*(.71+.52*b),.68*ledge)','.86+.072*pore',bump)
# All wear stays attached to the moving mesh, including rotating wheel hubs.
metal="""
float2 p=UV*float2(6.31,3.8);
float2 wall=min(frac(UV),1-frac(UV));
float edge=min(wall.x,wall.y);
float cloud=h.n(p*2.1),chip=h.n(p*48),speck=h.n(p*237);
float streak=h.n(p*float2(35,1.9)+cloud);
float scuff=h.n(p*float2(1.7,140)+chip*.62);
float wear=saturate((.029*(chip+.32*cloud)-edge)*143)*smoothstep(.21,.56,speck+chip*.19);
wear=max(wear,smoothstep(.855,.97,scuff)*smoothstep(.36,.72,cloud));
float dust=saturate(.13+.33*cloud+.22*streak+.19*speck-.32+.38*smoothstep(.74,1.,UV.y)*cloud);
float shade=.699+.17*cloud+.21*streak+.19*chip+.11*speck;
"""
for name,col,m,r in [('Enamel',(.41,.202,.064),.09,.53),('Titanium',(.155,.146,.126),.78,.41),('Ceramic',(.54,.426,.29),.14,.55),('Ochre',(.68,.155,.023),.11,.47),('Graphite',(.028,.031,.034),.35,.61),('Foil',(.31,.28,.218),.78,.34)]:
 surface(name,metal,'lerp(lerp(float3'+str(col)+'*shade,float3(.34,.30,.245)*(.62+.52*speck),wear),float3(.46,.29,.135),dust*.39)','lerp(lerp('+str(r)+',.29,wear),.86,dust)','normalize(float3(.13*(chip-.5),.18*(scuff-.5)+.07*(speck-.5),1))','lerp('+str(m)+',.89,wear)*(1-dust)',True)
