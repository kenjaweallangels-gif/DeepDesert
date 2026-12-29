#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

namespace Fault {
constexpr int nx=321,ny=401,count=nx*ny;
constexpr double dx=.75,area=dx*dx,left=90,bottom=-210;
inline double x(int i){return left+dx*i;}
inline double y(int j){return bottom+dx*j;}
inline double sq(double a){return a*a;}
inline double fade(double a,double b,double v){
 double f=std::clamp((v-a)/(b-a),0.,1.);return f*f*(3-2*f);
}
inline double axis(double y){return 16.8*std::sin(y*.055)*std::sin(y*.019);}
inline double track(double t){return std::min(t,11.)*16-176;}
// Kinematic forcing in metres, independent of the dry surface layer.
// The roof above the burrow dilates, buckles and finally gives way.
inline double displacement(double px,double py,double t,double target){
 if(t<0)return 0;
 double edge=fade(0,17.5,std::min({px-left,330-px,py-bottom,90-py}));
 if(edge==0)return 0;
 double uplift=0;
 if(t<14){
  double along=py-track(t),side=px-target-axis(py);
  double q=sq(side/17.7)+sq(along/(along>0?15.7:48.5));
  if(q<6){
   double heave=(9.9+1.57*std::sin(.5*along)+.71*std::cos(.9*side))*std::exp(-q);
   double bow=.91*std::exp(-sq((std::abs(side)-12.8-.13*std::abs(along))/1.76)-sq((along+11.)/27.));
   double trail=-1.24*std::exp(-sq(side/7.9)-sq((along+36.)/23.));
   uplift=(heave+bow+trail)*fade(0,2,t)*(1-fade(10,14,t));
  }
 }
 double r=std::hypot(px-target,py);
 if(t>9&&r<88){
  double open=fade(9,19,t),close=fade(25,33,t);
  double radius=43.4+1.15*std::sin(px*.6+py*.2)+.8*std::cos(py*.8);
  double lead=std::clamp((px-target-py*.64)/17.6,-1.,1.);
  double collapse=fade(9.-1.65*lead,19.-1.65*lead,t)*fade(9.,10.4,t);
  double slump=fade(11,16,t)*(1.-fade(19,23,t));
  radius+=slump*(1.27*std::sin((px-target)*.3)+.95*std::cos(.5*py));
  double ring=std::exp(-sq((r-radius-2.6)/8.97));
  double fracture=std::sin(.89*px+.67*py)+.54*std::sin(1.47*py-.42*px);
  double fault=.39*std::sin(1.27*r+.63*fracture)+.32*std::tanh(3*fracture);
  uplift+=open*((5.9-2.48*close+fault)*ring)-collapse*(54.2-45.5*close)*(1-fade(19.5-close*14.5,radius+3.17,r));
 }
 return uplift*edge;
}
// Fixed foundation + forced displacement + conservative mobile cover.
// Edge speeds persist. Below the static limit a resting cell stays put.
// A moving slip decelerates at the lower kinetic-friction angle.
struct Layer{
 std::vector<float> ux,uy,stress;
 std::vector<double> bed,forcing,loose,rest,change;
 double lost=0,transport=0,peak=0,rate=0,activity=0;
 int frames=0;
 void clear(){*this=Layer{};}
 template<class H>void setup(H ground){
  clear();
  ux.assign(count,0);uy=ux;stress=ux;
  bed.resize(count);rest.resize(count);forcing.assign(count,0);change=forcing;
  for(int j=0;j<ny;j++)for(int i=0;i<nx;i++){
   double a=x(i),b=y(j);int k=i+j*nx;
   bed[k]=ground(a,b);
   rest[k]=1.06+.21*std::sin(a*.73-b*.33)+.12*std::sin(.097*a+.64*b);
  }
  loose=rest;
 }
 double value(int k)const{return forcing[k]+loose[k]-rest[k];}
 double read(double px,double py)const{
  double u=(px-left)/dx,v=(py-bottom)/dx;
  if(u<0||v<0||u>=nx-1||v>=ny-1||loose.empty())return 0.;
  int i=int(u),j=int(v),k=nx*j+i;u-=i;v-=j;
  return value(k)*(1.-std::max(u,v))+value(k+nx+1)*std::min(u,v)+
    (u>v?value(k+1)*(u-v):value(k+nx)*(v-u));
 }
 double error()const{
  double residual=lost;
  for(int k=0;k<int(loose.size());k++)residual+=(loose[k]-rest[k])*area;
  return residual;
 }
 void tick(double elapsed,double t,double target){
  if(loose.empty())return;
  frames++;
  int sub=std::max(1,int(std::ceil(elapsed*30-1.e-7)));
  double dt=elapsed/sub;
  int i0=std::max(1,int((target-83.-left)/dx)),i1=std::min(nx-2,int((target+83.-left)/dx));
  for(int j=1;j<ny-1;j++)for(int i=i0;i<=i1;i++){
   int k=j*nx+i;forcing[k]=displacement(x(i),y(j),t,target);
  }
  double moved=0;activity=0;
  std::fill(stress.begin(),stress.end(),0);
  for(int z=0;z<sub;z++){
   std::fill(change.begin(),change.end(),0.);
   auto flow=[&](int a,int b,float& w){
    double slope=(bed[a]+value(a)-bed[b]-value(b))/dx;
    if(w==0&&std::abs(slope)<.661)return;
    double tangent=slope/std::hypot(1.,slope);
    double speed=w+dt*9.81*tangent;
    double loss=dt*(9.81*.536/std::hypot(1.,slope)+.11*std::abs(speed));
    w=float(std::copysign(std::clamp(std::abs(speed)-loss,0.,10.),speed));
    if(w==0)return;
    if(w<0)std::swap(a,b);
    double flux=std::min(.222,dt*std::abs(w)/dx)*loose[a];
    if(flux<1.e-9)return;
    change[a]-=flux;change[b]+=flux;
    stress[a]+=float(flux);moved+=flux*area;
    activity=std::max(activity,double(std::abs(w)));peak=std::max(peak,activity);
   };
   for(int j=2;j<ny-3;j++)for(int i=i0;i<i1;i++){
    int k=j*nx+i;
    flow(k,k+1,ux[k]);flow(k,k+nx,uy[k]);
   }
   for(int j=2;j<ny-2;j++)for(int i=i0;i<=i1;i++){
    int k=j*nx+i;
    loose[k]+=change[k];
    if(t>13&&t<28&&forcing[k]<-8&&sq(x(i)-target)+sq(y(j))<24*24){
     double take=loose[k]*std::min(1.,dt*2.35)*fade(13.,16.,t)*(1.-fade(25.,28.,t));
     loose[k]-=take;lost+=take*area;
    }
   }
  }
  transport+=moved;rate=moved/elapsed;
 }
};
}
