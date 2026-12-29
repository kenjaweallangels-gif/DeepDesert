// Each tooth has seven circular cross sections. Test their moving centreline
// in the harvester's tilted local frame, before uploading the vertex buffer.
void ABasinPilot::ToothContact(TArray<V>& Teeth,double Dt){
 if(Attack<11||Attack>21||!Rig->IsVisible())return;
 const FTransform Local=Maw->GetComponentTransform().GetRelativeTransform(Rig->GetComponentTransform());
 const FBox solids[]={
  FBox(V(-2210,-1130,230),V(2160,1130,1100)),
  FBox(V(-1890,-1575,-44),V(1890,-1060,543)),
  FBox(V(-1890,1060,-44),V(1890,1575,543)),
  FBox(V(845,396,1060),V(2030,1110,1770)),
  FBox(V(-1500,-557,1090),V(-208,557,1560))
 };
 int hits=0;
 for(int k=0;k+55<Teeth.Num();k+=56){
  V root=Local.TransformPosition((Teeth[k]+Teeth[k+4])*.5);
  V tip=Local.TransformPosition((Teeth[k+48]+Teeth[k+52])*.5);
  V axis=(root-tip).GetSafeNormal();
  V retreat(0);
  bool hit=false;
  for(int j=0;j<=6;j++){
   int idx=k+j*8;
   V point=Local.TransformPosition((Teeth[idx]+Teeth[idx+4])*.5);
   double r=V::Distance(Teeth[idx],Teeth[idx+4])*.5+7;
   if(FMath::Abs(point.X)>3100||FMath::Abs(point.Y)>2020||point.Z>2680||point.Z< -460)continue;
   for(int m=0;m<Mounts.Num();m++){
    auto& M=Mounts[m];
    if(M.Released)continue;
    V inset=M.Extent+V(r)-(point-M.Center).GetAbs();
    double depth=inset.GetMin();
    if(depth<=0)continue;
    hit=true;
    if(depth>M.Pressure){
     M.StrikeAt=(point-M.Center).BoundToBox(-M.Extent,M.Extent);
     M.Pressure=depth;
     V inward=(-M.StrikeAt).GetSafeNormal();
     M.Punch=(inward*.74-axis*.54).GetSafeNormal();
    }
    M.Damage+=Dt*FMath::Min(2.,depth/42.);
    if(M.Damage<.22+M.Extent.Size()*.00055)continue;
    auto* piece=Modules[m].Get();
    auto orientation=Rig->GetComponentQuat();
    V P0=piece->GetComponentLocation();
    M.Speed=(P0-M.Last)/FMath::Max(.001,Dt);
    M.Speed=M.Speed.GetClampedToMaxSize(1600.);
    V push=orientation.RotateVector(-axis);
    M.Speed+=push*(420+depth*1.72)+orientation.RotateVector((M.Center-V(0,0,720)).GetSafeNormal())*410;
    V lever=orientation.RotateVector((point-M.Center).GetSafeNormal());
    M.Spin=V::CrossProduct(lever,push)*(3.1+depth*.009)+V(.34,-.23,.21);
    Strike(P0+orientation.RotateVector(M.StrikeAt),push);
    piece->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
    M.Released=true;Released++;Clang=1;
    UE_LOG(LogTemp,Display,TEXT("SHEAR t=%.3f module=%d depth=%.1f speed=%.1f"),Time,m,depth,M.Speed.Size());
   }
   for(auto& solid:solids){
    FBox shell=solid.ExpandBy(r);
    V p=point+retreat;
    if(!shell.IsInside(p))continue;
    hit=true;
    // Back the tooth out along its shaft to the first exit face.
    double dist=1.e7;
    for(int a=0;a<3;a++)if(FMath::Abs(axis[a])>.001){
     double bound=axis[a]>0?shell.Max[a]:shell.Min[a];
     dist=FMath::Min(dist,(bound-p[a])/axis[a]);
    }
    retreat+=axis*(dist+1);
   }
  }
  if(hit)hits++;
  if(!retreat.IsNearlyZero()){
   V move=Local.InverseTransformVector(retreat);
   for(int i=0;i<56;i++)Teeth[k+i]+=move;
  }
 }
 if(hits&&!BiteCount)Clang=1;
 BiteCount=hits;
}
void ABasinPilot::MoveModules(double Dt){
 if(Attack<0){Wall.Reset();Hooks.Reset();}
 for(int i=0;i<Mounts.Num();i++){
  auto& M=Mounts[i];auto* node=Modules[i].Get();
  if(Attack<0){
   if(M.Released){
    node->AttachToComponent(Rig,FAttachmentTransformRules::KeepRelativeTransform);
    node->SetRelativeLocationAndRotation(M.Center,R::ZeroRotator);
    node->SetVisibility(true,true);
   }
   M.Damage=M.Age=0; M.Released=false;M.LastImpact=-1;M.Rebounds=0;
   Released=BiteCount=0; Clang=Thud=0;
  }
  if(!M.Released){M.Last=node->GetComponentLocation();continue;}
  if(M.Age>3.5)continue;
  M.Age+=Dt;
  V p=node->GetComponentLocation();
  V gravity(0,0,-981);
  p+=Dt*(M.Speed+.5*Dt*gravity);
  M.Speed+=Dt*gravity;
  Rebound(i,p,Dt);
  FQuat rot=FQuat(M.Spin.GetSafeNormal(),M.Spin.Size()*Dt)*node->GetComponentQuat();
  node->SetWorldLocationAndRotation(p,rot);
  if(p.Z< -6650||M.Age>3.5){
   node->SetVisibility(false,true);M.Age=4;
  }
 }
}
// The loose load starts to spill only after the deck exceeds the material's
// repose angle. Chunks retain translational and angular velocity at release.
void ABasinPilot::Pour(double Dt){
 if(Attack<0){Poured=0; Spill->SetVisibility(false);return;}
 double slope=acos(FMath::Clamp(Rig->GetUpVector().Z,-1.,1.));
 if(slope<.56&&!Poured)return;
 int limit=FMath::Clamp(int((slope-.56)*1450.),Poured,Fragments.Num());
 auto rig=Rig->GetComponentTransform();
 TArray<FTransform> xf;xf.Reserve(Fragments.Num());
 bool any=false;
 for(int i=0;i<Fragments.Num();i++){
  auto& piece=Fragments[i];
  if(i>=Poured&&i<limit){
   double side=RollRad>0?1.:-1.;
   V edge=FMath::Abs(PitchRad)>FMath::Abs(RollRad)?V(-205,425*sin(i*3.23),1595):V(-880+550*cos(i*4.3),side*583,1580);
   piece.P=rig.TransformPosition(edge);
   piece.U=V(0,0,FallRate)+V::CrossProduct(V(-RollRate,-PitchRate,0),rig.TransformVector(edge-V(178,0,752)))+
    rig.TransformVector(V(578+124*cos(i*3.),276*side+185*sin(i*12.),159+96*sin(i*5.)));
   piece.Age=0;
  }
  double size=0;
  if(i<limit&&piece.Age>=0&&piece.Age<3){
   piece.P+=Dt*piece.U-V(0,0,490.5*Dt*Dt);piece.U.Z-=981*Dt;piece.Age+=Dt;
   if(piece.P.Z> -6200){size=.26+.14*sin(i*23.);any=true;}
  }
  xf.Add(FTransform(R(31*i,16*i,0),i<limit?piece.P:V(0),V(size*1.3,size,size*.8)));
 }
 Poured=limit;
 Spill->SetVisibility(any);
 if(any)Spill->BatchUpdateInstancesTransforms(0,xf,true,true,true);
}

