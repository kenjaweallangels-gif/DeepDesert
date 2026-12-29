"""Wind cut sandstone. World units in metres; bed dip matches window33.py."""
from pathlib import Path
src=(Path(__file__).parent/'sediment19.py').read_text()
exec(src[:src.index('sand=geo+')])
stone=geo+"""
float3 p=pos+float3(556,650,5.2);
float3 flow=p*float3(.65,.62,.97);
float plate=h.vol(flow*.21);
float stain=h.vol(flow*1.3);
float grain=h.vol(flow*6.9);
float bed=p.z+.073*p.y-.14*p.x+.24*sin(.62*p.y+.18*p.x);
float level=bed+.17*(plate-.5)+.07*(stain-.5)+.022*(grain-.5);
float2 wall=float2(p.x+.41*p.y,level);
float block=h.n(wall*float2(.088,.98));
float salt=h.n(wall*float2(.44,5.8)+.22*grain);
float crossbed=level+.30*sin(.91*p.x+.56*p.y+2.3*plate)+.14*h.vol(flow*.47);
float lam=h.n(float2(.37*p.y-.25*p.x,crossbed*31.4));
float ash=h.n(float2(.51*p.x-.21*p.y,crossbed*67.1));
float stria=(.61*lam+.39*ash-.5)*(1-smoothstep(.008,.045,pixel));
float wash=h.n(p.xy*1.09+float2(.032,-.047)*p.z+.28*plate);
float seep=h.n(p.xy*float2(6.7,5.4)+.47*stain+float2(.16,.05)*p.z);
float varnish=smoothstep(.57,.84,.55*wash+.29*seep+.25*plate)*(1-smoothstep(.16,.86,N.z));
float fracture=smoothstep(.63,.91,.72*salt+.33*block+.14*(grain-.5));
float raw=h.vol(p*23.+.27*stain);
float gravel=(h.vol(p*91.)-.5)*(1.-smoothstep(.004,.02,pixel));
float pores=smoothstep(.63,.9,raw+.27*gravel)*(1.-smoothstep(.016,.052,pixel));
float flecks=(h.vol(p*297.)-.5)*(1.-smoothstep(.0012,.006,pixel));
float lightDust=smoothstep(.62,.95,N.z+.26*(stain-.5)+.17*gravel);
float3 rust=lerp(float3(.114,.042,.026),float3(.46,.238,.116),saturate(.49*block+.41*plate+.26*salt-.05));
rust=lerp(rust,float3(.60,.411,.27),.56*smoothstep(.47,.79,.73*stain+.33*salt));
rust=lerp(rust,float3(.065,.044,.032),.81*varnish);
rust=lerp(rust,float3(.54,.363,.204),.79*lightDust);
float3 stoneColor=rust*(.96+.25*(grain-.5)+.24*gravel+.43*stria-.43*pores-.32*fracture+.38*flecks+.16*(raw-.5));
float relief=.023*(block-.5)+.012*salt+.009*stain+.012*grain+.0031*stria+.0024*gravel-.0065*pores+.0006*flecks-.013*fracture;
"""
surface('Alcove33',stone,'stoneColor','clamp(.886-.22*varnish+.052*grain+.055*gravel,.69,.985)',bump)
