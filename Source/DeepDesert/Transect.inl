void ABasinPilot::WatchErg(double t){
 auto shot=[&](V at,V target,double fov){
  at.Z=FMath::Max(at.Z,FloorAt(at)+119.);
  Eye->SetFieldOfView(fov);
  Eye->SetWorldLocationAndRotation(at,(target-at).Rotation());
 };
 if(t<0){
  WatchHollow(1247./30.);
 }else if(t<4.4){
  double u=t/4.4;
  shot(Craft+V(-1480+960*u,2490,530+700*u),Craft+V(140,0,66),61);
 }else if(t<9.5){
  double u=(t-4.4)/5.1;
  shot(Craft+V(-3050,1450-1440*u,1030+1430*u),Craft+V(1000,0,-439),67);
 }else if(t<14.6){
  double u=(t-9.5)/5.1;
  shot(V(-45900+11100*u,-22900,7950+1480*u),Craft+V(1140,-2230,-1150),66);
 }else if(t<20.1){
  double u=(t-14.6)/5.5;
  shot(Craft+V(1790-2120*u,3050,1830-1872*u),Craft+V(60,-364,191),64);
 }else if(t<24.5){
  double u=(t-20.1)/4.4;
  shot(Craft+V(-1700,-3020,1011-820*u),Craft+V(611,610,485),63);
 }else if(t<29.3){
  double u=(t-24.5)/4.8;
  shot(V(-6360+21000*u,-24500,9120+2780*u),V(7740+14500*u,-42100,2990),65);
 }else if(t<34.6){
  double u=(t-29.3)/5.3;
  shot(Craft+V(-2920+2520*u,1980,1670-1950*u),Craft+V(90,-471,473),66);
 }else if(t<38.4){
  double u=(t-34.6)/3.8;
  shot(Craft+V(-1186,-2380,952+2112*u),Craft+V(-206,98,-521),64);
 }else{
  double u=(t-38.4)/3.6;
  shot(V(53690,-34610,809+164*u),Craft+V(-77,0,66),53);
 }
}
