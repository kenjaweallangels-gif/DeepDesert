#include "../Source/DeepDesert/Receiver31.h"
#include <cassert>
#include <cstdio>
int main(){
 using namespace Fault;
 for(int frequency:{25,30,60}){
  Receiver sensors[3];
  double maximum[3]{},when[3]{};
  for(int f=0;f<frequency*23;f++){
   double t=double(f)/frequency;
   for(int n=0;n<3;n++){
    double y=-133+39*n;
    auto& g=sensors[n];g.advance(1./frequency,displacement(170+axis(y),y,t,170));
    if(g.amplitude>maximum[n]){maximum[n]=g.amplitude;when[n]=t;}
   }
  }
  printf("%d Hz peaks at %.3f %.3f %.3f s\n",frequency,when[0],when[1],when[2]);
  assert(when[0]+1.5<when[1]&&when[1]+1.<when[2]);
  for(auto& g:sensors){assert(g.peak>.1);g.clear();assert(g.cursor==0&&g.peak==0&&!g.ready);}
 }
}
