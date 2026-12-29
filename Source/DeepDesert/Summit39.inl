{
 const auto& summit=HighSand39();
 // Split into tiles for frustum culling. Across a tile boundary calculate
 // both normals from the full patch instead of one-sided derivatives.
 auto drawPatch39=[&](const Summit39::Patch& map,bool inner){
  constexpr int tile=128;
  for(int sy=0;sy<map.ny-1;sy+=tile)for(int sx=0;sx<map.nx-1;sx+=tile){
   int w=FMath::Min(tile,map.nx-1-sx),h=FMath::Min(tile,map.ny-1-sy);
   P.Reset();N.Reset();I.Reset();
   for(int j=sy;j<=sy+h;j++)for(int i=sx;i<=sx+w;i++){
    double x=map.west+map.spacing*i,y=map.south+map.spacing*j;
    int a=FMath::Max(0,i-1),b=FMath::Min(map.nx-1,i+1);
    int l=FMath::Max(0,j-1),r=FMath::Min(map.ny-1,j+1);
    int k=P.Add(V(x,y,map.value(i,j))*100.);
    N.Add(V((map.value(a,j)-map.value(b,j))/(b-a),(map.value(i,l)-map.value(i,r))/(r-l),map.spacing).GetSafeNormal());
    if(i==sx||j==sy||(!inner&&summit.ridge.inside(x-map.spacing*.5,y-map.spacing*.5)))continue;
    I.Append({k-w-2,k-1,k,k-w-2,k,k-w-1});
   }
   if(!I.Num())continue;
   auto* chunk=Add.operator()<UProceduralMeshComponent>(RootComponent);
   chunk->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   chunk->CreateMeshSection(0,P,I,N,{},TArray<FColor>(),{},false);
   chunk->SetMaterial(0,sandMat);
  }
 };
 drawPatch39(summit.apron,false);drawPatch39(summit.ridge,true);
}
