{
 constexpr int tile40=Mesa40::tile;
 auto* stone40=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M42_Strata34.M42_Strata34"));
 int drawn40=0;
 for(const auto& face:Outer40().blocks){
  double step40=face.m.step;
  for(int u=0;u<Mesa40::N;u+=tile40)for(int v=0;v<Mesa40::N;v+=tile40){
   P.Reset();N.Reset();I.Reset();TArray<FColor> tint;
   for(int j=v;j<=v+tile40;j++)for(int i=u;i<=u+tile40;i++){
    auto h=[&](int a,int b){return face.value(i+a,j+b);};
    double x=face.worldX(i),y=face.worldY(j),z=h(0,0);
    int k=P.Add(V(x,y,z)*100.);
    V n=V(h(-1,0)-h(1,0),h(0,-1)-h(0,1),2*step40).GetSafeNormal();
    N.Add(n);
    double occ=0.;
    for(int a=-1;a<=1;a++)for(int b=-1;b<=1;b++)if(a||b){
     double rise=FMath::Max(0.,FMath::Max((h(a*3,b*3)-z)/3.,(h(a*11,b*11)-z)/11.));
     occ+=rise/hypot(rise,step40*hypot(a,b));
    }
    double shade=(1.-.088*occ)*(.77+.21*n.Z);
    double band=.5+.5*cos(.17*(z+.037*x-.024*y)+.63*Erg::noise(.008*x,.006*y));
    tint.Add(FColor((223+27*band)*shade,(224+13*band)*shade,(232-18*band)*shade));
    if(i>u&&j>v&&FMath::Max(FMath::Max(z,h(-1,-1)),FMath::Max(h(0,-1),h(-1,0)))>-92.)
     I.Append({k-tile40-2,k-1,k,k-tile40-2,k,k-tile40-1});
   }
   if(!I.Num())continue;
   auto* chunk40=Add.operator()<UProceduralMeshComponent>(RootComponent);
   chunk40->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   chunk40->CreateMeshSection(0,P,I,N,{},tint,{},false);
   chunk40->SetMaterial(0,stone40);drawn40++;
  }
 }
 UE_LOG(LogTemp,Display,TEXT("MESA40 tiles=%d"),drawn40);
}
