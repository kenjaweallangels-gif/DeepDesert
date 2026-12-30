namespace Karst39 {
 const V Origin(40500,72400,-36800);
}
void ABasinPilot::CutCaves39(){
 if(Tunnels39)return;
 using namespace Karst39;
 auto attach=[&]<typename T>(USceneComponent* parent){
  auto* p=NewObject<T>(this);p->SetupAttachment(parent);
  p->SetMobility(EComponentMobility::Movable);p->RegisterComponent();return p;
 };
 Tunnels39=attach.operator()<USceneComponent>(RootComponent);
 Tunnels39->SetWorldLocation(Origin);
 KarstGrid39.build();
 auto& cells=KarstGrid39.grid;
 auto* stone=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M42_Strata34.M42_Strata34"));
 auto* lip=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M42_Crag26.M42_Crag26"));
 auto* skin=attach.operator()<UProceduralMeshComponent>(Tunnels39);
 skin->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 for(int layer=0;layer<=1;layer++){
  TArray<V> verts,norm;TArray<FColor> tints;TArray<int32> ids;
  TArray<int32> map;map.Init(-1,nx*ny);
  auto height=[&](int k){return double(layer?cells[k].roof:cells[k].floor);};
  auto vertex=[&](int k){
   if(map[k]>=0)return map[k];
   int i=k%nx,j=k/nx;
   double x=west+i*step,y=south+j*step,z=height(k);
   V n(height(k-1)-height(k+1),height(k-nx)-height(k+nx),step*2);
   norm.Add(n.GetSafeNormal()*(layer?-1.:1.));
   double grain=Erg::noise(.008*x-.002*z,.007*y+.012*z);
   double joint=Erg::noise(.0013*x+.024*z,.004*y+.02*z);
   double bed=Erg::noise(.0081*x-.005*y,.042*z+.003*x);
   double film=Erg::ease(-.3,.77,Erg::noise(.005*x+.002*z,.007*y));
   double band=.827+.093*grain+.13*joint+.084*bed-.09*film;
   double occlusion=.49+.51*Erg::ease(0.,164.,cells[k].room);
   double drop=Erg::ease(-2800.,-380.,z);
   double v=FMath::Clamp(band*occlusion*(.32+.68*drop),.075,1.);
   tints.Add(FColor(249*v,247*v,255*v));
   return map[k]=verts.Add(V(x,y,z));
  };
  constexpr int divisions=5;
  TMap<int32,int32> fine;
  auto lipVertex=[&](int i,int j){
   int id=i+j*nx*divisions;
   if(auto* existing=fine.Find(id))return *existing;
   constexpr double delta=double(step)/divisions;
   double x=west+i*delta,y=south+j*delta;
   double z=KarstGrid39.lipHeight(x,y);
   double dx=KarstGrid39.lipHeight(x-delta,y)-KarstGrid39.lipHeight(x+delta,y);
   double dy=KarstGrid39.lipHeight(x,y-delta)-KarstGrid39.lipHeight(x,y+delta);
   V n=V(dx,dy,2.*delta).GetSafeNormal();
   double e=KarstGrid39.read(x,y).pit;
   // Rock layers project laterally from the near-vertical shaft.
   double band=Erg::noise(.008*x-.002*z,.007*y+.012*z);
   double patch=Erg::noise(.0013*x+.024*z,.004*y+.02*z);
   double out=Erg::ease(-275.,-125.,e)*(1.-Erg::ease(-65.,14.,e));
   double offset=(band*14.+patch*5.2)*out;
   double depth=Erg::ease(-2800.,-380.,z);
   double albedo=FMath::Clamp((.84+.102*band+.091*patch)*(.32+.68*depth),.075,1.);
   int index=verts.Add(V(x+n.X*offset,y+n.Y*offset,z));
   norm.Add(n);tints.Add(FColor(249*albedo,247*albedo,255*albedo));
   fine.Add(id,index);
   return index;
  };
  for(int j=2;j<ny-1;j++)for(int i=2;i<nx-1;i++){
   int k=j*nx+i;
   if(cells[k].room<=0&&cells[k-nx].room<=0&&cells[k-1].room<=0&&cells[k-1-nx].room<=0)continue;
   if(!layer&&KarstGrid39.refine(i,j)){
    for(int u=(i-1)*divisions;u<i*divisions;u++)for(int v=(j-1)*divisions;v<j*divisions;v++){
     int p=lipVertex(u,v),q=lipVertex(u,v+1),r=lipVertex(u+1,v+1),s=lipVertex(u+1,v);
     ids.Append({p,q,r,p,r,s});
    }
    continue;
   }
   int a=vertex(k-nx-1),b=vertex(k-1),c=vertex(k),d=vertex(k-nx);
   if(layer)ids.Append({a,c,b,a,d,c});else ids.Append({a,b,c,a,c,d});
  }
  skin->CreateMeshSection(layer,verts,ids,norm,{},tints,{},false);
  skin->SetMaterial(layer,layer?stone:lip);
 }
 // Sediment fans, detached flakes and eroded pendants. Keep the principal
 // footways and headroom free of protrusions.
 TArray<V> verts,norm;TArray<FColor> tint;TArray<int32> ids;
 FRandomStream random(390711);
 for(int n=0;n<31000;n++){
  double x=random.FRandRange(-640,13260),y=random.FRandRange(-4140,3910);
  auto cell=KarstGrid39.read(x,y);
  if(cell.room<60||cell.pit<32)continue;
  const bool ceiling=n%12==0&&cell.room>183;
  if(!ceiling&&cell.room>267&&cell.pit>123&&n%4)continue;
  double r=ceiling?random.FRandRange(18,70):random.FRandRange(3,cell.room<100?43:cell.pit<88?37:13);
  double h=ceiling?FMath::Min(double(cell.roof-cell.floor-285),r*random.FRandRange(1.3,4.7)):r*.65;
  if(h<1)continue;
  double z=ceiling?cell.roof:cell.floor;
  double sign=ceiling?-1.:1.;
  double turn=random.FRandRange(-.3,.3);
  const int count=r>22?14:9;
  const double width=.71+.19*sin(x*.13+y*.22);
  const double seed=sin(x*.26-y*.073);
  int start=verts.Num();
  for(int j=0;j<=3;j++)for(int i=0;i<count;i++){
   double a=i*UE_DOUBLE_TWO_PI/count+turn;
   double facet=.16*sin(3.*a+seed)+.08*cos(4.*a+turn)-.11*sin(2.*a);
   double w=r*(1.+facet)*random.FRandRange(.90,1.07)*(j==3?.024:j==2?.54+.19*seed:1.);
   double u=j==0?-.63:j==1?.17:j==2?.71:1.;
   verts.Add(V(x+cos(a)*w+.13*r*u,y+width*sin(a)*w,z+sign*(h*u+.16*seed*w*cos(a)-.11*w*sin(a))));
   norm.Add(V(cos(a),sin(a),sign*(.09+j*.44)).GetSafeNormal());
   int value=FMath::Clamp(int(183+21*seed+11*j+7*facet),95,235);tint.Add(FColor(value+7,value,value-8));
   if(j){
    int l=start+i+j*count,m=start+(i+1)%count+j*count;
    if(ceiling)ids.Append({l-count,m-count,m,l-count,m,l});
    else ids.Append({l-count,m,m-count,l-count,l,m});
   }
  }
 }
 skin->CreateMeshSection(2,verts,ids,norm,{},tint,{},false);skin->SetMaterial(2,stone);
 auto light=[&](V at,C colour,double power,double radius,bool shadows){
  auto* p=attach.operator()<UPointLightComponent>(Tunnels39);
  p->SetRelativeLocation(at);p->SetAttenuationRadius(radius);
  p->SetLightColor(colour);p->SetSourceRadius(shadows?42.:74.);
  p->SetCastShadows(shadows);p->SetIntensity(power*2.7);
 };
 // Reflected light from upper fissures, fading to blue-black in each shaft.
 light(V(215,60,395),C(.59,.76,1.),3610,898,false);
 light(V(1270,-135,338),C(.93,.495,.21),6960,885,true);
 light(V(3160,-580,1030),C(.42,.691,1.),41900,2240,true);
 light(V(3350,-666,-897),C(.097,.365,.47),14500,1650,false);
 light(V(4750,176,112),C(1,.478,.211),6140,885,false);
 light(V(5400,1810,240),C(.81,.57,.38),4600,844,false);
 light(V(6860,355,596),C(.48,.62,1.),31600,2350,true);
 light(V(7710,240,-1720),C(.132,.451,.676),39500,2400,false);
 light(V(8700,330,-290),C(.98,.46,.165),11600,1190,false);
 light(V(10170,-1440,-157),C(.25,.57,.72),12000,955,false);
 light(V(12730,2470,-139),C(.95,.60,.29),12300,1320,true);
 light(V(7650,-3200,-99),C(.16,.44,.74),8660,994,false);
 light(V(1540,2130,328),C(.27,.57,1.),7830,1020,false);
 Head39=attach.operator()<USpotLightComponent>(Tunnels39);
 Head39->SetInnerConeAngle(14);Head39->SetOuterConeAngle(39);
 Head39->SetSourceRadius(5.5);Head39->SetCastShadows(true);
 Head39->SetLightColor(C(.86,.95,1.));Head39->SetAttenuationRadius(2360);
 Head39->SetIntensity(0);
 UE_LOG(LogTemp,Display,TEXT("KARST39 grid=%d fragmentVertices=%d"),int(cells.size()),verts.Num());
}
void ABasinPilot::Beam39(){
 if(!Deep39||!Head39)return;
 Head39->SetWorldLocationAndRotation(Eye->GetComponentLocation()+Eye->GetRightVector()*21.-V(0,0,16),Eye->GetComponentRotation());
 Head39->SetIntensity(Torch39?11950.:0.);
 if(FParse::Param(FCommandLine::Get(),TEXT("ControlLog"))&&int(Time*4)!=int((Time-.025)*4)){
  V p=Pos-Karst39::Origin;auto cell=KarstGrid39.read(p.X,p.Y);
  UE_LOG(LogTemp,Display,TEXT("KARST39 x=%.1f y=%.1f height=%.1f lip=%.1f head=%.1f"),p.X,p.Y,p.Z-cell.floor,cell.pit,cell.roof-p.Z);
 }
}
