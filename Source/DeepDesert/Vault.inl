HollowMesh=Add.operator()<UProceduralMeshComponent>(RootComponent);
HollowMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
FallingGrit=Add.operator()<UProceduralMeshComponent>(RootComponent);
FallingGrit->SetCastShadow(false);
FallingGrit->SetCollisionEnabled(ECollisionEnabled::NoCollision);
FallingGrit->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Silt16.Silt16")));
ShelterFloor(true,-1,0);
P.Reset();I.Reset();N.Reset();
{
 // Two skins joined by broken rock faces at both portals and the roof opening.
 constexpr int L=644,A=196;
 auto index=[](int shell,int i,int j){return (shell*(L+1)+i)*(A+1)+j;};
 auto sky=[](int i,int j){return i>=249&&i<374&&j>=65&&j<129;};
 for(int shell=0;shell<2;shell++)for(int i=0;i<=L;i++)for(int j=0;j<=A;j++){
  double x=Hollow::Begin+(Hollow::End-Hollow::Begin)*i/L;
  double angle=UE_DOUBLE_PI*j/A;
  // Round the four corners in parameter space. The cap uses the same edge samples.
  double du=(i-311.5)/62.5,dv=(j-97.)/32.;
  double bend=1-FMath::SmoothStep(1.,1.93,FMath::Max(FMath::Abs(du),FMath::Abs(dv)));
  double reach=FMath::Max(.001,hypot(du,dv));
  double shrink=.81*bend*(1-FMath::Max(FMath::Abs(du),FMath::Abs(dv))/reach);
  x-=du*446*shrink;angle-=dv*.513*shrink;
  double u=cos(angle),v=FMath::Max(0.,sin(angle));
  double mouth=exp(-FMath::Square((x-Hollow::Begin)/246.))+exp(-FMath::Square((x-Hollow::End)/246.));
  double shaft=FMath::SmoothStep(.52,.91,v)*exp(-FMath::Square((x+120)/623.));
  double w=shell?1380+122*sin(.0037*x)+126*cos(.0054*x):Hollow::width(x);
  double roof=(shell?1620:908)+112*sin(.004*x+.7)+103*cos(.0029*x+u)+76*sin(u*3.1+.002*x);
  V a(x,Hollow::center(x)+u*w,-228+roof*pow(v,.64));
  double m=FMath::PerlinNoise3D(a*.0027);
  double chip=FMath::PerlinNoise3D(a*.0151);
  double bed=a.Z+.08*x+.024*a.Y+11*m;
  double split=pow(.5+.5*cos(.021*x+.0022*bed+.44*sin(.014*bed)+1.4*m),17);
  double face=36*sin(.037*bed+.23*m)+12*sin(.118*bed)+16*sin(.008*bed+.008*x);
  double step=face+92*m+24*chip+(shell?-1:1)*split*64;
  double wobble=(mouth+shaft)*(.64*face+88*m+46*sin(5*angle+.009*x));
  double lip=shell?1.:0.;
  a.X+=wobble+mouth*lip*(i<L/2?183:-183)+11*chip;
  a.Y+=u*step+57*shaft*sin(.014*x+1.6*v);
  a.Z+=v*(.69*step+103*m+57*sin(5.1*angle+.009*x))-.034*x;
  // Weak beds recess in patches. Hard ledges and intersecting joints cast actual shadows.
  double z=a.Z+.08*a.X+.024*a.Y;
  double bedding=FMath::PerlinNoise2D(FVector2D(.0018*a.X,.0107*z));
  double grain=FMath::PerlinNoise3D(a*.041);
  double pocket=FMath::PerlinNoise3D(a*.017+V(31.,-13.,4.));
  double soft=FMath::SmoothStep(-.32,.37,bedding+.36*m);
  double recess=FMath::SmoothStep(.04,.51,pocket+.19*grain)*soft;
  double cut=FMath::SmoothStep(.12,.58,double(FMath::PerlinNoise2D(FVector2D(.0056*a.X+.26*m,.003*z))));
  double relief=3.9*grain+8.2*pocket-27*recess+12*bedding-22*cut;
  a+=V(0,u,v)*(shell?relief:-relief);
  if(!shell&&i==374&&j==95)Nozzle=a;
  P.Add(a);N.Add(V(0));
 }
 auto tri=[&](int a,int b,int c){
  V norm=V::CrossProduct(P[b]-P[a],P[c]-P[a]);I.Append({a,c,b});N[a]+=norm;N[b]+=norm;N[c]+=norm;
 };
 // The same vertex is used on either side of a cap strip. Accumulate
 // area-weighted normals over the strip, keeping the hard lip at both ends.
 TMap<int,int> strip;
 constexpr int segments=64;
 auto bevel=[&](int k){
  if(const int* known=strip.Find(k))return *known;
  int start=P.Num();strip.Add(k,start);
  V a=P[k],b=P[k+index(1,0,0)];
  for(int n=0;n<=segments;n++){
   double f=double(n)/segments;
   V q=FMath::Lerp(a,b,f);
   double z=q.Z+.08*q.X+.024*q.Y;
   double patina=FMath::PerlinNoise3D(q*.0139);
   double seam=FMath::PerlinNoise2D(FVector2D(z*.021,q.Y*.004));
   double grain=FMath::PerlinNoise3D(q*.037);
   double cut=12*seam+8*patina+3*grain;
   V warp(46*FMath::PerlinNoise3D(q*.005)+cut,29*FMath::PerlinNoise3D(q*.009)+.51*cut,
          .62*strata(q)+24*sin(.009*q.Y+.02*q.X)+4*patina);
   P.Add(q+sin(f*UE_DOUBLE_PI)*warp);N.Add(V(0));
  }
  return start;
 };
 auto cap=[&](int a,int b){
  int l=bevel(a),r=bevel(b);
  for(int n=0;n<segments;n++){
   tri(l+n,l+n+1,r+n+1);tri(l+n,r+n+1,r+n);
  }
 };
 for(int i=0;i<L;i++)for(int j=0;j<A;j++){
  if(sky(i,j))continue;
  for(int shell=0;shell<=1;shell++){
   int a=index(shell,i,j),b=index(shell,i+1,j),c=b+1,d=a+1;
   if(!shell){
    tri(a,b,c);tri(a,c,d);
    if(!i||sky(i-1,j))cap(d,a);
    if(i==L-1||sky(i+1,j))cap(b,c);
    if(sky(i,j-1))cap(a,b);
    if(sky(i,j+1))cap(c,d);
   }else{tri(a,c,b);tri(a,d,c);}
  }
 }
 for(int n=0;n<N.Num();n++)if(!N[n].Normalize())N[n]=V::UpVector;
 ProjectRoof(P,I);
 // Fractured blocks, from rounded gravel on the fan to jointed fallen slabs.
 FRandomStream debris(1847);
 // Cache the fan of loose blocks so the sand apron and stone share anchors.
 struct Block{double x,y,r,h,turn,skew,slope;};
 TArray<Block> blocks;
 int sheltered=0;
 for(int j=0;j<6130;j++){
  double x=debris.FRandRange(-3970,3110),side=debris.FRand()<.5?1.:-1.;
  double margin=j<4260?debris.FRandRange(-249,183):debris.FRandRange(-668,863);
  double offset=FMath::Max(17.,Hollow::width(x)+margin);
  double y=Hollow::center(x)+side*offset;
  double size=(.63+pow(debris.FRand(),4)*(.097*offset+3))*(margin<-197?.37:1.);
  if(j%23==0&&offset>469)size*=2.6;
  if(offset<215)size=FMath::Min(3.2,size);
  double turn=debris.FRandRange(-3.14,3.14),h=size*debris.FRandRange(.27,.96);
  double skew=debris.FRandRange(-.49,.44),slope=debris.FRandRange(-.51,.49);
  if(j==0){x=-3278;y=Hollow::Cy+136;size=58;h=66;turn=.34;}
  if(j==1){x=-2900;y=Hollow::Cy-129;size=49;h=47;turn=-.51;}
  if(j==2){x=-3339;y=Hollow::Cy+193;size=29;h=21;}
  if(j==3){x=-3165;y=Hollow::Cy+243;size=37;h=42;}
  if(size>2&&x<-2240&&FMath::Abs(y-Hollow::Cy)<610)
   Apron.stone((x-Hollow::X)/Hollow::Step,Leeward::mid+(y-Hollow::Cy)/Hollow::Step,
    .82*size/Hollow::Step,.64*h);
  blocks.Add({x,y,size,h,turn,skew,slope});
  if(size<4||!Hollow::inside(V(x,y,0),size*2.7+25))continue;
  sheltered++;
  int ix=FMath::RoundToInt((x-Hollow::X)/Hollow::Step),iy=FMath::RoundToInt((y-Hollow::Y)/Hollow::Step);
  int rad=FMath::CeilToInt(size*2.6/Hollow::Step);
  for(int i=ix-rad;i<=ix+rad;i++)for(int k=iy-rad;k<=iy+rad;k++){
   double a=(Hollow::X+i*Hollow::Step-x)/size,b=(Hollow::Y+k*Hollow::Step-y)/size;
   double d=hypot(a,b*1.28);
   int key=Hollow::id(i,k);
   double contact=1-FMath::SmoothStep(.54,1.52,d);
   double lee=FMath::Max(0.,1.-hypot((a-.81)*.61,b*1.44));
   double apron=FMath::Min(10.,.21*h)*(.51*contact+.83*lee);
   FineZ[key]=FMath::Max(FineZ[key],float(FineRest[key]+apron));
   Occlusion[key]=FMath::Min(Occlusion[key],uint8(255.-132*contact));
  }
 }
 FineRest=FineZ;
 ShelterFloor(false,-2,0);
 UE_LOG(LogTemp,Display,TEXT("FAN blocks=%d beds=%d source=%.2f,%.2f,%.2f"),blocks.Num(),sheltered,Nozzle.X,Nozzle.Y,Nozzle.Z);
 for(const auto& block:blocks){
  double x=block.x,y=block.y,size=block.r,h=block.h,turn=block.turn,skew=block.skew,slope=block.slope;
  V core(x,y,HollowHeight(V(x,y,0))-.31*h);
  // Cut an irregular wedge from a rounded block. More samples for stones
  // exposed at eye level on the fans, fewer for tiny chips and buried debris.
  int sides=size<4?7:size<11?11:size<29?18:30;
  double ax=.86+.19*cos(2.7*turn),ay=.68+.12*sin(5.2*turn);
  double ct=cos(turn),st=sin(turn),seed=sin(x*1.52+y*.319);
  grid(sides/2+1,sides,[&](double f,double a){
   double elev=f*2.7-1.13;
   V d(cos(a)*cos(elev),sin(a)*cos(elev),sin(elev));
   auto quart=[](double t){return t*t*t*t;};
   double box=pow(quart(d.X)+quart(d.Y)+quart(d.Z),.25);
   double plane=FMath::Max(.91*d.X+.49*d.Y+.67*d.Z,-.67*d.X-.82*d.Y+.41*d.Z);
   double r=1./FMath::Max(box,plane+.13*seed);
   V q=d*r;
   double flake=FMath::PerlinNoise3D(q*2.21+V(7*seed,turn,3.8));
   double weather=FMath::PerlinNoise3D(q*.92+V(turn,.27*turn,7.19));
   double nick=FMath::PerlinNoise3D(q*5.36+V(seed,8,turn));
   q*=1.+.22*weather+.144*flake+.048*nick;
   double dx=q.X*ax*ct-q.Y*ay*st,dy=q.X*ax*st+q.Y*ay*ct;
   double z=q.Z*h+size*.39*(dx*slope+dy*skew);
   return core+V(dx*size,dy*size,z);
  });
 }
 // Broken fins flank the outer shell and bury the straight base in scree.
 for(int side:{-1,1})for(int i=0;i<8;i++){
  double x=-1870+527*i+debris.FRandRange(-211,211);
  double y=Hollow::Cy+side*(1350+debris.FRandRange(-81,287));
  double radius=debris.FRandRange(329,618);
  buttress(x,y,radius,debris.FRandRange(670,1440),2.37*i+side);
 }
 TArray<FColor> tint;
 for(V a:P){
  double cover=Hollow::shade(a.X)*(1-FMath::SmoothStep(643.,1340.,FMath::Abs(a.Y-Hollow::center(a.X))))*(1-FMath::SmoothStep(735.,1060.,a.Z));
  double gap=Hollow::inside(a)?a.Z-HollowHeight(a):90.;
  double s=(1-.18*cover)*(.55+.45*FMath::SmoothStep(-1.,18.,gap));
  tint.Add(FColor(255*s,255*s,255*s));
 }
 Ground->CreateMeshSection(3,P,I,N,{},tint,{},false);
 Ground->SetMaterial(3,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M42_Strata22.M42_Strata22")));
 // Local diffuse fill on the interior walls near the skylight and entrances.
 for(int x:{-2040,-1250,-210,840,1710,2240}){
  auto* bounce=Add.operator()<UPointLightComponent>(RootComponent);
  bounce->SetCastShadows(false);bounce->SetLightColor(x==-210?C(.76,.857,1):C(1,.832,.675));
  bounce->SetWorldLocation(V(x,Hollow::center(x),175));
  bounce->SetAttenuationRadius(1440);bounce->SetSourceRadius(248);
  bounce->SetIntensity(x==-210?13200:7200);
 }
}
