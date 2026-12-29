#pragma once
#include "Fault31.h"
#include <array>
namespace Fault {
// Relative vertical velocity of a damped proof mass inside a geophone.
// Drive the contact with the finite difference of measured ground height.
// Independent timebase keeps display history stable across frame rates.
struct Receiver {
 static constexpr int n=256;
 std::array<double,n> trace{};
 double elapsed=0,prior=0,filtered=0,rel=0,speed=0,amplitude=0,peak=0;
 int cursor=0;
 bool ready=false;
 void clear(){*this=Receiver{};}
 void advance(double dt,double z){
  if(!ready){prior=z;ready=true;}
  double groundSpeed=(z-prior)/dt;
  int sub=std::max(1,int(std::ceil(dt*240)));
  double step=dt/sub;
  for(int i=0;i<sub;i++){
   double a=(groundSpeed-filtered)/.045;
   filtered+=a*step;
   speed+=step*(-28.9*speed-465.*rel-a);
   rel+=step*speed;
   amplitude+=step*(std::abs(speed)-amplitude)*(std::abs(speed)>amplitude?29.:4.);
   peak=std::max(peak,amplitude);
   elapsed+=step;
   if(elapsed>=.025){
    elapsed-=.025;
    trace[cursor]=speed;cursor=(cursor+1)%n;
   }
  }
  prior=z;
 }
};
}
