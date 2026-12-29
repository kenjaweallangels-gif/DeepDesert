#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace Oleo {
// Reduced sprung-body model. SI, local X forward, Y right, Z up.
// h is CG height relative to the level ride datum. Positive trim raises
// the nose, positive list raises the right skid. Four independent dampers.
constexpr double mass=6400.,gravity=9.81,load=mass*gravity/4.,droop=.18,stroke=.395;
constexpr double stiffness=load/droop;
constexpr double forward(int i){return (i&1)?2.78:-2.78;}
constexpr double lateral(int i){return i<2?-1.59:1.59;}
struct Body{
 double h=0,v=0,trim=0,list=0,p=0,r=0;
 double compression[4]{},reaction[4]{};
 double peak=0,loss=0;
 int grounded=0;
 bool active=false,stow=false;
 void reset(){*this=Body{};}
 bool command(double altitude,double speed,double climb){
  // Separate extend/retract margins to prevent cycling over a ridge.
  if(altitude<6.5||(altitude<18.5&&(climb<-.90||speed<6.)))stow=false;
  else if(altitude>19.5||(altitude>11.&&speed>11.&&climb>-.5))stow=true;
  return stow;
 }
 void step(double dt,const std::array<double,4>& ground){
  const int count=std::max(1,int(std::ceil(dt*240.-1.e-9)));
  for(int n=0;n<count;n++){
   double a=dt/count,force=-4*load,torque=0,roll=0;
   grounded=0;
   for(int i=0;i<4;i++){
    double x=forward(i),y=lateral(i);
    double travel=droop+ground[i]-h-x*trim-y*list;
    double rate=-v-x*p-y*r;
    double cap=std::max(0.,travel-stroke);
    double s=std::clamp(travel,0.,stroke);
    // Metering orifice and progressive bottom stop. Contact cannot pull.
    double damper=(rate>0?13200.:17800.)*rate*std::clamp(s/.029,0.,1.);
    double spring=stiffness*(s+8*cap);
    double f=std::clamp(spring+damper,0.,6*load);
    if(f>0){grounded++;loss+=std::max(0.,(f-spring)*rate*a);}
    reaction[i]=f;compression[i]=s;
    peak=std::max(peak,f);
    force+=f;torque+=x*f;roll+=y*f;
   }
   v+=force*a/mass;p+=torque*a/(mass*9.35);r+=roll*a/(mass*4.25);
   h+=v*a;trim+=p*a;list+=r*a;
  }
 }
};
}
