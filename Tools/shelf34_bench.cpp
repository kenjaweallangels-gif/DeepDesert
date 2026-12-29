#include "../Source/DeepDesert/Shelf34.h"
#include <cassert>
#include <cstdio>
#include <fstream>
using namespace Shelf34;
int main(int argc,char** argv){
 static_assert(sizeof(Cell)==16);
 std::ifstream in(argc>1?argv[1]:"Content/Shelf34.bin",std::ios::binary);
 unsigned h[5];in.read((char*)h,20);
 assert(in&&h[0]==0x34464853&&h[3]==nx&&h[4]==ny&&h[2]%3==0);
 in.seekg(20+32*h[1]+4*h[2]);
 Apron hill;hill.site.resize(nx*ny);in.read((char*)hill.site.data(),16*nx*ny);assert(in);
 Erg::Field t;t.build(InnerBasin);Barchan::Surface dune;dune.build(t);
 hill.init(dune);
 for(int u=-910;u<=430;u++)assert(!hill.blocked(mx+u,my));
 assert(hill.blocked(mx-383,my-219));
 double last=-1;
 for(int hz:{30,60,120}){
  hill.reset();double debt=0;int arcs=0;
  auto spray=[&](int k,int to,double q){assert(k>=0&&to>=0&&to<nx*ny&&q>0);arcs++;};
  hill.advance(dune,6.7,spray);assert(!arcs&&hill.flux==0&&hill.soil.error()==0);
  for(int n=0;n<22*hz;++n){
   debt+=1./hz;
   if(debt+.0000001>=.2){
    debt-=.2;hill.advance(dune,18.5,spray);
    assert(std::abs(hill.soil.error())<1.e-8);
   }
  }
  printf("%d Hz ticks %d flux %.7f erosion %.4f deposition %.4f uncovered %d covered %d spray %d residual %.10f\n",hz,hill.ticks,hill.flux,hill.eroded,hill.raised,hill.uncovered,hill.covered,arcs,hill.soil.error());
  assert(hill.ticks==110&&arcs>100&&hill.uncovered>10&&hill.eroded>1&&hill.raised>1);
  assert(last<0||hill.flux==last);last=hill.flux;
  for(int i=0;i<nx;i++)for(int j:{0,ny-1})assert(!hill.soil.pile[at(i,j)]&&!hill.soil.detail[at(i,j)]);
  for(int j=0;j<ny;j++)for(int i:{0,nx-1})assert(!hill.soil.pile[at(i,j)]&&!hill.soil.detail[at(i,j)]);
  if(hz==30){
   auto surface=[&](int k){return hill.base[k]+hill.soil.pile[k];};
   double worst=0,net=0;
   for(int j=1;j<ny-1;++j)for(int i=1;i<nx-1;++i){
    int k=at(i,j);
    net+=std::max(0.,hill.soil.pile[k])*cell;
    for(int q:{1,nx})worst=std::max(worst,std::abs(surface(k+q)-surface(k))/dx);
   }
   printf("maximum axial slope %.6f deposited %.6f m3\n",worst,net);
   assert(worst<.81);
   auto& m=hill.soil.pile;
   for(int sign:{-1,1}){
    int a=std::max_element(m.begin(),m.end(),[&](double u,double v){return sign*u<sign*v;})-m.begin();
    printf("peak %d at %.2f %.2f\n",sign,x(a%nx)-cx,y(a/nx)-cy);
   }
  }
  hill.soil.stamp(cx-260,cy-10,1,0,839);hill.advance(dune,22,spray);
  assert(!hill.soil.prints.empty()&&std::abs(hill.soil.error())<1.e-8);
 }
 hill.reset();assert(hill.soil.prints.empty()&&hill.flux==0&&hill.soil.error()==0);
}
