// The opaque exterior is one-sided. The internal window frame follows its curvature.
Interior=Add.operator()<USceneComponent>(Ship);
auto Panel=[&](UMaterialInterface* Material,V P0,V Size){
 return Part(Interior,Box,Material,P0,Size);
};
auto Label=[&](double Y,double Z,double Size,const TCHAR* Value,FColor Tint){
 auto* Readout=Add.operator()<UTextRenderComponent>(Interior);
 Readout->SetRelativeLocationAndRotation(V(354,Y,Z),R(0,180,0));
 Readout->SetTextMaterial(LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/UnlitText.UnlitText")));
 Readout->SetWorldSize(Size);
 Readout->SetHorizontalAlignment(EHTA_Center);
 Readout->SetVerticalAlignment(EVRTA_TextCenter);
 Readout->SetTextRenderColor(Tint);
 Readout->SetText(FText::FromString(Value));
 Readout->SetCastShadow(false);
 return Readout;
};
Panel(Carbon,V(367,0,39),V(16,161,53));
Panel(Alloy,V(364,0,66),V(21,159,2));
Panel(Carbon,V(362,0,68),V(24,163,3));
for(int i=-1;i<=1;i++){
 double Y=i*30.;
 Panel(Alloy,V(358,Y,54),V(3,29,20));
 Panel(Carbon,V(356,Y,54),V(2,27.5,18.5));
 Label(Y,60,2.1,i<0?TEXT("AGL   /   M"):i==0?TEXT("HDG   /   DEG"):TEXT("SPD   /   KMH"),FColor(255,178,78));
 Displays.Add(Label(Y,53.8,6.8,TEXT("000"),FColor(145,248,224)));
 for(int j=0;j<13;j++)Panel(j==6?Stripe:Alloy,V(354.6,Y-11+j*1.83,47),V(.7,.47,j%3?1.:2.1));
}
for(int s:{-1,1}){
 Rod(Interior,Carbon,V(311,s*33,129),V(370,s*64,66),5.6);
 Rod(Interior,Alloy,V(311,s*35,128),V(370,s*66,66),1.6);
 Rod(Interior,Carbon,V(324,s*38,76),V(346,s*65,66),5);
 Rod(Interior,Carbon,V(324,s*38,76),V(340,s*74,112),5);
}
// Twin instrument wells, bolted bezels and illuminated scale markings.
for(int s:{-1,1}){
 double Y=55*s;
 auto Disk=[&](UMaterialInterface* Material,double X,double Radius){
  Rod(Interior,Material,V(X,Y,54),V(X+1.3,Y,54),Radius*2);
 };
 Disk(Alloy,355,10.2);
 Disk(Carbon,353.8,9.3);
 for(int j=0;j<=20;j++){
  const double A=FMath::DegreesToRadians(-130.+13*j);
  V Mark(353.2,Y+7.9*sin(A),54+7.9*cos(A));
  Part(Interior,Box,(j<3||j>17)?Stripe:Hull,Mark,V(.55,.28,j%5?.84:1.75),R(0,0,FMath::RadiansToDegrees(A)));
 }
 auto* Pivot=Add.operator()<USceneComponent>(Interior);
 Pivot->SetRelativeLocation(V(352.7,Y,54));
 Needles.Add(Pivot);
 Part(Pivot,Box,Stripe,V(0,0,2.7),V(.42,.55,8.2));
 Disk(Alloy,351.8,1.15);
 auto* Marking=Label(Y,49,1.72,s<0?TEXT("V/S"):TEXT("PWR"),FColor(237,193,118));
 Marking->SetRelativeLocation(V(351.6,Y,49));
 for(int j=0;j<4;j++){
  double Z=48+j*4.3;
  Rod(Interior,Alloy,V(353,s*69,Z),V(357,s*69,Z),2.65);
  Rod(Interior,j==1?Stripe:Carbon,V(349,s*69,Z+.55),V(354,s*69,Z),1.25);
 }
 for(double Z:{45.,63.})for(double Yb:{15.,45.,66.}){
  Rod(Interior,Alloy,V(353,Yb*s,Z),V(357,Yb*s,Z),1.24);
  Panel(Carbon,V(352.95,Yb*s,Z),V(.16,.88,.17));
 }
}
// Annunciators on the lower rail are visible without looking away from the sand.
Panel(Carbon,V(357,0,41),V(4,86,5.7));
for(int i=-1;i<=1;i++)
 Displays.Add(Label(29*i,41.5,2.45,TEXT(""),FColor(143,240,201)));
auto* Backlight=Add.operator()<UPointLightComponent>(Interior);
Backlight->SetRelativeLocation(V(310,0,66));
Backlight->SetCastShadows(false);
Backlight->SetAttenuationRadius(108);
Backlight->SetIntensity(11.5);
Backlight->SetLightColor(C(.8,.88,1));
Interior->SetVisibility(false,true);
Wake=Add.operator()<UProceduralMeshComponent>(RootComponent);
Wake->SetCastShadow(false);
Wake->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/SandWake.SandWake")));
