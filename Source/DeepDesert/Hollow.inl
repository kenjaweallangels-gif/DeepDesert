// Centimetres. New rock shelter west of the excavation, outside the flight path.
namespace Hollow {
 constexpr int X=-4200,Y=-7500,NX=2000,NY=960,SX=125,SY=120;
 constexpr double Step=3.75;
 constexpr double Cy=-5700,Begin=-2380,End=2220;
 int id(int i,int j){return FMath::Clamp(i,0,NX)*(NY+1)+FMath::Clamp(j,0,NY);}
 bool inside(V p,double margin=0){
  return p.X>X+margin&&p.Y>Y+margin&&p.X<X+NX*Step-margin&&p.Y<Y+NY*Step-margin;
 }
 double center(double x){return Cy+126*sin(.00176*x)+92*cos(.0031*x+.53);}
 double width(double x){return 545+77*cos(.0038*x)+94*sin(.005*x+.9)+144*exp(-FMath::Square(x/555.));}
 double shade(double x){
  return FMath::SmoothStep(Begin-60,Begin+556,x)*(1-FMath::SmoothStep(End-522,End+78,x))*(1-.82*exp(-FMath::Square((x+120)/454.)));
 }
 double base(double x,double y){
  double d=FMath::Min(FMath::Min(x-X,X+NX*Step-x),FMath::Min(y-Y,Y+NY*Step-y));
  double u=floor(x/150)*150,v=floor(y/150)*150;
  auto edge=[&](double b){return FMath::Lerp(Sand(u,b),Sand(u+150,b),(x-u)/150);};
  double coarse=FMath::Lerp(edge(v),edge(v+150),(y-v)/150);
  if(d<=0)return coarse;
  double a=.0084*x+.00543*y,b=-.00543*x+.0084*y;
  double side=FMath::Abs(y-center(x)),distance=side-width(x);
  double pocket=FMath::SmoothStep(-3290.,-2090.,x)*(1-FMath::SmoothStep(2200.,3140.,x));
  double bank=99*exp(-FMath::Square((distance-64)/208.))*pocket;
  double drift=51*sin(.00276*x+.67*sin(.006*y))+.048*(y-Cy)+24*cos(.008*y+.34*sin(.004*x));
  double swirl=FMath::PerlinNoise2D(FVector2D(.26*a,.49*b));
  double exposed=FMath::Clamp(.71+.84*swirl-.48*shade(x),.04,1.);
  double ripple=sin(a*17+2.7*sin(b*1.63+.8)+4*swirl)+.64*sin(a*22.2+1.5*b+1.92*cos(.97*b-.61*a));
  double spots=FMath::PerlinNoise2D(FVector2D(a*1.6,b*2.7));
  double h=drift+bank+11*swirl+4*spots+exposed*(1.24*ripple+3.1*cos(4.6*a+2.6*swirl+sin(2*b)))+.19*sin(1.43*x)*cos(y*1.28);
  return FMath::Lerp(coarse,h,FMath::SmoothStep(0.,804.,d));
 }
 void constrain(V was,V& p){
  if(p.X<Begin-60||p.X>End+60)return;
  double c=center(p.X),w=width(p.X),y=p.Y-c;
  // Resolve to the side the character entered from. Keep doorways open.
  if(FMath::Abs(y)<w-152 || FMath::Abs(y)>1660)return;
  if(FMath::Abs(was.Y-center(was.X))<width(was.X)-118)p.Y=c+FMath::Sign(y)*(w-152);
  else if(was.X<Begin-60||was.X>End+60)p.X=was.X;
  else p.Y=c+FMath::Sign(y)*1661;
 }
}
double ABasinPilot::HollowHeight(V p)const{
 double a=(p.X-Hollow::X)/Hollow::Step,b=(p.Y-Hollow::Y)/Hollow::Step;
 int i=int(a),j=int(b);
 double u=a-i,v=b-j;
 auto h=[&](int l,int m){return double(FineZ[Hollow::id(i+l,j+m)]);};
 return u>=v?(1-u)*h(0,0)+(u-v)*h(1,0)+v*h(1,1):(1-v)*h(0,0)+(v-u)*h(0,1)+u*h(1,1);
}
void ABasinPilot::ShelterFloor(bool first,int x,int y){
 using namespace Hollow;
 if(first){
  Occlusion.Init(255,(NX+1)*(NY+1));
  FineZ.SetNumUninitialized((NX+1)*(NY+1));
  for(int i=0;i<=NX;i++)for(int j=0;j<=NY;j++)FineZ[id(i,j)]=base(X+i*Step,Y+j*Step);
  FineRest=FineZ;
  if(x==-1)return; // The fan changes the floor before it is uploaded.
 }else if(x==-1){
  FineZ=FineRest;
  UE_LOG(LogTemp,Display,TEXT("FLOOR restored=%d"),int(FineZ==FineRest));
 }
 first=(x==-2);
 UMaterialInterface* floorMat=first?LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M39_Fan28.M39_Fan28")):nullptr;
 for(int col=0;col<NX/SX;col++)for(int row=0;row<NY/SY;row++){
  if(x==-3&&(col>=4||row<3||row>4))continue;
  if(x>=0&&(x<col*SX-RefreshRadius||x>(col+1)*SX+RefreshRadius||y<row*SY-RefreshRadius||y>(row+1)*SY+RefreshRadius))continue;
  TArray<V> verts,norm;TArray<FColor> color;TArray<int32> tri;
  for(int i=col*SX;i<=(col+1)*SX;i++)for(int j=row*SY;j<=(row+1)*SY;j++){
   int key=id(i,j);
   double px=X+i*Step,py=Y+j*Step;
   int k=verts.Add(V(px,py,FineZ[key]));
   norm.Add(V(FineZ[id(i-1,j)]-FineZ[id(i+1,j)],FineZ[id(i,j-1)]-FineZ[id(i,j+1)],2*Step).GetSafeNormal());
   double shadow=shade(px)*(1-FMath::SmoothStep(580.,1050.,FMath::Abs(py-center(px))));
   double s=(Occlusion[key]/255.)*(1-.32*shadow)*FMath::Clamp(1.+.145*(FineZ[key]-FineRest[key]),.46,1.);
   color.Add(FColor(255*s,255*s,255*s));
   if(first&&i>col*SX&&j>row*SY)tri.Append({k-SY-2,k,k-1,k-SY-2,k-SY-1,k});
  }
  int tile=col*(NY/SY)+row;
  if(first){
   HollowMesh->CreateMeshSection(tile,verts,tri,norm,{},color,{},false);
   HollowMesh->SetMaterial(tile,floorMat);
  }else HollowMesh->UpdateMeshSection(tile,verts,norm,{},color,{});
 }
}
void ABasinPilot::HollowStep(V point,V dir,double speed){
 V right(-dir.Y,dir.X,0);
 point+=right*(HollowSteps%2?10.:-10.);
 if(!Hollow::inside(point,46))return;
 int x=FMath::RoundToInt((point.X-Hollow::X)/Hollow::Step),y=FMath::RoundToInt((point.Y-Hollow::Y)/Hollow::Step);
 double rim=0,cut=0;
 double build=FineZ[Hollow::id(x,y)]-FineRest[Hollow::id(x,y)];
 struct Lip{int key;double weight;};TArray<Lip> lips;
 for(int i=x-6;i<=x+6;i++)for(int j=y-6;j<=y+6;j++){
  V d=V(Hollow::X+i*Hollow::Step,Hollow::Y+j*Hollow::Step,0)-point;
  double u=d.Dot(dir),v=d.Dot(right);
  double edge=hypot(FMath::Max(0.,FMath::Abs(u)-9.9),v+.8*sin(.23*u))+.79*cos(.32*u-.16);
  int key=Hollow::id(i,j);
  if(edge<7.4){
   double pressure=(1-FMath::SmoothStep(3.,7.4,edge))*(1.-.71*exp(-FMath::Square((u+2.)/3.)));
   double lug=.86+.18*cos(.91*u-.29*FMath::Abs(v));
   double amount=FMath::Clamp(lug*(2.76+.004*speed)*pressure+FMath::Min(0.f,FineZ[key]-FineRest[key]),0.,3.7);
   cut+=amount;FineZ[key]-=amount;
   if(i>=0&&i<Leeward::W&&j>=360&&j<=600){
    float& f=Apron.packed[Leeward::at(i,j-360)];f=FMath::Min(1.f,f+float(amount*.28));
   }
  }else if(edge<14){
   double w=1-FMath::SmoothStep(7.4,14.,edge);rim+=w;lips.Add({key,w});
  }
 }
 for(auto l:lips)FineZ[l.key]+=.54*cut*l.weight/FMath::Max(rim,.001);
 if(x>=7&&x<=493&&y>=367&&y<=593){
  WestPacked+=.46*cut*Leeward::litres;
  if(PrintIndex<0&&point.X>-3270&&point.X<-3150)PrintIndex=Hollow::id(x,y);
 }
 if(build>8){
  UE_LOG(LogTemp,Display,TEXT("TREAD buildup=%.3f cut=%.3f"),build,build-FineZ[Hollow::id(x,y)]+FineRest[Hollow::id(x,y)]);
 }
 ShelterFloor(false,x,y);
 HollowSteps++;FootNoise=.9;
}
void ABasinPilot::WatchHollow(double t){
 auto shot=[&](V at,V target,double fov){
  Eye->SetFieldOfView(fov);
  Eye->SetWorldLocationAndRotation(at,(target-at).Rotation());
 };
 auto floorpoint=[&](double x,double y,double z){
  V p(x,Hollow::Cy+y,0);p.Z=FloorAt(p)+z;return p;
 };
 if(t<0){shot(V(15020+115*(925./30-30.2),-417,59),V(15381,-181,-15),58);return;}
 if(t<5.4){
  double u=t/5.4;
  shot(floorpoint(-3860+431*u,-187+121*u,29+61*u),floorpoint(-3770+540*u,-139+85*u,3+91*u*u),58);
 }else if(t<9.5){
  shot(floorpoint(Pos.X-46,-34,43),floorpoint(Pos.X-88,0,1.5),51);
 }else if(t<13.8){
  double f=(t-9.5)/4.3;
  shot(floorpoint(-1550-470*f,45+95*f,133+65*f),floorpoint(-3050,-65,98+101*f),78);
 }else if(t<18.4){
  double f=(t-13.8)/4.6;
  shot(floorpoint(-1430+876*f,54,164+46*f),V(-1110+902*f,Hollow::Cy+588,174+118*f),59);
 }else if(t<23){
  double f=(t-18.4)/4.6;
  shot(floorpoint(-874+660*f,-32,208+57*f),V(65+216*f,Hollow::Cy+105,344+686*f),81);
 }else if(t<27.4){
  double f=(t-23)/4.4;
  shot(floorpoint(-427+455*f,-74,53+87*f),floorpoint(669,126,37+166*f),73);
 }else if(t<32.3){
  double f=(t-27.4)/4.9;
  shot(floorpoint(411+1010*f,101-157*f,165),floorpoint(2320,-45,208+56*f),75);
 }else if(t<37.4){
  double f=(t-32.3)/5.1;
  shot(floorpoint(-3090-525*f,118-267*f,156+398*f),floorpoint(-1740,19,312+269*f),82);
 }else{
  double f=(t-37.4)/4.6;
  V cam(-3820-3830*f,-5850+1330*f,1220+1960*f);
  cam.Z=FMath::Max(cam.Z,FloorAt(cam)+520.);
  shot(cam,V(-1040,Hollow::Cy,546),71);
 }
}
