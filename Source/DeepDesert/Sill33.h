#pragma once
#include "Barchan.h"
#include <cstdint>
#include <numeric>
// World and particle coordinates in centimetres. The fine layer is added
// to the same triangulated bed used by the wind and landing simulation.
namespace Sill33{
constexpr double cx=-55600,cy=-65000,cz=-520;
constexpr int nx=641,ny=257;
constexpr double dx=3.125,cell=dx*dx*1e-6,L=1000,W=400;
inline bool inside(double x,double y){return std::abs(x-cx)<L&&std::abs(y-cy)<W;}
inline bool nearSite(double x,double y){return std::abs(x-cx)<2250&&std::abs(y-cy)<2750;}
inline int at(int i,int j){return j*nx+i;}
inline double x(int i){return cx-L+dx*i;}
inline double y(int j){return cy-W+dx*j;}
inline double clip(double a){return std::clamp(a,0.,1.);}
struct Rock{
 std::vector<int16_t> sdf;
 double vent=0;
 // Positive outside the stone. Query the lower-resolution collision field
 // from the same signed samples as the high-resolution render mesh.
 double gap(double px,double py,double pz)const{
  double u=(px-cx+1100)*.04,v=(py-cy+2800)*.04,w=(pz-cz+500)*.04;
  if(u<0||u>=88||v<0||v>=224||w<0||w>=116||sdf.empty())return 10000;
  int i=int(u),j=int(v),k=int(w);u-=i;v-=j;w-=k;
  auto slice=[&](int a){
   auto line=[&](int b){int m=(a*225+b)*117+k;return (1-w)*sdf[m]+w*sdf[m+1];};
   return (1-v)*line(j)+v*line(j+1);
  };
  return (1-u)*slice(i)+u*slice(i+1);
 }
 double aisle(double px,double py,double floor)const{
  return std::min({gap(px,py,floor+31),gap(px,py,floor+94),gap(px,py,floor+181)});
 }
 // Wind blows towards +X. Covered cells and a tapering wake attenuate
 // entrainment. Bare side shoulders deflect transported grains outwards.
 void shelter(Barchan::Surface& dune)const{
  for(int j=1;j<Barchan::ny-1;++j){
   double py=Barchan::y(j);
   if(std::abs(py-cy)>2750)continue;
   double wake=0;
   for(int i=1;i<Barchan::nx-1;++i){
    double px=Barchan::x(i);if(px<cx-1175||px>cx+4550)continue;
    int k=Barchan::index(i,j);
    double z=dune.rest[k];
    double depth=gap(px,py,z+52);
    double block=clip(1-depth/110.);
    wake=std::max(block,wake-.0095);
    dune.stress[k]*=float((1-.96*wake)*(1-block));
    if(depth>0&&depth<156){
     double lateral=gap(px,py+18,z+52)-gap(px,py-18,z+52);
     dune.side[k]+=float(.52*(1-depth/156.)*std::clamp(lateral/32.,-1.,1.));
    }
   }
  }
 }
};
struct Particle{
 double px,py,pz,vx,vy,vz,size;
};
// A square of refined triangles follows each fresh contact. Along its
// boundary the samples stay on the original mesh, even as the bed moves.
struct Sole{
 static constexpr int radius=7,span=radius*2,sub=4,edge=span*sub,row=edge+1;
 int a,b;
 double wear=1;
 std::vector<float> relief;
 static double outline(double l,double s,double side){
  double arch=std::exp(-.072*(l+3.1)*(l+3.1));
  double width=5.77+.68*std::tanh(.29*l)-1.21*arch;
  double across=std::abs(s+side*(.83*arch+.037*l));
  // Rounded toe, flat heel, narrower instep.
  double end=std::max(l-15.35,-14.85-l);
  double fillet=l>0?4.65:2.55;
  double u=across-width+fillet,v=end+fillet;
  return std::hypot(std::max(0.,u),std::max(0.,v))+std::min(0.,std::max(u,v))-fillet;
 }
 static double loadAt(double l,double strength){
  return strength*(.91-.33*std::exp(-.089*(l+3.8)*(l+3.8))+.09*std::cos(.29*(l-7.)));
 }
 static double cut(double l,double s,double d,double strength,bool fine){
  double q=loadAt(l,strength);
  if(!fine)return clip((1.45-d)/2.9)*q;
  double lug=clip(.59+1.12*std::cos((l-.51*std::abs(s))*1.59));
  double border=clip((d+1.8)*1.45);
  return q*clip((.74-d)/1.48)*(.72+.47*std::max(border,lug));
 }
 template<class Fn> static double sample(int i,int j,Fn fn){
  int u=i/sub,v=j/sub;
  double p=(i%sub)/double(sub),q=(j%sub)/double(sub);
  if(!p&&!q)return fn(u,v);
  int r=std::min(span,u+1),t=std::min(span,v+1);
  return (1-std::max(p,q))*fn(u,v)+std::min(p,q)*fn(r,t)+std::abs(p-q)*fn(p>q?r:u,p>q?v:t);
 }
 Sole(int i0,int j0,double px,double py,double fx,double fy,double side,double strength)
 :a(i0-radius),b(j0-radius),relief(row*row){
  // Zero-mean subcell detail keeps the integral of the coarse triangles.
  double sum=0,weight=0;
  auto profile=[&](double i,double j,bool fine){
   double u=x(a)+dx*i-px,v=y(b)+dx*j-py,l=fx*u+fy*v,s=fx*v-fy*u;
   return cut(l,s,outline(l,s,side),strength,fine);
  };
  auto smooth=[&](int i,int j){return profile(i,j,false);};
  for(int j=1;j<edge;++j)for(int i=1;i<edge;++i){
   double fine=profile(double(i)/sub,double(j)/sub,true);
   double h=sample(i,j,smooth)-fine;
   relief[i+j*row]=float(h);sum+=h;
   if(fine>0)weight++;
  }
  for(int j=1;j<edge;++j)for(int i=1;i<edge;++i)
   if(profile(double(i)/sub,double(j)/sub,true)>0)relief[i+j*row]-=float(sum/weight);
 }
};
struct Bed{
 std::vector<Sole> prints;
 bool topology=true;
 static constexpr double step=1./120.,capacity=2.88,parcel=.00008;
 std::vector<double> detail,pile,base;
 std::vector<Particle> stream;
 uint32_t seed=407919;
 double balance=0,air=0,supplied=0,landed=0,slip=0,packed=0,rim=0;
 double filled=0,depth=0,peak=0,drift=0,shock=0,age=0,debt=0;
 int ticks=0,boots=0,rest=0;
 bool dirty=true,open=false;
 double rand01(){seed=1664525u*seed+1013904223u;return (seed>>8)/16777216.;}
 void reset(){
  *this=Bed{};
  detail.resize(nx*ny);pile.resize(nx*ny);base.resize(nx*ny);
  for(int j=0;j<ny;j++)for(int i=0;i<nx;i++){
   double a=.01*(x(i)-cx),b=.01*(y(j)-cy);
   double fade=Erg::ease(0,32,std::min({i,nx-1-i,j,ny-1-j}));
   double warp=Erg::noise(.55*a,1.79*b);
   double cross=Erg::noise(.67*a+1.5,.71*b+.34*warp);
   double f=Erg::ease(-.42,.51,cross);
   double p=22.3*a+.98*b+2.35*warp+1.48*cross;
   double q=29.1*a-3.1*b+2.13*cross+.4*warp;
   double ridges=(1-f)*(std::sin(p)+.21*std::sin(p*2-.55))+f*std::sin(q);
   detail[at(i,j)]=fade*((.51+.33*warp)*ridges+1.42*cross+.12*Erg::noise(a*4.8,b*8.2));
  }
 }
 double read(double px,double py)const{
  if(!inside(px,py)||detail.empty())return 0;
  double u=(px-cx+L)/dx,v=(py-cy+W)/dx;
  int i=std::min(int(u),nx-2),j=std::min(int(v),ny-2),k=at(i,j);u-=i;v-=j;
  auto h=[&](int a){return detail[a]+pile[a];};
  return (1-std::max(u,v))*h(k)+std::min(u,v)*h(k+nx+1)+(u>v?u-v:v-u)*h(k+(u>v?1:nx));
 }
 double error()const{
  return std::accumulate(pile.begin(),pile.end(),0.)*cell+packed+stream.size()*parcel-supplied;
 }
 // Compact a boot-shaped contact and push the loose fraction to the rim.
 void stamp(double px,double py,double fx,double fy,double load){
  if(std::abs(px-cx)>L-40||std::abs(py-cy)>W-40)return;
  int a=int((px-cx+L)/dx),b=int((py-cy+W)/dx);
  double side=boots%2?1.:-1.,strength=4.17*(1.-std::exp(-load/775.));
  int ai=int(std::round((px-cx+L)/dx)),bj=int(std::round((py-cy+W)/dx));
  prints.erase(std::remove_if(prints.begin(),prints.end(),[&](const Sole& q){
   return std::abs(q.a+Sole::radius-ai)<Sole::span&&std::abs(q.b+Sole::radius-bj)<Sole::span;
  }),prints.end());
  if(prints.size()>=32)prints.erase(prints.begin());
  prints.emplace_back(ai,bj,px,py,fx,fy,side,strength);
  topology=true;
  struct R{int k;double w;};
  std::vector<R> ring;
  double displaced=0,total=0;
  for(int j=b-9;j<=b+9;++j)for(int i=a-9;i<=a+9;++i){
   double u=x(i)-px,v=y(j)-py,l=fx*u+fy*v,s=fx*v-fy*u;
   double d=Sole::outline(l,s,side);
   int k=at(i,j);
   if(d<1.45){
    double dig=Sole::cut(l,s,d,strength,false);
    dig=std::min(dig,std::max(0.,6.+pile[k]));
    displaced+=dig;pile[k]-=dig;depth=std::max(depth,dig);
   }else if(d<7.6){
    double w=(7.6-d)*std::max(.23,1+.027*l);ring.push_back({k,w});total+=w;
   }
  }
  for(auto item:ring)pile[item.k]+=.46*displaced*item.w/total;
  packed+=.54*displaced*cell;rim+=.46*displaced*cell;
  ++boots;dirty=true;
 }
 // A triangular kernel deposits exactly one parcel across a 7x7 contact area.
 void dump(const Particle& p){
  int i=std::clamp(int(std::round((p.px-cx+L)/dx)),5,nx-6);
  int j=std::clamp(int(std::round((p.py-cy+W)/dx)),5,ny-6);
  for(int v=-3;v<=3;++v)for(int u=-3;u<=3;++u)
   pile[at(i+u,j+v)]+=parcel/cell*(4-std::abs(u))*(4-std::abs(v))/256.;
  landed+=parcel;drift+=(p.px-cx)*parcel;shock+=parcel*std::abs(p.vz);
  dirty=true;rest=48;
 }
 void spread(const Barchan::Surface& dune){
  constexpr int a=216,b=598,c=80,d=ny-2;
  for(int j=c-1;j<=d+1;j++)for(int i=a-1;i<=b+1;i++){
   int k=at(i,j);base[k]=dune.read(x(i),y(j))+detail[k];
  }
  for(int pass=0;pass<4;++pass){
   auto link=[&](int k,int n,double len){
    double slope=base[k]+pile[k]-base[n]-pile[n];
    if(std::abs(slope)<.661*len)return;
    if(slope<0)std::swap(k,n);
    double q=std::min(std::max(0.,pile[k]),.49*(std::abs(slope)-.591*len));
    pile[k]-=q;pile[n]+=q;slip+=q*cell;
   };
   for(int v=c;v<d;v++)for(int u=a;u<b;u++){
    int i=(pass&1)?a+b-1-u:u,j=(pass&2)?c+d-1-v:v,k=at(i,j);
    if(pile[k]==0&&pile[k+1]==0&&pile[k+nx]==0&&pile[k+nx+1]==0)continue;
    link(k,k+1,dx);link(k,k+nx,dx);
    link(k,k+nx+1,dx*1.414214);link(k+1,k+nx,dx*1.414214);
   }
  }
  peak=*std::max_element(pile.begin(),pile.end());dirty=true;
 }
 // The coarse grid advects the bulk layer. The fine grid conservatively
 // redistributes the extra relief left by footprints and the talus.
 void smoothWind(const Barchan::Surface& dune,double wind){
  if(wind<7||(!boots&&supplied==0))return;
  for(auto& print:prints){
   int u=int((x(print.a+Sole::radius)-Barchan::west)/Barchan::pitch);
   int v=int((y(print.b+Sole::radius)-Barchan::south)/Barchan::pitch);
   double mobile=clip((wind*dune.stress[Barchan::index(u,v)]-5.)/14.);
   print.wear*=std::exp(-.15*mobile*mobile);
  }
  bool reverse=ticks%48==0;
  auto share=[&](int a,int b,double rate){
   double q=(pile[a]-pile[b])*rate;
   if(std::abs(q)<.00001)return;
   double before=std::min(pile[a],0.)+std::min(pile[b],0.);
   pile[a]-=q;pile[b]+=q;
   filled+=(std::min(pile[a],0.)+std::min(pile[b],0.)-before)*cell;
  };
  for(int j=2;j<ny-2;++j)for(int col=2;col<nx-2;++col){
   int i=reverse?nx-1-col:col;
   int k=at(i,j);
   if(pile[k]==0&&pile[k+1]==0&&pile[k+nx]==0)continue;
   int u=int((x(i)-Barchan::west)/Barchan::pitch);
   int v=int((y(j)-Barchan::south)/Barchan::pitch);
   double shear=wind*dune.stress[Barchan::index(u,v)];
   double mobility=clip((shear-5.)/14.);
   double rate=.061*mobility*mobility;
   if(rate<.00001)continue;
   share(k,k+1,rate);share(k,k+nx,.22*rate);
  }
  peak=*std::max_element(pile.begin(),pile.end());dirty=true;
 }
 void tick(double elapsed,double wind,const Barchan::Surface& dune,const Rock& rock){
  debt+=elapsed;
  while(debt+1e-10>=step){
   debt-=step;++ticks;shock*=.94;
   if(open){
    age+=step;
    balance+=step*(.167+.037*std::sin(5.2*age)+.019*std::cos(17.37*age))*clip(age*2.6);
    while(balance>=parcel&&supplied+parcel<=capacity+1.e-9){
     balance-=parcel;supplied+=parcel;
     double a=6.2831853*rand01(),r=11.*std::sqrt(rand01());
     stream.push_back({cx+r*std::cos(a),cy+160+3.1*r*std::sin(a),cz+rock.vent,
      (rand01()-.5)*53,(rand01()-.5)*73,-32.-79*rand01(),.56+rand01()});
    }
    if(capacity-supplied<parcel*.5)open=false;
   }
   for(int idx=int(stream.size())-1;idx>=0;--idx){
    auto& p=stream[idx];
    double shear=wind*13.7;
    double drag=1.77/p.size;
    p.vx+=(shear-p.vx)*step*drag;p.vy-=step*.41*p.vy;
    p.vz-=step*(981.+.00124*p.vz*std::abs(p.vz)/p.size);
    p.px+=step*p.vx;p.py+=step*p.vy;p.pz+=step*p.vz;
    double ground=dune.read(p.px,p.py)+read(p.px,p.py);
    if(p.pz<=ground){dump(p);stream[idx]=stream.back();stream.pop_back();}
   }
   if(rest&&ticks%6==0){spread(dune);--rest;}
   if(ticks%24==0)smoothWind(dune,wind);
  }
  air=stream.size()*parcel;
 }
};
}
