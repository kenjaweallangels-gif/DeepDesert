#pragma once
#include "Shelf34.h"
#include <cstring>
// Length in cm, seconds, kg. Coordinates relative to the west apron.
// Collision samples are from the same clipped solids as the rendered faces.
namespace Spall35{
struct Vec{
 double x=0,y=0,z=0;
 Vec operator+(Vec b)const{return {x+b.x,y+b.y,z+b.z};}
 Vec operator-(Vec b)const{return {x-b.x,y-b.y,z-b.z};}
 Vec operator*(double q)const{return {x*q,y*q,z*q};}
 double dot(Vec b)const{return x*b.x+y*b.y+z*b.z;}
 Vec cross(Vec b)const{return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};}
 double sq()const{return dot(*this);}
 double length()const{return std::sqrt(sq());}
 Vec unit()const{return *this*(1./std::max(1.e-10,length()));}
};
struct Spin{
 Vec v;double w=1;
 Vec rotate(Vec p)const{return p+v.cross(v.cross(p)+p*w)*2.;}
 void advance(Vec rate,double dt){
  auto d=rate*(.5*dt);
  auto a=v+d*w+d.cross(v);double b=w-v.dot(d);
  double inv=1./std::sqrt(a.sq()+b*b);
  v=a*inv;w=b*inv;
 }
};
struct Body{
 Vec rest,start,p,u,omega;
 Spin rot;
 Vec key[26],arm[26];
 double bound=0,radius=0,mass=0,invI=0,delay=0,angle=0;
 int first=0,count=0,quiet=0,hits=0;
 bool free=false,sleep=false,bearing=false;
 Vec still;
 Vec pointVelocity(Vec lever)const{return u+omega.cross(lever);}
 double compliance(Vec n,Vec lever)const{return 1./mass+lever.cross(n).sq()*invI;}
 void push(Vec j,Vec lever){
  u=u+j*(1./mass);omega=omega+lever.cross(j)*invI;
 }
};
// Sequential impulses with rotational effective mass, bounded Coulomb
// friction and separate restitution on rock and on loose sediment.
inline double contact(Body& a,Body* b,Vec n,Vec ra,Vec rb,double bounce,double friction){
 auto relative=[&](){return a.pointVelocity(ra)-(b?b->pointVelocity(rb):Vec{});};
 auto effective=[&](Vec axis){return a.compliance(axis,ra)+(b?b->compliance(axis,rb):0.);};
 auto apply=[&](Vec impulse){a.push(impulse,ra);if(b)b->push(impulse*(-1),rb);};
 double approach=-relative().dot(n);
 if(approach<=0.)return 0.;
 double j=approach*(1.+(approach>46.?bounce:0.))/effective(n);
 apply(n*j);
 Vec v=relative(),t=(v-n*v.dot(n)).unit();
 apply(t*(-std::min(friction*j,std::max(0.,v.dot(t))/effective(t))));
 return approach;
}
struct Strike{Vec at,dir;double joule;bool sand;};
struct Field{
 static constexpr int count=257*175*137;
 std::vector<int8_t> grid;
 std::vector<Body> bodies;
 std::vector<Strike> events;
 double elapsed=-1,carry=0,compact=0,peak=0,run=0,turn=0;
 int launched=0,resting=0,clacks=0,landed=0,contacts=0,lead=0,grooves=0;
 static constexpr double step=1./180.;
 void reset(){
  elapsed=-1;carry=compact=peak=run=turn=0;events.clear();
  launched=resting=clacks=landed=contacts=lead=grooves=0;
  for(auto& a:bodies){
   a.p=a.rest;a.u=a.omega=Vec{};a.rot=Spin{};a.angle=0;
   a.free=a.sleep=a.bearing=false;a.hits=a.quiet=0;
  }
 }
 template<class Mesh> bool load(const unsigned char* bytes,int size,Mesh mesh){
  if(size<8+count||std::memcmp(bytes,"SPL5",4))return false;
  int num=0;std::memcpy(&num,bytes+4,4);if(num<1||num>256)return false;
  grid.resize(count);std::memcpy(grid.data(),bytes+8,count);
  int offset=8+count,cursor=0;
  bodies.clear();
  for(int j=0;j<num;j++){
   if(size-offset<356)return false;
   int nv,ni;std::memcpy(&nv,bytes+offset,4);std::memcpy(&ni,bytes+offset+4,4);
   float info[87];std::memcpy(info,bytes+offset+8,sizeof(info));offset+=356;
   if(nv<4||ni<12||ni%3||24LL*nv+4LL*ni>size-offset)return false;
   auto vec=[&](int i){return Vec{info[i],info[i+1],info[i+2]};};
   Body a;a.rest=vec(0);a.bound=info[3];a.mass=.00224*info[4];
   a.radius=std::cbrt(info[4]*.2387324);
   if(a.radius<1.||a.bound>70.||a.mass<=0)return false;
   a.invI=1./(.46*a.mass*a.radius*a.radius);a.delay=info[5];a.start=vec(6);
   for(int k=0;k<26;k++)a.key[k]=vec(9+k*3);
   a.first=cursor;a.count=nv;cursor+=nv;
   if(!mesh(a,bytes+offset,nv,ni))return false;
   offset+=24*nv+4*ni;bodies.push_back(a);
  }
  reset();return offset==size;
 }
 double gap(Vec p)const{
  double x=(p.x+384)/3.,y=(p.y+256)/3.,z=(p.z+84)/3.;
  if(x<0||y<0||z<0||x>=256||y>=174||z>=136||grid.empty())return 1000;
  int i=int(x),j=int(y),k=int(z);x-=i;y-=j;z-=k;
  auto slice=[&](int a){
   auto line=[&](int b){int m=(a*175+b)*137+k;return (1.-z)*grid[m]+z*grid[m+1];};
   return (1.-y)*line(j)+y*line(j+1);
  };
  return .25*((1.-x)*slice(i)+x*slice(i+1));
 }
 Vec normal(Vec p)const{
  Vec x{1.45,0,0},y{0,1.45,0},z{0,0,1.45};
  Vec n{gap(p+x)-gap(p-x),gap(p+y)-gap(p-y),gap(p+z)-gap(p-z)};
  return n.sq()>.0001?n.unit():Vec{0,-1,0};
 }
 // Plastic work against the bed sets penetration. A fraction compacts,
 // and the remainder is returned to the rim in the same grid transaction.
 void dent(Shelf34::Apron& shelf,Vec p,double r,double energy){
  using namespace Sill33;
  int i0=int((p.x+L)/dx),j0=int((p.y+W)/dx);
  double depth=std::min(.39*r,energy*1.e6*3./(73000.*3.14159265*r*r));
  int n=int(1.63*r/dx)+2;
  if(depth<.02||i0-n<2||j0-n<2||i0+n>=nx-2||j0+n>=ny-2)return;
  auto& soil=shelf.soil;
  double cut=0,weight=0;
  for(int pass=0;pass<2;pass++)for(int j=j0-n;j<=j0+n;j++)for(int i=i0-n;i<=i0+n;i++){
   double a=(x(i)-cx-p.x)/r,b=(y(j)-cy-p.y)/r,f=a*a+b*b;
   if(f>2.56)continue;
   int k=at(i,j);
   if(f<1.){
    if(pass)continue;
    double moved=std::min({(1.-f)*(1.-f)*depth,std::max(0.,8.+soil.pile[k]),
      std::max(0.,shelf.base[k]+soil.pile[k]-cz-shelf.site[k].top)});
    cut+=moved;soil.pile[k]-=moved;peak=std::max(peak,-soil.pile[k]);
   }else{
    double w=std::max(0.,1.-std::abs(std::sqrt(f)-1.22)/.35);
    if(!pass)weight+=w;else if(weight>0)soil.pile[k]+=.68*cut*w/weight;
   }
  }
  double packed=(weight>0?.32:1.)*cut*cell;
  soil.packed+=packed;compact+=packed;soil.dirty=true;
  if(cut>0)grooves++;
 }
 void pair(Body& a,Body& b){
  Vec delta=a.p-b.p;double d2=delta.sq(),reach=a.bound+b.bound;
  if(d2>=reach*reach||d2<.000001)return;
  double dist=std::sqrt(d2);
  Vec n=delta*(1./dist);
  auto radius=[](const Body& c,Vec axis){
   double edge=0;for(auto u:c.arm)edge=std::max(edge,u.dot(axis));
   return std::clamp(edge*.88,.64*c.radius,1.13*c.radius);
  };
  double ra=radius(a,n*(-1)),rb=radius(b,n),overlap=ra+rb-dist;
  if(overlap<=0)return;
  if((a.sleep||b.sleep)&&(a.u-b.u).dot(n)<-33){
   if(a.sleep){a.sleep=false;a.quiet=0;}
   if(b.sleep){b.sleep=false;b.quiet=0;}
  }
  if(n.z>.16)a.bearing=true;
  if(n.z<-.16)b.bearing=true;
  double weight=a.sleep?0.:b.sleep?1.:b.mass/(a.mass+b.mass);
  a.p=a.p+n*(overlap*weight*.84);b.p=b.p-n*(overlap*(1.-weight)*.84);
  double speed=a.sleep?contact(b,nullptr,n*(-1),n*rb,{},.21,.52):
    contact(a,b.sleep?nullptr:&b,n,n*(-ra),n*rb,.21,.52);
  if(speed<30.){
   if(!a.sleep)a.omega=a.omega*.94;
   if(!b.sleep)b.omega=b.omega*.94;
  }
  if(speed>61.){
   ++clacks;
   double reduced=a.mass*b.mass/(a.mass+b.mass);
   events.push_back({a.p-n*ra,n,.00005*reduced*speed*speed,false});
  }
 }
 // Sand is the reference surface. For walking, use a 25 cm body radius
 // and the same step height as the static cliff. Never trap someone already
 // inside the clearance area when a new fragment settles beside them.
 bool blocksStep(Vec from,Vec to)const{
  for(const Body& c:bodies)if(c.sleep){
   double dx=to.x-c.p.x,dy=to.y-c.p.y,r=25.+c.radius;
   if(dx*dx+dy*dy>=r*r||c.p.z+c.bound<to.z+24.)continue;
   if(dx*dx+dy*dy>=(from.x-c.p.x)*(from.x-c.p.x)+(from.y-c.p.y)*(from.y-c.p.y))continue;
   for(auto a:c.arm)if(c.p.z+a.z>to.z+24.)return true;
  }
  return false;
 }
 double stepHeight(Vec foot)const{
  double result=0;
  for(const Body& c:bodies)if(c.sleep){
   double dx=foot.x-c.p.x,dy=foot.y-c.p.y;
   double d=std::sqrt(dx*dx+dy*dy);
   if(d>c.radius+19.)continue;
   double top=0;
   for(auto a:c.arm)top=std::max(top,c.p.z+a.z-foot.z);
   double t=std::clamp((c.radius+19.-d)/19.,0.,1.);
   result=std::max(result,std::min(top,24.)*t*t*(3.-2.*t));
  }
  return result;
 }
 void release(){if(elapsed<0)elapsed=0;}
 void tick(double dt,Shelf34::Apron& shelf,const Barchan::Surface& dune){
  events.clear();
  if(elapsed<0||bodies.empty())return;
  auto sand=[&](double x,double y){
   double px=Shelf34::mx+x,py=Shelf34::my+y;
   return dune.read(px,py)+shelf.read(px,py)-Sill33::cz;
  };
  auto up=[&](Vec p,double d){
   return Vec{sand(p.x-d,p.y)-sand(p.x+d,p.y),sand(p.x,p.y-d)-sand(p.x,p.y+d),2*d}.unit();
  };
  carry+=dt;
  while(carry>=step-1.e-10){
   carry-=step;elapsed+=step;
   for(auto& c:bodies){
    if(c.delay>elapsed)continue;
    if(!c.free){
     c.free=true;c.u=c.start;c.omega=Vec{1.83,-.4,c.u.x*.036};
     ++launched;
    }
    if(c.sleep){
     if(int(elapsed/step)%18)continue;
     double dist=10000;
     for(auto q:c.arm){
      Vec a=c.p+q;dist=std::min({dist,a.z-sand(a.x,a.y),gap(a)});
     }
     if(dist<.9&&dist>-.74)continue;
     bool supported=false;
     if(dist>=.9)for(auto& other:bodies)if(other.sleep&&other.p.z<c.p.z-1.){
      Vec d=c.p-other.p;
      if(d.sq()>std::pow(1.13*(c.radius+other.radius)+.45,2))continue;
      Vec normal=d.unit();double ra=0,rb=0;
      for(auto u:c.arm)ra=std::max(ra,-u.dot(normal));
      for(auto u:other.arm)rb=std::max(rb,u.dot(normal));
      if(d.length()<.45+std::clamp(.88*ra,.64*c.radius,1.13*c.radius)+std::clamp(.88*rb,.64*other.radius,1.13*other.radius)){supported=true;break;}
     }
     if(supported)continue;
     c.sleep=false;c.quiet=0;
    }
    c.bearing=false;c.u.z-=981.*step;c.p=c.p+c.u*step;
    c.rot.advance(c.omega,step);c.angle+=step*c.omega.length();
    for(int k=0;k<26;++k)c.arm[k]=c.rot.rotate(c.key[k]);
   }
   // Extra position passes keep edge contacts in a pile out of the bed.
   constexpr int passes=4;
   for(int it=0;it<passes;it++){
    for(size_t i=0;i<bodies.size();i++)if(bodies[i].free)
     for(size_t j=0;j<i;j++)if(bodies[j].free&&(!bodies[i].sleep||!bodies[j].sleep))pair(bodies[i],bodies[j]);
    for(auto& c:bodies){
     if(!c.free||c.sleep)continue;
     double bed=1.e6,rock=1.e6;Vec bottom,side;
     for(auto q:c.arm){
      Vec v=c.p+q;double h=v.z-sand(v.x,v.y),g=gap(v);
      if(h<bed){bed=h;bottom=q;}
      if(g<rock){rock=g;side=q;}
     }
     if(rock<.08){
      Vec at=c.p+side,n=normal(at);
      if(rock<0){
       c.p=c.p+n*std::min(-rock,1.63);
       // The wall correction can point down beneath the overhang.
       Vec v=c.p+bottom;bed=v.z-sand(v.x,v.y);
      }
      double hit=contact(c,nullptr,n,side,{},.29,.43);
      if(hit>60.){contacts++;events.push_back({at,n,.00005*c.mass*hit*hit,false});}
     }
     if(bed<.12){
      Vec at=c.p+bottom,n=up(at,3.8);
      double speed=contact(c,nullptr,n,bottom,{},.093,.81);
      double energy=.00005*c.mass*speed*speed;
      if(!c.hits++)landed++;
      if(speed>64.&&energy>.13){
       dent(shelf,at,c.radius*1.22+1.6,energy);
       events.push_back({at,n,energy,true});
       bed=at.z-sand(at.x,at.y);
      }else if(!it&&c.u.sq()>3800.&&c.hits>1&&int(elapsed/step)%4==0){
       dent(shelf,at,.63*c.radius+1.,.00000037*c.mass*c.u.sq());
      }
      if(bed<0)c.p.z-=bed*.93;
      c.omega=c.omega*.935;c.u=c.u*.979;
     }
     if(it==passes-1){
      if(rock<.12)c.omega=c.omega*.966;
      if((rock<.21||bed<.21||c.bearing)&&c.u.sq()<840&&c.omega.sq()<6.25){
       if(!c.quiet)c.still=c.p;
       if((c.p-c.still).sq()>.52)c.quiet=0;
       else ++c.quiet;
      }else c.quiet=0;
      if(c.quiet>=38){c.u=c.omega=Vec{};c.sleep=true;}
     }
    }
   }
   resting=0;
   for(auto& c:bodies)if(c.free){
    if(c.sleep)++resting;
    auto d=c.p-c.rest;
    run=std::max(run,std::hypot(d.x,d.y));turn=std::max(turn,c.angle);
   }
  }
 }
};
}
