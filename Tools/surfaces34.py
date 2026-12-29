"""Bedded sandstone with oxide seams, weathering varnish and a granular apron."""
from pathlib import Path
src=(Path(__file__).parent/'sand29.py').read_text()
exec(src[:src.index("surface('Crescent29'")])
body=geo+"""
float3 p=pos+float3(570,662,5.2);
float3 q=p*float3(.88,.77,1.05);
float plate=h.vol(q*.65);
float sandPaint=h.vol(q*3.1);
float fragment=h.vol(q*8.+.47*plate);
float scour=h.vol(q*17.9+.29*sandPaint);
float grit=(h.vol(q*47.7)-.5)*(1.-smoothstep(.007,.036,pixel));
float crystal=(h.vol(q*146.4+.12*plate)-.5)*(1.-smoothstep(.002,.012,pixel));
float pores=smoothstep(.627,.895,scour+grit*.38+crystal*.21);
float crust=smoothstep(.39,.75,sandPaint+.39*grit);
float t=p.z+.079*p.y-.131*p.x+.083*sin(p.y*2.7+.36*p.x)+.074*(plate-.5)+.011*(fragment-.5);
float2 wall=float2(p.x*.62-p.y*.95,t);
float bed=h.n(wall*float2(.35,2.1));
float layer=h.n(wall*float2(.91,11.3)+.26*sandPaint);
float band=t+.082*sin(.92*p.x+1.53*p.y+plate*3.)+.026*sin(3.21*p.y+.96*p.x);
float lam=h.n(float2(.97*wall.x,band*58.3));
float seam34=(h.n(float2(.98*wall.x,124.4*band))-.5)*(1.-smoothstep(.0012,.017,pixel));
float beds=(lam-.5)*(1.-smoothstep(.007,.032,pixel));
float chip=1.-smoothstep(.014,.092,abs(layer-.57)+.011*grit+.015*(scour-.5));
float fine=(h.vol(p*427.)-.5)*(1.-smoothstep(.001,.005,pixel));
float dust=smoothstep(.54,.91,N.z+.46*(fragment-.5)+.19*grit);
float wash=h.n(p.xy*1.33+.13*p.z+.065*fragment);
float streak=h.n(p.xy*float2(7.7,6.1)+float2(.06,.11)*p.z+.27*wash);
float oxide=smoothstep(.51,.81,.56*wash+.22*streak+.33*plate+.05*seam34);
float lacquer=oxide*(1.-smoothstep(.06,.67,N.z))*(.46+.54*crust);
float3 tone=lerp(float3(.122,.053,.030),float3(.474,.245,.125),saturate(.31*bed+.41*plate+.42*layer-.055));
tone=lerp(tone,float3(.62,.44,.288),.59*smoothstep(.42,.85,.39*bed+.47*sandPaint+.21*scour));
tone=lerp(tone,float3(.062,.041,.034),.86*lacquer);
tone=lerp(tone,float3(.464,.308,.181),.77*dust);
tone*=.991+.27*grit+.28*crystal+.19*(fragment-.5)+.24*beds+.25*seam34-.42*pores-.26*chip+.29*fine;
float relief=.016*bed+.0058*layer+.0051*fragment+.0011*beds+.00062*seam34-.0027*chip+.00181*grit+.00073*crystal+.00018*fine-.0057*pores+.0028*scour;
"""
surface('Strata34',body,'tone','clamp(.895-.24*lacquer+.061*grit+.058*pores,.64,.988)',bump)
sand+="""
float2 local=p+float2(570,662);
float inset=1.-smoothstep(.08,.99,max(abs(local.x)-9.,abs(local.y)-3.));
float exposure=h.n(local*float2(.34,1.37)+.19*warp);
float lamina=smoothstep(.41,.72,.68*exposure+.23*salt+.21*ore);
float2 uv=local+float2(.08,.19)*(h.n(local*2.)-.5);
float drifts=h.n(uv*float2(2.3,15.2)+.61*fan);
float spark=(h.n(local*969.)-.5)*(1.-smoothstep(.00045,.0022,pixel));
float mineral=smoothstep(.63,.89,h.n(local*float2(69,83)+float2(.18,.21)*ore))*(1-smoothstep(.005,.022,pixel));
float garnet=smoothstep(.65,.94,h.n(uv*241.+.16*salt))*(1.-smoothstep(.0018,.006,pixel));
float lag=lamina*(.65*mineral+.41*garnet);
float ridge34=sin(21.*uv.x+2.7*uv.y+1.65*exposure+.8*drifts);
float ash34=(h.n(local*float2(36.,64.)+.55*drifts)-.5)*(1.-smoothstep(.005,.045,pixel));
color*=1.+inset*(.157*(drifts-.5)+.29*spark-.77*lag+.18*ash34+.052*ridge34-.15*lamina);
color+=float3(-.011,-.022,-.013)*inset*lamina;
relief+=inset*(.0011*lag+.00016*spark+.00091*ash34+.00055*(drifts-.5)-.0037*tide);
"""
surface('Apron34',sand,'color','clamp(.955-.072*lag+.051*coarse+.056*spark,.813,.993)',bump)
