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
sand="""
float2 p=P.xy*.01;
float d=max(length(ddx(p)),length(ddy(p)));
float2 q=float2(.78*p.x+.63*p.y,-.63*p.x+.78*p.y);
float patch=h.n(p*.047)*.52+h.n(p*.29)*.27+h.n(p*1.1)*.14+h.n(p*5)*.07;
float w=q.x*29+6*h.n(q*float2(.45,1.35))+16*h.n(q*.24)+2*sin(q.y*3);
float crest=(sin(w)+.36*sin(2*w+.8))*(1-smoothstep(.018,.105,d))*(.2+.8*h.n(p*.31));
float grit=(h.hash(floor(p*490))-.5)*(1-smoothstep(.004,.04,d));
"""
rock="""
float2 p=float2(P.x+.61*P.y,P.z)*.01;
float a=h.n(p*.09), b=h.n(p*.44),c=h.n(p*2),e=h.n(p*8);
float bed=p.y+.5*a+.19*b+.035*p.x;
float seams=h.n(float2(p.x*.095,bed*2));
"""
metal="""
float2 p=UV*float2(5,2);
float g=h.n(p*19)*.4+h.n(p*62)*.35+h.n(p*280)*.25;
float edge=min(min(UV.x,1-UV.x),min(UV.y,1-UV.y));
"""
def mat(name,code,color,rough,norm=None,m=0,local=False):
 path='/Game/'+name
 asset=u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else assets.create_asset(name,'/Game',u.Material,u.MaterialFactoryNew())
 edit.delete_all_material_expressions(asset)
 def node(t,x,y):
  return edit.create_material_expression(asset,t,x,y)
 src=node(u.MaterialExpressionTextureCoordinate if local else u.MaterialExpressionWorldPosition,-950,0)
 def output(prop,expr,y,vector):
  n=node(u.MaterialExpressionCustom,-490,y)
  inp=u.CustomInput()
  inp.set_editor_property('input_name','UV' if local else 'P')
  n.set_editor_property('inputs',[inp])
  n.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3 if vector else u.CustomMaterialOutputType.CMOT_FLOAT1)
  n.set_editor_property('code',noise+code+'\nreturn '+expr+';')
  assert edit.connect_material_expressions(src,'',n,'UV' if local else 'P')
  assert edit.connect_material_property(n,'',prop)
 prop=u.MaterialProperty
 output(prop.MP_BASE_COLOR,color,0,True)
 output(prop.MP_ROUGHNESS,rough,330,False)
 if norm: output(prop.MP_NORMAL,norm,700,True)
 if m:
  k=node(u.MaterialExpressionConstant,-210,150)
  k.set_editor_property('r',m)
  edit.connect_material_property(k,'',prop.MP_METALLIC)
 edit.recompile_material(asset)
 assert u.EditorAssetLibrary.save_loaded_asset(asset,False)
 u.log('DESERT SAVED '+name)
mat('WindSand',sand,'lerp(float3(.36,.165,.068),float3(.73,.48,.256),patch)*(.95+.092*crest+.31*grit+.075*h.n(q*float2(.13,2.1)))','0.83+0.12*grit','normalize(float3(.21*crest+.14*grit,.15*crest-.12*grit,1))')
mat('Strata',rock,'float3(.36,.182,.095)*(.18+.43*a+.2*b+.16*c+.09*e+.33*seams)','0.88','normalize(float3(.42*(b-c),.42*(seams-.55),1))')
for name,col,met,r in [('Titanium',(.11,.105,.093),.72,.38),('Ceramic',(.54,.426,.29),.39,.51),('Ochre',(.68,.192,.032),.32,.42),('Graphite',(.034,.042,.049),.48,.46),('Visor',(.017,.068,.094),.65,.14),('Foil',(.24,.21,.163),.66,.35)]:
 mat(name,metal,'float3'+str(col)+'*(.68+.54*g)+float3(.16,.131,.086)*step(edge,.012*g)' if name!='Visor' else 'float3'+str(col)+'*(.35+UV.y)',str(r)+'+.08*(g-.5)',None,met,True)
