// Centimetres, seconds. A translating vortex with radial inflow, updraft
// and a bent centreline. The core rotates nearly rigidly. Circulation
// falls off outside the core and vanishes at the edge of the influence zone.
FVector ABasinPilot::ColumnAxis(double z)const{
 double h=FMath::Max(0.,z);
 return DustBase+V(.126*h+.039*h*sin(h*.00081-WhirlClock*.76),
                   .037*h*sin(h*.00116-WhirlClock*.91),h);
}
FVector ABasinPilot::WhirlAt(V p)const{
 if(WhirlStrength<=0)return V(0);
 double z=FMath::Max(0.,p.Z-DustBase.Z);
 V d=p-ColumnAxis(z);d.Z=0;
 double r=d.Size(),core=710+.084*z;
 double w=WhirlStrength*(1-FMath::SmoothStep(4900.,11600.,z))*(1-FMath::SmoothStep(4900.,12200.,r));
 double q=r/core;
 V radial=d/FMath::Max(1.,r);
 return w*(V(-radial.Y,radial.X,0)*(3680*q/(1+q*q))-radial*(492*q/(1+q*q))+
            V(0,0,1190*exp(-q*q*.32)));
}
void ABasinPilot::Twister(double dt){
 if(WhirlOn)WhirlClock+=dt;
 if(WhirlClock>=40)WhirlOn=false;
 WhirlStrength=FMath::FInterpConstantTo(WhirlStrength,WhirlOn?1.:0.,dt,.54);
 if(WhirlStrength<=0){DriftSound=0;return;}
 double t=WhirlClock;
 DustBase=WhirlSource+V(388*t+165*sin(.74*t),-147*t+229*cos(.49*t),0);
 DustBase.Z=FloorAt(DustBase);
}
void ABasinPilot::DustColumn(){
 V eye=Eye->GetComponentLocation();
 double range=V::Distance(eye,DustBase);
 DriftSound=WhirlStrength*(1-FMath::SmoothStep(800.,18000.,range));
 if(WhirlStrength==0||range>126000){
  if(ColumnMesh->GetNumSections())ColumnMesh->ClearAllMeshSections();
  return;
 }
 TArray<V> verts,norm;TArray<int32> tri;TArray<FColor> shades;TArray<FVector2D> uv;
 auto mote=[&](V at,V span,double halfWidth,double opacity,FColor tint){
  V side=V::CrossProduct(span,eye-at).GetSafeNormal()*halfWidth;
  if(side.IsNearlyZero()||opacity<1)return;
  int p=verts.Num();
  verts.Append({at-span-side,at+span-side,at+span+side,at-span+side});
  tri.Append({p,p+1,p+2,p,p+2,p+3});
  uv.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(1,1),FVector2D(0,1)});
  tint.A=uint8(FMath::Min(213.,opacity));
  for(int j=0;j<4;j++){norm.Add(V::UpVector);shades.Add(tint);}
 };
 double t=WhirlClock;
 FRandomStream rng(2408);
 for(int n=0;n<2280;n++){
  bool skirt=n<620;
  double lifetime=skirt?rng.FRandRange(1.7,4.2):rng.FRandRange(9.8,15.2);
  double phase=FMath::Frac(t/lifetime+rng.FRand());
  double age=phase*lifetime;
  double life=FMath::SmoothStep(0.,.09,phase)*(1.-FMath::SmoothStep(.61,1.,phase));
  double launch=FMath::SmoothStep(-.2,.6,t-age);
  double z=skirt?42+phase*485:phase*rng.FRandRange(8040.,13000.);
  double core=710.+.084*z;
  double q=skirt?rng.FRandRange(1.4,4.6)*(1.-phase*.52):rng.FRandRange(.43,1.34);
  double angle=rng.FRandRange(-PI,PI)+3680.*age/(1.+q*q)*log(core/710.)/(core-710.+.00001);
  double curl=angle-.00136*z-1.28*t+.38*sin(.0022*z-1.14*t);
  double filament=pow(.5+.5*cos(curl*3.),2.);
  double pulse=.65+.23*sin(.00142*z-t*1.71+angle)+.16*cos(4.*angle-.00041*z);
  V dir(cos(angle),sin(angle),0);
  V p=ColumnAxis(z)+dir*(q*core*pulse);
  double w=WhirlStrength*life*launch*(1-FMath::SmoothStep(89000.,125000.,range));
  double radius=skirt?rng.FRandRange(169,461):rng.FRandRange(114,447)*(.85+phase);
  if(z<2350)p.Z=FMath::Max(p.Z,FloorAt(p)+radius*.16);
  V vel=WhirlAt(p);
  V streak=skirt?V(-dir.Y,dir.X,.15):(.76*vel.GetSafeNormal()+V(.11,0,.48));
  double sun=.62+.29*FMath::Clamp(.74*dir.Y-.68*dir.X,-1.,1.)+.09*pulse;
  mote(p,streak*radius*1.43,radius*.73,w*(skirt?18.:10.+43.*filament),FColor(94*sun,59*sun,32*sun));
  if(!skirt&&n%4==0){
   V band=V(-dir.Y,dir.X,.59)*radius;
   mote(p,band,radius*.29,w*28*filament,FColor(76*sun,51*sun,29*sun));
  }
 }
 // Near-ground spray is swept round the foot much faster than the lofted haze.
 for(int i=0;i<1650;i++){
  double r=rng.FRandRange(409,1790),age=FMath::Frac(rng.FRand()+t*.77);
  double a=rng.FRandRange(-PI,PI)+t*5.18/(1.+r*r/504100.);
  V p=DustBase+V(cos(a),sin(a),0)*r;
  p.Z=FloorAt(p)+13+age*(85+186*sin(a+1.6*t)*sin(a+1.6*t));
  V arc=V(-sin(a),cos(a),.12+age*.33);
  double alpha=WhirlStrength*sin(age*PI)*(1-FMath::SmoothStep(920.,1790.,r));
  mote(p,arc*197,41,38*alpha,FColor(86,55,33));
 }
 // Soft projected extinction. Trace the centre of each layer along the
 // light direction until it meets the sand. Fade as the column disperses.
 if(WestLight)for(int j=0;j<21;j++){
  V p=ColumnAxis(156+184*j);
  V ray=R(-20,49,0).Vector();
  double h=0;
  for(int m=0;m<7;m++){
   V q=p+ray*h;
   h=FMath::Max(0.,h+(q.Z-FloorAt(q))/(-ray.Z));
  }
  V hit=p+ray*h;
  V right(-ray.Y,ray.X,0),along(ray.X,ray.Y,0);
  uint8 opacity=uint8(WhirlStrength*32*exp(-j*.11));
  for(int u=0;u<=12;u++)for(int v=0;v<=8;v++){
   V q=hit+along*((u/6.-1)*(2250+27*j))+right*((v/4.-1)*(1260+j*43));
   q.Z=FloorAt(q)+25;
   int k=verts.Add(q);
   norm.Add(V::UpVector);shades.Add(FColor(16,10,7,opacity));
   uv.Add(FVector2D(u/12.,v/8.));
   if(u&&v)tri.Append({k-10,k-9,k,k-10,k,k-1});
  }
 }
 if(verts.IsEmpty())ColumnMesh->ClearAllMeshSections();
 else ColumnMesh->CreateMeshSection(0,verts,tri,norm,uv,shades,{},false);
}
void ABasinPilot::WatchSirocco(double t){
 auto shot=[&](V at,V target,double fov){
  at.Z=FMath::Max(at.Z,FloorAt(at)+125.);
  Eye->SetFieldOfView(fov);
  Eye->SetWorldLocationAndRotation(at,(target-at).Rotation());
 };
 auto surface=[&](double x,double y,double z){
  V p(x,y,0);p.Z=FloorAt(p)+z;return p;
 };
 if(t<4.2){
  double u=FMath::Clamp(t/4.2,0.,1.);
  shot(surface(48800-550*u,-34530+991*u,724+1550*u*u),Craft+V(0,-24,95),65);
 }else if(t<8.9){
  double u=(t-4.2)/4.7;
  shot(Craft+V(3810,1540-2940*u,1599-940*u),Craft+V(-1290,-150,131),68);
 }else if(t<13.2){
  double u=(t-8.9)/4.3;
  shot(Craft+V(1622-2490*u,-2340,1117-1544*u),Craft+V(75,210,61),64);
 }else if(t<16.8){
  // Physical cockpit, no separate camera animation.
 }else if(t<20.9){
  double u=(t-16.8)/4.1;
  V p=surface(-12600+3180*u,-39600,2890+972*u);
  shot(p,FMath::Lerp(Craft,ColumnAxis(3010),.57),64);
 }else if(t<24.5){
  double u=(t-20.9)/3.6;
  shot(surface(DustBase.X-6580+5740*u,DustBase.Y-6900,876+1330*u),ColumnAxis(2540+1150*u),74);
 }else if(t<28.9){
  double u=(t-24.5)/4.4;
  shot(Craft+V(-3960+511*u,-1290+611*u,742+201*u),Craft+V(181,182,155),66);
 }else if(t<33.7){
  double u=(t-28.9)/4.8;
  shot(Craft+V(2850+880*u,-1610,2490-1281*u),Craft+V(-919,128,203),71);
 }else if(t<37.8){
  double u=(t-33.7)/4.1;
  shot(V(-71400,-35200+1680*u,6590-2600*u),Craft+V(496,0,323),59);
 }else{
  double u=(t-37.8)/4.2;
  shot(surface(-69400-2160*u,-31800+3320*u,377+1390*u*u+1350*pow(1-u,5)),Craft+V(107,-90,164+680*u),70);
 }
}
