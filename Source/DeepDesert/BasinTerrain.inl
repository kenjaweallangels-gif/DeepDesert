{
 // Split at grid boundaries to cull off-camera terrain. Derivatives sample
 // across adjacent sections and compensate for the changing cell spacing.
 const auto& terrain=Terrain();
 auto* sandMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M42_Dune19.M42_Dune19"));
 constexpr int cells=180;
 static_assert((Erg::Size-1)%cells==0);
 for(int ty=0;ty<Erg::Size-1;ty+=cells)for(int tx=0;tx<Erg::Size-1;tx+=cells){
  auto* patch=Add.operator()<UProceduralMeshComponent>(RootComponent);
  patch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  P.Reset();N.Reset();I.Reset();
  for(int j=ty;j<=ty+cells;j++)for(int i=tx;i<=tx+cells;i++){
   int x=i-Erg::Center,y=j-Erg::Center;
   int l=FMath::Max(0,i-1),r=FMath::Min(Erg::Size-1,i+1);
   int b=FMath::Max(0,j-1),t=FMath::Min(Erg::Size-1,j+1);
   int k=P.Add(V(terrain.pos[i],terrain.pos[j],terrain.value(i,j))*100);
   N.Add(V((terrain.value(l,j)-terrain.value(r,j))/(terrain.pos[r]-terrain.pos[l]),
     (terrain.value(i,b)-terrain.value(i,t))/(terrain.pos[t]-terrain.pos[b]),1).GetSafeNormal());
   if(i==tx||j==ty)continue;
   if(x>680&&x<=713&&y>245&&y<=365)continue;
   if(x>-356&&x<=-228&&y>-400&&y<=-320)continue;
   if(x>Shoulder::left&&x<=Shoulder::right&&y>Shoulder::bottom&&y<=Shoulder::top)continue;
   if(x>-409&&x<=-373&&y>316&&y<=357)continue;
   if(((x>-409&&x<=-373)||(x>293&&x<=329))&&y>-235&&y<=-194)continue;
   if((x>-28&&x<=22&&y>-50&&y<=-26)||(x>26&&x<=54&&y>-3&&y<=3)||(x>60&&x<=220&&y>-140&&y<=60))continue;
   I.Append({k-cells-2,k-1,k,k-cells-2,k,k-cells-1});
  }
  patch->CreateMeshSection(0,P,I,N,{},TArray<FColor>(),{},false);
  patch->SetMaterial(0,sandMat);
 }
 {
  constexpr int width=(Shoulder::right-Shoulder::left)*Shoulder::sub+1;
  constexpr int height=(Shoulder::top-Shoulder::bottom)*Shoulder::sub+1;
  P.Reset();N.Reset();I.Reset();
  for(int j=0;j<height;j++)for(int i=0;i<width;i++){
   double x=100*Shoulder::coord(Shoulder::left,i),y=100*Shoulder::coord(Shoulder::bottom,j);
   int k=P.Add(V(x,y,Sand(x,y)));
   N.Add(V(Sand(x-17,y)-Sand(x+17,y),Sand(x,y-17)-Sand(x,y+17),34).GetSafeNormal());
   if(i&&j&&!(x>-46000&&x<=-44000&&y>-31800&&y<=-30600))
    I.Append({k-width-1,k-1,k,k-width-1,k,k-width});
  }
  auto* patch=Add.operator()<UProceduralMeshComponent>(RootComponent);
  patch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  patch->CreateMeshSection(0,P,I,N,{},TArray<FColor>(),{},false);
  patch->SetMaterial(0,sandMat);
 }
 #include "Summit39.inl"
 Crescent.build(terrain);
 BuildWindow();
 BuildShelf();BuildSpall();
 DuneSheet=Add.operator()<UProceduralMeshComponent>(RootComponent);
 DuneSheet->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 for(int n=0;n<40;n++)RefreshDune(n,true);
 for(int pad=0;pad<2;pad++)RefreshPad(pad,true);
 WindowSkin(true);
 if(!Shelf.site.empty())WindowSkin(true,true);
 Spindrift=Add.operator()<UProceduralMeshComponent>(RootComponent);
 Spindrift->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Spindrift->SetCastShadow(false);
 Spindrift->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Silt16.Silt16")));
 // The three gravel benches replace complete coarse cells. Subdivide by ten
 // in grid space so each border vertex lies on the original straight edge.
 for(int site=0;site<3;site++){
  int x0=site==1?293:-409,y0=site==2?316:-235;
  P.Reset();N.Reset();I.Reset();
  auto fine=[](int origin,int step){
   int i=Erg::Center+origin+step/10;
   return 100*FMath::Lerp(Erg::axis(i),Erg::axis(i+1),(step%10)*.1);
  };
  for(int j=0;j<=410;j++)for(int i=0;i<=360;i++){
   double x=fine(x0,i),y=fine(y0,j);
   int k=P.Add(V(x,y,Sand(x,y)));
   // At the seam sample the same footprint as the coarse normals.
   double gap=FMath::Min(FMath::Min(i,360-i),FMath::Min(j,410-j));
   double d=26.+162.*(1.-FMath::SmoothStep(0.,39.,gap));
   N.Add(V(Sand(x-d,y)-Sand(x+d,y),Sand(x,y-d)-Sand(x,y+d),2*d).GetSafeNormal());
   if(i&&j)I.Append({k-362,k-1,k,k-362,k,k-361});
  }
  auto* patch=Add.operator()<UProceduralMeshComponent>(RootComponent);
  patch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  patch->CreateMeshSection(0,P,I,N,{},TArray<FColor>(),{},false);
  patch->SetMaterial(0,sandMat);
 }
 UE_LOG(LogTemp,Display,TEXT("ERG grid=%d maxpitch=%.1f launch=%.2f land=%.2f"),Erg::Size,terrain.pos[1]-terrain.pos[0],Sand(-67200,-32600),Sand(51200,-32600));
}
