#pragma once
#include "Sill33.h"
// The sand grid is measured in cm. A wind step is 0.2 s. The additional
// flow field is rebuilt from the current orientation of the rock pile.
namespace Wake36{
using namespace Sill33;
struct Pixel{
 float top=-10000,shade=0,flank=0,yaw=0;
};
struct Field{
 std::vector<Pixel> flow;
 std::vector<double> bed;
 std::vector<float> fines;
 double tail=0,shoulder=0,peakTail=0,peakScour=0,drag=0,skip=0;
 int stops=0,solid=0,wake=0,hops=0,under=0;
 void clear(){
  flow.assign(nx*ny,{});fines.assign(nx*ny,0.f);
  tail=shoulder=peakTail=peakScour=drag=skip=0;
  stops=solid=wake=hops=under=0;
 }
 template<class Cells> void seed(const Cells& site,std::vector<double>& base,bool mobile=true){
  clear();bed.resize(nx*ny);
  // Preserve the seams, existing slopes near rock, and the original impact
  // bed. Carry transverse, bifurcating ripples on the mobile outer sheet.
  for(int j=0;j<ny;j++)for(int i=0;i<nx;i++){
   int k=at(i,j);
   double a=(x(i)-cx)*.01,b=(y(j)-cy)*.01;
   double gain=Erg::ease(1.,23.,std::min({i,j,nx-1-i,ny-1-j}));
   gain*=Erg::ease(0.,.61,std::max(std::abs(a+.42)-1.78,-b-.42));
   gain*=clip(1.-site[k].edge*1.52)*clip(1.-site[k].wake*.93);
   double deflect=Erg::noise(.58*a,1.56*b);
   double spread=Erg::noise(a*.96+4.1,b*.78+3.1);
   double fork=Erg::ease(-.22,.34,spread);
   double p=22.3*a+1.79*b+2.35*deflect+1.6*spread;
   double q=30.8*a-1.6*b+.93*deflect+1.31*spread;
   auto profile=[](double t){return std::sin(t)+.24*std::sin(2*t-.41);};
   double r=(1.-fork)*profile(p)+fork*profile(q);
   double relief=gain*((.64+.27*deflect)*r+.09*Erg::noise(a*5.,b*8.));
   // The lighting bake samples a coarse, static bed every 12.5 cm.
   // In the game the mobile layer replaces its uniform trains. Use two
   // locally refracted directions, patchy grain supply and asymmetric
   // cross-sections. All changes go through the physical height field.
   if(mobile&&gain>0.){
    const double fan=Erg::noise(.41*a+7.86,.52*b-8.3);
    const double turn=Erg::noise(1.09*a+.5*b,1.66*b-.16*a);
    const double coarse=Erg::noise(1.78*a+18.,1.32*b+.19*a);
    const double cover=Erg::ease(-.57,.48,.76*spread+.47*coarse+.45*fan);
    const double bend=.123*fan+.077*turn+.028*deflect;
    const double u=a+bend+.045*Erg::noise(.75*a-5.3,1.6*b+.23*a);
    const double v=b+.105*deflect;
    const double up=profile(21.3*u+2.55*v+2.27*spread);
    const double cross=profile(27.5*(u+.026*coarse)-2.36*v+2.4*fan);
    const double mix=Erg::ease(-.32,.42,turn+.46*spread-.25*fan);
    const double micro=Erg::noise(6.6*a,9.3*b)+.68*Erg::noise(12.1*a-3.,12.8*b);
    const double sheet=(.12+.51*cover)*((1.-mix)*up+mix*cross);
    relief=gain*(sheet+.092*micro+.21*coarse+.31*turn);
   }
   bed[k]=site[k].blanket+relief;base[k]+=relief;
  }
 }
 template<class Bodies,class Height>void raster(const Bodies& rocks,Height height){
  std::fill(flow.begin(),flow.end(),Pixel{});
  solid=wake=0;
  for(const auto& block:rocks){
   if(!block.free||(!block.sleep&&block.u.sq()>900.))continue;
   // Project the support samples to the horizontal plane. The union of
   // centre-to-support triangles approximates the aerodynamic footprint.
   int i0=int((block.p.x+L)/dx),j0=int((block.p.y+W)/dx);
   int n=int(block.bound/dx)+2;
   double crown=0;
   for(auto a:block.arm)crown=std::max(crown,a.z);
   if(i0<1||j0<1||i0>=nx-1||j0>=ny-1||block.p.z-crown>height(at(i0,j0))+24.)continue;
   for(int j=std::max(1,j0-n);j<=std::min(ny-2,j0+n);j++)for(int i=std::max(1,i0-n);i<=std::min(nx-2,i0+n);i++){
    double u=x(i)-cx-block.p.x,v=y(j)-cy-block.p.y;
    double d=std::hypot(u,v),r=block.radius*.47;
    for(auto a:block.arm)if(std::abs(u*a.y-v*a.x)<.49*block.radius*d)
     r=std::max(r,(u*a.x+v*a.y)/std::max(.0001,d));
    if(d>.93*r)continue;
    int k=at(i,j);
    double top=block.p.z+crown*std::sqrt(1.-.88*(d/r)*(d/r));
    if(top<=height(k)+.13)continue;
    if(flow[k].top<-9000)++solid;
    flow[k].top=std::max(flow[k].top,float(top));
   }
  }
  if(!solid)return;
  // Length of the sheltered zone scales with exposed height. Split
  // the stream around each shoulder and let it converge downwind.
  for(int k=0;k<nx*ny;k++)if(flow[k].top>-9000){
   double h=std::clamp(flow[k].top-height(k),0.,49.);
   int left=int(std::min(9.,2.+.55*h/dx)),right=int(3.+4.8*h/dx);
   double strength=clip(h/10.),w=1.6+std::min(4.5,.42*h/dx);
   int width=int(w*1.9)+1;
   for(int u=-left;u<=right;u++){
    if(k%nx+u<1||k%nx+u>=nx-1)continue;
    double end=u<0?1.+double(u)/left:1.-double(u)/right;
    for(int v=-width;v<=width;v++){
     int id=k+u+nx*v;if(id<0||id>=nx*ny)continue;
     auto& f=flow[id];if(f.top>-9000)continue;
     double lateral=std::abs(v)/(w*(1.+.54*std::max(0.,double(u)/right)));
     double shelter=strength*end*clip(1.-lateral*lateral);
     f.shade=std::max(f.shade,float(shelter*(u>=0?1.:.54)));
     double edge=strength*end*clip(1.-std::abs(lateral-1.)*1.56);
     if(edge>f.flank){
      f.flank=float(edge);
      f.yaw=float(edge*(v>0?1.:-1.)*(u<=1?.93:-.49));
     }
    }
   }
  }
  for(const auto& f:flow)if(f.shade>.18)++wake;
 }
 bool hard(int k)const{return solid&&flow[k].top>-9000;}
 double speed(int k)const{
  if(!solid)return 1.;
  const auto& f=flow[k];
  return hard(k)?0.:std::max(.05,1.-.96*f.shade+.48*f.flank*(1.-f.shade));
 }
 void trace(int k,double change){
  auto& fraction=fines[k];
  if(change>0.)fraction+=float((1.-fraction)*std::min(1.,change*.92));
  else fraction*=float(std::max(0.,1.+change*1.4));
  const auto& f=flow[k];
  if(f.shade>.18&&change>0)tail+=change*cell;
  if(f.flank>.21&&change<0)shoulder-=change*cell;
 }
};
}
