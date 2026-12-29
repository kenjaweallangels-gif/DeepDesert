// A finite spill from the exposed lip. Packets carry bulk volume in litres.
void ABasinPilot::SetPour(bool active){
 if(active&&PourTick>=0)return;
 CeilingSand.Reset();SandSeed.Initialize(2207);
 PourClock=SourceLitres=LandedLitres=ChangeLitres=CascadeAudio=0;
 Filtered=0;
 PourTick=active?0:-1;
 if(!active){FallingGrit->ClearAllMeshSections();FMemory::Memzero(EchoLine);}
 UE_LOG(LogTemp,Display,TEXT("FISSURE active=%d"),int(active));
}
void ABasinPilot::Cascade(double dt){
 if(PourTick<0||PourTick>=900)return;
 using namespace Hollow;
 const V eye=Eye->GetComponentLocation();
 constexpr double step=1./60.,litres=Step*Step*.001;
 const int radius=Extract||Filtered>0?96:36;
 int x=FMath::RoundToInt((Nozzle.X-47-X)/Step),y=FMath::RoundToInt((Nozzle.Y-Y)/Step);
 bool refresh=false;
 PourClock+=dt;
 while(PourClock>=step&&PourTick<900){
  PourClock-=step;
  double t=PourTick*step;
  if(t<10){
   double flow=FMath::SmoothStep(0.,.49,t)*(1-FMath::SmoothStep(8.7,10.,t))*(.81+.14*sin(3.21*t)+.05*cos(7*t));
   for(int k=0;k<66;k++){
    double q=SandSeed.FRandRange(-1,1);
    V a=Nozzle+V(-6.+3*q,8*q,-6);
    V speed(-62+SandSeed.FRandRange(-24,17),SandSeed.FRandRange(-23,21)+12*sin(2*t),-31);
    double amount=flow*17.*step/66;
    if(amount>0){bool fine=k%6==0;
     CeilingSand.Add({a,speed,fine?SandSeed.FRandRange(.219,.389):SandSeed.FRandRange(.42,.79),amount,fine});SourceLitres+=amount;}
   }
  }
  for(int n=CeilingSand.Num()-1;n>=0;n--){
   Packet& p=CeilingSand[n];
   // Exact integration for gravity and linear drag in a local cross-draft.
   V drift=Suction(p.p)*(p.fines?1.:.118);
   V terminal=V(-7,3,-981*p.tau)+drift,delta=p.v-terminal;
   double k=exp(-step/p.tau);
   p.p+=terminal*step+delta*(p.tau*(1-k));
   p.v=terminal+delta*k;
   V mouth=p.p-Inlet;
   if(FlowRate>2&&mouth.Y>=-12.&&mouth.X*mouth.X+mouth.Z*mouth.Z<139.*139.){
    Filtered+=p.litres;
    CeilingSand.RemoveAtSwap(n,1,EAllowShrinking::No);continue;
   }
   if(p.p.Z>HollowHeight(p.p))continue;
   int i=FMath::RoundToInt((p.p.X-X)/Step),j=FMath::RoundToInt((p.p.Y-Y)/Step);
   int at=id(i,j);
   double h=FineZ[at];
   FineZ[at]+=p.litres/litres;
   ChangeLitres+=(FineZ[at]-h)*litres;
   LandedLitres+=p.litres;refresh=true;
   CeilingSand.RemoveAtSwap(n,1,EAllowShrinking::No);
  }
  if(PourTick%5==0&&LandedLitres>0&&PourTick<850){
   // Pairwise downhill exchange. Alternate sweep order to avoid a preferred axis.
   for(int r=0;r<3;r++)for(int u=-radius;u<radius;u++)for(int v=-radius;v<radius;v++){
    int i=x+((r+PourTick)%2?u:-u-1),j=y+((r+PourTick)%2?v:-v-1);
    auto slip=[&](int a,int b,double distance){
     double l=FineZ[a],h=FineZ[b];
     if(FMath::Abs(l-h)<=.656*distance)return;
     double q=.5*(l-h-FMath::Sign(l-h)*.601*distance);
     FineZ[a]-=q;FineZ[b]+=q;
     ChangeLitres+=(FineZ[a]-l+FineZ[b]-h)*litres;
     refresh=true;
    };
    int a=id(i,j),b=id(i+1,j+1);
    slip(a,id(i+1,j),Step);slip(a,id(i,j+1),Step);
    slip(a,b,Step*1.414214);slip(id(i+1,j),id(i,j+1),Step*1.414214);
   }
  }
  if(++PourTick%30==0){
   double air=0,peak=0;
   for(const auto& p:CeilingSand)air+=p.litres;
   for(int i=x-radius;i<=x+radius;i++)for(int j=y-radius;j<=y+radius;j++)
    peak=FMath::Max(peak,double(FineZ[id(i,j)]-FineRest[id(i,j)]));
   UE_LOG(LogTemp,Display,TEXT("POUR tick=%d release=%.5f air=%.5f landed=%.5f change=%.5f peak=%.3f"),PourTick,SourceLitres,air,LandedLitres,ChangeLitres,peak);
  }
 }
 if(refresh){
  RefreshRadius=radius+1;ShelterFloor(false,x,y);RefreshRadius=8;
 }
 CascadeAudio=FMath::Min(1.,CeilingSand.Num()/5600.)*(1-FMath::SmoothStep(140.,1600.,V::Distance(eye,V(Nozzle.X,Nozzle.Y,101))));
 if(CeilingSand.IsEmpty()||V::Dist2D(eye,Nozzle)>4800){
  if(FallingGrit->GetNumSections())FallingGrit->ClearAllMeshSections();
  return;
 }
 TArray<V> verts,norm;TArray<int32> tri;TArray<FColor> shades;TArray<FVector2D> uv;
 int counter=0;
 for(const Packet& p:CeilingSand){
  bool dust=++counter%41==0;
  bool lifted=p.fines&&p.v.Y>48;
  V span=p.v*(dust?.045:lifted?.012:.00238);
  V a=p.p,side=V::CrossProduct(span,eye-a).GetSafeNormal()*(dust?11.:lifted?1.7:.38);
  int k=verts.Num();
  verts.Append({a-span-side,a+span-side,a+span+side,a-span+side});
  tri.Append({k,k+1,k+2,k,k+2,k+3});
  uv.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(1,1),FVector2D(0,1)});
  double light=FMath::Clamp(p.litres*225.,0.,1.);
  double value=lifted?.84:p.fines?.64:.68+.31*(p.tau-.42)/.37;
  FColor tint(157*value,104*value,55*value,uint8(light*(dust?17:221)));
  for(int j=0;j<4;j++){norm.Add(V::UpVector);shades.Add(tint);}
 }
 FallingGrit->CreateMeshSection(0,verts,tri,norm,uv,shades,{},false);
}
void ABasinPilot::WatchFissure(double t){
 auto shot=[&](V at,V target,double fov){
  Eye->SetFieldOfView(fov);
  Eye->SetWorldLocationAndRotation(at,(target-at).Rotation());
 };
 auto path=[&](double x,double y,double z){
  V p(x,Hollow::center(x)+y,0);p.Z=FloorAt(p)+z;return p;
 };
 V sand(Nozzle.X-47,Nozzle.Y,0);
 sand.Z=FineRest[Hollow::id(FMath::RoundToInt((sand.X-Hollow::X)/Hollow::Step),FMath::RoundToInt((sand.Y-Hollow::Y)/Hollow::Step))];
 if(t<5){
  double u=FMath::Max(0.,t/5.);
  shot(path(-3840+742*u,-912+505*u,594-403*u),path(-1850,-339,493-180*u),68);
 }else if(t<9){
  double u=(t-5)/4.;
  shot(path(-3040+445*u,279,67-33*u),path(-2680+316*u,481,26+7*u),57);
 }else if(t<13.7){
  double u=(t-9)/4.7;
  shot(path(-2530+842*u,-95,165+16*u),path(-1410+529*u,136,257),78);
 }else if(t<17.5){
  double u=(t-13.7)/3.8;
  shot(path(-1010+686*u,23,126+42*u),Nozzle+V(-95,8,105+139*u),77);
 }else if(t<19.35){
  double u=(t-17.5)/1.85;
  shot(sand+V(-226+102*u,-183,438+82*u),Nozzle+V(-12,0,-186+128*u),64);
 }else if(t<27){
  double u=(t-19.35)/7.65;
  shot(sand+V(68-117*u,-143,32+7*u),sand+V(0,0,17+12*u),51);
 }else if(t<31.4){
  double u=(t-27)/4.4;
  shot(sand+V(-83+99*u,-99-33*u,109+36*u),sand+V(-15,0,21),52);
 }else if(t<36.6){
  double u=(t-31.4)/5.2;
  shot(path(682+967*u,-32,177),path(1840+531*u,-150+81*u,184),70);
 }else{
  double u=(t-36.6)/5.4;
  shot(path(2630+1580*u,97+707*u,205+762*u),path(1270,-102,334+164*u),81);
 }
}
