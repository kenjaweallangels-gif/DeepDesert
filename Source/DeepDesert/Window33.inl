void ABasinPilot::BuildWindow(){
 using namespace Sill33;
 Talus.reset();
 TArray<uint8> file;
 if(!FFileHelper::LoadFileToArray(file,*(FPaths::ProjectContentDir()/TEXT("Window33.bin")))||file.Num()<28){
  UE_LOG(LogTemp,Error,TEXT("Missing arch geometry"));return;
 }
 uint32 head[6];float vent;
 FMemory::Memcpy(head,file.GetData(),24);FMemory::Memcpy(&vent,file.GetData()+24,4);
 constexpr int grid=89*225*117;
 if(head[0]!=0x33435241||head[3]!=89||head[4]!=225||head[5]!=117||head[2]%3||
    28LL+28LL*head[1]+4LL*head[2]+2LL*grid!=file.Num()){
  UE_LOG(LogTemp,Error,TEXT("Invalid Window33.bin"));return;
 }
 auto component=[&](){
  auto* p=NewObject<UProceduralMeshComponent>(this);
  p->SetupAttachment(RootComponent);p->SetMobility(EComponentMobility::Movable);
  p->SetCollisionEnabled(ECollisionEnabled::NoCollision);p->RegisterComponent();
  return p;
 };
 auto* mass=component();
 auto* stone=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M42_Alcove33.M42_Alcove33"));
 TArray<V> verts,norm;TArray<FColor> tints;TArray<int32> ids;
 const int nv=int(head[1]),ni=int(head[2]);
 verts.Reserve(nv);norm.Reserve(nv);tints.Reserve(nv);
 for(int i=0;i<nv;++i){
  float v[7];FMemory::Memcpy(v,file.GetData()+28*(i+1),28);
  verts.Add(V(cx+v[0],cy+v[1],cz+v[2]));norm.Add(V(v[3],v[4],v[5]));
  uint8 tint=uint8(255*v[6]);tints.Add(RockColour37(i,FColor(tint,tint,tint)));
 }
 ids.SetNumUninitialized(ni);FMemory::Memcpy(ids.GetData(),file.GetData()+28*(nv+1),4*ni);
 WindowRock.sdf.resize(grid);WindowRock.vent=vent;
 FMemory::Memcpy(WindowRock.sdf.data(),file.GetData()+28*(nv+1)+4*ni,2*grid);
 WindowRock.shelter(Crescent);
 // A conservative flight ceiling sampled at the 25 cm lattice.
 for(int i=0;i<89;i++)for(int j=0;j<225;j++){
  int height=-10000;
  for(int z=116;z>=0;--z)if(WindowRock.sdf[(i*225+j)*117+z]<=42){height=int(cz)-500+z*25+60;break;}
  RockTop33.Add(height);
 }
 mass->CreateMeshSection(0,verts,ids,norm,{},tints,{},false);
 mass->SetMaterial(0,stone);
 // Shards in the mouths of runoff channels, with a much sparser lag
 // on open ground. Split faces and recessed bevels break up specular edges.
 verts.Reset();norm.Reset();tints.Reset();ids.Reset();
 FRandomStream r(160733);
 int stones=0;
 for(int k=0;k<13500;k++){
  double px=cx+r.FRandRange(-1460,1460),py=cy+r.FRandRange(-2190,2190);
  if(Shelf34::contains(px,py))continue;
  V base(px,py,0);base.Z=FloorAt(base);
  double clear=WindowRock.gap(px,py,base.Z+9);
  if(clear<1.)continue;
  double band=.5+.5*FMath::PerlinNoise2D(FVector2D(px*.014,py*.005));
  double close=1.-FMath::SmoothStep(0.,671.,clear);
  if(r.FRand()>.058+.72*close+.4*FMath::SmoothStep(.44,.77,band))continue;
  double radius=1.6+(4.+27*close*close)*pow(r.FRand(),3.4);
  if(FMath::Abs(py-cy)<331||Sill33::inside(px,py))radius*=.25;
  if(radius<1.6||clear<radius*.42)continue;
  double a=r.FRandRange(0.,6.28),h=radius*r.FRandRange(.34,1.08);
  V u(cos(a),sin(a),0),v(-sin(a),cos(a),0);
  double incline=r.FRandRange(-.35,.35),w=r.FRandRange(.48,1.);
  V pts[3][7];int sides=r.RandRange(4,7);
  for(int i=0;i<sides;i++){
   double phi=UE_DOUBLE_TWO_PI*(i+r.FRandRange(-.14,.14))/sides;
   V d=(u*cos(phi)+v*(sin(phi)*w))*radius*r.FRandRange(.71,1.14);
   double dz=incline*d.X+.14*d.Y;
   pts[0][i]=base+d*.88-V(0,0,radius*.98);
   pts[1][i]=base+d+V(0,0,dz+h*r.FRandRange(.02,.41));
   pts[2][i]=base+d*r.FRandRange(.38,.82)+V(0,0,dz+h*r.FRandRange(.64,.94));
  }
  auto face=[&](V a1,V b1,V c1,uint8 shade){
   int b=verts.Num();V n=V::CrossProduct(b1-a1,c1-a1).GetSafeNormal();
   verts.Append({a1,b1,c1});ids.Append({b,b+2,b+1});
   for(int m=0;m<3;m++){norm.Add(n);tints.Add(FColor(shade,shade,shade));}
  };
  uint8 tone=uint8(r.RandRange(151,254));
  for(int i=0;i<sides;++i){
   int j=(i+1)%sides;
   for(int l=0;l<2;l++){
    uint8 shade=l?tone:tone*.72;
    face(pts[l][i],pts[l][j],pts[l+1][j],shade);
    face(pts[l][i],pts[l+1][j],pts[l+1][i],shade);
   }
   face(pts[2][i],pts[2][j],base+V(0,0,h*.84),tone);
  }
  ++stones;
 }
 mass->CreateMeshSection(1,verts,ids,norm,{},tints,{},false);mass->SetMaterial(1,stone);
 Veil33=component();Veil33->SetCastShadow(false);
 Veil33->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Fall33.Fall33")));
 UE_LOG(LogTemp,Display,TEXT("WINDOW vertices=%d faces=%d spalls=%d aperture=%.1f"),nv,ni/3,stones,WindowRock.vent);
}
void ABasinPilot::WindowSkin(bool first,bool west){
 using namespace Sill33;
 TArray<V> verts,norm;TArray<int32> ids;TArray<FColor> tints;
 int amount=nx*ny;
 auto& bed=west?Shelf.soil:Talus;
 const int section=west?43:42;
 if(west)PrintShadows37();
 auto tint=[&](int k,double px,double py,double pz,double d){
  double groove=FMath::SmoothStep(.17,2.4,-d),loose=FMath::SmoothStep(.22,4.2,d);
  if(west){
   auto& site=Shelf.site[k];
   double contact=site.edge*(.26+.74*FMath::SmoothStep(-17.,4.,site.top+Sill33::cz-pz));
   double wash=FMath::SmoothStep(1.6,6.,-d);
   auto& f=Shelf.wind.flow[k];
   double lag=(1.-Shelf.wind.fines[k])*(.62*f.flank+.38*wash);
   double shade=FMath::Clamp(22.*lag+8.*f.shade,.0,31.);
   double ao=1.-Contact37[k];
   return FColor(ao*(255-48*contact-36*groove-25*wash-shade),ao*(255-60*contact-44*groove-41*wash-4*loose-shade),
    ao*(255-68*contact-51*groove-42*wash-11*loose-shade),255*FMath::Clamp(Shelf.wind.fines[k],0.f,1.f));
  }
  double shade=1.-FMath::SmoothStep(14.,156.,WindowRock.gap(px,py,pz+32.));
  return FColor(255-62*groove-69*shade,255-75*groove-14*loose-77*shade,255-77*groove-31*loose-79*shade);
 };
 constexpr int row=Sole::row,edge=Sole::edge,span=Sole::span;
 int count=int(bed.prints.size());
 int total=amount+count*row*row;
 verts.SetNumUninitialized(total);norm.SetNumUninitialized(total);tints.SetNumUninitialized(total);

 ParallelFor(ny,[&](int32 j){
  for(int i=0;i<nx;i++){
   int k=at(i,j);
   double px=x(i)+(west?Shelf34::ox:0.),py=y(j)+(west?Shelf34::oy:0.),z=Crescent.read(px,py)+bed.detail[k]+bed.pile[k];
   verts[k]=V(px,py,z);
   tints[k]=tint(k,px,py,z,bed.pile[k]);
  }
 });
 ParallelFor(ny,[&](int32 j){
  for(int i=0;i<nx;++i){
   int k=at(i,j);
   if(i==0||j==0||i==nx-1||j==ny-1){
    double px=x(i)+(west?Shelf34::ox:0.),py=y(j)+(west?Shelf34::oy:0.);
    norm[k]=V(Crescent.read(px-25,py)-Crescent.read(px+25,py),
      Crescent.read(px,py-25)-Crescent.read(px,py+25),50).GetSafeNormal();
   }else norm[k]=V(verts[k-1].Z-verts[k+1].Z,verts[k-nx].Z-verts[k+nx].Z,2*dx).GetSafeNormal();
  }
 });
 const bool rebuild=first||bed.topology;
 ParallelFor(count,[&](int32 n){
  const auto& q=bed.prints[n];
  int offset=amount+n*row*row;
  auto h=[&](int i,int j){return verts[at(q.a+i,q.b+j)].Z;};
  auto sand=[&](int i,int j){return bed.pile[at(q.a+i,q.b+j)];};
  for(int j=0;j<=edge;++j)for(int i=0;i<=edge;++i){
   int k=offset+i+j*row;
   double d=Sole::sample(i,j,sand);
   double relief=q.relief[i+j*row]*q.wear*FMath::SmoothStep(.0,1.3,-d);
   double z=Sole::sample(i,j,h)+relief;
   verts[k]=V(x(q.a)+i*(dx/Sole::sub)+(west?Shelf34::ox:0.),y(q.b)+j*(dx/Sole::sub)+(west?Shelf34::oy:0.),z);
   int base=at(q.a+(i+2)/Sole::sub,q.b+(j+2)/Sole::sub);
   tints[k]=tint(base,verts[k].X,verts[k].Y,z,d+relief);
   if(!i||!j||i==edge||j==edge)norm[k]=norm[base];
  }
  for(int j=1;j<edge;++j)for(int i=1;i<edge;++i){
   int k=offset+i+j*row;
   norm[k]=V(verts[k-1].Z-verts[k+1].Z,verts[k-row].Z-verts[k+row].Z,2*dx/Sole::sub).GetSafeNormal();
  }
 });
 if(rebuild){
  ids.Reserve(((nx-1)*(ny-1)+count*(edge*edge-span*span))*6);
  TArray<uint8> cut;cut.SetNumZeroed(amount);
  for(int n=0;n<count;++n){
   const auto& q=bed.prints[n];
   for(int j=1;j<=span;++j)for(int i=1;i<=span;++i)cut[at(q.a+i,q.b+j)]=1;
   for(int j=1;j<=edge;++j)for(int i=1;i<=edge;++i){
    int k=amount+n*row*row+j*row+i;
    ids.Append({k-row-1,k-1,k,k-row-1,k,k-row});
   }
  }
  for(int j=1;j<ny;j++)for(int i=1;i<nx;i++){
   int k=at(i,j);
   if(!cut[k])ids.Append({k-nx-1,k-1,k,k-nx-1,k,k-nx});
  }
  bed.topology=false;
  DuneSheet->CreateMeshSection(section,verts,ids,norm,{},tints,{},false);if(first)DuneSheet->SetMaterial(section,west?LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M42_Windbed36.M42_Windbed36")):DuneSheet->GetMaterial(0));
 }else DuneSheet->UpdateMeshSection(section,verts,norm,{},tints,{});
 bed.dirty=false;
}
void ABasinPilot::WindowWalk(const V& before,double speed,double& bob){
 using namespace Sill33;
 auto gap=[&](V p){
  if(Shelf.blocked(p.X,p.Y))return 0.;
  p.Z=FloorAt(p);
  if(!Film&&Blocks35.resting&&Shelf34::contains(p.X,p.Y)&&
     Blocks35.blocksStep(Outcrop35::local(before),Outcrop35::local(p))){
   if(FParse::Param(FCommandLine::Get(),TEXT("ControlLog")))
    UE_LOG(LogTemp,Display,TEXT("SHINGLE stop x=%.1f y=%.1f"),p.X-Shelf34::mx,p.Y-Shelf34::my);
   return 0.;
  }
  return WindowRock.aisle(p.X,p.Y,p.Z);
 };
 if(gap(Pos)<48){
  V side(before.X,Pos.Y,Pos.Z),along(Pos.X,before.Y,Pos.Z);
  Pos=gap(along)>=48?along:gap(side)>=48?side:before;
 }
 double ds=V::Dist2D(Pos,before);
 if(ds<.001)return;
 Walk33+=ds;double stride=speed>250?99.:75.;
 if(Walk33>=stride){
  Walk33-=stride;V f=(Pos-before).GetSafeNormal2D(),right(-f.Y,f.X,0);
  bool west=Shelf34::contains(Pos.X,Pos.Y)&&!Shelf.site.empty();
  auto& soil=west?Shelf.soil:Talus;
  V foot=Pos-f*Walk33+right*(soil.boots%2?10.:-10.);
  foot.Z=FloorAt(foot);
  bool onStone=west&&!Film&&Blocks35.resting&&Blocks35.stepHeight(Outcrop35::local(foot))>2.;
  if(west&&!Film&&!onStone){
   int count=Shingle35.scuff(Outcrop35::local(foot),{f.X,f.Y,0.},speed);
   if(count>0){
    Clink35=FMath::Max(Clink35,FMath::Min(.26,.061*count));Pitch35=1080.;
    if(FParse::Param(FCommandLine::Get(),TEXT("ControlLog")))
     UE_LOG(LogTemp,Display,TEXT("SHINGLE toe=%d total=%d"),count,Shingle35.scuffed);
   }
  }
  if(!onStone&&(!west||Shelf.top(foot.X,foot.Y)<foot.Z-2.))
   soil.stamp(foot.X-(west?Shelf34::ox:0.),foot.Y-(west?Shelf34::oy:0.),f.X,f.Y,speed>250?1210:839);
  FootNoise=onStone?.37:.85;
 }
 bob=-1.52*cos(UE_DOUBLE_TWO_PI*Walk33/stride);
}
void ABasinPilot::WindowStep(double dt){
 using namespace Sill33;
 if(!Veil33)return;
 auto& bed=Talus;
 if(bed.open||!bed.stream.empty()||bed.rest||bed.shock>1e-4||DuneSpeed>7.)bed.tick(dt,DuneSpeed,Crescent,WindowRock);
 if(bed.dirty)WindowSkin(false);
 V eye=Eye->GetComponentLocation();
 V cone(cx+DuneSpeed*11.,cy+160,0);cone.Z=FloorAt(cone);
 double volume=FMath::Clamp(274./FMath::Max(98.,V::Dist(eye,cone)),.0,1.);
 Sound33=volume*(.43*FMath::Clamp(bed.air*4.,0.,1.)+.57*FMath::Clamp(bed.shock*.092,0.,1.));
 if(!bed.stream.empty()){
  TArray<V> verts,norm;TArray<FVector2D> uv;TArray<int32> ids;TArray<FColor> shades;
  auto cloud=[&](V at33,V chord,double size,uint8 alpha){
   int start=verts.Num();
   V n=(eye-at33).GetSafeNormal();
   V right=V::CrossProduct(chord,n).GetSafeNormal()*size;
   verts.Append({at33-chord-right,at33-chord+right,at33+chord+right,at33+chord-right});
   ids.Append({start,start+1,start+2,start,start+2,start+3});
   uv.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(1,1),FVector2D(0,1)});
   for(int i=0;i<4;i++){norm.Add(n);shades.Add(FColor(122,70,34,alpha));}
  };
  for(int i=0;i<int(bed.stream.size());++i){
   auto& g=bed.stream[i];V p(g.px,g.py,g.pz),velocity(g.vx,g.vy,g.vz);
   // Superpose a fine granular core and a diffuse, wind-sheared veil.
   V side(-velocity.Z,velocity.X,velocity.Y);
   V scatter=side.GetSafeNormal()*(1.9*sin(g.px*2.7+g.py));
   cloud(p,velocity*.0038,.68*g.size,187);
   cloud(p+scatter,velocity*.0031,.47*g.size,144);
   if(i%2==0)cloud(p,velocity*.023,6.12*g.size,53);
   if(i%9==0&&p.Z<FloorAt(p)+95)cloud(p+V(18,0,9),V(44,0,10),22.,23);
  }
  Veil33->CreateMeshSection(0,verts,ids,norm,uv,shades,{},false);
 }else if(Veil33->GetNumSections())Veil33->ClearAllMeshSections();
 if((WindowFilm||(!Film&&nearSite(Pos.X,Pos.Y)&&FParse::Param(FCommandLine::Get(),TEXT("ControlLog"))))&&int(Time*5)!=int((Time-dt)*5)){
  UE_LOG(LogTemp,Display,TEXT("SILL t=%.3f x=%.1f y=%.1f boots=%d print=%.4f valve=%d source=%.7f air=%.7f bed=%.7f peak=%.4f slip=%.4f drift=%.3f error=%.10f wind=%.3f filled=%.7f gap=%.2f walk=%.2f camera=%.2f"),
   Time,Pos.X-cx,Pos.Y-cy,bed.boots,bed.depth,int(bed.open),bed.supplied,bed.air,bed.landed,bed.peak,bed.slip,bed.drift/FMath::Max(1.e-9,bed.landed),bed.error(),DuneSpeed,bed.filled,
   WindowRock.gap(eye.X,eye.Y,eye.Z),WindowRock.aisle(Pos.X,Pos.Y,FloorAt(Pos)),eye.Z-FloorAt(eye));
 }
}
void ABasinPilot::WatchWindow(double t){
 using namespace Sill33;
 auto p=[&](double u,double v,double h){
  V loc(cx+u,cy+v,0);loc.Z=FloorAt(loc)+h;return loc;
 };
 auto fixed=[](double u,double v,double h){return V(cx+u,cy+v,cz+h);};
 auto shot=[&](V a,V b,double fov){
  Eye->SetFieldOfView(fov);
  Eye->SetWorldLocationAndRotation(a,(b-a).Rotation());
 };
 if(t<4.7){
  double u=t/4.7;
  shot(p(-4080+1890*u,-1330+805*u,1165-730*u),fixed(-160,0,815),80.);
 }else if(t<8.3){
  double u=(t-4.7)/3.6;
  shot(p(-861+217*u,-153+25*u,60+11*u),p(-797+212*u,-98,1),57.);
 }else if(t<11.6){
  double u=(t-8.3)/3.3;
  shot(p(-494+394*u,-153,118+64*u),fixed(0,125,465+244*u),79.);
 }else if(t<14.4){
  double u=(t-11.6)/2.8;
  shot(fixed(-188+99*u,-40,571-64*u),fixed(0,160,784-210*u),48.);
 }else if(t<17.9){
  double u=(t-14.4)/3.5;
  shot(p(435+59*u,-125+41*u,96-32*u),fixed(90,160,79),58.);
 }else if(t<21.6){
  double u=(t-17.9)/3.7;
  shot(p(520+61*u,-220+163*u,92+296*u),fixed(0,131,321),71.);
 }else if(t<24.5){
  double u=(t-21.6)/2.9;
  shot(p(435+59*u,-125+41*u,96-32*u),fixed(90,160,79),58.);
 }else if(t<28.2){
  double u=(t-24.5)/3.7;
  shot(p(-155-155*u,-146,114+165*u),fixed(49+81*u,144,195),72.);
 }else if(t<31.6){
  double u=(t-28.2)/3.4;
  shot(fixed(325-206*u,-23,498+173*u),p(82,160,12),64.);
 }else if(t<35.3){
  double u=(t-31.6)/3.7;
  shot(p(426+87*u,95-107*u,37+31*u),p(194,157,28),58.);
 }else if(t<38.4){
  double u=(t-35.3)/3.1;
  shot(p(637+217*u,-136+55*u,34+32*u),p(87,-96,33),63.);
 }else{
  double u=(t-38.4)/3.6;
  shot(p(1589+1711*u,40+705*u,357+1087*u),fixed(-51,34,495+55*u),73.);
 }
}
