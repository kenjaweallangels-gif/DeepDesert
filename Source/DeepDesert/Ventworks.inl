// Service recess. Local +Y goes through the inlet, local Z is vertical.
{
 auto* plant=Add.operator()<USceneComponent>(RootComponent);
 plant->SetWorldLocation(Inlet);
 auto plate=[&](UMaterialInterface* finish,V p,V size,R rot=R::ZeroRotator){
  return Part(plant,Box,finish,p,size,rot);};
 auto tube=[&](UMaterialInterface* finish,V a,V b,double diam){
  return Rod(plant,finish,a,b,diam);};
 auto hoop=[&](UMaterialInterface* finish,double radius,double depth,double dia,int sides){
  V last(radius,depth,0);
  for(int j=1;j<=sides;j++){
   double a=UE_DOUBLE_TWO_PI*j/sides;
   V end(radius*cos(a),depth,radius*sin(a));
   tube(finish,last,end,dia);last=end;
  }
 };
 // Rolled inlet lip, interior diffuser and bolted mounting flange.
 auto* duct=Add.operator()<UProceduralMeshComponent>(plant);
 TArray<V> shell,ns;TArray<int32> ids;TArray<FVector2D> coords;
 constexpr int nn=96;
 const double flange[][2]={{0,143},{16,138},{116,138},{122,163},{13,165},{0,159},{0,143}};
 for(int j=0;j<7;j++)for(int k=0;k<=nn;k++){
  double a=k*UE_DOUBLE_TWO_PI/nn;
  int p=shell.Add(V(cos(a)*flange[j][1],flange[j][0],sin(a)*flange[j][1]));
  double tilt=j<3?-1:1;
  ns.Add(j==0||j>4?V(0,-1,0):V(tilt*cos(a),0,tilt*sin(a)));
  coords.Add(FVector2D(k/12.,j*.27));
  if(j&&k)ids.Append({p-nn-2,p-1,p,p-nn-2,p,p-nn-1});
 }
 duct->CreateMeshSection(0,shell,ids,ns,coords,TArray<FColor>(),{},false);
 duct->SetMaterial(0,Alloy);
 hoop(Carbon,142,1,7,48);hoop(Brass,158,-2,8,48);
 hoop(Alloy,164,43,9,40);
 for(int j=0;j<36;j++){
  double a=j*UE_DOUBLE_TWO_PI/36;
  V radial(cos(a),0,sin(a));
  tube(Foil,radial*150,radial*150-V(0,7,0),5.2);
  if(j%3==0)plate(Carbon,radial*165+V(0,62,0),V(11,102,22),R(j*10,0,0));
 }
 tube(Carbon,V(0,100,0),V(0,267,0),325);
 Exhauster=Add.operator()<USceneComponent>(plant);
 Exhauster->SetRelativeLocation(V(0,52,0));
 Rod(Exhauster,Alloy,V(0,-22,0),V(0,32,0),64);
 Rod(Exhauster,Brass,V(0,-27,0),V(0,-22,0),49);
 Rod(Exhauster,Carbon,V(0,-32,0),V(0,-27,0),24);
 // Skewed blades have a varying angle of attack along their span.
 for(int j=0;j<11;j++){
  double a=j*360./11;
  for(int k=0;k<8;k++){
   double f=(k+.5)/8.;
   R pose(a+f*f*15,0,-43+29*f);
   Part(Exhauster,Box,k==7?Stripe:k==0?Carbon:Foil,
        pose.Vector()*(27+108*f),V(15,4,19+19*f),pose);
  }
  V radial=R(a,0,0).Vector();
  Rod(Exhauster,Alloy,radial*19-V(0,26,0),radial*19-V(0,30,0),4.8);
 }
 for(int j=-5;j<=5;j++){
  double z=25.*j,w=sqrt(139*139-z*z);
  auto* slat=Add.operator()<USceneComponent>(plant);
  slat->SetRelativeLocation(V(0,4,z));Damper.Add(slat);
  Part(slat,Box,j%3?Alloy:Brass,V(0),V(2*w,3,24));
  Part(slat,Box,Carbon,V(0,-1,-11),V(2*w,3.8,2));
 }
 for(int j=-6;j<=6;j++){
  double x=21.*j,h=sqrt(144*144-x*x);
  tube(Carbon,V(x,-15,-h),V(x,-15,h),2.3);
 }
 for(int j:{-1,1}){
  tube(Foil,V(-134,-16,48*j),V(134,-16,48*j),4);
  plate(Carbon,V(j*154,48,-156),V(36,89,274));
  plate(Brass,V(j*154,1,-166),V(25,11,205));
  for(int k=0;k<5;k++)plate(k%2?Stripe:Carbon,V(j*154,-6,-137-16*k),V(24,5,11),R(24,0,0));
  tube(Alloy,V(146*j,18,87),V(272*j,252,159),19);
  tube(Carbon,V(148*j,21,84),V(218*j,146,127),26);
 }
 // Dust traps and paired outlet pipes. The lower ends are buried in the drift.
 for(int j=0;j<2;j++){
  double x=-223-93*j;
  tube(Brass,V(x,41,-344),V(x,41,97),79);
  tube(Carbon,V(x,41,-296),V(x,41,-203),90);
  tube(Foil,V(x,41,-209),V(x,41,-192),87);
  tube(Carbon,V(x,41,-185),V(x,-31,-185),18);
  tube(Brass,V(x,-31,-185),V(x,-31,-286),17);
  for(int m=0;m<3;m++)tube(Alloy,V(x,-31,-194-23*m),V(x,-31,-199-23*m),21);
  tube(Carbon,V(x,41,92),V(x,41,138),70);
  for(int k=0;k<6;k++)tube(k%2?Alloy:Carbon,V(x,41,-186+54*k),V(x,41,-178+54*k),85);
  for(int k=0;k<9;k++)tube(Foil,V(x,41,96+4*k),V(x,41,97+4*k),74);
  tube(Alloy,V(x,41,138),V(x,41,179),44);
  tube(Brass,V(x,41,179),V(x,327,244),44);
  for(int k=0;k<4;k++)tube(Carbon,V(x,52+60*k,182+13.6*k),V(x,58+60*k,183+13.6*k),51);
  tube(Foil,V(x,26,42),V(-129,121,42),22);
 }
 // Lower service trunk, drain valve and protective saddles.
 for(int i=0;i<3;i++){
  double z=-175-19*i;
  tube(i==1?Carbon:Alloy,V(-219,20,z),V(222,20,z),12);
  for(int j=-3;j<=3;j++)tube(Brass,V(j*52,20,z),V(j*52+6,20,z),17);
  tube(Carbon,V(222,20,z),V(258,310,z-41),13);
 }
 tube(Carbon,V(97,33,-182),V(97,-39,-182),19);
 for(int j=0;j<20;j++){
  double a=j*UE_DOUBLE_TWO_PI/20.,b=a+UE_DOUBLE_TWO_PI/20.;
  V v(97,-39,-182);
  V d(20*cos(a),0,20*sin(a));
  tube(Stripe,v+d,v+V(20*cos(b),0,20*sin(b)),3.6);
  if(j%5==0)tube(Brass,v,v+d,3.);
 }
 for(int j:{-1,1}){
  plate(Carbon,V(j*138,35,-245),V(46,114,97));
  for(int z:{-216,-230})plate(Foil,V(j*138,-23,z),V(44,7,5));
 }
 // Analogue flow indicator, two readouts and a sight glass on the filter.
 plate(Carbon,V(-258,-14,-65),V(139,44,130));
 plate(Brass,V(-258,-39,-65),V(136,7,127));
 plate(Carbon,V(-258,-44,-61),V(123,6,104));
 for(int x:{-316,-200})for(int z:{-118,-12})
  tube(Foil,V(x,-43,z),V(x,-51,z),5);
 for(int z:{-72,-44,-16}){
  plate(Carbon,V(-332,-15,z),V(16,23,19));
  tube(Alloy,V(-334,-21,z),V(-334,-48,z),12);
  tube(Stripe,V(-334,-48,z),V(-334,-54,z),9);
 }
 tube(Alloy,V(-284,-46,-46),V(-284,-56,-46),54);
 tube(Hull,V(-284,-56,-46),V(-284,-58,-46),47);
 for(int k=0;k<=12;k++){
  double a=198.-k*18;
  plate(k>10?Stripe:Carbon,V(-284,-59,-46)+R(a,0,0).Vector()*19,V(k%3?3:6,1,1.3),R(a,0,0));
 }
 FilterHand=Add.operator()<USceneComponent>(plant);
 FilterHand->SetRelativeLocation(V(-284,-60,-46));
 Part(FilterHand,Box,Carbon,V(8,0,0),V(24,1,2.1));
 tube(Foil,V(-284,-61,-46),V(-284,-63,-46),6);
 plate(Alloy,V(-217,-48,-54),V(19,5,79));
 FilterLevel=plate(Stripe,V(-217,-54,-90),V(11,4,1));
 for(int k=0;k<8;k++)plate(Carbon,V(-225,-53,-88+k*10),V(7,4,2));
 for(int j=0;j<2;j++){
  auto* read=Add.operator()<UTextRenderComponent>(plant);
  read->SetRelativeLocationAndRotation(V(-271,-50,-91-15*j),R(0,-90,0));
  read->SetTextMaterial(LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/UnlitText.UnlitText")));
  read->SetWorldSize(10.5);read->SetHorizontalAlignment(EHTA_Center);
  read->SetTextRenderColor(j==0?FColor(139,242,224):FColor(255,172,78));
  FilterMeters.Add(read);
 }
 // Feeder conduits and wall brackets follow the changing gallery width.
 for(int side:{-1,1}){
  V last(0,108,151);
  for(int k=1;k<=37;k++){
   double x=k*45.*side;
   V next(x,Hollow::center(x+Inlet.X)+Hollow::width(x+Inlet.X)-127-Inlet.Y,116+46*sin(.005*x)+.024*x);
   if(k<=5)next=FMath::Lerp(V(0,108,151),next,k/5.);
   for(int m=0;m<3;m++){
    V shift(0,-12*m,-23*m);
    V a=last+shift,b=next+shift;
    tube(m==0?Brass:m==1?Carbon:Alloy,a,b,m==0?22:14);
    if(k%2==0)tube(Alloy,b,b+(a-b).GetSafeNormal()*5,m==0?27:18);
   }
   if(k%4==0)plate(Carbon,next+V(0,69,-24),V(11,213,76));
   last=next;
  }
 }
 for(V p:{V(-260,-89,28),V(121,-76,134),V(-826,-122,77),V(1040,-41,62)}){
  plate(Carbon,p,V(72,34,13));
  tube(Brass,p+V(0,0,6),p+V(0,187,86),11);
  tube(Hull,p+V(-30,-9,-8),p+V(30,-9,-8),8);
  auto* lamp=Add.operator()<UPointLightComponent>(plant);
  lamp->SetRelativeLocation(p+V(0,-16,-27));lamp->SetAttenuationRadius(543);
  lamp->SetCastShadows(false);lamp->SetSourceRadius(17);
  lamp->SetLightColor(p.X==-260?C(.51,.81,1):C(1,.51,.22));lamp->SetIntensity(0);
  ServiceLights.Add(lamp);
 }
 LightDust=Add.operator()<UProceduralMeshComponent>(RootComponent);
 LightDust->SetCollisionEnabled(ECollisionEnabled::NoCollision);LightDust->SetCastShadow(false);
 LightDust->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Silt16.Silt16")));
}
