#include "../Source/DeepDesert/Barchan.h"
#include <cassert>
#include <cstdio>
int main(){
 using namespace Barchan;
 Erg::Field terrain;terrain.build(InnerBasin);
 Surface s;s.build(terrain);
 auto emit=[](int,int,double,double,double,bool){};
 int touches=0,checks=0,stationary=0;
 for(int t=0;t<45;t++){
  auto old=s.z;
  Wash ship{west+32*100*(1+t%7),south+32*100*(1+t%4),1,0,24,0};
  s.advance(t<34?0:20,ship,emit);
  for(int n=0;n<40;n++){
   int u=tile*(n%8),v=tile*(n/8);
   bool changed=false;
   for(int j=std::max(0,v-1);j<=std::min(ny-1,v+tile+1);j++)
    for(int i=std::max(0,u-1);i<=std::min(nx-1,u+tile+1);i++){
     int k=index(i,j);++checks;
     if(s.z[k]!=old[k]){changed=true;assert(s.dirty[n]);}
    }
   touches+=changed;stationary+=!s.dirty[n];
  }
 }
 assert(touches>150&&stationary>400&&std::abs(s.error())<1.e-7);
 printf("%d neighborhood samples, %d changed, %d inactive patches, volume balance %.9f m3\n",checks,touches,stationary,s.error());
}
