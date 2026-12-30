// Assemble the actual meshes of each breakaway module under a single pivot.
auto Module=[&](int first,V center,V extent){
 TArray<USceneComponent*> members;
 for(int k=first;k<Rig->GetNumChildrenComponents();k++)members.Add(Rig->GetChildComponent(k));
 auto* pivot=Add.operator()<USceneComponent>(Rig);
 pivot->SetRelativeLocation(center);
 for(auto* item:members)item->AttachToComponent(pivot,FAttachmentTransformRules::KeepWorldTransform);
 Modules.Add(pivot);
 Mount& mount=Mounts.AddDefaulted_GetRef();
 mount.Center=center;mount.Extent=extent;
 SkinModule(Modules.Num()-1,Box);
};
for(int l=0;l<4;l++){
 auto* arc=Add.operator()<UPointLightComponent>(RootComponent);
 arc->SetCastShadows(false);
 arc->SetLightColor(C(1,.396,.095));
 arc->SetAttenuationRadius(1290);
 arc->SetIntensity(0);
 Arcs.Add(arc);
}
Shards=Add.operator()<UInstancedStaticMeshComponent>(RootComponent);
Shards->SetStaticMesh(Box); Shards->SetMaterial(0,Hull);
Shards->SetCollisionEnabled(ECollisionEnabled::NoCollision);
Shards->SetVisibility(false);
Spill=Add.operator()<UInstancedStaticMeshComponent>(RootComponent);
Spill->SetStaticMesh(Orb); Spill->SetMaterial(0,Brass);
Spill->SetCollisionEnabled(ECollisionEnabled::NoCollision);
Fragments.SetNum(768);
for(int k=0;k<Fragments.Num();k++)Spill->AddInstance(FTransform::Identity);
Spill->SetVisibility(false);
// Mobile plant. The deck spans independent crawler assemblies.
auto Slab=[&](UMaterialInterface* Mat,V At,V Size,R Rot=R::ZeroRotator){
 return Part(Rig,Box,Mat,At,Size,Rot);
};
auto Pipe=[&](UMaterialInterface* Mat,V A,V B,double Dia){Rod(Rig,Mat,A,B,Dia);};
auto Instance=[&](UStaticMesh* Geo,UMaterialInterface* Mat){
 auto* Batch=Add.operator()<UInstancedStaticMeshComponent>(Rig);
 Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Batch->SetStaticMesh(Geo); Batch->SetMaterial(0,Mat);
 return Batch;
};
Pins=Instance(Tire,Foil);Links=Instance(Box,Carbon);
for(int i=0;i<336;i++){Pins->AddInstance(FTransform::Identity);Links->AddInstance(FTransform::Identity);}
Shoes=Instance(Box,Alloy); Ribs=Instance(Box,Carbon);
Grains=Instance(Orb,Brass);
Bulk=Add.operator()<UProceduralMeshComponent>(Rig);
Bulk->SetCollisionEnabled(ECollisionEnabled::NoCollision);
Bulk->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M42_Fan22.M42_Fan22")));
Cleats=Instance(Box,Alloy);
for(int i=0;i<32;i++)Cleats->AddInstance(FTransform::Identity);
auto* Bolts=Instance(Tire,Alloy);
for(int i=0;i<168;i++)Shoes->AddInstance(FTransform::Identity);
for(int i=0;i<336;i++)Ribs->AddInstance(FTransform::Identity);
for(int i=0;i<810;i++)Grains->AddInstance(FTransform::Identity);
Slab(Carbon,V(0,0,500),V(4200,2210,420));
Slab(Brass,V(-120,0,815),V(3960,2130,390));
Slab(Alloy,V(-80,0,1032),V(4270,2420,74));
Slab(Carbon,V(-160,0,1090),V(3800,2040,40));
for(int s:{-1,1}){
 Slab(Carbon,V(0,1320*s,220),V(3300,430,480));
 for(int j=-3;j<=3;j++){
  const int X=j*550;
  auto* Hub=Add.operator()<USceneComponent>(Rig);
  Hub->SetRelativeLocation(V(X,1320*s,220)); Wheels.Add(Hub);
  for(auto A:TArray<V>{{493,458,0},{430,475,0},{369,495,0},{238,510,0},{127,543,0}}){
   auto* Mat=A.X>450||A.X==369?Carbon:A.X==238?Brass:Alloy;
   Part(Hub,Tire,Mat,V(0),V(A.X,A.X,A.Y),R(0,0,90));
  }
  // Wheel reduction covers and lug bolts follow the rotating axle.
  Part(Hub,Tire,Carbon,V(0,s*273,0),V(114,114,15),R(0,0,90));
  Part(Hub,Tire,Foil,V(0,s*282,0),V(73,73,11),R(0,0,90));
  auto* Lugs=Add.operator()<UInstancedStaticMeshComponent>(Hub);
  Lugs->SetStaticMesh(Tire); Lugs->SetMaterial(0,Foil);
  Lugs->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  for(int k=0;k<16;k++){
   V Offset=R(11.25+k*22.5,0,0).Vector();
   for(double radius:{86.,161.})
    Lugs->AddInstance(FTransform(R(0,0,90),Offset*radius+V(0,s*(radius<100?258:250),0),V(.143,.143,.157)));
  }
  for(int m=0;m<8;m++){
   double a=m*45.;
   Part(Hub,Box,Alloy,R(a,0,0).Vector()*140+V(0,248*s,0),V(95,18,29),R(a,0,0));
  }
  int cover=Rig->GetNumChildrenComponents();
  Slab(j%2?Brass:Hull,V(X,s*1350,632),V(538,635,142));
  Slab(Carbon,V(X,s*1670,631),V(412,12,56));
  for(int k=-3;k<=3;k++)Slab(Alloy,V(X+k*54,s*1680,632),V(21,15,54),R(-22,0,0));
  Module(cover,V(X,s*1350,632),V(269,339,72));
  Slab(Alloy,V(X,s*1100,846),V(78,206,405));
  Pipe(Carbon,V(X-170,s*1445,703),V(X+130,s*1170,1010),51);
  Pipe(Foil,V(X-20,s*1307,857),V(X+130,s*1170,1010),54);
  for(int m:{-1,1})Bolts->AddInstance(FTransform(R(0,0,90),V(X+m*232,s*1673,636),V(.26,.26,.23)));
 }
 // Side fuel cells, heat exchangers and vented covers.
 for(int i=0;i<4;i++){
  int coolerStart=Rig->GetNumChildrenComponents();
  int x=-1590+i*686;
  Slab(i==1?Stripe:Brass,V(x,842*s,1304),V(647,456,390));
  Slab(Carbon,V(x,s*1075,1308),V(557,17,257));
  for(int j=0;j<9;j++)Slab(Alloy,V(x,s*1101,1194+j*28),V(544,48,13),R(0,0,s*19));
  Slab(Alloy,V(x,s*833,1502),V(650,490,28));
  Part(Rig,Tire,Carbon,V(x,s*833,1532),V(404,404,45));
  auto* CoolerAxis=Add.operator()<USceneComponent>(Rig);
  CoolerAxis->SetRelativeLocation(V(x,s*833,1564));Coolers.Add(CoolerAxis);
  for(int j=0;j<9;j++){
   R Spin(0,j*40,0);
   Part(CoolerAxis,Box,Foil,Spin.Vector()*115,V(151,46,9),R(0,j*40,26));
  }
  for(int j=-4;j<=4;j++){
   double extent=sqrt(201*201-42*42*j*j);
   Pipe(Alloy,V(x-extent,s*833+j*42,1604),V(x+extent,s*833+j*42,1604),7);
  }
  for(int j=0;j<24;j++){
   auto Lip=[&](int k){return V(x+207*cos(k*PI/12),s*833+207*sin(k*PI/12),1604);};
   Pipe(Alloy,Lip(j),Lip(j+1),14);
   if(j%4==0)Pipe(Carbon,Lip(j),Lip(j)-V(0,0,85),16);
  }
  Part(Rig,Tire,Brass,V(x,s*833,1578),V(96,96,39));
  Module(coolerStart,V(x,s*842,1357),V(326,269,258));
 }
 for(int z:{1160,1220}){
  Pipe(Foil,V(-2090,s*1190,z),V(2000,s*1190,z),10);
 }
 for(int j=-10;j<=10;j++)Pipe(Alloy,V(j*198,s*1190,1064),V(j*198,s*1190,1227),12);
 for(int j=0;j<3;j++){
  int exhaust=Rig->GetNumChildrenComponents();
  int x=-1890+139*j;
  Pipe(Carbon,V(x,s*546,1103),V(x,s*546,1880-j*84),106);
  Pipe(Alloy,V(x,s*546,1700-j*84),V(x,s*546,1840-j*84),125);
  Pipe(Stripe,V(x,s*546,1730-j*84),V(x,s*546,1754-j*84),128);
  Module(exhaust,V(x,s*546,1491-j*42),V(65,65,390-j*42));
 }
 // Twin lift cylinders carry the cutter bar.
 Pipe(Alloy,V(1390,s*980,853),V(2440,s*953,300),130);
 Pipe(Carbon,V(1390,s*980,853),V(1920,s*967,571),186);
 Slab(Brass,V(2070,s*1020,365),V(1010,94,252),R(-14,0,0));
 // Belt protection rails.
 for(int z:{583,649})Pipe(z==583?Alloy:Stripe,V(2420,s*461,z),V(-312,s*461,z+795),42);
}
// Central open trough runs from the cutting heads to the hopper.
Slab(Carbon,V(1060,0,942),V(2860,885,64),R(-16.22,0,0));
Slab(Alloy,V(-854,0,1131),V(1270,1040,55));
for(int s:{-1,1}){
 Slab(Brass,V(-884,s*497,1340),V(1250,61,460),R(0,0,s*12));
 Slab(Foil,V(-882,s*544,1570),V(1290,82,39));
}
Slab(Brass,V(-1480,0,1340),V(64,1010,460));
LoadPile=Part(Rig,Orb,Brass,V(-877,0,1150),V(1090,919,40));
// Operator bridge offset to starboard, leaving the central belt exposed.
Slab(Carbon,V(1370,757,1280),V(1040,604,380));
Slab(Hull,V(1410,757,1470),V(1130,678,185));
Slab(Glazing,V(1470,758,1660),V(1035,642,210));
int RoofStart=Rig->GetNumChildrenComponents();
Slab(Alloy,V(1445,758,1790),V(1180,736,59));
Slab(Stripe,V(1445,758,1826),V(1190,746,21));
Module(RoofStart,V(1445,758,1800),V(595,374,47));
for(int k=0;k<6;k++)for(int s:{-1,1})Slab(Carbon,V(953+k*207,758+s*322,1657),V(29,21,235));
for(int k=-2;k<=2;k++)Slab(Alloy,V(1996,758+k*150,1657),V(34,21,245));
int RadarStart=Rig->GetNumChildrenComponents();
Pipe(Alloy,V(1090,820,1840),V(1090,820,2320),26);
Pipe(Stripe,V(1090,820,2110),V(1090,820,2230),35);
Scanner=Part(Rig,Box,Foil,V(1090,820,2326),V(38,420,46));
Module(RadarStart,V(1090,820,2080),V(58,171,287));
for(int j=-2;j<=2;j++){
 int cutter=Rig->GetNumChildrenComponents();
 auto* A=Add.operator()<USceneComponent>(Rig);
 A->SetRelativeLocation(V(2490,j*404,275)); Drums.Add(A);
 Part(A,Tire,Alloy,V(0),V(495,495,396),R(0,0,90));
 for(int m=0;m<12;m++){
  R Angle(30*m+8*j,0,0);
  Part(A,Box,Brass,Angle.Vector()*256,V(58,392,43),Angle);
  for(int i=-1;i<=1;i++)Part(A,Box,(i+m)%3?Foil:Carbon,Angle.Vector()*298+V(0,i*117,0),V(54,85,32),Angle);
 }
 Module(cutter,V(2490,j*404,275),V(313,202,313));
}
// Service platform and twin rear discharge shutters.
Slab(Alloy,V(-2110,0,607),V(256,2090,157));
for(int s:{-1,1}){
 int shutter=Rig->GetNumChildrenComponents();
 Slab(Carbon,V(-2245,s*516,667),V(68,945,360));
 for(int j=0;j<7;j++)Slab(Foil,V(-2283,s*516,514+j*53),V(81,928,22),R(-19,0,0));
 for(int k:{-1,1})Slab(Brass,V(-2310,s*516+425*k,675),V(48,56,410));
 // Lower spreader with side cheeks, bearing caps and staggered vanes.
 int yc=s*516;
 Slab(Alloy,V(-2397,yc,449),V(314,507,30),R(12,0,0));
 Slab(Carbon,V(-2385,yc,659),V(247,555,52),R(12,0,0));
 for(int k:{-1,1}){
  int y=yc+258*k;
  Slab(Brass,V(-2401,y,534),V(303,31,246),R(12,0,0));
  Slab(Foil,V(-2540,y,503),V(42,43,260),R(12,0,0));
  Pipe(Carbon,V(-2447,y,532),V(-2447,y+65*k,532),154);
  Pipe(Alloy,V(-2447,y+66*k,532),V(-2447,y+77*k,532),96);
  Pipe(Alloy,V(-2310,y+119*k,828),V(-2510,y+26*k,635),32);
  Pipe(Carbon,V(-2310,y+119*k,828),V(-2410,y+73*k,732),53);
  for(int n=-2;n<=2;n++)Slab(Foil,V(-2564,y,503+43*n),V(15,27,13));
 }
 auto* rotor=Add.operator()<USceneComponent>(Rig);
 rotor->SetRelativeLocation(V(-2447,yc,532)); SpreaderShafts.Add(rotor);
 Part(rotor,Tire,Carbon,V(0),V(82,82,526),R(0,0,90));
 for(int n=-2;n<=2;n++)for(int k=0;k<6;k++){
  R angle(k*60+9*n,0,0);
  Part(rotor,Box,k%3?Alloy:Stripe,angle.Vector()*67+V(0,n*96,0),V(69,91,16),angle);
 }
 Module(shutter,V(-2275,s*516,667),V(72,473,203));
 Pipe(Carbon,V(-2200,s*995,515),V(-2200,s*995,999),118);
 Pipe(Stripe,V(-2200,s*995,860),V(-2200,s*995,937),124);
 for(int j=0;j<9;j++)Slab(j%2?Stripe:Carbon,V(-2235,s*518+(j-4)*104,961),V(30,75,95),R(0,0,21*s));
}
for(int j=0;j<14;j++)Pipe(Alloy,V(-2240,-121,457+44*j),V(-2240,121,457+44*j),12);
for(int s:{-1,1})Pipe(Alloy,V(-2240,121*s,444),V(-2240,121*s,1215),17);
for(int i=-4;i<=4;i++)Pipe(Foil,V(-2140,236*i,1049),V(-2140,236*i,1228),12);
Pipe(Foil,V(-2140,-946,1228),V(-2140,946,1228),12);
Slab(Carbon,V(1060,0,995),V(2810,832,35),R(-16.22,0,0));
Discharge=Add.operator()<UProceduralMeshComponent>(RootComponent);
Discharge->SetCollisionEnabled(ECollisionEnabled::NoCollision);
Discharge->SetCastShadow(false);
Discharge->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Silt16.Silt16")));
CutSand(14000,true);
// Service boxes, oil lines and replaceable armour behind the cutter.
auto* SteelTrim=Instance(Box,Alloy);
auto* Gaskets=Instance(Box,Carbon);
auto* Panels=Instance(Box,Brass);
auto* Marks=Instance(Box,Stripe);
auto Trim=[](UInstancedStaticMeshComponent* Batch,V At,V Size,R Rot=R::ZeroRotator){
 Batch->AddInstance(FTransform(Rot,At,Size*.01));
};
for(int side:{-1,1}){
 for(int i=-3;i<=3;i++){
  double x=550*i;
  for(int m:{-1,1}){
   Trim(SteelTrim,V(x+247*m,side*1350,708),V(24,625,12));
   for(int z:{590,675})Trim(Bolts,V(x+229*m,side*1676,z),V(15,15,20),R(0,0,90));
   for(int z:{792,862,936})Trim(Bolts,V(x+189*m,side*1104,z),V(19,19,21),R(0,0,90));
  }
  Trim(Gaskets,V(x,side*1072,854),V(462,18,266));
  Trim(Panels,V(x,side*1087,854),V(445,17,245));
  Trim(SteelTrim,V(x,side*1101,870),V(255,17,133));
  for(int j=-3;j<=3;j++)Trim(Gaskets,V(x+j*32,side*1114,874),V(16,18,93),R(-18,0,0));
 }
 for(int z:{736,763}){
  Pipe(Carbon,V(-1940,side*1136,z),V(1920,side*1136,z),19);
  for(int j=-8;j<=8;j++)Trim(SteelTrim,V(227*j,side*1136,z),V(23,31,30));
 }
 for(int j=-10;j<=10;j++){
  Trim(Gaskets,V(197*j,side*1213,1030),V(192,13,51));
  Trim(j%3?SteelTrim:Marks,V(197*j,side*1222,1030),V(153,8,24));
 }
}
{
 for(int j=-5;j<=5;j++){
  Trim(Gaskets,V(2109,j*185,793),V(24,180,368));
  Trim(Panels,V(2127,j*185,793),V(18,165,350));
  for(int z:{658,925})for(int k:{-1,1})
   Trim(Bolts,V(2141,j*185+k*62,z),V(14,14,16),R(90,0,0));
  for(int k=-3;k<=3;k++)Trim(SteelTrim,V(2143,j*185,790+22*k),V(25,126,11),R(21,0,0));
 }
}
// Bridge sunshade, window seals and paired windscreen wipers.
for(int s:{-1,1}){
 Trim(SteelTrim,V(1460,758+s*367,1756),V(1140,94,14),R(0,0,s*15));
 Trim(Gaskets,V(1460,758+s*324,1564),V(1080,18,19));
 for(int i=-2;i<=2;i++){
  int x=1470+i*207;
  Pipe(Carbon,V(x-69,758+s*336,1576),V(x+36,758+s*336,1696),7);
  Trim(SteelTrim,V(x+37,758+s*343,1671),V(8,7,141),R(12,0,0));
 }
}
for(int i=-2;i<=2;i++){
 Pipe(Carbon,V(2011,705+i*148,1564),V(2011,784+i*148,1691),8);
 Trim(SteelTrim,V(2018,784+i*148,1665),V(8,9,142),R(0,0,12));
}
// Recessed maintenance lights along the crawler walkways.
for(int s:{-1,1})for(int j=-1;j<=1;j++){
 V L(j*1440,s*1270,1010);
 Slab(Carbon,L,V(115,66,33));
 Slab(Foil,L-V(0,0,19),V(91,49,10));
 auto* WorkLight=Add.operator()<UPointLightComponent>(Rig);
 WorkLight->SetRelativeLocation(L+V(0,100*s,-70));
 WorkLight->SetLightColor(C(.86,.91,1));
 WorkLight->SetCastShadows(false);
 WorkLight->SetAttenuationRadius(975);
 WorkLight->SetIntensity(1850);
}
// Guarded floodlights at the corners of the service deck.
for(int s:{-1,1})for(int end:{-1,1}){
 V loc(1830*end,1230*s,1170);
 Slab(Carbon,loc,V(155,62,81));
 Slab(Foil,loc+V(0,32*s,0),V(141,6,63));
 for(int j:{-1,1}){
  Part(Rig,Tire,Alloy,loc+V(34*j,39*s,0),V(56,56,14),R(0,0,90));
  Part(Rig,Tire,Glazing,loc+V(34*j,48*s,0),V(46,46,5),R(0,0,90));
 }
 for(int j=-3;j<=3;j++)Pipe(Carbon,loc+V(j*22,53*s,-36),loc+V(j*22,53*s,36),4);
 auto* light=Add.operator()<UPointLightComponent>(Rig);
 light->SetRelativeLocation(loc+V(0,144*s,55));
 light->SetCastShadows(false);
 light->SetLightColor(end<0?C(.61,.79,1.):C(1.,.51,.21));
 light->SetAttenuationRadius(2100);
 light->SetIntensity(0);
 Floods.Add(light);
}