// Heat and fragments originate at the broken fixture, in world space.
void ABasinPilot::Strike(V Origin,V Outward){
 auto* arc=Arcs[Released%Arcs.Num()].Get();
 arc->SetWorldLocation(Origin);
 arc->SetIntensity(5100);
 FRandomStream random(198+Released);
 for(int j=0;j<39;j++){
  V ray=random.VRand()+Outward*.53+V(0,0,.33);
  Sparks.Add({Origin,ray*random.FRandRange(241,1340),Time});
 }
}
void ABasinPilot::Flash(){
 if(Attack<0)Sparks.Reset();
 for(auto& lamp:Arcs)if(lamp->Intensity>0){
  double e=lamp->Intensity*exp(-9*ContactStep);
  lamp->SetIntensity(Attack<0||e<1?0:e);
 }
 if(Sparks.IsEmpty()){
  if(Shards->IsVisible()){Shards->ClearInstances();Shards->SetVisibility(false);}
  return;
 }
 TArray<FTransform> chips;
 for(int k=Sparks.Num()-1;k>=0;k--){
  auto& c=Sparks[k];double age=Time-c.Born;
  if(age>.67){Sparks.RemoveAtSwap(k); continue;}
  V p=c.Origin+c.U*age-V(0,0,490.5*age*age);
  double width=.044*(1-age/.68);
  chips.Add(FTransform((c.U-V(0,0,981*age)).Rotation(),p,V(.29,width,width)));
 }
 Shards->ClearInstances();
 if(!chips.IsEmpty())Shards->AddInstances(chips,false,true,false);
 Shards->SetVisibility(!chips.IsEmpty());
}

