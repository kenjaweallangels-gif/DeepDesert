namespace Gallery {
 constexpr int Samples=432;
 constexpr double Pitch=5;
 R SunAngle(){return R(-74,38,0);}
 V project(V p){
  const V ray=SunAngle().Vector();
  return V((p.X-p.Z*ray.X/ray.Z)/Pitch+Samples*.5,
           (p.Y-Hollow::Cy-p.Z*ray.Y/ray.Z)/Pitch+Samples*.5,p.Z);
 }
}
// Rasterise the actual crown and jagged bevels along the sun direction.
// The last surface on a ray towards the sky hides all dust below it.
void ABasinPilot::ProjectRoof(const TArray<V>& points,const TArray<int32>& indices){
 constexpr int S=Gallery::Samples;
 RoofDepth.Init(-1000.f,S*S);
 TArray<V> uv;
 uv.Reserve(points.Num());
 for(V p:points)uv.Add(Gallery::project(p));
 for(int i=0;i<indices.Num();i+=3){
  V a=uv[indices[i]],b=uv[indices[i+1]],c=uv[indices[i+2]];
  if(FMath::Max3(a.Z,b.Z,c.Z)<100)continue;
  int u=FMath::Max(0,FMath::CeilToInt(FMath::Min3(a.X,b.X,c.X)));
  int v=FMath::Max(0,FMath::CeilToInt(FMath::Min3(a.Y,b.Y,c.Y)));
  int x1=FMath::Min(S-1,FMath::FloorToInt(FMath::Max3(a.X,b.X,c.X)));
  int y1=FMath::Min(S-1,FMath::FloorToInt(FMath::Max3(a.Y,b.Y,c.Y)));
  b-=a;c-=a;
  double det=b.X*c.Y-c.X*b.Y;
  if(FMath::Abs(det)<1.e-9)continue;
  for(int x=u;x<=x1;x++)for(int y=v;y<=y1;y++){
   double l=((x-a.X)*c.Y-(y-a.Y)*c.X)/det,m=(b.X*(y-a.Y)-b.Y*(x-a.X))/det;
   if(l<0||m<0||l+m>1)continue;
   float& z=RoofDepth[y*S+x];
   z=FMath::Max(z,float(a.Z+b.Z*l+c.Z*m));
  }
 }
}
FVector ABasinPilot::Suction(V p)const{
 // Hemispherical sink with finite face velocity, in cm/s.
 V d=Inlet-p;
 if(d.Y<0||FlowRate<=0)return V(0);
 double q=FlowRate*1.e6/(UE_DOUBLE_TWO_PI*(d.SizeSquared()+.5*139.*139.));
 d.Y+=63;
 return d.GetSafeNormal()*q;
}
void ABasinPilot::CycleFan(double dt){
 // Damper opens before spin-up. A loaded filter raises pressure loss.
 GateAngle=FMath::FInterpConstantTo(GateAngle,Extract?84.:0.,dt,Extract?47.:33.);
 double target=Extract&&GateAngle>19?246.:0.;
 FanRPM+=(target-FanRPM)*(1-exp(-dt*(target>0?1.14:.86)));
 if(FanRPM<.03)FanRPM=0;
 BladeTurn=FMath::Fmod(BladeTurn+dt*6*FanRPM,360.);
 double fill=FMath::Clamp(Filtered/32.,0.,1.);
 FlowRate=103.*FanRPM/246.*sin(FMath::DegreesToRadians(GateAngle))/sqrt(1.+.68*fill);
 Exhauster->SetRelativeRotation(R(BladeTurn,0,0));
 for(auto& slat:Damper)slat->SetRelativeRotation(R(0,0,GateAngle));
 FilterHand->SetRelativeRotation(R(198-216*FlowRate/103.,0,0));
 FilterLevel->SetRelativeLocation(V(-217,-54,-90+36*fill));
 FilterLevel->SetRelativeScale3D(V(.11,.04,.01+.72*fill));
 for(int j=0;j<ServiceLights.Num();j++)
  ServiceLights[j]->SetIntensity(Extract?(j==0?970:5400):320);
 if(int(Time*10)!=int((Time-dt)*10)||Frame==-45){
  FilterMeters[0]->SetText(FText::FromString(FString::Printf(TEXT("%03d RPM"),FMath::RoundToInt(FanRPM))));
  FilterMeters[1]->SetText(FText::FromString(FString::Printf(TEXT("%05.2f L"),Filtered)));
 }
}
void ABasinPilot::ShaftDust(double dt){
 V eye=Eye->GetComponentLocation();
 FanGain=FMath::Min(1.,467./FMath::Max(1.,V::Distance(eye,Inlet)))*(FanRPM/246.);
 SunMotes=0;
 if(!Hollow::inside(eye)||!Sun->GetComponentRotation().Equals(Gallery::SunAngle(),.1)){
  if(LightDust->GetNumSections())LightDust->ClearAllMeshSections();
  return;
 }
 TArray<V> verts,norm;TArray<FVector2D> uv;TArray<int32> tri;TArray<FColor> shades;
 V right=Eye->GetRightVector(),up=Eye->GetUpVector();
 FRandomStream random(2707);
 double t=Time+30;
 for(int k=0;k<6700;k++){
  bool veil=k<1950;
  double period=random.FRandRange(13.,33.);
  double age=FMath::Frac(random.FRand()+t/period);
  double phase=random.FRandRange(0,6.28);
  V a(random.FRandRange(-561,493),Hollow::Cy+random.FRandRange(-517,564),1100-1120*age);
  a+=V(32*sin(phase+t*.43)-110*age,58*cos(t*.54+phase),22*sin(t*.71+phase*2));
  a+=Suction(a)*.098;
  V p=Gallery::project(a);
  constexpr int S=Gallery::Samples;
  int x=FMath::RoundToInt(p.X),y=FMath::RoundToInt(p.Y);
  if(x<0||y<0||x>=S||y>=S||RoofDepth[x+S*y]>p.Z)continue;
  double clearance=a.Z-HollowHeight(a);
  if(clearance<1||V::Distance(eye,a)<33)continue;
  ++SunMotes;
  double fade=FMath::SmoothStep(0.,.11,age)*(1-FMath::SmoothStep(.88,1.,age))*FMath::SmoothStep(0.,62.,clearance);
  // Size and phase come from the particle index and do not depend on visibility.
  double radius=veil?78+32*sin(k*8.13):.46+.33*sin(k*2.7);
  V span=radius*right,axis=radius*up;
  int i=verts.Num();
  verts.Append({a-span-axis,a+span-axis,a+span+axis,a-span+axis});
  uv.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(1,1),FVector2D(0,1)});
  tri.Append({i,i+1,i+2,i,i+2,i+3});
  FColor color(177,126,69,uint8(fade*(veil?4.7:186.)));
  for(int j=0;j<4;j++){norm.Add(V::UpVector);shades.Add(color);}
 }
 if(verts.Num())LightDust->CreateMeshSection(0,verts,tri,norm,uv,shades,{},false);
 else if(LightDust->GetNumSections())LightDust->ClearAllMeshSections();
}
void ABasinPilot::WatchDraft(double t){
 auto path=[&](double x,double y,double z){
  V p(x,Hollow::center(x)+y,0);p.Z=FloorAt(p)+z;return p;
 };
 auto shot=[&](V at,V aim,double lens){
  Eye->SetFieldOfView(lens);at.Z=FMath::Max(at.Z,FloorAt(at)+12.);
  Eye->SetWorldLocationAndRotation(at,(aim-at).Rotation());
 };
 auto vent=[&](V p,V aim,double lens){shot(Inlet+p,Inlet+aim,lens);};
 if(t<4.5)shot(path(-3100+173*t,76-28*t,48+43*t),path(-1809+142*t,-45,227+7*t),72);
 else if(t<8)shot(path(-1520+222*(t-4.5),-79,116),path(85,263,266),72);
 else if(t<11.5)vent(V(-647+111*(t-8),-611,4+35*(t-8)),V(-72,0,9),58);
 else if(t<14)vent(V(-319+30*(t-11.5),-233,-52),V(-261,-47,-65),56);
 else if(t<17)vent(V(-37+68*(t-14),-241,26),V(21,3,33),61);
 else if(t<19.7)shot(path(-190+82*(t-17),-181,206),Nozzle+V(-127,-57,-84-79*(t-17)),75);
 else if(t<23.6)vent(V(284,-173+28*(t-19.7),74-29*(t-19.7)),V(-11,-162,39),73);
 else if(t<26.6)vent(V(69-33*(t-23.6),-438,-183),V(-7,-265,-152),63);
 else if(t<29.1)vent(V(-248-26*(t-26.6),-231,-96),V(-262,-50,-65),54);
 else if(t<32.5)vent(V(-244+56*(t-28.5),-398,23),V(-44,0,-13),65);
 else if(t<36)shot(path(653,-307+61*(t-32.5),131),V(175,-5497,182),76);
 else if(t<39)shot(path(996+267*(t-36),131,126),path(2120+200*(t-36),0,157),74);
 else shot(path(1875+347*(t-39),48-84*(t-39),83+72*(t-39)),path(1110,92,198),70);
}
