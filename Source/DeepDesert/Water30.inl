void ABasinPilot::WaterMesh(double dt){
 using namespace Cistern;
 auto& bath=Condensate;
 const V eye=Eye->GetComponentLocation()-Gallery30::Origin;
 TArray<V> verts,norm;
 TArray<int32> ids;TArray<FColor> tints;
 int width=nx;
 bool first=BasinSurface->GetNumSections()==0;
 verts.Reserve(points);norm.Reserve(points);tints.Reserve(points);
 for(int j=0;j<ny;j++)for(int i=0;i<nx;i++){
  int k=j*width+i;
  const auto& h=bath.height;
  double dx=h[k-(i>0)]-h[k+(i<nx-1)],dy=h[k-width*(j>0)]-h[k+width*(j<ny-1)];
  double foam=FMath::SmoothStep(.25,1.3,FMath::Abs(bath.velocity[k]));
  verts.Add(V((i-.5*(nx-1))*ds*100,(j-.5*(ny-1))*ds*100,100*(bath.level()+h[k])));
  norm.Add(V(dx,dy,2*ds).GetSafeNormal());tints.Add(FColor(162+93*foam,208+47*foam,222+33*foam));
  if(first&&i&&j)ids.Append({k-width-1,k-1,k,k-width-1,k,k-width});
 }
 if(first)BasinSurface->CreateMeshSection(0,verts,ids,norm,{},tints,{},false);
 else BasinSurface->UpdateMeshSection(0,verts,norm,{},tints,{});
 // Each ring is a real time-of-flight volume parcel. Gravity stretches
 // the thread and continuity narrows it. Keep the end at the meniscus.
 verts.Reset();norm.Reset();tints.Reset();ids.Reset();
 TArray<FVector2D> jetUV;
 constexpr int segments=48;
 int row=0;
 auto section=[&](double z,double radius,double time){
  for(int j=0;j<=segments;j++){
   double a=UE_DOUBLE_TWO_PI*j/segments;
   double v=radius*(1+.112*cos(7*a-41*time)+.086*sin(11*a+107*time)+.076*cos(19*a+63*time)+.073*sin(4*a+61*time));
   V n(cos(a),sin(a),.18*cos(9*a+time*57));
   V at(x0*100+v*cos(a),Cistern::y0*100+v*sin(a),z);
   jetUV.Add(FVector2D(double(j)/segments,time));
   int k=verts.Add(at);norm.Add(n.GetSafeNormal());tints.Add(FColor(229,247,252));
   if(row>0&&j>0){
    int u=k-segments-2;
    ids.Append({u,u+1,k,u,k,k-1});
   }
  }
  ++row;
 };
 double radius=0;
 for(auto i=bath.air.rbegin();i!=bath.air.rend();i++){
  double tau=bath.clock-i->start;
  radius=100*FMath::Sqrt(i->q/(UE_DOUBLE_PI*(i->v+g*tau)));
  section(i->height(tau)*100,radius,i->start);
 }
 if(bath.shock>.001)LastSplash30=bath.clock;
 double waterZ=100*bath.value(x0,Cistern::y0);
 if(!bath.air.empty()&&bath.air.front().height(bath.clock-bath.air.front().start)*100<waterZ+14)
  section(waterZ-3,radius*1.35,bath.air.front().start-.006);
 if(row>1)FreeJet->CreateMeshSection(0,verts,ids,norm,jetUV,tints,{},false);
 else if(FreeJet->GetNumSections()>0)FreeJet->ClearAllMeshSections();
 verts.Reset();norm.Reset();tints.Reset();ids.Reset();
 TArray<FVector2D> uv;
 // Discrete air entrainment. Foam is advected away from the core
 // and follows the instantaneous wave height until the bubbles dissipate.
 for(int i=0;i<640&&bath.sump>0;i++){
  double life=.58+.62*FMath::Frac(i*.07171);
  double age=FMath::Frac(.6180339*i+bath.clock/life);
  double fade=FMath::Clamp((bath.clock-LastSplash30)/life,0.,1.);
  if(age<fade||bath.clock<life*age)continue;
  double a=i*2.39996323+.53*age;
  double r=.069+age*(.165+.46*FMath::Frac(.731*i));
  double x=x0+r*cos(a),y=Cistern::y0+r*sin(a);
  V centre(100*x,100*y,100*bath.value(x,y)+.36);
  double scale=(.65+2.25*FMath::Frac(.23419*i))*(1-age*.55);
  V along=V(cos(a),sin(a),0)*scale,across=V(-sin(a),cos(a),0)*scale*1.72;
  int b=verts.Num();
  verts.Append({centre-along-across,centre-along+across,centre+along+across,centre+along-across});
  ids.Append({b,b+1,b+2,b,b+2,b+3});
  uv.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(1,1),FVector2D(0,1)});
  for(int j=0;j<4;j++){norm.Add(V::UpVector);tints.Add(FColor(107,151,154,uint8(90*(1-age)*(1-fade))));}
 }
 // Only a visual subset of the splash is resolved as individual drops.
 DropCarry+=dt*FMath::Clamp(bath.shock*22132.,0.,2570.);
 while(DropCarry>=1.){
  --DropCarry;
  double a=StreamSeed30.FRandRange(0,6.283),r=StreamSeed30.FRandRange(3,10);
  double speed=StreamSeed30.FRandRange(18,156),up=StreamSeed30.FRandRange(38,225);
  V start(x0*100+r*cos(a),Cistern::y0*100+r*sin(a),waterZ+3.1);
  Spray30.Add({start,V(speed*cos(a),speed*sin(a),up),StreamSeed30.FRandRange(.095,.41),0.});
 }
 for(int i=Spray30.Num()-1;i>=0;i--){
  auto& v=Spray30[i];v.age+=dt;
  V a=v.p+v.velocity*v.age-V(0,0,490.5*v.age*v.age);
  if(a.Z<100*bath.value(.01*a.X,.01*a.Y)||v.age>.73){Spray30.RemoveAtSwap(i);continue;}
  V along=(v.velocity-V(0,0,981.*v.age)).GetSafeNormal()*v.size*1.76;
  V side=V::CrossProduct(eye-a,along).GetSafeNormal()*v.size;
  int b=verts.Num();
  verts.Append({a-side-along,a-side+along,a+side+along,a+side-along});
  ids.Append({b,b+1,b+2,b,b+2,b+3});
  uv.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(1,1),FVector2D(0,1)});
  for(int j=0;j<4;j++){norm.Add(V::UpVector);tints.Add(FColor(115,149,167,119));}
 }
 if(verts.Num())Splash30->CreateMeshSection(0,verts,ids,norm,uv,tints,{},false);
 else if(Splash30->GetNumSections())Splash30->ClearAllMeshSections();
}
void ABasinPilot::ResetHall(){
 if(IsHall)UE_LOG(LogTemp,Display,TEXT("HALL reset t=%.3f"),Time);
 Condensate.clear();Spray30.Reset();StreamSeed30.Reset();
 IsHall=false;HandLamp=false;DropCarry=0;OpenAge=0;TapSound=0;
 if(WaterHall)WaterHall->SetVisibility(false,true);
 if(Lantern)Lantern->SetIntensity(0);
}
void ABasinPilot::EnterHall(){
 BuildGallery();
 Home30=Pos;HomeYaw30=Heading;HomePitch30=Pitch;
 Pos=Gallery30::Origin+V(-1820,-288,171);Pitch=-4;Heading=6;
 LiftCamera=Director=false;Station=0;IsHall=true;HandLamp=false;
 WaterHall->SetVisibility(true,true);
 UE_LOG(LogTemp,Display,TEXT("HALL entry t=%.3f"),Time);
}
void ABasinPilot::UpdateHall(double dt){
 if(!IsHall)return;
 Condensate.advance(dt);
 auto& bath=Condensate;
 V eye=Eye->GetComponentLocation()-Gallery30::Origin;
 SluiceWheel->SetRelativeRotation(R(486*bath.gate,0,0));
 FloatNeedle->SetRelativeRotation(R(210.-240.*bath.sump/Cistern::stored,0,0));
 ValveLed[0]->SetVisibility(bath.gate>.01);
 ValveLed[1]->SetVisibility(bath.gate<.99);
 if(int(Time*10)!=int((Time-dt)*10)||OpenAge<.2){
  Meter30[0]->SetText(FText::FromString(FString::Printf(TEXT("%04.1f L/s"),1000*bath.flow)));
  Meter30[1]->SetText(FText::FromString(FString::Printf(TEXT("%05.0f L"),1000*bath.sump)));
 }
 Lantern->SetRelativeLocationAndRotation(eye+Eye->GetRightVector()*26-V(0,0,18),Eye->GetComponentRotation());
 Lantern->SetIntensity(HandLamp?3700.:0.);
 WaterMesh(dt);
 OpenAge+=dt;
 if((CisternFilm||FParse::Param(FCommandLine::Get(),TEXT("ControlLog")))&&int(Time*5)!=int((Time-dt)*5)){
  V p=Pos-Gallery30::Origin;
  double energy=0;
  for(double w:bath.height)energy+=w*w;
  UE_LOG(LogTemp,Display,TEXT("WATER t=%.3f x=%.1f y=%.1f cam=%.1f enabled=%d lamp=%d opening=%.5f rate=%.6f feed=%.6f stream=%.6f sump=%.6f level=%.5f error=%.10f wave=%.5f energy=%.9f drops=%d"),
   Time,p.X,p.Y,eye.Z,int(bath.open),int(HandLamp),bath.gate,bath.flow,bath.feed,bath.flying,bath.sump,bath.level(),bath.balance(),bath.maximum,energy,Spray30.Num());
 }
}
void ABasinPilot::WatchWater(double t){
 auto shot=[&](V a,V b,double fov){
  Eye->SetFieldOfView(fov);
  Eye->SetWorldLocationAndRotation(a+Gallery30::Origin,(b-a).Rotation());
 };
 auto lerp=[](double time,double a,double b){return FMath::Clamp((time-a)/(b-a),0.,1.);};
 if(t<5.8){
  double u=lerp(t,0,5.8);
  shot(V(-1710+870*u,-198-108*u,147+34*u),V(-310,6,180+182*sin(4*u)),72);
 }else if(t<9.3){
  double u=lerp(t,5.8,9.3);
  shot(V(484-218*u,-356,583-176*u),V(-232,-35,153),73);
 }else if(t<12.5){
  double u=lerp(t,9.3,12.5);
  shot(V(-298+121*u,-324,254+38*u),V(-270,-99,241+13*u),60);
 }else if(t<16.8){
  double u=lerp(t,12.5,16.8);
  shot(V(83-153*u,-184,161+11*u),V(-143,42,158-42*u),61);
 }else if(t<20.6){
  double u=lerp(t,16.8,20.6);
  shot(V(-44-28*u,-61,86+55*u),V(-144,42,42),47);
 }else if(t<24.5){
  double u=lerp(t,20.6,24.5);
  shot(V(-575+483*u,-352,313+117*u),V(-231,95,359-180*u),73);
 }else if(t<28.2){
  double u=lerp(t,24.5,28.2);
  shot(V(-300-53*u,-312,174-27*u),V(-336,-148,160-18*u),62);
 }else if(t<32.3){
  double u=lerp(t,28.2,32.3);
  shot(V(367+135*u,-173,245+95*u),V(988-781*u,284,379+48*sin(6*u)),73);
 }else if(t<35.6){
  double u=lerp(t,32.3,35.6);
  shot(V(-133+126*u,-247,161+54*u),V(-184,10,166+27*u),60);
 }else if(t<39.4){
  double u=lerp(t,35.6,39.4);
  shot(V(91+119*u,-101,118-42*u),V(-152,58,61),52);
 }else{
  double u=lerp(t,39.4,42);
  shot(V(324+236*u,-331,289+220*u),V(-183,-27,206),69);
 }
}
