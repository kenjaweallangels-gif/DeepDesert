#include "../Source/DeepDesert/Separator.h"
#include <cassert>
#include <cstdio>
using DuneDrive::Separator;
int main(){
 for(int hz:{15,30,60,120,143}){
  Separator s;
  double cut=0,first=-1;
  int tick=0;
  for(int n=0;n<12*hz;n++){
   if(n<3*hz){double v=13./hz;s.feed(v);cut+=v;}
   s.advance(1./hz,n>=hz&&n<3*hz,[&](double v){
    if(v>0&&first<0)first=tick/30.;
    ++tick;
    s.impact(v);
   });
   assert(std::abs(s.total()-cut)<1.e-7);
  }
  assert(first==6.&&s.onbelt==0&&s.air==0&&s.load(.5)==0);
  assert(std::abs(s.product-39*.08)<1.e-7);
  printf("%d Hz first %.1f s retained %.3f landed %.3f\n",hz,first,s.product,s.landed);
 }
}
