// Locked reference viewpoints for comparing illumination at equal exposure.
void ABasinPilot::Survey39(){
 struct Photo{V place;R view;double hour;};
 double summit=FloorAt(V(204550,50000,0));
 V foot(Shelf34::mx-904,Shelf34::my,0);foot.Z=FloorAt(foot)+175;
 V top(204550,50000,summit+175),over(201400,45500,summit+11400);
 constexpr int delay=26;
 if(AtlasTick39==14*delay){CutCaves39();Deep39=Torch39=true;Pos=Karst39::Origin+V(0,0,175);}
 if(AtlasTick39==19*delay){
  Deep39=false;Tunnels39->SetVisibility(false,true);Pos=top;
 }
 auto cave=[&](double x,double y){
  if(!Deep39)return V::ZeroVector;
  return Karst39::Origin+V(x,y,KarstGrid39.read(x,y).floor+175);
 };
 auto moon=Ephemeris39::evaluate(21.6).moon;
 R night=V(moon.x,moon.y,moon.z).Rotation();
 const Photo list[]={
  {foot,R(-8,0,0),8.35},{foot,R(-8,0,0),12.15},{foot,R(-8,0,0),21.6},
  {top,R(-9,20,0),8.35},{top,R(-9,20,0),12.15},{top,R(-4,-9,0),17.81},
  {top,R(-4,-9,0),18.62},{top,R(-4,-9,0),21.6},{over,R(-19,66,0),8.35},
  {over,R(-19,66,0),16.7},{top,R(night.Pitch-9,night.Yaw+12,0),21.6},
  {V(-56528,-65099,FloorAt(V(-56528,-65099,0))+175),R(7,0,0),8.35},
  {V(1370,-1660,175),R(-2,132,0),8.35},{V(1370,-1660,175),R(-2,132,0),21.6},
  {cave(0,0),R(-5,0,0),12.15},{cave(2300,-260),R(-21,-25,0),12.15},
  {cave(6330,0),R(-20,0,0),12.15},{cave(6580,0),R(-64,0,0),12.15},
  {cave(5260,1490),R(-5,82,0),12.15},
  {top,R(-4,-9,0),17.32},{top,R(-5,-28,0),17.35},{top,R(-9,-32,0),6.65},
  {top,R(-6,132,0),7.2},{over,R(-12,9,0),17.44},
  {over,R(-14,144,0),6.82},{top,R(-14,123,0),17.41},
  {top,R(2,-9,0),18.09},
  {top,R(-3,6,0),7.58},{top,R(-3,6,0),16.7},
  {V(310800,91400,23800),R(-6,7,0),7.32},{V(301400,-35500,21300),R(-8,-27,0),8.35},
  {V(389000,121000,40500),R(-17,-104,0),16.95},{over,R(-8,-4,0),6.82}
 };
 int k=AtlasTick39/delay,t=AtlasTick39%delay;
 if(k>=int(UE_ARRAY_COUNT(list))){FPlatformMisc::RequestExit(false);return;}
 const Photo& q=list[k];
 if(!t)SetHour39(q.hour);
 Eye->SetWorldLocationAndRotation(q.place,q.view);
 if(t==delay-3){
  auto name=FPaths::ProjectSavedDir()/TEXT("Atlas39")/FString::Printf(TEXT("p%02d.png"),k);
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(name),false,false);
  UE_LOG(LogTemp,Display,TEXT("ATLAS39 shot=%d h=%.2f"),k,Hour39);
 }
 AtlasTick39++;
}
