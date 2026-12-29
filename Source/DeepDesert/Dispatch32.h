#pragma once
#include "RigDynamics.h"
// Link lengths in cm. Mechanics, wind and drive units are SI.
namespace Dispatch {
using HeavyLift::Vec;
using HeavyLift::Crane;
struct Arm{
 Vec shoulder{},elbow{},grip{};
 double error=0;
 void place(Vec root,Vec handle,int side){
  constexpr double upper=32.4,lower=34.9;
  Vec reach=handle-root;
  double d=std::clamp(reach.norm(),std::abs(upper-lower)+.01,upper+lower-.01);
  Vec axis=reach*(1./std::max(.0001,reach.norm()));
  Vec bend{-.30,.48*side,-1.};
  Vec normal=bend-axis*bend.dot(axis);
  normal=normal*(1/std::max(.0001,normal.norm()));
  double a=(d*d+upper*upper-lower*lower)/(2*d);
  shoulder=root;
  elbow=root+axis*a+normal*std::sqrt(std::max(0.,upper*upper-a*a));
  grip=root+axis*d;
  error=(grip-handle).norm();
 }
};
struct Console{
 Arm arms[2];
 double levers[2]{},slant=0,speed=0,air=0,load=0,breath=0,dust=0;
 double bend=0,peakWind=0,peakError=0,peakAngle=0;
 bool seal=false;
 void reset(){*this=Console{};}
 void update(double dt,const Crane& crane,double t,double time,bool manual){
  double gust=crane.crosswind(t).norm();
  double loadNow=std::clamp(crane.tension/(crane.gravity*crane.mass),0.,1.16);
  double vertical=t>=0?std::clamp(crane.airspeed.z*.064,-.82,.82):0.;
  double steering=t>=0?std::clamp(crane.airspeed.x*.049,-.68,.78):0.;
  breath=std::sin(1.425*time+.23*std::sin(1.08*time));
  // Spring-return wind screen, damping and actuator end stops.
  // The vane bank is biased partially closed by wind pressure.
  if(gust>17.4)seal=true;
  else if(gust<13.)seal=false;
  int sub=std::max(1,int(std::ceil(dt*120.)));
  for(int j=0;j<sub;j++){
   double h=dt/sub;
   double command=manual?1.31:(seal?1.04:.05);
   double pressure=.5*Crane::rho*gust*gust;
   double torque=pressure*.187*.021*std::cos(slant)*std::cos(slant);
   speed+=h*(10.3*(command-slant)-2.01*speed+torque)/.173;
   slant=std::clamp(slant+speed*h,0.,1.39);
   double thru=std::clamp(1.-.86*std::sin(slant),0.,1.);
   air+=(gust*thru-air)*(1-std::exp(-h*4));
   dust+=(std::clamp((gust-8.)/19.,0.,1.)-dust)*(1-std::exp(-h*.91));
   load+=(loadNow-load)*(1-std::exp(-h*6.));
   levers[0]+=(vertical-.24*load-levers[0])*(1-std::exp(-h*7.));
   levers[1]+=(steering+.13*load-levers[1])*(1-std::exp(-h*7.));
  }
  bend=air*.127+1.12*load+.25*breath;
  peakWind=std::max(peakWind,gust);peakAngle=std::max(peakAngle,slant);
  for(int i=0;i<2;i++){
   int s=i?1:-1;double a=levers[i]*.65;
   arms[i].place({1.7+bend,22.*s,145.5+.56*breath},{45+20.*std::sin(a),34.*s,97.6+20.*std::cos(a)},s);
   peakError=std::max(peakError,arms[i].error);
  }
 }
};
}
