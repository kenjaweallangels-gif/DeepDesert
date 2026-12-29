#include "../Source/DeepDesert/Cistern.h"
#include <cassert>
#include <cstdio>
#include <numeric>
using namespace Cistern;
void run(double dtTest){
 System pool;
 pool.open=true;pool.advance(.17);
 assert(pool.flying>0&&pool.sump==0);
 for(int i=0;i<42/dtTest;i++){
  pool.open=i*dtTest<19||i*dtTest>=25;
  pool.advance(dtTest);
  assert(std::abs(pool.balance())<1.e-8);
  assert(pool.feed>=0&&pool.level()+pool.maximum<lip);
  if(i*dtTest>21&&i*dtTest<24)assert(pool.air.empty()&&pool.gate==0);
 }
 printf("dt %.5f, feed %.5f sump %.5f in flight %.6f m3 mean %.2f cm peak %.2f cm err %.9f\n",dtTest,pool.feed,pool.sump,pool.flying,100*pool.level(),100*pool.maximum,pool.balance());
 assert(pool.maximum>.005&&pool.maximum<.14&&std::abs(std::accumulate(pool.height.begin(),pool.height.end(),0.))<1.e-6);
 pool.open=false;pool.advance(11);
 assert(pool.air.empty()&&std::abs(pool.flying)<1.e-8&&pool.sump>2);
 for(double wave:pool.height)assert(std::abs(wave)<.00015);
 pool.clear();assert(pool.level()==base&&pool.feed==stored&&pool.maximum==0);
}
int main(){
 run(1./30);run(1./60);run(1./25);
 System soak;soak.open=true;soak.advance(215);
 assert(soak.feed<1.e-9&&soak.air.empty()&&soak.level()+soak.maximum<lip);
 printf("Full release %.1f litres, level %.2f cm, crest %.2f cm, freeboard %.2f cm\n",soak.sump*1000,soak.level()*100,soak.maximum*100,(lip-soak.level()-soak.maximum)*100);
}
