#pragma once
#include "Wake36.h"
namespace Shelf34 {
using namespace Sill33;
constexpr double ox=-1400,oy=-1200,mx=cx+ox,my=cy+oy;
inline bool contains(double px,double py){return Sill33::inside(px-ox,py-oy);}
inline bool nearby(double px,double py){return std::abs(px-mx)<1150&&std::abs(py-my)<537;}
struct Cell {float top,blanket,edge,wake;};
struct Apron{
 std::vector<Cell> site;
 std::vector<float> stress,side;
 std::vector<double> changes,base;
 std::vector<unsigned char> closed;
 Sill33::Bed soil;
 Wake36::Field wind;
 int ticks=0,uncovered=0,covered=0;
 double flux=0,eroded=0,raised=0,last=0;
 int id(double px,double py)const{
  if(site.empty()||!contains(px,py))return -1;
  return at(int((px-mx+L)/dx+.5),int((py-my+W)/dx+.5));
 }
 double top(double px,double py)const{
  int k=id(px,py);return k<0?-10000.:cz+site[k].top;
 }
 bool blocked(double px,double py)const{
  int k=id(px,py);return k>=0&&closed[k];
 }
 double read(double px,double py)const{return soil.read(px-ox,py-oy);}
 void init(const Barchan::Surface& dune,bool mobile=true){
  const int count=nx*ny;
  if(site.size()!=count)return;
  base.resize(count);changes.resize(count);stress.resize(count);side.resize(count);closed.assign(count,0);
  for(int j=0;j<ny;j++)for(int i=0;i<nx;i++){
   int k=at(i,j);
   auto& c=site[k];
   base[k]=dune.read(x(i)+ox,y(j)+oy)+c.blanket;
   double exposure=std::min({i,j,nx-i-1,ny-j-1})/32.;
   stress[k]=float(clip(exposure)*(1.-.94*c.wake)*(1.+.47*c.edge));
   side[k]=0;
   if(j>2&&j<ny-3)side[k]=std::clamp(2.2f*(site[k-3*nx].edge-site[k+3*nx].edge),-.78f,.78f);
  }
  wind.seed(site,base,mobile);
  // Raster dilated by a 25 cm body radius. For flight use the unfiltered top.
  for(int j=1;j<ny-1;++j)for(int i=1;i<nx-1;++i){
   int k=at(i,j);if(cz+site[k].top-base[k]<24)continue;
   for(int a=-8;a<=8;++a)for(int b=-8;b<=8;++b)
    if(a*a+b*b<=64&&i+a>=0&&i+a<nx&&j+b>=0&&j+b<ny)closed[at(i+a,j+b)]=1;
  }
  reset();
 }
 void reset(){
  if(site.empty())return;
  soil.reset();ticks=uncovered=covered=0;flux=eroded=raised=last=0;
  wind.clear();soil.detail=wind.bed;
 }
 template<class Bodies> void shadows(const Barchan::Surface& dune,const Bodies& rocks){
  wind.raster(rocks,[&](int k){
   return dune.read(x(k%nx)+ox,y(k/nx)+oy)+soil.detail[k]+soil.pile[k]-cz;
  });
 }
 // Equal and opposite transfers of equivalent bulk height. No flux at seams.
 // Short hops hit the first obstructing face; sheltered cells entrain less.
 template<class Spray> void advance(const Barchan::Surface& dune,double gust,Spray spray){
  last=0;
  if(site.empty()||gust<6.8)return;
  auto& sand=soil.pile;
  ++ticks;
  std::fill(changes.begin(),changes.end(),0.);
  for(int j=0;j<ny;j++)for(int i=0;i<nx;i++){
   int k=at(i,j);soil.base[k]=dune.read(x(i)+ox,y(j)+oy)+soil.detail[k];
  }
  auto height=[&](int k){return soil.base[k]+sand[k];};
  for(int j=6;j<ny-6;++j)for(int i=6;i<nx-14;++i){
   int k=at(i,j);
   double speed=gust*stress[k]*wind.speed(k);
   double depth=height(k)-(cz+site[k].top);
   if(depth<=0||speed<=6.8)continue;
   double slope=std::clamp((height(k+1)-height(k-1))/(2*dx),-.6,.6);
   double rate=.000013*speed*(speed*speed-46.24)*(1.+.89*slope);
   double q=std::min({rate,depth,std::max(0.,8.+sand[k])});
   if(q<.0001)continue;
   int span=std::clamp(int(speed*.47),3,12),to=k;
   double lateral=0;
   for(int s=1;s<=span;s++){
    lateral+=std::clamp(side[to]+wind.flow[to].yaw,-.89f,.89f);
    int t=k+s+nx*std::clamp(int(std::round(lateral)),-4,4);
    if(wind.hard(t)){++wind.stops;break;}
    if(cz+site[t].top>=height(t)+.1)break;
    to=t;
    if(wind.flow[t].shade>.64&&s>2)break;
   }
   if(k==to)continue;
   // A narrow pocket stops receiving saltation when its fill reaches
   // the ballistic crest rather than accumulating an isolated spike.
   // Even beneath an overhang the continuous sand mesh needs a stable
   // contact angle. Reject incoming hops where the collar is already full.
   double limit=std::min({height(to-1),height(to+1),height(to-nx),height(to+nx)})+dx*.589;
   double scour=std::max({height(k-1),height(k+1),height(k-nx),height(k+nx)})-dx*.63;
   q=std::min({q,height(k)-scour,std::min(limit,height(k)+dx*.47*span)-height(to)-std::max(0.,changes[to])});
   if(q<.0001)continue;
   changes[k]-=q;changes[to]+=q;last+=q*cell;
   ++wind.hops;
   if(wind.hard(k)||wind.hard(to))++wind.under;
   if(wind.flow[to].shade>.18)wind.skip+=q*cell;
   if((unsigned(k)*2654435761u+unsigned(ticks)*76183u)%391==0)spray(k,to,q);
  }
  // Moving surface grains creep downhill or over a low crest in short
  // steps. Use the same height budget as the airborne grains.
  for(int j=5;j<ny-5;j++)for(int i=6;i<nx-7;i++){
   int k=at(i,j);
   double speed=gust*stress[k]*wind.speed(k);
   if(speed<=7.6||wind.hard(k+1)||height(k+1)<cz+site[k+1].top)continue;
   double crest=height(k)-.5*(height(k-4)+height(k+4));
   double take=height(k)+dx*.608-std::max({height(k-1),height(k+1),height(k-nx),height(k+nx)});
   double give=std::min({height(k),height(k+2),height(k+1-nx),height(k+1+nx)})+dx*.586-height(k+1);
   double q=std::min({take-std::abs(changes[k]),give-std::abs(changes[k+1]),.092*clip((speed-7.6)*.079)*std::clamp(.65+.83*crest,.07,1.56),
     height(k)-cz-site[k].top+std::min(0.,changes[k]),8.+sand[k]+std::min(0.,changes[k]),
     height(k)-height(k+1)+dx*.50-std::abs(changes[k+1])});
   if(q<.0001)continue;
   changes[k]-=q;changes[k+1]+=q;wind.drag+=q*cell;
  }
  flux+=last;
  for(int k=0;k<nx*ny;k++){
   sand[k]+=changes[k];wind.trace(k,changes[k]);
  }
  // Dry avalanche relaxation stops at the rock surface.
  auto spill=[&](int a,int b){
   if(wind.hard(a)||wind.hard(b))return;
   if(height(a)<height(b))std::swap(a,b);
   double slope=height(a)-height(b);
   if(slope<dx*.661||height(b)<cz+site[b].top)return;
   double v=std::min({(slope-dx*.591)*.43,height(a)-cz-site[a].top,sand[a]+8.});
   if(v>0){sand[a]-=v;sand[b]+=v;}
  };
  uncovered=covered=0;eroded=raised=0;
  for(int v=2;v<ny-3;v++)for(int u=2;u<nx-3;u++){
   int i=ticks%2?u:nx-1-u,j=ticks%2?v:ny-1-v,k=at(i,j);
   spill(k,k+1);spill(k,k+nx);
  }
  for(int k=0;k<nx*ny;k++){
   double rock=cz+site[k].top;
   if(base[k]>rock&&height(k)<=rock+.001)++uncovered;
   if(base[k]<=rock&&height(k)>rock+.001)++covered;
   eroded=std::max(eroded,-sand[k]);raised=std::max(raised,sand[k]);
  }
  for(auto& print:soil.prints){
   int k=at(print.a+Sole::radius,print.b+Sole::radius);
   print.wear*=std::exp(-.13*clip((gust*stress[k]*wind.speed(k)-6.8)*.081));
  }
  soil.dirty=true;
 }
};
}
