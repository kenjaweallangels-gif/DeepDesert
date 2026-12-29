#include "../Source/DeepDesert/Karst39.h"
#include <cassert>
#include <cstdio>
using namespace Karst39;
int main(){
 System h;h.build();assert(h.clear(0,0));
 std::vector<unsigned char> seen(nx*ny);
 std::vector<int> walk={System::at(int(-west/step),int(-south/step))};
 seen[walk.front()]=1;
 float low=0;
 for(unsigned i=0;i<walk.size();i++){
  int k=walk[i];
  for(int n:{k+1,k-1,k+nx,k-nx}){
   assert(n>=0&&n<nx*ny);
   if(seen[n]||!h.clear(west+n%nx*step,south+n/nx*step))continue;
   double x=west+k%nx*step,y=south+k/nx*step;
   double tx=west+n%nx*step,ty=south+n/nx*step;
   h.move(x,y,tx-x,ty-y);
   if(std::hypot(x-tx,y-ty)>.01)continue;
   seen[n]=1;walk.push_back(n);
  }
 }
 for(const auto& q:h.grid){assert(std::isfinite(q.floor)&&q.roof>=q.floor);low=std::min(low,q.floor);}
 int reached=0;
 for(auto q:passages){
  int k=System::at(int((q.u-west)/step),int((q.v-south)/step));
  if(seen[k])reached++;
  else if(h.clear(q.u,q.v))printf("check node %g %g\n",q.u,q.v);
 }
 double x=5780,y=0;
 assert(h.clear(x,y));h.move(x,y,4800,0);
 printf("reachable %.1f m2, nodes %d/%zu, deepest %.2f m, stop %.2f m, lip %.2f m\n",
   walk.size()*.0625,reached,std::size(passages),-low*.01,x*.01,h.read(x,y).pit*.01);
 assert(x<7000&&x>6200&&h.clear(x,y)&&low< -11200&&reached>=23&&walk.size()>30000);
}
