#include "../Source/DeepDesert/Crawler.h"
#include <cassert>
#include <cstdio>
int main(){
 using namespace DuneDrive;
 for(int freq:{15,30,60,120}){
  Drive rig;
  double x=0;
  for(int k=0;k<freq*3;k++)x+=rig.advance(1./freq,true,false);
  assert(rig.speed==0&&x>1.1&&x<1.6&&rig.slipDistance<0);
  for(int k=0;k<freq*5;k++)rig.advance(1./freq,false,false);
  assert(rig.speed>2.09&&rig.slipDistance>0);
  printf("%d Hz stop %.4f m, start %.4f m/s, %.3f kPa sink %.3f m\n",freq,x,rig.speed,rig.pressure()/1000,rig.sink(rig.pressure()));
  assert(rig.advance(.08,false,true)==0&&rig.speed==0);
 }
 double air=jet(0,1,0);
 assert(flux(air,1,0)>flux(air,1,1)&&flux(jet(15,1,0),0,0)==0&&flux(jet(0,0,0),0,0)==0);
}
