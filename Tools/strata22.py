# Reuse the editor graph builder and the sand palette, without updating older materials.
from pathlib import Path
src=(Path(__file__).parent/'sediment19.py').read_text()
exec(src[:src.index("for name in ['Dune19'")])
rock=geo+"""
float3 p=pos;
float fine=1-smoothstep(.0029,.017,pixel);
float mid=1-smoothstep(.012,.067,pixel);
float weather=h.vol(p*.30+7.13);
float stain=h.vol(p*float3(.73,.73,.11)+weather*.42);
float wear=h.vol(p*1.83+.47*weather);
float crust=h.vol(p*6.54+wear*.53);
float z=p.z+.08*p.x+.024*p.y;
float strata=z+.14*h.vol(p*.32)+.047*wear+.012*crust;
float2 s=float2(strata,p.x*.83+p.y*.55);
float lens=h.n(s*float2(1.33,.16)+weather*.37);
float bed=h.n(s*float2(7.23,.87)+.27*wear);
float lamina=h.n(s*float2(38.1,3.8)+.39*crust)-.5;
float joint=h.vol(float3(.64*p.x,.85*p.y,.102*z)+.115*wear+.042*crust);
float fissure=(1-smoothstep(.002,.021+pixel*.27,abs(joint-.527)))*smoothstep(.35,.68,weather+.21*bed)*mid;
float seam=(1-smoothstep(.09,.31,bed+.15*lens))*smoothstep(.16,.71,wear+.13*crust);
float soft=smoothstep(.17,.61,lens+.11*crust)*(1-smoothstep(.53,.96,bed));
float holes=soft*(1-smoothstep(.16,.41,h.vol(p*29.8+.41*crust)))*mid;
float pits=h.vol(p*28.7+.61*crust);
float pore=(h.vol(p*106+.25*wear)-.5)*fine;
float grains=(h.vol(p*397)-.5)*(1-smoothstep(.0008,.0041,pixel));
float flake=lamina*mid;
float varnish=smoothstep(.42,.77,stain*.61+weather*.24+.21*wear+.11*crust-.14*bed);
float3 oxide=lerp(float3(.175,.074,.036),float3(.538,.344,.184),saturate(.31*lens+.32*weather+.19*wear+.18*bed));
oxide=lerp(oxide,float3(.072,.038,.029),varnish*.83);
float dust=smoothstep(.48,.965,N.z)*smoothstep(.21,.82,wear+.17*crust);
float3 color=oxide*(.725+.29*bed+.216*flake+.28*(crust-.5)+.174*pits+.43*pore+.43*grains)*(1-.47*fissure)*(1-.43*seam)*(1-.42*holes);
float relief=.029*wear+.016*crust+.005*bed+.0035*flake-.012*fissure-.008*seam-.0037*holes+.00186*pits+.0013*pore+.00048*grains;
"""
surface('Strata22',rock,'lerp(color,float3(.486,.302,.163)*(.68+.36*crust+.24*pits+.24*pore),.67*dust)','clamp(.895-.115*varnish+.081*crust+.07*pore,.74,.98)',bump)
sand+="""
float mixgrain=h.n(p*4.52+warp*.37);
float fines=smoothstep(.38,.82,mixgrain+.32*sorting);
float debris=smoothstep(.64,.99,h.n(p*63+mixgrain*.34))*fines*soft;
float angle=h.n(p*305+float2(11.6,92.4))-.5;
float abrasion=angle*(1-smoothstep(.0012,.006,pixel));
float3 dry=pigment*(shade+.24*grit+.29*coarse+.31*micro+.24*grains+.24*abrasion);
float3 color=dry*(.943-.49*debris-.086*fines);
relief=relief*.79+.0019*debris+.00047*abrasion;
"""
surface('Fan22',sand,'color','clamp(.929+.068*(fan-.5)+.06*coarse-.082*debris,.81,.99)',bump)
