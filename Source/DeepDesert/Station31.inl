 // Field geophones and portable three-trace recorder. Each housing moves
 // with its sample of the sand bed, even inside the moving bulge.
 {
  auto* cold=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Ice30.Ice30"));
  auto* thermal=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Ember30.Ember30"));
  SurveyDesk=Add.operator()<USceneComponent>(RootComponent);
  SurveyDesk->SetWorldLocation(V(21650,-7350,FloorAt(V(21650,-7350,0))));
  auto panel=[&](UMaterialInterface* finish,V where,V size){
   return Part(SurveyDesk,Box,finish,where,size);};
  panel(Carbon,V(0,0,144),V(235,68,124));
  panel(Alloy,V(0,-35,145),V(229,7,118));
  panel(Carbon,V(-16,-39,149),V(167,4,91));
  for(int j:{-1,1}){
   panel(Stripe,V(111*j,0,143),V(9,72,129));
   panel(Foil,V(109*j,0,210),V(12,75,7));
   for(int m:{-1,1}){
    // Independently level each telescoping brace at its sand contact.
    V ankle(124*j,53*m,0);
    V at=SurveyDesk->GetComponentLocation()+ankle;
    double gx=FloorAt(at+V(12,0,0))-FloorAt(at-V(12,0,0));
    double gy=FloorAt(at+V(0,12,0))-FloorAt(at-V(0,12,0));
    V normal=V(-gx,-gy,24.).GetSafeNormal();
    R angle=FRotationMatrix::MakeFromZ(normal).Rotator();
    ankle.Z=FloorAt(at)-at.Z;
    ankle+=normal*4.5;
    Rod(SurveyDesk,Carbon,ankle,V(81*j,19*m,88),11);
    Rod(SurveyDesk,Alloy,ankle,V(98*j,32*m,59),13);
    Part(SurveyDesk,Box,Carbon,ankle,V(44,34,11),angle);
    Part(SurveyDesk,Box,Stripe,ankle+normal*6.,V(33,24,3),angle);
   }
   for(int n=0;n<6;n++)Rod(SurveyDesk,Carbon,V(105*j,-39,96+18*n),V(105*j,-42,96+18*n),4);
  }
  panel(Hull,V(0,-13,209),V(239,107,6));
  panel(Stripe,V(0,-65,207),V(239,4,7));
  for(int n=0;n<=12;n++){
   panel(Alloy,V(-90+n*12,-41.43,150),V(.31,.43,77));
   panel(Foil,V(-90+n*12,-41.68,108),V(.52,.46,n%3?2:5));
  }
  for(int n=0;n<3;n++){
   double z=124+26*n;
   panel(Alloy,V(-18,-41.6,z),V(144,.5,.5));
   Rod(SurveyDesk,Carbon,V(83,-38,z),V(83,-47,z),18);
   Rod(SurveyDesk,Foil,V(83,-46,z),V(83,-48,z),14);
   panel(Carbon,V(83,-49,z),V(2,2,12));
   panel(n?cold:thermal,V(-96,-42,z),V(3,2,11));
   auto* meter=Add.operator()<UProceduralMeshComponent>(SurveyDesk);
   meter->SetCollisionEnabled(ECollisionEnabled::NoCollision);meter->SetCastShadow(false);
   meter->SetMaterial(0,n?cold:thermal);Oscillograms.Add(meter);
   auto* stub=Add.operator()<USceneComponent>(RootComponent);
   Sensors31.Add(stub);
   Rod(stub,Alloy,V(0,0,-66),V(0,0,231),7);
   Rod(stub,Carbon,V(0,0,5),V(0,0,90),21);
   Rod(stub,Stripe,V(0,0,28),V(0,0,78),24);
   for(int k=0;k<4;k++){
    double a=UE_DOUBLE_PI*.5*k;
    Rod(stub,Carbon,V(0,0,52),V(49*cos(a),49*sin(a),-14),5);
    Rod(stub,Alloy,V(0,0,119+k*20),V(0,0,126+k*20),10);
   }
   Rod(stub,Carbon,V(0,0,208),V(0,0,225),24);
   Rod(stub,thermal,V(0,0,225),V(0,0,249),17);
   Rod(stub,Carbon,V(0,0,249),V(0,0,254),22);
   stub->SetVisibility(false,true);
  }
  auto* digits=Add.operator()<UTextRenderComponent>(SurveyDesk);
  digits->SetRelativeLocationAndRotation(V(-18,-42,100),R(0,-90,0));
  digits->SetTextMaterial(LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/UnlitText.UnlitText")));
  digits->SetWorldSize(9.4);digits->SetHorizontalAlignment(EHTA_Center);
  digits->SetTextRenderColor(FColor(249,194,139));TraceLabel=digits;
  Rod(SurveyDesk,Carbon,V(94,16,207),V(94,16,317),5);
  Rod(SurveyDesk,Alloy,V(94,16,316),V(94,16,421),2);
  Rod(SurveyDesk,thermal,V(94,16,421),V(94,16,434),6);
  SurveyDesk->SetVisibility(false,true);
  SlideVeil=Add.operator()<UProceduralMeshComponent>(RootComponent);
  SlideVeil->SetCollisionEnabled(ECollisionEnabled::NoCollision);SlideVeil->SetCastShadow(false);
  SlideVeil->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Silt16.Silt16")));
 }
