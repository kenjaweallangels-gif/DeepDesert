#include "../Source/DeepDesert/Sight38.h"
#include <cassert>
#include <cstdio>
int main(){
 Sight38::Arch h;
 h.clear();
 for(int x=5900;x<=6300;x+=10)for(int y=-1400;y<=1400;y+=10)
  for(int z=0;z<=1200;z+=20)if(z>=800||std::abs(y)>400)h.mark(x,y,z);
 assert(h.fraction(8200,0,320,-2700,0,0)==1.);
 assert(h.fraction(8200,0,320,-2700,0,1180)<.8);
 assert(h.fraction(8200,0,320,-2700,900,0)<.8);
 assert(h.fraction(8200,0,320,-2700,-900,0)<.8);
 assert(h.fraction(8200,0,1450,-2700,0,0)==1.);
 assert(h.fraction(12700,0,320,-2700,0,0)==1.);
 for(int i=-1600;i<=1600;i+=4){
  double d=h.fraction(8200,i,360,-2700,0,0);
  assert(d>=0&&d<=1.);
  if(std::abs(i)>450&&std::abs(i)<1390)assert(d<.71);
 }
 h.clear();assert(h.fraction(8200,0,320,-2700,-900,0)==1.);
 printf("arch opening, two piers, overhang, reset and 801 horizontal traverses verified\n");
}
