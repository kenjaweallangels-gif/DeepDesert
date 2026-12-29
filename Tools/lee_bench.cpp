#include "../Source/DeepDesert/WindBed.h"
#include <cassert>
#include <cstdio>
int main(){
 using namespace Leeward;
 for(int sign:{1,-1}){
  Field f;
  constexpr int stride=H+37;
  std::vector<float> z(stride*W);
  f.stone(252,120,12,35);
  for(int x=160;x<=164;x++)for(int y=65;y<=68;y++){
   z[x*stride+y]=-2.75;f.packed[at(x,y)]=1;
  }
  auto step=[&](float v){f.step(z.data(),stride,v,.125f,[](int,int,int,int,float){});};
  step(2);assert(f.moved==0);
  for(int j=0;j<110;j++)step(sign*16);
  double lee=0,total=0;
  for(int x=0;x<W;x++)for(int y=0;y<stride;y++){
   if(y>=H)assert(z[x*stride+y]==0);
   if(y<H&&f.obstacle[at(x,y)]>1)assert(z[x*stride+y]==0);
   if((x-252)*sign>11&&(x-252)*sign<34&&std::abs(y-120)<14)lee+=z[x*stride+y];
   total+=z[x*stride+y];
  }
  printf("sign %d wake L %.4f imprint cm %.4f error L %.7f\n",sign,lee*litres,z[162*stride+67],f.error);
  assert(lee>0&&z[162*stride+67]>-1.6&&std::abs((total+55)*litres)<.003);
  f.reset();assert(f.error==0&&f.moved==0);
 }
}
