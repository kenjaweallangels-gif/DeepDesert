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
 Body a,b;a.mass=3;b.mass=7;a.u={-113,0,0};b.u={20,0,0};
 double momentum=a.u.x*a.mass+b.u.x*b.mass;
 contact(a,&b,{1,0,0},{},{},.21,.56);
 assert(std::abs(a.u.x*a.mass+b.u.x*b.mass-momentum)<1.e-8);
 assert(std::abs(a.u.x-b.u.x-133*.21)<1.e-8);
 std::vector<Body> reference;
 for(int hz:{30,60,120}){
  f.reset();shelf.reset();
  f.tick(1,shelf,dune);assert(f.launched==0&&f.compact==0);
  f.release();int strikes=0;double worst=0,dist=1000;
  for(int j=1;j<=hz*26;j++){
   f.tick(1./hz,shelf,dune);strikes+=f.events.size();
   if(j%hz==0){
    assert(std::abs(shelf.soil.error())<1.e-8);
    if(hz==30)printf("t=%d free=%d rest=%d landed=%d pair=%d rock=%d cut=%.3f packed=%.5f roll=%.2f run=%.1f\n",j/hz,f.launched,f.resting,f.landed,f.clacks,f.contacts,f.peak,f.compact,f.turn,f.run);
   }
   for(auto& q:f.bodies)if(q.free){
    assert(std::isfinite(q.p.x+q.p.y+q.p.z)&&std::abs(q.rot.v.sq()+q.rot.w*q.rot.w-1.)<1e-8);
    worst=std::max(worst,q.u.length());
    if(j==26*hz){
     if(!q.sleep&&hz==30)printf("active at %.1f %.1f %.1f speed %.3f spin %.3f quiet %d\n",q.p.x,q.p.y,q.p.z,q.u.length(),q.omega.length(),q.quiet);
     if(hz==30)printf("rest %.2f %.2f %.2f initial %.2f %.2f %.2f group %.3f radius %.2f\n",q.p.x,q.p.y,q.p.z,q.rest.x,q.rest.y,q.rest.z,q.delay,q.radius);
     for(auto arm:q.arm){
      Vec v=q.p+arm;double x=Shelf34::mx+v.x,y=Shelf34::my+v.y;
      dist=std::min(dist,v.z+Sill33::cz-dune.read(x,y)-shelf.read(x,y));
     }
    }
   }
  }
  printf("%d Hz launched %d rest %d landed %d hits %d peak speed %.2f final bed gap %.4f volume error %.10f\n",hz,f.launched,f.resting,f.landed,strikes,worst,dist,shelf.soil.error());
  assert(f.launched==77&&f.resting>=70&&f.landed>=55&&f.clacks>12&&f.compact>0&&f.run>85&&f.turn>4&&worst<1120&&dist>-.96);
  if(reference.empty())reference=f.bodies;
  else for(int i=0;i<77;i++)assert((reference[i].p-f.bodies[i].p).sq()<1.e-10);
 }
}
