// Simulate in SI relative to the pickup pad. Convert to UE centimetres only
// at the rendering boundary.
void ABasinPilot::Hoist(double dt,V q){
 const double t=LiftTime;
 if(t<0||t>=42){
  if(Carrier->IsVisible())Carrier->SetVisibility(false,true);
  LiftTime=-1;LiftCamera=HasCrane=Relocated=false;Wash=0;return;
 }
 if(!HasCrane){
  Crane=HeavyLift::Crane{};Crane.gustFront=DeskMode;
  Pickup=q;HasCrane=true;Footprint=0;
  Crane.distance=FMath::Clamp((76.-Travel-Carried)*2.1-2.,0.,82.);
  Carrier->SetVisibility(true,true);
 }
 bool hadLoad=Crane.attached,hadContact=Crane.landed;
 Crane.advance(t);
 if(!hadLoad&&Crane.attached)Clang=.81;
 if(!hadContact&&Crane.landed)Thud=FMath::Min(1.,Crane.touchSpeed);
 auto world=[&](HeavyLift::Vec v){return Pickup+V(v.x,v.y,v.z)*100;};
 auto ramp=[&](double from,double to){return FMath::SmoothStep(from,to,t);};
 V c=world(Crane.aircraft);
 V load=world(Crane.origin());
 R tilt(FMath::RadiansToDegrees(Crane.pitch),0,FMath::RadiansToDegrees(Crane.roll));
 Carrier->SetWorldLocationAndRotation(c,R::ZeroRotator);
 if(Crane.landed&&t<=34){
  double support=Crane.normal/(Crane.mass*Crane.gravity);
  StampTouchdown(load,FMath::Clamp(support*ramp(Crane.contactTime,Crane.contactTime+.6),0.,1.));
 }
 if(Crane.released&&t>=34&&!Relocated){
  // Move the mining cursor, never the wheel odometer, across the air gap.
  Carried+=FMath::Clamp(Crane.seatX/2.1,0.,76.-Travel-Carried);
  LastCut=14000+210*(Travel+Carried)+2510;
  Relocated=true;
 }
 if(Relocated&&t>=35){
  load=FMath::Lerp(load,q,ramp(35,36));tilt=R::ZeroRotator;
 }
 Rig->SetWorldLocationAndRotation(load,tilt);
 double down=ramp(7,10)-(Crane.released?ramp(34,36):0.);
 double grip=ramp(10,10.8)-(Crane.released?ramp(33.25,34):0.);
 double maxGap=0,minLen=1e6,maxLen=0;
 for(int i=0;i<4;i++){
  V foot(i<2?-1410:1410,(i%2)?1430:-1430,0);
  V socket=Rig->GetComponentTransform().TransformPosition(foot+V(0,0,1280));
  V raised=c+foot-V(0,0,861);
  V at=FMath::Lerp(raised,socket,down);
  Bells[i]->SetWorldLocationAndRotation(at,tilt);
  maxGap=FMath::Max(maxGap,V::Distance(Bells[i]->GetComponentLocation(),socket));
  SearchLights[i]->SetIntensity(36500*LightBlend*down);
  for(int k=0;k<2;k++){
   double s=k?1.:-1.;
   V a=c+foot+V(96*s,0,-410);
   V b=at+tilt.RotateVector(V(96*s,0,181));
   double length=V::Distance(a,b);
   minLen=FMath::Min(length,minLen);maxLen=FMath::Max(length,maxLen);
   // Parabolic bow of the loose falls. For small deflections the excess
   // length is 8*d^2/(3*span), and disappears as the cables take the load.
   double loose=FMath::Max(0.,1759+48*HeavyLift::ramp(t,32,33.45)-length)*down;
   double sag=FMath::Sqrt(3*length*loose/8)*ramp(9.9,10)*(1-ramp(33.45,34));
   V last=a;
   for(int j=1;j<=6;j++){
    double u=j/6.;
    V next=FMath::Lerp(a,b,u)+V(s*.46,1,0).GetSafeNormal()*(4*u*(1-u)*sag);
    auto* rope=Lines[(2*i+k)*6+j-1].Get();
    rope->SetWorldLocationAndRotation((last+next)*.5,FRotationMatrix::MakeFromZ(next-last).ToQuat());
    rope->SetWorldScale3D(V(.145,.145,(V::Distance(last,next)+1)*.01));last=next;
   }
   Claws[i*2+k]->SetRelativeRotation(R(s*32*(1-grip),0,0));
  }
 }
 double induced=Crane.induced();
 BladeHz=11*induced*.054;
 LiftAngle+=dt*360*BladeHz/11;
 for(int i=0;i<4;i++)LiftFans[i]->SetRelativeRotation(R(0,(i==0||i==3?1:-1)*LiftAngle,0));
 // Momentum theory for hover. Spread the jet as the height grows and
 // advect entrained dust with wind plus the radial wall jet.
 double groundFlow=induced*2/(1+FMath::Square(c.Z/3760.));
 Wash=FMath::Clamp((groundFlow-9.)/34.,0.,1.);
 // Dust sees the same lateral wind that pushes the suspended chassis.
 auto wind=Crane.crosswind(t);
 V gust(100*wind.x,100*wind.y,100*wind.z);
 LiftEmit+=dt*Wash*392;
 while(LiftEmit>=1){
  LiftEmit-=1;
  double a=LiftRandom.FRandRange(-PI,PI);
  V radial(cos(a),sin(a),0);
  V source=LiftFans[LiftRandom.RandRange(0,3)]->GetComponentLocation()+radial*LiftRandom.FRandRange(580,1260);
  source.Z=0.;source.Z=FloorAt(source);
  Clouds.Add({source,radial*groundFlow*LiftRandom.FRandRange(25,57)+gust+V(0,0,groundFlow*12),0,LiftRandom.FRandRange(.9,2.4),LiftRandom.FRandRange(311,785)});
 }
 if((LiftFilm&&Frame%6==0)||(!Film&&int(t*5)!=int((t-dt)*5)))
  UE_LOG(LogTemp,Display,TEXT("HOIST t=%.3f lock=%d grip=%.3f gap=%.3f load=%.2f travel=%.2f swing=%.2f min=%.2f max=%.2f wash=%.2f camera=%d mining=%d kN=%.2f support=%.2f thrust=%.2f disk=%.2f released=%d contact=%d vz=%.3f middle=%.2f pad=%.2f"),
   t,int(Crane.attached),grip,maxGap,load.Z,V::Dist2D(Pickup,load),V::Dist2D(c,load),minLen,maxLen,Wash,int(LiftCamera),int(Mining),
   Crane.tension*.001,Crane.normal*.001,Crane.thrust.norm()*.001,induced,int(Crane.released),int(Crane.landed),Crane.touchSpeed,
   FloorAt(Pickup+V(4100,1320,0)),FloorAt(Pickup+V(Crane.seatX*100,1320,0)));
}
void ABasinPilot::WatchLift(V /*q*/){
 double t=LiftTime;
 V c=Carrier->GetComponentLocation(),m=Rig->GetComponentLocation();
 V mid=(c+m)*.5+V(0,0,490);
 auto camera=[&](V at,V aim,double fov){
  at.Z=FMath::Max(at.Z,FloorAt(at)+98.);
  Eye->SetFieldOfView(fov);
  Eye->SetWorldLocationAndRotation(at,(aim-at).Rotation());
 };
 if(t<4.2)camera(c+V(-6420,6620,5230-791*t),c+V(-400,760,0),67);
 else if(t<7.7)camera(m+V(-5770,6090-391*(t-4),316),mid+V(0,0,271),87);
 else if(t<10.6)camera(m+V(-2540,2460,1800+130*(t-8)),Bells[1]->GetComponentLocation()+V(0,0,81),56);
 else if(t<12.5)camera(m+V(-2100,2140,653),m+V(-1360,1420,1140),71);
 else if(t<15.2)camera(Pickup+V(-1430,2950,138),m+V(120,1150,80),77);
 else if(t<19.3)camera(mid+V(9500,8750,2010-1360*(t-15)),mid,54);
 else if(t<22.5){
  auto cab=Rig->GetComponentTransform();
  camera(cab.TransformPosition(V(1615,757,1670)),cab.TransformPosition(V(2220,757,1565)),88);
 }
 else if(t<26.8)camera(mid+V(-4500+1680*(t-22.5),-12650,4800),mid-V(0,0,580),55);
 else if(t<30)camera(m+V(-3630,-2480,2920),m+V(-990,-350,940),70);
 else if(t<33.7)camera(Pickup+V(100*Crane.distance+3580,-3620,110),m+V(1650,-960,380),66);
 else if(t<37)camera(m+V(5810,6080,2610),m+V(450,90,1450),74);
 else camera(m+V(-8990,7800,5540+611*(t-37)),FMath::Lerp(m,c,.36)+V(0,0,280),70);
}
