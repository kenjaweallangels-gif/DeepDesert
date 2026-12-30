namespace Skin29 {
struct Patch {
 int section=0;
 TArray<V> verts,norm;
 TArray<FColor> tints;
 TArray<int32> tri;
 void bake(const Barchan::Surface& Crescent,int Section,bool first){
 section=Section;
 using namespace Barchan;
 int x0=tile*(Section%8),y0=tile*(Section/8);

 constexpr int width=tile+1;
 verts.Reserve(width*width);norm.Reserve(width*width);tints.Reserve(width*width);
 if(first)tri.Reserve(tile*tile*6);
 auto& z=Crescent.z;
 for(int j=y0;j<=y0+tile;++j)for(int i=x0;i<=x0+tile;++i){
  int k=Barchan::index(i,j);
  int a=verts.Add(V(x(i),y(j),z[k]));
  V n;
  if(i==0||i==nx-1||j==0||j==ny-1){
   double px=x(i),py=y(j);
   n=V(Sand(px-200,py)-Sand(px+200,py),Sand(px,py-200)-Sand(px,py+200),400);
  }else n=V(z[k-1]-z[k+1],z[k-nx]-z[k+nx],2*pitch);
  norm.Add(n.GetSafeNormal());
  double exposed=FMath::SmoothStep(.3,11.,Crescent.rest[k]-z[k]);
  double lee=FMath::SmoothStep(0.,8.,z[k]-Crescent.rest[k]);
  tints.Add(FColor(255-53*exposed,255-77*exposed-10*lee,255-85*exposed-22*lee));
  if(first&&i>x0&&j>y0&&!Shelf34::contains(x(i)-.5*pitch,y(j)-.5*pitch)&&!Sill33::inside(x(i)-.5*pitch,y(j)-.5*pitch)&&ShoeBed::which(x(i)-.5*pitch,y(j)-.5*pitch)<0)
   tri.Append({a-width-1,a-1,a,a-width-1,a,a-width});
 }
 }
 void send(UProceduralMeshComponent* DuneSheet,bool first){
  int Section=section;
  if(first){
  DuneSheet->CreateMeshSection(Section,verts,tri,norm,{},tints,{},false);
  DuneSheet->SetMaterial(Section,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M42_Crescent29.M42_Crescent29")));
 }else DuneSheet->UpdateMeshSection(Section,verts,norm,{},tints,{});
}

};
}
void ABasinPilot::RefreshDune(int Section,bool first){
 Skin29::Patch patch;patch.bake(Crescent,Section,first);
 patch.send(DuneSheet,first);
}
void ABasinPilot::ClearCrescent(){
 Low36=false;Inspect36=Whisper36=Gain36=0;Sand36.Reset();Grains36=0;
 ResetSpall();Shelf.reset();SettleShelf(0,true);Talus.reset();Walk33=Sound33=0;
 for(int pad=0;pad<2;pad++)Pads[pad].reset();
 CrescentGust=false;DunePhase=DuneTimer=DuneSpeed=DuneGain=DuneAudio=0;
 DuneCursor=DuneRemaining=0;DuneSpray.Reset();Arcs29.Reset();
 if(Crescent.ticks){
  Crescent.reset();
  for(int n=0;n<40;n++)RefreshDune(n,false);
 }
 for(int pad=0;pad<2;pad++)RefreshPad(pad,false);
}
void ABasinPilot::BarchanStep(double dt,double agl){
 using namespace Barchan;
 double storm=FrontActive?Storm*FMath::SmoothStep(-5200.,2200.,FrontX+47900.):0.;
 DuneGain=FMath::FInterpConstantTo(DuneGain,CrescentGust?1.:storm,dt,.68);
 bool wash=inside(Craft.X,Craft.Y,-1600.)&&JetSpeed>=4.;
 if(!wash&&!DuneGain&&!DuneRemaining){DuneTimer=DuneSpeed=0;return;}
 DunePhase+=dt;DuneTimer+=dt;
 if(DuneTimer>=Barchan::dt-1.e-8){
  DuneTimer-=Barchan::dt;
  DuneSpeed=DuneGain*(18.5+2.42*sin(DunePhase*1.17)+1.62*sin(DunePhase*2.7+.35));
  if(DuneSpeed>=4||wash){
   V dir=Ship->GetForwardVector().GetSafeNormal2D();
   Barchan::Wash load{Craft.X,Craft.Y,dir.X,dir.Y,wash?JetSpeed:0.,FMath::Max(0.,agl*.01)};
   auto callback=[&](int i,int j,double u,double v,double q,bool jet){
    double p=jet?.084:.0029;
    if(DuneSpray.FRand()>p)return;
    V start(x(i),y(j),Crescent.z[Barchan::index(i,j)]+1.5);
    bool smoke=DuneSpray.FRand()<(jet?.29:.09);
    double life=smoke?DuneSpray.FRandRange(.6,1.52):DuneSpray.FRandRange(.18,.37);
    V drift((u-i)*pitch,(v-j)*pitch,0);
    if(smoke)drift*=jet?4.8:5.7;
    double radius=smoke?DuneSpray.FRandRange(43,115):DuneSpray.FRandRange(.55,1.65);
    Arcs29.Add({start,drift,-DuneSpray.FRand()*.2,life,radius,q,smoke?1:0});
   };
   Crescent.advance(DuneSpeed,load,callback);
   ShelfWind();
   Shelf.soil.dirty=true;
   // Select avalanching and newly exposed lip cells, using the live
   // movement field as the source for detached veils in the lee.
   for(int j=53;j<ny-53;j++){
    int lip=int((crest(.01*(y(j)-mid))*100-west)/pitch);
    for(int i=lip-35;i<lip+136;i+=2){
     int k=Barchan::index(i,j);
     bool crumble=Crescent.sliding[k]>.065;
     bool plume=DuneSpeed>9&&i>lip-8&&i<lip+10&&Crescent.delta[k]<-.014&&Crescent.z[k]-Crescent.z[k+6]>20;
     if(!crumble&&!plume)continue;
     if(DuneSpray.FRand()>(plume?.24:.072))continue;
     double dx=plume?DuneSpray.FRandRange(690,1610):DuneSpray.FRandRange(111,310);
     double life=plume?DuneSpray.FRandRange(1.02,1.85):DuneSpray.FRandRange(.51,1.15);
     V delta(dx,DuneSpray.FRandRange(-.16,.16)*dx,0);
     V origin(x(i),y(j),Crescent.z[k]+4.);
     Arcs29.Add({origin,delta,-DuneSpray.FRand()*.2,life,
      plume?DuneSpray.FRandRange(89,192):DuneSpray.FRandRange(4,17),plume?.44:.37,plume?2:3});
    }
   }
   Talus.dirty=true;DuneRemaining=40;
   for(int pad=0;pad<2;pad++)Pads[pad].dirty=true;
  }
 }
 // The old round-robin upload mixed two heights at a shared vertex.
 // Bake only the dirty patches on workers, then commit all shared edges
 // and their normals in the same game tick. UObject calls stay on the GT.
 if(DuneRemaining){
  TArray<int32> changed;
  for(int n=0;n<40;++n)if(Crescent.dirty[n])changed.Add(n);
  TArray<Skin29::Patch> patches;patches.SetNum(changed.Num());
  ParallelFor(changed.Num(),[&](int32 i){patches[i].bake(Crescent,changed[i],false);});
  for(auto& patch:patches)patch.send(DuneSheet,false);
  DuneRemaining=0;
 }
}

void ABasinPilot::ShowCrescent(double dt){
 V eye=Eye->GetComponentLocation();
 DuneAudio=(DuneSpeed/20.)*(1-FMath::SmoothStep(9200.,24100.,V::Dist2D(eye,V(-47900,Barchan::mid,0))))*
  (1.-.7*FMath::SmoothStep(100.,2300.,eye.Z-FloorAt(eye)));
 TArray<V> verts,norm;TArray<int32> tri;TArray<FVector2D> uv;TArray<FColor> colors;
 Grains36=0;
 for(int k=Arcs29.Num()-1;k>=0;k--){
  auto& arc=Arcs29[k];arc.age+=dt;
  if(arc.age>=arc.life){Arcs29.RemoveAtSwap(k);continue;}
  if(arc.age<0)continue;
  double t=arc.age/arc.life;
  V a=arc.origin+arc.delta*t;
  if(!Barchan::inside(a.X,a.Y))continue;
  double dist=V::Distance(a,eye);
  if(dist>(arc.kind==0?4200.:34800.))continue;
  double floor=FloorAt(a);
  if(Shelf.top(a.X,a.Y)>floor+2.)continue;
  double q=4.*t*(1.-t);
  if(arc.kind==2){
   a.Z=FMath::Max(floor+12.,a.Z+q*(93+55*sin(arc.origin.Y*.011+4*t))-360*t*t);
  }else a.Z=floor+2+q*(arc.kind==0?122.625*arc.life*arc.life:arc.kind==1?arc.radius*.49:13.);
  if(arc.kind>=4){
   int cell36=Shelf.id(a.X,a.Y);
   if(cell36<0||Shelf.wind.hard(cell36))continue;
   a.Z=floor+.17+q*(arc.kind==4?122.625*arc.life*arc.life:.39*arc.radius);
   ++Grains36;
  }
  double size=arc.radius;
  V along=arc.delta.GetSafeNormal()*(arc.kind==0?size*4.:size*1.52);
  if(arc.kind==3){
   along=arc.delta.GetSafeNormal()*(size*3.1);
   along.Z=-.61*along.X;
  }
  if(arc.kind==4){
   along=arc.delta;along.Z=490.5*arc.life*arc.life*(1.-2.*t);
   along=along.GetSafeNormal()*(size*2.9);
  }
  if(arc.kind==5)along=arc.delta.GetSafeNormal()*(size*3.1);
  V side=V::CrossProduct(along,eye-a).GetSafeNormal()*size;
  if(arc.kind==5)side*=.38;
  if(arc.kind==0)along.Z=1.-2*t;
  int b=verts.Num();
  verts.Append({a-side-along,a-side+along,a+side+along,a+side-along});
  tri.Append({b,b+1,b+2,b,b+2,b+3});
  uv.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(1,1),FVector2D(0,1)});
  double alpha=q*FMath::SmoothStep(0.,.26,arc.fall)*(arc.kind==0?192:arc.kind==1?19:arc.kind==2?12:12);
  // Shade the dense near-surface avalanche under the lee of the brink.
  if(arc.kind>=4)alpha=q*FMath::SmoothStep(.0,.058,arc.fall)*(arc.kind==4?221.:13.);
  FColor color=arc.kind==3?FColor(51,32,21,uint8(alpha)):FColor(135,99,68,uint8(alpha));
  if(arc.kind==4)color=FColor(211,155,97,uint8(alpha));
  for(int m=0;m<4;m++){norm.Add(V::UpVector);colors.Add(color);}
 }
 if(verts.Num())Spindrift->CreateMeshSection(0,verts,tri,norm,uv,colors,{},false);
 else if(Spindrift->GetNumSections())Spindrift->ClearAllMeshSections();
}
void ABasinPilot::WatchCrescent(double t){
 auto surface=[&](double x,double y,double z){
  V p(x,Barchan::mid+y,0);p.Z=FloorAt(p)+z;return p;
 };
 auto shot=[&](V at,V target,double lens){
  at.Z=FMath::Max(at.Z,FloorAt(at)+21.);
  Eye->SetFieldOfView(lens);
  Eye->SetWorldLocationAndRotation(at,(target-at).Rotation());
 };
 if(t<4.8)shot(surface(-57200+430*t,-3440,477+477*t),surface(-47000,0,990),69);
 else if(t<8.4){
  double u=(t-4.8)/3.6;
  shot(surface(-48980+151*u,-1340+104*u,24+61*u),surface(-48500,-1000,1+147*u),63);
 }
 else if(t<12.6)shot(surface(-46730,2130-534*(t-8.4),839),surface(-47930,-1206,0),65);
 else if(t<16.6)shot(Craft+V(1580-367*(t-12.6),-2060,146+74*(t-12.6)),Craft+V(0,0,95),65);
 else if(t<20.9)shot(surface(-54900,-3130+141*(t-16.6),1985+208*(t-16.6)),Craft+V(0,0,-123),62);
 else if(t<24.4)return;
 else if(t<27.4)shot(surface(-46360,-2150,2656),Craft+V(0,0,-120),65);
 else if(t<31.5)shot(Craft+V(-2030,-2240+280*(t-27.4),1160),Craft+V(630,0,-330),66);
 else if(t<35.4)shot(surface(-35150,1530,212),Craft+V(0,0,-18),55);
 else if(t<38.3)shot(surface(-38360,-1045,145),Craft+V(-54,0,-95),74);
 else shot(Craft+V(870+(t-38.3)*655,-2620,725+(t-38.3)*774),Craft+V(-495-286*(t-38.3),-155,71),70);
}
void ABasinPilot::CheckCrescent(double agl){
 using namespace Barchan;
 double deposit=0,net=0,lee=0,drop=0,peak=0,cut[2]={},gap=1.e6;
 for(int j=0;j<ny;j++){
  double edge=100*crest(.01*(y(j)-mid));
  for(int i=0;i<nx;i++){
   int k=Barchan::index(i,j);
   double d=Crescent.z[k]-Crescent.rest[k];
   net+=d;deposit+=FMath::Max(0.,d);
   if(x(i)>edge&&x(i)<edge+2200)lee+=d;
   if(FMath::Abs(x(i)-edge)<520){drop=FMath::Max(drop,-d);peak=FMath::Max(peak,d);}
   if(FMath::Abs(y(j)-mid)<900)for(int m=0;m<2;m++)
    if(FMath::Abs(x(i)-(m?landing:launch))<700)cut[m]=FMath::Max(cut[m],-d);
  }
 }
 for(int i=0;i<Wings.Num();i++)gap=FMath::Min(gap,WingMargin(i,Wings[i]->GetComponentTransform()));
 V at=Eye->GetComponentLocation();
 UE_LOG(LogTemp,Display,TEXT("SICKLE t=%.3f x=%.1f y=%.1f agl=%.2f pilot=%d view=%d rpm=%.3f wind=%.2f steps=%d crest=%.3f scour=%.3f net=%.9f moved=%.4f slip=%.4f lee=%.4f wash=%.4f start=%.3f finish=%.3f span=%.2f cam=%.1f grains=%d pending=%d"),Time,Craft.X,Craft.Y,agl,int(Flying),View,Rotor,DuneSpeed,Crescent.ticks,peak,drop,net*cell,deposit*cell,Crescent.slipVolume,lee*cell,Crescent.washVolume,cut[0],cut[1],gap,at.Z-FloorAt(at),Arcs29.Num(),DuneRemaining);
}
