#pragma once
#include "Spall35.h"
namespace Spall35{
struct Chip{
 Vec start,p,u,omega;
 Spin spin;
 double r,half,origin,angle=0;
 int first,last,quiet=0;
 bool active=false,dirty=false;
 Chip(Vec seed,double radius,double height,int a,int b):start(seed),p(seed),r(radius),half(height),origin(seed.z+.22*height),first(a),last(b){}
 void reset(){*this=Chip(start,r,half,first,last);dirty=true;}
 double base()const{
  double tilt=spin.rotate({0,0,1}).z;
  return std::sqrt(half*half*tilt*tilt+r*r*.73*(1.-tilt*tilt))-1.22*half;
 }
};
struct Shingle{
 std::vector<Chip> parts;
 double carry=0,roll=0,travel=0;
 int kicks=0,bumps=0,scuffed=0;
 bool moving=false;
 void reset(){for(auto& c:parts)c.reset();moving=false;roll=travel=carry=0;bumps=kicks=scuffed=0;}
 // Toe of a moving boot only transfers momentum to exposed stones.
 int scuff(Vec at,Vec forward,double speed){
  int touched=0;
  for(auto& c:parts){
   Vec d=c.p-at;
   double depth=d.z+c.half;
   if(depth<=0||d.z>c.half+4.)continue;
   double ahead=d.dot(forward),side=d.x*forward.y-d.y*forward.x;
   if(ahead<0||ahead>15.+c.r||std::abs(side)>5.5+c.r)continue;
   Vec axis=(forward+Vec{forward.y,-forward.x,0}*(side*.12)+Vec{0,0,.32}).unit();
   double approach=std::min(speed,320.)-c.u.dot(axis);
   if(approach<=1.)continue;
   double fraction=std::min(1.,depth/c.half);
   // Reduced mass against an effective 1.4 kg boot. Most energy goes
   // into drag and compaction, the remainder into rotation and translation.
   double kg=.0068*c.r*c.r*c.half;
   Vec impulse=axis*(.54*approach*fraction*1.4/(kg+1.4));
   c.u=c.u+impulse;c.omega=c.omega+Vec{0,0,1}.cross(impulse)*(.6/c.r);
   c.active=moving=true;c.quiet=0;++touched;
  }
  scuffed+=touched;return touched;
 }
 void hit(const Strike& e){
  double power=std::min(1.,std::sqrt(e.joule)*.091);
  if(power<.095)return;
  for(auto& c:parts){
   Vec d=c.p-e.at;double reach=11.+c.r+power*18.;
   if(d.sq()>reach*reach)continue;
   double gain=power*(1.-d.length()/reach);
   if(gain<.056)continue;
   Vec kick=(d.unit()+Vec{0,0,.68}).unit()*(gain*std::min(275.,354./std::sqrt(c.r)));
   c.u=c.u+kick;c.omega=c.omega+Vec{0,0,1}.cross(kick)*(.72/c.r);
   if(c.u.sq()>289.*289.)c.u=c.u.unit()*289.;
   c.active=moving=true;c.quiet=0;++kicks;
  }
 }
 template<class Ground>void advance(double dt,Ground ground){
  // Resting grains cannot be lifted by deposits. They can roll into an
  // exposed gully, be struck by spalls, and exchange impulse with neighbours.
  for(auto& c:parts)if(!c.active&&c.p.z>ground(c.p.x,c.p.y)+c.base()+.04){
   c.active=moving=true;c.quiet=0;
  }
  if(!moving)return;
  constexpr double h=1./120;
  carry+=dt;
  while(carry>=h-1.e-10){
   carry-=h;moving=false;
   for(auto& c:parts)if(c.active){
    moving=c.dirty=true;
    c.u.z-=981.*h;c.p=c.p+c.u*h;
    c.spin.advance(c.omega,h);c.angle+=c.omega.length()*h;
    double bed=ground(c.p.x,c.p.y)+c.base();
    if(c.p.z<=bed){
     double d=std::max(2.4,c.r*.75);
     Vec n=Vec{ground(c.p.x-d,c.p.y)-ground(c.p.x+d,c.p.y),
      ground(c.p.x,c.p.y-d)-ground(c.p.x,c.p.y+d),2.*d}.unit();
     double inward=std::max(0.,-n.dot(c.u));
     Vec tangent=c.u-n*n.dot(c.u);
     double slope=std::hypot(n.x,n.y);
     if(tangent.sq()<6.&&slope<.39)tangent={};
     else tangent=tangent*std::max(0.,1.-.205*inward/std::max(.01,tangent.length()));
     c.u=tangent+n*(inward>43?.17*inward:0.);
     c.omega=c.omega*.54+n.cross(tangent)*(.41/c.r);
     c.p.z=std::max(c.p.z,std::min(bed,c.p.z+1.4));
     if(c.u.sq()<13&&c.omega.sq()<2.)++c.quiet;else c.quiet=0;
    }else c.quiet=0;
    for(auto& b:parts){
     if(&c==&b||(b.active && &b < &c))continue;
     double radius=.73*(b.r+c.r);
     Vec delta=c.p-b.p;
     if(std::abs(delta.x)>radius||delta.sq()>=radius*radius||delta.sq()<.00001)continue;
     Vec axis=delta.unit();
     double speed=-(c.u-b.u).dot(axis);
     if(speed<8.)continue;
     double ma=c.r*c.r*c.half,mb=b.r*b.r*b.half;
     double j=1.18*speed/(1./ma+1./mb);
     c.u=c.u+axis*(j/ma);b.u=b.u-axis*(j/mb);
     double overlap=radius-delta.length();
     c.p=c.p+axis*(overlap*mb/(ma+mb));b.p=b.p-axis*(overlap*ma/(ma+mb));
     b.active=b.dirty=true;b.quiet=0;++bumps;
    }
    roll=std::max(roll,c.angle);
    travel=std::max(travel,std::hypot(c.p.x-c.start.x,c.p.y-c.start.y));
    if(c.quiet>12){c.active=false;c.u=c.omega=Vec{};}
   }
  }
 }
};
}
