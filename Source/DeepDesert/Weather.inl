// Surface transport and airborne dust use the same front position and gust.
// Shear velocity in m/s, distance in cm. Dust outside the fine bed is visual.
void ABasinPilot::Weather(double dt){
 if(Dust&&!FrontActive){
  V observer=Flying?Craft:Pos;
  FrontStart=observer.X-21600;FrontY=observer.Y;FrontClock=0;FrontActive=true;
 }
 if(FrontActive)FrontClock+=dt;
 FrontX=FrontStart+1640*FrontClock;
 if(!Dust&&Storm<=0)FrontActive=false;
 double gust=FMath::Clamp(.84+.11*sin(1.7*FrontClock)+.10*sin(.67*FrontClock)+.04*sin(4.4*FrontClock),.52,1.);
 Shear=FrontActive?.16+.63*Storm*gust:.16;
 if(FrontActive&&FrontX>Trail::X){
  TransportTime+=dt;
  while(TransportTime>=.25){
   TransportTime-=.25;
   double moved=Drift::step<Trail::NX,Trail::NY>(TrailZ.GetData(),Packing.GetData(),Flux.GetData(),Shear,.25f,(FrontX-Trail::X)/Trail::Pitch);
   if(moved>0){
    // Rebuild a few columns per rendered frame. Shared samples always
    // use the same stored heights, and the final pass flushes all columns.
    SweepLeft=14;CarriedSand+=moved*.00625;
   }
  }
 }
 if(SweepLeft){
  int count=FMath::Min(SweepLeft,FMath::Max(1,FMath::CeilToInt(dt*56)));
  for(int n=0;n<count;n++){
   int base=SweepColumn*Trail::Span;
   RebuildTrail(false,base+3,0,base+Trail::Span-3,Trail::NY-1);
   SweepColumn=(SweepColumn+1)%14;
  }
  SweepLeft-=count;
 }
}
void ABasinPilot::Blow(){
 V eye=Eye->GetComponentLocation();
 double local=FrontActive?Storm*FMath::SmoothStep(-5200.,2200.,FrontX-eye.X):0.;
 double wave=.89+.11*sin(FrontClock*2.7+.36*sin(FrontClock*5));
 AirDust=local*wave;
 // Clearer air aloft, windblown sediment in the bottom of the pass.
 Haze->SetVolumetricFog(PassLight);
 Haze->SetVolumetricFogDistance(14400.);
 Haze->SetVolumetricFogScatteringDistribution(.41);
 Haze->SetVolumetricFogExtinctionScale(.66);
 Haze->SetVolumetricFogAlbedo(FColor(247,223,203));
 Haze->SetFogDensity((PassLight?.012:.013+.022*LightBlend)+1.85*AirDust*AirDust);
 Haze->SetSecondFogHeightFalloff(.82);
 Haze->SetSecondFogHeightOffset(950.);
 Haze->SetSecondFogDensity(PassLight?.011:0.);
 Haze->SetDirectionalInscatteringStartDistance(1600.);
 Haze->SetDirectionalInscatteringExponent(5.);
 Haze->SetDirectionalInscatteringColor(PassLight?C(.43,.29,.145):C::Black);
 Haze->SetStartDistance(350-309*local);
 Haze->SetFogInscatteringColor(PassLight?C(.46-.15*local,.37-.19*local,.31-.20*local):C(.48+.19*LightBlend-.18*local,.33+.094*LightBlend-.19*local,.23+.125*LightBlend-.17*local));
 Sun->SetIntensity((5.1-1.6*LightBlend)*(1-.82*AirDust));
 if(!FrontActive){
  if(FrontMesh->GetNumSections())FrontMesh->ClearAllMeshSections();
  if(Streaks->GetNumSections())Streaks->ClearAllMeshSections();
  return;
 }
 TArray<V> verts,norm;TArray<FVector2D> uv;TArray<int32> tri;TArray<FColor> colors;
 double t=FrontClock;
 // Bowed leading edge with two banks of rising dust, at different depths.
 for(int layer=1;layer>=0;--layer){
  double faceX=FrontX-layer*4600;
  double fade=(WindFilm?1.:FMath::SmoothStep(0.,2.8,t))*(1-FMath::SmoothStep(-5600.,-1800.,faceX-eye.X));
  if(!Dust)fade*=Storm;
  if(fade<.005)continue;
  for(int i=0;i<=420;i++)for(int j=0;j<=32;j++){
   double y=(i-210)*423.,f=j/32.;
   double swell=1.6*FMath::PerlinNoise2D(FVector2D(.00026*y+7*layer,.087*t))+
    .48*FMath::PerlinNoise2D(FVector2D(.00095*y+.04*t,.12*t+1.6*f));
   double x=faceX-3020*f*f+308*swell+184*sin(13*f-.82*t+swell);
   int k=verts.Add(V(x,FrontY+y,-3850+f*(19500+layer*2200+1560*swell)));
   norm.Add(V(1,0,0));colors.Add(FColor(255,255,255,uint8(255*fade)));
   uv.Add(FVector2D(y/10500.+.011*t+7*layer,(f-.15)*1.6-.015*sin(.42*t+swell)));
   if(i&&j)tri.Append({k-34,k-1,k,k-34,k,k-33});
  }
 }
 if(verts.IsEmpty())FrontMesh->ClearAllMeshSections();
 else FrontMesh->CreateMeshSection(0,verts,tri,norm,uv,colors,{},false);
 verts.Reset();norm.Reset();uv.Reset();colors.Reset();tri.Reset();
 auto wisp=[&](V anchor,V dir,double size,double alpha,FColor color){
  V side=V::CrossProduct(dir,eye-anchor).GetSafeNormal()*size;
  if(side.IsNearlyZero()||alpha<1)return;
  int p=verts.Num();
  verts.Append({anchor-dir-side,anchor+dir-side,anchor+dir+side,anchor-dir+side});
  tri.Append({p,p+1,p+2,p,p+2,p+3});
  uv.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(1,1),FVector2D(0,1)});
  color.A=uint8(FMath::Min(255.,alpha));
  for(int j=0;j<4;j++){norm.Add(V::UpVector);colors.Add(color);}
 };
 // Dust sheets roll in front of the opaque bank.
 if(FMath::Abs(eye.X-FrontX)<42000){
  FRandomStream random(6817);
  for(int j=0;j<145;j++){
   double radius=random.FRandRange(920,3510),a=.39*t+random.FRandRange(-PI,PI);
   V p(FrontX+1140+radius*cos(a),FrontY+random.FRandRange(-22000,22000),radius*(.71+.68*sin(a)));
   double opacity=Storm*(1-FMath::SmoothStep(-4600.,-1200.,p.X-eye.X));
   wisp(p,V(0,radius*1.6,0),radius*1.4,opacity*186,FColor(125,77,41));
  }
 }
 // Reproducible saltating specks follow ballistic arcs in a camera-local
 // sampling window; their world trajectories are independent of camera motion.
 if(local>.01&&eye.Z-FloorAt(eye)<3800){
  FRandomStream random(733);
  auto wrap=[](double x,double span){return x-span*floor(x/span+.5);};
  for(int n=0;n<2500;n++){
   bool sheet=n<286;
   double radius=sheet?1710:268;
   double period=random.FRandRange(.13,.41),speed=random.FRandRange(330,930);
   double phase=t/period+random.FRand();
   phase-=floor(phase);
   double x=wrap(random.FRandRange(-radius,radius)+speed*t-eye.X,2*radius);
   double y=wrap(random.FRandRange(-radius,radius)+44*t-eye.Y,2*radius);
   V p(eye.X+x,eye.Y+y,0);
   double lift=490.5*period*period*phase*(1-phase);
   p.Z=FloorAt(p)+lift+(sheet?random.FRandRange(7,86):.24);
   double edge=1-FMath::SmoothStep(.72*radius,radius,FMath::Max(FMath::Abs(x),FMath::Abs(y)));
   double weight=local*edge*FMath::Clamp((Shear-.245)*2.1,0.,1.);
   if(sheet)wisp(p,V(220,14,9*sin(t*2+n)),random.FRandRange(12,61),64*weight,FColor(157,111,70));
   else wisp(p,V(speed,44,981*period*(.5-phase))*.0038,.18,136*weight,FColor(145,99,59));
  }
 }
 if(verts.IsEmpty())Streaks->ClearAllMeshSections();
 else Streaks->CreateMeshSection(0,verts,tri,norm,uv,colors,{},false);
}
void ABasinPilot::WatchWind(double t){
 auto look=[&](V at,V aim,double lens){
  Eye->SetFieldOfView(lens);
  Eye->SetWorldLocationAndRotation(at,(aim-at).Rotation());
 };
 auto close=[&](){
  // Same world pose in all three stages, even after the surface moves.
  V focus(4900,-10,RestZ[Trail::at(400,176)]);
  look(focus+V(31,51,81),focus,52);
 };
 if(t<4.2)look(V(2260-231*t,-1470,536-42*t),V(-530,0,325+161*t),76);
 else if(t<7.4)close();
 else if(t<10.7)look(V(7710,-5410,2590+210*(t-7)),V(-4900,0,3180),74);
 else if(t<14.5)look(V(1880,-1180+170*(t-10.7),443),V(0,0,211),69);
 else if(t<17.3)look(V(5380,15,144),V(4890,-45,72),74);
 else if(t<20.8)close();
 else if(t<24.7)look(V(1730,-881,305),V(0,0,184),58);
 else if(t<28.7)look(V(5890,14,290),V(6220,155,307),67);
 else if(t<32.3)look(V(4500,-66,75),V(4920,0,100),70);
 else if(t<36.4)close();
 else if(t<39.4)look(V(5400,-78,157),V(4400,0,10),59);
 else look(V(3440-344*(t-39),765,950+547*(t-39)),V(-1210,0,390),72);
}
