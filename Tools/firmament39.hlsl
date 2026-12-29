// Perspective view from a real camera, with stars fixed on a rotating celestial
// sphere. Angular footprints keep their apparent size stable as FOV changes.
struct Celestial39 {
 float hash(float3 p){
  p=frac(p*float3(.1031,.11369,.13787));
  p+=dot(p,p.yzx+19.19);
  return frac((p.x+p.y)*p.z);
 }
 float noise(float3 p){
  float3 u=floor(p),a=frac(p);a=a*a*(3.-2.*a);
  float x=lerp(lerp(hash(u),hash(u+float3(1,0,0)),a.x),lerp(hash(u+float3(0,1,0)),hash(u+float3(1,1,0)),a.x),a.y);
  u.z+=1.;
  float y=lerp(lerp(hash(u),hash(u+float3(1,0,0)),a.x),lerp(hash(u+float3(0,1,0)),hash(u+float3(1,1,0)),a.x),a.y);
  return lerp(x,y,a.z);
 }
 float3 stars(float3 d,float cells,float width,float chance){
  float3 a=d*cells,idx=floor(a);
  float v=hash(idx);
  float3 center=.095+.81*float3(hash(idx+13.3),hash(idx+73.1),hash(idx+55.7));
  float dist=length(frac(a)-center)/cells;
  float m=saturate((v-chance)/(1.-chance));
  float sigma=max(.00042+.00048*m*m,width*.46);
  float flux=exp(-.65*dist*dist/(sigma*sigma))*min(1.,.0009/sigma);
  return lerp(float3(.58,.78,1.),float3(1.,.88,.71),hash(idx+21.4))*flux*m*m;
 }
};
Celestial39 f;
float3 d=normalize(-ViewRay);
float pixel=max(.00012,length(ddy(d)));
float s=sin(Phase.z),c=cos(Phase.z);
float3 q=float3(c*d.x+s*d.y,-s*d.x+c*d.y,d.z);
float band=dot(q,normalize(float3(.58,-.26,.78)));
float cloud=.52*f.noise(q*13.)+.29*f.noise(q*41.)+.19*f.noise(q*127.);
float trail=exp(-band*band*30.)*smoothstep(.19,.84,cloud);
float3 starlight=f.stars(q,68.,pixel,.905)*.92+f.stars(q+11.,147.,pixel,.873+.05*(1.-trail))*.27;
float3 glow=float3(.006,.014,.032)+float3(.016,.022,.035)*trail+float3(.007,.009,.012)*cloud;
float3 moon=normalize(Lunar+float3(0.,0.,.000001));
float3 r=d-moon;
float m=length(r);
float disk=1.-smoothstep(.016-pixel*.53,.016+pixel*.53,m);
float3 normal=normalize(r/.016-moon*sqrt(saturate(1.-dot(r,r)/.000256)));
float diffuse=saturate(dot(normal,normalize(-moon+float3(.24,.57,.11))));
float maria=.54+.33*f.noise(normal*3.)+.13*f.noise(normal*17.);
float3 shine=float3(.76,.876,1.)*(disk*(.08+diffuse*maria*3.9)+.064*exp(-m*15.)+.44*exp(-m*91.));
float night=smoothstep(-.019,.13,d.z)*Phase.x;
float halo=length(d-normalize(Solar+float3(0,0,.000001)));
float3 sun=float3(1.,.92,.74)*Phase.y*(.18*exp(-halo*7.)+.64*exp(-halo*53.)+5.6*exp(-halo*298.));
return night*(glow+starlight+shine)+sun*smoothstep(-.014,.06,d.z);
