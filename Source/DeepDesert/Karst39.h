#pragma once
#include "Erg.h"
#include <vector>
#include <algorithm>
#include <cmath>

namespace Karst39 {
// Centimetres local to the underground datum. Signed distance to the
// union of weathered galleries sets the opening, sediment and clearance.
constexpr int nx=1209,ny=769;
constexpr double step=12.5;
constexpr double west=-1300.,south=-4800.;
struct Segment{double x,y,u,v,r,s;};
constexpr Segment passages[]={
 {-540,0,1310,0,398,474},{1310,0,3080,-442,455,953},
 {2780,-385,3380,-1960,592,316},{3380,-1960,4900,-2980,323,543},
 {4900,-2980,5650,-1170,446,341},{5650,-1170,4820,160,358,566},
 {4820,160,3060,-450,574,842},{3040,-320,4010,1730,685,419},
 {4010,1730,2850,2890,414,306},{2850,2890,1270,2380,312,556},
 {1270,2380,590,1210,560,267},{590,1210,1310,0,264,390},
 {4010,1730,5510,2110,366,297},{5510,2110,7190,850,312,1265},
 {4690,160,7520,120,474,1710},{7500,0,9320,-1930,1661,349},
 {9300,-1980,7660,-3210,354,460},{7660,-3210,4900,-2980,467,368},
 {7910,-50,9510,1270,1480,450},{9510,1270,8620,3010,443,431},
 {8620,3010,6910,3120,443,372},{6910,3120,5510,2110,352,310},
 {9320,-1930,10900,-770,344,518},{10900,-770,11460,1020,522,346},
 {11460,1020,9510,1270,365,376},{11460,1020,12670,2560,323,567},
 {12670,2560,10860,3230,528,251},{10860,3230,8620,3010,268,395}
};
struct Cell{float floor,roof,room,pit;};
struct System{
 std::vector<Cell> grid;
 static int at(int i,int j){return j*nx+i;}
 static Cell form(double x,double y){
  using Erg::noise;using Erg::ease;
  double a=noise(.0019*x,.0021*y),b=noise(.0042*y-.001*x,.0047*x);
  double u=x+74*a+25*b,v=y+80*noise(.002*x+21.,.0018*y)+23*noise(.004*x,.006*y);
  double room=-9999;
  for(auto q:passages){
   if(u<std::min(q.x,q.u)-2000||u>std::max(q.x,q.u)+2000||v<std::min(q.y,q.v)-2000||v>std::max(q.y,q.v)+2000)continue;
   double dx=q.u-q.x,dy=q.v-q.y;
   double t=std::clamp(((u-q.x)*dx+(v-q.y)*dy)/(dx*dx+dy*dy),0.,1.);
   double d=q.r+t*(q.s-q.r)-std::hypot(u-q.x-dx*t,v-q.y-dy*t);
   double h=std::max(0.,1.-std::abs(d-room)/129.);
   room=std::max(room,d)+h*h*32.25;
  }
  double grit=noise(x*.031,y*.034),seam=noise(.012*x+.002*y,.010*y);
  room+=33*seam+18*grit;
  double brink=std::hypot((u-7660)*.964,(v-88)*1.12)-884+32*seam;
  double pocket=std::hypot(u-3290,v+730)-339+20*seam;
  double pit=std::min(brink,pocket);
  double abyss=11400.*(1.-ease(-241.,31.,brink))+3420.*(1.-ease(-125.,22.,pocket));
  double grade=-.063*x+.018*y+38.*a+19.*b+22.*std::sin(.003*x+.001*y);
  double toe=1.-ease(72.,222.,room);
  double rock=grade+toe*(73+35*seam+19*grit)+4.8*seam+1.62*grit;
  double shaft=1.-ease(-310.,-60.,pit);
  double floor=rock-abyss+shaft*(45.*seam+97.*b);
  double roof=grade+268+267*std::sqrt(std::max(0.,room)/302.)+room*.44+106*b+42*grit+66*seam;
  roof+=1260.*ease(542.,1500.,room)+315*ease(-.25,.84,a);
  // Scallops open along joints in the roof. Their registered depth is
  // shared with the torch, headroom and foot clearance queries.
  double strike=.762*x-.648*y,across=.648*x+.762*y;
  double seamDepth=std::abs(noise(.0071*strike,.00172*across)+.093*grit);
  double opening=1.-ease(.015,.205,seamDepth);
  double flute=noise(.019*strike+.44*seam,.007*across+.53*a);
  double tooth=ease(-.31,.84,flute);
  roof+=ease(53.,213.,room)*(86.*opening+21.*flute-25.*tooth*(1.-opening));
  floor+=ease(83.,192.,room)*ease(32.,130.,pit)*(2.25*flute+.72*noise(.045*x,.039*y));
  double join=grade+255.+48*b+38*seam;
  floor=join+(floor-join)*ease(0.,106.,room);
  roof=join+(roof-join)*ease(0.,123.,room);
  roof=std::max(roof,floor);
  return {float(floor),float(roof),float(room),float(pit)};
 }
 void build(){
  grid.resize(nx*ny);
  for(int j=0;j<ny;j++)for(int i=0;i<nx;i++)grid[at(i,j)]=form(west+i*step,south+j*step);
 }
 Cell read(double x,double y)const{
  double u=(x-west)/step,v=(y-south)/step;
  if(grid.empty()||u<0||u>=nx-1||v<0||v>=ny-1)return {0,0,-1,-1};
  int i=int(u),j=int(v),k=at(i,j);u-=i;v-=j;
  auto mix=[&](float Cell::*m){
   return float((1.-std::max(u,v))*(grid[k].*m)+std::min(u,v)*(grid[k+nx+1].*m)+std::abs(u-v)*(grid[k+(u>v?1:nx)].*m));
  };
  return {mix(&Cell::floor),mix(&Cell::roof),mix(&Cell::room),mix(&Cell::pit)};
 }
 // The lip is outside the walking envelope. Evaluate a continuous cut
 // inside that narrow annulus and keep the original edge samples elsewhere.
 double lipHeight(double x,double y)const{
  Cell base=read(x,y);
  double w=Erg::ease(-338.,-235.,base.pit)*(1.-Erg::ease(47.,84.,base.pit));
  if(w<=0)return base.floor;
  double h=form(x,y).floor;
  double ripple=Erg::noise(x*.031+y*.017,y*.021-x*.012);
  double tooth=Erg::noise(x*.084,y*.057);
  double cut=Erg::ease(-178.,-21.,base.pit);
  return base.floor+w*(h-base.floor+cut*(10.*ripple+3.1*tooth));
 }
 bool refine(int i,int j)const{
  int k=at(i,j);
  float nearEdge=std::min({grid[k].pit,grid[k-1].pit,grid[k-nx].pit,grid[k-nx-1].pit});
  float farEdge=std::max({grid[k].pit,grid[k-1].pit,grid[k-nx].pit,grid[k-nx-1].pit});
  return nearEdge<85&&farEdge>-340;
 }
 bool clear(double x,double y)const{
  Cell c=read(x,y);return c.pit>96&&c.room>147&&c.roof-c.floor>235;
 }
 void move(double& x,double& y,double dx,double dy)const{
  int n=std::max(1,int(std::ceil(std::hypot(dx,dy)/9.)));
  dx/=n;dy/=n;
  for(int i=0;i<n;i++){
   auto go=[&](double u,double v){
    if(!clear(u,v)||std::abs(read(u,v).floor-read(x,y).floor)>19.)return false;
    x=u;y=v;return true;
   };
   if(!go(x+dx,y+dy)){go(x+dx,y);go(x,y+dy);}
  }
 }
};
}
