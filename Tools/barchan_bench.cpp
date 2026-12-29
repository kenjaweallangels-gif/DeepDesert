#include "../Source/DeepDesert/Barchan.h"
#include <cassert>
#include <cstdio>
int main(){
 using namespace Barchan;
 Erg::Field terrain;terrain.build(InnerBasin);
 Surface s;s.build(terrain);
 auto emit=[](int,int,double,double,double,bool){};
 for(int i=0;i<nx;i++)for(int j=0;j<ny;j++){
  if(i==0||j==0||i==nx-1||j==ny-1)assert(std::abs(s.z[index(i,j)]-100*terrain.read(x(i)*.01,y(j)*.01))<.0001);
 }
 double maxSlope=0;
 for(int k=0;k<count-nx-1;k++)if(k%nx!=nx-1)
  for(int a:{k+1,k+nx})
   maxSlope=std::max(maxSlope,std::hypot(s.z[k]-s.z[a],s.z[k+nx+1]-s.z[a])/pitch);
 printf("Max grid slope %.3f\n",maxSlope);
 assert(maxSlope<.668);
 for(int i=0;i<nx;i+=32)printf("%.0f %.2f  ",x(i)/100,s.read(x(i),mid)/100);
 puts("");
 s.advance(1,Wash{},emit);assert(s.ticks==0&&s.z==s.rest);
 for(int i=0;i<80;i++)s.advance(19.,Wash{},emit);
 double maxH=0,minH=0,net=0,wake=0;
 for(int i=0;i<nx;i++)for(int j=0;j<ny;j++){
  int k=index(i,j);double diff=s.z[k]-s.rest[k];
  maxH=std::max(maxH,diff);minH=std::min(minH,diff);
  if(x(i)*.01>=crest((y(j)-mid)*.01))wake+=diff*cell;
  net+=std::max(0.,diff)*cell;
 }
 printf("Wind %.3f m3 slip %.3f m3 net deposition %.3f lee %.3f m3 min %.2f max %.2f cm err %.9f m3\n",s.windVolume,s.slipVolume,net,wake,minH,maxH,s.error());
 for(int i=0;i<15;i++)s.advance(0.,Wash{launch,mid,1,0,26,0},emit);
 printf("wash %.4f m3 err %.9f m3\n",s.washVolume,s.error());
 assert(std::abs(s.error())<.00001&&net>0&&s.washVolume>0);
 auto low=[&](double X){double d=0;
  for(int j=0;j<ny;j++)for(int i=0;i<nx;i++){
   int k=index(i,j);
   if(i==0||j==0||i==nx-1||j==ny-1)assert(s.z[k]==s.rest[k]);
   if(std::abs(x(i)-X)<690&&std::abs(y(j)-mid)<900)d=std::max(d,s.rest[k]-s.z[k]);
  }
  return d;
 };
 double a=low(launch),b=low(landing);
 for(int i=0;i<15;i++)s.advance(0.,Wash{landing,mid,1,0,26,0},emit);
 assert(a>1&&low(landing)>b&&low(launch)==a&&std::abs(s.error())<1.e-6);
 printf("Launch %.2f arrival %.2f cm\n",a,low(landing));
 s.reset();assert(s.z==s.rest&&s.error()==0&&s.ticks==0&&s.washVolume==0&&s.slipVolume==0);
}
