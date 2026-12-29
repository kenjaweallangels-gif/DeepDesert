#pragma once
#include <array>
#include <algorithm>
#include <cmath>

namespace DuneDrive {
// All volumes are equivalent loose-feed cubic metres at a single bulk density.
struct Separator {
 static constexpr int bins=120;
 static constexpr double step=1./30., recovery=.08;
 std::array<double,bins> batch{};
 int head=0;
 double pending=0,onbelt=0,product=0,air=0,landed=0,phase=0,rate=0,carry=0;
 void feed(double volume){pending+=volume;}
 double total()const{return pending+onbelt+product+air+landed;}
 double load(double fraction)const{
  int age=int(fraction*bins);
  double sum=0;
  for(int k=-2;k<=2;k++)
   sum+=batch[(head+bins-1-std::clamp(age+k,0,bins-1))%bins];
  return std::clamp(sum/(5*step*13.),0.,1.15);
 }
 template<class Emit> void advance(double dt,bool frozen,Emit emit){
  carry+=dt;
  int n=int((carry+1.e-10)/step);
  carry-=n*step;
  const double parcel=n?pending/n:0.;
  if(n&&!frozen)pending=0;
  for(int i=0;i<n;++i){
   double output=0;
   if(!frozen&&(parcel>0||onbelt>0)){
    double due=batch[head];
    batch[head]=parcel; head=(head+1)%bins;
    onbelt+=parcel-due;
    if(onbelt<1.e-9)onbelt=0;
    phase+=step;
    product+=recovery*due;
    output=(1.-recovery)*due;
    air+=output;
   }
   rate+=.16*(output/step-rate);
   emit(output);
  }
 }
 void impact(double volume){air-=volume;landed+=volume;}
};
}
