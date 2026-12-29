// Build subdivided, closed skins in module space. Points on adjoining faces
// share rest positions, including the rounded bend at each press-brake seam.
void ABasinPilot::SkinModule(int index,UStaticMesh* box){
 auto* pivot=Modules[index].Get();
 UProceduralMeshComponent* shell=nullptr;
 int32 section=0;
 TArray<UStaticMeshComponent*> replace;
 for(auto child:pivot->GetAttachChildren()){
  auto* src=Cast<UStaticMeshComponent>(child.Get());
  if(src&&src!=Scanner.Get()&&src->GetStaticMesh()==box)replace.Add(src);
 }
 for(auto* src:replace){
  if(!shell){
   shell=NewObject<UProceduralMeshComponent>(this);
   shell->SetupAttachment(pivot);shell->SetMobility(EComponentMobility::Movable);
   shell->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   shell->RegisterComponent();
  }
  Sheet& S=Mounts[index].Skins.AddDefaulted_GetRef();
  const V half=src->GetRelativeScale3D().GetAbs()*50.;
  const FQuat q=src->GetRelativeRotation().Quaternion();
  const V c=src->GetRelativeLocation();
  const double fillet=FMath::Min(6.,half.GetMin()*.34);
  V inner=half-V(fillet);
  for(int axis=0;axis<3;axis++)for(int sign:{-1,1}){
   int u=(axis+1)%3,v=(axis+2)%3;
   int U=FMath::Clamp(FMath::CeilToInt(2*half[u]/21.),2,56);
   int W=FMath::Clamp(FMath::CeilToInt(2*half[v]/21.),2,56);
   auto dist=[&](double h,int i,int count){
    if(i==0)return -h;
    if(i==count+2)return h;
    return (h-fillet)*(2.*(i-1)/count-1.);
   };
   for(int y=0;y<=W+2;y++)for(int x=0;x<=U+2;x++){
    V p(0);p[axis]=sign*half[axis];p[u]=dist(half[u],x,U);p[v]=sign*dist(half[v],y,W);
    V a=p.BoundToBox(-inner,inner);
    V n=(p-a).GetSafeNormal();
    int k=S.Rest.Add(c+q.RotateVector(a+n*fillet));
    S.Normals.Add(q.RotateVector(n));
    S.UV.Add(FVector2D(.5+.5*p[u]/half[u],.5+.5*sign*p[v]/half[v]));
    if(x&&y)S.Tri.Append({k-U-4,k-1,k,k-U-4,k,k-U-3});
   }
  }
  S.Shape=S.Rest;
  shell->CreateMeshSection(section,S.Rest,S.Tri,S.Normals,S.UV,TArray<FColor>(),{},false);
  shell->SetMaterial(section++,src->GetMaterial(0));
  src->DestroyComponent();
 }
 Shells.Add(shell);
}

// Plastic indentation with an outward lip and a pair of flanking creases.
// Yield depends on penetration at the strongest sample in this time step.
void ABasinPilot::UpdateSteel(){
 for(int i=0;i<Mounts.Num();i++){
  auto& M=Mounts[i];
  bool reset=Attack<0&&M.Buckle>0;
  if(!Shells[i]||(!reset&&M.Pressure<=1.5)){M.Pressure=0;continue;}
  double amount=FMath::Min(55.,(M.Pressure-1.5)*.62)*FMath::Min(1.,ContactStep*30);
  double span=FMath::Clamp(95.+M.Pressure*1.25,106.,235.);
  V dir=M.Punch;
  V rib=V::CrossProduct(dir,FMath::Abs(dir.Z)<.8?V::UpVector:V::RightVector).GetSafeNormal();
  double maxShift=0;
  for(int j=0;j<M.Skins.Num();j++){
   Sheet& S=M.Skins[j];
   if(reset)S.Shape=S.Rest;
   else for(int k=0;k<S.Shape.Num();k++){
    V delta=S.Shape[k]-M.StrikeAt;
    double along=V::DotProduct(delta,dir);
    double d2=FMath::Max(0.,delta.SizeSquared()-.86*along*along)/(span*span);
    if(d2>4.)continue;
    double g=exp(-2.6*d2);
    double edge=exp(-14*FMath::Square(d2-.76));
    double fold=sin(V::DotProduct(delta,rib)*.066)*exp(-1.6*d2);
    V offset=S.Shape[k]-S.Rest[k]+dir*(amount*(g-.175*edge+.24*fold));
    S.Shape[k]=S.Rest[k]+offset.GetClampedToMaxSize(105.);
   }
   TArray<V> normals;
   if(reset)normals=S.Normals;
   else{
    normals.Init(V::ZeroVector,S.Shape.Num());
    for(int k=0;k<S.Tri.Num();k+=3){
     int a=S.Tri[k],b=S.Tri[k+1],c=S.Tri[k+2];
     V n=V::CrossProduct(S.Shape[c]-S.Shape[a],S.Shape[b]-S.Shape[a]).GetSafeNormal();
     normals[a]+=n;normals[b]+=n;normals[c]+=n;
    }
    for(int k=0;k<normals.Num();k++){
     normals[k]=(normals[k]+S.Normals[k]*.22).GetSafeNormal();
     maxShift=FMath::Max(maxShift,V::Distance(S.Rest[k],S.Shape[k]));
    }
   }
   Shells[i]->UpdateMeshSection(j,S.Shape,normals,S.UV,TArray<FColor>(),{});
  }
  if(WormFilm||reset)UE_LOG(LogTemp,Display,TEXT("STEEL t=%.3f module=%d shift=%.2f detached=%d reset=%d"),Time,i,maxShift,int(M.Released),int(reset));
  M.Buckle=maxShift;M.Pressure=0;
 }
}
