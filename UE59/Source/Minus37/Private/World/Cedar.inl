 // Frozen tributary with broken ice margins.
 for(int Layer=-1;Layer<=1;Layer++){
  TArray<FVector> P,N;TArray<FVector2D> UV;TArray<int32> Tri;
  for(int I=0;I<=791;I++){
   double X=-28600.+100*I;
   for(int S:{-1,1}){
    double Offset=S*(Cedar::Width(X)+640);
    if(Layer)Offset=Layer*(Cedar::Width(X)+(S>0?640:-172+95*sin(X/238)+73*sin(X/83)+45*sin(X/37)));
    P.Emplace(X,Cedar::Line(X)+Offset,Cedar::Water(X)+(Layer?13+4*sin(X/99):0));
    N.Add(FVector::UpVector);UV.Emplace(X/690,Offset/690);
   }
   int J=2*I;
   if(I){
    if(Layer<0)Tri.Append({J-2,J,J-1,J,J+1,J-1});
    else Tri.Append({J-2,J-1,J,J,J-1,J+1});
   }
  }
  auto* Stream=NewObject<UProceduralMeshComponent>(this);Stream->SetupAttachment(WorldRoot);
  Stream->CreateMeshSection(0,P,Tri,N,UV,TArray<FColor>(),TArray<FProcMeshTangent>(),false);
  Stream->SetMaterial(0,Finish(Stream,Layer?0x9cbacb:0x18394a,TEXT("Snowpack"),Layer?.54f:.14f));
  Stream->RegisterComponent();
 }
 for(int R=0;R<2;R++){
  const double H=R?352:122;
  for(int I=-11;I<=11;I++){
   double Y=-32500.+I*200;
   FVector A(Cedar::Axis(Y-100,R),Y-100,H),B(Cedar::Axis(Y+100,R),Y+100,H);
   auto* Span=Node(WorldRoot,(A+B)*.5);
   Span->SetRelativeRotation((B-A).Rotation());
   double L=(B-A).Size()+2;
   Piece(Span,{0,0,-29},{L,794,58},0x646363);
   for(int S:{-1,1}){
    Piece(Span,{0,S*371.,-45},{L,28,91},0x633f32);
    Piece(Span,{0,S*374.,58},{13,13,121},0x473b32);
    Piece(Span,{0,S*374.,105},{L,17,17},0x704734);
    Piece(Span,{0,S*374.,116},{L,20,7},0xc5d5e0);
    Piece(Span,{0,S*374.,58},{L,10,9},0x584b42);
    if(I%6==0)Piece(Span,{0,S*286.,-422},{98,98,800},0x565451,2);
    if(I%4==0)Piece(Span,{0,S*374.,139},{16,16,39},0xffad48);
   }
  }
 }
 for(int I=0;I<UE_ARRAY_COUNT(Cedar::Lots);I++){
  auto C=Cedar::Lots[I];FVector Base(C.X,C.Y,Terrain(C.X,C.Y)+6);
  Piece(WorldRoot,Base-FVector(0,0,124),{1378,1378,246},0x544e49);
  Cabin(Base,900,I%2?0x665046:0x514b42,I+2);
 }
