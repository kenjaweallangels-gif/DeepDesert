#include "Ephemeris39.h"

void ABasinPilot::SetHour39(double h){
 Hour39=Ephemeris39::wrap(h);
 SunLock39=false;
 UE_LOG(LogTemp,Display,TEXT("SOL39 hour=%.3f rate=%d"),Hour39,Rate39);
}
void ABasinPilot::Light39(double dt){
 if(Rate39&& !SunLock39 && !Film && !Atlas39)
  Hour39=Ephemeris39::wrap(Hour39+dt*(Rate39==1?1./150.:1./6.));
 auto s=Ephemeris39::evaluate(Hour39);
 V ray(s.sun.x,s.sun.y,s.sun.z),moon(s.moon.x,s.moon.y,s.moon.z);
 if(SunLock39){
  ray=-R(Weather37==1?-13.5:Weather37==2?-44.:-26.,8.5,0).Vector();
  s=Ephemeris39::evaluate(Weather37==1?6.8:Weather37==2?9.35:7.8);
 }
 const bool below=IsHall||Deep39;
 const double dust=FMath::Clamp(AirDust+(DeskMode?.195*Work32.dust:0.),0.,1.);
 const float clear=1.-.91*dust;
 Sun->SetVisibility(!below&&s.beam>.0001);
 Sun->SetWorldRotation((-ray).Rotation());
 Sun->SetIntensity(s.beam*clear);
 Sun->SetLightColor(C(1.,.972-.303*s.low,.928-.569*s.low));
 // Preserve short-range shadow resolution at the work sites. Extend
 // the cascades out to the eastern escarpments as the observer approaches.
 double far40=Erg::ease(1640.,1980.,Eye->GetComponentLocation().X*.01);
 Sun->SetDynamicShadowDistanceMovableLight(63000.+far40*302000.);
 Sun->SetCascadeDistributionExponent(3.2f+.94f*float(far40));
 Sun->SetShadowSlopeBias(ray.Z<.33?1.18:.82);
 Moon39->SetVisibility(!below&&s.moonlight>.001);
 Moon39->SetWorldRotation((-moon).Rotation());
 Moon39->SetIntensity(1.54*s.moonlight*clear);
 Moon39->SetLightColor(C(.48,.675,1.));
 SkyFill->SetIntensity(below?(Deep39?.024:.039):(s.fill+.115*s.night)*(1.-.39*dust));
 SkyFill->SetLightColor(below?C(.70,.81,1):C(.48+.25*s.day,.695+.19*s.day,1.));
 Dome39->SetVisibility(!below);
 Dome39->SetWorldLocation(Eye->GetComponentLocation());
 Stars39->SetVectorParameterValue(TEXT("Lunar"),C(moon.X,moon.Y,moon.Z));
 Stars39->SetVectorParameterValue(TEXT("Solar"),C(ray.X,ray.Y,ray.Z));
 Stars39->SetVectorParameterValue(TEXT("Phase"),C(s.night*clear*clear,s.day*clear,Hour39*UE_DOUBLE_TWO_PI/24.));
 auto& pp=Eye->PostProcessSettings;
 pp.bOverride_ColorSaturation=1;
 pp.ColorSaturation=FVector4(1.,1.,1.,below?.943:.91);
 pp.bOverride_ColorContrast=1;
 pp.ColorContrast=FVector4(1.,1.,1.,below?1.:1.032);
 pp.bOverride_BloomIntensity=1;
 pp.BloomIntensity=below?.36:.32+.21*s.day;
 if(below){
  Haze->SetFogDensity(Deep39?.013:.008);
  Haze->SetFogInscatteringColor(Deep39?C(.015,.028,.052):C(.12,.148,.157));
  Haze->SetStartDistance(174.);
  Haze->SetDirectionalInscatteringColor(C::Black);
  return;
 }
 float bright=s.day,blue=s.night;
 C fog=C(.011,.024,.049)*(1.-bright)+C(.372,.482,.602)*bright;
 fog+=C(.348,.065,-.19)*s.low;
 fog+=C(.064,.046,.069)*(1.-bright)*(1.-blue);
 C storm(.32,.215,.129);
 Haze->SetFogInscatteringColor(fog*(1.-dust)+storm*(dust*(.11+.89*bright)));
 Haze->SetDirectionalInscatteringColor(C(.25,.171,.089)*float(bright*clear));
 Haze->SetDirectionalInscatteringExponent(9.);
 Haze->SetFogDensity((PassLight?.009:.0045+.0024*s.low+.0018*s.night)+1.85*dust*dust);
 Haze->SetStartDistance(1220.-1160.*dust);
}
