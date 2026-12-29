// Patch shares its four boundaries with the fixed terrain.
double ABasinPilot::ShiftBed(double x,double y,double t,double target)const{
 if(t<0)return 0;
 if(FieldMode)return 100*FaultLayer.read(x*.01,y*.01);
 double edge=FMath::SmoothStep(0.,1750.,FMath::Min(FMath::Min(x-9000.,33000.-x),FMath::Min(y+21000.,9000.-y)));
 if(edge<=0)return 0;
 double wave=0;
 if(t<14){
  double head=FMath::Min(t,11.)*1600-17600;
  double along=y-head, lateral=x-target-1680*sin(y*.00055)*sin(y*.00019);
  double q=FMath::Square(lateral/1770.)+FMath::Square(along/(along>0?1570.:4850.));
  if(q<6)wave=exp(-q)*(990+157*sin(.005*along)+71*cos(.009*lateral))*FMath::SmoothStep(0.,2.,t)*(1-FMath::SmoothStep(10.,14.,t));
 }
 double r=hypot(x-target,y);
 if(t>9&&r<8800){
  double open=FMath::SmoothStep(9.,19.,t),close=FMath::SmoothStep(25.,33.,t);
  double radius=4340+115*sin(x*.006+y*.002)+80*cos(y*.008);
  // Failure propagates from the forward port corner to the rear track.
  double lead=FMath::Clamp((x-target-y*.64)/1760.,-1.,1.);
  double collapse=FMath::SmoothStep(9.-1.65*lead,19.-1.65*lead,t)*FMath::SmoothStep(9.,10.4,t);
  double slump=FMath::SmoothStep(11.,16.,t)*(1.-FMath::SmoothStep(19.,23.,t));
  radius+=slump*(127*sin((x-target)*.003)+95*cos(.005*y));
  wave+=open*((590-248*close)*exp(-FMath::Square((r-radius-260)/897.)))-collapse*(5420-4550*close)*(1-FMath::SmoothStep(1950.-close*1450,radius+317,r));
 }
 return wave*edge;
}
void ABasinPilot::Ripple(double t,double target){
 // The full 75 cm grid remains available to physics. Upload only changed
 // 48 x 60 m sections. Use the same one-cell normal halo on both edges.
 constexpr int W=321,H=401,sx=64,sy=80;
 const bool first=BaseBed.IsEmpty(),cover=t>=9;
 if(first){
  BaseBed.SetNumUninitialized(W*H);
  for(int j=0;j<H;j++)for(int i=0;i<W;i++)BaseBed[j*W+i]=Sand(9000+i*75,-21000+j*75);
 }
 TArray<double> Z;
 TArray<FColor> colors;
 Z.SetNumUninitialized(W*H);colors.SetNumUninitialized(W*H);
 ParallelFor(H,[&](int32 j){
  for(int i=0;i<W;i++){
   const int k=j*W+i;
   double z=BaseBed[k];
   if(cover&&j>=252&&i<320&&j<308)z=Depths[Bed::At(i*6,(j-252)*6)];
   if(t>=0&&FieldMode){
    Z[k]=z+100*FaultLayer.value(k);
    double scoured=FMath::SmoothStep(.08,.98,FaultLayer.rest[k]-FaultLayer.loose[k]);
    double deposited=FMath::SmoothStep(.07,.81,FaultLayer.loose[k]-FaultLayer.rest[k]);
    colors[k]=FColor(255-62*scoured,255-87*scoured-15*deposited,255-106*scoured-44*deposited);
   }else{
    Z[k]=z+ShiftBed(9000+i*75,-21000+j*75,t,target);colors[k]=FColor::White;
   }
  }
 });
 TArray<V> P,N;TArray<FColor> tints;TArray<int32>I;
 const int count=(sx+1)*(sy+1);
 P.SetNumUninitialized(count);N.SetNumUninitialized(count);tints.SetNumUninitialized(count);
 I.Reserve(sx*sy*6);
 int changed=0;
 for(int row=0;row<5;row++)for(int col=0;col<5;col++){
  const int left=col*sx,bottom=row*sy,section=col+row*5;
  bool topology=first||(cover!=Covered&&bottom<=308&&bottom+sy>=252);
  bool dirty=topology||LastZ38.Num()!=W*H;
  int i0=FMath::Max(0,left-1),i1=FMath::Min(W-1,left+sx+1);
  for(int j=FMath::Max(0,bottom-1);!dirty&&j<=FMath::Min(H-1,bottom+sy+1);j++){
   int a=j*W+i0,n=i1-i0+1;
   dirty=FMemory::Memcmp(&Z[a],&LastZ38[a],n*sizeof(double))!=0||
         FMemory::Memcmp(&colors[a],&LastTint38[a],n*sizeof(FColor))!=0;
  }
  if(!dirty)continue;
  ++changed;I.Reset();
  for(int r=0;r<=sy;r++)for(int c=0;c<=sx;c++){
   int i=left+c,j=bottom+r,k=j*W+i,m=r*(sx+1)+c;
   P[m]=V(9000+i*75,-21000+j*75,Z[k]);tints[m]=colors[k];
   double dx=i>0&&i<W-1?Z[k-1]-Z[k+1]:0;
   double dy=j>0&&j<H-1?Z[k-W]-Z[k+W]:0;
   N[m]=V(dx,dy,150).GetSafeNormal();
   if(topology&&r&&c&&(cover||j<=252||j>308))
    I.Append({m-sx-2,m-1,m,m-sx-2,m,m-sx-1});
  }
  if(topology){
   Quake->CreateMeshSection(section,P,I,N,{},tints,{},false);
   if(first&&section)Quake->SetMaterial(section,Quake->GetMaterial(0));
  }else Quake->UpdateMeshSection(section,P,N,{},tints,{});
 }
 if(first||cover!=Covered){TrackBed->SetVisibility(!cover);Covered=cover;}
 LastZ38=MoveTemp(Z);LastTint38=MoveTemp(colors);
 if(Test&&int(t*4)!=int((t-.02)*4))UE_LOG(LogTemp,Display,TEXT("TILES38 t=%.3f uploaded=%d"),t,changed);
}
