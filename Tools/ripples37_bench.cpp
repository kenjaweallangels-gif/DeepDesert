#include "../Source/DeepDesert/Shelf34.h"
#include <cassert>
#include <cstdio>
#include <fstream>
using namespace Shelf34;
// Autocorrelation of the bed gradient at a one-ripple separation. A single
// nearly sinusoidal wave field is very sensitive to a shift of 7 to 9 cells.
double repetition(const std::vector<double>& v){
 double peak=0.;
 for(int lag=6;lag<=12;lag++){
  double dot=0,p=0,q=0;
  for(int j=60;j<196;j++)for(int i=29;i<230;i++){
   int k=at(i,j);
   double a=v[k+1]-v[k-1],b=v[k+1+lag]-v[k-1+lag];
   dot+=a*b;p+=a*a;q+=b*b;
  }
  peak=std::max(peak,dot/std::sqrt(p*q));
 }
 return peak;
}
int main(){
 std::ifstream in("Content/Shelf34.bin",std::ios::binary);
 unsigned h[5];in.read((char*)h,20);
 assert(in&&h[0]==0x34464853);
 in.seekg(20+32*h[1]+4*h[2]);
 std::vector<Cell> site(nx*ny);in.read((char*)site.data(),16*site.size());assert(in);
 std::vector<double> old(nx*ny),live=old;
 Wake36::Field a,b;
 a.seed(site,old,false);b.seed(site,live);
 double largest=0,rms=0;
 for(int j=0;j<ny;j++)for(int i=0;i<nx;i++){
  int k=at(i,j);double v=live[k];
  assert(std::isfinite(v)&&std::abs(v)<1.9);
  assert(std::abs(b.bed[k]-site[k].blanket-v)<1e-8);
  if(!i||!j||i==nx-1||j==ny-1)assert(v==0);
  if(i&&j)for(int other:{k-1,k-nx})largest=std::max(largest,std::abs(v-live[other])/dx);
  rms+=v*v;
 }
 rms=std::sqrt(rms/live.size());
 printf("gradient correlation old %.5f live %.5f, RMS %.6f cm, peak slope from mobile layer %.5f\n",repetition(old),repetition(live),rms,largest);
 assert(repetition(live)<repetition(old)&&rms>.095&&rms<.6&&largest<.62);
 std::vector<double> again(live.size());
 b.seed(site,again);assert(again==live);
}
