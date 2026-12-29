"""Materials for the cistern gallery, authored directly in UE."""
from pathlib import Path
src=(Path(__file__).parent/'sediment19.py').read_text()
exec(src[:src.index("for name in ['Dune19'")].replace(".16 if name!='Stone19' else .23",".5 if name=='Basin30' else .34"))
# Stratification in world space with local breaks at cross joints.
stone=geo+"""
float3 p=pos;
float3 k=frac(.031*p)*32.;
float fold=h.vol(p*.425+14.);
float wave=h.vol(float3(.82*p.xy,.38*p.z)+fold*.37);
float ledge=p.z+.061*p.x+.055*p.y+.24*fold+.052*wave;
float macro=h.vol(float3(.52*p.xy,3.8*ledge));
float grain=h.vol(float3(2.26*p.xy+wave*.46,9.3*ledge));
float seam=h.n(float2(ledge*11.75,macro*.23));
float fine=h.n(float2(ledge*59.6+.52*grain,.32*(p.x+p.y)));
float tide=1.-smoothstep(-80.72,-79.4,p.z+.22*wave+.15*grain);
float crossCut=h.vol(float3((p.x+.37*p.y)*2.65,(p.x*.22-p.y)*1.1,p.z*.83)+.46*wave);
float fissure=(1-smoothstep(.018,.053,abs(crossCut-.47)))*smoothstep(.2,.82,wave+.12*grain);
float hole=smoothstep(.65,.94,h.vol(float3(p.xy*6.7,ledge*12.7)+.42*grain))*(.34+.63*grain);
float chips=h.vol(p*22.3+grain*.73);
float silica=smoothstep(.79,.92,seam-.09*macro+.08*chips);
float pepper=h.vol(p*63.1+.44*grain)-.5;
float quartz=h.vol(p*196.)-.5;
float sand=h.vol(p*381.)-.5;
float coarse=1-smoothstep(.011,.058,pixel);
float mid=1-smoothstep(.006,.021,pixel);
float detail=1-smoothstep(.001,.008,pixel);
float wet=tide*smoothstep(.28,.65,.76*wave+.28*crossCut);
float3 warm=lerp(float3(.092,.044,.023),float3(.456,.284,.162),saturate(.31*fold+.52*macro+.43*grain-.14));
float3 color=lerp(warm,float3(.201,.159,.119),.64*wave);
color=lerp(color,float3(.61,.49,.349),silica*.68);
color*=.93+.37*(seam-.5)+.22*coarse*(fine-.5)+.34*(chips-.5)+.42*mid*pepper+.39*detail*quartz+.31*detail*sand-.58*fissure-.65*hole;
color*=1.-.46*wet;
float relief=.016*macro+.011*grain+.008*seam-.011*fissure-.012*hole+.003*coarse*fine+.0045*coarse*chips+.0016*mid*pepper+.00064*detail*quartz+.00014*detail*sand;
"""
surface('Travertine30',stone,'max(.008,color)','clamp(.895-.49*wet+.105*pepper,.31,.98)',bump)
water=geo+"""
float2 p=pos.xy;
float t=pos.z;
float q=h.n(p*4.3+float2(.31,-.27)*t);
float q2=h.n(p*float2(12.,17.)+float2(-.83,.41)*t+.63*q);
float d=h.n(p*41.+q2*.43-t*.26);
float relief=.00077*q+.0004*q2+.00014*d;
float foam=smoothstep(.59,.89,.41*q+.35*q2+.24*d);
float3 color=lerp(float3(.017,.041,.039),float3(.058,.093,.083),.7*q+.28*foam);
"""
surface('Basin30',water,'color','clamp(.077+.048*q2,.06,.21)',bump)
# Damp patches are less porous than oxidized iron. Eroded high edges reveal brass.
metal=geo+"""
float3 p=pos;
float grain=h.vol(p*142.);
float spot=h.vol(p*14.+.73*grain);
float wash=h.vol(float3(p.xy*6.,p.z*1.1)+.46*spot);
float vein=h.vol(float3(p.xy*48.,p.z*5.)+.61*spot);
float tarnish=smoothstep(.42,.82,.39*wash+.24*vein+.37*spot);
float rub=smoothstep(.77,.94,grain)*smoothstep(.16,.88,vein);
float relief=.00069*spot+.00026*grain-.00056*tarnish-.00029*rub;
float3 base=lerp(float3(.31,.142,.065),float3(.055,.105,.094),tarnish);
float3 color=lerp(base,float3(.7,.444,.213),rub)*(.73+.24*wash+.38*(grain-.5));
"""
surface('Patina30',metal,'color','saturate(.36+.48*tarnish+.17*(grain-.5))',bump,'saturate(.84-.69*tarnish)')
for name,rgb in [('Ember30',(7.1,3.61,1.34)),('Ice30',(2.64,5.23,7.83))]:
 path='/Game/'+name
 a=u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else assets.create_asset(name,'/Game',u.Material,u.MaterialFactoryNew())
 edit.delete_all_material_expressions(a)
 a.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
 c=edit.create_material_expression(a,u.MaterialExpressionConstant3Vector,-225,0)
 c.set_editor_property('constant',u.LinearColor(*rgb,1))
 assert edit.connect_material_property(c,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
 edit.recompile_material(a)
 assert u.EditorAssetLibrary.save_loaded_asset(a,False)

# Gravity-stretched parcels carry their release time in UV.y. Reflections
# change with the view direction, including the amber practicals and cool
# reflection from the bank of lights behind the spillway.
name='Jet30'
path='/Game/'+name
a=u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else assets.create_asset(name,'/Game',u.Material,u.MaterialFactoryNew())
edit.delete_all_material_expressions(a)
a.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
a.set_editor_property('two_sided',True)
a.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
uv=edit.create_material_expression(a,u.MaterialExpressionTextureCoordinate,-805,-50)
eye=edit.create_material_expression(a,u.MaterialExpressionCameraVectorWS,-805,230)
body=noise+"""
float a=UV.x*6.283185;
float2 f=float2(cos(a),sin(a));
float t=UV.y;
float g=h.n(f*8.15+float2(7.7,2.1)*t);
float streak=h.n(f*19.4+float2(.7,12.4)*t+.54*g);
float fizz=h.n(f*42.+t*153.+.42*g);
float body=h.n(f*6+36.2*t+.45*streak);
float3 N=normalize(float3(f+float2(.17,-.28)*(streak-.48),.43*(body-.5)+.22*(fizz-.5)));
float edge=pow(1.-saturate(abs(dot(N,Ray))),2.);
float3 reflected=reflect(-Ray,N);
float cool=pow(saturate(dot(reflected,normalize(float3(.55,.79,.158)))),7.);
float gold=pow(saturate(dot(reflected,normalize(float3(.27,-.88,.37)))),10.);
float spec=smoothstep(.57,.84,.38*g+.31*streak+.31*fizz);
float air=smoothstep(.51,.91,.45*streak+.31*body+.24*fizz);
float film=pow(saturate(.6*streak+.4*g),4.);
float3 coat=float3(.031,.065,.060)+float3(.136,.194,.217)*(.21*edge+.29*g+.38*air+.41*film);
coat+=float3(.61,.86,1.)*(cool*(.05+.71*streak)+.43*spec+.19*edge);
coat+=float3(1.,.51,.19)*gold*(.27+.66*body);
float opacity=saturate(.144+.36*edge+.49*spec+.21*streak+.15*film+.13*air);
"""
for j,expr in enumerate(['coat','opacity']):
 n=edit.create_material_expression(a,u.MaterialExpressionCustom,-480,300*j)
 args=[]
 for key in ('UV','Ray'):
  inp=u.CustomInput();inp.set_editor_property('input_name',key);args.append(inp)
 n.set_editor_property('inputs',args)
 n.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3 if j==0 else u.CustomMaterialOutputType.CMOT_FLOAT1)
 n.set_editor_property('code',body+'\nreturn '+expr+';')
 assert edit.connect_material_expressions(uv,'',n,'UV')
 assert edit.connect_material_expressions(eye,'',n,'Ray')
 assert edit.connect_material_property(n,'',u.MaterialProperty.MP_EMISSIVE_COLOR if j==0 else u.MaterialProperty.MP_OPACITY)
edit.recompile_material(a)
assert u.EditorAssetLibrary.save_loaded_asset(a,False)
