// Centimetres. Each patch shares edge samples and normals with its neighbours.
namespace Bed {
 constexpr int NX=1921,NY=337,Span=80;
 constexpr double Pitch=12.5, Left=9000, Bottom=-2100;
 constexpr double Path=6600+2*UE_DOUBLE_PI*245;
 constexpr double Pad=Path/84.;
 int At(int i,int j){return FMath::Clamp(i,0,NX-1)*NY+FMath::Clamp(j,0,NY-1);}
}

double ABasinPilot::FloorAt(V P)const{
 if(Deep39&&P.Z<-20000&&V::Dist2D(P,Karst39::Origin)<17000){
  V q=P-Karst39::Origin;
  return Karst39::Origin.Z+KarstGrid39.read(q.X,q.Y).floor;
 }
 if(DeskMode&&P.Z>1100&&V::Dist2D(P,Gantry32::Origin)<800)return Gantry32::Origin.Z;
 if(IsHall&&P.Z<-4100&&V::Dist2D(P,Gallery30::Origin)<2900.){
  V q=P-Gallery30::Origin;
  return Gallery30::Origin.Z+FMath::Max(0.,Gallery30::soil(q.X,q.Y));
 }
 if(!Crescent.z.empty()&&Barchan::inside(P.X,P.Y)){
  int pad=ShoeBed::which(P.X,P.Y);
  return Crescent.read(P.X,P.Y)+Talus.read(P.X,P.Y)+Shelf.read(P.X,P.Y)+(pad<0?0.:Pads[pad].read(P.X-ShoeBed::centre(pad),P.Y-Barchan::mid));
 }
 if(P.X>250000.)return FMath::Max(Sand(P.X,P.Y),100.*Outer40().read(P.X*.01,P.Y*.01));
 if(P.SizeSquared2D()>91400.*91400.)return FMath::Max(Sand(P.X,P.Y),100.*Ranges.read(P.X*.01,P.Y*.01));
 if(P.X<-39200&&P.X>-95200&&P.Y>-19000&&P.Y<49000)
  return FMath::Max(Sand(P.X,P.Y),100.*PassRock.read(P.X*.01,P.Y*.01));
 if(!Ridge.h.empty()&&Brink::inside(P.X,P.Y))return Ridge.read(P.X,P.Y);
 if(!FineZ.IsEmpty()&&Hollow::inside(P))return HollowHeight(P);
 if(!TrailZ.IsEmpty()&&Trail::inside(P))return TrailHeight(P);
 const double u=(P.X-Bed::Left)/Bed::Pitch,v=(P.Y-Bed::Bottom)/Bed::Pitch;
 if(Depths.IsEmpty()||u<0||u>=Bed::NX-1||v<0||v>=Bed::NY-1)return Sand(P.X,P.Y)+ShiftBed(P.X,P.Y,Attack,Impact);
 int i=int(u),j=int(v);
 // Use the same lower-left to upper-right diagonal as the triangles below.
 const double a=u-i,b=v-j;
 auto z=[&](int di,int dj){return double(Depths[Bed::At(i+di,j+dj)]);};
 return (1-FMath::Max(a,b))*z(0,0)+FMath::Min(a,b)*z(1,1)
  +(a>b?(a-b)*z(1,0):(b-a)*z(0,1))+ShiftBed(P.X,P.Y,Attack,Impact);
}

