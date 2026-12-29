{
 Moon39=Add.operator()<UDirectionalLightComponent>(RootComponent);
 Moon39->SetAtmosphereSunLight(false);
 Moon39->SetDynamicShadowDistanceMovableLight(34000);
 Moon39->SetDynamicShadowCascades(3);
 Moon39->SetShadowSlopeBias(1.05);
 Moon39->SetIntensity(0);
 Moon39->SetVisibility(false);
 Dome39=Add.operator()<UProceduralMeshComponent>(RootComponent);
 Dome39->SetCastShadow(false);
 Dome39->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Dome39->SetTranslucentSortPriority(-100);
 TArray<V> verts,norm;
 TArray<int32> ids;
 constexpr int cols=56,rows=22;
 for(int y=0;y<=rows;y++)for(int x=0;x<=cols;x++){
  V d=R(-18.+108.*y/rows,360.*x/cols,0).Vector();
  int k=verts.Add(d*3100000.);
  norm.Add(-d);
  if(x&&y)ids.Append({k-cols-2,k-1,k,k-cols-2,k,k-cols-1});
 }
 Dome39->CreateMeshSection(0,verts,ids,norm,{},TArray<FColor>(),{},false);
 Stars39=UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Firmament39.Firmament39")),this);
 Dome39->SetMaterial(0,Stars39);
}
