 // Fractured talus. Every facet is its own plane. Bury the base and let
 // fine sand cover the lowest layer of slabs at the sides of the trail.
 {
  TArray<V> verts,norm;TArray<FColor> tints;TArray<int32> ids;
  auto face=[&](V a,V b,V c,int gray){
   V normal=V::CrossProduct(b-a,c-a).GetSafeNormal();int k=verts.Num();
   verts.Append({a,b,c});norm.Append({normal,normal,normal});ids.Append({k,k+2,k+1});
   for(int m=0;m<3;m++)tints.Add(FColor(gray,gray*.92,gray*.83));
  };
  for(int m=0;m<2280;m++){
   double x=random.FRandRange(-2110,1220),sign=random.FRand()>.48?1.:-1.;
   double y=Gallery30::centre(x)+sign*Gallery30::halfWidth(x)*random.FRandRange(.52,1.04);
   if(FMath::Abs(y+306)<85|| (FMath::Abs(x)<285&&FMath::Abs(y)<190))continue;
   double d=1.5+FMath::Pow(random.FRand(),4)*42.;
   V p(x,y,Gallery30::soil(x,y)-.12*d);
   double angle=random.FRandRange(0,6.28),h=d*random.FRandRange(.39,1.1);
   V top=p+V(.13*d,-.10*d,h);
   V a[7],b[7];
   for(int j=0;j<7;j++){
    double u=angle+UE_DOUBLE_TWO_PI*(j+.21*random.FRand())/7.;
    V v(d*cos(u),d*.69*sin(u),0);
    a[j]=p+v*random.FRandRange(.78,1.21)-V(0,0,.4*d);
    b[j]=p+v*random.FRandRange(.54,.91)+V(0,0,h*random.FRandRange(.41,.95));
   }
   int gray=random.RandRange(120,252);
   for(int j=0;j<7;j++){
    int k=(j+1)%7;
    face(a[j],a[k],b[j],gray);face(b[j],a[k],b[k],gray);face(b[j],b[k],top,gray);
   }
  }
  mesh(stone)->CreateMeshSection(0,verts,ids,norm,{},tints,{},false);
 }
 // Access aisle. Broken paving, drain slots, cable tray and the conduit
 // for the actuator. Use the same axis as collision in Gallery30::constrain.
 for(int i=0;i<38;i++){
  double x=-2025+i*86.;
  for(int j=0;j<3;j++)
   block(stone,V(x,-371+j*64,-6.8),V(84.5,62.9,13.4),R(.46*random.FRand(),.42*random.FRand(),.9*random.FRand()));
  block(iron,V(x,-203,-4),V(85,31,7));
  for(int j=0;j<6;j++)block(metal,V(x-34+j*14,-203,.15),V(6,30,1.5));
 }
 for(int j=0;j<3;j++){
  double y=206+j*37,z=225+j*46;
  for(int i=0;i<13;i++){
   double x=-1980+256*i;
   V a(x,y,z),b(x+256,y,z);
   rod(j?metal:iron,a,b,16+j*6);rod(iron,a,a+V(8,0,0),24+j*6);
   rod(steel,a+V(2,0,0),a+V(5,0,0),25+j*6);
  }
 }
 for(double x:{-1440.,-897.,-146.,470.,990.}){
  V at(x,-456,0);
  block(iron,at+V(0,0,173),V(16,16,361));block(metal,at+V(0,0,12),V(34,34,41));
  block(steel,at+V(0,80,338),V(11,170,11));
  rod(metal,at+V(0,0,249),at+V(0,97,338),7);
  for(int j=0;j<4;j++)block(steel,at+V(0,0,j*67+27),V(20,19,6));
 }
 for(int j=0;j<3;j++)for(int i=0;i<9;i++){
  double x=-1430+179*i,t=x+179,y=-451+j*9;
  rod(j==2?metal:iron,V(x,y,315-7*j),V(t,y,315-7*j),6);
 }
 // Two elevated distillate tanks with copper banding, gauge columns,
 // service ladders and an elevated feed pipe.
 for(int k=0;k<2;k++){
  V base=k?V(762,197,72):V(-456,99,110);
  double rad=k?98:114,ht=k?339:395;
  rod(iron,base-V(0,0,139),base,2*rad+33);
  rod(metal,base,base+V(0,0,ht),2*rad);
  part(WaterHall,sphere,metal,base+V(0,0,ht),V(2*rad,2*rad,rad));
  for(int j=0;j<=5;j++){
   V p=base+V(0,0,ht*j/5.);
   rod(steel,p-V(0,0,5),p+V(0,0,5),2*rad+8);
   rod(iron,p-V(0,0,2),p+V(0,0,2),2*rad+10);
   for(int i=0;i<12;i++){
    double a=i*UE_DOUBLE_TWO_PI/12;
    V v(cos(a),sin(a),0),q=p+v*(rad+5);
    rod(metal,q,q+v*4.,6.5);
   }
  }
  for(int side:{-1,1}){
   V foot=base+V(27*side,-rad-22,-base.Z);
   rod(steel,foot,foot+V(0,0,ht+base.Z+10),5.4);
  }
  for(int j=0;j<int((ht+base.Z)/31);j++){
   V p=base+V(0,-rad-22,-base.Z+j*31+20);
   rod(iron,p-V(29,0,0),p+V(29,0,0),4.8);
  }
  V cap=base+V(0,0,ht+rad*.48);
  rod(iron,cap-V(0,0,8),cap+V(0,0,14),84);
  rod(metal,cap+V(0,0,14),cap+V(0,0,90),32);
  rod(steel,cap+V(0,0,90),cap+V(0,332,90),32);
 }
 rod(metal,V(-454,42,256),V(-142,42,256),25);
 rod(metal,V(-142,42,256),V(-142,42,228),25);
 part(WaterHall,sphere,metal,V(-142,42,256),V(26,26,26));
 for(double x:{-327.,-310.,-236.,-153.}){
  rod(iron,V(x-4,42,256),V(x+4,42,256),38.);
  for(int j=0;j<8;j++){
   double a=UE_DOUBLE_TWO_PI*j/8.;
   V bolt(x,42+16*cos(a),256+16*sin(a));
   rod(steel,bolt-V(5,0,0),bolt+V(5,0,0),3.);
  }
 }
 for(int j=0;j<5;j++)rod(j%2?steel:iron,V(-142,42,228+j*3),V(-142,42,230+j*3),j==0?22:29);
 rod(iron,V(-142,42,227.7),V(-142,42,228.1),16.);
 rod(paint,V(-276,43,256),V(-276,-33,256),46);
 rod(iron,V(-276,-32,256),V(-276,-105,256),12);
 SluiceWheel=add.operator()<USceneComponent>(WaterHall);
 SluiceWheel->SetRelativeLocation(V(-276,-106,256));
 for(int j=0;j<36;j++){
  double a=UE_DOUBLE_TWO_PI*j/36.,b=a+UE_DOUBLE_TWO_PI/36.;
  V v(36*cos(a),0,36*sin(a));
  rod(paint,v,V(36*cos(b),0,36*sin(b)),5.,SluiceWheel);
  if(j%6==0)rod(metal,V(0),v,3.8,SluiceWheel);
 }
 rod(iron,V(36,0,0),V(36,-12,0),6,SluiceWheel);
 // Inner receiver matches the simulation's 4.8 x 2.7 m boundary.
 block(iron,V(0,0,-12),V(514,302,24));
 for(int side:{-1,1}){
  block(stone,V(0,144*side,42),V(516,18,104));
  block(stone,V(249*side,0,42),V(18,270,104));
  for(int j=0;j<3;j++){
   block(j?iron:metal,V(0,153*side,16+j*35),V(521,4,8));
   block(j?iron:metal,V(258*side,0,16+j*35),V(4,308,8));
  }
  block(metal,V(0,144*side,96),V(522,22,4));
  block(metal,V(249*side,0,96),V(22,270,4));
  for(int i=-4;i<=4;i++){
   block(iron,V(60*i,157*side,49),V(7,5,97));
   for(int j=0;j<3;j++)rod(steel,V(60*i,157*side,16+j*35),V(60*i,161*side,16+j*35),5);
  }
 }
 for(int i=0;i<14;i++){
  block(steel,V(208,133,19+i*5),V(i%2?13:24,2.4,1.6));
 }
 #include "Luminaires30.inl"
