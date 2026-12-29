// Bolted survey pole with a three-cup rotor and two segmented fabric tails.
{
 Mast.Z=HollowHeight(Mast);
 auto* mount=Add.operator()<USceneComponent>(RootComponent);
 mount->SetWorldLocation(Mast);
 auto pole=[&](UMaterialInterface* finish,double z,double end,double diameter){
  Rod(mount,finish,V(0,0,z),V(0,0,end),diameter);
 };
 pole(Carbon,-57,121,13);pole(Alloy,121,308,7.8);
 for(int n=0;n<6;n++)pole(n%2?Brass:Carbon,61+n*10,71+n*10,14);
 for(int n:{33,126,177,258,283}){
  pole(Foil,n,n+5,16);
  pole(Carbon,n+5,n+6,17);
  for(int j:{-1,1})Rod(mount,Alloy,V(0,0,n+2),V(10*j,0,n+2),3.6);
 }
 for(int j=0;j<3;j++){
  V dir=R(0,36+120*j,0).Vector();
  V foot=dir*72;foot.Z=HollowHeight(Mast+foot)-Mast.Z;
  Rod(mount,Carbon,V(0,0,81),foot,6);
  Rod(mount,Brass,V(0,0,81),FMath::Lerp(V(0,0,81),foot,.57),8);
  Rod(mount,Alloy,foot-V(0,0,38),foot+V(0,0,11),7);
  Rod(mount,Carbon,foot-V(0,0,11),foot+V(0,0,3),23);
  Rod(mount,Foil,V(0,0,46),foot+V(0,0,4),2);
  Apron.stone((foot.X+Mast.X-Hollow::X)/Hollow::Step,Leeward::mid+(Mast.Y+foot.Y-Hollow::Cy)/Hollow::Step,2.4,6);
 }
 Part(mount,Box,Alloy,V(0,7,143),V(34,28,40));
 Part(mount,Box,Carbon,V(0,21,143),V(30,4,36));
 for(int n=0;n<7;n++)Part(mount,Box,Foil,V(0,24,132+3*n),V(23,3,1.3),R(0,0,17));
 for(int k:{-1,1})for(int z:{128,158})
  Rod(mount,Brass,V(k*12,19,z),V(k*12,25,z),2.6);
 pole(Brass,292,308,14);pole(Foil,308,314,8);
 Cups=Add.operator()<USceneComponent>(mount);Cups->SetRelativeLocation(V(0,0,312));
 Rod(Cups,Carbon,V(0,0,-6),V(0,0,6),12);
 for(int j=0;j<3;j++){
  V dir=R(0,120*j,0).Vector(),side=V::CrossProduct(V::UpVector,dir);
  Rod(Cups,Foil,V(0),dir*33,2);
  // Double wall and rolled rim. All three openings face the same tangential sense.
  auto* bowl=Add.operator()<UProceduralMeshComponent>(Cups);
  TArray<V> verts,norm;TArray<int32> tri;TArray<FVector2D> uv;
  for(int a=0;a<=16;a++)for(int b=0;b<=24;b++){
   double t=UE_DOUBLE_PI*.5*(a<=8?a:16-a)/8;
   double theta=UE_DOUBLE_TWO_PI*b/24.;
   V n=side*cos(t)+(dir*cos(theta)+V::UpVector*sin(theta))*sin(t);
   int k=verts.Add(dir*35+n*(a<=8?12.:11.2));
   norm.Add(a<=8?n:-n);uv.Add(FVector2D(b/24.,a/16.));
   if(a&&b)tri.Append({k-26,k-1,k,k-26,k,k-25});
  }
  bowl->CreateMeshSection(0,verts,tri,norm,uv,TArray<FColor>(),{},false);
  bowl->SetMaterial(0,j?Alloy:Stripe);
 }
 Pennants=Add.operator()<UProceduralMeshComponent>(RootComponent);
 Pennants->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Pennants->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Webbing28.Webbing28")));
 GroundDrift=Add.operator()<UProceduralMeshComponent>(RootComponent);
 GroundDrift->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 GroundDrift->SetCastShadow(false);
 GroundDrift->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Silt16.Silt16")));
 StartWind();
}
