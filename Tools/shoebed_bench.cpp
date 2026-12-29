#include "../Source/DeepDesert/ShoeBed.h"
#include "../Source/DeepDesert/Oleo.h"
#include <cstdio>
#include <cassert>
int main(){
 using namespace ShoeBed;
 Bed pad;
 for(int k=0;k<200;k++)for(int i=0;i<4;i++)pad.press(100*Oleo::forward(i),100*Oleo::lateral(i),1,0,Oleo::load,.033);
 double d=pad.depth;
 assert(d>3.5&&d<5&&pad.read(0,0)==0&&pad.packed>.02&&pad.berm>.01);
 for(int i=0;i<4;i++){
  double x=100*Oleo::forward(i),y=100*Oleo::lateral(i);
  pad.press(x,y,1,0,Oleo::load,.033);
  assert(pad.read(x,y)<-3&&pad.read(x,y+27)>0.);
 }
 assert(pad.depth==d&&std::abs(pad.error())<1.e-7);
 pad.press(0,40,.8,.6,790,.03,true);
 assert(pad.boots==1&&pad.read(0,40)<-.8);
 for(int i=0;i<n;++i)assert(pad.z[(n-1)*n+i]==0&&pad.z[i]==0&&pad.z[i*n]==0&&pad.z[i*n+n-1]==0);
 printf("depth %.3f cm packed %.3f L berm %.3f L, balance %.9f m3\n",d,1000*pad.packed,1000*pad.berm,pad.error());
 pad.reset();assert(pad.boots==0&&pad.depth==0&&pad.error()==0);
}
