"""Generate world-space surface materials for the wind window."""
from pathlib import Path
src=(Path(__file__).parent/'strata22.py').read_text()
exec(src[:src.index("surface('Strata22'")])
rock+="""
// Thin broken crust, cross bedding, mineral veins and salt efflorescence.
float fracture=smoothstep(.26,.65,stain)*(1-smoothstep(.018,.056,abs(h.vol(p*float3(1.7,1.22,.21)+.096*wear+.02*crust)-.453)))*mid;
float cleavage=h.vol(p*float3(4.3,4.3,10.2)+.32*wear);
float pocket=(1-smoothstep(.15,.43,cleavage-.063*crust))*smoothstep(.42,.77,weather+.31*soft)*mid;
float rind=smoothstep(.29,.83,crust+.17*wear-.25*bed);
float salt=smoothstep(.65,.97,h.vol(p*float3(.35,.29,5.6)+.14*crust)+.13*wear)*rind;
float vein=(1-smoothstep(.018,.074,abs(soft-.41)))*mid;
float grit26=(h.vol(p*64+.28*crust)-.5)*fine;
float3 patina=lerp(color,color*float3(.55,.65,.79),.61*rind);
patina=lerp(patina,float3(.48,.35,.21),.35*salt+.21*vein);
patina*=1-.46*fracture-.52*pocket+.29*grit26;
relief+=.007*cleavage-.014*pocket-.0057*fracture+.002*grit26;
"""
surface('Crag26',rock,'lerp(patina,float3(.47,.295,.154)*(.67+.41*crust+.26*pore+.22*grit26),.64*dust)','clamp(.875-.11*varnish+.103*crust+.07*pore,.75,.99)',bump)
sand+="""
// Near-ground sorting follows slip faces and bedrock rather than a UV repeat.
float ramp=smoothstep(.79,3.54,abs(p.y)+.54*(oxide-.5)+.46*(fan-.5));
float mask26=smoothstep(.24,.77,h.n(q*float2(.47,1.2)+.16*fan)+.22*ramp);
float tongue=h.n(q*float2(5.43,1.09)+.35*warp+.46*fan);
float heavy=smoothstep(.39,.91,.35*tongue+.33*sorting+.33*mask26+.22*lee);
float grains26=(h.n(392*p+.64*warp)-.5)*(1-smoothstep(.0012,.0045,pixel));
float mottled=h.n(p*26+ore*.23);
float quartz=smoothstep(.69,.96,h.n(p*239+1.79))*soft;
float shale=smoothstep(.54,.91,h.n(p*68+float2(8.3,11.4)+.48*ore))*(.13+.84*heavy+.28*ramp)*soft;
float pebble=smoothstep(.64,.95,h.n(23*p+.38*ore))*(heavy*.37+ramp*.65)*(1-smoothstep(.006,.026,pixel));
float3 ochre=lerp(pigment,float3(.619,.408,.235),.35+.19*fan);
ochre=lerp(ochre,float3(.194,.098,.049),.25*ramp+.29*heavy);
float3 ground26=ochre*(.955+.104*(fan-.5)+.16*(tongue-.5)+.091*swale+.123*(mottled-.5)*soft+.064*ridge);
ground26*=1+.34*grit+.29*coarse+.48*grains26+.39*micro+.27*grains-.55*shale-.56*pebble+.32*quartz;
relief=.00072*ridge+.00074*swale+.00048*soft*ore+.00119*grit+.00088*coarse+.00056*grains26+.00033*micro+.00013*grains+.00123*shale+.0032*pebble;
"""
surface('Winnow26',sand,'ground26','clamp(.93+.063*grit+.044*mask26-.12*quartz-.091*pebble,.79,.99)',bump)
