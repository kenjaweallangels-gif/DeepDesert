#pragma once
#include "Erg.h"
#include <array>

// Nested, metre-based terrain patches. Each finer edge samples exactly the
// triangles it replaces. The pilot and the mesh read the same stored heights.
namespace Summit39 {
struct Patch{
 double west,south,spacing;
 int nx,ny;
 std::vector<float> z;
 Patch(double x,double y,double step,int width,int height):
  west(x),south(y),spacing(step),nx(width+1),ny(height+1),z(nx*ny){}
 double east()const{return west+(nx-1)*spacing;}
 double north()const{return south+(ny-1)*spacing;}
 bool inside(double x,double y)const{return x>=west&&x<=east()&&y>=south&&y<=north();}
 int at(int i,int j)const{return j*nx+i;}
 double value(int i,int j)const{return z[at(i,j)];}
 double read(double x,double y)const{
  double u=(x-west)/spacing,v=(y-south)/spacing;
  int i=std::clamp(int(u),0,nx-2),j=std::clamp(int(v),0,ny-2);
  u-=i;v-=j;
  return (1.-std::max(u,v))*value(i,j)+std::min(u,v)*value(i+1,j+1)
        +std::abs(u-v)*(u>v?value(i+1,j):value(i,j+1));
 }
 template<class Source,class Detail>void fit(const Source& base,Detail detail,double fade){
  for(int j=0;j<ny;j++)for(int i=0;i<nx;i++){
   double x=west+i*spacing,y=south+j*spacing;
   double edge=spacing*std::min({i,nx-1-i,j,ny-1-j});
   double f=Erg::ease(0,fade,edge);
   z[at(i,j)]=float(base.read(x,y)*(1.-f)+f*detail(x,y));
  }
 }
};
inline double spline(double a,double b,double c,double d,double t){
 double u=1.-t;
 return (a*u*u*u+b*(4.-6.*t*t+3.*t*t*t)+c*(4.-6.*u*u+3.*u*u*u)+d*t*t*t)/6.;
}
struct Summit{
 Patch apron{1910.,380.,.5,528,480};
 Patch ridge{2014.,470.,.0625,1024,896};
 explicit Summit(const Erg::Field& base){
  using Erg::noise;
  apron.fit(base,[&](double x,double y){
   double u=Erg::grid(x),v=Erg::grid(y);int i=int(u),j=int(v);
   auto row=[&](int k){return spline(base.value(i-1,k),base.value(i,k),base.value(i+1,k),base.value(i+2,k),u-i);};
   double h=spline(row(j-1),row(j),row(j+1),row(j+2),v-j);
   double s=.854*x+.52*y,t=.854*y-.52*x;
   return h+.082*noise(s*.114,t*.056)+.028*noise(s*.19,t*.31);
  },25.);
  ridge.fit(apron,[&](double x,double y){
   double u=(x-apron.west)/.5,v=(y-apron.south)/.5;int i=int(u),j=int(v);
   auto row=[&](int k){return spline(apron.value(i-1,k),apron.value(i,k),apron.value(i+1,k),apron.value(i+2,k),u-i);};
   double h=spline(row(j-1),row(j),row(j+1),row(j+2),v-j);
   double s=.854*x+.52*y,t=.854*y-.52*x;
   double curve=noise(.38*s,.49*t);
   double a=17.1*s+2.47*t+3.7*curve+.87*noise(s*.76,t*1.1);
   double b=21.5*s-1.6*t+2.66*noise(s*.36,t*.39);
   double cross=Erg::ease(-.62,.76,noise(.61*s,.37*t));
   double shape=(1.-cross)*(sin(a)+.21*sin(2*a-.7))+cross*sin(b);
   double loose=Erg::ease(-.83,.56,noise(.35*s,.43*t));
   return h+.0056*loose*shape+.003*noise(.51*s,t*1.68);
  },2.);
 }
 double read(double x,double y)const{return ridge.inside(x,y)?ridge.read(x,y):apron.read(x,y);}
};
}
