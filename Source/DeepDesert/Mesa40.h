#pragma once
#include "Erg.h"
#include <array>
#include <vector>

// Stratified sandstone remnants beyond the eastern ridge. All coordinates in
// metres. Each surface has the same diagonal as its visible mesh.
namespace Mesa40 {
constexpr int N=384,tile=64;
struct Mass{double x,y,step,width,depth,top,angle,seed;};
inline constexpr Mass sites[]={
 {3650,986,2.7,206,251,344,.31,5.6},
 {3470,-662,2.3,154,204,256,-.42,8.7},
 {5040,-194,3.8,245,388,312,.19,2.6},
 {2870,724,1.3,79,71,156,-.46,12.3},
 {4600,2270,3.7,217,314,324,-.56,16.3}
};
constexpr double buried=-126.;
inline double surface(const Mass& m,double x,double y){
 using Erg::ease;using Erg::noise;
 double u=x-m.x,v=y-m.y,cs=std::cos(m.angle),sn=std::sin(m.angle);
 double s=cs*u+sn*v,t=cs*v-sn*u;
 double a=noise(s*.009+m.seed,t*.005), b=noise(s*.032,t*.016+m.seed);
 double c=noise(s*.112-m.seed,t*.068);
 double bend=24.*a+9.*b+3.1*c;
 double X=s/m.width,Y=t/m.depth;
 double r=std::pow(std::pow(std::abs(X),3.6)+std::pow(std::abs(Y),3.6),1./3.6);
 // Oblique beds separated by drainage channels and joints. Columns are
 // detached along the same fractures that cross the summit.
 double line=std::abs(noise(t/84+m.seed,s/248)+.093*b+.048*c);
 double river=1.-ease(.026,.26,line);
 double joint=1.-ease(.018,.148,std::abs(noise((t+.39*s)/32,s/93+m.seed)+.082*c));
 double d=(1.-r)*m.width+bend;
 double wall=d-47.*river-12.*joint+4.*c;
 double spur=std::hypot((X+1.03)*2.65,(Y+.61)*3.9);
 double pillar=(1.-spur)*m.width*.41+10.*b+4.*a+3.*c;
 double crest=m.top+.043*s-.074*t+17.*a+8.*b+3.1*c;
 crest-=36.*river+12.*joint+28.*ease(.22,.53,std::abs(Y-.16));
 double main=std::min(crest,m.top*.39+wall*4.85);
 double detached=std::min(crest*.79,m.top*.34+pillar*6.);
 double bench=std::min(crest*.56+6.*b,m.top*.28+(d+32.-27*river)*1.46);
 double foot=m.top*.31+d*.64-12.*river+8.*a+3.*b;
 double h=std::max({main,detached,bench,foot});
 double bed=h+s*.035+t*.018;
 h+=3.8*std::sin(.136*bed+1.34*a)+1.6*std::sin(.311*bed)+1.9*c;
 double limit=std::max(std::abs(u),std::abs(v))/(m.step*N*.5);
 return buried+(std::max(buried,h)-buried)*(1.-ease(.78,.97,limit));
}
struct Block{
 Mass m;
 std::vector<float> z;
 explicit Block(Mass shape):m(shape),z((N+1)*(N+1)){
  for(int j=0;j<=N;j++)for(int i=0;i<=N;i++)z[id(i,j)]=surface(m,worldX(i),worldY(j));
 }
 static int id(int i,int j){return j*(N+1)+i;}
 double worldX(int i)const{return m.x+(i-N/2)*m.step;}
 double worldY(int j)const{return m.y+(j-N/2)*m.step;}
 double value(int i,int j)const{return z[id(std::clamp(i,0,N),std::clamp(j,0,N))];}
 bool near(double x,double y,double extra=0.)const{
  return std::abs(x-m.x)<=m.step*N*.5+extra&&std::abs(y-m.y)<=m.step*N*.5+extra;
 }
 double read(double x,double y)const{
  if(!near(x,y))return buried;
  double u=(x-m.x)/m.step+N*.5,v=(y-m.y)/m.step+N*.5;
  int i=std::clamp(int(u),0,N-1),j=std::clamp(int(v),0,N-1);
  u-=i;v-=j;
  return (1.-std::max(u,v))*value(i,j)+std::min(u,v)*value(i+1,j+1)
       + std::abs(u-v)*(u>v?value(i+1,j):value(i,j+1));
 }
};
struct Range{
 std::vector<Block> blocks;
 Range(){for(auto m:sites)blocks.emplace_back(m);}
 double read(double x,double y)const{
  double result=buried;
  for(const auto& block:blocks)result=std::max(result,block.read(x,y));
  return result;
 }
 double envelope(double x,double y,double yaw)const{
  double a=std::cos(yaw),b=std::sin(yaw),high=buried;
  for(const auto& block:blocks)if(block.near(x,y,14.)){
   for(int i=-24;i<=24;i++)for(int j=-4;j<=4;j++)
    high=std::max(high,block.read(x+a*j-b*i*.5,y+b*j+a*i*.5));
  }
  return high;
 }
};
}
