Maw=Add.operator()<USceneComponent>(RootComponent);
Maw->SetVisibility(false,true);
auto* Flesh=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Gullet.Gullet"));
auto* Keratin=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Crown.Crown"));
auto* Armor=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Plates.Plates"));
auto* VoidMat=Paint(C(.008,.003,.002));
FRandomStream Jaws(238);
auto Skin=[&](UMaterialInterface* Material){
 auto* Mesh=Add.operator()<UProceduralMeshComponent>(Maw);
 TArray<FVector2D> Coords;
 if(Material==Bone){
  for(int j=0;j<P.Num();j++){
   int tooth=j/56;
   Coords.Add(FVector2D((j%8)/8.+(tooth%31)*1.13,.002+.996*((j/8)%7)/6.+tooth/31));
  }
 }else for(auto& Pt:P)Coords.Add(FVector2D(.5+atan2(Pt.Y,Pt.X)/UE_DOUBLE_TWO_PI, .09-Pt.Z/12800.));
 Membranes.Add(Mesh); RestPoints.Add(P); RestNormals.Add(N);
 Mesh->CreateMeshSection(0,P,I,N,Coords,TArray<FColor>(),{},false); Mesh->SetMaterial(0,Material);
 P.Reset();N.Reset();I.Reset();
};
P.Reset();N.Reset();I.Reset();
// Profile runs from the outer armour, over the lip and down into the throat.
constexpr int Seg=256;
auto Fold=[](double a){return .58*sin(5*a)+.28*cos(9*a)+.14*sin(23*a);};
auto Band=[&](double r,double z,double amp){
 int k=P.Num();
 for(int j=0;j<Seg;j++){
  double a=UE_DOUBLE_TWO_PI*j/Seg;
  double rr=r*(1+.042*Fold(a)+.012*sin(33*a+.0024*z)+.009*cos(53*a+.0017*z));
  P.Add(V(rr*cos(a),rr*sin(a),z+amp*Fold(a)+24*sin(19*a+.002*z)));
  N.Add(V::ZeroVector);
 }
 if(!k)return;
 for(int j=0;j<Seg;j++){
  int b=k+j,c=k+(j+1)%Seg;
  V n=V::CrossProduct(P[c]-P[b],P[b]-P[b-Seg]).GetSafeNormal();
  I.Append({b-Seg,b,c,c,c-Seg,b-Seg});
  for(int m:{b,c,b-Seg,c-Seg})N[m]+=n;
 }
 for(int j=k-Seg;j<k;j++)N[j].Normalize();
};
auto Finish=[&](UMaterialInterface* Mat){
 for(int j=N.Num()-Seg;j<N.Num();j++)N[j].Normalize();
 Skin(Mat);
};
for(int j=0;j<23;j++){
 double z=-10680+j*440;
 Band(3640,z,137); Band(3800,z+154,140); Band(3930,z+358,135); Band(3660,z+415,135);
}
Band(3800,-410,260);Band(3650,0,490);Band(3370,180,520);Band(3190,10,419);Finish(Keratin);
Band(3190,10,419);
for(int j=0;j<15;j++){
 double r=3150-130*j,z=-240-j*321;
 Band(r,z,265); Band(r-167,z-116,200);Band(r+9,z-215,180);
}
Finish(Flesh);
Band(1370,-4690,170);Band(850,-5350,75);Band(1,-6400,0);Finish(VoidMat);
// Curved tapered denticles. Rings are staggered and vary in length.
for(int row=0;row<12;row++){
 int count=86-row*4;
 for(int j=0;j<count;j++){
  double a=UE_DOUBLE_TWO_PI*(j+.5*(row%2)+Jaws.FRandRange(-.21,.21))/count;
  V out(cos(a),sin(a),0),side(-sin(a),cos(a),0);
  V base=out*((3180-row*130)*(1+.042*Fold(a)))+V(0,0,-280-row*321+220*Fold(a));
  double length=Jaws.FRandRange(306,819)*(1-row*.035),width=Jaws.FRandRange(24,58);
  for(int m=0;m<=6;m++){
   double f=m/6.;
   V center=base-out*(length*f)+V(0,0,length*(.63*f-.86*f*f))+side*(88*f*f);
   for(int k=0;k<8;k++){
    double b=UE_DOUBLE_TWO_PI*k/8;
    V tangent=(-out*length+V(0,0,length*(.63-1.72*f))+side*(176*f)).GetSafeNormal();
    V across=V::CrossProduct(side,tangent).GetSafeNormal();
    V radial=V::CrossProduct(tangent,across)*cos(b)+across*sin(b);
    double rib=1+.07*cos(3*b+f)+.04*sin(5*b+a*19);
    int h=P.Add(center+radial*(width*rib*(.003+pow(1.-f,1.18))));
    N.Add((radial+tangent*(1.18*width/length)).GetSafeNormal());
    if(m){int l=k==7?h-7:h+1;I.Append({h-8,l-8,l,h-8,l,h});}
   }
  }
 }
}
Skin(Bone);
// Overlapping ridged scutes along the crown.
for(int row=0;row<19;row++){
 int count=40+(row*7)%11;
 for(int j=0;j<count;j++){
  double a=UE_DOUBLE_TWO_PI*(j+.5*(row%2)+Jaws.FRandRange(-.12,.12))/count;
  V out(cos(a),sin(a),0),side(-sin(a),cos(a),0);
  V O=out*(3870*(1+.042*Fold(a)))+V(0,0,-894-row*440+135*Fold(a)+Jaws.FRandRange(-67,67));
  double ridge=Jaws.FRandRange(125,250),w=Jaws.FRandRange(244,347);
  V top=O+V(0,0,295),tip=O-V(0,0,Jaws.FRandRange(320,527))+out*ridge;
  V prev[9];
  for(int m=0;m<=6;m++){
   double f=m/6.;
   V last(0);
   for(int l=0;l<=8;l++){
    double u=(l-4)/4.;
    V v=FMath::Lerp(top,tip,f)+side*(u*w*(.37+.63*sin(f*PI)))+
       out*(sin(f*PI)*ridge*(.72-1.42*u*u+.13*cos(u*10))-.63*ridge*u*u*f);

    if(m&&l){Face(prev[l-1],v,prev[l]);Face(prev[l-1],last,v);}
    if(l)prev[l-1]=last;
    last=v;
    if(l==8)prev[l]=v;
   }
  }
 }
 if(row==6||row==13||row==18)Skin(Armor);
}
Ejecta=Add.operator()<UInstancedStaticMeshComponent>(RootComponent);
Ejecta->SetStaticMesh(Orb); Ejecta->SetMaterial(0,Brass);
Ejecta->SetCollisionEnabled(ECollisionEnabled::NoCollision);
for(int i=0;i<1024;i++)Ejecta->AddInstance(FTransform::Identity);
Ejecta->SetVisibility(false);
Maw->SetVisibility(false,true);
Quake=Add.operator()<UProceduralMeshComponent>(RootComponent);
Quake->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M39_Dune19.M39_Dune19")));
Ripple(-1,0);
// Bridge console and overhead warning panel.
for(int k=-2;k<=2;k++){
 Slab(Carbon,V(1875,757+k*107,1597),V(103,104,75),R(-17,0,0));
 Slab(Glazing,V(1821,757+k*107,1608),V(7,89,44),R(-17,0,0));
 for(int b=-3;b<=3;b++)Slab(b==2?Stripe:Foil,V(1814,757+k*107+b*12,1588),V(7,6,9));
 Slab(Alloy,V(1900,757+k*107,1751),V(130,100,21));
 Slab(Stripe,V(1831,757+k*107,1746),V(10,79,9));
}
for(int s:{-1,1}){
 Pipe(Carbon,V(1760,757+s*101,1560),V(1730,757+s*101,1623),12);
 Pipe(Stripe,V(1730,757+s*101,1623),V(1730,757+s*101,1637),15);
}
for(int s:{-1,1}){
 auto* DeckLight=Add.operator()<UPointLightComponent>(Rig);
 Lamps.Add(DeckLight);
 DeckLight->SetRelativeLocation(V(1690,757+s*128,1704));
 DeckLight->SetCastShadows(false);
 DeckLight->SetAttenuationRadius(364);
 DeckLight->SetIntensity(58);
 DeckLight->SetLightColor(s>0?C(1,.64,.32):C(.45,.81,1));
}
for(int j=-2;j<=2;j++){
 auto* Read=Add.operator()<UTextRenderComponent>(Rig);
 BridgeReadouts.Add(Read);
 Read->SetRelativeLocationAndRotation(V(1810,757+j*107,1616),R(0,180,0));
 Read->SetTextMaterial(LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/UnlitText.UnlitText")));
 Read->SetWorldSize(12); Read->SetHorizontalAlignment(EHTA_Center);
 Read->SetTextRenderColor(j==0?FColor(255,132,48):FColor(125,245,222));
 const TCHAR* Tags[]={TEXT("PWR  86"),TEXT("VENT  04"),TEXT("SEISMIC"),TEXT("BELT  1"),TEXT("TEMP  73")};
 Read->SetText(FText::FromString(Tags[j+2]));
}
// Bridge side braces, cabling and banks of guarded breaker switches.
for(int s:{-1,1}){
 Pipe(Alloy,V(1610,757+267*s,1563),V(1840,757+267*s,1743),11);
 for(int j=0;j<7;j++){
  Slab(Carbon,V(1750+j*14,757+219*s,1590),V(12,85,47));
  Slab(j==2?Stripe:Foil,V(1750+j*14,757+216*s,1618),V(7,46,16),R(23,0,0));
 }
}
