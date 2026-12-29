namespace Gantry32 {
 const V Origin(18200,6890,1660);
 const R Direction(0,-90,0);
 V point(V local){return Origin+Direction.RotateVector(local);}
 V local(V p){return Direction.UnrotateVector(p-Origin);}
 void constrain(V was,V& p){
  p.X=FMath::Clamp(p.X,-369.,131.);
  p.Y=FMath::Clamp(p.Y,-506.,506.);
  if(p.X>-78&&FMath::Abs(p.Y)<144){
   if(FMath::Abs(was.Y)>=144)p.Y=FMath::Sign(was.Y)*144;
   else p.X=-78;
  }
 }
}
void ABasinPilot::BuildStation(){
 if(Deck32)return;
 auto add=[&]<typename T>(USceneComponent* parent){
  auto* p=NewObject<T>(this);p->SetupAttachment(parent);
  p->SetMobility(EComponentMobility::Movable);p->RegisterComponent();return p;
 };
 Deck32=add.operator()<USceneComponent>(RootComponent);
 Deck32->SetWorldLocationAndRotation(Gantry32::Origin,Gantry32::Direction);
 auto* fabric=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Canvas32.Canvas32"));
 auto* glove=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Rubber32.Rubber32"));
 auto* visor=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Mask32.Mask32"));
 auto* orange=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Cuff32.Cuff32"));
 auto* metal=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Patina30.Patina30"));
 auto* iron=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Graphite.Graphite"));
 auto* steel=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Titanium.Titanium"));
 auto* paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Ochre.Ochre"));
 auto* ceramic=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Ceramic.Ceramic"));
 auto* hot=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Ember30.Ember30"));
 auto* cool=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Ice30.Ice30"));
 auto* box=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 auto* drum=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
 auto* sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
 auto part=[&](USceneComponent* parent,UStaticMesh* mesh,UMaterialInterface* finish,V at,V size,R rot=R::ZeroRotator){
  auto* p=add.operator()<UStaticMeshComponent>(parent);
  p->SetStaticMesh(mesh);p->SetMaterial(0,finish);p->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  p->SetRelativeLocationAndRotation(at,rot);p->SetRelativeScale3D(size*.01);return p;
 };
 auto rod=[&](USceneComponent* parent,UMaterialInterface* finish,V a,V b,double dia){
  return part(parent,drum,finish,.5*(a+b),V(dia,dia,(b-a).Size()),FRotationMatrix::MakeFromZ(b-a).Rotator());
 };
 // Cross-sections are sampled in centimetres. Gathered material around
 // elbows, cuffs and boot tops is real geometry with metre-scale UVs.
 struct Ring32 {double z,rx,ry,cx,cy;};
 auto loft=[&](USceneComponent* parent,UMaterialInterface* finish,std::initializer_list<Ring32> cuts,double wrinkles){
  auto* skin=add.operator()<UProceduralMeshComponent>(parent);
  skin->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  TArray<V> verts,norm;TArray<FVector2D> uv;TArray<int32> ids;
  TArray<FColor> tints;TArray<FProcMeshTangent> basis;
  constexpr int w=49;
  int row=0;
  auto slice=[&](Ring32 r){
   for(int i=0;i<w;i++){
    double a=UE_DOUBLE_TWO_PI*i/(w-1),z=r.z;
    double wave=sin(1.33*z+2.52*cos(2*a+.157*z))+.49*sin(.91*z+2.94*sin(3*a+.25*z))+.32*cos(9*a+.69*z);
    double fold=wrinkles*(.49*wave+.34*sin(6*a+.19*z));
    int k=verts.Add(V(r.cx+(r.rx+fold)*cos(a),r.cy+(r.ry+fold)*sin(a),z));
    uv.Add(FVector2D(.125*4.*i/(w-1),.01*z));
    double light=FMath::Clamp(243.+17*fold,163.,255.);
    tints.Add(FColor(light,light,light));
    if(row&&i)ids.Append({k-w-1,k-1,k,k-w-1,k,k-w});
   }
   ++row;
  };
  auto start=*cuts.begin();slice(start);
  for(auto it=cuts.begin()+1;it!=cuts.end();++it){
   auto end=*it;
   int count=FMath::Max(1,FMath::CeilToInt((end.z-start.z)/.79));
   for(int j=1;j<=count;j++){
    double f=double(j)/count;
    slice({FMath::Lerp(start.z,end.z,f),FMath::Lerp(start.rx,end.rx,f),
     FMath::Lerp(start.ry,end.ry,f),FMath::Lerp(start.cx,end.cx,f),FMath::Lerp(start.cy,end.cy,f)});
   }
   start=end;
  }
  for(int j=0;j<row;j++)for(int i=0;i<w;i++){
   int k=j*w+i;
   V u=(verts[i==w-1?k-w+2:k+1]-verts[i?k-1:k+w-2]).GetSafeNormal();
   V v=verts[j==row-1?k:k+w]-verts[j==0?k:k-w];
   norm.Add(V::CrossProduct(u,v).GetSafeNormal());basis.Add(FProcMeshTangent(u,false));
  }
  skin->CreateMeshSection(0,verts,ids,norm,uv,tints,basis,false);skin->SetMaterial(0,finish);
 };
 auto* boots=add.operator()<USceneComponent>(Deck32);
 for(int sign:{-1,1}){
  double s=sign;
  V foot(-6*s,16*s,0);
  part(boots,box,glove,foot+V(5,0,2.4),V(30,14,4.8),R(0,10*s,0));
  part(boots,sphere,glove,foot+V(6,0,7.2),V(29,15,12),R(0,12*s,0));
  loft(boots,fabric,{{7,7,6,-6*s,16*s},{14,8,7,-6*s,16*s},{21,7.6,7,-5*s,16*s},
    {32,8.4,8,-4*s,15*s},{43,7.3,7.5,2-3*s,15*s},{49,7.8,8,4-3*s,14*s},
    {59,9.3,8.6,3-2*s,14*s},{74,10.5,11,1,12*s},{86,11,11.3,-1,11*s},{96,9,10,-2,10*s}},.78);
  part(boots,sphere,iron,V(10-3*s,14*s,49),V(7,11,16),R(6,8*s,0));
  for(int i=0;i<5;i++){
   V q=foot+V(11-i*1.52,0,11+i*.84);
   rod(boots,iron,q-V(0,5,0),q+V(0,5,0),.81);
  }
  for(int i=0;i<3;i++)rod(boots,glove,foot+V(0,0,13+2*i),foot+V(0,0,14+2*i),17);
  V pouch(1,21*s,73);
  part(boots,box,orange,pouch,V(18,6,16),R(0,2*s,7*s));
  part(boots,box,fabric,pouch+V(0,3.8*s,4),V(19,2,6));
  part(boots,box,iron,pouch+V(0,4.7*s,1),V(3,2,5));
 }
 Chest32=add.operator()<USceneComponent>(Deck32);
 auto* suit=Chest32.Get();
 loft(suit,fabric,{{82,10,16,-2,0},{88,14,20,-2,0},{96,13.8,19,-1,0},{105,12,17,-1,0},
   {116,12.4,17.4,0,0},{127,14,20,1,0},{136,15.3,22,1,0},{145,13.6,24,1,0},
   {149,12,22,1,0},{153,10.5,15,1,0},{155,9,10,1,0}},.71);
 loft(suit,glove,{{94,15,20,-1,0},{101,14.4,20,-1,0},{103,14,19,-1,0}},.05);
 loft(suit,orange,{{132,15.8,22.9,1,0},{139,16.2,23.5,1,0}},.16);
 part(suit,box,iron,V(-15.8,0,125),V(13,33,48),R(2,0,0));
 part(suit,box,paint,V(-22.8,0,134),V(4,28,21));
 part(suit,box,steel,V(-25,0,114),V(2,23,14));
 for(int i=0;i<7;i++)part(suit,box,iron,V(-26.1,0,109+i*1.69),V(1.4,19,1.04));
 for(int s:{-1,1}){
  V low(-19,18*s,104),high(-19,18*s,145);
  rod(suit,steel,low,high,9.1);
  part(suit,sphere,steel,high,V(9,9,8));
  for(int k=0;k<3;k++)rod(suit,iron,low+V(0,0,5+15*k),low+V(0,0,8+15*k),10.4);
  part(suit,box,glove,V(13,12*s,127),V(4.4,5.1,48),R(2,0,s*7));
  part(suit,box,metal,V(15,13*s,138),V(3,6,4));
  part(suit,box,iron,V(13,13*s,119),V(7,9,11));
  part(suit,box,steel,V(16.6,13*s,122),V(1.1,8,3));
  part(suit,box,glove,V(9,s*18,99),V(9,7,12),R(0,25*s,0));
  rod(suit,glove,V(-16,17*s,148),V(-10,14*s,155),4.3);
 }
 part(suit,box,steel,V(14,0,98),V(4,9,6));
 part(suit,box,iron,V(16,0,130),V(6,13,16));
 part(suit,box,paint,V(19.2,0,132),V(1.6,10,8));
 for(int i=-1;i<=1;i++)part(suit,box,i?iron:cool,V(20.3,i*2.7,132),V(.7,1.3,4));
 #include "Respirator32.inl"
 #include "Platform32.inl"
}
void ABasinPilot::ClearStation(){
 DeskMode=RigObserver=false;VanesForced=false;Work32.reset();RackTime=-1;
 if(Deck32)Deck32->SetVisibility(false,true);
}
void ABasinPilot::VisitStation(){
 BuildStation();DeskMode=true;RigObserver=false;Deck32->SetVisibility(true,true);
 Pos=Gantry32::point(V(-302,-126,173));Pitch=-7;Heading=-66;
 Station=0;Flying=Director=LiftCamera=false;RackTime=-1;VanesForced=false;
 Work32.reset();PausedMill=true;
 UE_LOG(LogTemp,Display,TEXT("DECK entry t=%.3f"),Time);
}
void ABasinPilot::ConsoleStep(double dt){
 if(!DeskMode)return;
 auto& desk=Work32;
 double t=LiftTime;
 if(t>=0)RackTime=t;
 double when=t>=0?t:0.;
 desk.update(dt,Crane,when,Time,VanesForced);
 for(auto& slat:Screens32)slat->SetRelativeRotation(R(FMath::RadiansToDegrees(desk.slant),0,0));
 V local=Gantry32::local(Carrier->GetComponentLocation());
 R look=HasCrane?(local-V(0,0,174)).Rotation():R(-15,8,0);
 bool inspect=Crane.attached&&!Crane.airborne;
 double glance=FMath::SmoothStep(.54,.91,sin(1.11*when-.64))*(inspect?.97:.56);
 if(t<0)glance=.75;
 double nod=FMath::Lerp(FMath::Clamp(look.Pitch,-20.,32.),-26.,glance);
 double yaw=FMath::Lerp(FMath::Clamp(look.Yaw,-61.,61.),11.,glance);
 R aim=FMath::RInterpTo(Helmet32->GetRelativeRotation(),R(nod,yaw,2.1*sin(Time*.93)),dt,4.7);
 Chest32->SetRelativeLocation(V(desk.bend,0,.56*desk.breath));
 Helmet32->SetRelativeRotation(aim);
 auto point=[](HeavyLift::Vec v){return V(v.x,v.y,v.z);};
 for(int i=0;i<2;i++){
  int s=i?1:-1;auto& arm=desk.arms[i];
  auto link=[](USceneComponent* seg,V a,V b){
   seg->SetRelativeLocationAndRotation(a,FRotationMatrix::MakeFromZ(b-a).Rotator());
  };
  link(Upper32[i],point(arm.shoulder),point(arm.elbow));
  link(Lower32[i],point(arm.elbow),point(arm.grip));
  double angle=FMath::RadiansToDegrees(-desk.levers[i]*.65);
  Rods32[i]->SetRelativeRotation(R(angle,0,0));
  Palms32[i]->SetRelativeLocationAndRotation(point(arm.grip),R(angle,0,0));
  V p=Helmet32->GetRelativeTransform().TransformPosition(V(10,11*s,4));
  V q(-19,s*18,148),start=p;
  V b=p+V(3,s*13,-24),c=q+V(0,s*7,19);
  for(int j=0;j<26;j++){
   double a=(j+1)/26.,u=1-a;
   V end=p*u*u*u+3*b*u*u*a+3*c*u*a*a+q*a*a*a;
   auto* tube=Hoses32[26*i+j].Get();
   tube->SetRelativeLocationAndRotation(.5*(start+end),FRotationMatrix::MakeFromZ(end-start).Rotator());
   tube->SetRelativeScale3D(V(j%3?.038:.043,j%3?.038:.043,((end-start).Size()+.43)*.01));start=end;
  }
 }
 double gust=Crane.crosswind(when).norm();
 const double reading[2]={desk.load/1.26,gust/32.};
 for(int i=0;i<2;i++)Dial32[i]->SetRelativeRotation(R(0,0,-212.+240.*reading[i]));
 if(int(Time*10)!=int((Time-dt)*10)){
  Read32[0]->SetText(FText::FromString(FString::Printf(TEXT("%04.1f M/S"),gust)));
  Read32[1]->SetText(FText::FromString(FString::Printf(TEXT("%04.2f MN"),Crane.tension*.000001)));
  Read32[2]->SetText(FText::FromString(Crane.released?TEXT("CLEAR"):desk.seal?TEXT("SQUALL"):Crane.attached?TEXT("LIFT"):t>=0?TEXT("ALIGN"):TEXT("READY")));
 }
 Warning32->SetIntensity(desk.seal?1740*FMath::Square(.5+.5*cos(Time*9.1)):0.);
 // Dust suspends in the wind and decays after the crosswind subsides.
 Haze->SetFogDensity(.018+.072*desk.dust);
 Haze->SetFogInscatteringColor(C(.382,.249,.167));
 Sun->SetIntensity(4.29*(1.-.52*desk.dust));
 if((DispatchFilm||FParse::Param(FCommandLine::Get(),TEXT("ControlLog")))&&int(Time*5)!=int((Time-dt)*5)){
  V p=Gantry32::local(Pos);
  UE_LOG(LogTemp,Display,TEXT("GANTRY t=%.3f lift=%.3f x=%.1f y=%.1f gust=%.3f air=%.3f slant=%.4f seal=%d forced=%d hand=%.6f load=%.5f rope=%.2f altitude=%.3f side=%.3f attached=%d landed=%d released=%d pitch=%.2f yaw=%.2f"),
   Time,t,p.X,p.Y,gust,desk.air,desk.slant,int(desk.seal),int(VanesForced),desk.peakError,desk.load,Crane.tension,Crane.origin().z,Crane.payload.y,int(Crane.attached),int(Crane.landed),int(Crane.released),aim.Pitch,aim.Yaw);
 }
}
void ABasinPilot::WatchDispatch(double t,V q){
 auto shot=[&](V a,V b,double fov){
  Eye->SetFieldOfView(fov);
  Eye->SetWorldLocationAndRotation(a,(b-a).Rotation());
 };
 auto room=[&](V a,V b,double fov){
  shot(Gantry32::point(a),Gantry32::point(b),fov);
 };
 V c=Carrier->GetComponentLocation(),m=Rig->GetComponentLocation();
 if(t<4.2){
  double u=FMath::Clamp(t/4.2,0.,1.);
  room(V(-313+177*u,-159+68*u,158+38*u),V(60,47,159),65);
 }else if(t<7.7){
  double u=(t-4.2)/3.5;
  room(V(92-49*u,-91+14*u,163+29*u),V(0,0,169),52);
 }else if(t<10.8){
  double u=(t-7.7)/3.1;
  shot(Gantry32::point(V(14,-231+136*u,192)),FMath::Lerp(m,c,.53),57);
 }else if(t<14.2){
  double u=(t-10.8)/3.4;
  room(V(-44+59*u,72,177-27*u),V(50,37,119),58);
 }else if(t<17.5){
  double u=(t-14.2)/3.3;
  shot(m+V(-4270-412*u,2480,975),m+V(-960,750,1990),68);
 }else if(t<21.8){
  double u=(t-17.5)/4.3;
  room(V(-131+69*u,101+20*u,185),V(73,-14,171+56*u),77);
 }else if(t<25.1){
  double u=(t-21.8)/3.3;
  shot(c+V(-7830+2270*u,9138,2850),FMath::Lerp(m,c,.48),67);
 }else if(t<28.6){
  double u=(t-25.1)/3.5;
  room(V(13+18*u,-72+14*u,166+29*u),V(58,-5,124),66);
 }else if(t<32.3){
  double u=(t-28.6)/3.7;
  shot(Gantry32::point(V(241,261+180*u,91)),FMath::Lerp(m,c,.41),66);
 }else if(t<35.5){
  double u=(t-32.3)/3.2;
  shot(m+V(-1206+1751*u,3517,378),m+V(215,769,821),69);
 }else if(t<38.6){
  double u=(t-35.5)/3.1;
  room(V(103-21*u,94-18*u,194-32*u),V(-1,0,159),56);
 }else{
  double u=(t-38.6)/3.4;
  shot(Gantry32::point(V(870+2530*u,-1511-904*u,1050+1143*u)),FMath::Lerp(q,c,.41),78);
 }
}
