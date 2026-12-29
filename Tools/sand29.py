"""Sorted minerals and cross-ripples in the crescent dune corridor."""
from pathlib import Path
src=(Path(__file__).parent/'sediment19.py').read_text()
exec(src[:src.index("for name in ['Dune19'")])
sand+="""
// Distance fade at the four perimeter seams. Reuse Dune19 on the seam itself.
float2 rim=min(p-float2(-602.,-690.),float2(-346.,-530.)-p);
float edge29=smoothstep(0.,14.,min(rim.x,rim.y));
float3 base29=pigment*(shade+.235*grit+.33*coarse+.38*micro+.23*grains);
float duneWarp=h.n(p*float2(.072,.129)+.31*warp);
float2 flow=p+float2(2.4,.74)*(duneWarp-.5)+.095*(warp-.5);
float carpet=h.n(flow*float2(.123,.67)+.15*fan);
float salt=h.n(flow*float2(.59,3.8)+.22*fan);
float wake=smoothstep(.22,.62,N.x+.14*(carpet-.5));
float scour=smoothstep(.22,.78,h.n(flow*float2(.114,.23)+.4*warp)+.12*salt);
float veil=h.n(flow*float2(.017,.073)+.55*duneWarp);
float fines=smoothstep(.28,.92,.51*salt+.26*carpet+.22*sorting);
float darkLayer=smoothstep(.51,.89,.54*carpet+.33*fines+.22*scour);
float filament=(h.n(flow*float2(1.81,10.12)+.41*ore)-.5)*(1-smoothstep(.027,.11,pixel));
// Wind ripples only survive where saltating grains can reach the bed.
// Tight transverse crests split, reform, and fade to bare sand at scour pans.
float2 axes=float2(flow.x+.185*flow.y,flow.y-.185*flow.x);
float2 e=axes+float2(.116,.055)*(h.n(axes*float2(.68,1.43)+4)-.5);
float pocket=h.n(e*float2(.59,1.27)+.35*warp);
float phaseA=23.32*e.x+3.46*e.y+4.4*h.n(e*float2(.52,1.35))+.78*fan;
float phaseB=31.63*e.x-2.85*e.y+3.6*h.n(e*.84+.35*warp);
float fork=smoothstep(.22,.79,.53*pocket+.47*carpet);
float clean=smoothstep(.38,.72,.44*carpet+.33*veil+.23*pocket+.16*(scour-.5));
float freq=1-smoothstep(.009,.058,pixel);
float corrugation=lerp(sin(phaseA)+.252*sin(2*phaseA-.71),sin(phaseB)+.198*sin(2*phaseB-.9),fork);
float tide=corrugation*freq*(.043+.96*clean)*(1-.91*wake);
float drape=(h.n(axes*float2(2.45,7.1)+.52*pocket)-.5)*(1-smoothstep(.026,.13,pixel));
float swath=h.n(axes*float2(.082,.216)+.58*warp);
float pan=smoothstep(.39,.84,.42*swath+.32*salt+.26*pocket);
float sorted=smoothstep(.48,.82,.22*pocket+.22*pan+.21*fines+.35*ore);
float shards=smoothstep(.69,.94,h.n(p*float2(37,49)+.55*drape))*sorted*(1-smoothstep(.008,.028,pixel));
float nodules=smoothstep(.67,.91,h.n(p*15.3+.64*speck))*(1-smoothstep(.025,.073,pixel))*pan*sorted;
float small=h.n(p*10.83+.47*ore);
float quartz=smoothstep(.68,.95,h.n(p*137+.28*warp))*(1-smoothstep(.003,.011,pixel));
float iron=smoothstep(.71,.95,h.n(p*256+.19*veil))*(.21+.75*fines)*(1-smoothstep(.0012,.006,pixel));
float dust=(h.n(p*418+veil*.4)-.5)*(1-smoothstep(.001,.004,pixel));
float3 coast=lerp(float3(.226,.111,.057),float3(.68,.492,.312),saturate(.07+.53*layer+.32*veil+.137*salt-.15*scour+.29*(swath-.5)+.04*wake));
coast=lerp(coast,float3(.158,.088,.048),.23*darkLayer);
coast*=.944+.071*tide+.082*filament+.115*(carpet-.5)+.115*(fan-.5)+.26*grit+.34*coarse+.43*dust+.39*micro+.18*grains+.24*quartz-.66*iron;
coast*=1+.142*drape+.184*(small-.5)*(1-smoothstep(.031,.144,pixel))-.58*shards-.65*nodules-.22*basalt+.104*(pocket-.5)-.071*sorted;
float3 color=lerp(base29,coast,edge29);
float ground=.0066*tide+.0011*filament+.0019*drape+.0023*shards+.0048*nodules+.00069*basalt+.0017*grit+.00092*coarse+.00055*dust+.00028*micro+.00013*grains+.00064*quartz+.00052*iron;
relief=lerp(relief,ground,edge29);
"""
surface('Crescent29',sand,'color','clamp(.922+.078*(fan-.5)+.074*coarse-.07*basalt-.084*quartz,.78,.99)',bump)
