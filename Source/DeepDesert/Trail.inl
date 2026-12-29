// Centimetres. The detailed bed replaces a 28 x 6 quad rectangle of Sand().
namespace Trail {
 constexpr int X=3900,Y=-450,Span=120,NX=1681,NY=361;
 constexpr double Pitch=2.5;
 constexpr double Start=4240;
 int at(int i,int j){return FMath::Clamp(i,0,NX-1)*NY+FMath::Clamp(j,0,NY-1);}
 bool inside(V p,double margin=0){
  return p.X>X+margin&&p.X<8100-margin&&p.Y>Y+margin&&p.Y<450-margin;
 }
 // Lip and break positions use this same cross section, with the origin
 // on the outward face and the ends closing inside the adjoining wall.
 V lip(double x,double angle){
  double extent=1.-FMath::SmoothStep(258.,369.,FMath::Abs(x-5540));
  double fracture=FMath::PerlinNoise2D(FVector2D(.016*x,1.81*sin(angle)));
  double bed=FMath::PerlinNoise2D(FVector2D(.006*x,cos(angle)));
  return V(x,-628+extent*(417+32*bed+11*fracture)*cos(angle),
    478-.076*(x-5540)+19*bed+extent*((72+11*bed)*sin(angle)+13*fracture));
 }
 // Bilinear edge samples on the adjacent 150 cm terrain grid.
 double surface(double x,double y){
  double u=floor(x/150)*150,v=floor(y/150)*150;
  auto edge=[&](double b){return FMath::Lerp(Sand(u,b),Sand(u+150,b),(x-u)/150);};
  double coarse=FMath::Lerp(edge(v),edge(v+150),(y-v)/150);
  double fade=FMath::SmoothStep(0.,175.,FMath::Min(FMath::Min(x-X,8100.-x),450.-FMath::Abs(y)));
  double a=(.78*x+.63*y)*.01,b=(-.63*x+.78*y)*.01;
  auto noise=[](double u0,double v0){return FMath::PerlinNoise2D(FVector2D(u0,v0));};
  // Elongated lee pockets, partly buried scree and two oblique ripple trains.
  double swell=noise(a*.41,b*.52),wind=noise(a*.95,b*1.25);
  double drift=noise(.28*a,.87*b),stones=noise(x*.015,y*.018);
  double foot=FMath::SmoothStep(85.,334.,FMath::Abs(y)+48*wind+35*drift);
  double warp=a+.12*wind+.36*swell+.08*drift;
  double phase=warp*26.2+1.93*b+2.7*noise(a*.71,b*1.54);
  double fork=warp*19.7-2.23*b+1.64*noise(b*.94,a*.47);
  double mix=FMath::SmoothStep(-.31,.45,drift+.4*swell);
  auto crest=[](double q){return .84*sin(q)+.26*sin(2*q-.66)+.081*sin(3*q-1.42);};
  double exposed=FMath::SmoothStep(-.61,.39,wind*.38+drift+swell*.34);
  double ripple=(.19+1.07*exposed)*(1-.73*foot)*FMath::Lerp(crest(phase),crest(fork),mix);
  double bank=68*exp(-FMath::Square((x-5060+.68*y+48*swell)/440.))+47*exp(-FMath::Square((x-7230-.7*y+68*drift)/352.));
  double apron=foot*(13+10*stones+6.6*wind+4.3*noise(x*.032,y*.036));
  double grit=noise(.091*x,.11*y)*(.25+.74*foot);
  return coarse+fade*(bank+7.3*swell+3.4*wind+4.2*drift+ripple+apron+grit);
 }
}
void ABasinPilot::RebuildTrail(bool first,int x0,int y0,int x1,int y1){
 using namespace Trail;
 for(int col=FMath::Max(0,(x0-2)/Span);col<=FMath::Min(13,(x1+2)/Span);col++)
 for(int row=FMath::Max(0,(y0-2)/Span);row<=FMath::Min(2,(y1+2)/Span);row++){
  TArray<V> verts,norm;TArray<FColor> shade;TArray<int32> tri;
  constexpr int width=Span+1;
  verts.Reserve(width*width);norm.Reserve(width*width);shade.Reserve(width*width);
  for(int i=col*Span;i<=(col+1)*Span;i++)for(int j=row*Span;j<=(row+1)*Span;j++){
   int key=at(i,j);
   int k=verts.Add(V(X+i*Trail::Pitch,Y+j*Trail::Pitch,TrailZ[key]));
   norm.Add(V(TrailZ[at(i-1,j)]-TrailZ[at(i+1,j)],TrailZ[at(i,j-1)]-TrailZ[at(i,j+1)],2*Trail::Pitch).GetSafeNormal());
   double s=1.-.33*Packing[key];
   shade.Add(FColor(255*s,255*s*s,255*s*s));
   if(first&&i>col*Span&&j>row*Span)tri.Append({k-width-1,k,k-1,k-width-1,k-width,k});
  }
  int id=col*3+row;
  if(first){
   PathMesh->CreateMeshSection(id,verts,tri,norm,{},shade,{},false);
   PathMesh->SetMaterial(id,TrailMat);
  }else PathMesh->UpdateMeshSection(id,verts,norm,{},shade,{});
 }
}
void ABasinPilot::ClearTrail(){
 bool first=RestZ.IsEmpty();
 if(first){
  RestZ.SetNumUninitialized(Trail::NX*Trail::NY);
  for(int i=0;i<Trail::NX;i++)for(int j=0;j<Trail::NY;j++)
   RestZ[Trail::at(i,j)]=Trail::surface(Trail::X+Trail::Pitch*i,Trail::Y+Trail::Pitch*j);
 }
 TrailZ=RestZ;Packing.Init(0,TrailZ.Num());Flux.SetNumUninitialized(TrailZ.Num());
 CarriedSand=TransportTime=0;SweepColumn=SweepLeft=0;
 RebuildTrail(first,0,0,Trail::NX,Trail::NY);
 StepCount=0;Travelled=LastDeposit=0;PrintLitres=0;Settled=0;FallElapsed=FallCarry=FallNoise=FootNoise=0;
 Stream.Reset();Silt->ClearAllMeshSections();Sprinkle->ClearInstances();FallRandom.Reset();
}
double ABasinPilot::TrailHeight(V p)const{
 double a=(p.X-Trail::X)/Trail::Pitch,b=(p.Y-Trail::Y)/Trail::Pitch;
 int i=int(a),j=int(b);
 // Sample the rendered diagonal even on impact craters and steep edges.
 auto z=[&](int di,int dj){return double(TrailZ[Trail::at(i+di,j+dj)]);};
 double u=a-i,v=b-j;
 return (1-FMath::Max(u,v))*z(0,0)+FMath::Min(u,v)*z(1,1)
  +(u>v?(u-v)*z(1,0):(v-u)*z(0,1));
}
// Flux is equal and opposite between adjacent cells, including across tiles.
void ABasinPilot::Avalanche(int x,int y,int r,int passes){
 int left=FMath::Max(1,x-r),right=FMath::Min(Trail::NX-3,x+r);
 int low=FMath::Max(1,y-r),high=FMath::Min(Trail::NY-3,y+r);
 for(int n=0;n<passes;n++)for(int k=left;k<=right;k++)for(int l=low;l<=high;l++){
  int i=n%2?k:left+right-k,j=n%2?low+high-l:l;
  int p=Trail::at(i,j);
  auto exchange=[&](int q){
   double d=TrailZ[p]-TrailZ[q];
   double excess=FMath::Abs(d)-.67451*Trail::Pitch;
   if(excess>0){float transfer=.46*FMath::Sign(d)*excess;TrailZ[p]-=transfer;TrailZ[q]+=transfer;}
  };
  exchange(p+1);exchange(p+Trail::NY);
 }
}
void ABasinPilot::Boot(V at,V forward,double speed){
 V right(-forward.Y,forward.X,0);
 int side=StepCount%2?1:-1;
 at+=right*(side*10.);
 if(!Trail::inside(at,41))return;
 int x=FMath::RoundToInt((at.X-Trail::X)/Trail::Pitch),y=FMath::RoundToInt((at.Y-Trail::Y)/Trail::Pitch);
 double removed=0,sum=0;
 struct Rim {int idx;double weight;};
 TArray<Rim> rim;
 double pressure=FMath::Clamp(.68+speed/575.,.7,1.4);
 for(int i=x-10;i<=x+10;i++)for(int j=y-10;j<=y+10;j++){
  V delta=V(Trail::X+i*Trail::Pitch,Trail::Y+j*Trail::Pitch,0)-at;
  double u=V::DotProduct(delta,forward),v=V::DotProduct(delta,right);
  // Narrow inside arch, rounded toe and a separate heel pad.
  double arch=exp(-.043*FMath::Square(u+3.4));
  v+=side*(.98*arch+.035*u);
  double w=6.45-1.42*arch+.87*sin(.158*u);
  double edge=hypot(FMath::Max(0.,FMath::Abs(u)-10.),v)-w;
  int id=Trail::at(i,j);
  if(edge<0){
   double lug=.5+.5*cos(.91*u-.69*FMath::Abs(v));
   double gap=1-.73*exp(-FMath::Square((u+4.)/2.1));
   double depth=pressure*gap*(1.66+1.78*lug)*FMath::SmoothStep(0.,2.8,-edge);
   double cut=FMath::Clamp(depth+TrailZ[id]-RestZ[id],0.,depth);
   TrailZ[id]-=cut;removed+=cut;Packing[id]=FMath::Min(1.f,Packing[id]+float(cut*.36));
  }else if(edge<5.5){
   double weight=exp(-.32*FMath::Square(edge-1.6))*(1+.25*sin(2*u));
   sum+=weight;rim.Add({id,weight});
  }
 }
 // The displaced fraction forms a lip. The rest compacts into the bed.
 for(auto& k:rim)TrailZ[k.idx]+=.62*removed*k.weight/FMath::Max(.01,sum);
 PrintLitres+=.38*removed*Trail::Pitch*Trail::Pitch*.001;
 Avalanche(x,y,13,5);
 RebuildTrail(false,x-14,y-14,x+14,y+14);
 ++StepCount;FootNoise=pressure;
 UE_LOG(LogTemp,Display,TEXT("BOOT t=%.3f step=%d side=%d x=%.1f y=%.1f packed=%.4f"),Time,StepCount,side,at.X,at.Y,PrintLitres);
}
// Coarse parcels represent the discharge of a wind-scoured pocket on the lip.
// Resolve impact against the displaced bed and add each parcel exactly once.
void ABasinPilot::Sandfall(double dt){
 if(Pos.X<1850||Pos.X>10000||FMath::Abs(Pos.Y)>3400||Flying){
  if(Sprinkle->IsVisible())Sprinkle->SetVisibility(false);
  if(Silt->GetNumSections())Silt->ClearAllMeshSections();
  FallNoise=0;return;
 }
 if(FallElapsed>=55&&Stream.IsEmpty()){FallNoise=0;return;}
 FallElapsed+=dt;
 double gust=FMath::Clamp(.65+.31*sin(FallElapsed*.94)+.21*cos(FallElapsed*2.2),.18,1.);
 if(FallElapsed<55)FallCarry+=dt*gust*1430;
 while(FallCarry>=1){
  FallCarry-=1;
  V p(6200+FallRandom.FRandRange(-31,31),207+FallRandom.FRandRange(-6,6),728+FallRandom.FRandRange(-8,8));
  V v(FallRandom.FRandRange(-41,40),FallRandom.FRandRange(-110,-76),FallRandom.FRandRange(-40,0));
  Stream.Add({p,v,FallRandom.FRandRange(.48,1.31)});
 }
 TArray<FTransform> xf;
 TArray<V> verts,norm;TArray<FVector2D> uv;TArray<int32> tri;TArray<FColor> colors;
 auto mist=[&](V anchor,V lateral,V along,FColor tone){
  int base=verts.Num();
  verts.Append({anchor-lateral-along,anchor+lateral-along,anchor+lateral+along,anchor-lateral+along});
  tri.Append({base,base+1,base+2,base,base+2,base+3});
  uv.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(1,1),FVector2D(0,1)});
  for(int j=0;j<4;j++){norm.Add(V::UpVector);colors.Add(tone);}
 };
 int landed=0;
 for(int k=Stream.Num()-1;k>=0;k--){
  auto& g=Stream[k];
  g.p+=g.v*dt+V(0,0,-490.5*dt*dt);g.v.Z-=981*dt;
  g.v.X+=dt*(56+24*sin(FallElapsed*2.4)+AirDust*153-g.v.X)*.54;
  if(g.p.Z<=TrailHeight(g.p)){
   int i=FMath::RoundToInt((g.p.X-Trail::X)/Trail::Pitch),j=FMath::RoundToInt((g.p.Y-Trail::Y)/Trail::Pitch);
   TrailZ[Trail::at(i,j)]+=ParcelVolume/(Trail::Pitch*Trail::Pitch);
   Stream.RemoveAtSwap(k);++Settled;++landed;continue;
  }
  double span=.0024*g.breadth;
  xf.Add(FTransform(FRotationMatrix::MakeFromZ(g.v).ToQuat(),g.p,V(span,span,span+.000009*g.v.Size())));
  V along=g.v.GetSafeNormal();
  V lateral=V::CrossProduct(along,Eye->GetComponentLocation()-g.p).GetSafeNormal();
  mist(g.p,lateral*(5.6*g.breadth),along*(11+.016*g.v.Size()),FColor(65,35,15,53));
  double above=g.p.Z-TrailHeight(g.p);
  if(above<58)mist(g.p+V(0,-17,0),lateral*(33*g.breadth),along*24,FColor(72,40,19,uint8(24*(1-above/58))));
 }
 if(landed){
  int i=929,j=219;
  Avalanche(i,j,58,3);
  if(FallElapsed-LastDeposit>.095||Stream.IsEmpty()){
   RebuildTrail(false,i-60,j-60,i+60,j+60);LastDeposit=FallElapsed;
  }
 }
 if(verts.IsEmpty())Silt->ClearAllMeshSections();
 else Silt->CreateMeshSection(0,verts,tri,norm,uv,colors,{},false);
 Sprinkle->ClearInstances();
 if(xf.Num())Sprinkle->AddInstances(xf,false,true,false);
 Sprinkle->SetVisibility(xf.Num()>0);
 FallNoise=gust*FMath::Clamp(470./FMath::Max(1.,V::Distance(Eye->GetComponentLocation(),V(6200,104,190))),0.,1.);
}

