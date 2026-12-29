#pragma once
#include "Erg.h"
#include <cmath>
#include <algorithm>
namespace Shoulder {
// A collar of refined cells around the active crest. Preserve the outer coarse
// edges and the inner dynamic patch perimeter. Units here are metres.
constexpr int left=-308,right=-252,bottom=-238,top=-170,sub=8;
// A tensor cubic B-spline rounds the quantised row maxima into a single
// ridge. Forcing a horizontal tangent at each row maximum scalloped the crest.
inline double cubic(double a,double b,double c,double d,double t){
 double u=1.-t;
 return (a*u*u*u+b*(4.-6.*t*t+3.*t*t*t)+c*(4.-6.*u*u+3.*u*u*u)+d*t*t*t)/6.;
}
inline double sample(const Erg::Field& f,double x,double y){
 double base=f.read(x,y);
 if(x< -506||x> -394||y< -366||y> -255)return base;
 double border=std::min({x+506.,-394.-x,y+366.,-255.-y});
 double edge=std::max(std::abs(x+450.)-10.,std::abs(y+312.)-6.);
 if(edge<=0||border<=0)return base;
 double a=Erg::grid(x),b=Erg::grid(y);int i=int(a),j=int(b);
 auto row=[&](int k){
  return cubic(f.value(i-1,k),f.value(i,k),f.value(i+1,k),f.value(i+2,k),a-i);
 };
 double value=cubic(row(j-1),row(j),row(j+1),row(j+2),b-j);
 double weight=Erg::ease(0,3.8,edge)*Erg::ease(0,7,border);
 double fine=.023*Erg::noise(1.13*x,.91*y)+.058*Erg::noise(.41*x,.32*y);
 return base+weight*(value-base+fine);
}
inline double coord(int anchor,int n){
 int i=Erg::Center+anchor+n/sub;
 return Erg::axis(i)+(Erg::axis(i+1)-Erg::axis(i))*(n%sub)/sub;
}
}
