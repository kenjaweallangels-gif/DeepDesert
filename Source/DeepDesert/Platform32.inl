 // Open-sided platform. Railings and an independent pressure screen stand
 // away from the truss so the hoist lines remain visible from the desk.
 auto plate=[&](UMaterialInterface* finish,V p,V size,R rot=R::ZeroRotator){
  return part(Deck32,box,finish,p,size,rot);};
 for(int s:{-1,1}){
  for(double x:{-389.,158.}){
   V foot(x,537*s,-2241);
   rod(Deck32,iron,foot,V(x,537*s,349),39);
   for(int i=0;i<5;i++){
    V p(x,537*s,-i*335.);
    rod(Deck32,steel,p,p-V(0,0,20),46);
    rod(Deck32,metal,p,V(-231-x,537*s,-(i+1)*335.),11);
   }
   rod(Deck32,paint,V(x,537*s,226),V(x,537*s,273),42);
  }
  plate(iron,V(-114,540*s,53),V(574,15,12));
  plate(metal,V(-114,540*s,106),V(574,12,10));
  for(int j=0;j<7;j++)plate(iron,V(-360+j*81,540*s,53),V(7,7,111));
  plate(iron,V(-122,540*s,327),V(630,26,37));
 }
 for(int i=0;i<16;i++){
  plate(steel,V(-116,-515+i*68.6,-7.7),V(577,67.9,15.4));
  for(int j=0;j<5;j++)plate(iron,V(-350+112*j,-515+i*68.6,.24),V(2,67.9,.55));
  plate(iron,V(-138,-515+i*68.6,352),V(648,67.9,11));
 }
 plate(iron,V(-408,0,176),V(24,1110,351));
 for(int i=0;i<8;i++){
  double y=-469+i*134;
  plate(metal,V(-392,y,165),V(12,21,337));
  plate(iron,V(163,y,162),V(8,9,335));
  plate(metal,V(-111,y,338),V(624,13,22));
  for(int j=0;j<4;j++)plate(iron,V(-387,y+40,67+61*j),V(16,54,49));
 }
 plate(iron,V(168,0,44),V(18,1070,87));
 plate(paint,V(158,0,78),V(5,1070,10));
 for(int j=0;j<8;j++){
  auto* vane=add.operator()<USceneComponent>(Deck32);
  vane->SetRelativeLocation(V(174,0,107+28*j));Screens32.Add(vane);
  part(vane,box,iron,V(0),V(29,1062,1.9));
  part(vane,box,steel,V(-14,0,0),V(2,1062,2.4));
  for(int s:{-1,1})rod(vane,metal,V(0,519*s,0),V(0,535*s,0),8.6);
 }
 // Main panel. Analog needles show lift line tension and the approaching
 // gust, with a second display for usable clearance and ground reaction.
 plate(iron,V(79,0,48),V(67,200,94));
 plate(metal,V(66,0,94),V(84,206,7));
 plate(steel,V(79,0,123),V(17,208,55),R(6,0,0));
 for(int s:{-1,1}){
  V root(69,69*s,124);
  rod(Deck32,iron,root,root-V(4,0,0),40);
  rod(Deck32,ceramic,root-V(4,0,0),root-V(5,0,0),35);
  for(int j=0;j<=16;j++){
   double a=(212.-j*15.)*UE_DOUBLE_PI/180.;
   V pos(63,69*s+14*cos(a),124+14*sin(a));
   plate(j>12?paint:iron,pos,V(1.,j%2?2.1:4.,.76),R(0,0,-a*180./UE_DOUBLE_PI));
  }
  auto* hand=add.operator()<USceneComponent>(Deck32);
  hand->SetRelativeLocation(V(61,69*s,124));Dial32.Add(hand);
  part(hand,box,iron,V(0,5,0),V(1,17,1.18));
  rod(hand,metal,V(-1,0,0),V(1,0,0),4.8);
  rod(Deck32,iron,V(45,34*s,97),V(45,34*s,101),17);
  for(int i=0;i<6;i++)plate(iron,V(52+i*1.73,34*s,100),V(.92,15,2.4));
  for(int j=0;j<4;j++){
   double y=s*(58+j*10);
   rod(Deck32,iron,V(38,y,97),V(38,y,100),6);
   rod(Deck32,j==3?hot:steel,V(38,y,100),V(38,y,102),5);
  }
  plate(metal,V(78,101*s,125),V(24,7,53));
 }
 plate(iron,V(66,0,124),V(8,83,44));
 for(int j=0;j<3;j++){
  auto* text32=add.operator()<UTextRenderComponent>(Deck32);
  text32->SetRelativeLocationAndRotation(V(61,0,140-12*j),R(0,180,0));
  text32->SetTextMaterial(LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/UnlitText.UnlitText")));
  text32->SetWorldSize(9.2);text32->SetHorizontalAlignment(EHTA_Center);
  text32->SetTextRenderColor(j==2?FColor(255,179,93):FColor(154,239,215));Read32.Add(text32);
 }
 auto light=[&](V at,C tint,double strength,double radius,bool shadow){
  auto* lamp=add.operator()<UPointLightComponent>(Deck32);
  lamp->SetRelativeLocation(at);lamp->SetAttenuationRadius(radius);
  lamp->SetSourceRadius(shadow?13:37);
  lamp->SetCastShadows(shadow);lamp->SetLightColor(tint);lamp->SetIntensity(strength);
 };
 for(int i=-1;i<=1;i++){
  double y=i*315;
  plate(metal,V(-95,y,305),V(62,185,18));
  for(int j=0;j<2;j++)rod(Deck32,i?hot:cool,V(-111+j*31,y-76,295),V(-111+j*31,y+76,295),8)->SetCastShadow(false);
  for(int k=-3;k<=3;k++)plate(iron,V(-95,y+k*23,289),V(59,2,2));
  light(V(-88,y,267),i?C(1,.51,.19):C(.47,.75,1.),i?3350:2690,521,!i);
 }
 light(V(67,-120,203),C(1.,.6,.3),1660,377,true);
 light(V(47,56,141),C(.24,.74,.96),480,178,false);
 Warning32=add.operator()<UPointLightComponent>(Deck32);
 Warning32->SetRelativeLocation(V(65,111,203));Warning32->SetAttenuationRadius(283);
 Warning32->SetCastShadows(false);Warning32->SetLightColor(C(1,.092,.008));Warning32->SetIntensity(0);
