// Kestrel heavy lift frame. Dimensions in cm. All four winches share the same
// orientation as the lifting sockets welded to the track frames below.
Carrier=Add.operator()<USceneComponent>(RootComponent);
auto Beam=[&](V a,V b,double w,double h,UMaterialInterface* mat){
 Part(Carrier,Box,mat,(a+b)*.5,V(V::Distance(a,b),w,h),(b-a).Rotation());
};
Loft(Carrier,Carbon,{{-3910,0,45,38,53},{-3490,0,10,315,356},{-2140,0,50,466,405},{1370,0,32,517,434},{2500,0,78,420,386},{3460,0,4,392,315},{3940,0,-103,126,102}},20);
Loft(Carrier,Hull,{{-3590,0,153,95,101},{-2930,0,224,367,342},{1450,0,237,480,335},{2640,0,140,383,287},{3010,0,140,125,94}},16);
Loft(Carrier,Glazing,{{2380,0,133,358,201},{2890,0,150,443,297},{3220,0,107,427,298},{3740,0,-12,278,219},{3980,0,-94,106,108}},12);
Loft(Carrier,Brass,{{2390,0,-179,366,147},{3210,0,-178,430,168},{3850,0,-184,273,104},{4100,0,-162,54,22}},12);
for(int s:{-1,1}){
 Rod(Carrier,Carbon,V(2880,200*s,439),V(3230,205*s,392),32);
 Rod(Carrier,Carbon,V(3230,205*s,392),V(3880,120*s,20),26);
 Rod(Carrier,Alloy,V(3880,120*s,20),V(3950,105*s,-130),21);
 Rod(Carrier,Carbon,V(3200,s*440,101),V(3810,s*257,-69),26);
 Rod(Carrier,Carbon,V(3200,s*440,101),V(3220,s*281,345),26);
 Part(Carrier,Box,Brass,V(-3170,410*s,423),V(1021,104,660),R(19,0,0));
 Part(Carrier,Box,Carbon,V(-3540,410*s,630),V(288,119,711),R(-27,0,0));
 for(int j=-3;j<=3;j++){
  const double x=565*j;
  Part(Carrier,Box,j==-2?Stripe:Alloy,V(x,s*493,38),V(544,114,437));
  Part(Carrier,Box,Carbon,V(x,s*552,42),V(478,20,325));
  for(int q=-3;q<=3;q++)Part(Carrier,Box,Brass,V(x,s*567,42+q*43),V(442,31,16),R(0,0,24*s));
 }
 for(int z:{-145,142})Rod(Carrier,Alloy,V(-2630,601*s,z),V(2380,601*s,z),56);
}
for(int j=-5;j<=4;j++){
 Part(Carrier,Box,Hull,V(412*j,0,536),V(383,532,83));
 for(int k=-2;k<=2;k++)Part(Carrier,Box,Carbon,V(412*j+58*k,0,581),V(27,398,21));
}
// Rounded intake lip and flared exhaust surrounding each variable-pitch fan.
auto Duct=[&](V center,UMaterialInterface* material,TArray<FVector2D> profile){
 auto* shell=Add.operator()<UProceduralMeshComponent>(Carrier);
 TArray<V> verts,norm;TArray<FVector2D> uv;TArray<int32> tri;
 constexpr int seg=96;
 for(int k=0;k<profile.Num();k++){
  auto t=(profile[FMath::Min(k+1,profile.Num()-1)]-profile[FMath::Max(0,k-1)]).GetSafeNormal();
  for(int j=0;j<=seg;j++){
   double a=UE_DOUBLE_TWO_PI*j/seg;
   V dir(cos(a),sin(a),0);
   int i=verts.Add(center+dir*profile[k].X+V(0,0,profile[k].Y));
   norm.Add(dir*t.Y-V(0,0,t.X));
   uv.Add(FVector2D(10.*j/seg,k*.25));
   if(j&&k)tri.Append({i-seg-2,i-1,i,i-seg-2,i,i-seg-1});
  }
 }
 shell->CreateMeshSection(0,verts,tri,norm,uv,TArray<FColor>(),{},false);
 shell->SetMaterial(0,material);
};
for(int end:{-1,1})for(int s:{-1,1}){
 V hub(2320*end,3220*s,80);
 V foot(1410*end,1430*s,0);
 Beam(V(end*1230,s*357,-42),V(end*2120,s*2200,53),471,218,Brass);
 Beam(V(end*2370,s*414,100),V(end*2520,s*2230,174),292,207,Alloy);
 Rod(Carrier,Carbon,V(430*end,442*s,372),V(1980*end,2200*s,344),143);
 Rod(Carrier,Alloy,V(450*end,452*s,409),V(1975*end,2210*s,388),49);
 Duct(hub,Hull,{{1030,-296},{1110,-256},{1150,-180},{1150,159},{1128,239},{1070,282},{1012,277},{968,236},{940,161}});
 Duct(hub,Carbon,{{940,161},{927,104},{930,-124},{967,-266},{1030,-296}});
 Duct(hub,Brass,{{1152,-139},{1164,-125},{1164,24},{1152,38}});
 for(int j=0;j<20;j++){
  R a(0,18*j,0);
  Part(Carrier,Box,j%5?Alloy:Stripe,hub+a.Vector()*1156,V(43,j%5?52:184,431),a);
  if(j%5==0)Rod(Carrier,Carbon,hub+V(0,0,-142),hub+a.Vector()*955+V(0,0,-181),76);
 }
 auto* rotor=Add.operator()<USceneComponent>(Carrier);
 rotor->SetRelativeLocation(hub); LiftFans.Add(rotor);
 for(int j=0;j<11;j++){
  R a(0,j*360./11,0);
  Part(rotor,Box,Carbon,a.RotateVector(V(529,-49,0)),V(710,143,26),R(0,a.Yaw-9,24));
  Part(rotor,Box,Stripe,a.RotateVector(V(863,-102,0)),V(74,146,28),R(0,a.Yaw-9,24));
 }
 Rod(Carrier,Alloy,hub-V(0,0,286),hub+V(0,0,168),411);
 Part(Carrier,Orb,Brass,hub+V(0,0,173),V(408,408,229));
 // Twin falls, guided capture bell and hinged jaws.
 Part(Carrier,Box,Carbon,foot+V(0,0,-197),V(491,423,324));
 Rod(Carrier,Brass,foot+V(-185,0,-321),foot+V(185,0,-321),276);
 for(int k:{-1,1}){
  Rod(Carrier,Alloy,foot+V(145*k,0,-321),foot+V(180*k,0,-321),332);
  for(int n=0;n<6;n++)Lines.Add(Part(Carrier,Tire,Carbon,V(0),V(1)));
 }
 auto* beacon=Add.operator()<UPointLightComponent>(Carrier);
 beacon->SetRelativeLocation(foot-V(0,0,594));
 beacon->SetLightColor(C(.68,.85,1.));
 beacon->SetCastShadows(false);
 beacon->SetAttenuationRadius(3410);
 beacon->SetIntensity(0);
 SearchLights.Add(beacon);
 auto* hook=Add.operator()<USceneComponent>(Carrier);
 Bells.Add(hook);
 Part(hook,Box,Brass,V(0,0,78),V(327,251,133));
 Part(hook,Box,Carbon,V(0,0,151),V(337,263,38));
 for(int k:{-1,1}){
  Part(hook,Box,Alloy,V(96*k,0,181),V(66,106,48));
  Rod(hook,Carbon,V(134*k,-146,43),V(134*k,146,43),64);
  auto* jaw=Add.operator()<USceneComponent>(hook); Claws.Add(jaw);
  jaw->SetRelativeLocation(V(134*k,0,43));
  Part(jaw,Box,Brass,V(0,0,-95),V(45,180,210));
  Part(jaw,Box,Alloy,V(-39*k,0,-191),V(110,180,44));
  for(int j=-1;j<=1;j++)Part(jaw,Box,Carbon,V(0,-95,41*j-91),V(46,15,16),R(13,0,0));
 }
 V socket=foot+V(0,0,1280);
 Part(Rig,Box,Alloy,socket-V(0,0,226),V(109,166,375));
 Part(Rig,Box,Stripe,socket-V(0,0,57),V(209,195,114));
 Rod(Rig,Carbon,socket-V(0,0,192),socket+V(-249*end,-310*s,-381),73);
}
Carrier->SetVisibility(false,true);
