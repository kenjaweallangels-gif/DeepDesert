namespace Survey {
 V pin(V mast,int strip){return mast+V(0,strip?10.:-10.,strip?180.:260.);}
 double link(int strip){return strip?4.1:6.25;}
}
void ABasinPilot::StartWind(){
 WestDir=1;WestGust=false;WestTicks=0;PrintIndex=-1;
 WestClock=WestFlow=CupRate=CupTurn=WestCarry=StepClock=WestPacked=WestSound=0;
 Apron.reset();Blown.Reset();DuneSeed.Reset();
 for(int s=0;s<2;s++)for(int k=0;k<=32;k++){
  V p=Survey::pin(Mast,s)-V(0,0,k*Survey::link(s));Web[s][k]={p,p};
 }
 Cups->SetRelativeRotation(R::ZeroRotator);
 WindCloth(0);
}
void ABasinPilot::WindCloth(double dt){
 // Position based links. Move only the loose end of a tethered pair.
 constexpr double h=1./120;
 WestCarry+=dt;
 while(WestCarry+1.e-10>=h){
  WestClock+=h;WestCarry-=h;
  double target=WestGust?WestDir*(16.2+1.6*sin(WestClock*1.6)+1.2*sin(WestClock*3.1)):0.;
  WestFlow+=(target-WestFlow)*(1-exp(-h*1.81));
  // Cup rotor responds to speed, not the sign of the horizontal velocity.
  CupRate+=(FMath::Max(0.,FMath::Abs(WestFlow)-.62)*.31/.35-CupRate)*(1-exp(-h*2.7));
  CupTurn=FMath::Fmod(CupTurn+CupRate*h,UE_DOUBLE_TWO_PI);
  for(int s=0;s<2;s++){
   WebNode* nodes=Web[s];double len=Survey::link(s);
   for(int k=1;k<=32;k++){
    auto& node=nodes[k];
    double t=WestClock*12.-k*.53+s*2.2;
    V flow(WestFlow*100,FMath::Abs(WestFlow)*12*sin(t),WestFlow*(23*cos(1.71*t)+13*sin(.6*t)));
    V vel=(node.p-node.prev)/h;
    V dx=flow-vel;
    V accel=dx*(.0028*dx.Size())+V(0,0,-981);
    node.prev=node.p;
    node.p+=vel*h*.985+accel*(h*h);
   }
   for(int pass=0;pass<26;pass++)for(int i=1;i<=32;i++){
    int k=pass%2?33-i:i;
    V d=nodes[k].p-nodes[k-1].p;
    V excess=d*(1.-len/FMath::Max(.001,d.Size()));
    nodes[k].p-=excess*(k==1?1.:.5);
    if(k>1)nodes[k-1].p+=excess*.5;
    V offset=nodes[k].p-Mast;
    if(offset.Size2D()<9)nodes[k].p.Y=Mast.Y+(s?10:-10);
   }
   // Remove residual elongation from the iterative solve without adding
   // velocity. The strip stays within its cut length even in a reversal.
   for(int k=1;k<=32;k++){
    V d=nodes[k].p-nodes[k-1].p;
    V fix=d.GetSafeNormal()*len-d;
    nodes[k].p+=fix;nodes[k].prev+=fix;
   }
  }
 }
 Cups->SetRelativeRotation(R(0,FMath::RadiansToDegrees(CupTurn),0));
 TArray<V> verts,norm;TArray<int32> tri;TArray<FVector2D> uv;TArray<FColor> tint;
 for(int s=0;s<2;s++){
  V span(0,1,0);
  for(int k=0;k<=32;k++){
   double u=k/32.;
   V tangent=(Web[s][FMath::Min(32,k+1)].p-Web[s][FMath::Max(k-1,0)].p).GetSafeNormal();
   V widthDir(-tangent.Z,.24,tangent.X);
   span=(widthDir-tangent*widthDir.Dot(tangent)).GetSafeNormal();
   double twist=42*sin(u*8-WestClock*6+s)*FMath::Min(1.,FMath::Abs(WestFlow)*.09)*u;
   V cross=span.RotateAngleAxis(twist,tangent);
   V n=V::CrossProduct(tangent,cross).GetSafeNormal();
   for(int j=0;j<=8;j++){
    double v=(j-4)*.25;
    V p=Web[s][k].p+cross*v*(s?8.7:13.9)*(1-.32*u)+n*(.53*sin(v*6.2+u*5)+.22*sin(14*v));
    if(k>=31)p+=tangent*(sin(j*3.98)*2.1-.68*(4-FMath::Abs(j-4)))*(k-30);
    bool stripe=(k>=4&&k<=6)||(k>=25&&k<=27);
    FColor color=stripe?FColor(51,36,23):s?FColor(230,194,122):FColor(189,59,17);
    for(int face=0;face<2;face++){
     int b=verts.Add(p+n*(face?-.065:.065));
     norm.Add(face?-n:n);uv.Add(FVector2D(u,.5+.5*v));tint.Add(color);
     if(k&&j){
      if(face)tri.Append({b-20,b-2,b,b-20,b,b-18});
      else tri.Append({b-20,b,b-2,b-20,b-18,b});
     }
    }
   }
  }
 }
 if(!Pennants->GetNumSections())Pennants->CreateMeshSection(0,verts,tri,norm,uv,tint,{},false);
 else Pennants->UpdateMeshSection(0,verts,norm,uv,tint,{});
}