// Track material points in world space, including head translation and flexion.
void ABasinPilot::SampleMouth(const TArray<V>& points,bool teeth){
 auto& surface=teeth?Hooks:Wall;
 const int stride=teeth?8:1;
 bool first=surface.Num()!=points.Num()/stride;
 if(first)surface.SetNum(points.Num()/stride);
 const auto pose=Maw->GetComponentTransform();
 for(int i=0;i<surface.Num();i++){
  int j=i*stride;
  V a=points[j],b=teeth?points[j+4]:a;
  V p=pose.TransformPosition((a+b)*.5);
  auto& pt=surface[i];
  pt={p,first?p:pt.P,.5*V::Distance(a,b)};
 }
}

void ABasinPilot::Rebound(int index,V& p,double dt){
 auto& m=Mounts[index];
 if(Wall.IsEmpty()||Attack>=31||dt<1.e-5)return;
 const auto rot=Modules[index]->GetComponentQuat();
 // Rounded proxy with the three principal radii of the detached assembly.
 auto support=[&](V n){return (rot.UnrotateVector(n)*m.Extent).Size();};
 const double reach=m.Extent.GetMax()+110;
 double best=0;
 V normal(0),wallSpeed(0);
 bool enamel=false;
 auto contact=[&](V q,V delta,double radius,bool tooth){
  V d=p-q;
  double dist=d.Size();
  if(dist<.01||dist>reach)return;
  V n=d/dist;
  double depth=radius+support(n)-dist;
  if(depth<=best)return;
  // Teeth can retract by a whole panel in one tick. Do not treat this
  // geometric correction as a physical launch velocity.
  best=depth;normal=n;wallSpeed=(delta/dt).GetClampedToMaxSize(3400.);
  enamel=tooth;
 };
 // Refine closest vertex to the adjacent triangles, including the U seam.
 int closest=-1;
 double d2=FMath::Square(reach+260);
 for(int j=0;j<Wall.Num();j++){
  double r=V::DistSquared(p,Wall[j].P);
  if(r<d2){d2=r;closest=j;}
 }
 constexpr int ring=256;
 auto tri=[&](int i,int j,int k){
  auto& a=Wall[i];auto& b=Wall[j];auto& c=Wall[k];
  V q=FMath::ClosestPointOnTriangleToPoint(p,a.P,b.P,c.P);
  V weights=FMath::ComputeBaryCentric2D(q,a.P,b.P,c.P);
  V previous=a.Prev*weights.X+b.Prev*weights.Y+c.Prev*weights.Z;
  contact(q,q-previous,0,false);
 };
 if(closest>=0)for(int row:{closest/ring-1,closest/ring}){
  if(row<0||(row+1)*ring>=Wall.Num())continue;
  for(int col:{closest-1,closest}){
   int a=row*ring+(col+ring)%ring,b=row*ring+(col+1)%ring;
   tri(a,a+ring,b+ring);tri(b+ring,b,a);
  }
 }
 // Tapered moving segments through the centres of the seven tooth sections.
 for(int j=1;j<Hooks.Num();j++)if(j%7){
  auto& a=Hooks[j-1];auto& b=Hooks[j];
  if(V::DistSquared(p,b.P)>FMath::Square(reach+260))continue;
  V edge=b.P-a.P;
  double f=FMath::Clamp(V::DotProduct(p-a.P,edge)/FMath::Max(1.,edge.SizeSquared()),0.,1.);
  V q=a.P+edge*f;
  contact(q,q-FMath::Lerp(a.Prev,b.Prev,f),FMath::Lerp(a.R,b.R,f),true);
 }
 if(best<=0)return;
 p+=normal*FMath::Min(best*.68,dt*1540.);
 V relative=m.Speed-wallSpeed;
 double closing=-V::DotProduct(relative,normal);
 if(closing<=0)return;
 V slip=relative+normal*closing;
 double restitution=closing<95?0.:(enamel?.29:.14);
 V friction=slip.GetClampedToMaxSize(.31*closing);
 m.Speed+=normal*((1+restitution)*closing)-friction;
 m.Spin=(m.Spin*.85+V::CrossProduct(normal,friction)*(.67/support(normal))).GetClampedToMaxSize(5.5);
 if(closing>95&&m.Age-m.LastImpact>.12){
  ++m.Rebounds;m.LastImpact=m.Age;
  Thud=FMath::Max(Thud,FMath::Min(1.,closing/1250.));
  if(enamel)Clang=FMath::Max(Clang,.31*Thud);
  UE_LOG(LogTemp,Display,TEXT("REBOUND t=%.3f module=%d speed=%.1f exit=%.1f surface=%s wall=%.1f x=%.0f y=%.0f z=%.0f"),Time,index,closing,V::DotProduct(m.Speed-wallSpeed,normal),enamel?TEXT("tooth"):TEXT("fold"),wallSpeed.Size(),p.X,p.Y,p.Z);
 }
}
