#pragma once
#include <algorithm>
#include <cmath>
// Centimetres on a uniform grid. The wind blows in +X. The hop kernel
// represents a distribution of short flights rather than individual grains.
namespace Drift {
inline float smooth(float u){u=std::clamp(u,0.f,1.f);return u*u*(3.f-2.f*u);}
inline float capacity(float shear){
 constexpr float threshold=.245f;
 return std::max(0.f,shear*shear-threshold*threshold)*shear;
}
// Integrate a closed bed. Faces at the margin smoothly taper to zero flux.
// Each transfer is debited and credited in the same pass, using only old Z.
template<int NX,int NY>
double step(float* z,float* compact,float* delta,float shear,float dt,float front){
 const float cap=capacity(shear);
 if(cap<=0)return 0;
 std::fill(delta,delta+NX*NY,0.f);
 double transfer=0;
 constexpr int stride=NY;
 for(int i=10;i<NX-10;i++){
  float edge=smooth((i-10)/92.f)*smooth((NX-11-i)/92.f)*smooth((front-i)/140.f);
  // A low-shear zone behind the stone sill, with stronger flow in the throat.
  const float shelter=1.f-.56f*smooth((i-930)/74.f)*smooth((1190-i)/180.f);
  float q=std::min(.122f,3.8f*cap*dt)*edge*shelter;
  if(q<=0)continue;
  for(int j=4;j<NY-4;j++){
   int k=i*stride+j;
   float f=q*smooth((j-4)/43.f)*smooth((NY-5-j)/43.f);
   float slope=(z[k+stride]-z[k-stride])*.2f;
   float crown=z[k]-.25f*(z[k-3*stride]+z[k+3*stride]+z[k-2]+z[k+2]);
   float exposure=std::clamp(1+.82f*slope+.62f*crown,.035f,2.1f);
   float flux=f*exposure*(1-.46f*compact[k]);
   float caught=std::clamp(.24f+.16f*(z[k]-z[k+2*stride]),.08f,.52f);
   float nearFlux=flux*caught,farFlux=flux-nearFlux;
   delta[k]-=flux;delta[k+2*stride]+=nearFlux;
   int end=k+6*stride;
   delta[end]+=.50f*farFlux;
   delta[end-1]+=.25f*farFlux;delta[end+1]+=.25f*farFlux;
   transfer+=flux;
  }
 }
 for(int i=1;i<NX-1;i++)for(int j=1;j<NY-1;j++){
  int k=i*stride+j;
  z[k]+=delta[k];
  compact[k]=std::max(0.f,compact[k]-std::abs(delta[k])*.55f);
 }
 return transfer;
}
}
