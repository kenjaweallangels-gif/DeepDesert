#pragma once
#include "Weathering42.h"
#include "Erg.h"
#include <array>
#include <vector>

// Stratified sandstone remnants beyond the eastern ridge. All coordinates in
// metres. Each surface has the same diagonal as its visible mesh.
namespace Mesa40 {
constexpr int N=384,tile=64;
enum class Shape { Table, Fins, Divide, Spur, Saddle };
struct Mass{double x,y,step,width,depth,top,angle,seed;Shape shape;};
inline constexpr Mass sites[]={
 {3650,986,2.7,206,251,344,.31,5.6,Shape::Table},
 {3470,-662,2.3,154,204,256,-.42,8.7,Shape::Fins},
 {5040,-194,3.8,245,388,312,.19,2.6,Shape::Divide},
 {2870,724,1.3,79,71,156,-.46,12.3,Shape::Spur},
 {4600,2270,3.7,217,314,324,-.56,16.3,Shape::Saddle}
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
 // Vary the profile of the cap and the volume of the talus where the
 // harder ledge has split. The notches reach across the entire cap.
 double down=0.;
 if(m.shape==Shape::Divide){
  double divide=std::abs(Y+.11+.16*X+.09*a);
  down=141.*(1.-ease(.026,.38,divide))+83.*ease(.22,.96,Y)+50.*ease(.38,1.,-Y);
 }else if(m.shape==Shape::Fins){
  double gaps=std::min(std::abs(Y+.22-.11*X),std::abs(Y-.64-.14*X));
  down=146.*(1.-ease(.018,.19,gaps))+81.*ease(.0,.8,-Y)+48.*ease(-.12,.41,Y);
 }else if(m.shape==Shape::Spur){
  down=85.*ease(-.49,.89,Y+.29*X)+34.*ease(.1,1.,std::abs(X));
 }else if(m.shape==Shape::Saddle){
  down=110.*(1.-ease(.05,.71,std::abs(X-.2*Y)));
 }else{
  down=80.*ease(.18,.79,-Y+.31*X)+56.*(1.-ease(.012,.153,std::abs(Y+.46-.12*X)));
 }
 double toe=std::max(0.,1.-std::abs(d+23.)/125.);
 double apron=toe*(12.+6.*noise(s*.08,t*.094)+4.3*noise(s*.14,t*.12)+2.4*c);
 h=std::max(foot+apron,h-down*(.88+.12*b));
 double bed=h+s*.035+t*.018;
 h+=3.8*std::sin(.136*bed+1.34*a)+1.6*std::sin(.311*bed)+1.9*c;
 h+=Weathering42::bench(s,t,h,m.seed);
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
