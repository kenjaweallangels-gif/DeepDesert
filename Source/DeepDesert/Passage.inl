// Use vertices from the wing mesh, including the underside of the foil.
double ABasinPilot::WingMargin(int blade,const FTransform& localToWorld)const{
 double gap=1.e6;
 for(const V& point:BladeSamples[blade]){
  V p=localToWorld.TransformPosition(point);
  gap=FMath::Min(gap,p.Z-FloorAt(p));
 }
 return gap;
}
// Centimetres. Sample the full span at the leading and trailing edges, with
// a 0.48 m lateral buffer beyond the outer hinge + the longest blade.
double ABasinPilot::RockEnvelope(V p,double yaw)const{
 if(p.X>250000.)return 100.*Outer40().envelope(p.X*.01,p.Y*.01,FMath::DegreesToRadians(yaw));
 if(!RockTop33.IsEmpty()&&FMath::Abs(p.X-Sill33::cx)<3800&&FMath::Abs(p.Y-Sill33::cy)<4170){
  V fore=R(0,yaw,0).Vector(),side(-fore.Y,fore.X,0);
  double high=-10000.;
  for(int i=-24;i<=24;i++)for(int j=-8;j<=8;j++){
   V q=p+fore*(j*50.)+side*(i*50.);
   high=FMath::Max(high,Shelf.top(q.X,q.Y)+46.);
   int u=FMath::RoundToInt((q.X-Sill33::cx+1100)*.04);
   int v=FMath::RoundToInt((q.Y-Sill33::cy+2800)*.04);
   if(u>=0&&u<89&&v>=0&&v<225)high=FMath::Max(high,double(RockTop33[u*225+v]));
  }
  return high;
 }
 if(p.X<-97000||p.X>-37400||p.Y<-20800||p.Y>50800)return -10000.;
 V f=R(0,yaw,0).Vector(),s(-f.Y,f.X,0);
 double h=-10000.;
 for(int i=-24;i<=24;i++)for(int j:{-4,-2,0,2,4}){
  V q=p+f*(100*j)+s*(50*i);
  h=FMath::Max(h,100*PassRock.read(q.X*.01,q.Y*.01));
 }
 return h;
}
void ABasinPilot::WatchPassage(double t){
 auto shot=[&](V at,V target,double fov){
  at.Z=FMath::Max(at.Z,FloorAt(at)+135.);
  Eye->SetFieldOfView(fov);
  Eye->SetWorldLocationAndRotation(at,(target-at).Rotation());
 };
 if(t<4.8){
  double u=FMath::Clamp(t/4.8,0.,1.);
  V p(-69950+955*u,-30600+1580*u,0);p.Z=FloorAt(p)+234+3040*u*u;
  shot(p,Craft+V(0,0,126),66);
 }else if(t<9.5){
  double u=(t-4.8)/4.7;
  shot(Craft+V(-2660+1960*u,-3440,1221+1230*u),Craft+V(55,975+495*u,126),68);
 }else if(t<13.9){
  double u=(t-9.5)/4.4;
  shot(Craft+V(2255-1580*u,2450,1750-1590*u),Craft+V(-103,80,224),72);
 }else if(t<17.45){
  // The actual cockpit is selected in Tick, including working instruments.
 }else if(t<21.8){
  double u=(t-17.45)/4.35;
  shot(Craft+V(-980+1900*u,-3530,1460-860*u),Craft+V(-110,1660,380),69);
 }else if(t<25.5){
  double u=(t-21.8)/3.7;
  shot(Craft+V(8160-2240*u,-7900,8740+1150*u),Craft+V(-1155,650,-1945),62);
 }else if(t<30.2){
  double u=(t-25.5)/4.7;
  shot(Craft+V(-2890+730*u,-2010,101+1180*u),Craft+V(128,291,71),72);
 }else if(t<35.4){
  double u=(t-30.2)/5.2;
  shot(V(-63000-1850*u,59900,10280-4570*u),Craft+V(-224,0,84),63);
 }else{
  double u=(t-35.4)/6.6;
  V p(-69500-2210*u,57600+2100*u,0);p.Z=FloorAt(p)+241+381*u;
  shot(p,Craft+V(280,0,94+994*u),69);
 }
}
