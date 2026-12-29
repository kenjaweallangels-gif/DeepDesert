// Centimetres. Clasts are angular fragments of a tilted weak bed. Geometry
// and ground contact share the same 23 local samples per fragment.
void ABasinPilot::PrepareBlocks(){
 ScreeBlocks.Reset();JointRng.Reset();
 BreakClock=-1;BreakCarry=RockCompaction=ImpactSound=DeepestDent=0;
 RockHits=RockRest=0;
 auto rnd=[&](double a,double b){return JointRng.FRandRange(a,b);};
 for(int group=0;group<3;group++)for(int k=0;k<23;k++){
  Clast& c=ScreeBlocks.AddDefaulted_GetRef();
  double x=5360+group*162+71*sin(k*2.39);
  c.radius=k==0?26.-2*group:k==1?18.:rnd(4.,12.);
  double angle=rnd(-.32,.19);
  c.pos=Trail::lip(x,angle)+V(0,c.radius*rnd(.03,.24),0);
  c.vel=V(rnd(-103.,103.),rnd(124.,240.),rnd(-57.,6.));
  c.release=group*2.68+(k==0?.42:rnd(0.,1.62));
  c.rot=FQuat::Identity;
  c.axis=V(rnd(-1,1),rnd(-1,1),rnd(-1,1)).GetSafeNormal();
  c.spin=rnd(2.,6.8);
  double thick=rnd(.49,.81),rot=rnd(0,6.28);
  for(int j=0;j<7;j++){
   double a=rot+j*UE_DOUBLE_TWO_PI/7+rnd(-.19,.19);
   V d=V(cos(a),.83*sin(a),0)*rnd(.79,1.14);
   for(int row=0;row<3;row++){
    V p=d*(row==1?1.:rnd(.53,.89));
    p.Z=(row-1)*thick+.12*p.X+rnd(-.107,.11);
    c.point[row*7+j]=p*c.radius;
   }
  }
  c.point[21]=V(0,0,-thick*c.radius);c.point[22]=V(0,0,thick*c.radius);
 }
 DrawBlocks();
}

void ABasinPilot::DrawBlocks(){
 TArray<V> verts,norm;TArray<FColor> shades;TArray<int32> tri;
 for(const Clast& c:ScreeBlocks){
  V pts[23];for(int i=0;i<23;i++)pts[i]=c.pos+c.rot.RotateVector(c.point[i]);
  auto facet=[&](int a,int b,int d){
   V n=V::CrossProduct(pts[b]-pts[a],pts[d]-pts[a]).GetSafeNormal();
   int k=verts.Num();
   tri.Append({k,k+2,k+1});
   for(int i:{a,b,d}){
    verts.Add(pts[i]);norm.Add((n+.21*(pts[i]-c.pos).GetSafeNormal()).GetSafeNormal());
    uint8 tint=uint8(209+35*(pts[i].Z-c.pos.Z)/c.radius);
    shades.Add(FColor(tint,tint,tint));
   }
  };
  for(int i=0;i<7;i++){
   int j=(i+1)%7;
   facet(j,i,21);facet(i+14,j+14,22);
   for(int m:{0,7}){facet(i+m,j+m,i+m+7);facet(j+m,j+m+7,i+m+7);}
  }
 }
 if(!RockPieces->GetNumSections())RockPieces->CreateMeshSection(0,verts,tri,norm,{},shades,{},false);
 else RockPieces->UpdateMeshSection(0,verts,norm,{},shades,{});
}

