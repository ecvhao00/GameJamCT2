#include "Courier.h"
#include "Components/BoxComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "PhysicalMaterials/PhysicalMaterial.h"

#include "Street.h"

namespace Street
{
FLinearColor Color(uint32 C)
{
    return FLinearColor::FromSRGBColor(FColor(C>>16,(C>>8)&255,C&255));
}

UStaticMeshComponent* Shape(USceneComponent* Parent,FVector P,FVector Size,uint32 C,
    FRotator R,const TCHAR* Kind,float Glow)
{
    auto* S=NewObject<UStaticMeshComponent>(Parent->GetOwner());
    S->SetupAttachment(Parent);
    S->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"),Kind,Kind)));
    S->SetRelativeTransform(FTransform(R,P,Size/100));
    S->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    S->SetGenerateOverlapEvents(false);
    S->SetCanEverAffectNavigation(false);
    auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/CoilCourier/M_Paint.M_Paint"));
    if(auto* M=S->CreateDynamicMaterialInstance(0,Paint))
    {
        M->SetVectorParameterValue(TEXT("Tint"),Color(C));
        M->SetScalarParameterValue(TEXT("Glow"),Glow);
    }
    S->RegisterComponent();
    return S;
}

UStaticMeshComponent* Ball(USceneComponent* Parent,FVector P,FVector Size,uint32 C)
{
    return Shape(Parent,P,Size,C,FRotator::ZeroRotator,TEXT("Sphere"));
}

UMaterialInterface* KitschMat(const TCHAR* Name)
{
    return LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/CoilCourier/Vistas/Materials/%s.%s"),Name,Name));
}

void ApplyMat(UStaticMeshComponent* Mesh,const TCHAR* Name)
{
    if(!Mesh) return;
    if(auto* M=KitschMat(Name)) Mesh->SetMaterial(0,M);
}

void Helix(USceneComponent* Root)
{
    constexpr int N=36;
    FVector Start(12,0,0);
    for(int J=1;J<=N;++J)
    {
        const double A=J*2*UE_DOUBLE_PI*3/N;
        const FVector End(12*FMath::Cos(A),12*FMath::Sin(A),38.*J/N);
        const FVector D=End-Start;
        Shape(Root,(Start+End)/2,{5,5,D.Size()+1.4},Gold,FRotationMatrix::MakeFromZ(D).Rotator(),TEXT("Cylinder"));
        Start=End;
    }
}

UBoxComponent* Solid(USceneComponent* Parent,FVector P,FVector Size)
{
    auto* B=Node<UBoxComponent>(Parent->GetOwner(),Parent,P);
    B->SetBoxExtent(Size/2);
    B->SetCollisionProfileName(TEXT("BlockAll"));
    B->SetGenerateOverlapEvents(false);
    return B;
}
}

UStaticMeshComponent* CharMesh(USceneComponent* Parent,const TCHAR* AssetName,FVector Loc)
{
    auto* Comp=NewObject<UStaticMeshComponent>(Parent->GetOwner());
    Comp->SetupAttachment(Parent);
    Comp->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,
        *FString::Printf(TEXT("/CoilCourier/Character/Meshes/%s.%s"),AssetName,AssetName)));
    Comp->SetRelativeLocation(Loc);
    Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Comp->SetGenerateOverlapEvents(false);
    Comp->SetCanEverAffectNavigation(false);
    Comp->SetCastShadow(true);
    Comp->RegisterComponent();
    return Comp;
}

