#include "../Source/DeepDesert/Highlands.h"
#include <cassert>
#include <cstdio>
int main(){
 Highlands::Field field;field.build();
 double peak=-100;
 for(int y=0;y<=Highlands::N;y++)for(int x=0;x<=Highlands::N;x++){
  double u=x*Highlands::step-Highlands::edge,v=y*Highlands::step-Highlands::edge;
  double h=field.z[field.id(x,y)];
  assert(std::isfinite(h)&&std::abs(field.read(u,v)-h)<.00001);
  if(hypot(u,v)<=914||hypot(u,v)>=1876)assert(h==-56);
  peak=std::max(peak,h);
  if(x==Highlands::N||y==Highlands::N)continue;
  double q=field.z[field.id(x+1,y+1)];
  assert(std::abs(field.read(u+2,v+2)-.5*(h+q))<.00001);
  double b=field.z[field.id(x+1,y)],c=field.z[field.id(x,y+1)];
  assert(std::abs(field.read(u+3,v+1)-(.25*h+.50*b+.25*q))<.00001);
  assert(std::abs(field.read(u+1,v+3)-(.25*h+.50*c+.25*q))<.00001);
 }
 printf("Highland peak %.1f m, %d vertex checks passed\n",peak,int(field.z.size()));
 assert(peak>110&&peak<300);
}
