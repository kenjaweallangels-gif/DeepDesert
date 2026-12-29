#include "../Source/DeepDesert/Ravine.h"
#include <cassert>
#include <cstdio>
int main(){
 Ravine::Field r;r.build();
 Erg::Field terrain;terrain.build(InnerBasin);
 double pad=terrain.read(-672,562),floor=-100,wing=-100,peak=-100;
 for(int y=0;y<=Ravine::ny;y++)for(int x=0;x<=Ravine::nx;x++){
  double a=Ravine::west+x*.8,b=Ravine::south+y*.8,z=r.z[r.id(x,y)];
  assert(std::isfinite(z));
  if(!x||!y||x==Ravine::nx||y==Ravine::ny)assert(z<-43);
  else assert(std::abs(r.read(a,b)-z)<.00001);
  peak=std::max(peak,z);
 }
 for(double y=-326;y<=562;y+=.25){
  floor=std::max(floor,terrain.read(-672,y));
  for(double x=-684;x<=-660;x+=.5)wing=std::max(wing,r.read(x,y));
 }
 for(int i=-3;i<=3;i++)for(int j=-3;j<=3;j++)assert(std::abs(terrain.read(-672+i,562+j)-pad)<.01);
 printf("Launch %.2f arrival %.2f highest dune %.2f, rock %.2f, peak %.2f m\n",terrain.read(-672,-326),pad,floor,wing,peak);
 assert(wing<-43&&peak>110&&peak<176);
}
