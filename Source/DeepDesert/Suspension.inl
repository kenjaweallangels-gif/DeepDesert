void ABasinPilot::RefreshPad(int pad,bool first){
 using namespace ShoeBed;
 auto& bed=Pads[pad];
 TArray<V> verts,norm;TArray<FColor> tints;TArray<int32> tri;
 verts.Reserve(n*n);norm.Reserve(n*n);tints.Reserve(n*n);
 if(first)tri.Reserve(6*(n-1)*(n-1));
 double cx=centre(pad),cy=Barchan::mid;
 for(int j=0;j<n;j++)for(int i=0;i<n;i++){
  double x=cx+i*dx-radius,y=cy+j*dx-radius;
  int k=verts.Add(V(x,y,Crescent.read(x,y)+bed.z[i+j*n]));
  double down=FMath::SmoothStep(.04,4.,-double(bed.z[k]));
  double ridge=FMath::SmoothStep(.03,1.9,double(bed.z[k]));
  double diff=Crescent.read(x,y)-Crescent.rest[Barchan::index(
    FMath::RoundToInt((x-Barchan::west)/Barchan::pitch),
    FMath::RoundToInt((y-Barchan::south)/Barchan::pitch))];
  double bare=FMath::SmoothStep(.3,11.,-diff);
  double lee=FMath::SmoothStep(0.,8.,diff);
  tints.Add(FColor(255-53*bare-59*down-3*ridge,255-77*bare-10*lee-77*down-18*ridge,255-85*bare-22*lee-75*down-34*ridge));
  if(first&&i&&j)tri.Append({k-n-1,k-1,k,k-n-1,k,k-n});
 }
 for(int j=0;j<n;j++)for(int i=0;i<n;i++){
  int k=i+j*n;
  if(i==0||j==0||i==n-1||j==n-1){
   double x=verts[k].X,y=verts[k].Y,p=Barchan::pitch;
   norm.Add(V(Crescent.read(x-p,y)-Crescent.read(x+p,y),Crescent.read(x,y-p)-Crescent.read(x,y+p),2*p).GetSafeNormal());
  }else norm.Add(V(verts[k-1].Z-verts[k+1].Z,verts[k-n].Z-verts[k+n].Z,2*dx).GetSafeNormal());
 }
 if(first){
  DuneSheet->CreateMeshSection(40+pad,verts,tri,norm,{},tints,{},false);
  DuneSheet->SetMaterial(40+pad,DuneSheet->GetMaterial(0));
 }else DuneSheet->UpdateMeshSection(40+pad,verts,norm,{},tints,{});
 bed.dirty=false;
}

void ABasinPilot::ServiceGear(double dt,double agl){
 bool up=Struts.command(agl*.01,Velocity.Size2D()*.01,Velocity.Z*.01);
 Retraction=FMath::FInterpConstantTo(Retraction,up?1.:0.,dt,1.3);
 double fold=Retraction*Retraction*(3-2*Retraction);
 R attitude=Ship->GetComponentRotation();
 if(!Flying){attitude.Pitch=0;attitude.Roll=0;}
 V forward=R(0,attitude.Yaw,0).Vector(),side(-forward.Y,forward.X,0);
 bool loaded=Retraction<.02&&agl<18.01&&Velocity.Z<5.&&Velocity.Size2D()<320;
 std::array<double,4> levels{};
 double ground=FloorAt(Craft);
 double maxStrut=.0;
 if(loaded){
  for(int i=0;i<4;i++){
   V at=Craft+100.*(forward*Oleo::forward(i)+side*Oleo::lateral(i));
   // Use three stations under each load-bearing runner.
   double z=.5*FloorAt(at)+.25*(FloorAt(at-forward*44)+FloorAt(at+forward*44));
   levels[i]=FMath::Clamp(.01*(z-ground),-.32,.32);
  }
  if(!Struts.active){
   Struts.active=true;
   Struts.h=LastApproach<-.1?Oleo::droop:0.;
   Struts.v=FMath::Min(0.,LastApproach);
   Struts.trim=Struts.list=Struts.r=Struts.p=0;
   Struts.peak=Struts.loss=0;
   if(LastApproach<-.1){
    Knock=FMath::Clamp(-LastApproach*.5,0.,1.);Touches++;
   }
  }else Struts.h+=FMath::Clamp((LastSupport-ground)*.01,-.065,.065);
  LastSupport=ground;
  double before=Struts.loss;
  Struts.step(dt,levels);
  Hiss=FMath::Max(Hiss,FMath::Clamp((Struts.loss-before)*.0004,0.,1.));
  attitude.Pitch=FMath::RadiansToDegrees(FMath::Atan(Struts.trim));
  attitude.Roll=-FMath::RadiansToDegrees(FMath::Atan(Struts.list));
  Ship->SetWorldLocationAndRotation(V(Craft.X,Craft.Y,ground+172+100*Struts.h),attitude);
 }else{
  Struts.active=false;Struts.grounded=0;
  LastApproach=Velocity.Z*.01;
 }
 for(int i=0;i<4;i++){
  double s=i<2?-1.:1.,t=i%2?1.:-1.;
  V hub(t*205,s*86,-40);
  V ankle(t*(278-86*fold),s*(159-94*fold),-172+153*fold);
  V drag(t*329,s*86,-30);
  double compression=0;
  if(loaded){
   compression=Struts.compression[i]*100;
   auto at=Ship->GetComponentTransform().TransformPosition(ankle+V(0,0,compression));
   int pad=ShoeBed::which(at.X,at.Y);
   if(pad>=0)Pads[pad].press(at.X-ShoeBed::centre(pad),at.Y-Barchan::mid,forward.X,forward.Y,Struts.reaction[i],dt);
  }else if(agl<22&&Retraction<.01)compression=FMath::Max(0.,18.-agl);
  ankle.Z+=compression;
  maxStrut=FMath::Max(maxStrut,compression);
  SkidPods[i]->SetRelativeLocation(ankle);
  V axis=ankle-hub;
  Actuators[i]->SetRelativeLocationAndRotation(hub,FRotationMatrix::MakeFromZ(axis).Rotator());
  Actuators[i]->SetRelativeScale3D(V(1,1,axis.Size()));
  Braces[i]->SetRelativeLocationAndRotation(.5*(drag+ankle),FRotationMatrix::MakeFromZ(ankle-drag).Rotator());
  Braces[i]->SetRelativeScale3D(V(.078,.078,(ankle-drag).Size()*.01));
 }
 if((CrescentFilm||(!Film&&FParse::Param(FCommandLine::Get(),TEXT("ControlLog"))))&&
   Barchan::inside(Craft.X,Craft.Y)&&(loaded||int(Time*5)!=int((Time-dt)*5))){
  UE_LOG(LogTemp,Display,TEXT("OLEO t=%.3f x=%.1f agl=%.2f gear=%.3f contacts=%d hits=%d peak=%.1f loss=%.1f stroke=%.3f hull=%.3f pitA=%.3f pitB=%.3f pack=%.6f rim=%.6f balance=%.10f"),
    Time,Craft.X,agl,Retraction,Struts.grounded,Touches,Struts.peak,Struts.loss,maxStrut,Ship->GetComponentLocation().Z-ground-172,Pads[0].depth,Pads[1].depth,
    Pads[0].packed+Pads[1].packed,Pads[0].berm+Pads[1].berm,Pads[0].error()+Pads[1].error());
 }
}
