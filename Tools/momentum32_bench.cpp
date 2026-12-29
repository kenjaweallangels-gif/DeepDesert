#include "../Source/DeepDesert/RigDynamics.h"
#include <cassert>
#include <cstdio>
using namespace HeavyLift;

// Sum the momenta of the two bodies. Rope tensions are internal forces,
// so they must cancel without subtracting them in this independent check.
static void test_lift(double displacement,bool squall) {
 Crane rig;
 rig.distance=displacement;
 rig.gustFront=squall;
 constexpr double dt=Crane::fixed;
 double vertical=0.,aloft=0.,residual=0.,peak=0.,elapsed=0.;
 bool carried=false;
 for(int k=0;k<42*240;k++) {
  Vec air=rig.airspeed,load=rig.speed,wind=rig.crosswind(rig.clock);
  auto drag=[](Vec u,double area){return u*(.5*Crane::rho*area*u.norm());};
  Vec resistance=drag(wind-air,412.)+drag(wind-load,466.);
  bool wasAttached=rig.attached;
  rig.step();
  const double weight=(rig.mass+rig.emptyMass)*rig.gravity;
  Vec flux=((rig.airspeed-air)*rig.emptyMass+(rig.speed-load)*rig.mass)*(1./dt);
  Vec external=rig.thrust+resistance+rig.up*(rig.normal-weight);
  Vec diff=flux-external;
  assert(rig.tension>=0 && rig.normal>=0 && rig.smallest>=0);
  assert(rig.tension+1.e-6>=rig.largest && rig.thrust.norm()<=9.8e6+.01);
  if(wasAttached && !rig.attached){
   assert(rig.landed && rig.normal>rig.mass*rig.gravity*.94 && rig.released);
   assert(rig.tension<rig.mass*rig.gravity*.025 && rig.speed.norm()<.08);
  }
  if(rig.normal==0){
   carried=true;
   assert(rig.attached && rig.airborne && !rig.released);
   aloft=std::max(aloft,diff.norm());
   elapsed+=dt;
  }
  vertical=std::max(vertical,std::abs(diff.z));
  residual+=dt*diff.z;
  peak=std::max(peak,rig.tension);
 }
 printf("range=%4.0fm gust=%d air=%.3fs top=%.4fMN Fz=%.3gN Fxyz=%.3gN Jz=%.3gNs\n",
   displacement,int(squall),elapsed,peak/1e6,vertical,aloft,residual);
 assert(carried && rig.landed && rig.released && rig.touchSpeed>0);
 assert(vertical<1.e-4 && aloft<1.e-4 && std::abs(residual)<1.e-5);
 assert(std::abs(rig.seatX-displacement)<1.6 && std::abs(rig.seatY)<1.3);
}
int main() {
 for(auto s:{false,true})for(double d:{0.,24.,56.,82.})test_lift(d,s);
}
