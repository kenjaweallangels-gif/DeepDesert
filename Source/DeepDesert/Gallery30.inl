// Underground condensate hall. Coordinates are local centimetres from
// the floor directly beneath the inspection basin.
namespace Gallery30 {
 const V Origin(24000,-58300,-8100);
 double centre(double x){return 60*sin(.00232*x+.11)+29*cos(.00441*x)-137;}
 double halfWidth(double x){
  return 537+175*FMath::SmoothStep(-1740.,-610.,x)*(1-FMath::SmoothStep(740.,1340.,x))
   +48*sin(.004*x)-24*cos(.0091*x);
 }
 double rise(double x){return 476+499*FMath::SmoothStep(-1680.,-713.,x)*(1-FMath::SmoothStep(843.,1673.,x))+65*cos(.0065*x);}
 double grain(double a,double b){return FMath::PerlinNoise2D(FVector2D(a,b));}
 V wall(double x,double a){
  double c=cos(a),s=sin(a),z=-102+rise(x)*s;
  double y=centre(x)+halfWidth(x)*c;
  double layer=z+.049*x+.063*y+21*grain(.0032*x,.0031*y);
  double bend=grain(.00461*x,.00171*z+c*2.7);
  double flank=grain(.0092*x,.003*y+.0045*z+2.*s);
  double joint=grain(.0089*x+.0022*z,.003*y+4*c);
  double relief=51*bend+42*flank+21*grain(.007*x,.022*layer+2.*c)
   +9*grain(.0143*x,.053*layer+c*7.2)+3.8*grain(.042*x,.12*layer)
   +8*tanh(4.*sin(.086*layer+1.24*flank))
   +5.4*tanh(4.5*sin(.185*layer+1.41*bend))
   +27*FMath::SmoothStep(.0,.081,FMath::Abs(joint));
  double notch=exp(-FMath::Square((layer-185-37*bend)/62.));
  relief-=42*notch;
  double dx=13*grain(.0037*y+.0086*x,.01*layer)+4.2*grain(.03*x,.05*layer);
  return V(x+dx,y-relief*c,z-relief*s);
 }
 double soil(double x,double y){
  double rough=grain(.00521*x,.0063*y);
  double side=FMath::Abs(y-centre(x))/halfWidth(x);
  double dunes=FMath::SmoothStep(.38,.93,side);
  double causeway=FMath::SmoothStep(72.,186.,FMath::Abs(y+306.));
  return -5.3+causeway*(2.5+5.9*rough+2.25*grain(.023*x,.021*y)+1.2*sin(.207*x+.039*y+rough*4.)
    +.39*grain(x*.29,y*.25)+dunes*(63+42*rough+23*grain(.007*y,.017*x)));
 }
 void constrain(V was,V& p){
  p.X=FMath::Clamp(p.X,-1960.,1170.);
  double c=centre(p.X),w=halfWidth(p.X)-171.;
  p.Y=FMath::Clamp(p.Y,c-w,c+w);
  auto box=[&](double l,double r,double b,double t){
   if(p.X<l||p.X>r||p.Y<b||p.Y>t)return;
   if(was.Y<=b)p.Y=b;
   else if(was.Y>=t)p.Y=t;
   else if(was.X<=l)p.X=l;
   else p.X=r;
  };
  box(-304,304,-190,194);
  box(-640,-304,-196,325);
  box(531,1042,31.,435.);
  for(double x:{-1440.,-897.,-146.,470.,990.})box(x-35,x+35,-680.,-424.);
 }
}
void ABasinPilot::BuildGallery(){
 if(WaterHall)return;
 auto add=[&]<typename T>(USceneComponent* parent){
  auto* p=NewObject<T>(this);p->SetupAttachment(parent);
  p->SetMobility(EComponentMobility::Movable);p->RegisterComponent();return p;
 };
 WaterHall=add.operator()<USceneComponent>(RootComponent);
 WaterHall->SetWorldLocation(Gallery30::Origin);
 auto* stone=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Travertine30.Travertine30"));
 auto* sand=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M39_Crescent29.M39_Crescent29"));
 auto* metal=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Patina30.Patina30"));
 auto* iron=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Graphite.Graphite"));
 auto* steel=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Titanium.Titanium"));
 auto* paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Ochre.Ochre"));
 auto* ceramic=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Ceramic.Ceramic"));
 auto* hot=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Ember30.Ember30"));
 auto* cool=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Ice30.Ice30"));
 auto* jetMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Jet30.Jet30"));
 auto* water=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Basin30.Basin30"));
 auto* box=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 auto* drum=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
 auto* sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
 auto part=[&](USceneComponent* parent,UStaticMesh* mesh,UMaterialInterface* finish,V at,V size,R rot=R::ZeroRotator){
  auto* p=add.operator()<UStaticMeshComponent>(parent);
  p->SetStaticMesh(mesh);p->SetMaterial(0,finish);p->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  p->SetRelativeLocationAndRotation(at,rot);p->SetRelativeScale3D(size*.01);return p;
 };
 auto block=[&](UMaterialInterface* finish,V at,V size,R rot=R::ZeroRotator){return part(WaterHall,box,finish,at,size,rot);};
 auto rod=[&](UMaterialInterface* finish,V a,V b,double dia,USceneComponent* parent=nullptr){
  return part(parent?parent:WaterHall.Get(),drum,finish,.5*(a+b),V(dia,dia,(b-a).Size()),FRotationMatrix::MakeFromZ(b-a).Rotator());
 };
 auto mesh=[&](UMaterialInterface* finish){
  auto* p=add.operator()<UProceduralMeshComponent>(WaterHall);
  p->SetCollisionEnabled(ECollisionEnabled::NoCollision);p->SetMaterial(0,finish);return p;
 };
 FRandomStream random(31078);
 // Quarter-panel patches share exact edge vertices. Normals are finite
 // differences across panel boundaries so strata stay continuous.
 auto grid=[&](bool vault,double start){
  constexpr int a=152;
  const int b=vault?264:108;
  TArray<V> points,normals;TArray<FColor> tints;TArray<int32> ids;
  auto point=[&](int i,int j){
   double x=start+i*6.;
   if(vault)return Gallery30::wall(x,PI*j/b);
   double y=-990+j*18.;return V(x,y,Gallery30::soil(x,y));
  };
  for(int j=0;j<=b;j++)for(int i=0;i<=a;i++){
   V p=point(i,j);int k=points.Add(p);
   V u=point(i+1,j)-point(i-1,j),v=point(i,j+1)-point(i,j-1);
   V normal=V::CrossProduct(u,v).GetSafeNormal();normals.Add(normal);
   double joint=FMath::Clamp(FMath::Abs(Gallery30::grain(.0089*p.X+.0022*p.Z,.003*p.Y+4*cos(PI*j/b)))*9.,.27,1.);
   double stain=vault?(1.-.45*FMath::SmoothStep(.22,.91,normal.Z))*(.71+.29*joint):.78;
   tints.Add(FColor(255*stain,248*stain,237*stain));
   if(i&&j)ids.Append({k-a-2,k-1,k,k-a-2,k,k-a-1});
  }
  mesh(vault?stone:sand)->CreateMeshSection(0,points,ids,normals,{},tints,{},false);
 };
 for(int i=0;i<4;i++){grid(true,-2230.+912*i);grid(false,-2230.+912*i);}
 for(double end:{-2150.,1320.}){
  block(stone,V(end,0,316),V(145,1980,1075));
  for(int i=-5;i<=5;i++)for(int j=0;j<7;j++){
   V p(end+(end>0?-1.:1.)*random.FRandRange(60,106),i*150,j*115);
   part(WaterHall,sphere,stone,p,V(random.FRandRange(77,139),random.FRandRange(205,333),random.FRandRange(116,204)),R(9*sin(i),7*cos(j),6));
  }
 }
 #include "Fittings30.inl"
}
