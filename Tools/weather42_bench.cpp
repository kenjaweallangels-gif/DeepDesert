#include "../Source/DeepDesert/Weathering42.h"
#include <cassert>
#include <cstdio>
int main(){
 double drift=0.,back=0.,highest=0.,slope=0.,relief=0.,offset=0.;
 int n=0;
 for(int y=0;y<240;y++)for(int x=0;x<360;x++){
  double s=x*.025-5.3,t=y*.025-4.1;
  double a=Weathering42::wind(s,t,0.);
  double b=Weathering42::wind(s,t,1.);
  double c=Weathering42::wind(s+.025,t,0.);
  double d=Weathering42::bench(s*22.,t*27.,y*.45,3.8);
  assert(std::isfinite(a)&&std::isfinite(b)&&std::isfinite(c)&&std::isfinite(d));
  assert(Weathering42::bench(s,t,-56.,3.8)==0.);
  drift+=a*a;back+=b*b;offset+=a;
  highest=std::max(highest,std::abs(a));
  slope=std::max(slope,std::abs(c-a)/.025);
  relief=std::max(relief,std::abs(d));n++;
 }
 printf("RMS windward %.3f mm, lee %.3f mm, mean %.3f mm, peak %.3f mm, max isolated slope %.3f, bed %.2f m\n",
     sqrt(drift/n)*1000,sqrt(back/n)*1000,offset*1000/n,highest*1000,slope,relief);
 assert(back<drift*.12&&highest<.020&&std::abs(offset/n)<.001);
 assert(slope<.66&&relief<14.&&relief>2.);
}
