#include "../Source/DeepDesert/Spall35.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace Spall35;
int main(){
 std::ifstream in("Content/Shelf34.bin",std::ios::binary);unsigned h[5];in.read((char*)h,20);
 assert(in&&h[0]==0x34464853);
 in.seekg(20+32*h[1]+4*h[2]);
 Shelf34::Apron shelf;shelf.site.resize(Sill33::nx*Sill33::ny);in.read((char*)shelf.site.data(),16*shelf.site.size());assert(in);
 Erg::Field t;t.build(InnerBasin);Barchan::Surface dune;dune.build(t);shelf.init(dune);
 std::ifstream raw("Content/Spall35.bin",std::ios::binary);
 std::vector<unsigned char> data((std::istreambuf_iterator<char>(raw)),{});
 Field f;assert(f.load(data.data(),data.size(),[](Body b,const unsigned char*,int nv,int ni){return nv>0&&ni>0&&b.mass>0;}));
 assert(f.bodies.size()==77);
 using namespace Shelf34;
 f.release();
 for(int j=0;j<18*30;j++)f.tick(1./30,shelf,dune);
 assert(f.resting==77);
 auto plain=shelf;
 auto start=shelf.soil.pile;
 auto spray=[](int,int,double){};
 auto& w=shelf.wind;
 double time=0;
 for(int k=0;k<124;k++){
  time+=.2;
  double speed=std::min(1.,time*.68)*(18.5+2.42*std::sin(time*1.17)+1.62*std::sin(time*2.7+.35));
  shelf.shadows(dune,f.bodies);
  shelf.advance(dune,speed,spray);plain.advance(dune,speed,spray);
  for(int j=0;j<6;j++)f.tick(1./30,shelf,dune);
  assert(std::abs(shelf.soil.error())<1.e-8);
  assert(w.under==0);
  if(k%30==3)printf("t %.1f rest %d roof %d lee %d leeward %.6f shoulders %.6f block %d\n",time,f.resting,w.solid,w.wake,w.tail,w.shoulder,w.stops);
 }
 double rise=0,cut=0,extra=0,change=0,maxSlope=0;int a=0,b=0,c=0,from=0,to=0;
 for(int i=1;i<nx-1;i++)for(int j=1;j<ny-1;j++){
  int k=at(i,j);
  double z=shelf.soil.pile[k],delta=z-plain.soil.pile[k];
  assert(std::isfinite(z)&&z>=-8.00001);
  if(w.flow[k].shade>.18&&delta>rise){rise=delta;a=k;}
  if(w.flow[k].flank>.2&&-delta>cut){cut=-delta;b=k;}
  if(w.flow[k].shade>.18&&delta>0)extra+=delta*cell;
  if(w.flow[k].shade>.18&&z-start[k]>change){change=z-start[k];c=k;}
  for(int n:{k+1,k+nx})if(!w.hard(k)&&!w.hard(n)&&shelf.base[k]+z>cz+shelf.site[k].top&&shelf.base[n]+shelf.soil.pile[n]>cz+shelf.site[n].top)
  {
   double diff=std::abs((shelf.base[k]+z)-(shelf.base[n]+shelf.soil.pile[n]))/dx;
   if(diff>maxSlope){maxSlope=diff;from=k;to=n;}
  }
 }
 for(int k:{from,to})printf("steepest (%.2f %.2f) rock %.2f start %.3f surface %.3f, depth %.3f\n",x(k%nx)-cx,y(k/nx)-cy,shelf.site[k].top,shelf.base[k]+start[k]-cz,shelf.base[k]+shelf.soil.pile[k]-cz,shelf.soil.pile[k]);
 printf("additional rise %.4f at (%.1f,%.1f), cut %.4f at (%.1f,%.1f), extra %.4f L, visible slope %.3f\n",rise,x(a%nx)-cx,y(a/nx)-cy,cut,x(b%nx)-cx,y(b/nx)-cy,extra*1000,maxSlope);
 printf("highest lee deposit vs start %.4f at (%.1f,%.1f), stopped %d, hops %d, beneath %d\n",change,x(c%nx)-cx,y(c/nx)-cy,w.stops,w.hops,w.under);
 assert(w.solid>150&&w.wake>150&&w.stops>150&&w.hops>1000&&w.drag>0&&w.tail>0&&w.shoulder>0);
 assert(rise>.5&&cut>.25&&extra>.0002&&change>.35);
 shelf.reset();assert(!w.solid&&!w.wake&&!w.hops&&shelf.soil.error()==0);
}
