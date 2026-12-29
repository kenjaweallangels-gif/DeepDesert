{
 using Highlands::span;using Highlands::step;using Highlands::edge;using Highlands::Field;
 Ranges.build();
 auto* rockMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M39_Scarp23.M39_Scarp23"));
 int drawn=0;
 for(int u=0;u<Highlands::N;u+=span)for(int v=0;v<Highlands::N;v+=span){
  P.Reset();N.Reset();I.Reset();TArray<FColor> tint;
  for(int j=v;j<=v+span;j++)for(int i=u;i<=u+span;i++){
   double x=i*step-edge,y=j*step-edge;
   auto h=[&](int a,int b){return double(Ranges.z[Field::id(FMath::Clamp(i+a,0,Highlands::N),FMath::Clamp(j+b,0,Highlands::N))]);};
   double z=h(0,0);
   int k=P.Add(V(x,y,z)*100.);
   N.Add(V(h(-1,0)-h(1,0),h(0,-1)-h(0,1),2*step).GetSafeNormal());
   double shadow=0;
   for(int a=-1;a<=1;a++)for(int b=-1;b<=1;b++)if(a||b){
    double dh=FMath::Max(0.,FMath::Max((h(a*2,b*2)-z)/8.,(h(a*6,b*6)-z)/24.));
    shadow+=dh/sqrt(dh*dh+a*a+b*b);
   }
   double cover=(1.-.091*shadow)*(.86+.14*Erg::ease(7.,100.,z));
   tint.Add(FColor(255*cover,247*cover,234*cover));
   if(i>u&&j>v&&FMath::Max(FMath::Max(z,h(-1,-1)),FMath::Max(h(0,-1),h(-1,0)))>-43.)
    I.Append({k-span-2,k-1,k,k-span-2,k,k-span-1});
  }
  if(!I.Num())continue;
  auto* patch=Add.operator()<UProceduralMeshComponent>(RootComponent);
  patch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  patch->CreateMeshSection(0,P,I,N,{},tint,{},false);
  patch->SetMaterial(0,rockMat);drawn++;
 }
 UE_LOG(LogTemp,Display,TEXT("HORIZON sections=%d"),drawn);
}
