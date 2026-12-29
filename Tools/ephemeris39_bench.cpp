#include "../Source/DeepDesert/Ephemeris39.h"
#include <cassert>
#include <cstdio>
int main(){
 using namespace Ephemeris39;
 int sunrise=0,sunset=0;
 for(int i=0;i<86400;i++){
  double h=i/3600.;
  auto a=evaluate(h),b=evaluate(h-24.),old=evaluate(h-1./3600.);
  for(auto p:{a.sun,a.moon})assert(std::abs(p.x*p.x+p.y*p.y+p.z*p.z-1.)<1e-10);
  assert(std::abs(a.sun.z-b.sun.z)+std::abs(a.moon.z-b.moon.z)<1.e-10);
  assert(a.fill>0&&a.beam>=0&&a.moonlight>=0&&a.day>=0&&a.day<=1);
  assert(std::abs(a.beam-old.beam)<.004&&std::abs(a.fill-old.fill)<.001);
  if(a.sun.z>0&&old.sun.z<=0)sunrise++;
  if(a.sun.z<=0&&old.sun.z>0)sunset++;
 }
 assert(sunrise==1&&sunset==1&&evaluate(12.).beam>6);
 assert(evaluate(21.6).night==1&&evaluate(21.6).moonlight>0);
 assert(evaluate(0).beam==0&&evaluate(0).moonlight>.3&&next(21.6)==5.94);
 std::puts("86400 sky samples, cyclic directions and continuous lighting");
}
