# Keep the local stone builder and add long wavelength cross-bedding and runoff.
from pathlib import Path
src=(Path(__file__).parent/'strata22.py').read_text()
exec(src[:src.index("surface('Strata22'")])
rock+="""
float2 lateral=float2(.78*p.y+.62*p.x,.78*p.x-.62*p.y);
float crossbed=p.z+.079*p.x+.024*p.y+.59*h.vol(.057*p)+.24*h.vol(.13*p);
float mass=h.n(float2(.119*crossbed,.012*lateral.x));
float ledge=h.n(float2(.335*crossbed,.066*lateral.y)+.11*stain);
float exposed=h.vol(float3(p.xy*.048,p.z*.121));
float2 drain=p.xy*float2(.37,.54)+float2(.046*strata,-.017*strata)+.21*exposed;
float sheet=h.n(drain+.22*stain);
float runoff=smoothstep(.39,.84,sheet*.8+.39*weather-.16*crust)*(1-smoothstep(.22,.85,N.z));
float bright=smoothstep(.32,.71,exposed*.58+.32*ledge+.15*wear);
float3 pigment=lerp(float3(.102,.054,.039),float3(.416,.234,.121),.65*mass+.35*ledge);
pigment=lerp(pigment,float3(.48,.316,.187),.52*bright);
pigment=lerp(pigment,float3(.065,.037,.029),.71*runoff);
float3 stone=lerp(pigment,color,.36)*(.84+.19*wear+.12*crust+.14*(stain-.5)+.095*(pits-.5));
stone*=1.-.39*seam-.36*fissure-.29*holes;
float3 rockFace=lerp(stone,float3(.537,.359,.206)*(.71+.34*stain+.23*crust),.83*dust);
relief+=.059*ledge+.068*weather+.022*sheet+.009*crust;
"""
surface('Scarp23',rock,'rockFace','clamp(.895-.115*runoff+.075*crust+.07*pore,.75,.98)',bump)
