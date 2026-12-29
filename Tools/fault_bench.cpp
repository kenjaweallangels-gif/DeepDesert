#include "../Source/DeepDesert/Fault31.h"
#include <cassert>
#include <cstdio>
using namespace Fault;
int main(){
 Layer s;
 s.setup([](double x,double y){return .27*std::sin(.17*x+.44*y);});
 for(int n=0;n<1060;n++){
  double t=n/30.;
  s.tick(1./30,t,170.);
  if(n%90==0||n==1059){
   double low=1e6,high=0;
   for(int k=0;k<count;k++){
    assert(std::isfinite(s.loose[k]));
    low=std::min(low,s.loose[k]);high=std::max(high,s.loose[k]);
   }
   printf("t=%.1f rate=%.3f velocity=%.2f total=%.2f sink=%.4f mobile %.3f..%.3f net=%.9f\n",t,s.rate,s.activity,s.transport,s.lost,low,high,s.error());
   assert(low>=0&&std::abs(s.error())<1.e-6&&s.peak<=10.01);
   for(int i=0;i<nx;i++)assert(s.value(i)==0&&s.value(i+nx*(ny-1))==0);
   for(int i=0;i<ny;i++)assert(s.value(i*nx)==0&&s.value(i*nx+nx-1)==0);
   if(t<1)assert(s.lost==0&&s.transport<1.e-8);
  }
  if(n==250)assert(s.read(170+axis(track(t)),track(t))>6.);
 }
 assert(s.lost>500&&s.transport>s.lost&&s.peak>=4.);
 s.clear();assert(s.read(170,0)==0&&s.transport==0);
}
