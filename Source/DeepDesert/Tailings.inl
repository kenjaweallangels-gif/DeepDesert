// Feed samples move on the belt in machine space. Once free of the distributor
// the particles retain the velocity of the chassis at the moment of discharge.
void ABasinPilot::ProcessSand(double dt,bool frozen){
 constexpr double cell=Bed::Pitch*Bed::Pitch/1.e6;
 int first=Bed::NX,last=-1;
 MillBatch.advance(dt,frozen,[&](double output){
  constexpr double h=DuneDrive::Separator::step;
  ++SpillStep;
  if(output>0){
   const int count=FMath::Clamp(int(output*206),8,110);
   for(int s:{-1,1})for(int n=0;n<count;n++){
    double u=(n+Splitter.FRand())/count;
    double y=(u-.5)*454;
    V pos=Rig->GetComponentLocation()+V(-2548,s*516+y,442+Splitter.FRandRange(-13,13));
    V velocity(-426+Driveline.speed*100+Splitter.FRandRange(-97,97)+63*sin(7*u+MillBatch.phase*5),
      y*.32+Splitter.FRandRange(-72,72),-116+Splitter.FRandRange(-56,39));
    Packets.Add({pos,velocity,output/(2*count),Splitter.FRand()});
   }
  }
  int lo=Bed::NX,hi=-1;
  for(int m=Packets.Num()-1;m>=0;--m){
   auto& part=Packets[m];
   part.at+=part.vel*h-V(0,0,490.5*h*h);
   part.vel.Z-=981*h;
   if(part.at.Z>FloorAt(part.at))continue;
   double x=(part.at.X-Bed::Left)/Bed::Pitch,y=(part.at.Y-Bed::Bottom)/Bed::Pitch;
   int i=FMath::Clamp(int(x),1,Bed::NX-3),j=FMath::Clamp(int(y),1,Bed::NY-3);
   double a=FMath::Clamp(x-i,0.,1.),b=FMath::Clamp(y-j,0.,1.);
   for(int dx=0;dx<2;dx++)for(int dy=0;dy<2;dy++){
    float& z=Depths[Bed::At(i+dx,j+dy)];
    double before=z;
    z+=part.volume*(dx?a:1-a)*(dy?b:1-b)/cell;
    Deposited+=(z-before)*cell;
   }
   if(part.grain<.014)Clouds.Add({part.at,V(-124,part.vel.Y,175),0,.87,Splitter.FRandRange(130,234)});
   MillBatch.impact(part.volume);
   lo=FMath::Min(lo,i);hi=FMath::Max(hi,i+1);
   Packets.RemoveAtSwap(m);
  }
  if(hi>=lo){
   RelaxLo=FMath::Max(1,lo-29); RelaxHi=FMath::Min(Bed::NX-2,hi+29);
   SettleLeft=.85;
  }
  if(SettleLeft<=0)return;
  SettleLeft-=h;
  // Each pair exchanges equal volumes. Include diagonals for oblique slopes.
  auto spread=[&](int a,int b,float threshold){
   float& za=Depths[a];float& zb=Depths[b];
   float diff=za-zb;
   if(FMath::Abs(diff)<=threshold)return;
   float flow=(diff-FMath::Sign(diff)*threshold)*.47f;
   double sum=double(za)+zb;
   za-=flow;zb+=flow;
   Deposited+=(double(za)+zb-sum)*cell;
  };
  for(int k=0;k<4;k++){
   bool flip=(k+SpillStep)%2;
   for(int col=RelaxLo;col<=RelaxHi;col++){
    int i=flip?RelaxHi+RelaxLo-col:col;
    for(int row=87;row<=249;row++){
     int j=flip?336-row:row;
     int a=i*Bed::NY+j;
     spread(a,a+1,8.43f);spread(a,a+Bed::NY,8.43f);
     spread(a,a+Bed::NY+1,11.925f);spread(a,a+Bed::NY-1,11.925f);
     if(k==3)MaxBank=FMath::Max(MaxBank,double(Depths[a]));
    }
   }
  }
  first=FMath::Min(first,RelaxLo-1);last=FMath::Max(last,RelaxHi+2);
 });
 for(int tile=first/Bed::Span;tile<=FMath::Min(23,last/Bed::Span);tile++)DrawBed(tile,false);
}

void ABasinPilot::ShowSpoil(){
 V eye=Eye->GetComponentLocation();
 double dist=V::Distance(eye,Rig->GetComponentLocation()+V(-2660,0,275));
 StreamNoise=FMath::Clamp((MillBatch.air+.26*MillBatch.rate)/11.,0.,1.)*FMath::Min(1.,1940./FMath::Max(1.,dist));
 if(Packets.IsEmpty()||dist>58000){
  if(Discharge->GetNumSections())Discharge->ClearAllMeshSections();
  return;
 }
 TArray<V> verts,norm;TArray<int32> tri;TArray<FColor> shades;TArray<FVector2D> uv;
 for(const SpoilParcel& p:Packets){
  double r=p.grain;
  V span=p.vel.GetSafeNormal()*(25+27*r);
  V side=V::CrossProduct(span,eye-p.at).GetSafeNormal()*(12+16*r);
  int k=verts.Num();
  verts.Append({p.at-span-side,p.at+span-side,p.at+span+side,p.at-span+side});
  tri.Append({k,k+1,k+2,k,k+2,k+3});
  uv.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(1,1),FVector2D(0,1)});
  double f=(.69+.45*r)*(.91+.14*sin(.051*p.at.Y+.17*MillBatch.phase));
  FColor color(44*f,21*f,8*f,FMath::Clamp(225.*p.volume/.0025,1.,237.));
  for(int j=0;j<4;j++){norm.Add(V::UpVector);shades.Add(color);}
 }
 Discharge->CreateMeshSection(0,verts,tri,norm,uv,shades,{},false);
}

void ABasinPilot::WatchTailings(double t,V q){
 auto shot=[&](V at,V aim,double lens){
  Eye->SetFieldOfView(lens);
  Eye->SetWorldLocationAndRotation(q+at,(aim-at).Rotation());
 };
 if(t<5)shot(V(6540-320*t,-3780-183*t,1050+105*t),V(380,-110,842),64);
 else if(t<9)shot(V(3520,-1590+330*(t-5),166+46*(t-5)),V(2520,91,254),73);
 else if(t<13)shot(V(-3460,-1550+109*(t-9),241+95*(t-9)),V(-2520,-466,342),68);
 else if(t<19)shot(V(-4550,252,798),V(-2620,0,295),64);
 else if(t<23.5)return; // live bridge
 else if(t<27)shot(V(3310-330*(t-23.5),-1240,2740),V(540,45,1030),63);
 else if(t<32)shot(V(-3900,1860-395*(t-27),164+119*(t-27)),V(-2650,385,365),66);
 else if(t<36)shot(V(-2640,-1730-88*(t-32),62+56*(t-32)),V(-1530,-1410,159),65);
 else shot(V(-4810-756*(t-36),-1850-166*(t-36),2200+708*(t-36)),V(-1040-315*(t-36),0,493),64);
}