void ABasinPilot::WatchTrail(double t){
 auto watch=[&](V at,V aim,double lens){
  Eye->SetFieldOfView(lens);
  at.Z=FMath::Max(at.Z,FloorAt(at)+8.);
  Eye->SetWorldLocationAndRotation(at,(aim-at).Rotation());
 };
 auto above=[&](double x,double y,double z){V p(x,y,0);p.Z=FloorAt(p)+z;return p;};
 if(t<4.6)watch(above(3060+241*t,-116,740-123*t),V(6130,0,739),66);
 else if(t<8.5)watch(above(Pos.X-65,-68,74),above(Pos.X-116,0,0),62);
 else if(t<12.5)watch(above(Pos.X,0,155),V(6510,30,244),82);
 else if(t<16)watch(above(5690+60*(t-12.5),-193,111),V(6220,191,309+59*(t-13)),61);
 else if(t<20)watch(above(5940+39*(t-16),-117,539-105*(t-16)),V(6210,166,568-129*(t-16)),47);
 else if(t<24)watch(above(6030+20*(t-20),35,58),above(6225,98,11),49);
 else if(t<28.6)watch(above(Pos.X,-82,139),V(7710,0,140),78);
 else if(t<32.3)watch(above(Pos.X-72,29,157),above(Pos.X-131,0,6),59);
 else if(t<35.5)watch(above(7090+170*(t-32.3),-54,27),V(14600,0,526),57);
 else if(t<39)watch(above(7810,-64,118+164*(t-35.5)),V(6100,0,423),68);
 else watch(V(7930+274*(t-39),-1170-439*(t-39),2380+462*(t-39)),V(5760,60,428),71);
}
