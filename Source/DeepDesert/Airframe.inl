// Centimetres. Each shell is lofted through transverse elliptical stations.
auto* Hull=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Ceramic.Ceramic"));
auto* Carbon=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Graphite.Graphite"));
auto* Alloy=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Titanium.Titanium"));
auto* Stripe=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Ochre.Ochre"));
auto* Glazing=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Visor.Visor"));
auto* Foil=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Foil.Foil"));
struct FStation {double X,Y,Z,W,H;};
auto Loft=[&](USceneComponent* Parent,UMaterialInterface* Material,TArray<FStation> Stations,int Sides=20){
 auto* Mesh=Add.operator()<UProceduralMeshComponent>(Parent);
 TArray<V> Vert,Normals;
 TArray<FVector2D> UV;
 TArray<int32> Tri;
 for(int k=0;k<Stations.Num();k++){
  auto A=Stations[k];
  for(int j=0;j<=Sides;j++){
   double a=2*PI*j/Sides;
   V Radial(0,A.W*cos(a),A.H*sin(a));
   V Pt=V(A.X,A.Y,A.Z)+Radial;
   auto B=Stations[FMath::Max(0,k-1)],D=Stations[FMath::Min(Stations.Num()-1,k+1)];
   V Along(D.X-B.X,D.Y-B.Y+(D.W-B.W)*cos(a),D.Z-B.Z+(D.H-B.H)*sin(a));
   V Normal=V::CrossProduct(V(0,-A.W*sin(a),A.H*cos(a)),Along).GetSafeNormal();
   int i=Vert.Add(Pt);
   Normals.Add(Normal); UV.Add(FVector2D(double(k)/(Stations.Num()-1),double(j)/Sides));
   if(j&&k)Tri.Append({i-Sides-2,i-1,i,i-Sides-2,i,i-Sides-1});
  }
 }
 Mesh->CreateMeshSection(0,Vert,Tri,Normals,UV,TArray<FColor>(),{},false);
 Mesh->SetMaterial(0,Material);
};
auto Rod=[&](USceneComponent* Parent,UMaterialInterface* Mat,V A,V B,double Dia){
 return Part(Parent,Tire,Mat,(A+B)*.5,V(Dia,Dia,V::Distance(A,B)),FRotationMatrix::MakeFromZ(B-A).Rotator());
};
Loft(Ship,Carbon,{{-543,0,24,2,2},{-444,0,16,63,50},{-205,0,3,111,85},{80,0,0,128,104},{280,0,-8,114,83},{450,0,-17,75,54},{562,0,-18,3,3}});
Loft(Ship,Hull,{{-465,0,37,2,2},{-405,0,33,78,52},{-238,0,28,108,76},{-85,0,26,125,94},{40,0,19,130,103},{96,0,10,129,96},{108,0,9,119,89}});
Loft(Ship,Glazing,{{89,0,26,103,63},{125,0,40,120,93},{200,0,41,122,104},{320,0,28,111,99},{424,0,12,86,74},{511,0,-2,49,39},{536,0,-8,2,2}},16);
Loft(Ship,Alloy,{{-747,0,95,5,7},{-699,0,87,26,28},{-320,0,27,64,59},{-251,0,18,44,41}});
Loft(Ship,Hull,{{-220,0,-39,65,21},{-40,0,-42,102,58},{284,0,-37,115,55},{460,0,-32,79,43},{535,0,-24,44,29},{577,0,-18,4,4}});
for(auto A:TArray<FStation>{{121,0,40,121,94},{318,0,28,113,101},{430,0,11,86,74}}){
 Loft(Ship,Carbon,{{A.X-5,0,A.Z,A.W,A.H},{A.X+4,0,A.Z,A.W,A.H}});
}
for(int s:{-1,1}){
 Rod(Ship,Carbon,V(120,49*s,128),V(201,51*s,138),6);
 Rod(Ship,Carbon,V(201,51*s,138),V(318,48*s,121),6);
 Rod(Ship,Carbon,V(318,48*s,121),V(430,37*s,80),6);
 Rod(Ship,Carbon,V(430,37*s,80),V(530,14*s,13),6);
 Rod(Ship,Hull,V(106,s*122,38),V(313,s*114,24),10);
 Rod(Ship,Hull,V(313,s*114,24),V(526,s*38,-5),10);
 // Twin shrouded turbines with annular exhausts and guide vanes.
 double y=s*149.;
 Loft(Ship,Alloy,{{-437,y,2,43,43},{-396,y,2,55,55},{-305,y,5,64,64},{-84,y,6,63,63},{72,y,4,48,48}});
 Loft(Ship,Hull,{{-327,y,6,67,67},{-245,y,6,73,71},{-113,y,6,69,67},{-97,y,6,65,63}});
 for(double x:{-435.,-418.,-393.,-364.,-341.,-220.,-103.,64.}){
  double r=x<-400?50:x<-330?61:x<-110?74:x<0?70:53;
  Rod(Ship,x==-220||x==-103?Stripe:Carbon,V(x,y,5),V(x+8,y,5),r*2);
 }
 for(int end:{-1,1}){
  double x=end<0?-438:76;
  Rod(Ship,Carbon,V(x-1,y,4),V(x+1,y,4),92);
  auto* RotorDisc=Add.operator()<USceneComponent>(Ship);
  RotorDisc->SetRelativeLocation(V(x,y,4)); Impellers.Add(RotorDisc);
  for(int j=0;j<16;j++){
   double a=j*PI/8;
   Part(RotorDisc,Box,Foil,V(end*4,sin(a)*29,cos(a)*29),V(9,5,32),R(0,0,FMath::RadiansToDegrees(a)));
  }
  Part(Ship,Orb,Alloy,V(x,y,4),V(43,32,32));
 }
 for(int j=0;j<10;j++)Part(Ship,Box,Carbon,V(-305+j*10,s*218,7),V(5,5,38),R(-14,0,0));
 for(int j=0;j<7;j++)Rod(Ship,Alloy,V(-380+j*49,s*45,72+j*8),V(-380+j*49,s*71,66+j*8),6);
 // Braided return lines, access latches and a segmented intake lip.
 for(int k:{-1,1}){
  for(int j=0;j<8;j++){
   double x=-314+29*j;
   auto Line=[&](double u){return V(u,s*(207+10*cos((u+211)*.013)),k*24+5+6*sin(u*.027));};
   Rod(Ship,k==1?Alloy:Carbon,Line(x),Line(x+29),5);
   Rod(Ship,Foil,Line(x),Line(x+4),8);
  }
  for(int j=0;j<7;j++){
   double x=134+j*34;
   Part(Ship,Orb,Foil,V(x,s*(124-(x-134)*.052),43-(x-134)*.09+k*3),V(3,4,3));
  }
 }
 for(int j=0;j<20;j++){
  double a=j*PI/10;
  V Pt(71,y+49*sin(a),4+49*cos(a));
  Rod(Ship,Foil,Pt,Pt+V(7,0,0),4);
 }
 Rod(Ship,Carbon,V(231,s*108,-45),V(445,s*70,-47),9);
 Rod(Ship,Stripe,V(253,s*106,-44),V(296,s*99,-45),10);
 Rod(Ship,Alloy,V(457,s*49,-35),V(582,s*47,-27),4);
 Rod(Ship,Foil,V(574,s*47,-27),V(617,s*47,-25),2);
 // Canted tail fins and landing struts.
 for(int i=0;i<2;i++){
  V A(-548-i*47,s*17,68),B(-758-i*21,s*(i?128:121),216);
  Rod(Ship,Alloy,A,B,10);
 }
 Part(Ship,Box,Hull,V(-659,s*69,146),V(111,13,220),R(-45,0,s*35));
 Part(Ship,Box,Stripe,V(-723,s*112,210),V(113,15,28),R(-45,0,s*35));
 for(int t:{-1,1}){
  auto* Leg=Add.operator()<USceneComponent>(Ship);
  Gear.Add(Leg);
  V Foot(t*278,s*159,-154),Hub(t*205,s*86,-40);
  // Telescoping oleo with a fixed clevis, a moving axle and an
  // independent rear drag brace. Shaft and wiper remain coaxial.
  auto* Barrel=Add.operator()<USceneComponent>(Leg);
  auto* Shoe=Add.operator()<USceneComponent>(Leg);
  Actuators.Add(Barrel);SkidPods.Add(Shoe);
  Braces.Add(Rod(Leg,Alloy,V(t*329,s*86,-30),Foot,7.8));
  Rod(Leg,Carbon,Hub-V(0,16,0),Hub+V(0,16,0),30);
  Rod(Leg,Foil,Hub+V(0,s*16,0),Hub+V(0,s*18,0),20);
  Rod(Barrel,Carbon,V(0),V(0,0,1),12.8);
  Rod(Barrel,Foil,V(0,0,.32),V(0,0,.94),14);
  Rod(Barrel,Alloy,V(0),V(0,0,.54),21);
  for(int j=0;j<5;j++){
   double a=.055+.052*j;
   Rod(Barrel,Carbon,V(0,0,a),V(0,0,a+.024),23.8);
  }
  Rod(Barrel,Stripe,V(0,0,.43),V(0,0,.465),22.3);
  Rod(Barrel,Carbon,V(0,0,.515),V(0,0,.562),24.5);
  Rod(Barrel,Carbon,V(9,9,.11),V(12,9,.42),3.7);
  Rod(Barrel,Foil,V(12,9,.42),V(6,7,.82),2.6);
  Rod(Barrel,Alloy,V(0,0,.854),V(0,0,1.),18);
  Rod(Shoe,Carbon,V(0,-14,0),V(0,14,0),25);
  Rod(Shoe,Foil,V(0,-15,0),V(0,15,0),14);
  Rod(Shoe,Alloy,V(0,-16,0),V(0,16,0),9);
  Part(Shoe,Box,Alloy,V(0,0,-12.5),V(119,37,8));
  Part(Shoe,Box,Carbon,V(0,0,-16.8),V(119,37,2.4));
  for(int l:{-1,1}){
   Rod(Shoe,Carbon,V(44,l*12,-10),V(78,l*12,2),6);
   Rod(Shoe,Alloy,V(-48,l*12,-10),V(-65,l*12,-2),5);
   Rod(Shoe,Alloy,V(-40,l*9,-9),V(2,l*9,2),6);
   for(int j=-2;j<=2;j++){
    V bolt(j*23,l*15,-8.5);
    Rod(Shoe,Foil,bolt,bolt+V(0,0,1.8),4.6);
   }
  }
  Part(Shoe,Box,Carbon,V(67,0,-6),V(23,36,4),R(29,0,0));
  Part(Shoe,Box,Stripe,V(72,0,-3.3),V(4,36.3,4.2),R(29,0,0));

 }
 for(int i=0;i<3;i++){
  double x=32-i*151;
  auto* Axis=Add.operator()<USceneComponent>(Ship);
  Axis->SetRelativeLocation(V(x,s*112,88-i*10)); Wings.Add(Axis);
  Rod(Ship,Carbon,V(x-33,s*80,48),V(x,s*120,92-i*10),28);
  Rod(Axis,Alloy,V(-44,0,0),V(44,0,0),45);
  Rod(Axis,Stripe,V(-20,0,0),V(20,0,0),47);
  double L=1040-i*96;
  auto Point=[&](double f,double u,double z){
   double chord=48+100*sin(PI*pow(f,.68));
   return V(-L*(.07+i*.095)*f-58*f*f+chord*u,s*L*f,z+21*sin(f*PI)-13*f);
  };
  auto* Blade=Add.operator()<UProceduralMeshComponent>(Axis);
  TArray<V> Vert,Normals; TArray<FVector2D> UV; TArray<int32> Tri;
  for(int j=0;j<=44;j++)for(int k=0;k<=12;k++){
   double f=j/44.,a=k*PI/6;
   int h=Vert.Add(Point(f,.5*cos(a),s*(2+8*(1-f))*sin(a)));
   BladeSamples[Wings.Num()-1].Add(Vert[h]);
   Normals.Add(V(.16*cos(a),0,s*sin(a)).GetSafeNormal());
   UV.Add(FVector2D(f,k/12.));
   if(j&&k)Tri.Append({h-14,h-13,h,h-14,h,h-1});
  }
  Blade->CreateMeshSection(0,Vert,Tri,Normals,UV,TArray<FColor>(),{},false);
  Blade->SetMaterial(0,i==1?Alloy:Foil);
  for(int j=0;j<12;j++){
   double f=j/12.;
   Rod(Axis,Carbon,Point(f,.49,0),Point((j+1)/12.,.49,0),10-f*6);
   Rod(Axis,j==10||j==2?Stripe:Alloy,Point(f,-.49,0),Point(f,.49,0),j==10?16:6);
  }
  for(int j=1;j<=11;j++){
   double f=j/12.;
   Rod(Axis,j==10?Stripe:Carbon,Point(f,-.44,2+8*(1-f)),Point(f,.44,2+8*(1-f)),j==10?8:2);
   Rod(Axis,Foil,Point(f,-.29,3+6*(1-f)),Point(f-.075,.32,4+7*(1-f)),2.3);
  }
  for(int end:{-1,1}){
   Rod(Axis,Carbon,V(end*39,0,0),V(end*48,0,0),50);
   Rod(Axis,Foil,V(end*48,0,0),V(end*53,0,0),26);
  }
  Rod(Axis,Alloy,V(0),Point(.22,0,7),16);
  Rod(Axis,Carbon,V(20,0,-13),Point(.16,-.32,-8),12);
 }
}