void ABasinPilot::DropBlocks(double dt){
 if(BreakClock<0)return;
 auto support=[&](Clast& c){
  double gap=1.e6;
  for(const V& d:c.point){
   V point=c.pos+c.rot.RotateVector(d);
   gap=FMath::Min(gap,point.Z-TrailHeight(point));
  }
  // The underside seats slightly into loose sand. Follow later drift and steps.
  double adjust=gap+.068*c.radius;
  if(FMath::Abs(adjust)<.028)return false;
  c.pos.Z-=adjust;
  return true;
 };
 if(RockRest==ScreeBlocks.Num()){
  bool moved=false;
  for(Clast& c:ScreeBlocks)moved|=support(c);
  if(moved)DrawBlocks();
  return;
 }
 constexpr double h=1./120;
 BreakCarry+=dt;
 int left=Trail::NX,right=0,low=Trail::NY,high=0;
 while(BreakCarry+1e-10>=h){
  BreakCarry-=h;BreakClock+=h;
  for(Clast& c:ScreeBlocks){
   if(BreakClock<c.release||c.asleep)continue;
   c.pos+=h*c.vel-V(0,0,490.5*h*h);c.vel.Z-=981*h;
   c.rot=(FQuat(c.axis,c.spin*h)*c.rot).GetNormalized();
   // Approximate fragment contacts with inscribed spheres after detachment.
   if(c.pos.Z<295)for(Clast& other:ScreeBlocks){
    if(&other==&c||(!other.asleep && &other>&c)||BreakClock<other.release)continue;
    V between=c.pos-other.pos;
    double dist=between.Size(),reach=.84*(c.radius+other.radius);
    if(dist>=reach||dist<.001)continue;
    V axis=between/dist;
    double w=other.asleep?1.:1./(1.+pow(c.radius/other.radius,3));
    c.pos+=axis*((reach-dist)*w);
    other.pos-=axis*((reach-dist)*(1.-w));
    double kick=1.27*FMath::Max(0.,(other.vel-c.vel).Dot(axis));
    c.vel+=axis*(kick*w);other.vel-=axis*(kick*(1.-w));
   }
   double gap=1.e6;V touch(0);
   for(auto d:c.point){
    V p=c.pos+c.rot.RotateVector(d);
    double test=p.Z-TrailHeight(p);
    if(test<gap){gap=test;touch=p;}
   }
   if(gap>0)continue;
   auto slope=[&](V d){return TrailHeight(touch-d)-TrailHeight(touch+d);};
   V n=V(slope(V(4,0,0)),slope(V(0,4,0)),8).GetSafeNormal();
   double closing=FMath::Max(0.,-c.vel.Dot(n));
   c.pos.Z-=gap;
   if(closing>73.){
    ++RockHits;
    int x=FMath::RoundToInt((touch.X-Trail::X)/Trail::Pitch);
    int y=FMath::RoundToInt((touch.Y-Trail::Y)/Trail::Pitch);
    // Effective work of penetration = yield pressure times disturbed volume.
    // Approximate sandstone density 2250 kg/m³, effective resistance 95 kPa.
    double mass=2250.*2.2*pow(.01*c.radius,3);
    double work=.5*mass*FMath::Square(.01*closing);
    double radius=1.09*c.radius+2.7;
    double depth=FMath::Min(.49*c.radius,.54*work/95000.*1.e6*3/(UE_DOUBLE_PI*radius*radius));
    DeepestDent=FMath::Max(DeepestDent,depth);
    int r=FMath::CeilToInt(1.7*radius/Trail::Pitch)+2;
    double cut=0,rim=0;
    for(int pass=0;pass<2;pass++)for(int i=x-r;i<=x+r;i++)for(int j=y-r;j<=y+r;j++){
     double d=hypot(Trail::X+i*Trail::Pitch-touch.X,Trail::Y+j*Trail::Pitch-touch.Y)/radius;
     int key=Trail::at(i,j);
     double w=exp(-FMath::Square((d-1.11)/.27));
     if(pass==0){
      double sink=depth*FMath::Square(FMath::Max(0.,1-d*d));
      TrailZ[key]-=sink;cut+=sink;rim+=w;
      Packing[key]=FMath::Min(1.f,Packing[key]+float(sink*.19));
     }else TrailZ[key]+=w/rim*cut*.71;
    }
    RockCompaction+=.29*cut*Trail::Pitch*Trail::Pitch*.001;
    Avalanche(x,y,r+2,5);
    left=FMath::Min(left,x-r-3);right=FMath::Max(right,x+r+3);
    low=FMath::Min(low,y-r-3);high=FMath::Max(high,y+r+3);
    c.pos.Z-=FMath::Max(0.,touch.Z-gap-TrailHeight(touch));
    double hit=FMath::Min(1.,sqrt(work)*.028);
    double attenuation=FMath::Min(1.,725./FMath::Max(1.,V::Distance(Eye->GetComponentLocation(),touch)));
    ImpactSound=FMath::Max(ImpactSound,hit*attenuation);
    for(int j=0;j<int(1+hit*9);j++){
     double a=JointRng.FRandRange(0,6.28);
     Clouds.Add({touch,V(85*cos(a),85*sin(a),130+110*hit),0,.41+.46*hit,25+72*hit});
    }
   }
   ++c.hits;
   // Normal restitution and Coulomb friction bound outgoing energy.
   V tangent=c.vel-n*c.vel.Dot(n);
   double speed=tangent.Size();
   double rebound=c.hits==1?.228:.126;
   c.vel=n*(closing*rebound)+tangent*FMath::Max(0.,1.-.33*(1+rebound)*closing/FMath::Max(.01,speed));
   c.spin*=.41;
   if(c.vel.Size()<28||c.hits>8){
    c.asleep=true;c.vel=V(0);support(c);RockRest++;
   }
  }
 }
 if(left<=right)RebuildTrail(false,left,low,right,high);
 DrawBlocks();
}

void ABasinPilot::WatchDefile(double t){
 auto bed=[&](double x,double y,double z){V p(x,y,0);p.Z=FloorAt(p)+z;return p;};
 auto shot=[&](V at,V aim,double lens){
  Eye->SetFieldOfView(lens);
  at.Z=FMath::Max(at.Z,FloorAt(at)+7.);
  Eye->SetWorldLocationAndRotation(at,(aim-at).Rotation());
 };
 if(t<5)shot(bed(4280+63*t,-109+31*t,14+4*t*t),V(5380,80,61+14.3*t*t),69);
 else if(t<9)shot(bed(Pos.X-42,66,74),bed(Pos.X-109,0,2),57);
 else if(t<12)shot(bed(5040+43*(t-9),174,163+49*(t-9)),V(5530,-258,405+49*(t-9)),61);
 else if(t<15.2)shot(bed(4930+44*(t-12),175,111),V(5470,-147,256-33*(t-12)),69);
 else if(t<18)shot(bed(5360,157,49+14*(t-15)),bed(5530,-76,46),64);
 else if(t<21)shot(bed(5950,87,77-11*(t-18)),bed(5690,-83,76-22*(t-18)),67);
 else if(t<25)shot(bed(5380+48*(t-21),126,71),bed(5500+43*(t-21),-54,9),58);
 else if(t<29)shot(bed(5995+24*(t-25),19,81),bed(6224,119,23+33*(t-25)),51);
 else if(t<34)shot(bed(Pos.X,0,158),V(10100,77,345),77);
 else if(t<38)shot(bed(6860+193*(t-34),145-78*(t-34),60+93*(t-34)),V(6240,-127,568),74);
 else shot(V(7890+174*(t-38),-117-188*(t-38),446+360*(t-38)),V(5710,27,565),68);
}
