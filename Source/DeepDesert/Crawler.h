#pragma once
#include <cmath>
#include <algorithm>
namespace DuneDrive {
// SI. Effective mean pressure across the two supported straight runs.
struct Drive {
 static constexpr double mass=420000.,g=9.81,area=2*4.95*33.,cruise=2.1;
 double speed=cruise,slipDistance=0,slip=0,force=0,accel=0;
 static double pressure(){return mass*g/area;}
 static double sink(double p){return std::pow(p/32600.,1./1.09);}
 double advance(double dt,bool brake,bool interlock){
  if(interlock){speed=slip=force=accel=0;return 0;}
  double distance=0;
  int n=int(std::ceil(dt*120));
  for(int i=0;i<n;++i){
   const double h=dt/n;
   double drag=mass*g*(.032+sink(pressure())/33.)+115000.; // rolling, soil and cutter
   double target=brake?-455000.:drag+(cruise-speed)*mass*1.6;
   double limit=std::min(.46*mass*g,1380000./std::max(1.,speed));
   force=std::clamp(target,-limit,limit);
   double prev=speed;
   speed=std::clamp(speed+h*(force-drag)/mass,0.,cruise);
   accel=(speed-prev)/h;
   double dx=h*.5*(prev+speed);
   slip=.085*std::atanh(std::clamp(force/(mass*g*.46),-.96,.96));
   slipDistance+=dx*slip/(1-slip);
   distance+=dx;
   if(speed==0&&brake)force=slip=0;
  }
  return distance;
 }
};
// Downstroke jets start on each side of the fuselage. Decay with clearance
// and forward speed, advect loose grains away from the projected wing.
inline double jet(double height,double rpm,double velocity){
 double induced=std::sqrt(6400.*9.81/(2*1.18*94.));
 return 1.65*induced*rpm*rpm/(1+height*height/29.)/std::sqrt(1.+velocity*velocity/169.);
}
inline double flux(double air,double r2,double compact){
 double u=.046*air*std::exp(-.5*r2);
 return std::max(0.,u*u-.245*.245)*(1-.66*compact);
}
}
