// Fixed 30 Hz pass using the same vehicle, terrain and particle systems as play.
if(Film||Director||FieldView||RigObserver){
 const double t=Director?Attack+5:Time;
 auto Orbit=[&](double Az,double Radius,double Height,double Look){
  V Point=Craft+R(0,Az,0).Vector()*Radius+V(0,0,Height);
  Point.Z=FMath::Max(Point.Z,FloorAt(Point)+125.);
  Eye->SetWorldLocationAndRotation(Point,(Craft+V(0,0,Look)-Point).Rotation());
 };
 if(DriftFilm)WatchDrift(Time);
 else if(SpallFilm)WatchSpall(Time);
 else if(ShelfFilm)WatchShelf(Time);
 else if(WindowFilm)WatchWindow(Time);
 else if(DispatchFilm||RigObserver)WatchDispatch(RigObserver?LiftTime:Time,Q);
 else if(FaultFilm||FieldView)WatchFault(FieldView?Attack+6.:Time,Q);
 else if(CisternFilm)WatchWater(t);
 else if(CrescentFilm)WatchCrescent(t);
 else if(LeewardFilm)WatchLeeward(t);
 else if(DraftFilm)WatchDraft(t);
 else if(DefileFilm)WatchDefile(t);
 else if(TailingsFilm)WatchTailings(t,Q);
 else if(SiroccoFilm)WatchSirocco(t);
 else if(PassageFilm)WatchPassage(t);
 else if(FissureFilm)WatchFissure(t);
 else if(BrinkFilm)ObserveBrink(t);
 else if(ErgFilm)WatchErg(t);
 else if(HollowFilm)WatchHollow(t);
 else if(ContactFilm)ObserveContact(t,Q);
 else if(WindFilm)WatchWind(t);
 else if(GorgeFilm)WatchTrail(t);
 else if(LiftFilm)WatchLift(Q);
 else if(WormFilm||Director){
  auto Watch=[&](V at,V aim,double fov){
   Eye->SetFieldOfView(fov);
   Eye->SetWorldLocationAndRotation(at,(aim-at).Rotation());
  };
  V O(Impact>0?Impact:16940,0,0);
  if(t<3)Watch(Q+V(5950-530*t,-4660,2220),Q+V(0,0,720),69);
  else if(t<6)Watch(Q+V(1590+24*(t-3),757,1665),Q+V(2190,757,1550),90);
  else if(t<10)Watch(O+V(8920,-17300+1160*(t-5),11500),O+V(0,-13300+1320*(t-5),0),76);
  else if(t<12.5)Watch(O+V(-6370,-13200+1210*(t-10),3480),O+V(0,-8440+1610*(t-10),0),73);
  else if(t<15.4){
   auto Cab=Rig->GetComponentTransform();
   Watch(Cab.TransformPosition(V(1620,757,1660)),Cab.TransformPosition(V(2200,757,1520+11*sin(Time*13))),86);
  }
  else if(t<17.5)Watch(O+V(6680,-7960,4530+520*(t-15)),O+V(0,0,-220),69);
  else if(t<19.5)Watch(O+V(4650,-5610,4100),Rig->GetComponentTransform().TransformPosition(V(-320,0,810)),59);
  else if(t<20.62){
   auto Cab=Rig->GetComponentTransform();
   double u=(t-19.5)/1.12;
   Watch(Cab.TransformPosition(V(-1270+1110*u,-2570,1510)),Cab.TransformPosition(V(1040-1280*u,-1430,626)),76);
  }
  else if(t<21.45){
   auto Cab=Rig->GetComponentTransform();
   Watch(Cab.TransformPosition(V(-2700,-870,2930)),Cab.TransformPosition(V(-870,-810,1030)),67);
  }
  else if(t<24.65&&Wall.Num()>=256){
   // Track the aperture itself, then pull away as the loose panels climb.
   V lip(0);
   for(int j=0;j<256;j+=8)lip+=Wall[j].P;
   lip/=32.;
   double u=(t-21.45)/3.2;
   V cam=lip+V(-570+1170*u,-270,920+1370*u);
   V aim=lip+V(440-600*u,160,-2540);
   Watch(cam,aim,74-11*u);
  }
  else if(t<25.5)Watch(O+V(-1650+1180*(t-22.6),-2140,8840+666*(t-22.6)),O+V(0,0,-740),63);
  else if(t<28)Watch(O+V(5240,-4520,9800+650*(t-24)),O+V(0,0,2550),78);
  else if(t<33){double a=-2.3+.29*(t-28); Watch(O+V(13900*cos(a),13900*sin(a),5450),O+V(0,0,3140),59);}
  else if(t<37)Watch(O+V(-6060,-7440,11800),O,67);
  else Watch(O+V(7700+430*(t-37),-9700,5210+570*(t-37)),O,66);
 }
 else if(MillFilm){
  auto Shot=[&](V At,V Aim,double Fov){
   Eye->SetFieldOfView(Fov);
   Eye->SetWorldLocationAndRotation(Q+At,(Aim-At).Rotation());
  };
  if(t<5)Shot(V(6820-365*t,-6800+475*t,3130-201*t),V(250,0,810),67);
  else if(t<10)Shot(V(4150-(t-5)*86,-1770+336*(t-5),520+43*(t-5)),V(2380,-396,264),78);
  else if(t<15)Shot(V(2030-(t-10)*567,-2660,425+59*(t-10)),V(1110-(t-10)*574,-1260,435),79);
  else if(t<20)Shot(V(-2980-(t-15)*245,-1650+80*(t-15),202+73*(t-15)),V(-2020,-1250,69),77);
  else if(t<23)Shot(V(3010-460*(t-20),-354,1820+87*(t-20)),V(601-289*(t-20),0,1120),68);
  else if(t<25)Shot(V(770-540*(t-23),-1270,2210),V(-280-540*(t-23),-626,1460),71);
  else if(t<28)Shot(V(-3750,-2520,1560+177*(t-25)),V(-600,10,520),79);
  else if(t<31)Shot(V(-5360+355*(t-28),-2310+326*(t-28),3310+350*(t-28)),V(-2270,0,100),74);
  else if(t<34){ V At(15600+490*(t-31),2350,92+55*(t-31)); Shot(At-Q,V(17800,4790,396)-Q,72); }
  else {double a=-2.25+.215*(t-34);Shot(V(6870*cos(a),6870*sin(a),2530-138*(t-34)),V(0,0,830),66);}
 }
 else if(t<2.6) Orbit(-46+t*11,1510-102*t,142-56*t,20);
 else if(t<5) Orbit(-151-10*(t-2.6),1400+238*(t-2.6),219+72*(t-2.6),46);
 else if(t<10) Orbit(-150-(t-5)*6,2700,420+250*(t-5),-45);
 else if(t<13) Orbit(Heading+180,2900,780,170);
 else if(t<15) Orbit(Heading+41-12*(t-13),1840,260+104*(t-13),-58);
 else if(t<21) { /* Pilot's actual camera and readouts. */ }
 else if(t<26) Orbit(Heading-65+8*(t-21),2420,580-110*(t-21),32);
 else if(t<30) Orbit(Heading+155,2200,3450-360*(t-26),0);
 else if(t<34) Orbit(Heading+192,2850,774,126);
 else if(t<39) Orbit(-54-(t-34)*9,2650,250+FMath::Max(0.,900.-AGL)*.24,-64);
 else Orbit(-99-(t-39)*7,2650-190*(t-39),466-80*(t-39),-64+32*(t-39));
 if(Film&&(!Survey37||Frame%PhotoStride37==0)&&(!RimProbe||Frame==305)&&(Frame>=0||((HollowFilm||ErgFilm)&&Frame==-5))&&Frame<MovieFrames()){
  FString File=FString::Printf(TEXT("Cinema/f%05d.png"),Frame);
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/File),false,false);
  if(Frame%90==0)UE_LOG(LogTemp,Display,TEXT("Film frame %d AGL %.1f camera %d"),Frame,AGL,View);
 }
 if(Film&&Frame==MovieFrames()+1){
  if(!Survey37)FFileHelper::SaveArrayToFile(FilmAudio,*(FPaths::ProjectSavedDir()/(DriftFilm?TEXT("Drift36/motor.pcm"):SpallFilm?TEXT("Spall35/motor.pcm"):ShelfFilm?TEXT("Shelf34/motor.pcm"):WindowFilm?TEXT("Window33/motor.pcm"):DispatchFilm?TEXT("Dispatch32/motor.pcm"):FaultFilm?TEXT("Fault31/motor.pcm"):CisternFilm?TEXT("Cistern30/motor.pcm"):CrescentFilm?TEXT("Crescent29/motor.pcm"):LeewardFilm?TEXT("Leeward28/motor.pcm"):DraftFilm?TEXT("Draft27/motor.pcm"):DefileFilm?TEXT("Defile26/motor.pcm"):TailingsFilm?TEXT("Tailings25/motor.pcm"):SiroccoFilm?TEXT("Sirocco24/motor.pcm"):PassageFilm?TEXT("Passage23/motor.pcm"):FissureFilm?TEXT("Fissure22/motor.pcm"):BrinkFilm?TEXT("Brink21/motor.pcm"):ErgFilm?TEXT("Erg20/motor.pcm"):HollowFilm?TEXT("Hollow19/motor.pcm"):ContactFilm?TEXT("Contact18/motor.pcm"):WindFilm?TEXT("Wind17/motor.pcm"):GorgeFilm?TEXT("Gorge16/motor.pcm"):LiftFilm?TEXT("Lift15/motor.pcm"):WormFilm?TEXT("Worm13/motor.pcm"):MillFilm?TEXT("Mill08/motor.pcm"):FParse::Param(FCommandLine::Get(),TEXT("QuickCapture"))?TEXT("Flight08/motor.pcm"):TEXT("Cinema/motor.pcm"))));
  FPlatformMisc::RequestExit(false);
 }
 if(Film)Frame++;
}
