"""Generate runtime materials from the authored grains, bedding and bump graphs.
Run only inside the Unreal editor. Keep earlier material packages untouched."""
import unreal as u
from pathlib import Path
edit=u.MaterialEditingLibrary
db=u.EditorAssetLibrary
assets=u.AssetToolsHelpers.get_asset_tools()
prop=u.MaterialProperty
def node(t,x,y):return edit.create_material_expression(asset,t,x,y)
def output(p,code,links,y,scalar=False):
 n=node(u.MaterialExpressionCustom,-300,y)
 inputs=[]
 for key,source in links:
  v=u.CustomInput();v.set_editor_property('input_name',key);inputs.append(v)
 n.set_editor_property('inputs',inputs)
 n.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT1 if scalar else u.CustomMaterialOutputType.CMOT_FLOAT3)
 n.set_editor_property('code',code)
 for key,source in links:assert edit.connect_material_expressions(source,'',n,key)
 assert edit.connect_material_property(n,'',p)
def save():
 edit.recompile_material(asset)
 assert db.save_loaded_asset(asset,False)
 u.log('MINERAL39 saved '+asset.get_name())

name='Firmament39'
asset=u.load_asset('/Game/'+name) if db.does_asset_exist('/Game/'+name) else assets.create_asset(name,'/Game',u.Material,u.MaterialFactoryNew())
edit.delete_all_material_expressions(asset)
asset.set_editor_property('blend_mode',u.BlendMode.BLEND_ADDITIVE)
asset.set_editor_property('two_sided',True)
asset.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
asset.set_editor_property('use_translucency_vertex_fog',False)
def param(name,y):
 m=node(u.MaterialExpressionVectorParameter,-760,y)
 m.set_editor_property('parameter_name',name)
 m.set_editor_property('default_value',u.LinearColor(0,0,0,0))
 return m
output(prop.MP_EMISSIVE_COLOR,(Path(__file__).parent/'firmament39.hlsl').read_text(),
 [('ViewRay',node(u.MaterialExpressionCameraVectorWS,-760,-220)),('Lunar',param('Lunar',0)),('Phase',param('Phase',210)),('Solar',param('Solar',420))],0)
save()
sand='Dune19 Sediment19 Windbed36 Crescent29 Fan22 Winnow26 Fan28 Quartz21'.split()
rock='Stone19 Strata34 Crag26 Strata22 Scarp23 Alcove33 Flake35'.split()
for key in sand+rock:
 path='/Game/M39_'+key
 # Recreate from the source and never compound colour corrections.
 if db.does_asset_exist(path):
  u.log('MINERAL39 exists '+key)
  continue
 asset=db.duplicate_asset('/Game/'+key,path)
 assert asset
 base=edit.get_material_property_input_node(asset,prop.MP_BASE_COLOR)
 rough=edit.get_material_property_input_node(asset,prop.MP_ROUGHNESS)
 assert base and rough,key
 pos=node(u.MaterialExpressionWorldPosition,-900,940)
 if key in sand:
  # Pale feldspar on the windward slope, streaks of dark minerals below it.
  body="""
float3 n39=normalize(Parameters.TangentToWorld[2]);
float z39=dot(Pigment.rgb,float3(.27,.58,.15));
float slope39=smoothstep(.04,.44,n39.x*.93+n39.y*.37);
float3 clean39=lerp(Pigment.rgb,z39*float3(1.29,1.034,.787),.47);
return max(0.,clean39*float3(.975,1.013,1.08)*(1.-.096*slope39));"""
  if key=='Dune19':
   # Suppress the subpixel pigment lattice, leave the large mineral bands.
   body=body.split('return max')[0]+"""
float3 terrain39=SurfacePos*.01;
float span39=max(length(ddx(terrain39)),length(ddy(terrain39)));
float fade39=smoothstep(.03,1.3,span39);
float2 lane39=mul(float2x2(.842,.54,-.54,.842),terrain39.xy);
float striae39=sin(lane39.x*.036+1.6*sin(.071*lane39.y)+.08*terrain39.z);
float drift39=sin(lane39.y*.073+.013*lane39.x+1.4*striae39);
float3 wash39=float3(.382,.249,.145)*(1.+.044*striae39+.021*drift39);
float3 grains39=lerp(clean39*float3(.88,.86,.81),wash39,fade39*.87);
return max(0.,grains39*(1.-.145*slope39));"""
  sheen="""
float3 pt39=SurfacePos*.01;
float pitch39=max(length(ddx(pt39)),length(ddy(pt39)));
float2 cell39=floor(pt39.xy*377.);
float3 p39=frac(cell39.xyx*float3(.1031,.103,.0973));
p39+=dot(p39,p39.yzx+33.33);
float flake39=smoothstep(.933,.999,frac((p39.x+p39.y)*p39.z))*(1.-smoothstep(.0008,.003,pitch39));
return clamp(Rough*.94-.31*flake39,.5,.96);"""
 else:
  # Preserve warm oxides on selected beds. Dark ferromagnesian rock and
  # dry dust scatter differently, especially on nearly vertical faces.
  body="""
float3 p39=SurfacePos*.01;
float n39=normalize(Parameters.TangentToWorld[2]).z;
float layer39=sin(1.26*p39.z-.24*p39.x+.39*sin(.58*p39.y+.14*p39.z));
float varnish39=smoothstep(-.45,.84,layer39+.42*sin(p39.z*.27+p39.y*.47));
float dry39=smoothstep(.49,.92,n39);
float k39=dot(Pigment.rgb,float3(.302,.572,.126));
float3 mineral39=lerp(float3(.79,.884,1.015),float3(1.16,.975,.874),varnish39);
float3 slab39=lerp(Pigment.rgb,k39*mineral39,.78-.33*dry39);
return max(0.,slab39*(.73+.16*dry39+.085*varnish39));"""
  sheen="""
float3 p39=SurfacePos*.01;
float3 n39=normalize(Parameters.TangentToWorld[2]);
float lamina39=sin(p39.z*3.1+.63*p39.x+.32*p39.y+.81*sin(p39.y*2.7));
float glaze39=(1.-smoothstep(.16,.76,abs(n39.z)))*smoothstep(.18,.84,lamina39)*smoothstep(.67,.89,1.58-Rough);
return clamp(.95*Rough-.27*glaze39,.335,.964);"""
 output(prop.MP_BASE_COLOR,body,[('Pigment',base),('SurfacePos',pos)],-40)
 output(prop.MP_ROUGHNESS,sheen,[('Rough',rough),('SurfacePos',pos)],390,True)
 k=node(u.MaterialExpressionConstant,-320,760)
 k.set_editor_property('r',.29 if key in sand else .43)
 assert edit.connect_material_property(k,'',prop.MP_SPECULAR)
 save()
