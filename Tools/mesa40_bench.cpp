#include "../Source/DeepDesert/Mesa40.h"
#include <cassert>
#include <cstdio>
int main(){
 Mesa40::Range a;
 int over=0;
 double err=0,maxFloor=-1000;
 for(const auto& block:a.blocks){
  double high=-200.;
  for(int j=0;j<=Mesa40::N;j++)for(int i=0;i<=Mesa40::N;i++){
   double x=block.worldX(i),y=block.worldY(j),z=block.value(i,j),step=block.m.step;
   assert(std::isfinite(z)&&std::abs(block.read(x,y)-z)<1.e-7);
   if(i==0||j==0||i==Mesa40::N||j==Mesa40::N)assert(z==Mesa40::buried);
   high=std::max(high,z);
   if(!i||!j)continue;
   double sampled=a.read(x-.32*step,y-.71*step);
   double expected=.29*z+.32*block.value(i-1,j-1)+.39*block.value(i,j-1);
   if(sampled>-90.||expected>-90.)err=std::max(err,std::abs(sampled-expected));
   if((i%24==0)&&(j%24==0)){
    double h=a.envelope(x,y,.4),s=a.read(x,y);
    assert(h>=s-1.e-7);
    if(h>s+9.)over++;
   }
  }
  assert(high>block.m.top*.8&&high<500.);
  maxFloor=std::max(high,maxFloor);
  printf("site %.0f, %.0f peak %.2f m\n",block.m.x,block.m.y,high);
 }
 assert(a.read(2045.5,500)==Mesa40::buried);
 printf("max %.2f, raised wing envelopes %d, max interpolation error %.9f m\n",maxFloor,over,err);
 fflush(stdout);assert(over>15&&err<1.e-6);
}
