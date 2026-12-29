#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

// The western eight tiles of the shelter floor, centimetres.
// The transfer buffer is separate from the live heights, so each flux
// reads the same state and a grain cannot make a second hop in one step.
namespace Leeward {
constexpr int W=501,H=241,mid=H/2;
constexpr double pitch=3.75,litres=.001*pitch*pitch;
inline int at(int x,int y){return x*H+y;}
inline float unit(float x){return std::clamp(x,0.f,1.f);}
inline float ease(float x){x=unit(x);return x*x*(3-2*x);}
struct Field {
 std::vector<float> obstacle,wind,turn,delta,packed;
 double moved=0,error=0;
 int direction=0;
 Field():obstacle(W*H),wind(W*H),turn(W*H),delta(W*H),packed(W*H){}
 void reset(){
  std::fill(packed.begin(),packed.end(),0);
  moved=error=0;direction=0;
 }
 // Project exposed rock onto the mobile bed with an elliptical base.
 void stone(double x,double y,double radius,double height){
  int i0=std::max(0,int(x-radius)),i1=std::min(W-1,int(x+radius));
  int j0=std::max(0,int(y-radius)),j1=std::min(H-1,int(y+radius));
  for(int i=i0;i<=i1;i++)for(int j=j0;j<=j1;j++){
   double a=(i-x)/radius,b=(j-y)/radius;
   float z=height*std::sqrt(std::max(0.,1-a*a-1.42*b*b));
   obstacle[at(i,j)]=std::max(obstacle[at(i,j)],z);
  }
 }
 void exposure(int sign){
  direction=sign;
  for(int j=0;j<H;j++){
   double wake=0;
   for(int a=0;a<W;a++){
    int i=sign>0?a:W-1-a,k=at(i,j);
    wake=std::max(double(obstacle[k]),wake-pitch*.115);
    wind[k]=1-.95f*ease(wake/14);
   }
  }
  delta=wind;
  for(int i=0;i<W;i++)for(int j=0;j<H;j++){
   int k=at(i,j);float l=0,r=0;
   for(int d:{3,7,12,17}){
    int x=std::clamp(i+sign*d,0,W-1);
    l=std::max(l,obstacle[at(x,std::max(0,j-d))]/(9.f+1.6f*d));
    r=std::max(r,obstacle[at(x,std::min(H-1,j+d))]/(9.f+1.6f*d));
   }
   // Opposing side streams entrain grains into the sheltered wake.
   float converge=delta[at(i,std::max(0,j-8))]-delta[at(i,std::min(H-1,j+8))];
   turn[k]=.60f*(unit(l)-unit(r))+.52f*converge*(1-std::max(unit(l),unit(r)));
   wind[k]*=1+.38f*std::abs(turn[k]);
   if(obstacle[k]>1)wind[k]=0;
  }
 }
 template<class Draw> void step(float* z,int stride,float velocity,float dt,Draw draw){
  int sign=velocity<0?-1:1;
  if(direction!=sign)exposure(sign);
  float shear=std::abs(velocity)*.049f;
  if(shear<.18f)return;
  std::fill(delta.begin(),delta.end(),0);
  double sent=0,change=0;
  for(int i=12;i<W-12;i++){
   float edge=ease((i-12)/67.f)*ease((W-i-12)/67.f);
   for(int j=9;j<H-9;j++){
    int k=at(i,j),b=i*stride+j;
    float u=shear*wind[k];
    if(u<.25f)continue;
    float rise=sign*(z[b+stride]-z[b-stride])/(2*pitch);
    float convex=z[b]-.25f*(z[b+3*stride]+z[b-3*stride]+z[b-2]+z[b+2]);
    float avail=unit(1-packed[k]*.78f);
    float flux=dt*std::min(1.37f,1.9f*(u*u-.0625f)*u)*avail;
    flux*=edge*ease((j-9)/35.f)*ease((H-j-9)/35.f);
    flux*=std::clamp(1+.48f*rise+.64f*convex,.015f,1.58f);
    if(flux<.00001f)continue;
    int reach=std::clamp(3+int(5*u),3,9);
    int end=i,last=j;
    for(int q=1;q<=reach;q++){
     int dest=i+sign*q,side=j+int(std::round(turn[k]*q));
     if(obstacle[at(dest,side)]>1.f)break;
     end=dest;last=side;
     if(z[dest*stride+side]>z[b]+3.3)break;
    }
    if(end==i)continue;
    int to=at(end,last),near=at(i+sign,j);
    if(obstacle[near]>1.f)near=to;
    float caught=std::clamp(.24f+.16f*(z[b]-z[(i+sign)*stride+j]),.06f,.78f);
    delta[k]-=flux;delta[near]+=flux*caught;delta[to]+=flux*(1-caught);
    sent+=flux;
    draw(i,j,end,last,flux);
   }
  }
  for(int i=1;i<W-1;i++)for(int j=1;j<H-1;j++){
   int k=at(i,j),b=i*stride+j;
   if(delta[k]==0)continue;
   double before=z[b];z[b]+=delta[k];change+=z[b]-before;
   packed[k]=std::max(0.f,packed[k]-.22f*std::abs(delta[k]));
  }
  // Transfer only the excess above a loose slope, never through rock.
  for(int pass=0;pass<2;pass++)for(int n=3;n<W-3;n++)for(int m=3;m<H-3;m++){
   int x=pass?W-1-n:n,y=pass?H-1-m:m,k=at(x,y),b=x*stride+y;
   if(obstacle[k]>1||(!delta[k]&&!delta[k+1]&&!delta[k+H]))continue;
   auto settle=[&](int a,int other){
    if(obstacle[other]>1)return;
    float diff=z[b]-z[a];
    if(std::abs(diff)<2.53f)return;
    double sum=double(z[b])+z[a];
    float q=.45f*(diff-std::copysign(2.53f,diff));
    z[b]-=q;z[a]+=q;change+=double(z[b])+z[a]-sum;
   };
   settle(b+1,k+1);settle(b+stride,k+H);
  }
  moved+=sent*litres;error+=change*litres;
 }
};
}
