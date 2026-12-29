# Reuse the material builder and full base palette on the perimeter of the crest.
from pathlib import Path
src=(Path(__file__).parent/'sediment19.py').read_text()
exec(src[:src.index("for name in ['Dune19'")])
sand+="""
float2 localp=(P.xy+float2(45000.,31200.))*.01;
float mask=1-smoothstep(.72,.99,max(abs(localp.x)/10.,abs(localp.y)/6.));
float2 uvp=float2(.933*localp.x+.359*localp.y,-.359*localp.x+.933*localp.y);
float curl=h.n(uvp*float2(2.77,1.93));
float sort=smoothstep(.35,.8,h.n(uvp*float2(3.21,31.76)+curl*1.35));
float grainsize=h.n(uvp*122+curl);
float finegrain=(h.n(uvp*573+grainsize*.32)-.5)*(1-smoothstep(.00095,.0033,pixel));
float particles=smoothstep(.68,.95,h.n(uvp*147+float2(2.7,.32)))*(.33+.67*sort)*soft;
float detritus=smoothstep(.65,.96,h.n(uvp*55.3+curl*.42))*sort*soft;
float ripple=(grainsize-.5)*(1-smoothstep(.003,.012,pixel));
float dusts=h.n(uvp*float2(.54,2.52)+curl*.16);
float fineheight=.00029*finegrain+.00083*ripple+.00051*particles+.0014*detritus;
float coating=.0023*ridge+.0015*swale+.0005*soft*ore;
float3 sorted=lerp(pigment,float3(.627,.417,.235),.29+.17*dusts);
sorted*=(.943+.15*(curl-.5)+.095*ridge+.375*finegrain+.23*ripple-.39*particles-.45*detritus-.056*sort);
float3 result=lerp(pigment*(shade+.235*grit+.33*coarse+.38*micro+.23*grains),sorted,mask);
relief=lerp(relief,coating+fineheight,mask);
"""
surface('Quartz21',sand,'result','clamp(.922+.078*(fan-.5)+.074*coarse-.07*basalt,.81,.99)',bump)
