// Individual puffs retain their world coordinates when the aircraft leaves.
void ABasinPilot::UpdateWake(double D,double AGL){
 const double Push=FMath::Clamp((JetSpeed-5.)/20.,0.,1.3);
 Emit+=D*Push*(128+31*cos(Beats*2));
 while(Emit>=1){
  Emit-=1;
  double side=SandRandom.FRand()<.5?-1.:1.;
  double a=SandRandom.FRandRange(-1.6,1.6);
  V forward=Ship->GetForwardVector().GetSafeNormal2D(),span(-forward.Y,forward.X,0);
  V Dir=forward*sin(a)+span*(side*cos(a));
  V Origin=Craft-forward*176+span*(side*417)+Dir*SandRandom.FRandRange(68,287);
  Origin.Z=FloorAt(Origin)+14;
  Clouds.Add({Origin,Dir*(JetSpeed*SandRandom.FRandRange(29,55))+V(128,0,0),0,
   SandRandom.FRandRange(.76,1.68),SandRandom.FRandRange(217,483)});
 }
 if(Mining){
  Chaff+=D*111*(Driveline.speed/2.1);
  while(Chaff>=1){
   Chaff--;
   const bool Wheel=SandRandom.FRand()<.37;
   double y=Wheel?(SandRandom.FRand()<.5?1460:-1460):SandRandom.FRandRange(-970,970);
   V At=Rig->GetComponentLocation()+V(Wheel?-1710:2620,y,31);
   Clouds.Add({At,V(Wheel?-285:102,SandRandom.FRandRange(-140,140),0),0,
     SandRandom.FRandRange(.51,1.35),SandRandom.FRandRange(120,301)});
  }
 }
 if(Clouds.IsEmpty()){if(Wake->GetNumSections())Wake->ClearAllMeshSections();return;}
 TArray<V> P,N; TArray<int32>I; TArray<FVector2D> UV; TArray<FColor> Colors;
 for(int k=Clouds.Num()-1;k>=0;k--){
  auto& Cld=Clouds[k]; Cld.Age+=D;
  if(Cld.Age>=Cld.Life){ Clouds.RemoveAtSwap(k); continue; }
  double f=Cld.Age/Cld.Life;
  V Center=Cld.Origin+Cld.Drift*(Cld.Age*(1-.35*f));
  Center.Z=FloorAt(Center)+Cld.Drift.Z*Cld.Age*(1-f)+Cld.Radius*(.067+.38*f);
  V ToEye=(Eye->GetComponentLocation()-Center).GetSafeNormal();
  V Right=V::CrossProduct(V::UpVector,ToEye).GetSafeNormal();
  V Up=V::CrossProduct(ToEye,Right);
  double Width=Cld.Radius*(.26+1.23*f);
  int Base=P.Num();
  for(int j=0;j<4;j++){
   double x=j==0||j==3?0:1,y=j<2?0:1;
   P.Add(Center+Right*(Width*(2*x-1))+Up*(Width*.54*(2*y-1)));
   N.Add(ToEye); UV.Add(FVector2D(x,y));
   Colors.Add(FColor(155,88,41,uint8(114*sin(PI*f)*(1-.55*f))));
  }
  I.Append({Base,Base+1,Base+2,Base,Base+2,Base+3});
 }
 if(P.IsEmpty())Wake->ClearAllMeshSections();
 else Wake->CreateMeshSection(0,P,I,N,UV,Colors,{},false);
}

