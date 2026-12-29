 // Valve controls. An analog float, open/closed indicators and a
 // flow meter are driven by the inventory and the measured discharge.
 block(iron,V(-336,-119,113),V(103,46,242));
 block(steel,V(-336,-144,153),V(99,5,142));
 block(iron,V(-336,-149,126),V(85,7,48));
 for(int i:{-1,1})for(int j:{-1,1}){
  V p(-336+i*45,-147,153+j*65);
  rod(iron,p,p-V(0,3,0),4.6);
 }
 rod(metal,V(-344,-146,185),V(-344,-156,185),61);
 rod(ceramic,V(-344,-155,185),V(-344,-157,185),53);
 for(int j=0;j<=16;j++){
  double a=210.-j*15.;
  block(j<14?iron:paint,V(-344,-158,185)+R(a,0,0).Vector()*21,V(j%4?3:6,1,1.3),R(a,0,0));
 }
 FloatNeedle=add.operator()<USceneComponent>(WaterHall);
 FloatNeedle->SetRelativeLocation(V(-344,-160,185));
 part(FloatNeedle,box,iron,V(9,0,0),V(26,2,2.1));
 rod(metal,V(-344,-161,185),V(-344,-163,185),8.);
 for(int j=0;j<2;j++){
  auto* digits=add.operator()<UTextRenderComponent>(WaterHall);
  digits->SetRelativeLocationAndRotation(V(-336,-154,137-j*19),R(0,-90,0));
  digits->SetTextMaterial(LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/UnlitText.UnlitText")));
  digits->SetWorldSize(12.1);digits->SetHorizontalAlignment(EHTA_Center);
  digits->SetTextRenderColor(j==0?FColor(150,243,210):FColor(252,180,89));
  Meter30.Add(digits);
  V led(-302,-148,196-26*j);
  rod(iron,led,led-V(0,5,0),14);
  ValveLed.Add(rod(j?hot:cool,led-V(0,5,0),led-V(0,7,0),10));
 }
 auto pointLight=[&](V at,C tint,double strength,double radius,bool casts){
  auto* light=add.operator()<UPointLightComponent>(WaterHall);
  light->SetRelativeLocation(at);light->SetAttenuationRadius(radius);
  light->SetSourceRadius(casts?11:63);light->SetCastShadows(casts);
  light->SetLightColor(tint);light->SetIntensity(strength);
 };
 for(double x:{-1440.,-897.,-146.,470.,990.}){
  V p(x,-312,309);
  rod(iron,p+V(0,0,29),p+V(0,0,6),12);
  rod(metal,p+V(0,0,9),p,46);
  rod(hot,p,p-V(0,0,5),31)->SetCastShadow(false);
  for(int j=0;j<6;j++){
   double a=UE_DOUBLE_TWO_PI*j/6.;
   V u=p+V(17*cos(a),17*sin(a),0);
   rod(iron,u,u-V(0,0,14),1.6);
  }
  rod(iron,p-V(0,0,14),p-V(0,0,16),37);
  pointLight(p+V(0,19,-34),C(1,.51,.23),x==-146?7800:4850,684,x==-146||x==-897);
 }
 // Recessed strip behind the pool. Broad bounce is independent of task
 // lighting so shadows inside the low gallery retain some sandstone color.
 for(int i=0;i<5;i++){
  double x=-287+136*i;
  block(iron,V(x,243,169),V(131,24,16));
  block(cool,V(x,229,169),V(102,6,9))->SetCastShadow(false);
  for(int j=-3;j<=3;j++)block(metal,V(x+16*j,227,169),V(2,7,14));
 }
 pointLight(V(75,173,196),C(.35,.76,1),6790,634,false);
 pointLight(V(-119,153,627),C(.52,.78,1),17400,1279,true);
 pointLight(V(857,-81,430),C(.46,.79,1),6900,825,false);
 pointLight(V(-1590,-20,242),C(.31,.67,1),6700,811,false);
 pointLight(V(-1889,-305,213),C(.54,.65,1),3150,588,false);
 pointLight(V(-38,99,122),C(.9,.815,.67),1150,302,false);
 pointLight(V(-312,-286,231),C(1,.764,.51),1760,464,false);
 Lantern=add.operator()<USpotLightComponent>(WaterHall);
 Lantern->SetAttenuationRadius(1730);
 Lantern->SetInnerConeAngle(14);Lantern->SetOuterConeAngle(36);
 Lantern->SetSourceRadius(7.4);Lantern->SetCastShadows(true);
 Lantern->SetLightColor(C(.86,.95,1));
 Lantern->SetIntensity(0);
 BasinSurface=mesh(water);
 FreeJet=mesh(jetMat);FreeJet->SetCastShadow(false);
 Splash30=mesh(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Silt16.Silt16")));
 Splash30->SetCastShadow(false);
