#include "../Source/DeepDesert/Dispatch32.h"
#include <cassert>
#include <cstdio>
using namespace Dispatch;
void exercise(int fps,bool gust){
 Crane c;c.gustFront=gust;
 Console q;
 double lateral=0,peak=0,leak=0;
 for(int k=0;k<fps*42;k++){
  double t=double(k)/fps;c.advance(t);q.update(1./fps,c,t,t,false);
  lateral=std::max(lateral,std::abs(c.payload.y));
  peak=std::max(peak,c.tension);
  if(t>18&&t<24)leak=std::max(leak,q.air);
  for(auto arm:q.arms){
   assert(std::abs((arm.elbow-arm.shoulder).norm()-32.4)<1.e-6);
   assert(std::abs((arm.grip-arm.elbow).norm()-34.9)<1.e-6);
  }
  assert(c.thrust.norm()<9800000.1&&q.slant<=1.39&&q.slant>=0);
 }
 printf("%d Hz gust %d wind %.2f displacement %.2f m peak tension %.1f kN shutters %.1f deg leak %.2f m/s wrist residual %.6f cm descent %.3f m/s landing (%.2f,%.2f)\n",fps,int(gust),q.peakWind,lateral,peak*.001,57.2958*q.peakAngle,leak,q.peakError,c.touchSpeed,c.seatX,c.seatY);
 assert(c.landed&&c.released&&q.peakError<.01&&c.touchSpeed<1.6&&q.slant<.15);
 if(gust)assert(q.peakWind>24&&q.peakAngle>1.0&&leak<9.);
}
int main(){exercise(30,false);for(int fps:{20,30,60,120})exercise(fps,true);}