// Continuous filtered air, modulated by turbine RPM and the wing cycle.
void ABasinPilot::Mix(double AGL){
 constexpr int Rate=48000;
 int Needed=FMath::Clamp(7200-EngineWave->GetAvailableAudioByteCount()/2,0,7200);
 if(Film)Needed=1600;
 if(!Needed)return;
 TArray<int16> Pcm; Pcm.SetNumUninitialized(Needed);
 double Target=Rotor*FMath::Clamp(2300./FMath::Max(1.,V::Distance(Eye->GetComponentLocation(),Craft)),0.,1.)*(.64+.23*Velocity.Size()/8500.+.13*FMath::Abs(Velocity.Z)/1540.);
 double Rush=.043+.115*DriftSound+.129*CrestSound+.036*Storm+.21*AirDust+.09*Velocity.Size()/8500.;
 V listener=Eye->GetComponentLocation();
 double shelter=Hollow::inside(listener)?Hollow::shade(listener.X)*(1-FMath::SmoothStep(445.,900.,FMath::Abs(listener.Y-Hollow::center(listener.X)))):0;
 Rush*=Deep39?.045:IsHall?.06:1-.76*shelter;
 double valveTone=IsHall&&(Condensate.gate>0&&Condensate.gate<1)?1.:0.;
 double stream30=IsHall?FMath::Min(1.,Condensate.shock*14.5):0.;
 double room30=IsHall?FMath::Clamp(310./(1.+V::Distance(listener,Gallery30::Origin+V(-142,42,60))),.19,1.):0.;
 double vibration=IsHall?Condensate.flow*12.:0.;
 double Local=1-FMath::SmoothStep(0.,2000.,AGL);
 double Dist=V::Distance(Eye->GetComponentLocation(),Rig->GetComponentLocation());
 double Load=Mining?(.23+.77*Driveline.speed/2.1)*FMath::Clamp(3500./FMath::Max(1700.,Dist),.0,1.):0.;
 double field=LiftTime<0?0.:FMath::Clamp(6500./FMath::Max(1.,V::Distance(Eye->GetComponentLocation(),Carrier->GetComponentLocation())),0.,1.);
 double cable=LiftTime<0?0.:FMath::SmoothStep(7.,7.3,LiftTime)*(1-FMath::SmoothStep(9.7,10.,LiftTime))+FMath::SmoothStep(34.,34.3,LiftTime)*(1-FMath::SmoothStep(35.7,36.,LiftTime));
 for(auto& Value:Pcm){
  Power+=(Target-Power)*.00008;
  Wind+=(Rush-Wind)*.00013;
  Seat+=((Flying&&View==3?1.:0.)-Seat)*.0003;
  Turbine+=2*PI*(19+64*Power)/Rate;
  Fan+=2*PI*(.6+3.46*Power)/Rate;
  double Noise=AudioRandom.FRand()*2-1;
  Low+=.015*(Noise-Low); High+=.24*(Noise-High);
  double Pulse=pow(.5+.5*cos(Fan),5);
  double Motor=.085*sin(Turbine)+.035*sin(2*Turbine)+.012*sin(9*Turbine+.4*sin(Fan));
  double Blade=Pulse*(.145*sin(.5*Turbine)+(.41+.29*Local)*Low+.075*High);
  double Air=Wind*(Low*2.7+High*.38);
  double Out=(Air+Power*(Motor+Blade))*(1-.48*Seat);
  if(field>0){
   LiftPhase+=UE_DOUBLE_TWO_PI*BladeHz/Rate;
   AudioLoad+=.00028*(FMath::Clamp(Crane.thrust.norm()/6800000.,.21,1.3)-AudioLoad);
   double whirr=.7+.3*sin(13.71*MillPhase+.36*cos(3*MillPhase));
   Out+=field*AudioLoad*(.113*sin(LiftPhase)+.083*sin(2.015*LiftPhase)+whirr*(.056*sin(7*LiftPhase)+.36*High)+(.49+.76*Wash)*Low);
   Out+=cable*field*(.067*sin(1745*MillPhase+2*sin(46*MillPhase))+.18*High);
  }
  if(AirDust>.001){
   double buffet=AirDust*(.75+.25*sin(8.14*MillPhase+.55*sin(11*MillPhase)));
   Out+=buffet*(.25*High+1.2*Low+.056*sin(165*MillPhase+4*sin(5.2*MillPhase))+.023*sin(2382*MillPhase+6*cos(14*MillPhase)));
  }
  if(CrestSound>.005)Out+=CrestSound*(.22*High+.18*Low)*(.55+.45*sin(4.09*GustClock+MillPhase*2.7));
  if(IsHall){
   TapSound+=.00067*(stream30-TapSound);
   PipeHum+=.00025*(valveTone-PipeHum);
   HallAir+=.00031*(vibration-HallAir);
   double rush=(.33*High+1.24*Low+.052*Noise)*(.82+.18*cos(15.7*MillPhase+.67*sin(MillPhase*6.)));
   double crank=.094*sin(438*MillPhase+PipeHum*4.)+.037*sin(970*MillPhase)+.23*Low;
   double plumbing=.028*sin(289.*MillPhase)+.016*sin(580.4*MillPhase)+.17*Low;
   Out+=room30*(TapSound*rush+PipeHum*crank+HallAir*plumbing)+.01*sin(201.2*MillPhase)+.035*Low;
  }
  if(Knock>.0001){
   Knock*=.99984;
   Out+=Knock*(.23*sin(374.*MillPhase+Knock*3.)+.085*sin(1030.*MillPhase)+.48*Low+.095*High);
  }
  if(Hiss>.0001){Hiss*=.99972;Out+=Hiss*(.14*High+.21*Low);}
  if(FootNoise>.001){
   FootNoise*=.99952;
   Out+=FootNoise*(.14*sin(534*MillPhase+FootNoise*8)+.39*High+.38*Low);
  }
  if(Clink35>.0001){
   Phase35+=UE_DOUBLE_TWO_PI*Pitch35/Rate;
   Clink35*=.99913;
   Out+=Clink35*(.126*sin(Phase35)+.052*sin(2.414*Phase35)+.24*High+.094*Noise+.43*Low);
  }
  if(ImpactSound>.0001){
   ImpactSound*=.99972;
   Out+=ImpactSound*(.22*sin(298*MillPhase+ImpactSound*21)+1.2*Low+.32*High+.065*Noise);
  }
  if(FanGain>.0001){
   FanTone+=UE_DOUBLE_TWO_PI*11*FanRPM/(60.*Rate);
   Out+=FanGain*(.065*sin(FanTone)+.042*sin(2*FanTone+.32)+.37*Low+.072*High*(FlowRate/103.));
  }
  if(WestSound>.001){
   double flap=.5+.5*cos(31.7*MillPhase+.72*cos(MillPhase*9.3));
   Out+=WestSound*((.47+.61*flap)*Low+.148*High+.019*Noise+.031*sin(539*MillPhase+3*sin(7.5*MillPhase)));
  }
  Gain36+=.00072*(Whisper36-Gain36);
  if(Gain36>.001){
   double sand=.69+.19*cos(18.1*MillPhase+.74*sin(7.*MillPhase))+.12*sin(49.7*MillPhase);
   Out+=Gain36*sand*(.22*High+.047*Noise+.26*Low);
  }
  Gain33+=.00059*(Sound33-Gain33);
  Out+=Gain33*((.21*High+.071*Noise+.84*Low)*(.83+.12*sin(32.4*MillPhase)+.08*cos(65.17*MillPhase)));
  if(DuneAudio>.001){
   double grit=.61+.23*sin(5.47*MillPhase+.6*sin(3.12*MillPhase))+.16*cos(11.9*MillPhase);
   Out+=DuneAudio*(.74*Low+grit*(.17*High+.033*Noise));
  }
  Out+=StreamNoise*(.31*High+.045*Noise+.26*Low)*(.85+.15*sin(MillPhase*31.5));
  Out+=FallNoise*(.115*High+.038*Noise+.13*Low);
  MillNoise+=(Load*(1-.83*shelter)-MillNoise)*.00016;
  MillPhase+=1./Rate;
  double Hit=exp(-19*FMath::Frac((Travel*210+Driveline.slipDistance*100)/Bed::Pad));
  double Cut=.5+.5*cos(UE_DOUBLE_TWO_PI*MillPhase*2.6);
  double Churn=.071*sin(MillPhase*206+.24*sin(MillPhase*5))+.04*sin(MillPhase*414)
   +.19*Low+.105*Cut*High+Hit*(.18*sin(MillPhase*618)+.19*High);
  if(DeskMode){
   Intake32+=.000121*(FMath::Clamp(Work32.air*.103,0.,1.4)-Intake32);
   double servo=FMath::Clamp(FMath::Abs(Work32.speed)*.29,0.,1.);
   double warning=Work32.seal?.045*FMath::Square(.5+.5*cos(Time*9.1)):0.;
   Out+=Intake32*(1.21*Low+.051*High)+servo*(.066*sin(927*MillPhase)+.13*High)
    +warning*sin(2531.*MillPhase)+.014*Work32.load*sin(287.*MillPhase);
  }
  if(FieldMode){
   double tremor=.24*sin(175.3*MillPhase+.52*sin(37.8*MillPhase))+.18*sin(213.7*MillPhase);
   Out+=Alert31*(tremor+.58*Low)+SlideGain*(.99*Low+.16*High+.048*Noise);
  }
  if(Attack>0&&Attack<33){
   double rumble=FMath::SmoothStep(0.,11.,Attack)*(1-FMath::SmoothStep(22.,33.,Attack));
   Out+=rumble*(.115*sin(221*MillPhase+5*sin(6*MillPhase))+.053*sin(442*MillPhase)+.97*Low+.065*High);
  }
  if(Thud>.0001){
   Thud*=.99978;
   Out+=Thud*(.16*sin(417*MillPhase+Thud*13)+.085*sin(765*MillPhase)+.43*Low);
  }
  if(Clang>.0001){
   Clang*=.99968;
   Out+=Clang*(.16*sin(1710*MillPhase)+.092*sin(3535*MillPhase)+.23*High);
  }
  if(Attack>4&&Attack<13.7){
   double pulse=FMath::Frac((Attack-4)*1.48);
   double alarmLevel=FMath::SmoothStep(0.,.07,pulse)*(1-FMath::SmoothStep(.38,.47,pulse));
   Alarm+=UE_DOUBLE_TWO_PI*(pulse<.25?467.:593.)/Rate;
   Out+=alarmLevel*(.035+.057*Load)*sin(Alarm);
  }
  Out+=MillNoise*Churn*(1-.65*Seat);
  // Scattered early reflections and a damped return inside the two chambers.
  Out+=CascadeAudio*(.087*Noise+.18*High+.092*Low);
  double tail=.26*EchoLine[(EchoCursor+8192-1417)&8191]+.19*EchoLine[(EchoCursor+8192-2281)&8191]
             +.15*EchoLine[(EchoCursor+8192-3539)&8191]+.12*EchoLine[(EchoCursor+8192-5791)&8191];
  EchoLine[EchoCursor]=shelter*(Out+.83*tail);
  EchoCursor=(EchoCursor+1)&8191;
  Out+=shelter*tail;
  if(Deep39&&Echo39.Num()){
   const double reverb39=.34*Echo39[(EchoIndex39+8192-3271)&8191]+.27*Echo39[(EchoIndex39+8192-7333)&8191];
   Echo39[EchoIndex39]=FMath::Clamp(Out+reverb39,-.86,.86);
   EchoIndex39=(EchoIndex39+1)&8191;
   Out+=reverb39;
  }
  Value=Muted?0:int16(32767*FMath::Clamp(Out,-.82,.82));
 }
 if(Film){
  if(Frame>=0&&Frame<MovieFrames())FilmAudio.Append(reinterpret_cast<const uint8*>(Pcm.GetData()),Needed*2);
  return;
 }
 EngineWave->QueueAudio(reinterpret_cast<const uint8*>(Pcm.GetData()),Needed*2);
}
