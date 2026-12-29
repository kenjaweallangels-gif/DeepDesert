#include "../Source/DeepDesert/Sill33.h"
#include <cassert>
#include <cstdio>
#include <fstream>
using namespace Sill33;
int main(){
 std::ifstream in("Content/Window33.bin",std::ios::binary);
 int header[6];float vent;
 in.read((char*)header,24);in.read((char*)&vent,4);
 assert(in&&vent>600&&vent<1200&&header[3]==89&&header[4]==225&&header[5]==117);
 Rock rock;rock.vent=vent;rock.sdf.resize(89*225*117);
 in.seekg(28+28*header[1]+4*header[2]);in.read((char*)rock.sdf.data(),rock.sdf.size()*2);assert(in);
 Erg::Field terrain;terrain.build(InnerBasin);Barchan::Surface dune;dune.build(terrain);
 auto unshaded=dune.stress;
 rock.shelter(dune);
 double calm=-1,lastDrift=0,previousPeak=0;
 for(int j=0;j<90;++j){
  Bed bed;bed.reset();
  double a=j*.115;
  for(int n=0;n<3;++n)bed.stamp(cx+.01*j+n,cy+1.37,std::cos(a),std::sin(a),839.);
  assert(bed.prints.size()==1&&std::abs(bed.error())<1.e-9);
  auto& relief=bed.prints.front().relief;
  assert(std::abs(std::accumulate(relief.begin(),relief.end(),0.))<1.e-4);
  for(int k=0;k<Sole::row;k++){
   assert(!relief[k]&&!relief[k+Sole::row*Sole::edge]);
   assert(!relief[k*Sole::row]&&!relief[k*Sole::row+Sole::edge]);
  }
 }
 // Ring buffer, replacing overlapping footprints, and sampling every
 // boundary of each refined patch without changing the linear edge.
 {
  Bed bed;bed.reset();
  for(int n=0;n<128;++n){
   double px=cx-959+(n%32)*61.,py=cy-359+(n/32)*230.;
   bed.stamp(px,py,std::cos(n*.081),std::sin(n*.081),1210.);
  }
  assert(bed.prints.size()==32&&bed.boots==128&&std::abs(bed.error())<1.e-9);
  for(auto& q:bed.prints){
   for(auto& r:bed.prints)if(&q!=&r)
    assert(std::abs(q.a-r.a)>=Sole::span||std::abs(q.b-r.b)>=Sole::span);
   for(int j=0;j<=Sole::edge;j++)for(int i=0;i<=Sole::edge;i++){
    auto h=[&](int u,int v){
     assert(q.a+u>=0&&q.a+u<nx&&q.b+v>=0&&q.b+v<ny);
     return bed.pile.at(at(q.a+u,q.b+v))+bed.detail.at(at(q.a+u,q.b+v));
    };
    double coarse=Sole::sample(i,j,h);
    double actual=bed.read(x(q.a)+i*(dx/Sole::sub),y(q.b)+j*(dx/Sole::sub));
    assert(std::abs(coarse-actual)<1.e-8);
   }
  }
  bed.reset();assert(bed.prints.empty()&&bed.topology);
  puts("128 steps, 32 refined contacts, 103968 height samples matched");
 }
 // The same footprints under still air and a 19 m/s wind.
 // The transported amount remains in the fine grid.
 for(int i=0;i<2;++i){
  Bed bed;bed.reset();
  for(double px=cx-900;px<cx+900;px+=75)bed.stamp(px,cy-99,1.,0.,820.);
  double start=*std::min_element(bed.pile.begin(),bed.pile.end());
  for(int j=0;j<90;j++)bed.tick(.2,i?19.:0.,dune,rock);
  double end=*std::min_element(bed.pile.begin(),bed.pile.end());
  printf("wind %d print min %.4f -> %.4f cm fill %.4f litres residual %.10f\n",i,start,end,bed.filled*1000,bed.error());
  assert(std::abs(bed.error())<1.e-9);
  assert(i?bed.prints.front().wear<.1:bed.prints.front().wear==1.);
  if(i)assert(bed.filled>1.e-4&&end>start);
  else assert(start==end&&bed.filled==0);
 }

 for(int hz:{20,30,60,120}){
  Bed bed;bed.reset();
  for(double px=cx-930;px<cx+930;px+=76){
   assert(rock.aisle(px,cy-100,dune.read(px,cy-100))>57);
   bed.stamp(px,cy-100+(bed.boots%2?10:-10),1.,0.,820.);
  }
  assert(bed.boots>20&&bed.depth>1.8&&bed.rim>0&&std::abs(bed.error())<1.e-9);
  for(double px=cx-1000;px<=cx+1000;px+=.5)assert(bed.read(px,cy-400)==0&&bed.read(px,cy+400)==0);
  bed.open=true;double peak=0;
  for(int k=0;k<25*hz;k++){
   if(k==hz*4)bed.open=false;
   if(k==hz*6)bed.open=true;
   bed.tick(1./hz,hz==20?0:19.2,dune,rock);
   peak=std::max(peak,bed.air);
   if(k==hz*6-1)assert(bed.air==0);
   assert(std::abs(bed.error())<1e-8);
  }
  double mean=bed.drift/bed.landed;
  printf("%d Hz landed %.7f air %.5f height %.4f drift %.4f error %.10f rim %.4f L slope flux %.5f\n",hz,bed.landed,peak,bed.peak,mean,bed.error(),bed.rim*1000,bed.slip);
  assert(!bed.open&&bed.stream.empty()&&bed.peak>30&&peak>.1&&bed.slip>0&&std::abs(bed.landed-Bed::capacity)<1e-8);
  if(hz==20)calm=mean;
  else {
   assert(mean>calm+80);
   if(hz==30){lastDrift=mean;previousPeak=bed.peak;}
   assert(lastDrift==mean&&previousPeak==bed.peak);
  }
  bed.reset();assert(bed.error()==0&&!bed.boots&&bed.peak==0);
 }
 int sheltered=0;
 for(size_t i=0;i<unshaded.size();i++)if(unshaded[i]>0.4&&dune.stress[i]<unshaded[i]*.1)++sheltered;
 printf("covered cells %d\n",sheltered);assert(sheltered>600);
}
