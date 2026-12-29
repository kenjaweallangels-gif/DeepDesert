#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <deque>
#include <vector>

namespace Cistern {
// SI. A vented elevated reservoir feeds a short pipe and a free jet.
// The closed receiver has reflecting walls. Mean level comes from the
// conserved inventory. A damped shallow-water field stores the deviation.
constexpr int nx=97,ny=55,points=nx*ny;
constexpr double g=9.81,ds=.05,dt=1./120.,area=(nx-1)*(ny-1)*ds*ds;
constexpr double tankArea=3.14159265359*1.14*1.14,stored=6.4,base=.295,nozzle=2.28;
constexpr double pipe=.0132,lip=.94,x0=-1.42,y0=.42;
struct Parcel{
 double start=0,volume=0,v=0,q=0;
 double height(double age)const{return nozzle-v*age-.5*g*age*age;}
};
struct System{
 std::vector<double> height,velocity;
 std::deque<Parcel> air;
 bool open=false;
 int ticks=0;
 double gate=0,feed=0,sump=0,flying=0,flow=0,clock=0,acc=0,shock=0,maximum=0;
 System(){clear();}
 void clear(){
  height.assign(points,0);velocity.assign(points,0);air.clear();
  open=false;feed=stored;
  gate=sump=flying=flow=clock=acc=shock=maximum=0;ticks=0;
 }
 double level()const{return base+sump/area;}
 double head()const{return .79+feed/tankArea;}
 double balance()const{return stored-(feed+flying+sump);}
 double value(double x,double y)const{
  double u=std::clamp(x/ds+.5*(nx-1),0.,nx-1.),v=std::clamp(y/ds+.5*(ny-1),0.,ny-1.);
  int i=std::min(int(u),nx-2),j=std::min(int(v),ny-2),k=j*nx+i;u-=i;v-=j;
  return level()+(1.-v)*((1.-u)*height[k]+u*height[k+1])+v*((1.-u)*height[k+nx]+u*height[k+nx+1]);
 }
 void wave(){
  double c2=g*level()/(ds*ds);
  // Courant number at a full receiver is below 0.47 in either direction.
  double sum=0;
  for(int j=0;j<ny;j++)for(int i=0;i<nx;i++){
   int k=nx*j+i;
   double d=height[k-(i>0)]+height[k+(i<nx-1)]+height[k-nx*(j>0)]+height[k+nx*(j<ny-1)]-4.*height[k];
   velocity[k]=(velocity[k]+dt*c2*d)*.989;
   sum+=velocity[k];
  }
  for(int k=0;k<points;k++){
   velocity[k]-=sum/points;
   height[k]+=dt*velocity[k];
   maximum=std::max(maximum,std::abs(height[k]));
  }
 }
 void impact(double q){
  double x=x0+.028*std::sin(13*clock)+.019*std::sin(37*clock),y=y0+.031*std::cos(16*clock);
  double pulse=q*(1.+.42*std::sin(32.4*clock)+.23*std::sin(51.5*clock));
  for(int j=27;j<45;j++)for(int i=11;i<30;i++){
   double a=(i-.5*(nx-1))*ds-x,b=(j-.5*(ny-1))*ds-y;
   double r=(a*a+b*b)/.017;
   velocity[j*nx+i]+=dt*374*pulse*(r-1)*std::exp(-r);
  }
  shock+=q;
 }
 void step(){
  clock=++ticks*dt;
  gate+=std::clamp((open?1.:0.)-gate,-dt/.94,dt/1.26);
  double aperture=gate*gate*(3.-2*gate);
  double speed=.814*std::sqrt(2.*g*head());
  flow=std::min(feed/dt,pipe*aperture*speed);
  if(flow>0){
   air.push_back({clock,dt*flow,speed,flow});
   feed=std::max(0.,feed-dt*flow);flying+=dt*flow;
  }
  shock=0.;
  while(!air.empty()&&air.front().height(clock-air.front().start)<=value(x0,y0)){
   const auto parcel=air.front();air.pop_front();
   sump+=parcel.volume;flying-=parcel.volume;
   impact(parcel.q);
  }
  if(sump>0)wave();
 }
 void advance(double elapsed){
  acc+=elapsed;
  while(acc>=dt-1.e-10){step();acc-=dt;}
 }
};
}
