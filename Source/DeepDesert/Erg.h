#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
// Terrain in metres. The centre retains the original 1.5 m stitch points.
namespace Erg {
constexpr int Center=900,Size=2*Center+1;
constexpr double inner39=2230.,limit39=5450.;
inline double axis(int k){
 double u=std::abs(k-Center);
 double r=u<=220?u*1.5:u<=420?330+(u-220)*2:u<=600?730+(u-420)*3:1270+(u-600)*8;
 if(u>720){double d=u-720;r=inner39+8*d+.35*d*d;}
 return k<Center?-r:r;
}
inline double grid(double x){
 double r=std::abs(x);
 double u=r<=330?r/1.5:r<=730?220+(r-330)*.5:r<=1270?420+(r-730)/3:600+(r-1270)/8;
 if(r>inner39){
  if(r>=axis(Size-1))return x<0?0.:Size-1.;
  int i=std::min(Center-1,720+int(2*(r-inner39)/(8+std::sqrt(64+1.4*(r-inner39)))));
  double left=axis(Center+i),right=axis(Center+i+1);
  u=i+(r-left)/(right-left);
 }
 return std::clamp(Center+(x<0?-u:u),0.,Size-1.);
}
inline double ease(double a,double b,double x){
 double r=std::clamp((x-a)/(b-a),0.,1.);return r*r*(3.-2*r);
}
inline double hash(int a,int b){
 unsigned int h=unsigned(a)*1597334677u+unsigned(b)*3812015801u;
 h=(h^(h>>16))*2246822519u; h=(h^(h>>13))*3266489917u;
 return double(h^(h>>16))*(2./4294967296.)-1.;
}
inline double noise(double a,double b){
 int x=int(std::floor(a)),y=int(std::floor(b));
 double u=ease(0,1,a-x),v=ease(0,1,b-y);
 return (1-v)*((1-u)*hash(x,y)+u*hash(x+1,y))+v*((1-u)*hash(x,y+1)+u*hash(x+1,y+1));
}
// Rounded windward ramp, sharp brink, straight slip face and a soft apron.
inline double profile(double turns,double crest){
 double t=turns-std::floor(turns);
 if(t<crest){
  double q=t/crest;
  return q*q*(1.79-.79*q);
 }
 double q=(1-t)/(1-crest);
 return q<.24?q*q*(2.-q/.24)/.24:q;
}
// Superposed dune fields. Low-frequency ridges retain a long stoss
// face and a short slip face, both projected to the local repose angle.
inline double sea39(double x,double y){
 double s=.854*x+.520*y,t=-.520*x+.854*y;
 double arc=noise(s*.00165+3.,t*.0026-.51);
 double bow=noise(.00053*s-4.9,.00082*t+1.84);
 double dune=s+105.*arc+197.*bow+66.*std::sin(.003*t+.00091*s);
 double height=92.+36.*noise(.0013*s+1.,.0018*t+2.3)+23.*bow;
 double form=profile((dune+87.)/794.,.752);
 double crest=profile((s+.34*t+109.*arc+140.*bow)/663.,.767);
 double branch=ease(-.47,.69,noise(.0014*s+7.,.002*t-2.));
 double front=std::max(form*(1.-.52*branch),crest*(.48+.52*branch));
 double nested=profile((s+.23*t+41.*arc+12*noise(s*.003,t*.012))/227.,.794);
 double relief=height*front+18.*bow+15.*nested*(1.-.85*front);
 // Interlocking smaller slip faces break up the distal uniform slopes.
 double blend40=ease(2200.,2630.,std::hypot(x,y));
 double wave40=profile((s+.35*t+56.*arc+29.*noise(.003*s,.0046*t))/326.,.815);
 double shoal40=ease(-.47,.5,noise(.0032*s+1.,.0026*t));
 relief+=blend40*(.23*height*front+26.*wave40*shoal40*(1.-.84*front));
 return relief-9.+4.*noise(s*.009,t*.014)+2.2*noise(s*.021,t*.025);
}
inline double relief(double x,double y){
 double ext=std::max(std::abs(x),std::abs(y));
 double range=std::hypot(x,y);
 double distant=ease(1260.,1800.,range);
 if(distant>=1.)return sea39(x,y)-ease(11500.,14800.,ext)*520.;
 double s=.92847669*x+.37139068*y, t=-.37139068*x+.92847669*y;
 double longwave=noise(s/406+13.2,t/319+6.6);
 double arc=noise(s/217,t/139+8.1);
 double branch=noise(s/106+16.,t/84);
 double slip=s+45*longwave+29*arc+5.5*branch;
 double dune=profile((slip-23.)/183.+.07*noise(s/74,t/75),.786);
 double neighbor=profile((slip+.39*t+46.*branch+53.)/242.,.793);
 double cross=ease(-.28,.6,noise(s/269+51,t/135));
 double high=(23+8.7*noise(s/193+1.6,t/178+21.))*(dune+(neighbor-dune)*cross);
 // Isolated crescent ridges, swept-back horns extend downwind.
 double crescent=0;
 int band=int(std::floor(t/160));
 for(int j=band-1;j<=band+1;j++){
  double row=s/233.+.46*hash(j,261);
  int i=int(std::floor(row));
  double f=(t-(j+.5)*160-23*hash(i+8,j))/(72+20*hash(i,j+16));
  if(std::abs(f)>=1.)continue;
  double h=1-f*f;
  double dx=(row-.48)*233.-37*f*f+9*hash(i+31,j);
  double amp=(11.+5*hash(i,j))*h*h;
  double span=70.*(.43+.57*h);
  double z=dx<0?amp*ease(-span,0,dx):std::max(0.,amp-.56*dx);
  crescent+=z;
 }
 double small=profile((s+.16*t+9*branch+6*noise(s/52,t/43+9.))/48.,.762);
 double apron=1.-ease(.52,.98,dune);
 double nearField=-12.+high+14*longwave+2.7*arc+(.25+.75*apron)*crescent+
   (1.3+1.1*noise(s/83+1.2,t/64))*small*apron+.61*noise(s/21,t/29)+.17*noise(s/8,t/10);
 return distant>0?nearField+distant*(sea39(x,y)-nearField):nearField;
}
struct Field{
 std::vector<float> z;
 double pos[Size]{};
 static int at(int i,int j){return j*Size+i;}
 double value(int i,int j)const{return z[at(i,j)];}
 double read(double x,double y)const{
  double u=grid(x),v=grid(y);
  int i=std::min(int(u),Size-2),j=std::min(int(v),Size-2);
  double a=u-i,b=v-j;
  // Same diagonal as the triangles submitted to UE.
  return (1-std::max(a,b))*value(i,j)+std::min(a,b)*value(i+1,j+1)+
    (a>b?(a-b)*value(i+1,j):(b-a)*value(i,j+1));
 }
 template<class Base>void build(Base original){
  z.resize(Size*Size);
  for(int i=0;i<Size;i++)pos[i]=axis(i);
  for(int j=0;j<Size;j++)for(int i=0;i<Size;i++){
   double x=pos[i],y=pos[j];
   double r=std::hypot(std::max(0.,std::abs(x-142)-203),std::max(0.,std::abs(y)-82));
   double w=ease(12.,148.,r);
   z[at(i,j)]=float((w<1?(1-w)*original(x,y):0)+(w>0?w*relief(x,y):0));
  }
  // Filter sub-cell ridges before computing sand normals. The convex
  // five-tap kernel cannot create a new peak. Fade outside the flyover,
  // leaving the high resolution interactive patches untouched.
  std::vector<float> tmp=z;
  for(int j=2;j<Size-2;j++)for(int i=2;i<Size-2;i++){
   int a=at(i,j);
   tmp[a]=(z[a-2]+4*z[a-1]+6*z[a]+4*z[a+1]+z[a+2])/16.f;
  }
  for(int j=2;j<Size-2;j++)for(int i=2;i<Size-2;i++){
   double x=pos[i],y=pos[j];
   double w=ease(-405.,-543.,x)*ease(-1250.,-991.,x)*ease(-792.,-566.,y)*ease(983.,765.,y);
   if(w<=0)continue;
   w*=ease(0.,38.,std::max(std::abs(x+450.)-57.,std::abs(y+312.)-58.));
   int a=at(i,j);
   double smoothed=(tmp[a-2*Size]+4*tmp[a-Size]+6*tmp[a]+4*tmp[a+Size]+tmp[a+2*Size])/16.;
   z[a]+=w*(smoothed-z[a]);
  }
  // Wind-scoured flats between dunes.
  for(int k=0;k<3;k++){
   double x=k==1?512.:-672.,y=k==2?562.:-326.;
   double h=read(x,y);
   for(int j=0;j<Size;j++)for(int i=0;i<Size;i++){
    if(std::abs(pos[i]-x)>19||std::abs(pos[j]-y)>19)continue;
    double w=ease(5.,19.,std::hypot(pos[i]-x,pos[j]-y));
    z[at(i,j)]=float(h+w*(value(i,j)-h));
   }
  }
  // Alternate a pair of gradient projections over the actual triangles.
  // Leave the active work strip and the two fine meshes alone.
  // On the outer belt adjacent edges can have very different lengths.
  // Limit each component by a paired, mass-preserving transfer before
  // projecting the two triangular gradients onto the repose cone.
  for(int pass=0;pass<28;pass++){
   auto relax=[](float& p,float& q,double span){
    double d=p-q,lim=span*.378;
    if(std::abs(d)>lim){
     double amount=.72*(d-std::copysign(lim,d));
     p-=float(amount);q+=float(amount);
    }
   };
   for(int j=0;j<Size-1;j++){
    int i=0;
    while(i<Size-1){
     if(std::abs(pos[j])<1020&&std::abs(pos[i])<1020){i=Center+517;continue;}
     int k=at(i,j);
     relax(z[k],z[k+1],pos[i+1]-pos[i]);
     relax(z[k],z[k+Size],pos[j+1]-pos[j]);
     i++;
    }
   }
  }
  constexpr double repose=.605;
  auto settle=[](float& p,float& q,float& r,double u,double v){
   double gx=(q-p)*u,gy=(r-p)*v,slope=gx*gx+gy*gy;
   if(slope<repose*repose)return;
   double a=gx*u,b=gy*v,c=-a-b;
   double amount=1.69*(slope-repose*std::sqrt(slope))/(a*a+b*b+c*c);
   p-=float(amount*c);q-=float(amount*a);r-=float(amount*b);
  };
  for(int pass=0;pass<38;pass++)for(int y=0;y<Size-1;y++){
   int j=pass%2?Size-2-y:y;
   double v=1./(pos[j+1]-pos[j]);
   for(int x=0;x<Size-1;x++){
    int i=pass%2?Size-2-x:x;
    if(pos[i]>=-61.&&pos[i]<345.&&pos[j]>=-82&&pos[j]<82)continue;
    int a=at(i,j);
    double u=1./(pos[i+1]-pos[i]);
    settle(z[a+1],z[a],z[a+Size+1],u,v);
    settle(z[a+Size],z[a+Size+1],z[a],u,v);
   }
  }
 }
};
}
// Legacy landing, work strip and pedestrian patches. Units are metres.
inline double InnerBasin(double x,double y){
 using namespace std;
 double blend=Erg::ease(0.,67.,hypot(std::max(0.,abs(x-210)-120),std::max(0.,abs(y)-21)));
 if(blend==0)return 0;
 double a=x*.026+y*.016+1.6*sin(.018*y)+.55*cos(.031*x-.014*y);
 double b=.043*x-.025*y+.85*sin(.035*y);
 double z=13*sin(a)+4.2*sin(2*a-.55)+5*sin(b)+1.2*sin(b*2)+
  .65*sin(.13*x+.047*y+2*sin(.032*y))+.18*sin(.26*x+.14*y+sin(.12*x))+
  2.8*sin(.006*y+.009*x+1.8*cos(.014*x))+
  12*cos(.012*x-.009*y)+.45*sin(.12*x+.09*y+sin(.07*y));
 // Narrow asymmetric crests break up the rolling dune field outside the pad.
 double wind=.064*x+.045*y+.94*sin(.041*y-.014*x)+.33*sin(.089*x+.018*y);
 double ridge=1.-sqrt(.009+pow(sin(.5*wind+.22*cos(wind)),2));
 z+=(2.3+1.4*cos(.023*y-.017*x))*(ridge-.41)+.31*sin(.32*x+.19*y+.7*sin(.15*y));
 // Flatten the mining basin and the landing strip.
 double k=Erg::ease(24.,145.,hypot(x-165,y*.95));
 double l=Erg::ease(16.,62.,hypot(x,y));
 return blend*((z-6)*k*l*Erg::ease(12.,69.,hypot(y,std::max(0.,abs(x-80)-100)))+1.0*sin(.023*y)+.6*sin(.024*x));
}
