#pragma once
#include <algorithm>
#include <vector>
#include <cmath>

namespace Sight38 {
// World space in cm. Dilate the actual arch surface samples by one cell
// for the near clip plane. Keep openings below the bridge traversable.
struct Arch {
 static constexpr int nx=264,ny=288,nz=120;
 static constexpr double cell=25.;
 std::vector<unsigned char> occupied;
 void clear(){occupied.assign(nx*ny*nz,0);}
 static int index(double x,double y,double z){
  int i=int(std::floor((x-2800.)/cell)),j=int(std::floor((y+3600.)/cell)),k=int(std::floor((z+500.)/cell));
  if(i<1||j<1||k<1||i>=nx-1||j>=ny-1||k>=nz-1)return -1;
  return i+nx*(j+k*ny);
 }
 void mark(double x,double y,double z){
  int m=index(x,y,z);
  if(m<0||occupied[m]==2)return;
  for(int dz=-1;dz<=1;dz++)for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
   auto& v=occupied[m+dx+nx*(dy+ny*dz)];
   if(!v)v=1;
  }
  occupied[m]=2;
 }
 double fraction(double x,double y,double z,double u,double v,double w)const{
  if(occupied.empty()||x<0||x>12500||std::abs(y)>6800||z>5600)return 1.;
  const double length=std::sqrt(u*u+v*v+w*w);
  int steps=std::max(1,int(std::ceil(length/10.)));
  for(int n=1;n<=steps;n++){
   double a=double(n)/steps;
   int m=index(x+u*a,y+v*a,z+w*a);
   if(m>=0&&occupied[m])return std::max(0.,double(n-5)/steps);
  }
  return 1.;
 }
};
}
