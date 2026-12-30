namespace Outcrop35{
 V world(Spall35::Vec p){return V(Shelf34::mx+p.x,Shelf34::my+p.y,Sill33::cz+p.z);}
 V vec(Spall35::Vec p){return V(p.x,p.y,p.z);}
 Spall35::Vec local(V p){return {p.X-Shelf34::mx,p.Y-Shelf34::my,p.Z-Sill33::cz};}
}
void ABasinPilot::BuildSpall(){
 if(Shelf.site.empty())return;
 TArray<uint8> file;
 if(!FFileHelper::LoadFileToArray(file,*(FPaths::ProjectContentDir()/TEXT("Spall35.bin")))){
  UE_LOG(LogTemp,Error,TEXT("Missing Spall35.bin"));return;
 }
 auto component=[&](){
  auto* p=NewObject<UProceduralMeshComponent>(this);
  p->SetupAttachment(RootComponent);p->SetMobility(EComponentMobility::Movable);
  p->SetCollisionEnabled(ECollisionEnabled::NoCollision);p->RegisterComponent();return p;
 };
 TArray<FColor> tints;TArray<FVector2D> uv,layer;TArray<int32> ids;
 auto mesh=[&](const Spall35::Body& a,const unsigned char* data,int nv,int ni){
  for(int j=0;j<nv;++j){
   float sample[6];FMemory::Memcpy(sample,data+24*j,24);
   V off(sample[0],sample[1],sample[2]),n(sample[3],sample[4],sample[5]);
   V p=Outcrop35::vec(a.rest)+off;
   BlockSource35.Add(off);BlockNormals35.Add(n);uv.Emplace(p.X,p.Y);layer.Emplace(p.Z,0.);
   double dark=FMath::Clamp(.765-.125*n.Y+.062*n.Z,.57,.96);
   tints.Add(FColor(255*dark,250*dark,239*dark));
  }
  for(int j=0;j<ni;++j){
   int32 index;FMemory::Memcpy(&index,data+24*nv+4*j,4);
   if(index<0||index>=nv)return false;
   ids.Add(a.first+index);
  }
  return true;
 };
 if(!Blocks35.load(file.GetData(),file.Num(),mesh)){
  Blocks35.bodies.clear();UE_LOG(LogTemp,Error,TEXT("Invalid Spall35.bin"));return;
 }
 Plate35=component();Loft35=component();Loft35->SetCastShadow(false);
 Loft35->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Fall33.Fall33")));
 BlockPoints35.SetNumUninitialized(BlockSource35.Num());BlockUp35.SetNumUninitialized(BlockSource35.Num());
 DrawSpall(true);
 Plate35->CreateMeshSection(0,BlockPoints35,ids,BlockUp35,uv,layer,{}, {},tints,{},false);
 Plate35->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M42_Flake35.M42_Flake35")));
 UE_LOG(LogTemp,Display,TEXT("SPALL count=%d vertices=%d faces=%d"),int(Blocks35.bodies.size()),BlockSource35.Num(),ids.Num()/3);
}
void ABasinPilot::DrawSpall(bool first){
 ParallelFor(int(Blocks35.bodies.size()),[&](int i){
  const auto& a=Blocks35.bodies[i];
  V pos=Outcrop35::world(a.p);
  FQuat rot(a.rot.v.x,a.rot.v.y,a.rot.v.z,a.rot.w);
  for(int j=a.first;j<a.first+a.count;++j){
   BlockPoints35[j]=pos+rot.RotateVector(BlockSource35[j]);
   BlockUp35[j]=rot.RotateVector(BlockNormals35[j]);
  }
 });
 if(!first)Plate35->UpdateMeshSection(0,BlockPoints35,BlockUp35,{},TArray<FColor>(),{});
}
void ABasinPilot::ResetSpall(){
 Blocks35.reset();Fine35.Reset();SpallRng.Reset();Clink35=0;Blows35=0;
 if(Plate35)DrawSpall(false);
 if(Loft35)Loft35->ClearAllMeshSections();
}
void ABasinPilot::SpallStep(double dt){
 if(!Plate35)return;
 auto& sim=Blocks35;
 bool wasMoving=sim.elapsed>=0&&sim.resting<int(sim.bodies.size());
 sim.tick(dt,Shelf,Crescent);
 if(sim.elapsed>=0&&(wasMoving||sim.resting<int(sim.bodies.size())))DrawSpall(false);
 V eye=Eye->GetComponentLocation();
 for(const auto& hit:sim.events){
  V where=Outcrop35::world(hit.at);
  Shingle35.hit(hit);
  double energy=FMath::Clamp(.077*sqrt(hit.joule),.0,1.);
  double amp=energy*FMath::Min(1.,391./FMath::Max(1.,V::Dist(eye,where)));
  if(hit.sand)ImpactSound=FMath::Max(ImpactSound,.76*amp);
  else if(amp>Clink35){
   Clink35=amp;Pitch35=SpallRng.FRandRange(580.,1050.)*(1.-.53*energy);
  }
  ++Blows35;
  if(energy<.14||Fine35.Num()>520)continue;
  int duration=hit.sand?int(3+13*energy):int(1+4*energy);
  for(int j=0;j<duration;j++){
   double a=SpallRng.FRandRange(0.,6.28),speed=SpallRng.FRandRange(51.,217.)*energy;
   V velocity=V(cos(a)*speed,sin(a)*speed,SpallRng.FRandRange(49.,198.)*energy)+Outcrop35::vec(hit.dir)*27.;
   Fine35.Add({where,velocity,0.,SpallRng.FRandRange(.61,1.72),energy*SpallRng.FRandRange(21.,64.),energy});
  }
 }
 TArray<V> verts,norm;TArray<int32> ids;TArray<FColor> color;TArray<FVector2D> uv;
 for(int k=Fine35.Num()-1;k>=0;k--){
  auto& c=Fine35[k];c.age+=dt;
  if(c.age>=c.life){Fine35.RemoveAtSwap(k);continue;}
  double t=c.age/c.life;
  c.vel+=(V(DuneSpeed*11.,0,-16.)-c.vel)*FMath::Min(1.,dt*3.4);
  c.pos+=c.vel*dt;
  c.pos.Z=FMath::Max(FloorAt(c.pos)+2.,c.pos.Z);
  V n=(eye-c.pos).GetSafeNormal();double size=(.26+.93*t)*c.size;
  V a=V::CrossProduct(V::UpVector,n).GetSafeNormal()*size,b=V::CrossProduct(n,a)*.88;
  int start=verts.Num();
  verts.Append({c.pos-a-b,c.pos+a-b,c.pos+a+b,c.pos-a+b});
  ids.Append({start,start+1,start+2,start,start+2,start+3});
  uv.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(1,1),FVector2D(0,1)});
  for(int m=0;m<4;m++){norm.Add(n);color.Add(FColor(160,94,46,uint8(142*c.q*FMath::Square(1.-t)*FMath::Min(1.,t*22.))));}
 }
 if(verts.Num())Loft35->CreateMeshSection(0,verts,ids,norm,uv,color,{},false);
 else if(Loft35->GetNumSections())Loft35->ClearAllMeshSections();
}
void ABasinPilot::CheckSpall(double dt){
 if(!SpallFilm&&!(Shelf34::nearby(Pos.X,Pos.Y)&&FParse::Param(FCommandLine::Get(),TEXT("ControlLog"))))return;
 if(int(Time*5)==int((Time-dt)*5))return;
 V camera=Eye->GetComponentLocation();
 double clearance=Blocks35.gap(Outcrop35::local(camera));
 for(auto& c:Blocks35.bodies)clearance=FMath::Min(clearance,V::Dist(camera,Outcrop35::world(c.p))-c.bound);
 UE_LOG(LogTemp,Display,TEXT("SPALL t=%.3f clock=%.3f free=%d rest=%d landed=%d pair=%d rock=%d dents=%d peak=%.4f packed=%.7f turn=%.3f range=%.3f hits=%d dust=%d kicked=%d bumps=%d roll=%.4f travel=%.3f wind=%.3f error=%.10f ground=%.2f clearance=%.3f"),
 Time,Blocks35.elapsed,Blocks35.launched,Blocks35.resting,Blocks35.landed,Blocks35.clacks,Blocks35.contacts,
 Blocks35.grooves,Blocks35.peak,Blocks35.compact,Blocks35.turn,Blocks35.run,Blows35,Fine35.Num(),Shingle35.kicks,Shingle35.bumps,
 Shingle35.roll,Shingle35.travel,DuneSpeed,Shelf.soil.error(),camera.Z-FloorAt(camera),clearance);
}
void ABasinPilot::WatchSpall(double t){
 auto p=[](double x,double y,double z){return Outcrop35::world({x,y,z});};
 auto shot=[&](V a,V b,double f){
  a.Z=FMath::Max(a.Z,FloorAt(a)+22.);
  Eye->SetFieldOfView(f);Eye->SetWorldLocationAndRotation(a,(b-a).Rotation());
 };
 // Identical lens and trajectory 900 frames apart for direct comparison.
 if(t<4.2||(t>=30.3&&t<33.45)){
  double u=(t<4.2?t:t-30.)/4.2;
  shot(p(-622+361*u,-43+47*u,54+71*u),p(106-130*u,181,101+23*u),67);
 }else if(t<7.1){
  double u=(t-4.2)/2.9;
  shot(p(-48-99*u,14+23*u,78+65*u),p(-34-83*u,136,135+36*u),53);
 }else if(t<10.9){
  double u=(t-7.1)/3.8;
  shot(p(-315+74*u,-42+18*u,136-71*u),p(-132,127,115-87*FMath::SmoothStep(.1,.74,u)),69);
 }else if(t<14.8){
  double u=(t-10.9)/3.9;
  shot(p(26+74*u,-51+27*u,46-33*u),p(-73,95,92-72*FMath::SmoothStep(.18,.71,u)),69);
 }else if(t<18.95){
  double u=(t-14.8)/4.15;
  shot(p(-152+108*u,-64+19*u,325+45*u),p(-31,118,158-129*FMath::SmoothStep(.13,.74,u)),58);
 }else if(t<22.5){
  double u=(t-18.95)/3.55;
  shot(p(227-72*u,-38-18*u,192-126*u),p(26,104,161-142*FMath::SmoothStep(.22,.74,u)),58);
 }else if(t<26.2){
  double u=(t-22.5)/3.7;
  shot(p(-219+121*u,-41,29-5*u),p(-54+98*u,53,5),52);
 }else if(t<30.3){
  double u=(t-26.2)/4.1;
  shot(p(141-155*u,-82+32*u,159-64*u),p(19-113*u,74,7),58);
 }else if(t<37.95){
  double u=(t-33.45)/4.5;
  shot(p(229-97*u,33-63*u,11+30*u),p(-120,51,14+23*u),58);
 }else{
  double u=(t-37.95)/4.05;
  shot(p(309+91*u,-51+40*u,148+1161*u),p(-32-430*u,113+165*u,4+244*u),71);
 }
}