void ABasinPilot::DrawBed(int Tile,bool First){
 TArray<V> P,N; TArray<int32> I; TArray<FColor> Colors;
 int Ny=Bed::NY,Start=Tile*Bed::Span;
 for(int i=Start;i<=Start+Bed::Span;i++)for(int j=0;j<Ny;j++){
  const float H=Depths[Bed::At(i,j)];
  const double X=Bed::Left+i*Bed::Pitch,Y=Bed::Bottom+j*Bed::Pitch;
  int k=P.Add(V(X,Y,H));
  N.Add(V(Depths[Bed::At(i-1,j)]-Depths[Bed::At(i+1,j)],
          Depths[Bed::At(i,j-1)]-Depths[Bed::At(i,j+1)],2*Bed::Pitch).GetSafeNormal());
  float Shade=FMath::Clamp(1.f+(H-BedRest[Bed::At(i,j)])*.0061f,.46f,1.f);
  Colors.Add(FColor(255*Shade,255*Shade*Shade,255*Shade*Shade));
  if(First&&i>Start&&j)I.Append({k-Ny-1,k,k-1,k-Ny-1,k-Ny,k});
 }
 if(First){
  TrackBed->CreateMeshSection(Tile,P,I,N,{},Colors,{},false);
  TrackBed->SetMaterial(Tile,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M39_Fan22.M39_Fan22")));
 }else TrackBed->UpdateMeshSection(Tile,P,N,{},Colors,{});
}
void ABasinPilot::CutSand(double X,bool Reset){
 const bool First=Depths.IsEmpty();
 if(Reset||First){
  if(First){
   BedRest.SetNumUninitialized(Bed::NX*Bed::NY);
   for(int i=0;i<Bed::NX;i++)for(int j=0;j<Bed::NY;j++){
    double x=i*Bed::Pitch,y=j*Bed::Pitch;
    double edge=FMath::SmoothStep(0.,18.,double(FMath::Min3(i,Bed::NX-1-i,FMath::Min(j,Bed::NY-1-j))));
    double warp=FMath::PerlinNoise2D(FVector2D(.004*x,.006*y));
    double crest=sin(.096*x+.047*y+5.1*warp);
    BedRest[Bed::At(i,j)]=edge*(11.*FMath::PerlinNoise2D(FVector2D(.0013*x,.0026*y))
     +4.6*warp+(.69+.51*warp)*crest+.53*FMath::PerlinNoise2D(FVector2D(.02*x,.021*y)));
   }
  }
  Depths=BedRest;
  MillBatch={};Splitter.Reset();Packets.Reset();SettleLeft=Deposited=MaxBank=StreamNoise=0;SpillStep=0;
  Driveline={};LastPad=0;
  SlipPhase.Init(0,Bed::NX); Drift.Init(0,Depths.Num());
  ScourClock=Displaced=Lost=JetSpeed=0;
  LastCut=14000-1850;
  Excavated=0;
 }
 // Stamp only the fresh strip. Heights persist after the vehicle or cutter stops.
 double Front=X+2510;
 if(Front-LastCut<Bed::Pitch*.5&&(Mining||Front<=LastCut))return;
 double picked=0;
 int lo=FMath::Max(1,int((LastCut-Bed::Left-920)/Bed::Pitch));
 int hi=FMath::Min(Bed::NX-2,int((Front-Bed::Left+135)/Bed::Pitch));
 for(int i=lo;i<=hi;i++){
  double x=Bed::Left+i*Bed::Pitch;
  const double cut=FMath::SmoothStep(-78.,95.,Front-x);
  const double fresh=Reset||First?0.:cut-FMath::SmoothStep(-78.,95.,LastCut-x);
  const double press=FMath::SmoothStep(-125.,95.,X+1690-x);
  // Freeze phase at entry, once per world strip. Keep the grooves when the rig brakes.
  if(x>LastCut-820&&x<=Front-820)SlipPhase[i]=100*Driveline.slipDistance;
  const double sink=100*DuneDrive::Drive::sink(DuneDrive::Drive::pressure());
  double voids[2]={},weights[2]={};
  for(int j=10;j<Bed::NY-10;j++){
   const double y=Bed::Bottom+j*Bed::Pitch, ay=FMath::Abs(y);
   double h=0;
   if(ay<1040){
    // Scalloped milling swaths and spoil left between adjacent heads.
    double streak=FMath::PerlinNoise2D(FVector2D(.01*x,.027*y));
    double seam=pow(.5-.5*cos((y+5.6*streak)*UE_DOUBLE_TWO_PI/404),18);
    h=-(33-7*seam+2.8*streak+1.12*FMath::PerlinNoise2D(FVector2D(.044*x,.035*y))+.69*sin(.111*y-.048*x+2.51*streak));
    h*=1-FMath::SmoothStep(936.,1035.,ay);
    picked-=h*fresh*Bed::Pitch*Bed::Pitch/1.e6;
    h*=cut;
   }
   if(ay>=912.5&&ay<1850){
    const double Across=ay-1320;
    double a=FMath::Abs(Across);
    double contact=1-FMath::SmoothStep(199.,286.,a);
    double phase=x-15650+SlipPhase[i]-.21256*(a-121);
    double tread=pow(.5+.5*cos(phase*UE_DOUBLE_TWO_PI/Bed::Pad),5);
    double groove=press*contact*(sink+.53*BedRest[Bed::At(i,j)]+15*tread+1.6*cos(.1*y));
    h-=groove;
    int side=y>0;
    voids[side]+=groove;
    // 43% pore collapse. Deposit the loose remainder in two shoulders.
    weights[side]+=exp(-FMath::Square((a-340)/101.));
   }
   h*=FMath::SmoothStep(12050.,12300.,x);
   int idx=Bed::At(i,j);
   Depths[idx]=BedRest[idx]+h;
  }
  for(int m:{-1,1})for(int j=73;j<148;j++){
   double a=FMath::Abs(j*Bed::Pitch-1320.);
   double w=exp(-FMath::Square((a-340)/101.));
   Depths[Bed::At(i,168+m*j)]+=.57*voids[m>0]*w/weights[m>0]*FMath::SmoothStep(12050.,12300.,x);
  }
 }
 // Relax steep loose side walls towards a 34 degree angle of repose.
 for(int pass=0;pass<5;pass++)for(int col=lo;col<=hi;col++){
  // Alternate traversal to avoid dragging loose sand in one direction.
  int i=pass%2 ? hi+lo-col : col;
  for(int j=1;j<Bed::NY-2;j++){
   int row=pass%2 ? Bed::NY-2-j : j;
   float& A=Depths[Bed::At(i,row)]; float& B=Depths[Bed::At(i,row+1)];
   float diff=A-B;
   float flow=FMath::Sign(diff)*FMath::Max(0.f,FMath::Abs(diff)-8.43f)*.45f;
   A-=flow; B+=flow;
   if(i<hi){
    float& D=Depths[Bed::At(i+1,row)];
    float slope=A-D;
    float spill=FMath::Sign(slope)*FMath::Max(0.f,FMath::Abs(slope)-8.43f)*.38f;
    A-=spill; D+=spill;
   }
  }
 }
 int From=Reset||First?0:FMath::Max(0,(lo-1)/Bed::Span);
 int To=Reset||First?23:FMath::Min(23,(hi+1)/Bed::Span);
 for(int tile=From;tile<=To;tile++)DrawBed(tile,First);
 Excavated+=picked; MillBatch.feed(picked);
 LastCut=Front;
}

void ABasinPilot::DriveMill(double X){
 TArray<FTransform> Plates,Bars,Ore,PinPos,LinkPos;
 X+=100*Driveline.slipDistance;
 if(FMath::FloorToInt((X-14000)/Bed::Pad)>LastPad)Clang=FMath::Max(Clang,.21*Driveline.speed/2.1);
 LastPad=FMath::FloorToInt((X-14000)/Bed::Pad);
 // At the contact patch the lower run travels backwards at road speed.
 for(int s:{-1,1})for(int i=0;i<84;i++){
  double q=FMath::Fmod(Bed::Path+Bed::Pad*i+X-14000,Bed::Path);
  double a=0,dx=0,z=0;
  if(q<3300){dx=1650-q;z=-245;}
  else if(q<3300+245*UE_DOUBLE_PI){
   a=(q-3300)/245; dx=-1650-245*sin(a);z=-245*cos(a);
  }else if(q<6600+245*UE_DOUBLE_PI){
   a=UE_DOUBLE_PI; dx=-1650+q-3300-245*UE_DOUBLE_PI;z=245;
  }else{
   a=UE_DOUBLE_PI+(q-6600-245*UE_DOUBLE_PI)/245;dx=1650-245*sin(a);z=-245*cos(a);
  }
  V P(dx,s*1320,220+z);
  R Rot(-FMath::RadiansToDegrees(a),0,0);
  Plates.Add(FTransform(Rot,P,V(.92,4.95,.32)));
  for(int m:{-1,1}){
   auto Mount=Rot.Quaternion();
   PinPos.Add(FTransform(Mount*R(0,0,90).Quaternion(),P+Mount.RotateVector(V(-45,m*249,0)),V(.227,.227,.28)));
   LinkPos.Add(FTransform(Mount,P+Mount.RotateVector(V(-26,m*241,0)),V(.713,.23,.216)));
   Bars.Add(FTransform(Mount*R(0,-m*12.,0).Quaternion(),P+Mount.RotateVector(V(0,m*121,-23)),V(.23,2.4,.15)));
  }
 }
 Pins->BatchUpdateInstancesTransforms(0,PinPos,false,true,true);
 Links->BatchUpdateInstancesTransforms(0,LinkPos,false,true,true);
 Shoes->BatchUpdateInstancesTransforms(0,Plates,false,true,true);
 Ribs->BatchUpdateInstancesTransforms(0,Bars,false,true,true);
 for(auto& Hub:Wheels)Hub->SetRelativeRotation(R(-FMath::RadiansToDegrees((X-14000)/245),0,0));
 for(auto& Drum:Drums)Drum->SetRelativeRotation(R(Travel*78,0,0));
 for(auto& Axle:SpreaderShafts)Axle->SetRelativeRotation(R(-MillBatch.phase*301,0,0));
 for(int j=0;j<Coolers.Num();j++)
  Coolers[j]->SetRelativeRotation(R(0,(j<4?1:-1)*MillBatch.phase*(124+3*j),0));
 TArray<FTransform> Flights;
 for(int k=0;k<32;k++){
  double u=FMath::Frac(k/32.+MillBatch.phase*.25/.89);
  Flights.Add(FTransform(R(-16.22,0,0),V(2398-u*2670,0,635+u*777),V(.18,8.12,.24)));
 }
 Cleats->BatchUpdateInstancesTransforms(0,Flights,false,true,true);
 // At full load 13 m³/s over a 7.8 m/s belt requires about 1.67 m²
 // of cross section. The finer fraction rides under the larger inclusions.
 if(MillBatch.onbelt>.00001){
  TArray<V> verts,norm;TArray<FColor> tint;TArray<int32> tri;
  bool first=!Bulk->GetNumSections();
  constexpr int width=33;
  for(int i=0;i<=152;i++){
   double u=i/152.,t=u*.89;
   double fill=MillBatch.load(t),phase=(t-MillBatch.phase*.25)*UE_DOUBLE_TWO_PI;
   for(int j=0;j<width;j++){
    double v=(j-16)/16.;
    double ripple=3.1*cos(29*phase+v*6)+2.4*sin(71*phase-14*v)+1.4*cos(11*phase+28*v);
    double z=618+u*777+fill*(6+(26+ripple)*(1-v*v));
    int k=verts.Add(V(2398-u*2670,412*v,z));
    norm.Add(V(.291+.12*sin(71*phase-14*v),.135*v,1).GetSafeNormal());
    uint8 tone=uint8(215+ripple*4);
    tint.Add(FColor(tone,tone,tone));
    if(first&&i&&j)tri.Append({k-width-1,k-1,k,k-width-1,k,k-width});
   }
  }
  if(first)Bulk->CreateMeshSection(0,verts,tri,norm,{},tint,{},false);
  else Bulk->UpdateMeshSection(0,verts,norm,{},tint,{});
 }else if(Bulk->GetNumSections())Bulk->ClearAllMeshSections();
 for(int i=0;i<810;i++){
  double t=FMath::Frac(i*.618034+MillBatch.phase*.25),x=2398-t*3000;
  double fall=FMath::Max(0.,t-.89);
  double z=622+FMath::Min(1.,t/.89)*777-7820*fall*fall+24*MillBatch.load(t)+7*sin(i*258.);
  double size=(.15+.083*sin(i*23.))*sqrt(MillBatch.load(t));
  Ore.Add(FTransform(R(12*i,33*i,0),V(x,384*sin(119.2*i),z),V(size*1.9,size*1.16,size*.79)));
 }
 Grains->BatchUpdateInstancesTransforms(0,Ore,false,true,true);
 LoadPile->SetRelativeScale3D(V(10.9,9.19,.04+(.36+6.6*FMath::Min(1.,MillBatch.product/52.))*(1.-double(Poured)/768.)));
 Scanner->SetRelativeRotation(R(0,Time*54,0));
}

// Permanent compaction under a stationary track. Only touch the two belts,
// leaving the unmined strip between lift and touchdown intact.
void ABasinPilot::StampTouchdown(V pos,double fraction){
 if(fraction<=Footprint+.045||fraction<=0)return;
 Footprint=fraction;
 int from=FMath::Clamp(int((pos.X-Bed::Left-1860)/Bed::Pitch),1,Bed::NX-2);
 int to=FMath::Clamp(int((pos.X-Bed::Left+1860)/Bed::Pitch),1,Bed::NX-2);
 for(int i=from;i<=to;i++)for(int j=1;j<Bed::NY-1;j++){
  double dx=Bed::Left+i*Bed::Pitch-pos.X;
  double y=FMath::Abs(FMath::Abs(Bed::Bottom+j*Bed::Pitch-pos.Y)-1320);
  if(y>432)continue;
  double f=fraction*(1-FMath::SmoothStep(1610.,1850.,FMath::Abs(dx)));
  double rib=pow(.5+.5*cos((dx+1650-.22*y)*UE_DOUBLE_TWO_PI/Bed::Pad),3);
  double depth=f*((36+8*rib)*(1-FMath::SmoothStep(195.,285.,y))-18*exp(-FMath::Square((y-331)/58.)));
  auto& v=Depths[Bed::At(i,j)];
  v=depth>=0?FMath::Min(v,float(-depth)):FMath::Max(v,float(-depth));
 }
 for(int tile=(from-1)/Bed::Span;tile<=FMath::Min(23,(to+1)/Bed::Span);tile++)DrawBed(tile,false);
}
