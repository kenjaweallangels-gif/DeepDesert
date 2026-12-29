void ABasinPilot::BuildShelf(){
 using namespace Shelf34;
 TArray<uint8> file;
 if(!FFileHelper::LoadFileToArray(file,*(FPaths::ProjectContentDir()/TEXT("Shelf34.bin")))||file.Num()<20){
  UE_LOG(LogTemp,Error,TEXT("Missing shelf mesh"));return;
 }
 uint32 h[5];FMemory::Memcpy(h,file.GetData(),20);
 static_assert(sizeof(Cell)==16);
 if(h[0]!=0x34464853||h[3]!=nx||h[4]!=ny||h[2]%3||20LL+32LL*h[1]+4LL*h[2]+16LL*nx*ny!=file.Num()){
  UE_LOG(LogTemp,Error,TEXT("Invalid shelf mesh"));return;
 }
 const int nv=int(h[1]),ni=int(h[2]);
 Shelf.site.resize(nx*ny);
 FMemory::Memcpy(Shelf.site.data(),file.GetData()+20+32*nv+4*ni,nx*ny*sizeof(Cell));
 Shelf.init(Crescent);
 auto* part=NewObject<UProceduralMeshComponent>(this);
 part->SetupAttachment(RootComponent);part->SetMobility(EComponentMobility::Movable);
 part->SetCollisionEnabled(ECollisionEnabled::NoCollision);part->RegisterComponent();
 TArray<V> verts,norm;TArray<FColor> tints;TArray<int32> ids;
 verts.Reserve(nv);norm.Reserve(nv);tints.Reserve(nv);
 for(int i=0;i<nv;++i){
  float v[8];FMemory::Memcpy(v,file.GetData()+20+i*32,32);
  verts.Add(V(mx+v[0],my+v[1],cz+v[2]));norm.Add(V(v[3],v[4],v[5]));
  double value=v[6]*(1.-.24*v[7]);
  tints.Add(RockColour37(396727+i,FColor(255*value,(244+18*v[7])*value,(231+38*v[7])*value)));
 }
 ids.SetNumUninitialized(ni);FMemory::Memcpy(ids.GetData(),file.GetData()+20+32*nv,4*ni);
 part->CreateMeshSection(0,verts,ids,norm,{},tints,{},false);
 auto* mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M39_Strata34.M39_Strata34"));
 part->SetMaterial(0,mat);
 // Each pebble has a closed, chamfered hull. The bottom is embedded;
 // if its support recedes its centre falls, while new deposits can bury it.
 Gravel34=NewObject<UProceduralMeshComponent>(this);
 Gravel34->SetupAttachment(RootComponent);Gravel34->SetMobility(EComponentMobility::Movable);
 Gravel34->SetCollisionEnabled(ECollisionEnabled::NoCollision);Gravel34->RegisterComponent();
 verts.Reset();norm.Reset();tints.Reset();ids.Reset();
 FRandomStream r(343407);
 constexpr int sides=9;
 for(int k=0;k<19600;++k){
  double px=mx+r.FRandRange(-976,976),py=my+r.FRandRange(-385,385);
  int idx=Shelf.id(px,py);
  const auto& g=Shelf.site[idx];
  double cluster=FMath::SmoothStep(.31,.77,.48+FMath::PerlinNoise2D(FVector2D(px*.034,py*.029))*.82);
  if(r.FRand()>.014+.91*cluster*g.edge+.092*cluster)continue;
  double z=FloorAt(V(px,py,0));
  if(z<cz+g.top-.6)continue;
  double size=(.82+6.6*pow(r.FRand(),3.4))*(.48+.85*g.edge),angle=r.FRandRange(0,6.28);
  V a(cos(angle)*size,sin(angle)*size,0),b(-a.Y,a.X,0);b*=r.FRandRange(.48,.92);
  double thick=size*r.FRandRange(.29,.64),tilt=r.FRandRange(-.21,.21);
  V centre(px,py,z-thick*.22);
  int start=verts.Num(),tone=r.RandRange(113,233);
  auto put=[&](V v,double dark){
   verts.Add(centre+v);norm.Add(V::ZeroVector);
   tints.Add(FColor(tone*dark,tone*.94*dark,tone*.9*dark));
  };
  put(V(0,0,-thick),.51);
  double direction[sides],fac[sides];
  for(int m=0;m<sides;m++){
   direction[m]=UE_DOUBLE_TWO_PI*(m+r.FRandRange(-.145,.145))/sides;
   fac[m]=r.FRandRange(.79,1.15);
  }
  constexpr double width[]={.72,1.,.86,.52},level[]={-.76,-.07,.53,.88};
  for(int layer=0;layer<4;layer++)for(int m=0;m<sides;m++){
   V off=(cos(direction[m])*a+sin(direction[m])*b)*fac[m]*width[layer]*r.FRandRange(.944,1.054);
   off.Z=thick*(level[layer]+r.FRandRange(-.085,.085))+tilt*off.X+.076*off.Y;
   put(off,.73+.09*layer);
  }
  put(V(0,0,thick),1.);
  auto facet=[&](int i,int j,int l){
   V normal=V::CrossProduct(verts[j]-verts[i],verts[l]-verts[i]).GetSafeNormal();
   norm[i]+=normal;norm[j]+=normal;norm[l]+=normal;ids.Append({i,l,j});
  };
  for(int m=0;m<sides;m++){
   int u=start+m+1,v=start+(m+1)%sides+1;
   facet(start,v,u);
   for(int layer=1;layer<=3;layer++){
    facet(u,v,v+sides);facet(u,v+sides,u+sides);
    u+=sides;v+=sides;
   }
   facet(u,v,verts.Num()-1);
  }
  for(int j=start;j<verts.Num();++j)norm[j].Normalize();
  Shingle35.parts.emplace_back(Outcrop35::local(centre),size,thick,start,verts.Num());
 }
 int stones=int(Shingle35.parts.size());
 GravelPoints34=MoveTemp(verts);GravelRest35=GravelPoints34;GravelNormals35=norm;GravelAxes35=norm;
 Gravel34->CreateMeshSection(0,GravelPoints34,ids,norm,{},tints,{},false);
 Gravel34->SetMaterial(0,mat);
 UE_LOG(LogTemp,Display,TEXT("SHELF vertices=%d faces=%d lag=%d"),nv,ni/3,stones);
}
void ABasinPilot::SettleShelf(double dt,bool reset){
 if(!Gravel34)return;
 bool changed=false;Resting34=0;Travel34=0.;
 if(reset)Shingle35.reset();
 else Shingle35.advance(dt,[&](double x,double y){
  V loc=Outcrop35::world({x,y,0.});
  return FMath::Max(FloorAt(loc),Shelf.top(loc.X,loc.Y))-Sill33::cz;
 });
 Falling34=Shingle35.moving;
 for(auto& c:Shingle35.parts){
  double drop=c.start.z-c.p.z;
  if(drop>.08)++Resting34;
  Travel34=FMath::Max(Travel34,drop);
  if(!c.dirty)continue;
  const V at=Outcrop35::world(c.p),start=Outcrop35::world(c.start);
  const FQuat q(c.spin.v.x,c.spin.v.y,c.spin.v.z,c.spin.w);
  for(int j=c.first;j<c.last;++j){
   GravelPoints34[j]=at+q.RotateVector(GravelRest35[j]-start);
   GravelNormals35[j]=q.RotateVector(GravelAxes35[j]);
  }
  changed=true;c.dirty=false;
 }
 if(changed)Gravel34->UpdateMeshSection(0,GravelPoints34,GravelNormals35,{},TArray<FColor>(),{});
}
void ABasinPilot::ShelfWind(){
 using namespace Shelf34;
 if(Shelf.site.empty())return;
 Shelf.shadows(Crescent,Blocks35.bodies);
 Shelf.advance(Crescent,DuneSpeed,[&](int k,int to,double q){
  double px=x(k%nx)+ox,py=y(k/nx)+oy;
  V drift(x(to%nx)+ox-px,y(to/nx)+oy-py,0);
  V origin(px,py,Shelf.soil.base[k]+Shelf.soil.pile[k]);
  // Sample visible grains in the same flow as the mass transfer. Their
  // ballistic trajectory stays close to the skin at ground level.
  auto& w=Shelf.wind;
  if(V::DistSquared(Eye->GetComponentLocation(),origin)<650.*650.){
   int grains=2+int(5.*FMath::Min(1.,q*7.));
   for(int g=0;g<grains;g++){
    double life=FMath::Clamp(drift.Size()*Sand36.FRandRange(.0038,.0068),.082,.236);
    V a=origin+V(Sand36.FRandRange(-1.6,1.6),Sand36.FRandRange(-1.6,1.6),0.);
    Arcs29.Add({a,drift,-Sand36.FRand()*.2,life,Sand36.FRandRange(.045,.162),q,4});
   }
   if(Sand36.FRand()<.29&&w.flow[k].shade<.25)
    Arcs29.Add({origin,drift*1.5,-Sand36.FRand()*.2,.295,Sand36.FRandRange(6.,14.),q,5});
  }
  bool veil=DuneSpray.FRand()<.075;
  double time=FMath::Clamp(drift.Size()*.0042,.09,.21);
  double size=veil?DuneSpray.FRandRange(5.,15.):DuneSpray.FRandRange(.18,.44);
  Arcs29.Add({origin,drift,-DuneSpray.FRand()*.2,time,size,q*4.8,veil?1:0});
 });
}
void ABasinPilot::ShelfStep(double dt){
 if(Shelf.site.empty())return;
 if(Shelf.soil.dirty||Falling34||Shingle35.moving)SettleShelf(dt,false);
 if(Shelf.soil.dirty)WindowSkin(false,true);
 if(!ShelfFilm&&!(Shelf34::nearby(Pos.X,Pos.Y)&&FParse::Param(FCommandLine::Get(),TEXT("ControlLog"))))return;
 if(int(Time*5)==int((Time-dt)*5))return;
 V eye=Eye->GetComponentLocation();
 UE_LOG(LogTemp,Display,TEXT("SHELF t=%.3f x=%.1f y=%.1f steps=%d wind=%.3f moved=%.7f bare=%d buried=%d cut=%.3f drift=%.3f error=%.10f camera=%.2f arch=%.2f blocked=%d settled=%d drop=%.3f"),
  Time,Pos.X-Shelf34::mx,Pos.Y-Shelf34::my,Shelf.soil.boots,DuneSpeed,Shelf.flux,Shelf.uncovered,Shelf.covered,
  Shelf.eroded,Shelf.raised,Shelf.soil.error(),eye.Z-FMath::Max(FloorAt(eye),Shelf.top(eye.X,eye.Y)),
  WindowRock.gap(eye.X,eye.Y,eye.Z),int(Shelf.blocked(Pos.X,Pos.Y)),Resting34,Travel34);
}
void ABasinPilot::WatchShelf(double t){
 using namespace Shelf34;
 auto p=[](double a,double b,double h){return V(mx+a,my+b,cz+h);};
 auto shot=[&](V at,V target,double fov){
  at.Z=FMath::Max(at.Z,FloorAt(at)+18.);
  Eye->SetFieldOfView(fov);
  Eye->SetWorldLocationAndRotation(at,(target-at).Rotation());
 };
 if(t<4.7){
  double u=t/4.7;
  shot(p(-1710+862*u,-575+511*u,569-436*u),p(20+379*u,14,177+121*u),63.);
 }else if(t<8.3){
  double u=(t-4.7)/3.6;
  shot(p(-426+234*u,-9-41*u,96-32*u),p(-97+117*u,191,134-12*u),66.);
 }else if(t<12.5){
  double u=(t-8.3)/4.2;
  shot(p(-248+91*u,33-13*u,61-27*u),p(-103+57*u,124,39-33*u),47.);
 }else if(t<16.8){
  double u=(t-12.5)/4.3;
  shot(p(-558+75*u,50-42*u,81-13*u),p(-446+65*u,-79,6),50.);
 }else if(t<20.6){
  double u=(t-16.8)/3.8;
  shot(p(-86-121*u,-12,217-179*u),p(-237-105*u,-3,20),62.);
 }else if(t<24.8){
  double u=(t-20.6)/4.2;
  shot(p(221+127*u,39+11*u,32+47*u),p(477+95*u,-64,-13),58.);
 }else if(t<28.4){
  double u=(t-24.8)/3.6;
  shot(p(-558+75*u,50-42*u,81-13*u),p(-446+65*u,-79,6),50.);
 }else if(t<32.3){
  double u=(t-28.4)/3.9;
  shot(p(459-404*u,-41,179+315*u),p(318-417*u,39+43*u,18),62.);
 }else if(t<36.4){
  double u=(t-32.3)/4.1;
  shot(p(171-151*u,-7,122+48*u),p(-538-248*u,11,45+72*u),69.);
 }else{
  double u=(t-36.4)/5.6;
  shot(p(-308-1481*u,55-1180*u,351+1248*u),p(185+516*u,24+354*u,0+320*u),66.);
 }
}
