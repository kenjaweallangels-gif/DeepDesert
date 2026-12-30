#pragma once
#include "Erg.h"

// Metres throughout. Use two families of ripple crests, with a stoss ramp
// and a short slip face, that merge where wind direction changes locally.
namespace Weathering42 {
inline double wind(double s,double t,double lee){
 using Erg::noise; using Erg::ease;
 double wake=noise(s*.39,t*.57);
 double split=ease(-.47,.53,noise(s*.63+3.,t*.82));
 double bend=.049*wake+.009*noise(s*1.17,t*2.7);
 double x=s+bend;
 auto ripple=[](double cycle){
  double u=cycle-std::floor(cycle);
  // Zero mean of the two cubic ramps, with smooth joints at the crests.
  return 2.*(u<.67?Erg::ease(0.,.67,u):1.-Erg::ease(.67,1.,u))-1.;
 };
 double a=ripple(3.21*x+.47*t+.18*wake);
 double b=ripple(2.56*x-.31*t-.21*wake);
 double shelter=ease(-.89,.71,noise(.74*s,.37*t)+.18*wake);
 double patch=(.12+.88*shelter)*(1.-.91*lee);
 double grains=.00097*noise(7.5*s,11.4*t);
 double windrow=.0052*noise(s*.74,t*2.41)+.0036*noise(s*.27,t*5.7);
 return patch*(.0083*((1.-split)*a+split*b)+windrow)+grains;
}
// Bevel a bedding plane where friable cement has weathered away. Intersect
// the beds with irregular subvertical joints. Keep the remnant caps intact.
inline double bench(double s,double t,double height,double seed){
 using Erg::noise; using Erg::ease;
 double rake=height+.075*s-.093*t+5.4*noise(s/74,t/96);
 double bed=rake/19.4;
 double phase=bed-std::floor(bed);
 double cement=noise(.21*bed+seed,.016*t);
 double slab=19.4*(ease(.27,.78,phase)-phase);
 double fault=std::abs(noise(.034*s+seed,.011*t)+.071*noise(.089*s,.091*t));
 double cut=(1.-ease(.012,.112,fault))*(5.6+3.1*cement);
 return ease(-6.,37.,height)*((.71+.25*cement)*slab-cut);
}
}
