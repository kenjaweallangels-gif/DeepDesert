#pragma once
#include "Weathering42.h"
#include "Erg.h"
#include <algorithm>
#include <cmath>
#include <vector>

// Regional bedrock surface, in metres. Locally tilted sedimentary blocks
// stand on a shallower weathered foot. Cut them at shared fracture planes.
namespace Highlands {
constexpr int N=960,span=60;
constexpr double step=4.,edge=N*step*.5;
inline double level(double x,double y){
 using Erg::noise;using Erg::ease;
 double r=hypot(x,y);
 if(r<914||r>1876)return -56.;
 double s=.914*x+.406*y,t=.914*y-.406*x;
 double bend=105*noise(s/326,t/285)+42*noise(s/107+5,t/168);
 double cut=std::abs(noise(.0071*s,.0033*t+.47)+.14*noise(s/45,t/52));
 double joint=std::abs(noise((t+.29*s)/58,s/113)+.17*noise(t/20,s/45));
 double scar=1.-ease(.028,.24,cut);
 double ravine=1.-ease(0.,.26,joint);
 double angle=atan2(y,x);
 double d=r+90*sin(3*angle+.66)+77*cos(5*angle+.29)+bend;
 double uplift=74+86*noise(s/405+11,t/367-2)+45*noise(s/156,t/183+2);
 double height=std::max(21.,uplift+21*noise(s/83+3,t/128));
 double slip=d+36*noise(s/36+4,t/79)-45*scar-20*ravine;
 double foothill=std::min(.51*(slip-955),.34*(1360-slip));
 double lower=std::min(.34*height+.16*(d-1050),foothill);
 double ledge=height*(.18+.82*ease(1064.,1109.,slip))-.14*(d-1090)-24*scar;
 double upper=std::min({ledge,1.48*(1320-d),1.2*(slip-1028)});
 double outer=std::min(.56*(d-1328),.53*(1830-d));
 double spine=157+69*noise(x/226,y/203)+43*noise(t/79,s/97)+.11*(d-1503);
 outer=std::min(outer+47*ease(1380.,1520.,slip),spine)-21*scar;
 double h=std::max({lower,upper,outer})-ravine*(3.+.15*height);
 h+=6*noise(s/24,t/25)+2.5*noise(x/9,y/11);
 h+=3.4*sin(.17*(h+.079*x+.024*y))+.93*noise(x/6,y/6);
 h+=Weathering42::bench(s,t,h,3.8);
 double gate=ease(914.,1040.,r)*ease(1876.,1701.,r);
 return -56.+gate*(std::max(h,-56.)+56.);
}
struct Field{
 std::vector<float> z;
 static int id(int i,int j){return j*(N+1)+i;}
 void build(){
  z.resize((N+1)*(N+1));
  for(int j=0;j<=N;j++)for(int i=0;i<=N;i++)z[id(i,j)]=level(i*step-edge,j*step-edge);
 }
 double read(double x,double y)const{
  double u=(x+edge)/step,v=(y+edge)/step;
  if(z.empty()||u<0||v<0||u>=N||v>=N)return -56.;
  int i=int(u),j=int(v);u-=i;v-=j;
  return (1-std::max(u,v))*z[id(i,j)]+std::min(u,v)*z[id(i+1,j+1)]+
   (u>v?(u-v)*z[id(i+1,j)]:(v-u)*z[id(i,j+1)]);
 }
};
}
