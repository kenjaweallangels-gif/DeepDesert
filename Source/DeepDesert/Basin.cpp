#include "Basin.h"
#include "Summit39.h"
#include "Mesa40.h"
#include "Async/ParallelFor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "ImageUtils.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif
#include "Components/TextRenderComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "AudioMixerBlueprintLibrary.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, DeepDesert, "DeepDesert");
using V=FVector;
using R=FRotator;
using C=FLinearColor;
#include "Erg.h"
#include "Shoulder.h"
namespace {
const Mesa40::Range& Outer40(){
 static const Mesa40::Range land;
 return land;
}
const Erg::Field& Terrain(){
 static const Erg::Field field=[](){Erg::Field f;f.build(InnerBasin);return f;}();
 return field;
}
const Summit39::Summit& HighSand39(){
 static const Summit39::Summit summit(Terrain());
 return summit;
}
double Sand(double X,double Y){
 if(X>190000.&&HighSand39().apron.inside(.01*X,.01*Y))return HighSand39().read(.01*X,.01*Y)*100.;
 double h=Shoulder::sample(Terrain(),.01*X,.01*Y)*100.;
 if((Y<-29100&&Y>-36000)||(X<0&&Y>52200&&Y<60400)){
  double dx=X-(X<0?-67200.:51200.),dy=Y>0?Y-56200:Y+32600;
  if(FMath::Abs(dx)<3600){
   double r=hypot(dx,dy);
   // Use a continuous gradient inside the fine landing meshes. The coarse
   // perimeter and the flat patch under the skids stay exactly in place.
   double border=FMath::Min(3600.-FMath::Abs(dx),Y>0?FMath::Min(Y-52200.,60400.-Y):FMath::Min(Y+36000.,-29100.-Y));
   double fade=FMath::SmoothStep(348.,572.,r)*FMath::SmoothStep(0.,680.,border);
   const auto& field=Terrain();
   double a=Erg::grid(.01*X),b=Erg::grid(.01*Y);int i=int(a),j=int(b);
   auto filtered=[&](double u,double v){
    int l=int(u),m=int(v);
    auto row=[&](int k){
     return Shoulder::cubic(field.value(l-1,k),field.value(l,k),field.value(l+1,k),field.value(l+2,k),u-l);
    };
    return Shoulder::cubic(row(m-1),row(m),row(m+1),row(m+2),v-m);
   };
   double smooth=100*filtered(a,b);
   double slope=hypot((filtered(a+.3,b)-filtered(a-.3,b))/(.6*(field.pos[i+1]-field.pos[i])),
                      (filtered(a,b+.3)-filtered(a,b-.3))/(.6*(field.pos[j+1]-field.pos[j])));
   double loose=1.-FMath::SmoothStep(.14,.46,slope);
   double grain=FMath::PerlinNoise2D(FVector2D(.004*X,.006*Y));
   double sheet=FMath::PerlinNoise2D(FVector2D(.0018*dx,.0037*dy));
   h+=fade*(smooth-h+FMath::SmoothStep(510.,1012.,r)*loose*(4.2*grain+12.6*sheet));
  }
 }
 return h;
}
}
#include "Saltation.h"
#include "Hollow.inl"
#include "Leeward.inl"
#include "Fissure.inl"
#include "Draft.inl"
#include "Trail.inl"
#include "Rockfall.inl"
#include "Gallery30.inl"
#include "Water30.inl"
#include "Marshal32.inl"
#include "Caves39.inl"
#include "SandBed.inl"
#include "Tailings.inl"
#include "Weather.inl"
#include "WingFlow.inl"
#include "Transect.inl"
#include "Spall35.inl"
#include "Relief37.inl"
#include "Sky39.inl"
#include "Survey39.inl"
#include "Window33.inl"
#include "Shelf34.inl"
#include "Drift36.inl"
#include "Crescent.inl"
#include "Suspension.inl"
#include "Passage.inl"
#include "Sirocco.inl"
#include "Crest.inl"
#include "Breach.inl"
#include "Failure31.inl"
#include "Subsidence.inl"
#include "Contact.inl"
#include "SheetMetal.inl"
#include "Hoist.inl"
ABasinMode::ABasinMode(){DefaultPawnClass=ABasinPilot::StaticClass();HUDClass=ADesertGuide::StaticClass();}
ABasinPilot::ABasinPilot(){
 PrimaryActorTick.bCanEverTick=true;
 SetRootComponent(CreateDefaultSubobject<USceneComponent>("Site"));
 Eye=CreateDefaultSubobject<UCameraComponent>("Lens");
 Eye->SetupAttachment(RootComponent);
 Eye->SetFieldOfView(71);
 Ship=CreateDefaultSubobject<USceneComponent>("Skimmer");
 Rig=CreateDefaultSubobject<USceneComponent>("Mill");
 Ship->SetupAttachment(RootComponent);
 Rig->SetupAttachment(RootComponent);
}
void ABasinPilot::BuildWorld(){
 auto Add=[&]<typename T>(USceneComponent* Parent){
  auto* M=NewObject<T>(this);
  M->SetupAttachment(Parent);
  M->SetMobility(EComponentMobility::Movable);
  M->RegisterComponent();
  return M;
 };
 Sun=Add.operator()<UDirectionalLightComponent>(RootComponent);
 Sun->SetWorldRotation(R(-36,13,0));
 Sun->SetIntensity(5.1);
 Sun->SetLightColor(C(1,.97,.92));
 Sun->SetAtmosphereSunLight(true);
 Sun->SetDynamicShadowDistanceMovableLight(63000);
 Sun->SetDynamicShadowCascades(4);
 Sun->SetCascadeDistributionExponent(3.2f);
 Sun->SetShadowSlopeBias(.79f);
 Add.operator()<USkyAtmosphereComponent>(RootComponent);
 Haze=Add.operator()<UExponentialHeightFogComponent>(RootComponent);
 Haze->SetFogHeightFalloff(.12);
 Haze->SetStartDistance(350);
 Haze->SetFogInscatteringColor(C(.43,.544,.68));
 SkyFill=Add.operator()<USkyLightComponent>(RootComponent);
 SkyFill->SetIntensity(.47);
 SkyFill->RecaptureSky();
 #include "Dome39.inl"
 auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
 auto Paint=[&](C Tint){
  auto* M=UMaterialInstanceDynamic::Create(Base,this);
  M->SetVectorParameterValue("Color",Tint);
  return M;
 };
 auto* Ground=Add.operator()<UProceduralMeshComponent>(RootComponent);
 TArray<V> P,N;
 TArray<int32> I;
 #include "BasinTerrain.inl"
 #include "Scarp.inl"
 #include "Horizon.inl"
 #include "Escarpment40.inl"
 ColumnMesh=Add.operator()<UProceduralMeshComponent>(RootComponent);
 ColumnMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 ColumnMesh->SetCastShadow(false);
 ColumnMesh->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Silt16.Silt16")));
 auto* Box=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
 auto* Orb=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
 auto* Tire=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
 auto* Iron=Paint(C(.065,.067,.071)); auto* Brass=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Enamel.Enamel"));
 auto* Bone=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Dentine.Dentine")); auto* Glass=Paint(C(.015,.056,.076));

 auto Part=[&](USceneComponent* Parent,UStaticMesh* Geo,UMaterialInterface* Mat,V At,V Size,R Rot=R::ZeroRotator){
  auto* M=Add.operator()<UStaticMeshComponent>(Parent);
  M->SetStaticMesh(Geo); M->SetMaterial(0,Mat);
  M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  M->SetRelativeLocationAndRotation(At,Rot); M->SetRelativeScale3D(Size*.01);
  return M;
 };
 FRandomStream Gen(193);
 // A single mesh for eroded, terraced sandstone outcrops.
 P.Reset(); N.Reset(); I.Reset();
 auto Face=[&](V A,V B,V D){
  int k=P.Num();
  V Normal=V::CrossProduct(B-A,D-A).GetSafeNormal();
  P.Append({A,B,D}); N.Append({Normal,Normal,Normal}); I.Append({k,k+2,k+1});
 };
 #include "Massifs.inl"
 #include "Aprons.inl"
 // Coarse fragments settle in sparse bands around the landing site.
 for(int j=0;j<1900;j++){
  double x=Gen.FRandRange(-4900,4900),y=Gen.FRandRange(-4800,4800);
  double belt=sin(x*.004+y*.002+cos(y*.003))+cos(y*.006);
  if(belt<.42||hypot(x,y)<560)continue;
  double r=1+pow(Gen.FRand(),4)*14;
  V O(x,y,Sand(x,y)-r*.21),H=O+V(-.12*r,.1*r,.73*r);
  V K[6];
  for(int m=0;m<6;m++){
   double a=PI*m/3;
   K[m]=O+V(cos(a)*1.3,sin(a)*.75,Gen.FRandRange(.04,.44))*r;
  }
  for(int m=0;m<6;m++){
   V A=K[m],B=K[(m+1)%6];
   Face(A,B,H); Face(B,A,O-V(0,0,r));
  }
 }
 #include "Scree.inl"
 Ground->CreateMeshSection(1,P,I,N,{},TArray<FColor>(),{},false);
 Ground->SetMaterial(1,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M42_Stone19.M42_Stone19")));
 #include "Airframe.inl"
 #include "Cabin.inl"
 #include "Arch.inl"
 #include "Vault.inl"
 #include "Mast.inl"
 #include "Ventworks.inl"
 RidgeMesh=Add.operator()<UProceduralMeshComponent>(RootComponent);
 RidgeMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 RidgeHaze=Add.operator()<UProceduralMeshComponent>(RootComponent);
 RidgeHaze->SetCastShadow(false);
 RidgeHaze->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 RidgeHaze->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Silt16.Silt16")));
 Ridge.build(Sand);DrawBrink(true,-1,0);
 // Gravel stays embedded as the surrounding fines erode or cover it.
 P.Reset();I.Reset();N.Reset();
 FRandomStream lag(2713);
 for(int j=0;j<4600;j++){
  double u=lag.FRandRange(-877,27),v=lag.FRandRange(-520,520);
  if(FMath::Abs(v)<19)continue;
  double patch=FMath::PerlinNoise2D(FVector2D(u*.019,v*.048));
  if(patch<.27||(FMath::Abs(v)<42&&patch<.52))continue;
  V p(Brink::cx+u,Brink::cy+v,0);
  double size=.14+pow(lag.FRand(),6)*FMath::Clamp((FMath::Abs(v)-18)*.012,.21,4.2);
  p.Z=Ridge.read(p.X,p.Y)-size*.063;
  int32 first=P.Num();
  rubble(p,size);GravelSites.Add(Shingle{p,first,P.Num()});
 }
 Gravel=Add.operator()<UProceduralMeshComponent>(RootComponent);
 Gravel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 StoneShape=StonePose=P;StoneNormals=N;
 Gravel->CreateMeshSection(0,P,I,N,{},TArray<FColor>(),{},false);
 Gravel->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M42_Stone19.M42_Stone19")));
 TrackBed=Add.operator()<UProceduralMeshComponent>(RootComponent);
 TrackBed->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 #include "Mill.inl"
 #include "Maw.inl"
 #include "Station31.inl"
 #include "Carrier.inl"
}
void ABasinPilot::BeginPlay(){
 Super::BeginPlay();
 SetActorTransform(FTransform::Identity);
 LoadTransfer37();
 StartAtShelf37=FParse::Param(FCommandLine::Get(),TEXT("Field37"));
 Survey37=FParse::Param(FCommandLine::Get(),TEXT("Survey37"));
 if(Survey37){
  PhotoStride37=30;
  FParse::Value(FCommandLine::Get(),TEXT("SampleStride="),PhotoStride37);
  PhotoStride37=FMath::Clamp(PhotoStride37,1,120);
 }
 SunLock39=FParse::Value(FCommandLine::Get(),TEXT("Sun37="),Weather37)&&
  (FParse::Param(FCommandLine::Get(),TEXT("DriftFilm"))||FParse::Param(FCommandLine::Get(),TEXT("ShelfFilm"))||
   FParse::Param(FCommandLine::Get(),TEXT("SpallFilm"))||StartAtShelf37);
 Atlas39=FParse::Param(FCommandLine::Get(),TEXT("Atlas39"));
 AtRidge39=FParse::Param(FCommandLine::Get(),TEXT("Dunes39"));
 if(AtRidge39)Hour39=17.32;
 float hour39=8.35;
 if(FParse::Value(FCommandLine::Get(),TEXT("Hour39="),hour39)){Rate39=0;SetHour39(hour39);}
 if(FParse::Param(FCommandLine::Get(),TEXT("Fast39")))Rate39=2;
 Weather37=FMath::Clamp(Weather37,0,2);
 BuildWorld();
 Transfer37.Empty();
 Pos=V(1370,-1660,0); Craft=V(0,0,172); Velocity=V(0);
 Heading=132; Pitch=0; Ship->SetWorldRotation(R::ZeroRotator);
 Test=FParse::Param(FCommandLine::Get(),TEXT("BasinTest"));
 EngineWave=NewObject<USoundWaveProcedural>(this);
 EngineWave->SetSampleRate(48000);
 EngineWave->NumChannels=1;
 EngineWave->Duration=INDEFINITELY_LOOPING_DURATION;
 MillFilm=FParse::Param(FCommandLine::Get(),TEXT("MillFilm"));
 DriftFilm=FParse::Param(FCommandLine::Get(),TEXT("DriftFilm"));
 SpallFilm=FParse::Param(FCommandLine::Get(),TEXT("SpallFilm"));
 ShelfFilm=FParse::Param(FCommandLine::Get(),TEXT("ShelfFilm"));
 WindowFilm=FParse::Param(FCommandLine::Get(),TEXT("WindowFilm"));
 DispatchFilm=FParse::Param(FCommandLine::Get(),TEXT("DispatchFilm"));
 FParse::Value(FCommandLine::Get(),TEXT("FaultHz="),FaultHz);
 if(FaultHz<15||FaultHz>144)FaultHz=0;
 FaultFilm=FParse::Param(FCommandLine::Get(),TEXT("FaultFilm"));
 CisternFilm=FParse::Param(FCommandLine::Get(),TEXT("CisternFilm"));
 CrescentFilm=FParse::Param(FCommandLine::Get(),TEXT("CrescentFilm"));
 LeewardFilm=FParse::Param(FCommandLine::Get(),TEXT("LeewardFilm"));
 DraftFilm=FParse::Param(FCommandLine::Get(),TEXT("DraftFilm"));
 DefileFilm=FParse::Param(FCommandLine::Get(),TEXT("DefileFilm"));
 TailingsFilm=FParse::Param(FCommandLine::Get(),TEXT("TailingsFilm"));
 SiroccoFilm=FParse::Param(FCommandLine::Get(),TEXT("SiroccoFilm"));
 RimProbe=FParse::Param(FCommandLine::Get(),TEXT("RimProbe"));
 PassageFilm=FParse::Param(FCommandLine::Get(),TEXT("PassageFilm"));
 FissureFilm=FParse::Param(FCommandLine::Get(),TEXT("FissureFilm"));
 BrinkFilm=FParse::Param(FCommandLine::Get(),TEXT("BrinkFilm"));
 ErgFilm=FParse::Param(FCommandLine::Get(),TEXT("ErgFilm"));
 HollowFilm=FParse::Param(FCommandLine::Get(),TEXT("HollowFilm"));
 ContactFilm=FParse::Param(FCommandLine::Get(),TEXT("ContactFilm"));
 WindFilm=FParse::Param(FCommandLine::Get(),TEXT("WindFilm"));
 GorgeFilm=FParse::Param(FCommandLine::Get(),TEXT("GorgeFilm"));
 LiftFilm=FParse::Param(FCommandLine::Get(),TEXT("LiftFilm"));
 WormFilm=FParse::Param(FCommandLine::Get(),TEXT("WormFilm"));
 Film=FParse::Param(FCommandLine::Get(),TEXT("DesertFilm"));
#if WITH_EDITOR
 // First-run material compilation must finish before the camera pass starts.
 if(Film||Test)FAssetCompilingManager::Get().FinishAllCompilation();
#endif
 if(Film&&FParse::Param(FCommandLine::Get(),TEXT("QuickCapture"))){
  // Use the viewport buffer directly, retaining lossless stills for the gallery.
  UGameViewportClient::OnScreenshotCaptured().AddWeakLambda(this,
   [this](int32 W,int32 H,const TArray<FColor>& Pixels){
    const int32 ShotIndex=Frame-1;
    if(WindFilm&&ShotIndex>=0&&ShotIndex%120==0)FFileHelper::SaveArrayToFile(FilmAudio,*(FPaths::ProjectSavedDir()/TEXT("Wind17/checkpoint.pcm")));
    if(GorgeFilm&&ShotIndex>=0&&ShotIndex%120==0)FFileHelper::SaveArrayToFile(FilmAudio,*(FPaths::ProjectSavedDir()/TEXT("Gorge16/checkpoint.pcm")));
    if(WormFilm&&ShotIndex>=0&&ShotIndex%90==0)FFileHelper::SaveArrayToFile(FilmAudio,*(FPaths::ProjectSavedDir()/TEXT("Worm13/checkpoint.pcm")));
    if((HollowFilm||ErgFilm)&&ShotIndex==-5){
     FImageView Reference(Pixels.GetData(),W,H);
     FImageUtils::SaveImageByExtension(*(FPaths::ProjectSavedDir()/(ErgFilm?TEXT("Erg20/matched.png"):TEXT("Hollow19/matched.png"))),Reference);
    }
    if(RimProbe){
     if(ShotIndex==305){
      FImageView sample(Pixels.GetData(),W,H);
      FImageUtils::SaveImageByExtension(*(FPaths::ProjectSavedDir()/TEXT("Rim24.png")),sample);
      FPlatformMisc::RequestExit(false);
     }
     return;
    }
    if(ShotIndex<0||ShotIndex>=MovieFrames())return;
    if(Survey37){
     FString path=FPaths::ProjectSavedDir()/TEXT("Survey37")/FString::Printf(TEXT("f%05d.jpg"),ShotIndex);
     FImageView sample(Pixels.GetData(),W,H);
     if(!FImageUtils::SaveImageByExtension(*path,sample,96))UE_LOG(LogTemp,Error,TEXT("SURVEY37 write failed"));
     return;
    }
    const FString Root=FPaths::ProjectSavedDir()/(DriftFilm?TEXT("Drift36"):SpallFilm?TEXT("Spall35"):ShelfFilm?TEXT("Shelf34"):WindowFilm?TEXT("Window33"):DispatchFilm?TEXT("Dispatch32"):FaultFilm?TEXT("Fault31"):CisternFilm?TEXT("Cistern30"):CrescentFilm?TEXT("Crescent29"):LeewardFilm?TEXT("Leeward28"):DraftFilm?TEXT("Draft27"):DefileFilm?TEXT("Defile26"):TailingsFilm?TEXT("Tailings25"):SiroccoFilm?TEXT("Sirocco24"):PassageFilm?TEXT("Passage23"):FissureFilm?TEXT("Fissure22"):BrinkFilm?TEXT("Brink21"):ErgFilm?TEXT("Erg20"):HollowFilm?TEXT("Hollow19"):ContactFilm?TEXT("Contact18"):WindFilm?TEXT("Wind17"):GorgeFilm?TEXT("Gorge16"):LiftFilm?TEXT("Lift15"):WormFilm?TEXT("Worm13"):MillFilm?TEXT("Mill08"):TEXT("Flight08"))/FString::Printf(TEXT("f%05d"),ShotIndex);
    FImageView Scene(Pixels.GetData(),W,H);
    if(!FImageUtils::SaveImageByExtension(*(Root+TEXT(".jpg")),Scene,98))
      UE_LOG(LogTemp,Error,TEXT("Frame write failed %d"),ShotIndex);
    switch(ShotIndex){
     case 124: case 189: case 521: case 695: case 846: case 1126:
      FImageUtils::SaveImageByExtension(*(Root+TEXT(".png")),Scene);
      break;
    }
   });
 }
 Mix(0);
 auto* MotorAudio=NewObject<UAudioComponent>(this);
 MotorAudio->bAutoActivate=false;
 MotorAudio->bAllowSpatialization=false;
 MotorAudio->SetSound(EngineWave);
 MotorAudio->RegisterComponent();
 if(!Film)MotorAudio->Play();
 if(Test)UAudioMixerBlueprintLibrary::StartRecordingOutput(this,25);
 UE_LOG(LogTemp,Display,TEXT("Basin ready: %d wings, %d drums"),Wings.Num(),Drums.Num());
}
void ABasinPilot::Tick(float Dt){
 Super::Tick(Dt);
 auto* PC=Cast<APlayerController>(GetController());
 if(!PC)return;
 double D=FaultHz?1./FaultHz:FMath::Min(.08,double(Dt));
 if(Director&&Attack>=14.5&&Attack<17.5)D*=.5;
 Time+=D;
 if(Film){
  D=1./30; Time=Frame*D;
  // Half speed on contact, with two distinct physics samples per source frame.
  if(WormFilm&&Frame>585){
   Time-=FMath::Min(180,Frame-585)/60.;
   if(Frame<=765)D=1./60;
  }
 }
 auto Key=[&](FKey K){
  if(Deep39&&(K==EKeys::J||K==EKeys::L||K==EKeys::E||K==EKeys::T||K==EKeys::B||K==EKeys::G||K==EKeys::H))return false;
  return PC->WasInputKeyJustPressed(K);
 };
 if(!Film&&Key(EKeys::F6))SetHour39(Ephemeris39::next(Hour39));
 if(!Film&&Key(EKeys::F7)){
  Rate39=(Rate39+1)%3;SunLock39=false;
  UE_LOG(LogTemp,Display,TEXT("SOL39 rate=%d"),Rate39);
 }
 if(!Film&&Key(EKeys::F8)){
  SunLock39=true;
  Weather37=(Weather37+1)%3;
  UE_LOG(LogTemp,Display,TEXT("SUN37 mode=%d"),Weather37);
 }
 if(!Film&&Key(EKeys::Tab)){
  HandbookOpen=!HandbookOpen;
  UE_LOG(LogTemp,Display,TEXT("GUIDE open=%d t=%.3f"),int(HandbookOpen),Time);
 }
 auto Axis=[&](FKey A,FKey B){return int(PC->IsInputKeyDown(A))-int(PC->IsInputKeyDown(B));};
 if(LiftTime>=0)LiftTime+=D;
 auto resetWorld=[&](){
  if(DeskMode){ClearStation();UE_LOG(LogTemp,Display,TEXT("DECK reset t=%.3f"),Time);}
  HasCrane=Relocated=false;Crane=HeavyLift::Crane{};
  if(FieldMode){FieldReset();UE_LOG(LogTemp,Display,TEXT("SURVEY reset t=%.3f"),Time);}
  ResetHall();
  ClearCrescent();Struts.reset();Touches=0;Knock=Hiss=LastApproach=0;
  if(WestTicks&&!HollowSteps&&PourTick<0)ShelterFloor(false,-1,0);
  StartWind();
  Extract=false;FanRPM=GateAngle=FlowRate=BladeTurn=Filtered=FanTone=FanGain=0;
  if(BreakClock>=0)PrepareBlocks();
  GuardFrames=0;Breeze=BrinkLight=false;GustCarry=GustClock=GustGain=CrestSound=0;GustSpeed=.16;
  if(Ridge.steps||Ridge.elapsed>0){Ridge.reset();DrawBrink(false,-1,0);}
  ErgLight=false;
  if(HollowSteps||PourTick>=0){SetPour(false);HollowSteps=0;ShelterFloor(false,-1,0);}
  if(StepCount||Settled||FallElapsed>0||CarriedSand>0||Trail::inside(Pos))ClearTrail();
  FrontActive=false;FrontClock=0;
  LiftTime=-1;LiftCamera=false;LiftEmit=LiftAngle=Carried=0;Dawn=false;
  PausedMill=false;Station=0;Chaff=0;CutSand(14000,true);
  Pos=V(1370,-1660,0); Craft=V(0,0,172); Velocity=V(0);
  Heading=132; Pitch=0; Ship->SetWorldRotation(R::ZeroRotator); Attack=-1; Travel=0; Dust=false; Flying=false; View=0; Storm=Rotor=Retraction=Emit=0; Clouds.Reset();
 };
 if(!Film&&!Flying){
  if(Deep39&&(Key(EKeys::End)||Key(EKeys::Three)||Key(EKeys::Four)||Key(EKeys::Seven)||Key(EKeys::Zero)
   ||Key(EKeys::Home)||Key(EKeys::F)||Key(EKeys::P)||Key(EKeys::O)||Key(EKeys::Q)||Key(EKeys::X)
   ||Key(EKeys::U)||Key(EKeys::N)||Key(EKeys::R))){
   Deep39=false;Tunnels39->SetVisibility(false,true);
   Pos=Return39;Heading=ReturnYaw39;Pitch=ReturnPitch39;
   if(ReturnHall39&&Key(EKeys::End)){
    IsHall=true;WaterHall->SetVisibility(true,true);
   }else if(ReturnHall39){Pos=Home30;Heading=HomeYaw30;Pitch=HomePitch30;}
   UE_LOG(LogTemp,Display,TEXT("KARST39 exit"));
  }else if(Key(EKeys::End)){
   if(DeskMode||FieldMode)resetWorld();
   Return39=Pos;ReturnYaw39=Heading;ReturnPitch39=Pitch;ReturnHall39=IsHall;
   if(IsHall){IsHall=false;WaterHall->SetVisibility(false,true);}
   StartAtShelf37=AtRidge39=Low36=LiftCamera=Director=false;Station=0;Inspect36=0;
   CutCaves39();Tunnels39->SetVisibility(true,true);
   Echo39.Init(0.f,8192);EchoIndex39=0;
   Deep39=Torch39=true;Pos=Karst39::Origin+V(0,0,175);
   Pos.Z=FloorAt(Pos)+175;Heading=0;Pitch=-5;Travelled=0;
   UE_LOG(LogTemp,Display,TEXT("KARST39 entry"));
  }
  if(Deep39&&Key(EKeys::Six)){
   Torch39=!Torch39;
   UE_LOG(LogTemp,Display,TEXT("KARST39 torch=%d"),int(Torch39));
  }
 }
 // Leave the active machinery scenario before switching locations.
 // Otherwise the old walking limits, light and duplicate number keys remain.
 if(!Film&&!Flying&&(DeskMode||FieldMode)&&(
    Key(EKeys::F)||Key(EKeys::P)||Key(EKeys::O)||Key(EKeys::Four)||Key(EKeys::Three)
    ||Key(EKeys::Q)||Key(EKeys::X)||Key(EKeys::U)||Key(EKeys::N)))resetWorld();
 if(!Film&&Key(EKeys::K)){Dawn=!Dawn;SetHour39(Dawn?5.94:8.35);}
 if(!Film&&!Flying&&(AtRidge39||Key(EKeys::Home))){
  resetWorld();AtRidge39=StartAtShelf37=false;
  Pos=V(204550,50000,0);Pos.Z=FloorAt(Pos)+175;
  Heading=-9.;Pitch=-4.;Travelled=0;SunLock39=false;
  Craft=V(203120,49810,0);Craft.Z=FloorAt(Craft)+172;
  UE_LOG(LogTemp,Display,TEXT("SEA39 entry z=%.2f"),Pos.Z);
 }
 if(!DeskMode&&!Film&&Attack<0&&Key(EKeys::L)){
  if(LiftTime<0){LiftTime=0;LiftCamera=!Flying;}
  else if(!Flying)LiftCamera=!LiftCamera;
 }
 if(Key(EKeys::E)||Key(EKeys::G)||Key(EKeys::F))LiftCamera=false;
 if(!DeskMode&&!Film&&!Flying&&LiftTime<0&&Key(EKeys::J)){
  Director=!Director;
  if(Director&&Attack<0)Attack=0;
 }
 if(Director&&(Attack>=34||Key(EKeys::G)||Key(EKeys::F)||Key(EKeys::E)||Key(EKeys::R)))Director=false;
 if(Key(EKeys::C)&&Flying) View=(View+1)%4;
 if(Key(EKeys::V)&&Flying) View=View==3?0:3;
 if(Key(EKeys::M)) Muted=!Muted;
 if(Test)View=(Time>7&&Time<11)?3:0;
 if(Key(EKeys::F9))FScreenshotRequest::RequestScreenshot(false);
 float dx,dy; PC->GetInputMouseDelta(dx,dy);
 Heading+=dx*2.15+Axis(EKeys::Right,EKeys::Left)*D*70;
 Pitch=FMath::Clamp(Pitch+dy*2.15+Axis(EKeys::Up,EKeys::Down)*D*52,-75.,75.);
 V F=R(0,Heading,0).Vector(),Side=R(0,Heading+90,0).Vector();
 double Lift=Axis(EKeys::SpaceBar,EKeys::LeftControl);
 if(Test&&Time>3&&Time<6)Lift=1;
 if(Test&&Time>12.1&&Time<17)Lift=-1;
 if(Test&&Time>3){Heading=12; Pitch=-5; F=R(0,Heading,0).Vector(); Side=R(0,Heading+90,0).Vector();}
 if(Key(EKeys::B)||(Test&&Time>12.3&&Time<13))Dust=Test||!Dust;
 if((!DeskMode&&Key(EKeys::T)&&LiftTime<0&&Attack<0)||(Test&&Time>5&&Attack<0))Attack=0;
 if(!DeskMode&&Key(EKeys::H))PausedMill=!PausedMill;
 if(Key(EKeys::G)&&!Flying&&!DeskMode)Station=(Station+1)%6;
 if(Key(EKeys::F)&&!Flying){
  Station=0; Pos=Rig->GetComponentLocation()+V(-2900,-1320,0); Heading=0;Pitch=-10;
 }
 if(!Film&&!Flying&&Key(EKeys::P)){
  Station=0;LiftCamera=Director=false;Heading=0;Pitch=-13;
  Pos=V(Trail::Start,0,0);Travelled=0;Dawn=true;
  UE_LOG(LogTemp,Display,TEXT("TRAIL entry t=%.3f"),Time);
 }
 if(!Film&&!Flying&&Key(EKeys::O)){
  Station=0;LiftCamera=Director=false;Heading=0;Pitch=-7;Dawn=false;Dust=false;
  Pos=V(-3660,Hollow::Cy,0);Travelled=0;
  UE_LOG(LogTemp,Display,TEXT("HOLLOW entry t=%.3f"),Time);
 }
 if(!Film&&(Key(EKeys::R)||Key(EKeys::N)||Key(EKeys::U)||Key(EKeys::O)||Key(EKeys::P)||Key(EKeys::K)))PassLight=false;
 if(!Film&&(Key(EKeys::R)||Key(EKeys::X)||Key(EKeys::N)||Key(EKeys::U)||Key(EKeys::O)||Key(EKeys::P)||Key(EKeys::K))){
  WestLight=WhirlOn=false;WhirlStrength=WhirlClock=0;
 }
 if((!Film&&!Flying&&Key(EKeys::Q))||(SiroccoFilm&&Frame==-45)){
  Station=0;LiftCamera=Director=ErgLight=BrinkLight=Dust=Dawn=false;PassLight=WestLight=true;
  Craft=V(51200,-32600,172+Sand(51200,-32600));Velocity=V(0);
  Pos=Craft+V(1210,1060,0);Ship->SetWorldRotation(R(0,180,0));
  Rotor=Retraction=0;Struts.reset();Touches=0;Knock=Hiss=LastApproach=0;View=0;Heading=-139;Pitch=-6;
  WhirlSource=V(-11700,-26900,0);WhirlClock=WhirlStrength=0;WhirlOn=true;
  UE_LOG(LogTemp,Display,TEXT("SIROCCO arrival t=%.3f"),Time);
 }
 if(!Film&&Key(EKeys::Z)){
  WhirlOn=!WhirlOn;
  if(WhirlOn){
   WhirlClock=0;
   V actor=Flying?Craft:Pos;
   WhirlSource=actor+R(0,Heading,0).Vector()*18400.-V(4110,-2380,0);
  }
  UE_LOG(LogTemp,Display,TEXT("VORTEX on=%d"),int(WhirlOn));
 }
 if((!Film&&!Flying&&Key(EKeys::X))||(PassageFilm&&Frame==-45)){
  Station=0;LiftCamera=Director=ErgLight=BrinkLight=Dust=Dawn=false;PassLight=true;
  Craft=V(-67200,-32600,172+Sand(-67200,-32600));Velocity=V(0);
  Pos=Craft+V(1140,-1270,0);Ship->SetWorldRotation(R(0,90,0));
  Rotor=Retraction=0;Struts.reset();Touches=0;Knock=Hiss=LastApproach=0;View=0;Heading=132;Pitch=-6;
  UE_LOG(LogTemp,Display,TEXT("PASS arrival t=%.3f"),Time);
 }
 if((!Film&&!Flying&&Key(EKeys::Three))||(CrescentFilm&&Frame==-45)){
  Station=0;LiftCamera=Director=ErgLight=BrinkLight=Dust=Dawn=PassLight=WestLight=WhirlOn=false;
  Craft=V(Barchan::launch,Barchan::mid,0);Craft.Z=172+FloorAt(Craft);
  Pos=Craft+V(-1280,-1100,0);Velocity=V(0);Ship->SetWorldRotation(R::ZeroRotator);
  Rotor=Retraction=0;Struts.reset();Touches=0;Knock=Hiss=LastApproach=0;View=0;Heading=41;Pitch=-7;
  UE_LOG(LogTemp,Display,TEXT("CRESCENT arrival t=%.3f"),Time);
 }
 if(((SpallFilm||ShelfFilm||DriftFilm)&&Frame==-45)||(!Film&&!Flying&&(StartAtShelf37||(Key(EKeys::Six)&&Barchan::inside(Pos.X,Pos.Y))))){
  StartAtShelf37=false;
  ClearCrescent();
  Pos=V(Shelf34::mx-904,Shelf34::my,0);Pos.Z=FloorAt(Pos)+175;
  Heading=0;Pitch=-8;Station=0;Director=LiftCamera=Dawn=Dust=false;
  Craft=V(Barchan::launch,Barchan::mid,0);Craft.Z=172+FloorAt(Craft);
  Ship->SetWorldRotation(R::ZeroRotator);Velocity=V(0);
  if(DriftFilm)PrepareDrift();
  UE_LOG(LogTemp,Display,TEXT("SHELF entry t=%.3f"),Time);
 }
 if(!Film&&!Flying&&Key(EKeys::V)&&Shelf34::nearby(Pos.X,Pos.Y)){
  Low36=!Low36;
  UE_LOG(LogTemp,Display,TEXT("DRIFT inspect=%d t=%.3f"),int(Low36),Time);
 }
 if(Low36&&(Flying||!Shelf34::nearby(Pos.X,Pos.Y)))Low36=false;
 if(!Film&&!Flying&&Key(EKeys::Five)&&Shelf34::nearby(Pos.X,Pos.Y)&&Blocks35.elapsed<0){
  Blocks35.release();
  UE_LOG(LogTemp,Display,TEXT("SPALL start t=%.3f"),Time);
 }
 if((WindowFilm&&Frame==-45)||(!Film&&!Flying&&Key(EKeys::Two)&&Barchan::inside(Pos.X,Pos.Y))){
  Talus.reset();Walk33=Sound33=0;CrescentGust=false;
  Pos=V(Sill33::cx-928,Sill33::cy-99,0);Pos.Z=FloorAt(Pos)+175;
  Heading=0;Pitch=7;Station=0;Director=LiftCamera=Dawn=Dust=false;
  Craft=V(Barchan::launch,Barchan::mid,0);Craft.Z=172+FloorAt(Craft);
  Ship->SetWorldRotation(R::ZeroRotator);Velocity=V(0);
  UE_LOG(LogTemp,Display,TEXT("WINDOW entry t=%.3f"),Time);
 }
 if(!Film&&!Flying&&Key(EKeys::Five)&&Sill33::nearSite(Pos.X,Pos.Y)&&!Shelf34::nearby(Pos.X,Pos.Y)&&Talus.supplied<Sill33::Bed::capacity-1.e-8){
  Talus.open=!Talus.open;
  UE_LOG(LogTemp,Display,TEXT("WINDOW release=%d t=%.3f"),int(Talus.open),Time);
 }
 if(!Film&&Key(EKeys::One)&&Barchan::inside((Flying?Craft:Pos).X,(Flying?Craft:Pos).Y)){
  CrescentGust=!CrescentGust;
  UE_LOG(LogTemp,Display,TEXT("CRESCENT gust=%d t=%.3f"),int(CrescentGust),Time);
 }
 if((!Film&&!Flying&&Key(EKeys::N))||(ErgFilm&&Frame==-45)){
  Station=0;LiftCamera=Director=false;Heading=0;Pitch=-6;Dust=false;Dawn=false;ErgLight=true;
  Craft=V(-67200,-32600,172+Sand(-67200,-32600));Velocity=V(0);
  Pos=Craft+V(-1270,-1140,0);Ship->SetWorldRotation(R::ZeroRotator);
  Rotor=Retraction=0;Struts.reset();Touches=0;Knock=Hiss=LastApproach=0;View=0;
  if(!Film)Heading=42;
  UE_LOG(LogTemp,Display,TEXT("RIDGE arrival t=%.3f"),Time);
 }
 if(!Film&&(Key(EKeys::O)||Key(EKeys::F)||Key(EKeys::G)||Key(EKeys::P)||Key(EKeys::K)))ErgLight=false;
 if((!Film&&!Flying&&Key(EKeys::U))||(BrinkFilm&&Frame==-45)){
  Station=0;LiftCamera=Director=false;Dust=Dawn=ErgLight=false;
  Pos=V(Brink::cx-730,Brink::cy,0);Heading=0;Pitch=-10;Travelled=0;BrinkLight=true;
  UE_LOG(LogTemp,Display,TEXT("BRINK entry t=%.3f"),Time);
 }
 if(!Film&&Key(EKeys::Y)&&!Flying&&Brink::inside(Pos.X,Pos.Y)){
  Breeze=!Breeze;
  UE_LOG(LogTemp,Display,TEXT("BRINK breeze=%d"),int(Breeze));
 }
 if(!Film&&(Key(EKeys::P)||Key(EKeys::O)||Key(EKeys::N)||Key(EKeys::F)||Key(EKeys::G)||Key(EKeys::K)))BrinkLight=false;
 if((!Film&&!Flying&&Hollow::inside(Pos)&&Key(EKeys::I))||(FissureFilm&&Frame==480)||(DraftFilm&&Frame==420))SetPour(true);
 if((!Film&&!Flying&&Trail::inside(Pos)&&Key(EKeys::I))||(DefileFilm&&Frame==360)){
  if(BreakClock<0){
   BreakClock=0;
   UE_LOG(LogTemp,Display,TEXT("ROCK release t=%.3f pieces=%d"),Time,ScreeBlocks.Num());
  }
 }
 if((!Film&&!Flying&&Hollow::inside(Pos)&&Key(EKeys::Y))||(DraftFilm&&(Frame==282||Frame==870))){
  Extract=!Extract;
  UE_LOG(LogTemp,Display,TEXT("VENT switch=%d t=%.3f"),int(Extract),Time);
 }
 if(!Film&&!Flying&&Hollow::inside(Pos)){
  if(Key(EKeys::One))WestGust=!WestGust;
  if(Key(EKeys::Two))WestDir=-WestDir;
 }
 if((!Film&&!Flying&&Key(EKeys::Four))||(CisternFilm&&Frame==-45)){
  if(IsHall){
   Pos=Home30;Heading=HomeYaw30;Pitch=HomePitch30;
   IsHall=HandLamp=false;WaterHall->SetVisibility(false,true);
   UE_LOG(LogTemp,Display,TEXT("HALL exit t=%.3f"),Time);
  }else EnterHall();
 }
 if(IsHall&&(!Film&&Key(EKeys::Five))){
  Condensate.open=!Condensate.open;
  UE_LOG(LogTemp,Display,TEXT("HALL gate=%d t=%.3f"),int(Condensate.open),Time);
 }
 if(IsHall&&!Film&&Key(EKeys::Six)){
  HandLamp=!HandLamp;
  UE_LOG(LogTemp,Display,TEXT("HALL lamp=%d t=%.3f"),int(HandLamp),Time);
 }
 if(IsHall&&(Pos.Z>-4100||Station||Director||LiftCamera)){
  IsHall=HandLamp=false;WaterHall->SetVisibility(false,true);
 }
 bool surveyEntry=(!Film&&!Flying&&Key(EKeys::Seven))||(FaultHz&&FailureFrame==0);
 bool deskEntry=!Film&&!Flying&&Key(EKeys::Zero);
 if(Key(EKeys::R)||surveyEntry||deskEntry)resetWorld();
 if(surveyEntry||(FaultFilm&&Frame==-45))AtSurvey();
 if(deskEntry||(DispatchFilm&&Frame==-45))VisitStation();
 if(DeskMode&&!Film){
  if(Key(EKeys::Five)&&RackTime<0&&LiftTime<0){
   LiftTime=0;LiftCamera=false;
   UE_LOG(LogTemp,Display,TEXT("DECK dispatch t=%.3f"),Time);
  }
  if(Key(EKeys::Six)){
   VanesForced=!VanesForced;
   UE_LOG(LogTemp,Display,TEXT("DECK close=%d t=%.3f"),int(VanesForced),Time);
  }
  if(Key(EKeys::Eight)&&LiftTime>=0){
   RigObserver=!RigObserver;
   UE_LOG(LogTemp,Display,TEXT("DECK view=%d t=%.3f"),int(RigObserver),Time);
  }
  if(LiftTime<0||LiftTime>=41.9)RigObserver=false;
 }
 if(FaultHz&&FailureFrame==FaultHz*6)Attack=0;
 if(FieldMode&&!Film&&Key(EKeys::Eight)&&Attack<0&&LiftTime<0){
  Attack=0;UE_LOG(LogTemp,Display,TEXT("SURVEY trigger t=%.3f"),Time);
 }
 if(FieldMode&&!Film&&Key(EKeys::Nine)&&!Flying){
  if(Attack<0&&LiftTime<0)Attack=0;
  FieldView=!FieldView;
  UE_LOG(LogTemp,Display,TEXT("SURVEY watch=%d t=%.3f"),int(FieldView),Time);
 }
 if(FieldView&&(Key(EKeys::E)||Key(EKeys::G)||Key(EKeys::F)||Key(EKeys::J)||Key(EKeys::Four)||Key(EKeys::Three)||Attack>35.9))FieldView=false;
 if(Key(EKeys::E)||(Test&&Time>2.25&&!Flying&&Time<4)){
  if(!Flying&&V::Dist2D(Pos,Craft)<2300){
   Flying=true; Heading=Ship->GetComponentRotation().Yaw; Pitch=0;
   F=R(0,Heading,0).Vector(); Side=R(0,Heading+90,0).Vector();
  }
  else if(Flying&&Craft.Z-FloorAt(Craft)<190&&Velocity.Size()<180){
   Flying=false; View=0; Pos=Craft-Side*1150-F*500; Velocity=V(0);
  }
 }
 V Move=(F*Axis(EKeys::W,EKeys::S)+Side*Axis(EKeys::D,EKeys::A)).GetClampedToMaxSize(1);
 if(Test&&Time>6.6&&Time<9.0)Move=V(1,0,0);
 if(BrinkFilm){
  Flying=false;Heading=0;Pitch=-9;Dust=false;
  Move=Time>=2&&Time<7.5?V(1,0,0):V(0);
 }
 else if(DispatchFilm){
  Flying=false;Dust=false;Heading=-66;Pitch=-7;Move=V(0);
  LiftTime=FMath::Max(0.,Time);
 }
 else if(FaultFilm){
  Flying=false;Heading=90;Pitch=-6;Dust=false;Move=V(0);
  if(Time>=6&&Attack<0)Attack=0;
 }
 else if(CisternFilm){
  Flying=false;Heading=0;Pitch=0;Dust=false;
  Condensate.open=(Time>=10.1&&Time<33.2);
  HandLamp=(Time>=.6&&Time<5.6)||(Time>=28.3&&Time<32.2);
  Move=Time>=.43&&Time<8.?V(1,0,0):V(0);
 }
 else if(DriftFilm){
  Flying=false;Heading=0;Pitch=0;Dust=false;
  Move=(Time>=.25&&Time<3.96)?V(1,0,0):V(0);
  CrescentGust=Time>=9.6&&Time<34.;
 }
 else if(SpallFilm){
  Flying=false;Heading=0;Pitch=0;Dust=false;
  Move=(Time>=.6&&Time<4.2)?V(1,0,0):V(0);
  if(Time>=7.25&&Blocks35.elapsed<0)Blocks35.release();
  CrescentGust=Time>=26.4&&Time<35.5;
 }
 else if(ShelfFilm){
  Flying=false;Heading=0;Pitch=-8;Dust=false;
  Move=(Time>=.6&&Time<5.3)||(Time>=28.3&&Time<31.6)?V(1,0,0):V(0);
  CrescentGust=Time>=13.3&&Time<34.;
 }
 else if(WindowFilm){
  Flying=false;Heading=0;Pitch=7;Dust=false;
  Move=(Time>=2.4&&Time<8.1)||(Time>=30.&&Time<35.7)?V(1,0,0):V(0);
  Talus.open=(Time>=10.8&&Time<16.35)||(Time>=19.1&&Time<32.7&&Talus.supplied<Sill33::Bed::capacity-1.e-8);
  CrescentGust=Time>=17.9&&Time<34.6;
 }
 else if(CrescentFilm){
  Flying=Time>=12.5&&Time<38.3;Heading=0;Pitch=0;Dust=false;
  View=Time>=20.9&&Time<24.4?3:0;F=V(1,0,0);Side=V(0,1,0);
  CrescentGust=Time>=2.4&&Time<30.;
  // A 200 m south-rim traverse, using analogue forward input.
  Move=Time>=18.5&&Time<31.5?F*(20000./(3700.*13.)):V(0);
  Lift=Time>=15&&Time<16.32?1.:(Time>=32.7&&Time<37.2?-1.:0.);
 }
 else if(LeewardFilm){
  Flying=false;Heading=0;Pitch=-7;Dust=false;
  if(Time<=0)Pos=V(-3660,Hollow::Cy,0);
  WestGust=(Time>=9&&Time<22)||(Time>=27&&Time<35);
  WestDir=Time>=27?-1:1;
  Move=Time>=1&&Time<6.4?V(1,0,0):V(0);
 }
 else if(DraftFilm){
  Flying=false;Heading=0;Pitch=-6;Dust=false;
  if(Time<=0)Pos=V(-3660,Hollow::Cy,0);
  Move=(Time>=0&&Time<14.8)||(Time>=30&&Time<41.5)?V(1,0,0):V(0);
 }
 else if(DefileFilm){
  Flying=false;Heading=0;Pitch=-10;Dust=false;
  if(Time<=0)Pos=V(Trail::Start,0,0);
  Move=(Time>=4&&Time<10.5)||(Time>=23&&Time<37.5)?V(1,0,0):V(0);
 }
 else if(TailingsFilm){
  Flying=false;Dust=false;Heading=Pitch=0;Move=V(0);
  PausedMill=Time>=12&&Time<21;
  Station=Time>=19&&Time<23.5?5:0;
 }
 else if(SiroccoFilm){
  Flying=Time>=.5&&Time<41.5;Dust=false;Heading=180;Pitch=0;
  F=V(-1,0,0);Side=V(0,-1,0);
  View=Time>=13.2&&Time<16.8?3:0;
  Move=Time>=4.5&&Time<36.5?F:V(0);
  Lift=Time>=1.55&&Time<3.86?1.:(Time>=37.1&&Time<41.4?-1.:0.);
 }
 else if(PassageFilm){
  Flying=Time>=.6&&Time<40.5;Dust=false;Heading=90;Pitch=0;
  F=V(0,1,0);Side=V(-1,0,0);
  Move=Time>=6&&Time<30?F:V(0);
  View=Time>=13.9&&Time<17.45?3:0;
  Lift=Time>=1.8&&Time<5.2?1.:(Time>=33&&Time<39.4?-1.:0.);
 }
 else if(ErgFilm){
  Flying=Time>=.5&&Time<41.6;Dust=false;Heading=Pitch=0;
  F=V(1,0,0);Side=V(0,1,0);
  Move=Time>=4.5&&Time<36.5?F:V(0);
  Lift=Time>=1.55&&Time<3.2?1.:(Time>=37.1&&Time<41.5?-1.:0.);
 }
 else if(HollowFilm||FissureFilm){
  Flying=false;Dust=false;Heading=Pitch=0;
  if(Frame==-45)Travel=28.;
  if(Time<=0){Pos=V(-3660,Hollow::Cy,0);Craft=V(15540,0,172+FloorAt(V(15540,0,0)));}
  Move=Time>=3.1&&Time<(FissureFilm?40.6:38.3)?V(1,0,0):V(0);
  if(FissureFilm&&Time>=20&&Time<28){
   double u=(Time-20)/8.;
   Move=V(1,(Nozzle.Y+10-Hollow::Cy)*6*u*(1-u)/1200.,0).GetSafeNormal();
  }
 }
 else if(ContactFilm){
  PausedMill=Time>=6&&Time<10.5;
  Flying=(Time>=17&&Time<28.9)||Time>=34.6;Dust=false;
  Heading=Pitch=0; F=V(1,0,0);Side=V(0,1,0);
  Move=Time>=19&&Time<23.2?F:V(0);
  Lift=(Time>=17.5&&Time<19.35)||(Time>=35.8&&Time<38.4)?1.:(Time>=24.2&&Time<28.8?-1.:0.);
 }
 else if(WindFilm){
  Flying=false;Dust=Time>=0&&Time<27;
  if(Time<=0)Pos=V(Trail::Start,0,0);
  Heading=0;Pitch=-12;
  Move=Time>=0&&Time<6?V(1,0,0):V(0);
 }
 else if(GorgeFilm){
  Flying=false;Dust=false;
  if(Time<=0)Pos=V(Trail::Start,0,0);
  Heading=0;Pitch=-12;
  Move=(Time>=3&&Time<15)||(Time>=24&&Time<35)?V(1,0,0):V(0);
 }
 else if(LiftFilm){Flying=false;Dust=false;LiftTime=FMath::Max(0.,Time);}
 else if(WormFilm){Flying=false;Dust=false;if(Time>=5&&Attack<0)Attack=0;}
 else if(MillFilm){PausedMill=Time>=25&&Time<28;Flying=false;Dust=false;}
 else if(Film){
  Flying=Time>=3.3&&Time<38.6;
  Dust=Time>38;
  View=Time>=15&&Time<21?3:0;
  Pitch=0;
  Heading=360*FMath::Clamp((Time-8.)/23.,0.,1.);
  F=R(0,Heading,0).Vector(); Side=R(0,Heading+90,0).Vector();
  Move=(Time>=8&&Time<31)?F:V::ZeroVector;
  Lift=(Time>=5&&Time<9)?1.:(Time>=31.5&&Time<38)?-1.:0.;
 }
 auto Limit=[](V& P){P.X=FMath::Clamp(P.X,-100.*Erg::limit39,100.*Erg::limit39); P.Y=FMath::Clamp(P.Y,-100.*Erg::limit39,100.*Erg::limit39);};
 Twister(D);
 V air=WhirlAt(Craft);
 if(Flying){
  V Target=Move*(PC->IsInputKeyDown(EKeys::LeftShift)?8500:3700)+V(0,0,Lift*1540);
  if(SiroccoFilm&&Time>=23&&Time<36.5){
   // Correct crosswind drift with the same target velocity as the controls.
   Target.X=-FMath::Clamp((Craft.X+67200.+Velocity.X*(.5-D))/(36.5-Time),0.,3950.);
   Target.Y=FMath::Clamp((-32600.-Craft.Y)*.88,-520.,520.);
  }
  Target+=air*(.56*FMath::SmoothStep(210.,1030.,Craft.Z-FloorAt(Craft)));
  Target*=FMath::SmoothStep(.18,.95,Rotor);
  Velocity=FMath::VInterpTo(Velocity,Target,D,2.);
  // Flare only while descending. Keep the last metres below a hard touchdown speed.
  double Clearance=FMath::Max(0.,Craft.Z-FloorAt(Craft)-172);
  Velocity.Z=FMath::Max(Velocity.Z,-FMath::Sqrt(85.*85.+2*1100.*Clearance));
  V candidate=Craft+Velocity*D;
  // Stop before a steep wall. Interpolate substeps when the speed is high.
  int pieces=FMath::Max(1,FMath::CeilToInt(V::Dist2D(Craft,candidate)/45.));
  V origin=Craft;
  for(int part=1;part<=pieces;part++){
   V next=FMath::Lerp(origin,candidate,double(part)/pieces);
   if(RockEnvelope(next,Heading)+172>Craft.Z+1.){
    Velocity.X=Velocity.Y=0;break;
   }
   Craft.X=next.X;Craft.Y=next.Y;
  }
  Craft.Z=candidate.Z; Limit(Craft);
  double Ground=FMath::Max(FloorAt(Craft),RockEnvelope(Craft,Heading))+172;
  if(Craft.Z<Ground)Velocity.Z=FMath::Max(0.,Velocity.Z);
  Craft.Z=FMath::Clamp(Craft.Z,Ground,67000.);
  Ship->SetWorldRotation(R(-V::DotProduct(F,Velocity)*.001,Heading,V::DotProduct(Side,Velocity)*.003+V::DotProduct(Side,air)*.0038));
  double Az=Heading+(View==1?123.:View==2?-54.:0.);
  V Camera=Craft-R(Pitch-9,Az,0).Vector()*(View==0?2690.:2230.)+V(0,0,330);
  Camera.Z=FMath::Max(Camera.Z,FloorAt(Camera)+150);
  const V focus38=Craft+V(0,0,152);
  if(!Film&&View!=3){
   V arm=Camera-focus38;
   double clear=Window38.fraction(focus38.X,focus38.Y,focus38.Z,arm.X,arm.Y,arm.Z);
   // Retract at once and ease out when the sightline opens again.
   Boom38=FMath::Min(clear,Boom38+D*.86);
   Camera=focus38+arm*FMath::Max(.025,Boom38);
   if(Test&&Boom38<.999&&int(Time*5)!=int((Time-D)*5))
    UE_LOG(LogTemp,Display,TEXT("SIGHT38 t=%.3f boom=%.3f"),Time,Boom38);
  }else Boom38=1.;
  Eye->SetWorldLocationAndRotation(Camera,(focus38-Camera).Rotation());
 }else{
  bool hiking=Deep39||Shelf34::nearby(Pos.X,Pos.Y)||Sill33::nearSite(Pos.X,Pos.Y)||DeskMode||IsHall||Trail::inside(Pos)||Hollow::inside(Pos)||Brink::inside(Pos.X,Pos.Y);
  double speed=LeewardFilm?162.:DraftFilm?233.:DefileFilm?152.:BrinkFilm?146.:FissureFilm?(Time<29?150.:214.):HollowFilm?178.:(GorgeFilm||WindFilm)?150.:(PC->IsInputKeyDown(EKeys::LeftShift)?(hiking?374.:920.):(hiking?162.:430.));
  if(!Film&&Low36)speed=67.;
  V was=Pos;
  Pos+=Move*D*speed; Limit(Pos);
  if(was.X>250000.&&V::DistSquared2D(was,Pos)>.0001){
   auto safe40=[&](V target){
    return FMath::Abs(FloorAt(target)-FloorAt(was))<=6.+.76*V::Dist2D(was,target);
   };
   if(!safe40(Pos)){
    V alongX(Pos.X,was.Y,was.Z),alongY(was.X,Pos.Y,was.Z);
    Pos=safe40(alongX)&&Pos.X!=was.X?alongX:safe40(alongY)?alongY:was;
   }
  }
  // Project a pedestrian out of the pillar bases, while allowing sliding
  // along either face and travel around the outside of the formation.
  if(Pos.X>3000&&Pos.X<9000&&FMath::Abs(Pos.Y)<2600){
   auto avoid=[&](double x,double y,double radius){
    double dx=Pos.X-x,dy=(Pos.Y-y)/.89,d=hypot(dx,dy);
    if(d<radius&&d>.001){Pos.X=x+dx*radius/d;Pos.Y=y+.89*dy*radius/d;}
   };
   for(int sign:{-1,1}){
    avoid(6230,940*sign,785);avoid(5800,1220*sign,783);avoid(6700,1240*sign,909);
    for(int j=0;j<4;j++)avoid(4350+j*1010,sign*(1510+151*cos(4*j+sign)),690+104*cos(j*3));
   }
  }
  Hollow::constrain(was,Pos);
  if(V::Dist2D(Pos,Mast)<48){
   V edge=Mast+(Pos-Mast).GetSafeNormal2D()*48;Pos.X=edge.X;Pos.Y=edge.Y;
  }
  // Slide along the intake and the operator's panel.
  if(Pos.X>Inlet.X-364&&Pos.X<Inlet.X+198&&Pos.Y>Inlet.Y-98&&Pos.Y<Inlet.Y+234){
   if(was.Y<=Inlet.Y-98)Pos.Y=Inlet.Y-98;
   else if(was.Y>=Inlet.Y+234)Pos.Y=Inlet.Y+234;
   else Pos.X=was.X<Inlet.X?Inlet.X-364:Inlet.X+198;
  }
  double bob=0;
  if((Shelf34::nearby(Pos.X,Pos.Y)||Sill33::nearSite(Pos.X,Pos.Y))&&!Station&&!Director&&!LiftCamera)WindowWalk(was,speed,bob);
  int pad=ShoeBed::which(Pos.X,Pos.Y);
  if(pad>=0&&!Station&&!LiftCamera&&!Director){
   Travelled+=V::Dist2D(was,Pos);
   double stride=speed>430?112.:78.;
   if(Travelled>=stride){
    Travelled-=stride;
    V forward=(Pos-was).GetSafeNormal2D(),right(-forward.Y,forward.X,0);
    V at=Pos-forward*Travelled+right*(Pads[pad].boots%2?10.:-10.);
    Pads[pad].press(at.X-ShoeBed::centre(pad),at.Y-Barchan::mid,forward.X,forward.Y,speed>430?1200.:820.,D,true);
    FootNoise=1;
   }
   bob=-1.52*cos(UE_DOUBLE_TWO_PI*Travelled/stride);
  }
  if(Brink::inside(Pos.X,Pos.Y,69)&&!Station&&!LiftCamera&&!Director){
   Travelled+=V::Dist2D(was,Pos);
   double stride=speed>220?106.:73.;
   if(Travelled>=stride){
    Travelled-=stride;
    V forward=(Pos-was).GetSafeNormal2D(),right(-forward.Y,forward.X,0);
    V at=Pos-forward*Travelled+right*(Ridge.steps%2?10.:-10.);
    Ridge.boot(at.X,at.Y,forward.X,forward.Y,speed);
    DrawBrink(false,FMath::RoundToInt((at.X-Brink::cx)/Brink::dx)+400,FMath::RoundToInt((at.Y-Brink::cy)/Brink::dx)+240);
    FootNoise=1;
   }
   bob=-1.52*cos(UE_DOUBLE_TWO_PI*Travelled/stride);
  }
  if(Hollow::inside(Pos,55)&&!Station&&!LiftCamera&&!Director){
   Travelled+=V::Dist2D(was,Pos);
   double stride=speed>220?104.:73.;
   if(Travelled>=stride){Travelled-=stride;HollowStep(Pos,(Pos-was).GetSafeNormal2D(),speed);}
   bob=-1.52*cos(UE_DOUBLE_TWO_PI*Travelled/stride);
  }
  if(Trail::inside(Pos,42)&&!Station&&!LiftCamera&&!Director){
   Travelled+=V::Dist2D(was,Pos);
   double stride=speed>220?106.:73.;
   if(Travelled>=stride){Travelled-=stride;Boot(Pos,(Pos-was).GetSafeNormal2D(),speed);}
   bob=-1.85*cos(UE_DOUBLE_TWO_PI*Travelled/stride);
  }
  if(FieldMode){
   V p=SurveyDesk->GetComponentLocation();
   if(FMath::Abs(Pos.X-p.X)<169&&FMath::Abs(Pos.Y-p.Y)<99){
    if(was.Y<=p.Y-99)Pos.Y=p.Y-99;
    else if(was.Y>=p.Y+99)Pos.Y=p.Y+99;
    else Pos.X=was.X<p.X?p.X-169:p.X+169;
   }
  }
  if(DeskMode){
   V local=Gantry32::local(Pos);
   Gantry32::constrain(Gantry32::local(was),local);
   Pos=Gantry32::point(local);
   Travelled+=V::Dist2D(was,Pos);
   if(Travelled>=79.){Travelled-=79.;FootNoise=.45;}
   bob=-1.42*cos(UE_DOUBLE_TWO_PI*Travelled/79.);
  }
  if(IsHall){
   V local=Pos-Gallery30::Origin;
   Gallery30::constrain(was-Gallery30::Origin,local);
   Pos=Gallery30::Origin+local;
   Travelled+=V::Dist2D(was,Pos);
   if(Travelled>=79.){Travelled-=79.;FootNoise=.54;}
   bob=-1.42*cos(UE_DOUBLE_TWO_PI*Travelled/79.);
  }
  if(Deep39){
   V local=was-Karst39::Origin;
   KarstGrid39.move(local.X,local.Y,Pos.X-was.X,Pos.Y-was.Y);
   Pos=Karst39::Origin+local;
   Travelled+=V::Dist2D(was,Pos);
   if(Travelled>=77.){Travelled-=77.;FootNoise=.62;}
   bob=-1.52*cos(UE_DOUBLE_TWO_PI*Travelled/77.);
   Pos.Z=FloorAt(Pos);
  }else Pos.Z=FMath::Max(FloorAt(Pos),Shelf.top(Pos.X,Pos.Y));
  if(!Film&&Blocks35.resting&&Shelf34::contains(Pos.X,Pos.Y))
   Pos.Z+=Blocks35.stepHeight(Outcrop35::local(Pos));
  Pos.Z+=175;
  Inspect36=FMath::FInterpConstantTo(Inspect36,Low36?1.:0.,D,1.58);
  double low=FMath::SmoothStep(0.,1.,Inspect36);
  Eye->SetWorldLocationAndRotation(Pos+V(0,0,bob*(1.-.7*low)-131.*low),R(Pitch,Heading,0));
 }
 Ship->SetWorldLocation(Craft);
 if(Key(EKeys::Escape)&&!GIsEditor) FPlatformMisc::RequestExit(false);
 Rotor=FMath::FInterpConstantTo(Rotor,Flying?1.:0.,D,1.3);
 double AGL=Craft.Z-FloorAt(Craft)-172;
 ServiceGear(D,AGL);
 bool Seated=Flying&&View==3;
 if(Seated!=Interior->IsVisible()){
  for(const auto& Child:Ship->GetAttachChildren())
   Child->SetVisibility(Child==Interior?Seated:!Seated,true);
 }
 Eye->SetFieldOfView(Seated?82:71);
 if(Seated){
  Needles[0]->SetRelativeRotation(R(0,0,125*FMath::Clamp(Velocity.Z/1540.,-1.,1.)));
  Needles[1]->SetRelativeRotation(R(0,0,-130+260*FMath::Clamp(Power,0.,1.)));
  Eye->SetWorldLocationAndRotation(Ship->GetComponentTransform().TransformPosition(V(270,0,94)),R(Pitch-7+Ship->GetComponentRotation().Pitch,Heading,Ship->GetComponentRotation().Roll));
  if(int(Time*10)!=int((Time-D)*10)||Key(EKeys::C)||Key(EKeys::V)){
   int Numbers[]={FMath::RoundToInt(AGL*.01),FMath::RoundToInt(FRotator::ClampAxis(Heading))%360,FMath::RoundToInt(Velocity.Size2D()*.036)};
   auto Lamp=[&](int Id,const TCHAR* Value,bool Warn){
    Displays[Id]->SetText(FText::FromString(Value));
    Displays[Id]->SetTextRenderColor(Warn?FColor(255,132,42):FColor(150,225,199));
   };
   Lamp(3,Retraction<.02?TEXT("GEAR DOWN"):Retraction>.98?TEXT("GEAR UP"):TEXT("TRANSIT"),Retraction>=.02&&Retraction<=.98);
   Lamp(4,AGL<5?TEXT("CONTACT"):AGL<1000&&Velocity.Z<-60?TEXT("FLARE"):TEXT("FLIGHT"),AGL<1000&&Velocity.Z<-60);
   Lamp(5,Storm>.25?TEXT("LOW VIS"):Rotor<.99?TEXT("START"):TEXT("RUN"),Storm>.25||Rotor<.99);
   for(int j=0;j<3;j++)Displays[j]->SetText(FText::FromString(FString::Printf(TEXT("%03d"),Numbers[j])));
  }
 }


 Beats+=D*(3+15*Rotor);
 for(int i=0;i<Impellers.Num();i++)Impellers[i]->AddLocalRotation(R(0,0,(i%2?1:-1)*Rotor*D*623));
 bool guarded=false;
 for(int i=0;i<Wings.Num();i++){
  double sign=i<3?-1:1,phase=Beats-i%3*.64;
  double stroke=-6*(1-Rotor)+Rotor*FMath::Clamp(10.+AGL*.033,10.,15.)*sin(phase);
  double twist=4.5*Rotor*cos(phase);
  if(AGL<850&&Rotor>.01){
   auto gapAt=[&](double angle){
    FTransform local(R(twist,0,sign*angle),Wings[i]->GetRelativeLocation());
    return WingMargin(i,local*Ship->GetComponentTransform());
   };
   // Ease out of the downstroke before contact. Re-evaluate the rotated
   // profile because the tip moves laterally on sloping ground.
   double gap=gapAt(stroke);
   if(gap<82.){
    guarded=true;
    double target=gap<20.?52.:gap+.5*FMath::Square(82.-gap)/62.;
    for(int trial=0;gap<target-.5&&stroke>-27.&&trial<4;trial++){
     stroke=FMath::Max(-27.,stroke-(target-gap)*.061);
     gap=gapAt(stroke);
    }
   }
  }
  Wings[i]->SetRelativeRotation(R(twist,0,sign*stroke));
 }
 if(guarded)GuardFrames++;
 Storm=FMath::FInterpConstantTo(Storm,Dust?1.:0.,D,.22);
 LightBlend=.13+.87*(1.-Ephemeris39::evaluate(Hour39).day);
 Weather(D);
 StepBrink(D);
 StepApron(D);
 // The caster, cutting bed, support samples and tooth contact damage
 // use one timebase. Keep camera, flight and the normal dig loop independent.
 double X=14000+210*(Travel+Carried);
 V Q(X,0,0);
 auto Ease=[&](double a,double b){return FMath::SmoothStep(a,b,Attack);};
 auto advanceStrip=[&](double stepDt){
  if(Attack>=0)Attack+=stepDt;
  if(Attack<0&&Impact!=0){Ripple(-1,0);Impact=0;Maw->SetVisibility(false,true);Rig->SetVisibility(true,true);}
  const bool locked=Travel+Carried>=76.||Attack>=9||(LiftTime>=0&&!(LiftTime>=36&&Relocated));
  double metres=Driveline.advance(stepDt,PausedMill,locked);
  Mining=!locked&&Driveline.speed>.001;
  Travel=FMath::Min(76.-Carried,Travel+metres/2.1);
  X=14000+210*(Travel+Carried);
  Q=V(X,0,0);
  CutSand(X);

  if(Attack>=0){
   Impact=X+210*FMath::Min(76.-Travel-Carried,PausedMill?0.:FMath::Max(0.,9.-Attack));
   if(Attack<33.2){
    if(FieldMode)FaultLayer.tick(stepDt,Attack,Impact*.01);
    if(Present38||Attack+stepDt>=33.2)Ripple(Attack,Impact);
   }else if(FieldMode)FaultLayer.rate=0;

   double rise=Ease(12,21),dive=Ease(23,31);
   Maw->SetWorldLocationAndRotation(V(Impact,0,-5800+13000*rise-15100*dive),R(3*sin(Attack)*rise,Attack*3,4*cos(Attack*.63)));

   Maw->SetVisibility(Attack>11&&Attack<31,true);
   if(Attack>=21&&Rig->IsVisible())Rig->SetVisibility(false,true);
   if(Attack<28){
    for(int j=0;j<6;j++){
     double a=SandRandom.FRandRange(-PI,PI);
     V dir(cos(a),sin(a),0);
     double y=1600*Attack-17600;
     V at=Attack<10?V(Impact+1680*sin(y*.00055)*sin(y*.00019),y,0)+dir*1200:Q+dir*SandRandom.FRandRange(3870,4990);
     Clouds.Add({at,dir*SandRandom.FRandRange(326,950)+V(0,0,Attack>12?1190:290),0,1.9,SandRandom.FRandRange(380,930)});
    }
   }
  }
  if(LiftTime<0||LiftTime>=42)Settle(stepDt,Q);
  Hoist(stepDt,Q);
  ProcessSand(stepDt,Attack>=9||(LiftTime>=0&&!(LiftTime>=36&&Relocated)));
  ContactStep=stepDt;
  if(Attack>11&&Attack<31)BendHead();
  UpdateSteel();
  MoveModules(stepDt);
  Flash();
  Pour(stepDt);
  if((FaultFilm||WormFilm)&&Frame%6==0)UE_LOG(LogTemp,Display,TEXT("BITE t=%.3f teeth=%d released=%d grains=%d"),Time,BiteCount,Released,Poured);
  Spray();
  if(FieldMode)Seismograph(stepDt,(Attack<0?16940.:Impact)*.01);
 };
 // Include the run-up: each passing track shoe alters the initial bed
 // that will later support the machine at the edge of the collapse.
 if(FieldMode&&LiftTime<0){
  constexpr double fixed=1./30.;
  FailureDebt+=D;
  while(FailureDebt>=fixed-1.e-9){
   Present38=FailureDebt<2.*fixed-1.e-9;
   advanceStrip(fixed);FailureDebt-=fixed;
  }
  Present38=true;
 }else{FailureDebt=0;advanceStrip(D);}
 if(FaultHz){
  if((FailureFrame+1)%(FaultHz/2)==0){
   UE_LOG(LogTemp,Display,TEXT("SOLVER hz=%d f=%d x=%.5f attack=%.7f depth=%.5f angle=%.7f bank=%.7f parts=%d sinks=%.6f error=%.9f"),FaultHz,FailureFrame,X,Attack,Drop,PitchRad,RollRad,Released,FaultLayer.lost,FaultLayer.error());
  }
  if(++FailureFrame>=FaultHz*41)FPlatformMisc::RequestExit(false);
 }
 double danger=Ease(2,9);
 for(auto& L:Floods)L->SetIntensity(14500*FMath::Max(.72*LightBlend,Ease(9,12))*(1-Ease(17.5,19)));
 if(Rig->IsVisible()){
  for(auto& L:Lamps){
   L->SetLightColor(Attack>4?C(1,.092,.017):C(.87,.86,.75));
   L->SetIntensity(58+danger*(82+80*sin(Time*9)));
  }
  if(int(Time*10)!=int((Time-D)*10)){
   auto SetMeter=[&](int k,FString text){BridgeReadouts[k]->SetText(FText::FromString(text));};
   SetMeter(1,FString::Printf(TEXT("%.1f KMH"),Driveline.speed*3.6));
   SetMeter(0,FString::Printf(TEXT("PAD %02d"),Bearing));
   if(HasCrane){
    SetMeter(0,FString::Printf(TEXT("ALT %.1f"),FMath::Max(0.,Crane.origin().z)));
    SetMeter(1,FString::Printf(TEXT("KN %.0f"),Crane.tension*.001));
   }
   SetMeter(2,HasCrane?(Crane.attached?TEXT("LOCKED"):Crane.released?TEXT("CLEAR"):TEXT("STANDBY")):Attack>4?TEXT("EVAC"):Attack>=0?TEXT("TREMOR"):TEXT("SCANNING"));
   SetMeter(3,MillBatch.onbelt>.001?FString::Printf(TEXT("%02d M3"),int(MillBatch.onbelt)):TEXT("EMPTY"));
   SetMeter(4,FString::Printf(TEXT("TILT %02d"),int(FMath::RadiansToDegrees(FMath::Abs(PitchRad)))));
  }
 }
 if(WormFilm&&Frame%15==0)UE_LOG(LogTemp,Display,TEXT("SUPPORT t=%.2f pads=%d z=%.1f pitch=%.2f roll=%.2f visible=%d"),Time,Bearing,Drop,FMath::RadiansToDegrees(PitchRad),FMath::RadiansToDegrees(RollRad),int(Rig->IsVisible()));
 DriveMill(14000+210*Travel);
 if(!Flying&&Station==5&&Rig->IsVisible()){
  Eye->SetFieldOfView(94);
  Eye->SetWorldLocationAndRotation(Rig->GetComponentTransform().TransformPosition(V(1615,757,1670)),Rig->GetComponentQuat()*R(-7,0,0).Quaternion());
 }
 if(!Flying&&Station==5&&!Rig->IsVisible())Station=1;
 if(!Flying&&Station&&Station<5&&!MillFilm){
  const V From[]={V(0),V(5300,-5000,1980),V(3350,-1480,610),V(-3840,-1570,451),V(2320,0,2300)};
  const V To[]={V(0),V(420,0,900),V(2440,-284,235),V(-2240,-687,318),V(-370,0,1300)};
  Eye->SetWorldLocationAndRotation(Q+From[Station],(To[Station]-From[Station]).Rotation());
 }
 if((Test||MillFilm||FParse::Param(FCommandLine::Get(),TEXT("ControlLog")))&&int(Time*2)!=int((Time-D)*2)){
  UE_LOG(LogTemp,Display,TEXT("Mill t=%.2f x=%.1f volume=%.2f rut=%.2f bank=%.2f bed=%.2f running=%d station=%d"),Time,X,Excavated,FloorAt(V(X-2150,1320,0)),FloorAt(V(X-2150,1650,0)),FloorAt(V(X-2150,0,0)),int(Mining),Station);
 }
 if(LiftCamera)WatchLift(Q);

 ConsoleStep(D);
 #include "CameraPass.inl"
 if(Atlas39)Survey39();
 Avalanche31(D);
 UpdateHall(D);
 // Orient particles after the final camera transform, including the director camera.
 Blow();
 Light39(D);Beam39();
 SandRibbons();
 DustColumn();
 ShowSpoil();
 CycleFan(D);
 ShaftDust(D);
 ShowApron();
 if((LeewardFilm||(!Film&&FParse::Param(FCommandLine::Get(),TEXT("ControlLog"))))&&int(Time*5)!=int((Time-D)*5))MeasureApron();
 Cascade(D);
 if((DraftFilm||FParse::Param(FCommandLine::Get(),TEXT("ControlLog")))&&int(Time*5)!=int((Time-D)*5)){
  V eyePos=Eye->GetComponentLocation();
  double suspended=0;
  for(const Packet& grain:CeilingSand)suspended+=grain.litres;
  UE_LOG(LogTemp,Display,TEXT("INTAKE t=%.3f on=%d rpm=%.3f gate=%.3f flow=%.4f filter=%.6f out=%.6f air=%.6f floor=%.6f mesh=%.6f motes=%d clearance=%.2f"),Time,int(Extract),FanRPM,GateAngle,FlowRate,Filtered,SourceLitres,suspended,LandedLitres,ChangeLitres,SunMotes,eyePos.Z-FloorAt(eyePos));
 }
 if((BrinkFilm&&(Frame-1)%15==0)||(!Film&&FParse::Param(FCommandLine::Get(),TEXT("ControlLog"))&&int(Time*2)!=int((Time-D)*2))){
  double depth=0,fore=0,lee=0;
  for(int i=306;i<=318;i++)for(int j=233;j<=239;j++){
   int k=Brink::index(i,j);depth=FMath::Max(depth,Ridge.rest[k]-Ridge.h[k]);
  }
  for(int i=0;i<Brink::nx;i++)for(int j=0;j<Brink::ny;j++){
   int k=Brink::index(i,j);
   if(i<400)fore+=Ridge.rest[k]-Ridge.h[k];else lee+=Ridge.h[k]-Ridge.rest[k];
  }
  UE_LOG(LogTemp,Display,TEXT("DRIFT t=%.3f x=%.1f steps=%d u=%.3f grains=%d depth=%.3f packed=%.3f moved=%.3f fall=%.3f fore=%.3f lee=%.3f error=%.9f"),Time,Pos.X,Ridge.steps,GustSpeed,SprayCount,depth,Ridge.volume,Ridge.advected,Ridge.fallen,fore*Brink::litres,lee*Brink::litres,Ridge.error());
 }
 DropBlocks(D);
 if(!(DefileFilm||WindFilm||GorgeFilm)||Time>=0)Sandfall(D);
 if(((DefileFilm||GorgeFilm||WindFilm)&&(Frame-1)%30==0)||(!Film&&Trail::inside(Pos)&&int(Time)!=int(Time-D))){
  double volume=0;
  for(int i=0;i<TrailZ.Num();i++)volume+=TrailZ[i]-RestZ[i];
  if(WindFilm||!Film){
   double deepest=0,relief=0;
   for(int a=394;a<=406;a++)for(int b=174;b<=178;b++){
    int k=Trail::at(a,b);
    double change=RestZ[k]-TrailZ[k];
    deepest=FMath::Max(deepest,change);
    relief+=FMath::Max(0.,change);
   }
   UE_LOG(LogTemp,Display,TEXT("GALE t=%.3f x=%.1f shear=%.3f gust=%.3f shifted=%.3f depth=%.3f hollow=%.3f imprint=%.3f"),Time,FrontX,Shear,AirDust,CarriedSand,deepest,relief*.00625,Packing[Trail::at(400,176)]);
  }
  if(DefileFilm||!Film){
   double dent=0;
   for(int a=530;a<790;a++)for(int b=75;b<229;b++){
    int key=Trail::at(a,b);
    dent=FMath::Max(dent,double(RestZ[key]-TrailZ[key]));
   }
   V camera=Eye->GetComponentLocation();
   double maxGap=0;
   for(const Clast& c:ScreeBlocks)if(c.asleep){
    double gap=1.e6;
    for(const V& d:c.point){
     V base=c.pos+c.rot.RotateVector(d);
     gap=FMath::Min(gap,base.Z-TrailHeight(base));
    }
    maxGap=FMath::Max(maxGap,gap);
   }
   UE_LOG(LogTemp,Display,TEXT("ROCK t=%.3f clock=%.3f hits=%d rest=%d compact=%.5f peak=%.4f dent=%.4f cam=%.2f gap=%.4f"),Time,BreakClock,RockHits,RockRest,RockCompaction,DeepestDent,dent,camera.Z-FloorAt(camera),maxGap);
  }
  UE_LOG(LogTemp,Display,TEXT("TRAIL t=%.3f x=%.1f steps=%d settled=%d packed=%.4f delta=%.4f active=%d"),Time,Pos.X,StepCount,Settled,PrintLitres,volume*Trail::Pitch*Trail::Pitch*.001,Stream.Num());
 }
 Scour(D,AGL);
 BarchanStep(D,AGL);
 WindowStep(D);
 SpallStep(D);
 ShelfStep(D);
 CheckSpall(D);
 CheckDrift(D);
 for(int pad=0;pad<2;pad++)if(Pads[pad].dirty)RefreshPad(pad,false);
 ShowCrescent(D);
 if((CrescentFilm||(!Film&&FParse::Param(FCommandLine::Get(),TEXT("ControlLog"))))&&int(Time*5)!=int((Time-D)*5))CheckCrescent(AGL);
 if((ContactFilm||FParse::Param(FCommandLine::Get(),TEXT("ControlLog")))&&int(Time*5)!=int((Time-D)*5)){
  UE_LOG(LogTemp,Display,TEXT("TAIL t=%.3f x=%.3f speed=%.4f halt=%d input=%.6f belt=%.6f product=%.6f air=%.6f landed=%.6f measured=%.6f peak=%.2f flow=%.4f station=%d"),Time,X,Driveline.speed,int(PausedMill),Excavated,MillBatch.onbelt+MillBatch.pending,MillBatch.product,MillBatch.air,MillBatch.landed,Deposited,MaxBank,MillBatch.rate,Station);
  UE_LOG(LogTemp,Display,TEXT("TRACK t=%.3f x=%.3f speed=%.4f slip=%.4f halt=%d jet=%.3f moved=%.4f error=%.6f ground=%.4f rotor=%.3f agl=%.2f"),Time,X,Driveline.speed,Driveline.slip,int(PausedMill),JetSpeed,Displaced,Lost,FloorAt(V(15350,550,0)),Rotor,AGL);
 }
 if((HollowFilm||FParse::Param(FCommandLine::Get(),TEXT("ControlLog")))&&int(Time*4)!=int((Time-D)*4)){
  UE_LOG(LogTemp,Display,TEXT("CAVERN t=%.3f x=%.1f y=%.1f z=%.2f steps=%d clearance=%.2f"),Time,Pos.X,Pos.Y,FloorAt(Pos),HollowSteps,Hollow::width(Pos.X)-FMath::Abs(Hollow::center(Pos.X)-Pos.Y));
 }
 if((SiroccoFilm||PassageFilm)&&Frame>0){
  V cam=Eye->GetComponentLocation();
  double margin=1.e6;
  for(int n=0;n<Wings.Num();n++)
   margin=FMath::Min(margin,WingMargin(n,Wings[n]->GetComponentTransform()));
  if(SiroccoFilm){UE_LOG(LogTemp,Display,TEXT("WHIRL t=%.3f x=%.2f y=%.2f agl=%.2f span=%.2f wind=%.3f proximity=%.2f pilot=%d view=%d cam=%.2f"),Time,Craft.X,Craft.Y,AGL,margin,air.Size(),V::Dist2D(Craft,DustBase),int(Flying),View,cam.Z-FloorAt(cam));}
  else {UE_LOG(LogTemp,Display,TEXT("PASSAGE t=%.3f y=%.2f agl=%.2f room=%.2f cam=%.2f pilot=%d view=%d span=%.2f guards=%d"),Time,Craft.Y,AGL,Craft.Z-172-RockEnvelope(Craft,Heading),cam.Z-FloorAt(cam),int(Flying),View,margin,GuardFrames);}
 }
 if(ErgFilm&&(Frame-1)%5==0){
  V cam=Eye->GetComponentLocation();
  UE_LOG(LogTemp,Display,TEXT("TRANSECT t=%.3f x=%.1f agl=%.2f cam=%.2f pilot=%d ground=%.2f"),Time,Craft.X,AGL,cam.Z-FloorAt(cam),int(Flying),FloorAt(Craft));
 }
 UpdateWake(D,AGL);
 Mix(AGL);
 if(FParse::Param(FCommandLine::Get(),TEXT("ControlLog"))&&int(Time*5)!=int((Time-D)*5)){
  UE_LOG(LogTemp,Display,TEXT("CONTROL t=%.2f pilot=%d pos=%.0f,%.0f craft=%.0f,%.0f alt=%.0f speed=%.0f yaw=%.1f pitch=%.1f view=%d puffs=%d mute=%d gear=%.1f storm=%.1f attack=%.1f director=%d fov=%.1f"),Time,int(Flying),Pos.X,Pos.Y,Craft.X,Craft.Y,Craft.Z-FloorAt(Craft)-172,Velocity.Size(),Heading,Pitch,View,Clouds.Num(),int(Muted),Retraction,Storm,Attack,int(Director),Eye->FieldOfView);
 }
 if(Test){
  auto Shot=[&](const TCHAR* Name){
   UE_LOG(LogTemp,Display,TEXT("Basin %s flying=%d altitude=%.1f storm=%.2f attack=%.2f"),Name,int(Flying),Craft.Z-FloorAt(Craft)-172,Storm,Attack);
   FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/Name),false,false);
  };
  if(Time>3.42&&Time-D<=3.42)Shot(TEXT("wash.png"));
  if(Time>9.2&&Time-D<=9.2)Shot(TEXT("cabin.png"));
  if(Time>15.9&&Time-D<=15.9)UAudioMixerBlueprintLibrary::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("FlightMix"),TEXT(""));
  if(Phase==0&&Time>2){ Shot(TEXT("ground.png")); Phase++; }
  if(Phase==1&&Time>6.5){ Shot(TEXT("air.png")); Phase++; }
  if(Phase==2&&Time>12){ Shot(TEXT("event.png")); Phase++; }
  if(Phase==3&&Time>17){ Shot(TEXT("dust.png")); Phase++; }
  if(Time>18)FPlatformMisc::RequestExit(false);
 }
}

#include "Effects.inl"

#include "Handbook.inl"
