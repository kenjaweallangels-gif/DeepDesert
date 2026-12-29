#include "../Source/DeepDesert/Erg.h"
#include <cassert>
#include <cstdio>
int main(){
 Erg::Field f;f.build(InnerBasin);
 double steep=0,above=0,low=100,high=-100,err=0,steps=0,outer=0;
 int n=0;
 for(int i=0;i<Erg::Size;i++){
  assert(std::abs(Erg::grid(Erg::axis(i))-i)<1e-8);
  for(int j=0;j<Erg::Size;j++){
   double x=f.pos[i],y=f.pos[j],h=f.value(i,j);
   assert(std::isfinite(h)&&std::abs(f.read(x,y)-h)<1e-7);
   if(x>=90&&x<=330&&std::abs(y)<=21)assert(h==0);
   if(std::hypot(x,y)<500||i==0||j==0)continue;
   double u=x-f.pos[i-1],v=y-f.pos[j-1];
   double a=f.value(i-1,j),b=f.value(i,j-1),c=f.value(i-1,j-1);
   double slope=std::max(std::hypot((h-a)/u,(a-c)/v),std::hypot((h-b)/v,(b-c)/u));
   err=std::max(err,std::abs(f.read(x-.35*u,y-.8*v)-(.2*h+.45*b+.35*c)));
   if(slope>.675)above++;
   steep=std::max(steep,slope);low=std::min(low,h);high=std::max(high,h);
   if(std::max(std::abs(x),std::abs(y))<=2222)steps=std::max(steps,std::max(u,v));
   outer=std::max(outer,std::max(u,v));n++;
  }
 }
 printf("range %.1f..%.1f m, inner spacing <= %.1f m, cells %d, max slope %.2f deg, over 34deg %.5f%%, sample error %.3g m\n",low,high,steps,n,atan(steep)*57.29578,above*100/n,err);
 for(int y:{-450,-365,-325,-285,-245,-195}){
  printf("y=%d ",y);
  for(int x=-640;x<=360;x+=40)printf("%.0f ",f.read(x,y));puts("");
 }
 printf("outer pitch %.1f extent %.1f m\n",outer,Erg::axis(Erg::Size-1));
 assert(outer<=134.&&Erg::axis(Erg::Size-1)>14000);
 assert(err<1e-8&&above/n<.002&&steps<=8&&high-low>40);
}
