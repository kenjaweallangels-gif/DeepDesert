#include "../Source/DeepDesert/Shoulder.h"
#include "../Source/DeepDesert/Brink.h"
#include <cassert>
#include <cstdio>
int main(){
 // The silhouette should keep its tangent and curvature across rows,
 // even when one of the source rows is a sharp local maximum.
 constexpr double eps=0.0001;
 auto patch=[](double t){
  return t<0 ? Shoulder::cubic(1.,3.,5.,4.,1.+t) : Shoulder::cubic(3.,5.,4.,0.,t);
 };
 double l=(patch(0)-patch(-eps))/eps,r=(patch(eps)-patch(0))/eps;
 double ll=(patch(0)-2*patch(-eps)+patch(-2*eps))/(eps*eps);
 double rr=(patch(2*eps)-2*patch(eps)+patch(0))/(eps*eps);
 assert(std::abs(l-r)<.001 && std::abs(ll-rr)<.001 && l>0.);
 Erg::Field world;world.build(InnerBasin);
 int checked=0;
 constexpr int u=(Shoulder::right-Shoulder::left)*Shoulder::sub;
 constexpr int v=(Shoulder::top-Shoulder::bottom)*Shoulder::sub;
 for(int i=0;i<=u;i++)for(int j=0;j<=v;j++){
  double x=Shoulder::coord(Shoulder::left,i),y=Shoulder::coord(Shoulder::bottom,j);
  double z=Shoulder::sample(world,x,y);
  assert(std::isfinite(z));
  if(i==0||j==0||i==u||j==v||(x>=-460&&x<=-440&&y>=-318&&y<=-306)){
   assert(std::abs(z-world.read(x,y))<1e-8);++checked;
  }
 }
 printf("collar: %d samples unchanged on the perimeter and in the active patch\n",checked);
 Brink::Surface bed;
 bed.build([&](double x,double y){return 100*Shoulder::sample(world,x*.01,y*.01);});
 auto foe=[&](int i,int j){return bed.rest[Brink::index(i,j)]-bed.h[Brink::index(i,j)];};
 bed.step(.18);assert(bed.h==bed.rest);
 for(int i=1;i<=11;i++)bed.boot(Brink::cx-730+i*73,Brink::cy+(i%2?-10:10),1,0,146);
 double before=bed.fallen;
 printf("steps %d void %.4f L gravity %.4f L\n",bed.steps,bed.volume,before);
 for(int i=0;i<=85;i++){
  if(i%17==0)printf("t %.1f advected %.3f L fall %.4f L delta %.10f L change %.3f %.3f %.3f %.3f cm\n",i*.2,bed.advected,bed.fallen-before,bed.error(),foe(370,236),foe(400,240),foe(400,270),foe(418,240));
  if(i<85)bed.step(.68+.11*sin(i*.36));
 }
 assert(std::abs(bed.error())<1.e-6&&bed.fallen>before&&bed.advected>5);
 for(int i=0;i<Brink::nx;i++)assert(foe(i,0)==0&&foe(i,Brink::ny-1)==0);
 for(int j=0;j<Brink::ny;j++)assert(foe(0,j)==0&&foe(Brink::nx-1,j)==0);
 auto h=bed.h;bed.step(.16);assert(bed.h==h);bed.reset();assert(bed.h==bed.rest&&bed.steps==0&&bed.error()==0);
}
