"""UV-stable canvas, rubber backing and laminated gold smoke visor."""
from pathlib import Path
src=(Path(__file__).parent/'sediment19.py').read_text()
exec(src[:src.index("for name in ['Dune19'")].replace(".16 if name!='Stone19' else .23",".49 if name=='Mask32' else .24"))
fabric="""
float2 p=UV;
float pixel=max(length(ddx(p)),length(ddy(p)));
float fuzz=1-smoothstep(.0011,.005,pixel);
float close=1-smoothstep(.00041,.0017,pixel);
float2 bias=float2(p.x*823.,p.y*764.);
float2 q=6.283185*(bias+float2(.046,.036)*h.n(17.*p));
float top=.5+.5*cos(q.x*.5)*cos(.5*q.y);
float weave=lerp(sin(q.y),sin(q.x),top);
float warp=h.n(p*float2(58,14)+.13*h.n(81*p));
float salt=h.n(p*81+23.4);
float speck=h.n(p*468.8+.18*warp);
float spot=h.n(p*11+.24*warp);
float seam=abs(frac(p.x*8.)-.5);
float piping=1-smoothstep(.011,.026,seam);
float stitch=(1-smoothstep(.008,.015,abs(seam-.04)))*smoothstep(.21,.47,abs(frac(p.y*239)-.5))*fuzz;
float patina=smoothstep(.31,.77,.58*spot+.32*salt+.1*warp);
float scar=smoothstep(.72,.93,h.n(p*float2(423,56)))*fuzz;
float dust=patina*.27+.15*scar;
float val=.93+.21*(warp-.5)+.28*(salt-.5)+.21*weave*close+.37*fuzz*(speck-.5)-.17*piping+.21*stitch;
"""
normal="normalize(float3(.21*close*cos(q.x)+.29*(warp-.5),.22*close*cos(q.y)+.27*(salt-.5),1))"
for name,base in [('Canvas32','float3(.194,.134,.076)'),('Rubber32','float3(.026,.034,.037)'),('Cuff32','float3(.355,.117,.030)')]:
 surface(name,fabric,'lerp('+base+',float3(.478,.326,.197),dust)*val','clamp(.88+.13*(warp-.5)+.04*weave,.7,.98)',normal,'0',True)
# Laminated smoke glass. Fine scratches are aligned with the wiper.
glass="""
float2 p=UV;
float2 f=abs(float2(ddx(p.x),ddy(p.y)));
float patch=h.n(p*13.4);
float grime=h.n(184*p+.42*patch);
float scratch=smoothstep(.79,.98,h.n(float2(p.x*38.,p.y*779.+p.x*p.x*38.)));
float3 glaze=lerp(float3(.024,.043,.046),float3(.167,.081,.027),.54+.34*patch);
glaze*=.89+.15*grime+.55*scratch;
"""
surface('Mask32',glass,'glaze','clamp(.103+.087*patch+.34*scratch,.08,.54)','normalize(float3(.008*(patch-.5),.039*scratch,1))','.51',True)
