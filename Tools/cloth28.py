"""Dyed canvas strips and the exposed section of the western apron."""
from pathlib import Path
src=(Path(__file__).parent/'strata22.py').read_text()
exec(src[:src.index("surface('Strata22'")]+src[src.index('sand+=""'):src.index("surface('Fan22'")])
sand+="""
float nearFan=1-smoothstep(-27.9,-22.6,p.x);
float fanEdge=smoothstep(-41.1,-38.7,p.x);
float near28=nearFan*fanEdge*(1-smoothstep(4.5,8.,abs(p.y+57.)));
float seam28=h.n(st*float2(6.7,1.52)+warp*.51);
float veil=h.n(p*23.+ore*.34);
float load=smoothstep(.33,.86,.54*seam28+.23*mixgrain+.24*veil+.22*lee);
float quartz28=smoothstep(.54,.94,h.n(246*p+ore*.14))*soft;
float magnetite=smoothstep(.58,.93,h.n(p*84.2+veil*.35))*(.21+.76*load)*soft;
float sparkle=(h.n(418*p+veil*.74)-.5)*(1-smoothstep(.0012,.004,pixel));
float3 sorted28=lerp(pigment,float3(.568,.401,.23),.24+.16*oxide);
sorted28=lerp(sorted28,float3(.178,.086,.049),load*.32);
sorted28*=.97+.089*ridge+.18*(seam28-.5)+.22*swale+.16*(veil-.5)*soft+.38*grit+.29*coarse+.43*micro+.24*grains+.43*sparkle+.21*quartz28-.67*magnetite-.48*debris;
color=lerp(color,sorted28,near28);
relief=lerp(relief,.0018*ridge+.0014*swale+.0013*grit+.00097*coarse+.00031*micro+.00014*grains+.00061*sparkle+.0017*debris+.0009*magnetite,near28);
"""
surface('Fan28',sand,'color','clamp(.922+.078*grit+.05*coarse-.085*debris-.063*quartz28,.8,.99)',bump)
cloth="""
float2 st=UV*float2(9,1);
float pale=h.n(st*2+.48*h.n(st*6));
float dirt=h.n(st*float2(4,23)+pale*.84);
float dust=h.n(st*72);
float texel=max(length(ddx(st)),length(ddy(st)));
float yarn=sin(264*st.x)*sin(288*st.y)*(1-smoothstep(.005,.022,texel));
float edge=smoothstep(.37,.49,abs(UV.y-.5));
float dye=saturate(.31*dirt+.17*dust+.24*pale+.15*edge);
float3 rgb=lerp(float3(1,.92,.78),float3(.44,.34,.27),dye);
rgb*=.9+.08*yarn+.135*(dust-.5);
"""
surface('Webbing28',cloth,'rgb','.91','normalize(float3(.14*yarn,.105*(dirt-.5),1))',local=True)
