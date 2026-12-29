#pragma once
#include <cmath>
#include <algorithm>

// SI units. Independent of UE, so the very same stepper runs in the bench test.
namespace HeavyLift {
struct Vec {
 double x=0,y=0,z=0;
 Vec operator+(Vec b)const{return {x+b.x,y+b.y,z+b.z};}
 Vec operator-(Vec b)const{return {x-b.x,y-b.y,z-b.z};}
 Vec operator*(double k)const{return {x*k,y*k,z*k};}
 double dot(Vec b)const{return x*b.x+y*b.y+z*b.z;}
 Vec cross(Vec b)const{return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};}
 double norm()const{return std::sqrt(dot(*this));}
 Vec limited(double a)const{return *this*(a/std::max(a,norm()));}
};
inline double ramp(double t,double a,double b){
 const double s=std::clamp((t-a)/(b-a),0.,1.);
 return s*s*s*(10+s*(-15+6*s));
}
struct Crane {
 static constexpr double gravity=9.81, rho=1.18, disk=4*3.14159265359*9.3*9.3;
 static constexpr double fixed=1./240,emptyMass=260000.,length=17.59;
 static constexpr Vec up{0,0,1};
 // Centre of mass and inertia are estimates for the fictional chassis.
 double mass=420000.,distance=82,clock=0;
 bool gustFront=false;
 Vec crosswind(double t)const{
  double burst=gustFront?(ramp(t,11,19)-ramp(t,24,31)):0.;
  return Vec{1.8+burst*(12.4+3.1*std::cos(.84*t)),4.6+1.4*std::sin(t*1.35)+burst*(14.1+3.3*std::sin(1.47*t)),burst*.89*std::sin(t*.72)};
 }
 Vec aircraft{-118,-61,78},airspeed{},thrust=up*(gravity*emptyMass);
 Vec payload{0,0,7.52},speed{},spin{};
 double pitch=0,roll=0,normal=mass*gravity,tension=0,smallest=0,largest=0;
 double airLoad=0,touchSpeed=0,seatX=0,seatY=0,contactTime=0;
 bool attached=false,released=false,airborne=false,landed=false;
 double induced()const{return std::sqrt(thrust.norm()/(2*rho*disk));}
 Vec rotate(Vec p)const{
  double z=p.z*std::cos(roll)-p.y*std::sin(roll);
  return {p.x*std::cos(pitch)-z*std::sin(pitch),p.y*std::cos(roll)+p.z*std::sin(roll),p.x*std::sin(pitch)+z*std::cos(pitch)};
 }
 Vec origin()const{return payload-rotate(up*7.52);}
 Vec route(double t)const{
  double approach=1-ramp(t,-1,6.6),away=released?ramp(t,36,43):0.;
  // Two half moves, separated by half the natural pendulum period. This
  // reduces residual motion without applying any forces directly to the load.
  double lag=3.14159265359*std::sqrt(length/gravity);
  double travel=.5*(ramp(t,13,25)+ramp(t,13+lag,25+lag));
  return Vec{-118,-61,41.7}*approach+Vec{143,-72,63}*away+
   Vec{distance*travel,0,36.3+29*(ramp(t,11,18)-ramp(t,25,32.7))};
 }
 void step(){
  const double dt=fixed,t=clock;
  Vec target=route(t);
  constexpr double h=.0125;
  Vec prior=route(t-h),next=route(t+h);
  Vec targetSpeed=(next-prior)*(.5/h),acc=(next+prior-target*2)*(1/(h*h));
  if(!attached&&!released&&t>=10.8&&(aircraft-Vec{0,0,36.3}).norm()<.3)attached=true;
  Vec weight=up*(gravity*mass),pull{},moment{};
  tension=0;smallest=1e12;largest=0;
  if(attached)for(int i=0;i<8;i++){
   double x=(i<4?-14.1:14.1)+(i%2?.96:-.96),y=(i/2)%2?14.3:-14.3;
   Vec lever=rotate({x,y,14.61-7.52});
   Vec line=aircraft+Vec{x,y,-4.10}-payload-lever;
   const double len=line.norm();
   Vec n=line*(1/std::max(.01,len));
   // Parallel Kelvin-Voigt elements can pull only. No damping in slack cable.
   double extension=len-length-.48*ramp(t,32.,33.45);
   double rate=n.dot(airspeed-speed-spin.cross(lever));
   double force=extension<=0?0:std::max(0.,6.5e6*extension+1.35e5*rate);
   pull=pull+n*force;moment=moment+lever.cross(n*force);
   tension+=force;smallest=std::min(smallest,force);largest=std::max(largest,force);
  }
  if(!attached)smallest=0;
  // Ten compressive track contacts. The settled ride height includes 16 cm of
  // settlement. Tangential resistance is capped by the current normal load.
  Vec support{};normal=0;
  for(int s:{-1,1})for(int j=-2;j<=2;j++){
   Vec r=rotate({j*8.12,s*13.2,-7.52});
   double depth=.16-payload.z-r.z;
   if(depth<=0)continue;
   Vec vel=speed+spin.cross(r);
   double reaction=std::max(0.,2.575125e6*depth-4.9e5*vel.z);
   // Do not retain even a small force after a pad unloads.
   Vec traction=reaction>0?(Vec{vel.x,vel.y,0}*(-1.4e6)).limited(.58*reaction):Vec{};
   Vec pad=up*reaction+traction;
   support=support+pad;moment=moment+r.cross(pad);normal+=reaction;
  }
  if(normal<1&&attached)airborne=true;
  if(airborne&&normal>0&&!landed){
   landed=true;touchSpeed=-speed.z;contactTime=t;
  }
  if(attached&&landed&&normal>.94*mass*gravity&&t>33.2&&tension<.025*mass*gravity&&speed.norm()<.08){
   attached=false;released=true;seatX=origin().x;seatY=origin().y;
  }
  // Stabilised thrust vector with motor response and a finite thrust limit.
  // Equal and opposite line forces act on the two bodies.
  Vec relativeWind=crosswind(t)-airspeed;
  Vec drag=relativeWind*(.5*rho*412*relativeWind.norm());
  Vec request=(up*gravity+acc+(target-aircraft)*6.8+(targetSpeed-airspeed)*4.7)*emptyMass+pull-drag;
  request.z=std::max(emptyMass*2.,request.z);
  request=request.limited(9.8e6);
  thrust=thrust+(request-thrust)*(1-std::exp(-dt/.094));
  airspeed=airspeed+((thrust+drag-pull)*(1/emptyMass)-up*gravity)*dt;
  aircraft=aircraft+airspeed*dt;
  Vec wind=crosswind(t)-speed;
  Vec bodyDrag=wind*(.5*rho*466*wind.norm());
  speed=speed+(pull+support+bodyDrag-weight)*(dt/mass);
  payload=payload+speed*dt;
  // Small roll and pitch. The twin bridles constrain yaw.
  spin.x+=dt*moment.x/(mass*104.);
  spin.y+=dt*moment.y/(mass*191.);
  roll-=spin.x*dt;pitch-=spin.y*dt;
  airLoad=pull.z;
  clock+=dt;
 }
 void advance(double t){while(clock+fixed*.5<t)step();}
};
}
