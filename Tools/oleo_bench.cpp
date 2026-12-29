#include "../Source/DeepDesert/Oleo.h"
#include <cassert>
#include <cstdio>
int main(){
 using namespace Oleo;
 auto run=[](const std::array<double,4>& z,double dt,double impact){
  Body body;
  body.h=droop;body.v=-impact;
  double low=body.h;
  for(double t=0;t<3;t+=dt){
   body.step(dt,z);
   low=std::min(low,body.h);
   for(double f:body.reaction)assert(f>=0&&f<=6*load);
  }
  printf("%.1f Hz, %.2f m/s: dip %.2f cm peak %.0f N, damping %.2f kJ, h %.4f, trim %.4f list %.4f\n",1/dt,impact,low*100,body.peak,body.loss*.001,body.h,body.trim,body.list);
  assert(body.grounded==4&&std::abs(body.v)<.0001);
  double sum=0;for(double f:body.reaction)sum+=f;
  assert(std::abs(sum-mass*gravity)<.1);
  return body;
 };
 std::array<double,4> level{},bank{-.04,.08,-.09,.03};
 auto a=run(level,1./60,.85),b=run(level,1./30,.85);
 auto c=run(bank,1./25,2.1),d=run(bank,1./120,2.1);
 assert(std::abs(a.h)<1.e-6&&std::abs(a.peak-b.peak)<1.e-4);
 assert(std::abs(a.loss-.5*mass*(.85*.85+gravity*droop))<180.);
 assert(c.trim>0&&c.list<0&&std::abs(c.trim-d.trim)<1.e-6);
 assert(!a.command(2,0,0)&&a.command(20,0,2)&&a.command(12,16,0));
 assert(!a.command(13,16,-3)&&!a.command(6,23,1));
 a.reset();assert(!a.grounded&&a.peak==0);
}
