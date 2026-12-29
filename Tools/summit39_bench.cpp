#include "../Source/DeepDesert/Summit39.h"
#include <cstdio>
#include <cassert>
int main(){
 Erg::Field f;f.build(InnerBasin);Summit39::Summit m(f);
 double error=0,grade=0;
 int n=0;
 auto verify=[&](const auto& fine,const auto& base){
  for(int j=0;j<fine.ny;j++)for(int i=0;i<fine.nx;i++){
   double x=fine.west+i*fine.spacing,y=fine.south+j*fine.spacing,z=fine.value(i,j);
   assert(std::isfinite(z)&&std::abs(fine.read(x,y)-z)<1.e-7);
   if(i==0||j==0||i==fine.nx-1||j==fine.ny-1)error=std::max(error,std::abs(base.read(x,y)-z));
   if(!i||!j)continue;
   double b=fine.value(i-1,j),c=fine.value(i,j-1),d=fine.value(i-1,j-1);
   grade=std::max(grade,std::max(hypot(z-b,b-d),hypot(z-c,c-d))/fine.spacing);
   n++;
  }
 };
 verify(m.apron,f);verify(m.ridge,m.apron);
 printf("%d cells, seam %.9f m, maximum gradient %.5f, pilot elevation %.2f m\n",n,error,grade,m.read(2045.5,500.));
 fflush(stdout);
 assert(error<.00001&&grade<.66);
}
