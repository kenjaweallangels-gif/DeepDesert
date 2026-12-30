void ABasinPilot::FieldReset(){
 FaultLayer.clear();
 for(auto& s:Pickups)s.clear();
 for(auto& p:Sensors31)p->SetVisibility(false,true);
 SurveyDesk->SetVisibility(false,true);Slides31.Reset();SpraySeed31.Reset();
 if(SlideVeil->GetNumSections())SlideVeil->ClearAllMeshSections();
 SlideGain=Alert31=0;FieldMode=FieldView=false;
 for(int tile=0;tile<Quake->GetNumSections();tile++)Quake->SetMaterial(tile,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M42_Dune19.M42_Dune19")));
}
void ABasinPilot::AtSurvey(){
 FieldReset();
 FieldMode=true;LastSlideFrame=-1;FailureDebt=0;
 FaultLayer.setup([&](double x,double y){return .01*Sand(x*100,y*100);});
 for(int tile=0;tile<Quake->GetNumSections();tile++)Quake->SetMaterial(tile,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M42_Sediment19.M42_Sediment19")));
 SurveyDesk->SetVisibility(true,true);
 for(auto& p:Sensors31)p->SetVisibility(true,true);
 // Frame the actual recorder from eye level on the sloping lee side.
 // Leave a margin for the open guide, without overriding free look.
 V desk=SurveyDesk->GetComponentLocation();
 Pos=desk+V(-16,-369,0);
 Pos.Z=FloorAt(Pos)+175.;
 R sight=(desk+V(-16,-42,146)-Pos).Rotation();
 Pitch=sight.Pitch;Heading=sight.Yaw-(HandbookOpen?13.5:0.);
 UE_LOG(LogTemp,Display,TEXT("SURVEY aim eye=%.2f trace=%.2f pitch=%.2f"),Pos.Z,desk.Z+146.,Pitch);
 Station=0;Flying=Director=LiftCamera=false;
 UE_LOG(LogTemp,Display,TEXT("SURVEY entry t=%.3f"),Time);
}
void ABasinPilot::Seismograph(double dt,double target){
 if(!FieldMode)return;
 for(int n=0;n<3;n++){
  double y=-133+n*39.,x=target+Fault::axis(y);
  V a(100*x,100*y,0);a.Z=FloorAt(a);
  Sensors31[n]->SetWorldLocation(a);
  double gx=FloorAt(a+V(47,0,0))-FloorAt(a-V(47,0,0));
  double gy=FloorAt(a+V(0,47,0))-FloorAt(a-V(0,47,0));
  Sensors31[n]->SetWorldRotation(FRotationMatrix::MakeFromZ(V(-gx,-gy,94)).Rotator());
  auto& r=Pickups[n];
  r.advance(dt,FaultLayer.read(x,y));
  TArray<V> verts,norm;TArray<int32> ids;
  TArray<FColor> tints;
  for(int j=0;j<Fault::Receiver::n;j++){
   double v=r.trace[(j+r.cursor)%Fault::Receiver::n];
   double h=10.4*tanh(1.7*v),z=124+26*n+h;
   int k=verts.Add(V(-90+j*144./255.,-42.56,z-.47));
   verts.Add(V(-90+j*144./255.,-42.56,z+.47));norm.Append({V(0,-1,0),V(0,-1,0)});
   tints.Append({FColor::White,FColor::White});
   if(j)ids.Append({k-2,k-1,k,k-1,k+1,k});
  }
  if(Oscillograms[n]->GetNumSections()==0)Oscillograms[n]->CreateMeshSection(0,verts,ids,norm,{},tints,{},false);
  else Oscillograms[n]->UpdateMeshSection(0,verts,norm,{},tints,{});
 }
 double peak=FMath::Max3(Pickups[0].amplitude,Pickups[1].amplitude,Pickups[2].amplitude);
 Alert31=FMath::Clamp(peak*3.,0.,1.);
 SlideGain=FMath::Clamp(sqrt(FaultLayer.rate/14000.),0.,1.);
 if(int(Time*10)!=int((Time-dt)*10)){
  TraceLabel->SetText(FText::FromString(FString::Printf(TEXT("V  %04d mm/s   %s"),FMath::RoundToInt(1000*peak),Attack<0?TEXT("READY"):Attack<10?TEXT("WAVE"):Attack<27?TEXT("EVAC"):TEXT("DECAY"))));
 }
}
void ABasinPilot::Avalanche31(double dt){
 if(!FieldMode)return;
 auto& field=FaultLayer;
 if(Attack>=0&&Attack<33.2&&field.rate>.1&&LastSlideFrame!=field.frames){
  LastSlideFrame=field.frames;
  int cx=FMath::RoundToInt((Impact*.01-Fault::left)/Fault::dx);
  for(int j=8;j<Fault::ny-8;j+=2)for(int i=FMath::Max(4,cx-93);i<=FMath::Min(Fault::nx-5,cx+93);i+=2){
   int k=i+j*Fault::nx;
   double q=field.stress[k];
   if(q<.016||SpraySeed31.FRand()>FMath::Min(.49,q*1.1))continue;
   double x=100*Fault::x(i),y=100*Fault::y(j);
   V p(x,y,0);p.Z=FloorAt(p)+6;
   V velocity((field.ux[k]+field.ux[k-1])*50,(field.uy[k]+field.uy[k-Fault::nx])*50,0);
   bool mist=SpraySeed31.FRand()<.14;
   double scale=mist?SpraySeed31.FRandRange(120,395):SpraySeed31.FRandRange(1.9,6.4);
   double life=mist?SpraySeed31.FRandRange(.76,1.52):SpraySeed31.FRandRange(.20,.57);
   velocity.Z=mist?SpraySeed31.FRandRange(164,512):life*490.5;
   Slides31.Add({p,velocity,scale,life,0.,mist});
  }
 }
 TArray<V> verts,norm;TArray<int32> ids;TArray<FVector2D> uv;TArray<FColor> tints;
 V eye=Eye->GetComponentLocation();
 for(int i=Slides31.Num()-1;i>=0;i--){
  auto& p=Slides31[i];p.age+=dt;
  double u=p.age/p.life;
  if(u>=1){Slides31.RemoveAtSwap(i);continue;}
  V a=p.origin+p.v*p.age;
  if(!p.mist)a.Z-=490.5*p.age*p.age;
  else a+=V(223,32,-35)*p.age;
  if(a.Z<FloorAt(a)-4.){Slides31.RemoveAtSwap(i);continue;}
  V forward=(eye-a).GetSafeNormal();
  V side=V::CrossProduct(forward,V::UpVector).GetSafeNormal()*p.size;
  V along=V::CrossProduct(side,forward);
  if(!p.mist)along=p.v.GetSafeNormal()*p.size*2.7;
  int b=verts.Num();
  verts.Append({a-side-along,a-side+along,a+side+along,a+side-along});
  ids.Append({b,b+1,b+2,b,b+2,b+3});
  uv.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(1,1),FVector2D(0,1)});
  double f=4*u*(1-u);
  FColor color=p.mist?FColor(106,73,49,uint8(27*f)):FColor(93,56,28,uint8(192*f));
  for(int j=0;j<4;j++){norm.Add(V::UpVector);tints.Add(color);}
 }
 if(verts.Num())SlideVeil->CreateMeshSection(0,verts,ids,norm,uv,tints,{},false);
 else if(SlideVeil->GetNumSections())SlideVeil->ClearAllMeshSections();
 if((FaultFilm||FParse::Param(FCommandLine::Get(),TEXT("ControlLog")))&&int(Time*5)!=int((Time-dt)*5)){
  UE_LOG(LogTemp,Display,TEXT("FAULT t=%.3f clock=%.3f a=%.5f b=%.5f c=%.5f rate=%.3f transport=%.4f fallen=%.5f error=%.9f spray=%d pads=%d released=%d contacts=%d visible=%d worm=%d watch=%d cam=%.1f"),
  Time,Attack,Pickups[0].amplitude,Pickups[1].amplitude,Pickups[2].amplitude,field.rate,field.transport,field.lost,field.error(),Slides31.Num(),Bearing,Released,BiteCount,int(Rig->IsVisible()),int(Maw->IsVisible()),int(FieldView),eye.Z-FloorAt(eye));
 }
}
void ABasinPilot::WatchFault(double t,V q){
 V desk=SurveyDesk->GetComponentLocation();
 V base(Impact>0?Impact:16940.,0,0);
 auto take=[&](V at,V target,double lens){
  at.Z=FMath::Max(at.Z,FloorAt(at)+95.);
  Eye->SetFieldOfView(lens);
  Eye->SetWorldLocationAndRotation(at,(target-at).Rotation());
 };
 auto shot=[&](V at,V target,double lens){take(base+at,base+target,lens);};
 if(t<4.2){
  // Track the end of the cutting drum at ground level.
  take(q+V(3670,-3110+371*t,203+166*t),q+V(1530,-777,531),66.);
 }else if(t<7.2){
  double u=t-4.2;
  take(q+V(-4270-310*u,-4120,2890+640*u),q+V(-660,0,544),68);
 }else if(t<9.5){
  V stake=Sensors31[0]->GetComponentLocation();
  take(stake+V(1250-227*(t-7.2),932,330),stake+V(-106,-615,86),73);
 }else if(t<12.5){
  take(desk+V(68-42*(t-9.5),-219,185),desk+V(-10,-40,146),62);
 }else if(t<15.2){
  V stake=Sensors31[2]->GetComponentLocation();
  take(stake+V(-3307+391*(t-12.5),-1564,2362),q+V(0,-2678,316),69);
 }else if(t<17.45){
  take(q+V(5380,3210,560),q+V(100,402,780),59);
 }else if(t<19.7){
  auto cab=Rig->GetComponentTransform();
  take(cab.TransformPosition(V(1348,-3081,2265)),cab.TransformPosition(V(1030,95,478)),74.);
 }else if(t<22.3){
  shot(V(-7530,-3880,3880+970*(t-19.7)),V(-430,0,-580),63);
 }else if(t<25.5){
  double u=t-22.3;
  shot(V(-2670+1650*u,1017,5910+1462*u),V(0,0,-1550+506*u),74.);
 }else if(t<28.8){
  double u=t-25.5;
  shot(V(8980,6420-2280*u,7390+850*u),V(0,0,2220+720*u),73.);
 }else if(t<32.3){
  double u=t-28.8;
  shot(V(-8760,7150-2350*u,631+740*u),V(0,0,4160-443*u),65.);
 }else if(t<36.4){
  double u=t-32.3;
  shot(V(6430-1526*u,-9770,8210-721*u),V(0,0,3210-926*u),68.);
 }else if(t<39.4){
  double u=t-36.4;
  shot(V(-4820,-2697+732*u,1136),V(-1819,884,-674),76.);
 }else{
  double u=t-39.4;
  shot(V(-3180+1400*u,-11630+710*u,4980+1870*u),V(0,0,-310),71.);
 }
}
