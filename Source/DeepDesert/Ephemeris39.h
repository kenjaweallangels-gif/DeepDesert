#pragma once
#include <algorithm>
#include <cmath>

namespace Ephemeris39 {
constexpr double tau=6.283185307179586;
inline double wrap(double hour){return hour-24*std::floor(hour/24);}
inline double fade(double a,double b,double v){
 double f=std::clamp((v-a)/(b-a),0.,1.);return f*f*(3.-2.*f);
}
struct Direction {double x,y,z;};
struct Sky {Direction sun,moon;double day,night,low,beam,fill,moonlight;};
inline Sky evaluate(double hour){
 // Local apparent solar time, latitude 31 degrees, declination 7 degrees.
 // The moon is opposite the sun with an inclined orbit for this season.
 auto celestial=[](double hourAngle,double declination){
  constexpr double lat=31.*tau/360.;
  double m=std::cos(declination)*std::cos(hourAngle),n=std::sin(declination);
  return Direction{std::cos(declination)*std::sin(hourAngle),
    n*std::cos(lat)-m*std::sin(lat),n*std::sin(lat)+m*std::cos(lat)};
 };
 double a=tau*(wrap(hour)-12.)/24.;
 Direction sun=celestial(a,7.*tau/360.),moon=celestial(a+tau*.444,-14.*tau/360.);
 double day=fade(-.148,.105,sun.z),night=1.-fade(-.21,-.019,sun.z);
 double low=(1.-fade(.01,.38,sun.z))*day;
 double beam=fade(-.05,.048,sun.z)*(2.65+3.46*fade(0.,.61,sun.z));
 double fill=.068+.67*day+.13*fade(-.22,-.07,sun.z)*(1.-day);
 double lunar=.385*fade(-.1,.4,moon.z)*(1.-fade(-.17,.055,sun.z));
 return {sun,moon,day,night,low,beam,fill,lunar};
}
inline double next(double h){
 for(double t:{5.94,8.35,12.15,16.63,18.05,18.68,21.6})if(t>h+.12)return t;
 return 5.94;
}
}
