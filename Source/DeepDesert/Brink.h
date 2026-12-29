#pragma once
#include "Saltation.h"
#include <vector>
#include <cmath>
#include <algorithm>
namespace Brink {
// Heights in cm relative to a local datum. Velocity of friction in m/s.
constexpr int nx=801,ny=481,count=nx*ny;
constexpr double datum=1200,cx=-45000,cy=-31200,dx=2.5,tick=.2;
constexpr double litres=dx*dx*.001;
inline int index(int i,int j){return std::clamp(i,0,nx-1)*ny+std::clamp(j,0,ny-1);}
inline double x(int i){return cx+(i-400)*dx;}
inline double y(int j){return cy+(j-240)*dx;}
inline bool inside(double a,double b,double margin=0){
 return std::abs(a-cx)<1000-margin&&std::abs(b-cy)<600-margin;
}
struct Surface {
 std::vector<double> h,rest,dz;
 std::vector<float> pack,flux;
 double volume=0,advected=0,fallen=0,elapsed=0;
 int steps=0;
 template<class Base>void build(Base sample){
  rest.resize(count);
  for(int i=0;i<nx;i++)for(int j=0;j<ny;j++){
   double a=(i-400)*.025,b=(j-240)*.025;
   double taper=Drift::smooth((10-std::abs(a))/1.75)*Drift::smooth((6-std::abs(b))/1.25);
   double bend=.66*std::sin(1.7*b+.57*a)+.52*std::sin(3.43*b+.6*std::cos(a*1.72));
   double phi=21.4*a+5.73*b+2.6*bend+1.6*std::sin(a*1.96-b*.86);
   double sand=(.67+.26*std::sin(a*1.24+b*2.7))*(std::sin(phi)+.26*std::sin(2*phi-.57))+
    .39*std::sin(27.*a+1.66*b-2*bend)+1.15*std::sin(5.1*a+2.4*b+bend);
   double shadow=Drift::smooth((a-.084*b+.43)*1.46);
   double slip=.47*std::sin(12*b+1.12*std::sin(2*a+3*b))+.32*std::sin(17*b-.92*a);
   double lip=3.1*std::exp(-std::pow((a-.063*b+.11*bend)/.36,2));
   rest[index(i,j)]=sample(x(i),y(j))-datum+taper*(sand*(1-shadow)+slip*shadow+lip+.071*std::sin(194*a+122*b));
  }
  h=rest;pack.assign(count,0);
  for(int n=0;n<12;n++)relax(1,nx-2,1,ny-2,n&1);
  rest=h;reset();
 }
 void reset(){
  h=rest;pack.assign(count,0);flux.assign(count,0);dz.assign(count,0);
  steps=0;volume=advected=fallen=elapsed=0;
 }
 double read(double a,double b)const{
  double u=(a-cx)/dx+400,v=(b-cy)/dx+240;
  int i=int(u),j=int(v);
  u-=i;v-=j;
  return datum+(1-std::max(u,v))*h[index(i,j)]+std::min(u,v)*h[index(i+1,j+1)]+
   (u>v?(u-v)*h[index(i+1,j)]:(v-u)*h[index(i,j+1)]);
 }
 // A failed face relaxes toward the lower dynamic slope. Reverse traversal
 // between sweeps, testing both diagonals as well as the cardinal directions.
 void relax(int a,int b,int c,int d,bool reverse){
  auto move=[&](int k,int p,double len){
   double diff=h[k]-h[p];
   if(std::abs(diff)<=.664*len)return;
   double q=.30*(std::abs(diff)-.602*len);
   if(diff<0)std::swap(k,p);
   h[k]-=q;h[p]+=q;fallen+=q*litres;
   pack[p]=std::max(0.f,pack[p]-float(q*.5));
  };
  for(int m=a;m<b;m++)for(int n=c;n<d;n++){
   int i=reverse?a+b-1-m:m,j=reverse?c+d-1-n:n,k=i*ny+j;
   move(k,k+ny,dx);move(k,k+1,dx);
   move(k,k+ny+1,dx*1.41421356);move(k+1,k+ny,dx*1.41421356);
  }
 }
 void boot(double a,double b,double ux,double uy,double speed){
  if(!inside(a,b,52))return;
  int i=int(std::round((a-cx)/dx))+400,j=int(std::round((b-cy)/dx))+240;
  struct Edge{int id;double w;};
  std::vector<Edge> rim;
  double cut=0,weights=0;
  for(int r=i-11;r<=i+11;r++)for(int s=j-11;s<=j+11;s++){
   double px=x(r)-a,py=y(s)-b,u=px*ux+py*uy,v=py*ux-px*uy;
   double arch=std::exp(-.054*(u+3.1)*(u+3.1));
   double edge=std::hypot(std::max(0.,std::abs(u)-9.8),v+((steps%2)?1:-1)*arch)-6.22+1.26*arch-.45*std::sin(u*.22);
   int k=index(r,s);
   if(edge<0){
    double sole=(2.88+.77*std::cos(.94*u-.34*std::abs(v)))*(1-.69*arch)*Drift::smooth(-edge*.42);
    double q=sole*std::clamp(.65+speed*.002,.75,1.35)*(1-.82*pack[k]);
    cut+=q;h[k]-=q;pack[k]=std::min(1.f,pack[k]+float(q*.38));
   }else if(edge<5.7){
    double w=(1-Drift::smooth(edge/5.7))*(1+.35*ux);
    weights+=w;rim.push_back({k,w});
   }
  }
  if(weights>0)for(auto e:rim)h[e.id]+=.64*cut*e.w/weights;
  volume+=(weights>0?.36:1.)*cut*litres;
  for(int n=0;n<5;n++)relax(i-14,i+14,j-14,j+14,n&1);
  ++steps;
 }
 void step(double shear){
  elapsed+=tick;
  std::fill(flux.begin(),flux.end(),0.f);
  if(shear<=.245)return;
  std::fill(dz.begin(),dz.end(),0.);
  // Wind accelerates up the stoss slope. The lee is sheltered. Deposits
  // are distributed over hop lengths of 10, 25 and 55 cm, on the old bed.
  for(int i=12;i<nx-26;i++){
   double w=Drift::smooth((i-12)/119.)*Drift::smooth((nx-26-i)/103.);
   for(int j=5;j<ny-5;j++){
    int k=i*ny+j;
    double factor=w*Drift::smooth((j-5)/48.)*Drift::smooth((ny-6-j)/48.);
    double slope=(h[k+5*ny]-h[k-5*ny])/(10*dx);
    double curved=h[k]-.5*(h[k+3*ny]+h[k-3*ny]);
    double u=shear*std::clamp(1+.48*slope+.18*curved,.15,1.38);
    double q=factor*std::min(.156,1.94*tick*Drift::capacity(float(u)))*(1-.46*pack[k]);
    if(q<=0)continue;
    double trap=std::clamp(.24+.094*(h[k]-h[k+4*ny]),.14,.67);
    double near=q*trap,mid=(q-near)*.60,far=q-near-mid;
    dz[k]-=q;dz[k+4*ny]+=near;dz[k+10*ny]+=mid;
    dz[k+22*ny]+=.5*far;dz[k+22*ny+2]+=.25*far;dz[k+22*ny-2]+=.25*far;
    advected+=q*litres;flux[k]=float(q);
   }
  }
  for(int k=0;k<count;k++){
   h[k]+=dz[k];pack[k]=std::max(0.f,pack[k]-float(.74*std::abs(dz[k])));
  }
  relax(1,nx-2,1,ny-2,false);
  relax(1,nx-2,1,ny-2,true);
 }
 double error()const{
  double total=0;for(int k=0;k<count;k++)total+=h[k]-rest[k];
  return volume+total*litres;
 }
};
}
