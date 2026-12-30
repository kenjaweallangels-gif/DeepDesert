// Position in metres. Low pass each band before taking height derivatives.
struct Deposit42 {
 float hash42(float2 p){
  float3 q=frac(p.xyx*float3(.1031,.103,.0973));
  q+=dot(q,q.yzx+33.33);
  return frac((q.x+q.y)*q.z);
 }
 float field42(float2 p){
  float2 i=floor(p),f=frac(p);
  f=f*f*(3.-2.*f);
  return lerp(lerp(hash42(i),hash42(i+float2(1,0)),f.x),
              lerp(hash42(i+float2(0,1)),hash42(i+1.),f.x),f.y);
 }
};
Deposit42 d42;
float3 x42=Surface42*.01;
float3 xx42=ddx(x42),xy42=ddy(x42);
float pixel42=max(length(xx42),length(xy42));
float3 n42=normalize(Parameters.TangentToWorld[2]);
