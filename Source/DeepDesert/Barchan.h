#pragma once
#include "Erg.h"
#include "Crawler.h"
#include <vector>
#include <algorithm>
#include <cmath>

namespace Barchan {
// The mobile corridor replaces 128 x 80 of Erg's 2 m cells, pitch in cm.
constexpr int nx=1025,ny=641,count=nx*ny,tile=128;
constexpr double pitch=25.,west=-60200,south=-69000,mid=-61000,launch=-57400,landing=-37400;
constexpr double cell=pitch*pitch*1.e-6,dt=.2;
inline int index(int i,int j){return j*nx+i;}
inline double x(int i){return west+pitch*i;}
inline double y(int j){return south+pitch*j;}
inline bool inside(double px,double py,double margin=0){
 return px>west+margin&&px<west+pitch*(nx-1)-margin&&py>south+margin&&py<south+pitch*(ny-1)-margin;
}
// A hooked lip with two unequal, trailing arms. Arguments and result in metres.
inline double crest(double v){
 return -479.+.0114*v*v+.085*v+1.4*Erg::noise(v*.071,8.52)+.34*Erg::noise(v*.24,1.51);
}
struct Wash {
 double px=0,py=0,fx=1,fy=0,jet=0,height=0;
};
struct Surface{
 std::vector<double> z,rest,delta;
 std::vector<float> stress,side,loose,sliding;
 double windVolume=0,washVolume=0,slipVolume=0;
 int ticks=0;
 bool dirty[40]{};
 double read(double px,double py)const{
  double u=std::clamp((px-west)/pitch,0.,double(nx-1)),v=std::clamp((py-south)/pitch,0.,double(ny-1));
  int i=std::min(int(u),nx-2),j=std::min(int(v),ny-2),k=index(i,j);
  u-=i;v-=j;
  return z[k]*(1.-std::max(u,v))+z[k+nx+1]*std::min(u,v)+
   (u>v?z[k+1]*(u-v):z[k+nx]*(v-u));
 }
 void reset(){
  z=rest;delta.assign(count,0);sliding.assign(count,0);
  windVolume=washVolume=slipVolume=0;ticks=0;
 }
 double error()const{
  double sum=0;for(int k=0;k<count;k++)sum+=z[k]-rest[k];return sum*cell;
 }
 void settle(int pass,bool initial,int jump=1){
  // Project the gradient of each rendered triangle. Equal and opposite
  // transfers across its edges keep the bulk volume fixed.
  const double threshold=(initial?.636:.668)*pitch*jump;
  auto face=[&](int a,int b,int c){
   double gx=z[b]-z[a],gy=z[c]-z[a],square=gx*gx+gy*gy;
   if(square<=threshold*threshold)return;
   double mag=std::sqrt(square),sum=gx+gy;
   double q=(square-(initial?.631:.604)*pitch*jump*mag)/(square+sum*sum);
   z[a]+=q*sum;z[b]-=q*gx;z[c]-=q*gy;
   if(!initial){
    slipVolume+=.5*cell*q*(std::abs(gx)+std::abs(gy)+std::abs(sum));
    if(sum>0)sliding[a]+=float(q*sum);
    if(gx<0)sliding[b]-=float(q*gx);
    if(gy<0)sliding[c]-=float(q*gy);
   }
  };
  for(int row=1;row<ny-1-jump;row++)for(int col=1;col<nx-1-jump;col++){
   int i=pass%2?nx-1-jump-col:col,j=pass%2?ny-1-jump-row:row,k=index(i,j);
   face(k+jump,k,k+(nx+1)*jump);face(k+nx*jump,k+(nx+1)*jump,k);
  }
 }
 void build(const Erg::Field& terrain){
  z.resize(count);stress.resize(count);side.resize(count);loose.resize(count);
  const double pad[2]={terrain.read(.01*launch,.01*mid),terrain.read(.01*landing,.01*mid)};
  for(int j=0;j<ny;j++){
   double v=.01*(y(j)-mid),lip=crest(v),cross=v/(v<0?62.:66.);
   double amp=18.6*std::pow(std::max(0.,1.-cross*cross),1.25);
   double top=terrain.read(lip,.01*y(j))+amp;
   for(int i=0;i<nx;i++){
    int k=index(i,j);
    double u=.01*x(i),d=u-lip;
    double border=std::min({i,nx-1-i,j,ny-1-j})*.25;
    double ground=terrain.read(u,.01*y(j)),h=ground;
    double bend=Erg::noise(.097*u,.176*v+14.);
    double fold=Erg::noise(.027*u+27,.088*v);
    // Slip face loses height until it meets the pre-existing apron.
    if(d<0){
     double a=Erg::ease(-79.-7*fold,0,d);
     h+=amp*a*(.84+.16*std::max(0.,1+d/68.));
     h+=Erg::ease(1.,9.,amp)*Erg::ease(-46.,-14.,d)*std::min(0.,top+.129*d-h);
    }else{
     double target=top-d*(.613+.008*fold);
     h=std::max(h,target);
    }
    double mask=Erg::ease(0,12,border);
    double ripples=.16*Erg::noise(u*.37,v*.23)+.048*Erg::noise(u*1.24,v*.86);
    double back=Erg::ease(.12,1.,std::abs(d)*.05);
    double streak=.018*Erg::noise(u*.23,v*1.13+.34*bend);
    h=ground+mask*(h-ground+(.36*fold+.21*bend+ripples)*back+streak);
    int which=u<-475?0:1;
    double dist=std::hypot(u-(which?landing:launch)*.01,v);
    h=pad[which]+Erg::ease(11.,23.,dist)*(h-pad[which]);
    z[k]=100*(ground+Erg::ease(1.,6.,border)*(h-ground));
    side[k]=float(.29*fold+.22*bend+.18*Erg::noise(.043*u,.061*v));
    loose[k]=float(mask*Erg::ease(4.5,12,dist)*(.79+.19*bend));
   }
  }
  for(int stride:{12,6,3,2,1})for(int pass=0;pass<32;pass++)settle(pass,true,stride);
  rest=z;reset();
  // Local shear is attenuated behind obstacles. A sharp brink sheds more
  // material than the sheltered bowl below. Terrain shadow extends downwind.
  for(int j=0;j<ny;j++){
   double horizon=-1.e6;
   for(int i=0;i<nx;i++){
    int k=index(i,j);
    horizon=std::max(horizon-pitch*.199,z[k]);
    double slope=(z[index(std::min(nx-1,i+5),j)]-z[index(std::max(0,i-5),j)])/(10*pitch);
    double shade=Erg::ease(.2,14.,horizon-z[k]);
    stress[k]=float(loose[k]*(1.-.94*shade)*std::clamp(1.05+1.19*slope,.4,1.63));
   }
  }
 }
 template<class Emit>void advance(double speed,const Wash& ship,Emit emit){
  if(speed<4&&ship.jet<4)return;
  ++ticks;
  std::fill(delta.begin(),delta.end(),0.);
  std::fill(sliding.begin(),sliding.end(),0.f);
  auto transfer=[&](int a,double u,double v,double amount){
   int i=int(u),j=int(v);
   if(i<3||j<3||i>=nx-4||j>=ny-4)return false;
   int b=index(i,j);u-=i;v-=j;
   delta[a]-=amount;
   delta[b]+=amount*(1-u)*(1-v);delta[b+1]+=amount*u*(1-v);
   delta[b+nx]+=amount*(1-u)*v;delta[b+nx+1]+=amount*u*v;
   return true;
  };
  if(speed>=4)for(int j=5;j<ny-5;j++)for(int i=5;i<nx-6;i++){
   int k=index(i,j);
   double shear=speed*.051*stress[k];
   if(shear<.25)continue;
   double crown=z[k]-.25*(z[k-2]+z[k+2]+z[k-2*nx]+z[k+2*nx]);
   double q=dt*std::min(2.1,1.37*shear*(shear*shear-.0625))*std::clamp(1.+.093*crown,.09,1.62);
   double travel=1.82+2.18*shear;
   double v=j+travel*side[k];
   if(transfer(k,i+travel,v,q)){
    windVolume+=q*cell;
    if(q>.032)emit(i,j,i+travel,v,q,false);
   }
  }
  if(ship.jet>=4){
   double scale=1.+.047*ship.height;
   int u=int((ship.px-west)/pitch),v=int((ship.py-south)/pitch);
   for(int j=std::max(v-96,7);j<=std::min(v+96,ny-8);j++)
    for(int i=std::max(u-96,7);i<=std::min(u+96,nx-8);i++){
     double a=x(i)-ship.px,b=y(j)-ship.py;
     double f=a*ship.fx+b*ship.fy+187,s=b*ship.fx-a*ship.fy;
     double lateral=std::abs(s)-554;
     double r=(f*f/(286*286)+lateral*lateral/(237*237))/(scale*scale);
     if(r>4.5)continue;
     int k=index(i,j);
     double w=DuneDrive::flux(ship.jet,r,std::clamp((rest[k]-z[k])*.055,0.,1.));
     if(w<=0)continue;
     double depth=std::min(.89,.46*w);
     double e=s-std::copysign(390.,s),reach=(2.+1.4*w)/std::max(1.,std::hypot(f,e));
     double toX=i+reach*(f*ship.fx-e*ship.fy),toY=j+reach*(e*ship.fx+f*ship.fy);
     if(transfer(k,toX,toY,depth)){
      washVolume+=depth*cell;
      emit(i,j,toX,toY,depth,true);
     }
    }
  }
  for(int k=0;k<count;k++)z[k]+=delta[k];
  for(int p=0;p<2;p++)settle(ticks+p,false);
  // Two-cell halo covers the opposite corner of a relaxed triangle and
  // both central-difference neighbors. Mark a shared edge on both sides.
  for(int n=0;n<40;n++){
   int u=tile*(n%8),v=tile*(n/8);
   dirty[n]=false;
   for(int j=std::max(0,v-2);j<=std::min(ny-1,v+tile+2)&&!dirty[n];j++)
    for(int i=std::max(0,u-2);i<=std::min(nx-1,u+tile+2);i++){
     int k=index(i,j);
     if(delta[k]!=0||sliding[k]!=0){dirty[n]=true;break;}
    }
  }
 }
};
}
