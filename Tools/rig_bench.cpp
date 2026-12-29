#include "../Source/DeepDesert/RigDynamics.h"
#include <cassert>
#include <cstdio>
using HeavyLift::Crane;
struct Stats {double altitude=0,peak=0,peakLine=0;};
Stats run(double tonnes,double range,int fps) {
 Crane test;
 test.mass=tonnes*1000;test.distance=range;
 Stats stats;
 for(int frame=0;frame<=fps*41;frame++){
  test.advance(double(frame)/fps);
  const auto pos=test.origin();
  assert(std::isfinite(pos.x+pos.y+pos.z+test.thrust.norm()));
  assert(test.thrust.norm()<=9.8e6+.01);
  assert(test.normal>=0&&test.smallest>=0&&test.largest>=test.smallest);
  if(test.released)assert(test.landed&&test.airborne&&!test.attached&&test.normal>.9*test.mass*9.81);
  if(pos.z>1)assert(test.attached&&test.normal==0&&test.tension>0);
  if(frame==20*fps)assert(pos.z>27&&test.attached&&test.airborne);
  stats.altitude=std::max(stats.altitude,pos.z);stats.peak=std::max(stats.peak,test.thrust.norm());
  stats.peakLine=std::max(stats.peakLine,test.largest);
 }
 printf("%.0f t, %.0f m at %d Hz: lift %.3f m, peak %.2f MN, line %.1f kN, landing %.3f m/s at %.2f m\n",
 tonnes,range,fps,stats.altitude,stats.peak/1e6,stats.peakLine/1000,test.touchSpeed,test.seatX);
 assert(test.released&&test.touchSpeed>0&&test.touchSpeed<1.6);
 assert(std::abs(test.seatX-range)<2&&std::abs(test.seatY)<.3);
 return stats;
}
int main(){
 Crane hover;
 hover.advance(9.8);
 assert(std::abs(hover.normal-9.81*hover.mass)<50&&hover.tension==0);
 assert(std::abs(hover.induced()*hover.induced()*2*hover.rho*hover.disk-hover.thrust.norm())<.01);
 auto a=run(420,82,30);
 auto b=run(420,82,120);
 auto light=run(320,82,60);
 assert(light.peak<a.peak&&light.peakLine<a.peakLine);
 assert(std::abs(a.altitude-b.altitude)<.02);
 run(420,0,20);
 run(420,25,60);
}
