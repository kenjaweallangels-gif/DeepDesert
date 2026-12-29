"""Granular sand at the foot of the west shelf. World lengths in metres."""
from pathlib import Path
host36=(Path(__file__).parent/'surfaces34.py').read_text()
exec(host36[:host36.index("surface('Strata34'")])
sand+=host36.split('sand+="""')[1].split('"""')[0]
# Staggered submillimetre and millimetre grains, filtered once the pixel
# spans a major fraction of a cell. Inherited perimeter matches Crescent29.
sand+="""
float2 bed36=local+float2(11.3,4.7);
float2 soil36=bed36*float2(1.,.96);
float2 twist36=float2(h.n(soil36*2.35),h.n(soil36.yx*2.21))-.5;
float winnow36=h.n(soil36*float2(.76,3.8)+.54*twist36);
float lean36=h.n(soil36*float2(3.2,8.35)+.14*twist36);
float old36=smoothstep(.35,.76,winnow36*.41+lean36*.28+.31*exposure);
float film36=smoothstep(.09,.82,Parameters.VertexColor.a);
float scour36=saturate(1.05-old36-.44*film36);
float2 cell36=float2(.953*bed36.x-.303*bed36.y,.303*bed36.x+.953*bed36.y)*327.;
// Domain warp avoids rows of similarly oriented grains.
cell36+=.53*float2(h.n(soil36*139.31),h.n(soil36.yx*158.77));
float2 id36=floor(cell36);
float2 origin36=float2(h.hash(id36),h.hash(id36+31.7));
float2 r36=(frac(cell36)-.5-(origin36-.5)*.37);
float2 dir36=normalize(float2(origin36.x-.496,origin36.y-.503));
r36=float2(dot(r36,dir36),dot(r36,float2(dir36.y,-dir36.x)));
r36.y*=1.17+.29*(origin36.y-.5);
float mix36=h.hash(id36+12.7);
float facet36=saturate(1.-dot(r36,r36)*lerp(7.7,18.,origin36.x));
float clast36=(1.-smoothstep(.00054,.0031,pixel))*facet36*(.41+.94*scour36);
float gravel36=clast36*smoothstep(.69,.91,mix36);
float feld36=clast36*smoothstep(.68,.92,1.-mix36);
float2 salt36=bed36*1193.+origin36*.08;
float mote36=(h.hash(floor(salt36))-.5)*(1.-smoothstep(.00028,.00136,pixel));
float sand36=(h.n(soil36*573.+twist36)-.5)*(1.-smoothstep(.00065,.003,pixel));
float sorted36=(h.n(soil36*float2(27.,92.)+.82*twist36)-.5)*(1.-smoothstep(.005,.028,pixel));
float ripple36=sin(57.*soil36.x+4.8*soil36.y+.85*lean36+2.55*twist36.x);
float pock36=smoothstep(.68,.94,h.n(soil36*float2(124.,147.)+.3*lean36))*(1.-smoothstep(.002,.011,pixel));
float iron36=lerp(.11,.87,scour36)*pock36;
float fines36=(1.-film36)*(.52+.48*old36);
float ore36=(.19*sorted36+.37*mote36+.32*sand36+.17*(lean36-.5)+.113*(winnow36-.5));
color*=1.+inset*(ore36-.61*iron36-.84*gravel36+.60*feld36+.043*ripple36*fines36-.067*scour36+.078*film36);
color=lerp(color,color*float3(1.075,1.121,1.17),film36*inset);
relief=lerp(relief,relief*.68+.00034*clast36+.000075*mote36+.00016*sand36+.00042*iron36+.00022*sorted36+.00078*fines36*ripple36,inset);
color=lerp(color,color*.78+coast*.22,inset);
"""
surface('Windbed36',sand,'color','clamp(.954+.05*sorted36-.094*feld36-.052*iron36+.036*film36,.797,.993)',bump)
