// Centimetres, seconds, radians. Integrate heave, pitch and roll around the
// centre of mass. Reaction forces are per unit mass and compressive only.
void ABasinPilot::Settle(double D,V Q){
 if(Attack<9){
  Drop=FallRate=PitchRad=RollRad=PitchRate=RollRate=0;
  Bearing=10;
  Rig->SetWorldLocationAndRotation(Q,R::ZeroRotator);
  return;
 }
 if(Attack>22)return;
 const int steps=FMath::Max(1,FMath::CeilToInt(D*120.));
 const double dt=D/steps;
 const V mass(178,0,752);
 for(int m=0;m<steps;m++){
  const R attitude(FMath::RadiansToDegrees(PitchRad),0,FMath::RadiansToDegrees(RollRad));
  double force=-981,mp=0,mr=0;
  Bearing=0;
  for(int side:{-1,1})for(int axle=-2;axle<=2;axle++){
   V arm=attitude.RotateVector(V(812*axle,side*1320,-43)-mass);
   V pad=Q+mass+arm+V(0,0,Drop);
   double surface=FloorAt(pad);
   double compression=surface-pad.Z+19;
   if(compression<=0)continue;
   double v=FallRate+arm.X*PitchRate-arm.Y*RollRate;
   double Fz=FMath::Clamp((51*compression-8.6*v)*.1,0.,504.);
   if(Fz>1)Bearing++;
   force+=Fz; mp+=arm.X*Fz; mr-=arm.Y*Fz;
  }
  FallRate+=dt*force;
  PitchRate+=dt*(mp/2260000.-.84*PitchRate);
  RollRate+=dt*(mr/1790000.-.84*RollRate);
  Drop+=dt*FallRate; PitchRad+=dt*PitchRate; RollRad+=dt*RollRate;
 }
 R tilt(FMath::RadiansToDegrees(PitchRad),0,FMath::RadiansToDegrees(RollRad));
 Rig->SetWorldLocationAndRotation(Q+mass+V(0,0,Drop)-tilt.RotateVector(mass),tilt);
}

// Deform a shared centreline so that roots of the teeth and scutes stay on
// their supporting tissues. Evaluate at 1 m stations, then interpolate.
void ABasinPilot::BendHead(){
 struct RingPose {V Center,Axis;double Radius;};
 RingPose chain[124];
 for(int i=0;i<124;i++){
  double z=1100-100*i;
  double depth=FMath::Clamp((1100-z)/11800.,0.,1.);
  double t=Attack-1.42*depth;
  double crest=FMath::SmoothStep(13.,20.,t)*(1-FMath::SmoothStep(24.,30.,t));
  double x=(1-depth)*crest*(2250*sin(.58*t)+950);
  double y=(1-depth)*crest*(1950*cos(.71*t)-680);
  double close=FMath::SmoothStep(18.5,23.,t)*(1-FMath::SmoothStep(26.,30.,t));
  double radius=1-.18*close*FMath::SmoothStep(-7700.,-410.,z)-.28*close*FMath::SmoothStep(-1640.,190.,z)+.033*sin(3.2*t+.0021*z);
  chain[i]={V(x,y,z),V(0,0,1),radius};
 }
 for(int i=0;i<124;i++){
  auto& C0=chain[i];
  C0.Axis=(chain[FMath::Max(0,i-1)].Center-chain[FMath::Min(123,i+1)].Center).GetSafeNormal();
 }
 for(int part=0;part<Membranes.Num();part++){
  const auto& base=RestPoints[part];
  const auto& norms=RestNormals[part];
  TArray<V> verts,normal;
  // Contacts still run on each physical substep. Intermediate surfaces
  // invisible to the renderer need only the two contact membranes.
  if(!Present38&&part!=1&&part!=3)continue;
  verts.SetNumUninitialized(base.Num());normal.SetNumUninitialized(base.Num());
  constexpr int chunk38=4096;
  ParallelFor((base.Num()+chunk38-1)/chunk38,[&](int32 chunk){
   for(int j=chunk*chunk38;j<FMath::Min((chunk+1)*chunk38,base.Num());j++){
   const V& p=base[j];
   double u=FMath::Clamp((1100-p.Z)*.01,0.,122.999);
   int k=int(u);
   auto& a=chain[k];auto& b=chain[k+1];
   V mid=FMath::Lerp(a.Center,b.Center,u-k);
   V axis=FMath::Lerp(a.Axis,b.Axis,u-k);
   double radius=FMath::Lerp(a.Radius,b.Radius,u-k);
   // The inner folds contract further than the outer armour.
   if(part>=1&&part<=3)radius*=1-.39*FMath::SmoothStep(19.,23.,Attack)*FMath::SmoothStep(0.,2600.,-p.Z);
   verts[j]=mid+V(p.X,p.Y,-axis.X*p.X-axis.Y*p.Y)*radius;
   const V& n=norms[j];
   normal[j]=V(n.X+axis.X*n.Z,n.Y+axis.Y*n.Z,n.Z-axis.X*n.X-axis.Y*n.Y).GetSafeNormal();
   }
  });
  if(part==1)SampleMouth(verts,false);
  if(part==3){ToothContact(verts,ContactStep);SampleMouth(verts,true);}
  if(Present38)Membranes[part]->UpdateMeshSection(0,verts,normal,{},TArray<FColor>(),{});
 }
}

// Clumps are launched at the contact ring and fall with gravity. A local
// deterministic stream keeps trajectories stable at different frame rates.
void ABasinPilot::Spray(){
 bool visible=Attack>10&&Attack<32;
 Ejecta->SetVisibility(visible);
 if(!visible)return;
 TArray<FTransform> jets; jets.Reserve(1024);
 FRandomStream scatter(19107);
 for(int i=0;i<1024;i++){
  double a=scatter.FRandRange(-PI,PI),lag=scatter.FRandRange(0,3.8);
  double age=FMath::Fmod(Attack-10+lag,3.8);
  double birth=Attack-age;
  V d(cos(a),sin(a),0);
  double speed=scatter.FRandRange(410,1290),vz=scatter.FRandRange(780,2280);
  double scale=scatter.FRandRange(.04,.33);
  V start=V(Impact,0,0)+d*scatter.FRandRange(3870,4460);
  start.Z=Sand(start.X,start.Y)+ShiftBed(start.X,start.Y,birth,Impact);
  bool burst=birth>14&&birth<21;
  double v=burst?speed:-speed*.86;
  if(!burst)vz*=.37;
  V p=start+d*(age*v)+V(age*age*42,0,age*(vz-490.5*age));
  if(birth<10||birth>28||p.Z<FloorAt(p)-40||(!burst&&age>1.85))scale=0;
  jets.Add(FTransform(R(age*192,a*57,0),p,V(scale*1.6,scale,scale*.78)));
 }
 Ejecta->BatchUpdateInstancesTransforms(0,jets,true,true,true);
}
