{
 // The two flanks are cut into tiles for frustum culling. Project the ambient
 // horizon at three distances, including across tile boundaries.
 PassRock.build();
 using namespace Ravine;
 auto* stone=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M39_Scarp23.M39_Scarp23"));
 constexpr int span=50;
 int rockTiles=0;
 for(int u=0;u<nx;u+=span)for(int v=0;v<ny;v+=span){
  P.Reset();N.Reset();I.Reset();TArray<FColor> tint;
  bool visible=false;
  for(int j=v;j<=v+span;j++)for(int i=u;i<=u+span;i++){
   double x=west+pitch*i,y=south+pitch*j;
   auto h=[&](int a,int b){return double(PassRock.z[Ravine::Field::id(FMath::Clamp(i+a,0,nx),FMath::Clamp(j+b,0,ny))]);};
   double z=h(0,0),sand=Sand(100*x,100*y)*.01;
   visible|=z>sand-3;
   int k=P.Add(V(x,y,z)*100.);
   N.Add(V(h(-1,0)-h(1,0),h(0,-1)-h(0,1),2*pitch).GetSafeNormal());
   double occluded=0;
   for(int a=-1;a<=1;a++)for(int b=-1;b<=1;b++)if(a||b){
    double high=0;
    for(int r:{2,6,18})high=FMath::Max(high,(h(a*r,b*r)-z)/(r*pitch));
    occluded+=high/sqrt(a*a+b*b+high*high);
   }
   double ambient=(1.-.087*occluded)*(.68+.32*ease(-.1,2.2,z-sand));
   tint.Add(FColor(255*ambient,255*ambient,255*ambient));
   if(i>u&&j>v)I.Append({k-span-2,k-1,k,k-span-2,k,k-span-1});
  }
  if(!visible)continue;
  auto* rock=Add.operator()<UProceduralMeshComponent>(RootComponent);
  rock->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  rock->CreateMeshSection(0,P,I,N,{},tint,{},false);
  rock->SetMaterial(0,stone);rockTiles++;
 }
 // Concentrate spalls where the foot of the wall meets a dune. Avoid the
 // flight corridor. Tops get bleached, buried edges receive less ambient light.
 FRandomStream debris23(31606);
 int blocks=0;
 for(int sec=0;sec<8;sec++){
  P.Reset();N.Reset();I.Reset();TArray<FColor> tint;
  for(int n=0;n<4600;n++){
   double x=axis+(sec%2?-1:1)*debris23.FRandRange(26.,159.);
   double y=south+28+(sec/2+debris23.FRand())*153.;
   double ground=100*PassRock.read(x,y);
   double sand=Sand(x*100,y*100);
   if(ground-sand>910||ground-sand<-1380)continue;
   double scale=.31+.58*ease(-1380.,0.,ground-sand);
   double r=scale*(18+387*pow(debris23.FRand(),3.7));
   double roll=debris23.FRandRange(-.61,.64);
   double h=r*debris23.FRandRange(.51,1.4);
   double phase=debris23.FRandRange(0.,6.28);
   V root(x*100,y*100,FMath::Max(ground,sand)-.26*h);
   int begin=P.Num(),sides=r>126?11:6;
   for(int a=0;a<5;a++)for(int b=0;b<sides;b++){
    double theta=phase+UE_DOUBLE_TWO_PI*b/sides;
    double radius=(a==0?.93:a==1?1.:a==2?.91:a==3?.62:.001)*debris23.FRandRange(.77,1.13);
    V d(cos(theta)*r*radius,sin(theta)*r*radius*.79,(a==0?-1.76:a==1?.11:a==2?.61:a==3?.97:1.04)*h);
    d.Z+=roll*d.Y+.16*d.X;
    int k=P.Add(root+d);N.Add(V(0));
    uint8 col=a<2?123:a==2?208:250;
    tint.Add(FColor(col,col,col));
    if(a){
     int l=b+1==sides?k+1-sides:k+1;
     I.Append({k-sides,k,l,l-sides,k-sides,l});
    }
   }
   for(int a=begin;a<P.Num();a++){
    V d=P[a]-root;
    N[a]=V(d.X,d.Y*1.24,d.Z-.37*h).GetSafeNormal();
   }
   blocks++;
  }
  auto* rock=Add.operator()<UProceduralMeshComponent>(RootComponent);
  rock->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  rock->CreateMeshSection(0,P,I,N,{},tint,{},false);
  rock->SetMaterial(0,stone);
 }
 UE_LOG(LogTemp,Display,TEXT("SCARP tiles=%d blocks=%d"),rockTiles,blocks);
}