void ABasinPilot::StepApron(double dt){
 if(!WestGust&&FMath::Abs(WestFlow)<.01&&CupRate<.01&&Blown.IsEmpty()&&WestClock>4.)return;
 WindCloth(dt);
 constexpr double period=.125;
 StepClock+=dt;
 bool updated=false;
 while(StepClock+1.e-9>=period){
  StepClock-=period;
  if(FMath::Abs(WestFlow)<4)continue;
  updated=true;WestTicks++;
  auto sample=[&](int i,int j,int x,int y,float f){
   if(DuneSeed.FRand()>.037||f<.003)return;
   auto pt=[&](int a,int b){return V(Hollow::X+a*Hollow::Step,Hollow::Cy+(b-Leeward::mid)*Hollow::Step,FineZ[Hollow::id(a,b+360)]+.45);};
   Blown.Add({pt(i,j),pt(x,y),WestClock+DuneSeed.FRand()*period,
    DuneSeed.FRandRange(.096,.235),DuneSeed.FRand(),FMath::Min(1.,f*9.)});
  };
  Apron.step(FineZ.GetData()+360,Hollow::NY+1,WestFlow,period,sample);
 }
 if(updated)ShelterFloor(false,-3,0);
}
void ABasinPilot::ShowApron(){
 V eye=Eye->GetComponentLocation();
 WestSound=FMath::Min(1.,FMath::Abs(WestFlow)/18.)*(1-FMath::SmoothStep(540.,3600.,V::Dist2D(eye,Mast)));
 TArray<V> verts,norm;TArray<int32> tri;TArray<FVector2D> uv;TArray<FColor> tint;
 for(int k=Blown.Num()-1;k>=0;k--){
  const Hop& h=Blown[k];
  double age=(WestClock-h.start)/h.duration;
  if(age>1){Blown.RemoveAtSwap(k);continue;}
  if(age<0||WestSound<=0)continue;
  bool haze=h.peak>.958;
  V a=FMath::Lerp(h.from,h.to,age);
  double lift=(haze?4.:1.)*490.5*h.duration*h.duration;
  a.Z+=lift*age*(1.-age);
  if(a.Z<=HollowHeight(a))continue;
  V vel=(h.to-h.from+V(0,0,lift*(1.-2*age)))/h.duration;
  V dx=haze?V(28,0,3):vel*.007;
  V dy=V::CrossProduct(dx,eye-a).GetSafeNormal()*(haze?12.:.27);
  int b=verts.Num();
  verts.Append({a-dx-dy,a+dx-dy,a+dx+dy,a-dx+dy});
  tri.Append({b,b+1,b+2,b,b+2,b+3});
  uv.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(1,1),FVector2D(0,1)});
  FColor color(136,87,41,uint8(h.alpha*(haze?37.:196.)*sin(age*UE_DOUBLE_PI)));
  for(int j=0;j<4;j++){norm.Add(V::UpVector);tint.Add(color);}
 }
 if(verts.Num())GroundDrift->CreateMeshSection(0,verts,tri,norm,uv,tint,{},false);
 else if(GroundDrift->GetNumSections())GroundDrift->ClearAllMeshSections();
}
void ABasinPilot::WatchLeeward(double t){
 auto bed=[&](double x,double y,double z){
  V p(x,Hollow::Cy+y,0);p.Z=FloorAt(p)+z;return p;
 };
 auto shot=[&](V at,V aim,double lens){
  at.Z=FMath::Max(at.Z,FloorAt(at)+7.5);
  Eye->SetFieldOfView(lens);
  Eye->SetWorldLocationAndRotation(at,(aim-at).Rotation());
 };
 auto trace=[&](){
  V contact(-3222,Hollow::Cy+10,0);
  contact.Z=FineRest[Hollow::id(261,483)];
  shot(contact+V(-24,43,78),contact,57);
 };
 if(t<5)shot(bed(-3880+99*t,170-26*t,72+19*t),Mast+V(92,88,154),62);
 else if(t<9)trace();
 else if(t<13.7)shot(Mast+V(-155+46*(t-9),359,210),Mast+V(42,0,202),64);
 else if(t<17.5)shot(bed(-3524+58*(t-13.7),39,14),bed(-3082,98,28),58);
 else if(t<21.5)shot(bed(-3090+7*(t-17.5),26,158-11*(t-17.5)),bed(-3213,138,14),61);
 else if(t<26.7)trace();
 else if(t<31.4)shot(Mast+V(97-35*(t-26.7),401,163+18*(t-26.7)),Mast+V(-17,0,196),66);
 else if(t<35.5)shot(bed(-3047,17,29+21*(t-31.4)),bed(-3290,129,20),58);
 else if(t<38)shot(bed(-3450+24*(t-35.5),51,161),bed(-3349,137,10),66);
 else shot(bed(-2811-250*(t-38),105+57*(t-38),191+117*(t-38)),bed(-3240,-77,65),79);
}
void ABasinPilot::MeasureApron(){
 double delta=0,west=0,east=0,depth=0,wing=0;
 for(int i=0;i<Leeward::W;i++)for(int j=360;j<=600;j++){
  int k=Hollow::id(i,j);
  double dh=FineZ[k]-FineRest[k];delta+=dh;
  double x=Hollow::X+i*Hollow::Step+3278,y=(j-480)*Hollow::Step-136;
  if(FMath::Abs(y)<58&&FMath::Abs(x)>45&&FMath::Abs(x)<152){
   if(x>0)east+=dh;else west+=dh;
  }
  if(FMath::Abs(x)<155&&FMath::Abs(y)<65)wing=FMath::Max(wing,dh);
 }
 if(PrintIndex>=0)for(int i=-3;i<=3;i++)for(int j=-1;j<=1;j++){
  int key=PrintIndex+i*(Hollow::NY+1)+j;
  depth=FMath::Max(depth,double(FineRest[key]-FineZ[key]));
 }
 double elongation=0;
 for(int s=0;s<2;s++)for(int k=1;k<=32;k++)
  elongation=FMath::Max(elongation,FMath::Abs(V::Distance(Web[s][k].p,Web[s][k-1].p)-Survey::link(s)));
 V tip=Web[0][32].p-Survey::pin(Mast,0);
 V eyePos=Eye->GetComponentLocation();
 UE_LOG(LogTemp,Display,TEXT("LEE t=%.3f on=%d dir=%d speed=%.3f rate=%.3f tip=%.2f down=%.2f steps=%d stamp=%d depth=%.4f moved=%.4f west=%.4f east=%.4f max=%.4f error=%.7f net=%.6f grains=%d cam=%.2f stretch=%.6f"),Time,int(WestGust),WestDir,WestFlow,CupRate,tip.X,-tip.Z,HollowSteps,PrintIndex,depth,Apron.moved,west*Leeward::litres,east*Leeward::litres,wing,Apron.error,delta*Leeward::litres+WestPacked,Blown.Num(),eyePos.Z-FloorAt(eyePos),elongation);
}
