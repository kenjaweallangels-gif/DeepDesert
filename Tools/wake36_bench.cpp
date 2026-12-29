#include "../Source/DeepDesert/Spall35.h"
#include <cassert>
#include <cstdio>
using namespace Sill33;
int main(){
 Wake36::Field wind;wind.clear();
 auto flat=[](int){return 0.;};
 Spall35::Body stone;stone.p={0,0,9};stone.radius=10;stone.bound=21;
 stone.free=stone.sleep=true;
 for(int k=0;k<26;k++){
  double t=k*6.28318530718/26;
  stone.arm[k]={16*std::cos(t),7.2*std::sin(t),8.};
 }
 auto field=[&](Spall35::Body a){wind.raster(std::vector<Spall35::Body>{a},flat);};
 field(stone);
 int origin=at(320,128),area=wind.solid;
 assert(wind.hard(origin)&&!wind.hard(origin+15)&&wind.speed(origin)==0);
 assert(wind.speed(origin+10)<wind.speed(origin-10));
 assert(wind.hard(origin+4)&&!wind.hard(origin+nx*4));
 double max=0,min=1;
 for(int i=1;i<80;i++){
  max=std::max(max,wind.speed(origin+nx*i));
  min=std::min(min,wind.speed(origin+5+i));
  assert(std::abs(wind.speed(origin+nx*i)-wind.speed(origin-nx*i))<1e-5);
 }
 printf("test boulder, %d cells, flank factor %.3f, minimum behind %.3f\n",area,max,min);
 assert(max>1.08&&min<.6);
 // A quarter-turn changes the projected aerodynamic footprint.
 for(auto& q:stone.arm)q={-q.y,q.x,q.z};
 field(stone);assert(wind.hard(origin+4*nx)&&!wind.hard(origin+4));
 stone.p.x+=80*dx;field(stone);
 assert(!wind.hard(origin)&&wind.speed(origin)==1&&wind.hard(origin+80));
 stone.p.z=-10;field(stone);
 assert(wind.solid==0&&wind.wake==0&&wind.speed(origin+80)==1);
 stone.p.z=9;stone.sleep=false;stone.u={0,0,-179};field(stone);assert(!wind.solid);
 stone.sleep=true;stone.u={};
 for(int edge:{-1,1})for(int sign:{-1,1}){
  stone.p.x=edge*(L-dx);stone.p.y=sign*(W-dx);field(stone);
  assert(wind.solid>0&&wind.wake<6000);
 }
 printf("rotation, travel, burial, free fall and four boundaries verified\n");
}
