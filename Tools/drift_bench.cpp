#include "../Source/DeepDesert/Saltation.h"
#include <cassert>
#include <vector>
#include <numeric>
#include <cstdio>
int main(){
 constexpr int nx=410,ny=151;
 std::vector<float> z(nx*ny),c(z.size()),d(z.size());
 for(int i=-6;i<=6;i++)for(int j=-3;j<=3;j++){
  int k=(i+200)*ny+j+75;
  float t=std::max(0.,1-i*i/36.-j*j/9.);
  z[k]=-3*t;c[k]=t;
 }
 auto sum=[&](){return std::accumulate(z.begin(),z.end(),0.);};
 double start=sum();
 assert((Drift::step<nx,ny>(z.data(),c.data(),d.data(),.23f,.25f,nx)==0));
 assert(sum()==start);
 for(int n=0;n<64;n++)Drift::step<nx,ny>(z.data(),c.data(),d.data(),.69f,.25f,nx+150);
 float base=z[200*ny+75];
 printf("After 16s: centre %.3f cm; net %.6f cm^3\n",base,(sum()-start)*6.25);
 assert(base> -1.5&&base<.1&&std::abs(sum()-start)<.05);
}
