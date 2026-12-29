#pragma once
#include "Barchan.h"
#include <vector>
#include <algorithm>
#include <cmath>

namespace ShoeBed {
// Two finer patches nested in the transport mesh. The fine layer is the
// permanent, pressure-dependent displacement relative to the mobile surface.
constexpr int n=201;
constexpr double dx=5.,radius=.5*(n-1)*dx,voxel=dx*dx*1.e-6;
inline double centre(int pad){return pad?Barchan::landing:Barchan::launch;}
inline int which(double x,double y){
 if(std::abs(y-Barchan::mid)>=radius)return -1;
 if(std::abs(x-centre(0))<radius)return 0;
 return std::abs(x-centre(1))<radius?1:-1;
}
inline double limit(double x){return std::clamp(x,0.,1.);}
struct Bed {
 std::vector<float> z;
 double packed=0,berm=0,depth=0;
 int boots=0;
 bool dirty=false;
 Bed(){reset();}
 void reset(){z.assign(n*n,0);packed=berm=depth=0;boots=0;dirty=true;}
 double read(double x,double y)const{
  double u=(x+radius)/dx,v=(y+radius)/dx;
  if(u<=0||v<=0||u>=n-1||v>=n-1)return 0.;
  int i=int(u),j=int(v),k=j*n+i;
  u-=i;v-=j;
  return z[k]*(1.-std::max(u,v))+z[k+n+1]*std::min(u,v)+
   (u>v?z[k+1]*(u-v):z[k+n]*(v-u));
 }
 // Units: force N, pressure kPa, depth cm. Plastic cap avoids continual
 // sinking under a parked craft. Rims receive the non-compacted fraction.
 void press(double x,double y,double fx,double fy,double force,double dt,bool boot=false){
  if(force<85.||std::max(std::abs(x),std::abs(y))>radius-(boot?32.:87.))return;
  double a=boot?14.7:59.5,b=boot?6.6:18.5;
  double stress=force/(4*a*b*.1);
  double penetration=(boot?2.45:6.7)*(1-std::exp(-stress/(boot?22.:38.)));
  double rate=boot?1.:(1-std::exp(-dt/.113));
  double lost=0.,pool=0.;
  struct Point{int k;double weight;};
  std::vector<Point> ring;
  int ci=int((x+radius)/dx),cj=int((y+radius)/dx),extent=boot?7:17;
  for(int j=std::max(1,cj-extent);j<=std::min(n-2,cj+extent);j++)
   for(int i=std::max(1,ci-extent);i<=std::min(n-2,ci+extent);i++){
    double u=i*dx-radius-x,v=j*dx-radius-y;
    double along=(u*fx+v*fy)/a,cross=(v*fx-u*fy)/b;
    double dist=boot?(std::hypot(along,cross)-1)*b:
     std::max((std::abs(along)-1)*a,(std::abs(cross)-1)*b);
    int k=i+n*j;
    if(dist<2.){
     double shape=limit((2.-dist)/6.);
     double tread=boot?.86+.14*std::cos(along*13.):.965+.035*std::cos(along*27.);
     double d=std::max(0.,z[k]+penetration*shape*tread)*rate;
     if(d<.003)continue;
     float before=z[k];z[k]=float(before-d);lost+=before-z[k];
     depth=std::max(depth,-double(z[k]));
    }else if(dist<(boot?10.:16.)){
     double w=std::max(0.,1-std::abs(dist-(boot?6.:9.))/(boot?4.:7.));
     pool+=w;ring.push_back({k,w});
    }
   }
  if(lost<=0)return;
  double shifted=0;
  if(pool>0)for(auto pt:ring){
   float before=z[pt.k];z[pt.k]+=float(lost*.39*pt.weight/pool);
   shifted+=z[pt.k]-before;
  }
  packed+=(lost-shifted)*voxel;berm+=shifted*voxel;
  if(boot)++boots;
  dirty=true;
 }
 double error()const{double s=0;for(float f:z)s+=f;return packed+s*voxel;}
};
}
