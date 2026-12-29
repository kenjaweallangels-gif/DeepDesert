// Pre-roll only for the camera pass. Use the same gravity, contact, and
// gravel solvers as the interactive sequence, without rendering the fall.
void ABasinPilot::PrepareDrift(){
 if(!Plate35)return;
 Blocks35.release();
 for(int n=0;n<540;++n){
  Blocks35.tick(1./30,Shelf,Crescent);
  for(auto& hit:Blocks35.events)Shingle35.hit(hit);
  Shingle35.advance(1./30,[&](double x,double y){
   V p=Outcrop35::world({x,y,0.});
   return FMath::Max(FloorAt(p),Shelf.top(p.X,p.Y))-Sill33::cz;
  });
 }
 DrawSpall(false);SettleShelf(0,false);
 UE_LOG(LogTemp,Display,TEXT("DRIFT preroll rest=%d landed=%d"),Blocks35.resting,Blocks35.landed);
}
void ABasinPilot::CheckDrift(double dt){
 V a=Eye->GetComponentLocation();
 int n=Shelf.id(a.X,a.Y);
 auto& w=Shelf.wind;
 double distance=a.Z-FloorAt(a);
 Whisper36=n<0?0.:FMath::Clamp(DuneSpeed*.05*w.speed(n),0.,1.15)*(1.-FMath::SmoothStep(12.,186.,distance));
 if(!DriftFilm&&!(Shelf34::nearby(Pos.X,Pos.Y)&&FParse::Param(FCommandLine::Get(),TEXT("ControlLog"))))return;
 if(int(Time*5)==int((Time-dt)*5))return;
 auto r=Outcrop35::local(a);
 double gap=Blocks35.gap(r);
 for(const auto& c:Blocks35.bodies)gap=FMath::Min(gap,(r-c.p).length()-c.bound);
 int point=Shelf.id(Shelf34::mx-37.5,Shelf34::my+9.4);
 double z=point>=0?Shelf.soil.pile[point]:0.;
 UE_LOG(LogTemp,Display,TEXT("DRIFT t=%.3f x=%.1f y=%.1f eye=%.2f room=%.2f low=%.3f boots=%d rest=%d wind=%.3f cells=%d lee=%d stops=%d hops=%d under=%d tail=%.8f edge=%.8f creep=%.7f veil=%d z=%.5f err=%.10f"),
 Time,r.x,r.y,distance,gap,Inspect36,Shelf.soil.boots,Blocks35.resting,DuneSpeed,
 w.solid,w.wake,w.stops,w.hops,w.under,w.tail,w.shoulder,w.drag,Grains36,z,Shelf.soil.error());
}
void ABasinPilot::WatchDrift(double t){
 auto p=[](double x,double y,double z){return Outcrop35::world({x,y,z});};
 auto ground=[&](double x,double y,double h){
  V a=p(x,y,0);a.Z=FloorAt(a)+h;return a;
 };
 auto shot=[&](V a,V b,double f){
  a.Z=FMath::Max(a.Z,FloorAt(a)+14.);
  Eye->SetFieldOfView(f);Eye->SetWorldLocationAndRotation(a,(b-a).Rotation());
 };
 if(t<4.2){
  double u=FMath::Max(0.,t/4.2);
  shot(ground(-624+272*u,-99+59*u,21+14*u),ground(-474+242*u,-62+53*u,0),58);
 }else if(t<7.6){
  double u=(t-4.2)/3.4;
  shot(ground(-481+112*u,-57+8*u,53-10*u),ground(-469+100*u,1,1),53);
 }else if(t<10.6||(t>=31.6&&t<34.6)){
  // Repeat the same path and lens 720 frames later.
  double u=((t>30?t-24.:t)-7.6)/3.;
  shot(p(-15-27*u,-58,44),p(-35,14,-7),53);
 }else if(t<14.5){
  double u=(t-10.6)/3.9;
  shot(ground(142-46*u,-28-9*u,32-9*u),p(-68,30,4+10*u),61);
 }else if(t<18.4){
  double u=(t-14.5)/3.9;
  shot(ground(-181+111*u,-60+25*u,75-30*u),ground(-125+118*u,19,3),48);
 }else if(t<22.6){
  double u=(t-18.4)/4.2;
  shot(ground(181-64*u,-46+11*u,83-29*u),ground(98-23*u,29,3),57);
 }else if(t<27.2){
  double u=(t-22.6)/4.6;
  shot(ground(-353+66*u,6-30*u,24-8*u),p(-463+38*u,-3,1),46);
 }else if(t<31.6){
  double u=(t-27.2)/4.4;
  shot(p(-239+285*u,-58+11*u,234-82*u),p(-115+149*u,62,8),59);
 }else if(t<38.4){
  double u=(t-34.6)/3.8;
  shot(ground(-97+143*u,-94+31*u,19-3*u),p(-57+116*u,31,3),54);
 }else{
  double u=(t-38.4)/3.6;
  shot(ground(-135-165*u,-55+19*u,28+191*u),p(471+191*u,1,16+64*u),74);
 }
}
