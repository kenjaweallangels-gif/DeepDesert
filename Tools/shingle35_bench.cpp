#include "../Source/DeepDesert/Shingle35.h"
#include <cassert>
#include <cstdio>
using namespace Spall35;
int main(){
 Shingle s;
 for(int i=0;i<6;i++)s.parts.emplace_back(Vec{i*5.7,0.,-.33},2.4,1.5,i*6,i*6+6);
 auto surface=[](double x,double){return -std::clamp(x*.31,0.,11.);};
 Vec final;
 for(int hz:{30,60,120}){
  s.reset();
  s.hit({{-3.,0.,-.33},{1,0,0},88.,true});
  for(int n=0;n<6*hz;n++)s.advance(1./hz,surface);
  printf("%d Hz impacts %d pair %d roll %.4f travel %.4f moving %d\n",hz,s.kicks,s.bumps,s.roll,s.travel,int(s.moving));
  for(auto& c:s.parts){
   assert(std::abs(c.spin.v.sq()+c.spin.w*c.spin.w-1.)<1.e-9);
   assert(c.p.z>=surface(c.p.x,c.p.y)+c.base()-.05);
  }
  assert(s.kicks>0&&s.bumps>0&&s.roll>2&&s.travel>14&&!s.moving);
  if(hz==30)final=s.parts[0].p;else assert((final-s.parts[0].p).sq()<1.e-10);
 }
 s.reset();assert(!s.moving&&s.bumps==0&&s.kicks==0&&s.travel==0);
 Shingle boot;
 for(Vec v:{Vec{9,3,-.25},Vec{9,0,-2.5},Vec{-5,1,0},Vec{7,18,0}})
  boot.parts.emplace_back(v,2.,1.,0,1);
 assert(boot.scuff({0,0,0},{1,0,0},162)==1&&boot.scuffed==1);
 assert(boot.parts[0].u.x>0&&boot.parts[0].u.z>0&&boot.parts[0].u.y>0);
 for(int j=1;j<4;j++)assert(!boot.parts[j].active);
 for(int j=0;j<240;j++)boot.advance(1./120.,[](double,double){return 0.;});
 assert(boot.travel>2&&!boot.moving);printf("foot contact %d, travel %.3f cm\n",boot.scuffed,boot.travel);
 boot.reset();assert(!boot.scuffed);
 Field pile;Body c;c.sleep=true;c.radius=9;c.bound=13;c.p={0,0,13};c.arm[0]={0,0,12};
 pile.bodies.push_back(c);
 assert(pile.blocksStep({41,0,175},{32,0,0}));
 assert(!pile.blocksStep({12,0,175},{20,0,0}));
 assert(!pile.blocksStep({39,0,175},{33,0,2}));
 pile.bodies[0].p.z=4;
 assert(!pile.blocksStep({41,0,175},{32,0,0}));
 assert(pile.stepHeight({0,0,0})==16&&pile.stepHeight({29,0,0})==0);
 assert(pile.stepHeight({17,0,0})<16&&pile.stepHeight({17,0,0})>0);
 printf("pile step, slide and exit verified\n");
}
