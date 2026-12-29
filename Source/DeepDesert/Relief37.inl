// Precomputed diffuse visibility is attached to rock vertices in rest space.
// The transfer file has no engine pointers. A bad or truncated optional
// override falls back to the baked table bundled in the game.
void ABasinPilot::LoadTransfer37(){
 if(FParse::Param(FCommandLine::Get(),TEXT("Plain37")))return;
 auto read=[&](const FString& path){
  TArray<uint8> table;
  if(!FFileHelper::LoadFileToArray(table,*path)||table.Num()!=20+4*(396727+422756))return false;
  uint32 h[5];FMemory::Memcpy(h,table.GetData(),20);
  if(h[0]!=0x37334c44u||h[1]!=396727||h[2]!=422756||h[3]<192||h[3]>131072||h[4]!=3694860104u)return false;
  for(int k=20;k<table.Num();k+=4)if(table[k+3]>table[k+2]||table[k+2]>120)return false;
  Transfer37=MoveTemp(table);
  UE_LOG(LogTemp,Display,TEXT("SKY37 samples=%u vertices=%u"),h[3],h[1]+h[2]);
  return true;
 };
 FString path;
 if(FParse::Value(FCommandLine::Get(),TEXT("Transfer37="),path)&&read(path))return;
 if(!read(FPaths::ProjectContentDir()/TEXT("Light37.bin")))
  UE_LOG(LogTemp,Warning,TEXT("SKY37 using base rock colours"));
}
FColor ABasinPilot::RockColour37(int index,FColor base)const{
 const int offset=20+index*4;
 if(offset<20||offset+3>=Transfer37.Num())return base;
 const uint8* c=Transfer37.GetData()+offset;
 double sky=c[0]/255.,close=c[1]/255.,bounce=c[2]/255.,sand=c[3]/255.;
 // Keep direct sunlight and dynamic shadows in UE. Limit the baked term
 // so that a deep cavity cannot crush an already shadowed surface to black.
 double gain=FMath::Clamp(.815+.262*sky-.217*close+.82*bounce,.64,1.08);
 auto shade=[](double v){return uint8(FMath::Clamp(FMath::RoundToInt(v),0,255));};
 return FColor(shade(base.R*(gain+.27*sand)),shade(base.G*(gain+.04*sand)),shade(base.B*(gain-.17*sand+.043*sky)),base.A);
}
void ABasinPilot::PrintShadows37(){
 using namespace Sill33;
 Contact37.SetNumZeroed(nx*ny);
 FMemory::Memzero(Contact37.GetData(),Contact37.Num()*sizeof(float));
 // A small occlusion skirt binds loose stones to the current sand surface.
 // It follows a rolling stone and disappears when it lifts or becomes buried.
 auto darken=[&](Spall35::Vec p,double radius,double height,double power){
  V loc=Outcrop35::world(p);
  double gap=loc.Z-FloorAt(loc);
  double alpha=power*FMath::SmoothStep(-height*.93,-height*.16,gap)*
    (1.-FMath::SmoothStep(height*1.03,height*1.85+1.,gap));
  if(alpha<.005)return;
  int i0=int((L+p.x)/dx),j0=int((W+p.y)/dx),n=int(radius/dx)+2;
  for(int j=FMath::Max(1,j0-n);j<=FMath::Min(ny-2,j0+n);j++)
   for(int i=FMath::Max(1,i0-n);i<=FMath::Min(nx-2,i0+n);i++){
    double u=(x(i)-cx-p.x)/radius,v=(y(j)-cy-p.y)/radius;
    double light=FMath::Max(0.,1.-u*u-v*v);
    int k=at(i,j);
    Contact37[k]=FMath::Max(Contact37[k],float(alpha*light*light));
   }
 };
 for(auto& stone:Shingle35.parts)if(stone.r>.9)
  darken(stone.p,stone.r*1.41+1.9,stone.half,.24);
 for(auto& stone:Blocks35.bodies)if(stone.free){
  double h=0;for(auto u:stone.arm)h=FMath::Max(h,-u.z);
  darken(stone.p,stone.radius*1.89+3.,h,.42);
 }
}
