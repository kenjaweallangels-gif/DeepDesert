#pragma once
#include "Erg.h"
#include <algorithm>
#include <cmath>
#include <vector>

// The fault trace and the terrain samples are in metres. The rendered rock
// and the flight queries share the same two triangles on every grid cell.
namespace Ravine {
constexpr double axis=-672.,west=-952.,south=-190.,pitch=.8;
constexpr int nx=700,ny=850;
struct Outcrop{double x,y,w,l,top,deck,slope,turn;};
constexpr Outcrop group[]={
 {-169,-76,94,83,74,.43,.22,.11},{106,-78,58,77,112,.77,.14,-.27},
 {-98,40,58,121,127,.56,.47,-.09},{174,78,97,135,86,.48,-.17,.23},
 {65,103,34,41,98,.69,.07,.07},{-148,201,88,102,93,.34,-.16,.27},
 {106,215,74,67,83,.54,-.22,.13},{-55,176,23,29,76,.89,.23,-.15},
 {-114,313,72,93,131,.72,.44,.25},{133,315,62,107,117,.37,-.35,-.3},
 {73,354,33,38,69,.58,.34,.05},{-161,400,73,53,64,.61,.12,-.2}
};
using Erg::noise;
using Erg::ease;
inline double sample(double x,double y){
 const double s=x-axis;
 double bed=3.1*noise(x/16,y/24)+6.4*noise(x/49,y/42);
 double fracture=1.35*noise(x/5.3,y/7.6)+.64*noise(x/2.5,y/2.7);
 double rough=.41*noise(x/.94,y/1.26);
 double height=-50;
 for(auto& c:group){
  double dx=s-c.x,dy=y-c.y;
  if(std::abs(dx)>c.w*2.15+24||std::abs(dy)>c.l*2.15+24)continue;
  double u=(dx+c.turn*dy)/c.w,v=(dy-c.turn*dx)/c.l;
  double extent=std::max(std::abs(u),std::abs(v));
  double r=.68*extent+.32*std::hypot(u,v);
  // A pair of intersecting joint sets breaks up the continuous rim.
  double notch=std::abs(noise((x-.37*y)/17,c.y*.036)+.32*noise(x/13,y/13));
  double joint=1.-ease(0.,.17,notch);
  double d=(r-1)*std::min(c.w,c.l)+.75*bed+fracture+joint*3.1;
  double fluting=std::abs(noise(.137*y+.014*x,.022*x+c.x));
  d+=1.36*fluting+.99*noise(.061*x,.15*y);
  double crown=c.top*(.92+c.slope*.59*v-.13*u*u-.17*v*v)-.83*bed+fracture;
  double layer=c.top*c.deck-.079*dx-.024*dy+bed*.26;
  double toe=9.-.58*d+4.*noise(x/30,y/28)+.85*fracture;
  double rock=std::max(toe,std::min(crown,layer+(crown-layer)*ease(8.,24.,-d)));
  rock=toe+(rock-toe)*ease(-4.,11.,-d);
  // Bedding plane offsets are shared across adjacent fault blocks.
  double h=rock+.079*x+.024*y+.48*fracture;
  double seams=.78*std::sin(.77*h)+.29*std::sin(1.46*h)+.84*std::sin(.37*h);
  rock+=rough+.49*fracture-.85*joint+seams*ease(4.,38.,rock);
  height=std::max(height,rock);
 }
 // Keep a continuous channel. Both ends and the sides run below the sand.
 double rim=std::min({x-west,west+nx*pitch-x,y-south,south+ny*pitch-y,std::abs(s)-15.});
 return -55.+(height+55.)*ease(0.,19.,rim);
}
struct Field{
 std::vector<float> z;
 static int id(int i,int j){return j*(nx+1)+i;}
 void build(){
  z.resize((nx+1)*(ny+1));
  for(int j=0;j<=ny;j++)for(int i=0;i<=nx;i++)z[id(i,j)]=sample(west+pitch*i,south+pitch*j);
 }
 double read(double x,double y)const{
  double a=(x-west)/pitch,b=(y-south)/pitch;
  if(a<0||b<0||a>=nx||b>=ny||z.empty())return -100.;
  int i=int(a),j=int(b);
  a-=i;b-=j;
  return (1-std::max(a,b))*z[id(i,j)]+std::min(a,b)*z[id(i+1,j+1)]+
    (a>b?(a-b)*z[id(i+1,j)]:(b-a)*z[id(i,j+1)]);
 }
};
}
