// Wind window cut through tilted sandstone beds. Each elevation shares
// bedding planes with the material. Narrow flutes follow vertical joints.
P.Reset();I.Reset();N.Reset();
auto strata=[&](V p){
 double z=p.Z+.08*p.X+.024*p.Y;
 auto n=[](double u,double v){return FMath::PerlinNoise2D(FVector2D(u,v));};
 double t=.66*p.X+.74*p.Y;
 double level=z+8*n(t*.005,z*.008)+2.3*n(.028*t,.013*z);
 double seam=n(.002*t,.019*level);
 double bed=n(.001*t,.004*level);
 return 35*bed+21*seam+6*n(.013*t,.057*level)-21*FMath::SmoothStep(.27,.58,-seam);
};
auto grid=[&](int slices,int sides,auto point){
 int start=P.Num();
 auto tri=[&](int a,int b,int c){
  V norm=V::CrossProduct(P[b]-P[a],P[c]-P[a]);
  I.Append({a,c,b});N[a]+=norm;N[b]+=norm;N[c]+=norm;
 };
 for(int i=0;i<=slices;i++){
  for(int j=0;j<sides;j++){
   P.Add(point(double(i)/slices,UE_DOUBLE_TWO_PI*j/sides));N.Add(V(0));
  }
  if(i)for(int j=0;j<sides;j++){
   int a=start+(i-1)*sides+j,b=start+(i-1)*sides+(j+1)%sides;
   tri(a,b,b+sides);tri(a,b+sides,a+sides);
  }
 }
 for(int i=start;i<N.Num();i++)N[i].Normalize();
};
auto buttress=[&](double x,double y,double rad,double h,double phase){
 grid(176,178,[&](double f,double a){
  double u=cos(a),v=sin(a);
  V base(x+.12*rad*f,y,Sand(x,y)-280+h*1.25*f);
  V axis(u,v,0);
  V q=base+axis*rad;
  double wear=FMath::PerlinNoise3D(q*.0032);
  double flute=FMath::PerlinNoise3D(V(.009*q.X,.009*q.Y,.0008*q.Z));
  double joint=1-FMath::SmoothStep(.013,.079,FMath::Abs(flute+.068*wear-.053));
  double cavity=FMath::PerlinNoise3D(q*.017);
  double pocket=FMath::SmoothStep(.19,.62,cavity+.24*wear);
  double r=rad*(1.09-.24*f+.087*cos(5*a+phase)+.074*sin(3*a-2*f)+.122*wear+.086*flute);
  r+=strata(base+axis*r)-joint*(29+21*wear)-pocket*29+6*FMath::PerlinNoise3D(q*.037);
  double cap=FMath::SmoothStep(.87,1.,f);
  r=FMath::Lerp(r,rad*(.74+.017*sin(3*a+phase)),cap)*(1-.998*cap);
  base.Z+=cap*(FMath::PerlinNoise3D(V(base.X+u*r,base.Y+v*r,base.Z)*.004)*42.-(f-.87)*h*.86);
  return base+V(u*r,v*r*.89,19*sin(phase+2*a)*(1-f)-u*r*.08);
 });
};
for(int s:{-1,1}){
 buttress(6230,s*940,701,1590,s*1.81);
 buttress(5800,s*1220,695,1730,s*2.7);
 buttress(6700,s*1240,807,1470,s*2.2);
 for(int j=0;j<4;j++)buttress(4350+j*1010,s*(1510+151*cos(4*j+s)),611+104*cos(j*3),870+280*sin(2*j+s),j+s);
}
grid(204,154,[&](double f,double a){
 double y=(2*f-1)*1030,u=cos(a),v=-sin(a);
 double q=FMath::Abs(y)/1030.;
 V p(6180+u*(355+99*q*q)+67*sin(.005*y),y,1140-472*q*q+v*(282+221*q*q)+52*cos(.008*y+.27));
 double shelf=FMath::PerlinNoise3D(p*.004);
 double flake=78*shelf+strata(p)+23*FMath::PerlinNoise3D(p*.015)+6*FMath::PerlinNoise3D(p*.037);
 flake-=27*(1-FMath::SmoothStep(.02,.085,FMath::Abs(FMath::PerlinNoise3D(V(p.X*.008,p.Y*.008,p.Z*.001))-.08)));
 return p+V(u*flake,0,v*flake-.08*(p.X-6180));
});
Window38.clear();
for(const auto& pt:P)Window38.mark(pt.X,pt.Y,pt.Z);
// Broken shelf feeding the sand curtain.
grid(42,56,[&](double f,double a){
 double s=FMath::SmoothStep(0.,.26,f);
 return V(6200+cos(a)*(74+221*f)*s,185+510*f,753+68*f-sin(a)*(28+156*f)*s+4*cos(7*a)*s);
});
// Overhanging bed whose exposed lip sheds the movable pieces.
grid(181,116,[&](double f,double a){
 return Trail::lip(5540+738*(f-.5),a);
});
FRandomStream Chips(994);
for(int i=0;i<5600;i++){
 double x=Chips.FRandRange(3980,7960);
 double s=Chips.FRand()<.5?-1:1;
 double y=s*(i<1550?Chips.FRandRange(166,1120):Chips.FRandRange(72,431));
 double patch=FMath::PerlinNoise2D(FVector2D(x*.011,y*.013));
 if(i>=1550&&(patch<-.16||FMath::Abs(y)<165-159*patch))continue;
 if(FMath::Abs(x-6200)<151&&s>0)continue;
 double radius=1.5+FMath::Square(Chips.FRand())*FMath::Clamp((FMath::Abs(y)-128)*.088,1.,81.);
 if(i>=1550)radius*=.29+.48*FMath::Max(0.,patch);
 double z=Trail::inside(V(x,y,0))?Trail::surface(x,y):Sand(x,y);
 V center(x,y,z-radius*.17);
 V bot[7],top[7];
 double rot=Chips.FRandRange(0,6.28),h=radius*Chips.FRandRange(.31,.91);
 for(int j=0;j<7;j++){
  double a=j*UE_DOUBLE_TWO_PI/7+rot;
  V d=V(cos(a),.69*sin(a),0)*radius*Chips.FRandRange(.76,1.18);
  bot[j]=center+d-V(0,0,radius*.34);
  top[j]=center+d*Chips.FRandRange(.41,.89)+V(0,0,h-.19*d.X+.12*d.Y);
 }
 // Fracture large clasts on intersecting planes. Preserve the seed stream
 // and foot locations of smaller fragments when changing the mesh density.
 if(radius>4.5){
  const int samples=radius>17.?32:16;
  const double spin=sin(rot),yaw=cos(rot),seed=sin(.31*x-.872*y);
  const double width=.61+.17*seed;
  grid(samples/2,samples,[&](double f,double angle){
   double elevation=(f-.5)*3.1414;
   V dir(cos(elevation)*cos(angle),cos(elevation)*sin(angle),sin(elevation));
   auto quart=[](double t){return t*t*t*t;};
   double box=pow(quart(dir.X)+quart(dir.Y)+quart(dir.Z),.25);
   double cut=FMath::Max(.96*dir.X+.61*dir.Y+.52*dir.Z,-.65*dir.X-.84*dir.Y+.45*dir.Z);
   double curved=.31+.23*seed;
   double d=FMath::Max(box*(1.-curved)+curved,cut+.13*seed);
   V q=dir/d;
   double pit=FMath::PerlinNoise3D(q*2.7+V(seed,8.7,rot));
   double grain=FMath::PerlinNoise3D(q*5.19+V(rot,seed,2.4));
   double split=FMath::Abs(q.Z+.33*q.X+.17*q.Y-.36*seed+.24*pit);
   q*=1.+.21*pit+.083*grain-.097*(1.-FMath::SmoothStep(.019,.142,split));
   return center+V(radius*(yaw*q.X-spin*q.Y*width),radius*(spin*q.X+yaw*q.Y*width),
                   h*(q.Z+.18*q.Y-.22*seed*q.X));
  });
  continue;
 }
 for(int j=0;j<7;j++){
  int k=(j+1)%7;
  Face(bot[j],bot[k],top[k]);Face(bot[j],top[k],top[j]);
  Face(top[j],top[k],center+V(0,0,h*1.09));
 }
}
Ground->CreateMeshSection(2,P,I,N,{},TArray<FColor>(),{},false);
Ground->SetMaterial(2,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M42_Crag26.M42_Crag26")));
PathMesh=Add.operator()<UProceduralMeshComponent>(RootComponent);
TrailMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M42_Winnow26.M42_Winnow26"));
Sprinkle=Add.operator()<UInstancedStaticMeshComponent>(RootComponent);
Sprinkle->SetStaticMesh(Box);Sprinkle->SetMaterial(0,Paint(C(.32,.147,.05)));
Sprinkle->SetCollisionEnabled(ECollisionEnabled::NoCollision);Sprinkle->SetCastShadow(false);
Silt=Add.operator()<UProceduralMeshComponent>(RootComponent);
Silt->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Silt16.Silt16")));
Silt->SetCastShadow(false);
FrontMesh=Add.operator()<UProceduralMeshComponent>(RootComponent);
FrontMesh->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Haboob.Haboob")));
FrontMesh->SetCastShadow(false);
Streaks=Add.operator()<UProceduralMeshComponent>(RootComponent);
Streaks->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Silt16.Silt16")));
Streaks->SetCastShadow(false);
ClearTrail();
RockPieces=Add.operator()<UProceduralMeshComponent>(RootComponent);
RockPieces->SetCollisionEnabled(ECollisionEnabled::NoCollision);
RockPieces->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M42_Crag26.M42_Crag26")));
PrepareBlocks();