void ACourier::MakeMachine()
{
    using namespace Street;
    Housing=Node(this,Body,FVector::ZeroVector);

    // 1. Chunky Square-ish Vending Cabinet + 18 Cans (5K Character Core, facing -X toward camera!)
    BodyMesh=CharMesh(Housing,TEXT("SM_Courier_Body"),FVector::ZeroVector);

    // 2. Bishoujo Head + Bob Hair + Red Pizza Delivery Cap (raised +3.5 cm for Bomb Collar, tilted -11 deg toward camera so eyes shine under visor!)
    HeadMesh=CharMesh(Housing,TEXT("SM_Courier_Head"),FVector(-2.0,0.0,104.0));
    HeadMesh->SetRelativeRotation(FRotator(-11.0,0.0,0.0));

    // 3. Left (-Y) & Right (+Y) Sculpted Clay-Gray Muscular Arms
    ArmMeshes[0]=CharMesh(Housing,TEXT("SM_Courier_ArmL"),FVector(-2.0,-81.0,-11.0));
    ArmMeshes[1]=CharMesh(Housing,TEXT("SM_Courier_ArmR"),FVector(-2.0, 81.0,-11.0));

    // 4. Ticking Bomb Collar wrapped snugly around the neck right between roof (+70) and chin (+74)!
    Bomb=Node(this,Housing,FVector(-2.0,0.0,73.5));
    Shape(Bomb,{0,0,0},{26,26,7.5},Ink,{},TEXT("Cylinder"),0.18f);
    Shape(Bomb,{0,0,0},{11,29,5.5},Gold,{},TEXT("Cube"),0.25f);
    Shape(Bomb,{-13,0,0},{6,16,6.5},Ink,{},TEXT("Cube"),0.18f);
    auto* LedL=Ball(Bomb,{-16,-4.5,0},{4.2,4.2,4.2},Red);
    auto* LedR=Ball(Bomb,{-16, 4.5,0},{4.2,4.2,4.2},Red);
    if(auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/CoilCourier/M_Paint.M_Paint")))
    {
        CollarLEDMat=UMaterialInstanceDynamic::Create(Paint,this);
        CollarLEDMat->SetVectorParameterValue(TEXT("Tint"),Color(Red));
        CollarLEDMat->SetScalarParameterValue(TEXT("Glow"),2.2f);
        LedL->SetMaterial(0,CollarLEDMat);
        LedR->SetMaterial(0,CollarLEDMat);
    }

    // 5. Two Thick 6.5-Turn Bare-Steel Coil Spring Legs (pivot at bottom Z=0 -> scales smoothly on charge/jump!)
    for(int I=0;I<2;++I)
    {
        Legs[I]=Node(this,Body,FVector(0,Pad(I).Y,-StartHeight));
        Coils[I]=CharMesh(Legs[I],TEXT("SM_Courier_Spring"),FVector::ZeroVector);
    }
}

void ACourier::MakeCourse()
{
    using namespace Street;
    if(Course) Course->Destroy();
    Course=GetWorld()->SpawnActor<AActor>();
    auto* Root=Node(Course,nullptr,FVector::ZeroVector);
    Root->SetWorldRotation(FRotator(0,bSide?30:0,0));
    Rings.Reset();
    Surfaces.Reset();
    CourseMaterials.Reset();
    Wall=Floor=nullptr;
    RoadMesh=HouseWallMesh=nullptr;
    for(int I=0; I<2; ++I) SidewalkMeshes[I]=RoofMeshes[I]=nullptr;
    if(Stage) MakeStage(Root);
    else MakePractice(Root);

    // Non-colliding Kitsch Vista Backdrop StaticMesh attached to Course (rotates with T!)
    VistaMesh=NewObject<UStaticMeshComponent>(Course);
    VistaMesh->SetupAttachment(Root);
    VistaMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    VistaMesh->SetGenerateOverlapEvents(false);
    VistaMesh->SetCanEverAffectNavigation(false);
    VistaMesh->SetCastShadow(true);
    VistaMesh->RegisterComponent();

    // Unlit 360-degree Gradient SkyDome + Glowing Sun Disc
    SkyDome=NewObject<UStaticMeshComponent>(Course);
    SkyDome->SetupAttachment(Root);
    SkyDome->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere")));
    SkyDome->SetRelativeScale3D(FVector(4500.0));
    SkyDome->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SkyDome->SetGenerateOverlapEvents(false);
    SkyDome->SetCanEverAffectNavigation(false);
    SkyDome->SetCastShadow(false);
    SkyDome->RegisterComponent();

    ApplyVista();
}

void ACourier::MakePractice(USceneComponent* Root)
{
    using namespace Street;
    // Exact invisible gameplay floor collider (42m x 32m, untouched for Check.cmd physics)
    Floor=Solid(Root,{0,0,-25},{4200,3200,50});
    Surfaces.Add(Floor);
    // Compact visual boulevard road (-10m..+13.5m) so lakeside/desert vistas open right past the house
    RoadMesh=Shape(Root,{175,0,-4},{2350,635,8},0x597193);
    for(int S:{-1,1})
    {
        Shape(Root,{175,305.*S,0},{2350,8,2},Cream);
        SidewalkMeshes[S<0?0:1]=Shape(Root,{175,372.*S,1},{2350,126,10},0xCEDBD0);
        for(int I=-5;I<=8;++I)
            Shape(Root,{I*105.,S*195.,1},{54,6,1},Gold);
    }
    for(int I=0;I<3;++I)
        for(int S:{-1,1})
            Shape(Root,{I*110.+166,S*22.,1},{57,11,1},Cream,{0,-S*45.,0});
    // One 200 x 300 cm porch, 700 cm from the start. Only the cabinet sweeps this volume.
    Goal=Node<UBoxComponent>(Course,Root,{700,0,119});
    Goal->SetBoxExtent({100,150,119});
    Goal->SetCollisionObjectType(ECC_WorldDynamic);
    Goal->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Goal->SetCollisionResponseToAllChannels(ECR_Overlap);
    Goal->SetGenerateOverlapEvents(false);
    auto* Pickup=Node<UBoxComponent>(Course,Root,{355,0,413});
    Rings.Add(Pickup);
    Pickup->SetBoxExtent({35,47,56});
    Pickup->SetCollisionObjectType(ECC_WorldDynamic);
    Pickup->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Pickup->SetCollisionResponseToAllChannels(ECR_Overlap);
    Pickup->SetGenerateOverlapEvents(false);
    Shape(Pickup,{0,0,0},{78,78,14},Gold,{90,0,0},TEXT("Cylinder"));
    Shape(Pickup,{-9,0,0},{64,64,7},Ink,{90,0,0},TEXT("Cylinder"));
    Shape(Pickup,{-14,0,0},{5,42,10},Mint);
    Shape(Pickup,{-14,0,0},{5,10,42},Mint);
    Shape(Pickup,{0,0,41},{14,26,12},Gold);
    Shape(Root,{700,0,1},{200,300,1},Teal);
    for(int S:{-1,1})
    {
        Shape(Root,{700,S*146.,2},{200,8,2},Mint);
        Shape(Root,{700+95.*S,0,2},{10,300,2},Mint);
        Shape(Root,{796,S*145.,118},{13,13,236},Mint);
    }
    Shape(Root,{796,0,236},{14,304,12},Mint);
    Solid(Root,{1019,0,216},{266,665,432});
    HouseWallMesh=Shape(Root,{987,0,216},{330,665,432},0xFFCD86);
    Shape(Root,{820,0,120},{16,160,240},Cream);
    Shape(Root,{810,0,110},{15,136,220},Teal);
    Shape(Root,{800,0,151},{6,94,72},Glass);
    Ball(Root,{796,48,95},{11,11,11},Gold);
    for(int S:{-1,1})
    {
        Shape(Root,{817,221.*S,152},{16,132,137},Cream);
        Shape(Root,{807,221.*S,152},{10,109,115},Blue);
        Shape(Root,{801,221.*S,152},{5,109,6},Cream);
        Shape(Root,{801,221.*S,152},{5,6,115},Cream);
        RoofMeshes[S<0?0:1]=Shape(Root,{985,175.*S,471},{440,393,31},Red,{-0.,0,19.*S});
    }
    Shape(Root,{795,0,295},{40,180,59},Ink);
    for(int S:{-1,1})
        Shape(Root,{769,S*19.,296},{9,50,11},Mint,{0,0,-S*35.});
    // A low wall leaves the center lane clear.
    Wall=Solid(Root,{493,238,57},{438,26,114});
    auto* Rebound=NewObject<UPhysicalMaterial>(this);
    Rebound->Restitution=0.82f;
    Rebound->bOverrideRestitutionCombineMode=true;
    Rebound->RestitutionCombineMode=EFrictionCombineMode::Max;
    Wall->SetPhysMaterialOverride(Rebound);
    Shape(Root,{493,238,57},{438,26,114},0xBF6249);
    Shape(Root,{493,238,109},{440,29,10},Cream);
    for(int I=0;I<4;++I) Shape(Root,{305.+125*I,238,57},{11,29,112},0x904338);
    // Chimney & striped canopy
    Shape(Root,{1020,222,522},{72,69,182},0x99443D);
    Shape(Root,{1020,222,610},{87,85,19},Cream);
    for(int I=-5;I<=5;++I)
        Shape(Root,{794,I*21.,342},{97,21,13},I%2?Red:Cream,{14,0,0});
}

void ACourier::ApplyVista()
{
    using namespace Street;
    if(!Course || !VistaMesh || !SkyDome) return;

    struct FThemeSpec
    {
        const TCHAR* MeshPath;
        const TCHAR* RoadMat;
        const TCHAR* HouseMat;
        const TCHAR* RoofMat;
        uint32 Horizon, Mid, Zenith, SunCol, FogCol, LightCol, SkyCol, LowerCol;
        FVector SunDir; // Unit vector pointing FROM origin TOWARD the sun in Course space (+X fwd, +Y right, +Z up)
        float SunGlow, SunIntensity, SkyIntensity, FogDensity, FogStart, FogMax;
    };

    static const FThemeSpec Themes[3]={
        // 0: City Daytime (Bright azure sky, front-left daylight, diorama cardboard + foam + toy plastic)
        {
            TEXT("/CoilCourier/Vistas/Meshes/SM_Vista_City.SM_Vista_City"),
            TEXT("MI_K_RoadCity"), TEXT("MI_K_HouseClayCity"), TEXT("MI_K_ToyRoof"),
            0xDAF0FF, 0x5BB2F5, 0x1664C8, 0xFFFCEB, 0xB8E0FC, 0xFFF8EB, 0xB8DCFA, 0x526E85,
            FVector(-0.48,-0.55,0.68), 0.55f, 3.4f, 0.90f, 0.0040f, 4500.f, 0.65f
        },
        // 1: Forest & Lake Morning (Golden low morning sun over alpine lake, shiny plastic pines vs granite/wood)
        {
            TEXT("/CoilCourier/Vistas/Meshes/SM_Vista_Forest.SM_Vista_Forest"),
            TEXT("MI_K_RoadForest"), TEXT("MI_K_HouseClayFor"), TEXT("MI_K_ToyRoof"),
            0xFFF0CF, 0x82CEF2, 0x327FD6, 0xFFE8A4, 0xD2ECF4, 0xFFEBBE, 0xC6E4F2, 0x3F6168,
            FVector(0.83,0.48,0.28), 1.15f, 3.3f, 1.05f, 0.0065f, 3600.f, 0.68f
        },
        // 2: Desert Sunset (Fiery golden-amber sunset, cracked desert mud vs glazed ceramic cacti & clay mesas)
        {
            TEXT("/CoilCourier/Vistas/Meshes/SM_Vista_Desert.SM_Vista_Desert"),
            TEXT("MI_K_RoadDesert"), TEXT("MI_K_HouseClayDes"), TEXT("MI_K_ToyRoofDes"),
            0xFFCB70, 0xE86A44, 0x2B2F70, 0xFFE694, 0xEE9860, 0xFFB466, 0xD89A74, 0x623B2B,
            FVector(0.915,-0.34,0.20), 1.45f, 3.6f, 1.05f, 0.0055f, 4000.f, 0.70f
        },
    };

    const FThemeSpec& T=Themes[FMath::Clamp(Vista,0,2)];

    if(auto* SM=LoadObject<UStaticMesh>(nullptr,T.MeshPath))
        VistaMesh->SetStaticMesh(SM);

    // Keep painted terrain from the practice backdrop below the playable gaps.
    VistaMesh->SetRelativeLocation(Stage ? FVector(0,0,Stage<=3?-185.:-605.) : FVector::ZeroVector);
    ApplyMat(RoadMesh,T.RoadMat);
    ApplyMat(SidewalkMeshes[0],TEXT("MI_K_SidewalkCity"));
    ApplyMat(SidewalkMeshes[1],TEXT("MI_K_SidewalkCity"));
    ApplyMat(HouseWallMesh,T.HouseMat);
    ApplyMat(RoofMeshes[0],T.RoofMat);
    ApplyMat(RoofMeshes[1],T.RoofMat);

    // Rotate SunDir into world space when right-30 course (T) is active
    const FRotator CourseYaw(0,bSide?30.:0.,0);
    const FVector WorldSunDir=CourseYaw.RotateVector(T.SunDir).GetSafeNormal();

    if(auto* SkyBase=KitschMat(TEXT("M_KitschSkyDome")))
    {
        auto* SkyDyn=UMaterialInstanceDynamic::Create(SkyBase,SkyDome);
        SkyDyn->SetVectorParameterValue(TEXT("HorizonColor"),Color(T.Horizon));
        SkyDyn->SetVectorParameterValue(TEXT("MidColor"),Color(T.Mid));
        SkyDyn->SetVectorParameterValue(TEXT("ZenithColor"),Color(T.Zenith));
        SkyDyn->SetVectorParameterValue(TEXT("SunColor"),Color(T.SunCol));
        SkyDyn->SetVectorParameterValue(TEXT("SunDir"),FLinearColor(WorldSunDir.X,WorldSunDir.Y,WorldSunDir.Z,1.f));
        SkyDyn->SetScalarParameterValue(TEXT("SunGlow"),T.SunGlow);
        SkyDome->SetMaterial(0,SkyDyn);
    }

    // Update level's DirectionalLight_0 dynamically
    for(TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It)
    {
        if(auto* Comp=Cast<UDirectionalLightComponent>(It->GetLightComponent()))
        {
            Comp->SetMobility(EComponentMobility::Movable);
            It->SetActorRotation((-WorldSunDir).Rotation());
            Comp->SetLightColor(Color(T.LightCol));
            Comp->SetIntensity(T.SunIntensity);
        }
    }

    // Spawn/update SkyLight + ExponentialHeightFog actor dynamically
    if(!IsValid(Atmosphere))
    {
        Atmosphere=GetWorld()->SpawnActor<AActor>();
        auto* AtmRoot=Node(Atmosphere,nullptr,FVector::ZeroVector);
        auto* SkyL=NewObject<USkyLightComponent>(Atmosphere);
        SkyL->SetupAttachment(AtmRoot);
        SkyL->SetMobility(EComponentMobility::Movable);
        SkyL->SourceType=SLS_CapturedScene;
        SkyL->bLowerHemisphereIsBlack=false;
        SkyL->RegisterComponent();

        auto* Fog=NewObject<UExponentialHeightFogComponent>(Atmosphere);
        Fog->SetupAttachment(AtmRoot);
        Fog->SetMobility(EComponentMobility::Movable);
        Fog->RegisterComponent();
    }

    if(auto* SkyL=Atmosphere->FindComponentByClass<USkyLightComponent>())
    {
        SkyL->SetLightColor(Color(T.SkyCol));
        SkyL->SetIntensity(T.SkyIntensity);
        SkyL->SetLowerHemisphereColor(Color(T.LowerCol));
        SkyL->RecaptureSky();
    }
    if(auto* Fog=Atmosphere->FindComponentByClass<UExponentialHeightFogComponent>())
    {
        Fog->SetFogInscatteringColor(Color(T.FogCol));
        Fog->SetFogDensity(T.FogDensity);
        Fog->SetFogHeightFalloff(0.055f);
        Fog->SetStartDistance(T.FogStart);
        Fog->SetFogMaxOpacity(T.FogMax);
    }
}

void ACourier::Scatter()
{
    using namespace Street;
    const FVector BaseVel=Body->GetPhysicsLinearVelocity();
    const FVector Fwd=GetActorForwardVector();
    const FVector Right=GetActorRightVector();
    const FVector Up=GetActorUpVector();

    auto SetupDebrisCol=[](UPrimitiveComponent* Prim)
    {
        Prim->SetCollisionProfileName(TEXT("PhysicsActor"));
        Prim->SetCollisionResponseToChannel(ECC_PhysicsBody,ECR_Ignore);
        Prim->SetCollisionResponseToChannel(ECC_Visibility,ECR_Ignore);
        Prim->SetCollisionResponseToChannel(ECC_WorldDynamic,ECR_Ignore);
        Prim->SetGenerateOverlapEvents(false);
    };

    // 0, 1: Two Detached Thick Steel Coil Springs flying outward-downward!
    for(int I=0;I<2;++I)
    {
        auto* Part=GetWorld()->SpawnActor<AActor>();
        const FVector SpringOrigin=Legs[I]->GetComponentLocation();
        const FVector Center=SpringOrigin+Up*(RestSpringLen*0.5);
        auto* Base=Node<UBoxComponent>(Part,nullptr,Center);
        Base->SetBoxExtent({22,22,29});
        SetupDebrisCol(Base);
        Base->SetWorldRotation(GetActorQuat());
        CharMesh(Base,TEXT("SM_Courier_Spring"),FVector(0,0,-RestSpringLen*0.5));
        Base->SetSimulatePhysics(true);
        Base->SetPhysicsLinearVelocity(BaseVel+Fwd*(-155.)+Right*(I?280.:-280.)+Up*320.);
        Base->SetPhysicsAngularVelocityInDegrees({440.,I?320.:-320.,140.});
        Debris.Add(Part);
    }

    // 2: Detached Bishoujo Head + Red Pizza Delivery Cap blasting SKYWARD & tumbling!
    if(HeadMesh)
    {
        auto* Part=GetWorld()->SpawnActor<AActor>();
        auto* Base=Node<USphereComponent>(Part,nullptr,HeadMesh->GetComponentLocation());
        Base->InitSphereRadius(30.f);
        SetupDebrisCol(Base);
        Base->SetWorldRotation(HeadMesh->GetComponentQuat());
        CharMesh(Base,TEXT("SM_Courier_Head"),FVector::ZeroVector);
        Base->SetSimulatePhysics(true);
        Base->SetPhysicsLinearVelocity(BaseVel+Up*590.+Fwd*(-185.)+Right*95.);
        Base->SetPhysicsAngularVelocityInDegrees({360.,-540.,280.});
        Debris.Add(Part);
    }

    // 3, 4: Detached Left & Right Clay-Gray Muscular Arms blasting violently OUTWARD!
    for(int I=0;I<2;++I)
    {
        if(!ArmMeshes[I]) continue;
        const double Sign=I?1.:-1.;
        auto* Part=GetWorld()->SpawnActor<AActor>();
        auto* Base=Node<UBoxComponent>(Part,nullptr,ArmMeshes[I]->GetComponentLocation());
        Base->SetBoxExtent({20,20,72});
        SetupDebrisCol(Base);
        Base->SetWorldRotation(ArmMeshes[I]->GetComponentQuat());
        CharMesh(Base,I?TEXT("SM_Courier_ArmR"):TEXT("SM_Courier_ArmL"),FVector::ZeroVector);
        Base->SetSimulatePhysics(true);
        Base->SetPhysicsLinearVelocity(BaseVel+Right*(Sign*430.)+Up*(360.+I*35.)+Fwd*(-95.));
        Base->SetPhysicsAngularVelocityInDegrees({Sign*390.,-Sign*260.,Sign*480.});
        Debris.Add(Part);
    }

    // Explosion fireball & comic star rays bursting right from the Bomb Collar!
    Flare=GetWorld()->SpawnActor<AActor>();
    const FVector BurstPos=Bomb?Bomb->GetComponentLocation():GetActorLocation();
    auto* Boom=Node(Flare,nullptr,BurstPos);
    Ball(Boom,{0,0,0},{215,215,215},Gold);
    for(int I=0;I<12;++I)
    {
        FVector Ray=FRotator((I%4)*25.-30.,I*137.,0).Vector();
        Shape(Boom,Ray*131,{111,21,24},I%2?Red:Gold,Ray.Rotation(),TEXT("Cube"),3.f);
    }
}

void ACourier::AnimateBurst(double Now)
{
    if(!IsValid(Flare)) return;
    const double Age=Now-BurstAt;
    if(Age>.32) { Flare->Destroy(); Flare=nullptr; }
    else Flare->SetActorScale3D(FVector(.24+Age*4));
}
