#include "Courier.h"
#include "StageData.h"
#include "Street.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#if WITH_EDITOR
#include "StaticMeshCompiler.h"
#endif

namespace Stages
{
using namespace Street;

// Blender and the FBX importer disagree on +Y. Mirror only the artwork.
static UStaticMeshComponent* Model(USceneComponent* Parent,const TCHAR* Name,FVector P,
    FVector Scale=FVector::OneVector,FRotator Rotation=FRotator::ZeroRotator)
{
    const FString Path=FString::Printf(TEXT("/CoilCourier/Stages/Meshes/SM_%s.SM_%s"),Name,Name);
    auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path);
    if(!ensureMsgf(Mesh,TEXT("Missing stage mesh %s"),*Path)) return nullptr;
#if WITH_EDITOR
    if(Mesh->IsCompiling()) FStaticMeshCompilingManager::Get().FinishCompilation({&Mesh,1});
#endif
    auto* M=NewObject<UStaticMeshComponent>(Parent->GetOwner());
    M->SetupAttachment(Parent);
    M->SetStaticMesh(Mesh);
    M->SetRelativeTransform(FTransform(Rotation,P,Scale*FVector(1,-1,1)));
    M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    M->SetGenerateOverlapEvents(false);
    M->SetCanEverAffectNavigation(false);
    M->RegisterComponent();
    return M;
}

static UBoxComponent* Trigger(USceneComponent* Root,FVector Center,FVector Size)
{
    auto* Box=Node<UBoxComponent>(Root->GetOwner(),Root,Center);
    Box->SetBoxExtent(Size*.5);
    Box->SetCollisionObjectType(ECC_WorldDynamic);
    Box->SetCollisionResponseToAllChannels(ECR_Overlap);
    Box->SetGenerateOverlapEvents(false);
    Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    return Box;
}

static void BuildBackdrop(USceneComponent* Root,EBackdrop Kind,const FBox& Bounds)
{
    const double MidX=Bounds.GetCenter().X;
    const double SpanX=FMath::Max(6200.,Bounds.GetSize().X+3600.);
    if(Kind==EBackdrop::ForestLake)
    {
        auto* Lake=Shape(Root,{MidX,0,-234},{SpanX,5500,28},0x43BADA);
        ApplyMat(Lake,TEXT("MI_K_AlpineLake"));
        for(int Side:{-1,1})
        {
            for(int I=0;I<5;++I)
            {
                const FVector P(280.+680*I,Side*(1280.+275*(I%2)),-245.);
                const double S=.78+.17*((I+Side+2)%3);
                Model(Root,TEXT("Forest_SteppingStone"),P,{2.8,2.5,1});
                Model(Root,TEXT("Forest_ToyPine"),P+FVector(0,0,132),FVector(S));
                Model(Root,TEXT("Forest_ToyPine"),P+FVector(-108,92,132),FVector(S*.62));
            }
        }
    }
    else if(Kind==EBackdrop::DesertCanyon)
    {
        ApplyMat(Shape(Root,{MidX,0,-530},{SpanX+600.,5700,30},0xBC6044),TEXT("MI_K_CrackedDesert"));
        for(int I=0; I<5; ++I)
            for(int S:{-1,1})
            {
                const FVector P(220.+I*820,S*1630.+(I%2)*290-180,-535.);
                const double H=2.25+(I%3)*1.4;
                Model(Root,TEXT("Desert_MesaPlatform"),P,{1.25,1.2,H});
                Model(Root,TEXT("Desert_CeramicCactus"),P+FVector(0,0,H*140.),FVector(1.4));
            }
    }
    else if(Kind==EBackdrop::NeonCity)
    {
        Shape(Root,{MidX,0,-540},{SpanX+800.,6200,30},0x0C112B,FRotator::ZeroRotator,TEXT("Cube"),0.12f);
        // Stagger the distant skyline behind the shorter street-facing row.
        for(int I=0; I<14; ++I)
            for(int S:{-1,1})
            {
                const int Row=I%2;
                const double BX=MidX+(I-6.5)*390.;
                const double BY=S*(1540.+Row*950.+(I/2%2)*210.);
                const double BH=670.+Row*780.+(I%3)*285.;
                Shape(Root,{BX,BY,-540.+BH*0.5},{340,340,BH},0x131A3C,FRotator::ZeroRotator,TEXT("Cube"),0.18f);
                const uint32 NeonCol=(I+S)%2 ? NeonPink : NeonCyan;
                Shape(Root,{BX,BY-S*174.,-540.+BH-60.},{352,14,22},NeonCol,FRotator::ZeroRotator,TEXT("Cube"),2.4f);
                Shape(Root,{BX,BY-S*174.,-540.+BH*0.55},{220,10,16},Gold,FRotator::ZeroRotator,TEXT("Cube"),1.8f);
            }
    }
    else if(Kind==EBackdrop::SkyClouds)
    {
        // Soft sunlit low-poly cloud floor far below the sky factory islands
        for(int I=0; I<7; ++I)
            for(int S:{-1,1})
            {
                const double CX=180.+I*740.;
                const double CY=S*(1680.+(I%2)*380.);
                const double CZ=-780.+(I%3)*95.;
                Model(Root,TEXT("Sky_CloudPuff"),{CX,CY,CZ},{1.15,1.1,.85},{0,I*27.,0});
            }
    }
}

static void Supports(USceneComponent* Root,EBackdrop Backdrop,const FPart& Part,double DoorX)
{
    if(!Part.bSupport) return;
    const FVector D=Part.Size;
    const FVector Top=Part.Center+FVector(0,0,D.Z*.5);
    if(Backdrop==EBackdrop::CityOpen)
    {
        const double H=Top.Z-D.Z+636.;
        const FVector P(Top.X,Top.Y,-636.+H*.5);
        Shape(Root,P,{D.X-16,D.Y-16,H},0xB57258);
        for(double Z=-530.; Z<Top.Z-D.Z-10.; Z+=98.)
            Shape(Root,{P.X,P.Y,Z},{D.X-6,D.Y-6,12},0x7F5047);
    }
    else if(Backdrop==EBackdrop::NeonCity)
    {
        const double H=Top.Z+540.;
        const FVector P(Top.X,Top.Y,Top.Z-H*0.5-18.);
        Shape(Root,P,{D.X-20,D.Y-20,H},0x172046,FRotator::ZeroRotator,TEXT("Cube"),0.18f);
        for(int I=0; I<4; ++I)
            Shape(Root,{Top.X,Top.Y,Top.Z-90.-I*120.},{D.X-8,D.Y-8,10},I%2?NeonCyan:NeonPink,FRotator::ZeroRotator,TEXT("Cube"),1.6f);
    }
    else if(Backdrop==EBackdrop::ForestLake)
    {
        if(Part.Visual==EVisual::ForestStone || Part.Visual==EVisual::ForestBluff)
            Model(Root,TEXT("Forest_SteppingStone"),{Top.X,Top.Y,-245},{D.X/225.,D.Y/225.,1.72});
        else
            for(int X:{-1,1})
                for(int Y:{-1,1})
                {
                    const double H=Top.Z+200.;
                    Shape(Root,{Top.X+D.X*.37*X,Top.Y+D.Y*.36*Y,Top.Z-40.-H/2},{28,28,H},0x784733);
                }
    }
    else if(Backdrop==EBackdrop::DesertCanyon)
    {
        Model(Root,TEXT("Desert_MesaPlatform"),{Top.X,Top.Y,-547},{D.X/506.,D.Y/480.,(Top.Z-D.Z+547.)/140.});
    }

    // Subtle landing alignment markers on intermediate playable islands
    if(Part.Type!=Ground || Top.X<270 || Top.X>=DoorX) return;
    for(int I:{-1,1})
    {
        const FVector P=Top+FVector(0,I*(D.Y*.5-32.),3.);
        Shape(Root,P,{D.X*.29,8,2},Cream);
        Shape(Root,P-FVector(0,I*11.,0),{D.X*.17,6,2},Gold);
    }
}

// The complete solid is always visible. All trim is cosmetic and inset from travel lanes.
static UStaticMeshComponent* DressBlocker(USceneComponent* Root,const FPart& Part,EBackdrop Theme)
{
    const FVector P=Part.Center,D=Part.Size;
    const bool Night=Theme==NeonCity;
    uint32 Base=0x496287, Edge=Cream, Accent=Gold;
    switch(Theme)
    {
    case CityOpen:     Base=0xB64738; Edge=Navy; Accent=Cream; break;
    case ForestLake:   Base=0x995F39; Edge=0x52322B; Accent=Gold; break;
    case DesertCanyon: Base=0xB95432; Edge=0x743533; Accent=0xFFB863; break;
    case NeonCity:     Base=0x26235A; Edge=NeonCyan; Accent=NeonPink; break;
    case SkyClouds:    break;
    }
    auto* Main=Shape(Root,P,D,Base);
    auto Trim=[&](FVector Offset,FVector Size,uint32 Color,double Roll=0.)
    {
        Shape(Root,P+Offset,Size,Color,{0,0,Roll},TEXT("Cube"),Night ? 1.9f : .38f);
    };
    for(int Sign:{-1,1})
    {
        Trim({0,0,Sign*(D.Z*.5-20.)},{D.X+4,D.Y+4,40},Edge);
        Trim({0,0,Sign*(D.Z*.5-62.)},{D.X+6,D.Y+6,22},Accent);
    }
    if(Theme==DesertCanyon)
    {
        // Broken strata in the sandstone.
        for(int I=0; I<5; ++I)
            Trim({0,0,D.Z*(I-2)*.155},{D.X+3,D.Y+3,I%2 ? 26. : 58.},I%2 ? Edge : Accent);
    }
    else
    {
        for(int Side:{-1,1})
        {
            const double X=Side*(D.X*.5+1.);
            Trim({0,Side*(D.Y*.5-12.),0},{D.X+4,18,D.Z-150.},Edge);
            if(Theme==CityOpen)
            {
                // Mail envelope sign on both faces of the billboard.
                const double W=D.Y*.72;
                Trim({X,0,0},{4,W,W*.56},Cream);
                for(int Arm:{-1,1})
                    Trim({X+Side*3.,Arm*W*.22,W*.1},{5,W*.52,W*.047},Navy,Arm*31.);
            }
            else if(Theme==ForestLake)
            {
                for(int I=-2; I<=2; ++I)
                    Trim({X,0,D.Z*.155*I},{4,D.Y-18.,24},Edge);
                Trim({X+Side*2.,0,0},{4,D.Y*.86,30},Accent,Side*36.);
            }
            else
            {
                for(int I=-2; I<=2; ++I)
                    Trim({X,0,I*80.},{4,FMath::Min(160.,D.Y*.62),34},Accent,-28.);
            }
        }
    }
    return Main;
}

static UStaticMeshComponent* DressPart(USceneComponent* Parent,const FPart& Part,bool bLocalPivot=false)
{
    const FVector D=Part.Size;
    const FVector P=bLocalPivot ? FVector::ZeroVector : Part.Center;
    const FVector Bottom=P-FVector(0,0,D.Z*0.5);
    const FVector Top=P+FVector(0,0,D.Z*0.5);
    switch(Part.Visual)
    {
    case EVisual::None: return nullptr;
    case EVisual::CityRoad:
    case EVisual::CityRoadOffset:
    {
        const bool bOff=(Part.Visual==EVisual::CityRoadOffset);
        const FVector Z(0,0,bOff ? -.45 : 0.);
        auto* M=Shape(Parent,P+Z,D,0x627390);
        ApplyMat(M,TEXT("MI_K_RoadCity"));
        if(!bOff)
        {
            for(int Side:{-1,1})
            {
                const double Y=Side*(D.Y*.5-27);
                Shape(Parent,Top+FVector(0,Y,.2),{D.X,40,1},0xD7DCD9);
                for(int I=0;I<D.X/135.-1;++I)
                    Shape(Parent,Top+FVector(85.+I*135.-D.X*.5,Y*.79,.6),{66,8,1},Gold);
            }
        }
        return M;
    }
    case EVisual::CityRooftop:
    {
        auto* M=Model(Parent,TEXT("City_RooftopPad"),Top-FVector(0,0,200),{D.X/360.,D.Y/400.,1.});
        if(Top.Z>200)
        {
            const double H=Top.Z-200;
            Shape(Parent,{Top.X,Top.Y,H/2},{D.X,D.Y,H},0xD8916E);
            for(double Z=50; Z<H; Z+=96)
                for(int Col=-1; Col<=1; ++Col)
                    Shape(Parent,{Top.X-D.X*.5,Top.Y+Col*92,Z},{5,54,52},0x325882);
        }
        return M;
    }
    case EVisual::CityBarrier: return Model(Parent,TEXT("City_CrosswalkBarrier"),Bottom);
    case EVisual::CityRebound: return Model(Parent,TEXT("City_ReboundWall"),Bottom,{D.X/440.,D.Y/26.,D.Z/120.},Part.Rotation);
    case EVisual::CityWall:
    case EVisual::CityCornerBlock:
    {
        auto* M=Shape(Parent,P,D,0xCD8262);
        ApplyMat(M,TEXT("MI_K_HouseClayCity"));
        Shape(Parent,P+FVector(0,0,D.Z/2-5),{D.X+5,D.Y+5,10},Cream);
        if(Part.Visual==EVisual::CityCornerBlock)
            for(int I=-1;I<=1;++I)
                Shape(Parent,P+FVector(I*112.,-182,10),{78,8,100},0x2572AF);
        return M;
    }
    case EVisual::ForestStone: return Model(Parent,TEXT("Forest_SteppingStone"),Top-FVector(0,0,140),{D.X/190.,D.Y/190.,1.});
    case EVisual::ForestPier:  return Model(Parent,TEXT("Forest_WoodPier"),Top-FVector(0,0,90),{D.X/320.,D.Y/300.,1.});
    case EVisual::ForestIce:   return Model(Parent,TEXT("Forest_IcePier"),Bottom,{D.X/520.,D.Y/340.,D.Z/50.});
    case EVisual::ForestRamp:  return Model(Parent,TEXT("Forest_LogRamp"),P-FVector(0,0,32));
    case EVisual::ForestBluff: return Model(Parent,TEXT("Forest_CliffBluff"),Top-FVector(0,0,280));
    case EVisual::ForestRebound:
    {
        auto* M=Shape(Parent,P+FVector(0,0,23),{D.X,20,45},0xF26545);
        Shape(Parent,P+FVector(0,0,42),{D.X,24,8},Cream);
        return M;
    }
    case EVisual::ForestWall:  return Model(Parent,TEXT("Forest_SteppingStone"),Bottom,{D.X/190.,D.Y/190.,D.Z/140.});
    case EVisual::DesertMesa:
    {
        const double H=FMath::Max(140.,Top.Z);
        return Model(Parent,TEXT("Desert_MesaPlatform"),Top-FVector(0,0,H),{D.X/420.,D.Y/400.,H/140.});
    }
    case EVisual::DesertSalt:   return Model(Parent,TEXT("Desert_SaltFlatDeck"),Bottom,{D.X/520.,D.Y/340.,D.Z/140.});
    case EVisual::DesertBumper: return Model(Parent,TEXT("Desert_PinballBumper"),Bottom,{D.X/420.,D.Y/36.,D.Z/240.},Part.Rotation);
    case EVisual::DesertCactus: return Model(Parent,TEXT("Desert_CeramicCactus"),Bottom,{1.35,.78,.92});
    case EVisual::NeonRoad:
    case EVisual::NeonRooftop:
    {
        auto* M=Shape(Parent,P,D,0x192347,FRotator::ZeroRotator,TEXT("Cube"),0.22f);
        Shape(Parent,Top-FVector(0,0,3),{D.X+4,D.Y+4,6},0x283668,FRotator::ZeroRotator,TEXT("Cube"),0.35f);
        for(int S:{-1,1})
            Shape(Parent,Top+FVector(0,S*(D.Y*0.5-10),2),{D.X-16,12,4},S<0?NeonCyan:NeonPink,FRotator::ZeroRotator,TEXT("Cube"),2.2f);
        return M;
    }
    case EVisual::NeonBumper:
    {
        auto* M=Model(Parent,TEXT("Desert_PinballBumper"),Bottom,{D.X/420.,D.Y/36.,D.Z/240.},Part.Rotation);
        Shape(Parent,Top+FVector(0,0,6),{D.X,D.Y+10,12},NeonPink,Part.Rotation,TEXT("Cube"),2.4f);
        return M;
    }
    case EVisual::NeonWall:
        return Shape(Parent,P,D,0x1A2248,Part.Rotation,TEXT("Cube"),0.35f);
    case EVisual::SkyIsland:
    case EVisual::SkyDeck:
        return Model(Parent,TEXT("Sky_CloudIsland"),Top-FVector(0,0,140),{D.X/420.,D.Y/400.,1.});
    case EVisual::SkyBumper:
        return Model(Parent,TEXT("City_ReboundWall"),Bottom,{D.X/440.,D.Y/26.,D.Z/120.},Part.Rotation);
    case EVisual::GimmickLaunchPad:
        return Model(Parent,TEXT("Gimmick_LaunchPad"),Bottom,{D.X/200.,D.Y/200.,D.Z/44.},Part.Rotation+FRotator(0,180,0));
    case EVisual::GimmickMoving:
        return Model(Parent,TEXT("Gimmick_MovingDeck"),Bottom,{D.X/320.,D.Y/280.,D.Z/50.},Part.Rotation);
    case EVisual::GimmickCrumble:
        return Model(Parent,TEXT("Gimmick_CrumblePad"),Bottom,{D.X/260.,D.Y/260.,D.Z/50.},Part.Rotation);
    case EVisual::GimmickBreakGlass:
        return Model(Parent,TEXT("Gimmick_BreakGlass"),Bottom,{D.X/40.,D.Y/260.,D.Z/300.},Part.Rotation);
    default:
        return Shape(Parent,P,D,0x627390,Part.Rotation);
    }
}
} // namespace Stages

void ACourier::AddTimePickup(USceneComponent* Root,FVector Center,double Yaw)
{
    auto* Trigger=Stages::Trigger(Root,Center,{70,94,112});
    Rings.Add(Trigger);
    auto& Art=TimeVisuals.AddDefaulted_GetRef();
    Art.Facing=Yaw;
    Art.Watch=Stages::Model(Trigger,TEXT("Pickup_PocketWatch"),FVector::ZeroVector);
    Art.Bubble=Stages::Model(Trigger,TEXT("Pickup_Bubble"),FVector::ZeroVector);
    if(Art.Bubble)
    {
        Art.Bubble->SetCastShadow(false);
        Art.Film=Art.Bubble->CreateDynamicMaterialInstance(0);
    }
}

void ACourier::ResetTimePickups()
{
    Collected.Init(false,Rings.Num());
    PickupEpoch=GetWorld()->GetTimeSeconds();
    for(int32 I=0; I<Rings.Num(); ++I)
    {
        auto& Art=TimeVisuals[I];
        Art.PopStart=-1.;
        Rings[I]->SetVisibility(true,true);
        if(Art.Bubble) Art.Bubble->SetRelativeScale3D({1,-1,1});
        if(Art.Film) Art.Film->SetScalarParameterValue(TEXT("Visibility"),1.f);
    }
    AnimateTimePickups(PickupEpoch);
}

void ACourier::PopTimePickup(int32 Index,double Now)
{
    Collected[Index]=true;
    auto& Art=TimeVisuals[Index];
    if(Art.Watch) Art.Watch->SetVisibility(false);
    Art.PopStart=Now;
}

void ACourier::AnimateTimePickups(double Now)
{
    const double T=Now-PickupEpoch;
    for(int32 I=0; I<TimeVisuals.Num(); ++I)
    {
        auto& Art=TimeVisuals[I];
        if(Collected[I])
        {
            if(Art.PopStart<0.) continue;
            const double Age=FMath::Clamp((Now-Art.PopStart)/.2,0.,1.);
            if(Art.Bubble) Art.Bubble->SetRelativeScale3D(FVector(1,-1,1)*(1.+.45*Age*(2.-Age)));
            if(Art.Film) Art.Film->SetScalarParameterValue(TEXT("Visibility"),float(1.-Age*Age));
            if(Age>=1.)
            {
                if(Art.Bubble) Art.Bubble->SetVisibility(false);
                Art.PopStart=-1.;
            }
            continue;
        }
        const FVector Lift(0,0,12.*FMath::Sin(T*1.8*2.*UE_DOUBLE_PI+I*1.4));
        const double Yaw=Art.Facing-32.+FMath::Fmod(55.*T,360.);
        const double Tilt=12.*FMath::Sin(2.*T+I);
        if(Art.Watch) Art.Watch->SetRelativeLocationAndRotation(Lift,FRotator(0,Yaw,Tilt));
        if(Art.Bubble) Art.Bubble->SetRelativeLocation(Lift);
    }
}

FBox ACourier::StageBounds() const
{
    FBox B(EForceInit::ForceInit);
    B+=FVector::ZeroVector;
    if(Goal) B+=Goal->GetComponentLocation();
    if(Stage>0 && Stage<=Stages::Count())
    {
        const Stages::FStage& Data=Stages::Get(Stage);
        B+=Data.Door;
        for(const auto& Part : Data.Parts)
        {
            B+=Part.Center-Part.Size*0.5;
            B+=Part.Center+Part.Size*0.5;
        }
    }
    return B;
}

void ACourier::MakeStage(USceneComponent* Root)
{
    using namespace Stages;
    const FStage& Data=Get(Stage);
    const FWorldInfo& WInfo=World(Data.World);
    Vista=Data.World;
    Goal=Trigger(Root,Data.Door,Data.GoalSize);
    Street::Solid(Root,Data.House,Data.HouseSize);

    const FRotator Facing(0,Data.Yaw,0);
    const FVector Foot=Data.Door-FVector(0,0,Data.GoalSize.Z*.5);
    Model(Root,WInfo.GoalMesh,Foot+Facing.RotateVector(WInfo.GoalMatOffset),FVector::OneVector,Facing);

    for(const FRing& R : Data.Rings)
        AddTimePickup(Root,R.Pos,R.Yaw);

    for(const FPart& Part : Data.Parts)
    {
        auto* Mat=NewObject<UPhysicalMaterial>(Course);
        CourseMaterials.Add(Mat);
        Mat->Friction=Part.Friction;
        Mat->Restitution=Part.Bounce;
        Mat->bOverrideFrictionCombineMode=Mat->bOverrideRestitutionCombineMode=true;
        Mat->FrictionCombineMode=Part.Type==Grip?EFrictionCombineMode::Max:EFrictionCombineMode::Min;
        Mat->RestitutionCombineMode=Part.Type==Rebound?EFrictionCombineMode::Max:
            Part.Type==Frame?EFrictionCombineMode::Average:EFrictionCombineMode::Min;

        if(Part.Type==WindZone)
        {
            auto* Vol=Trigger(Root,Part.Center,Part.Size);
            FWindZoneState W;
            W.Volume=Vol;
            W.BaseBottom=Part.Center-FVector(0,0,Part.Size.Z*0.5);
            W.Size=Part.Size;
            W.Accel=Part.Vec;
            // Fit the 220 cm square shroud between nearby decks, preserving the full wind volume.
            if(Part.Visual==GimmickWind)
            {
                double Half=FMath::Min(93.5,FMath::Min(W.Size.X,W.Size.Y)*.5);
                for(const auto& Deck : Data.Parts)
                {
                    if(Deck.Type!=Ground && Deck.Type!=LaunchPad && Deck.Type!=Ice) continue;
                    const FVector Gap=(Part.Center-Deck.Center).GetAbs()-Deck.Size*.5;
                    const double Clearance=FMath::Max(Gap.X,Gap.Y);
                    if(Clearance>0.) Half=FMath::Min(Half,Clearance-5.);
                }
                const double Scale=FMath::Max(Half,35.)/110.;
                Model(Root,TEXT("Gimmick_WindFan"),W.BaseBottom-FVector(0,0,95),
                    {Scale,Scale,1.},Part.Rotation);
            }
            // Lightweight rising air-stream ribbons so players read updraft zones instantly
            for(int32 I=0; I<6; ++I)
            {
                const double Ang=(2.*UE_DOUBLE_PI*I)/6.;
                const double RX=FMath::Cos(Ang)*Part.Size.X*0.32;
                const double RY=FMath::Sin(Ang)*Part.Size.Y*0.32;
                auto* Bar=Street::Shape(Root,W.BaseBottom+FVector(RX,RY,80.+I*80.),{8,8,72},
                    I%2 ? Street::Mint : Street::Glass,FRotator::ZeroRotator,TEXT("Cube"),2.0f);
                W.Streaks.Add(Bar);
            }
            WindZones.Add(MoveTemp(W));
            continue;
        }

        if(Part.Type==Moving)
        {
            auto* Pivot=Street::Node(Course,Root,Part.Center);
            auto* Box=Street::Solid(Pivot,FVector::ZeroVector,Part.Size);
            Box->SetRelativeRotation(Part.Rotation);
            Box->SetPhysMaterialOverride(Mat);
            Surfaces.Add(Box);
            DressPart(Pivot,Part,true);
            FMovingPlatformState M;
            M.Pivot=Pivot;
            M.Box=Box;
            M.BaseCenter=Part.Center;
            M.Amp=Part.Vec;
            M.Rate=Part.Rate;
            M.Phase=Part.Phase;
            MovingPlatforms.Add(MoveTemp(M));
            continue;
        }

        if(Part.Type==Crumble)
        {
            auto* Pivot=Street::Node(Course,Root,Part.Center);
            auto* Box=Street::Solid(Pivot,FVector::ZeroVector,Part.Size);
            Box->SetRelativeRotation(Part.Rotation);
            Box->SetPhysMaterialOverride(Mat);
            Surfaces.Add(Box);
            DressPart(Pivot,Part,true);
            FCrumblePadState C;
            C.Pivot=Pivot;
            C.Box=Box;
            C.BaseCenter=Part.Center;
            if(Part.Vec.X>0.05) C.Delay=Part.Vec.X;
            C.DropDepth=Part.Vec.Y>10. ? Part.Vec.Y : 480.;
            CrumblePads.Add(MoveTemp(C));
            continue;
        }

        auto* Box=Street::Solid(Root,Part.Center,Part.Size);
        Box->SetRelativeRotation(Part.Rotation);
        Box->SetPhysMaterialOverride(Mat);
        auto* Mesh=Part.Visual==RouteBlocker ? DressBlocker(Root,Part,WInfo.Backdrop)
            : DressPart(Root,Part,false);

        if(Part.Type==LaunchPad)
        {
            FLaunchPadState LP;
            LP.Box=Box;
            LP.Impulse=Part.Vec;
            LaunchPads.Add(MoveTemp(LP));
            Supports(Root,WInfo.Backdrop,Part,Data.Door.X);
            continue;
        }

        if(Part.Type==Breakable)
        {
            FBreakableWallState BW;
            BW.Box=Box;
            BW.Mesh=Mesh;
            BW.Size=Part.Size;
            BW.MinSpeed=Part.Vec.X>50. ? Part.Vec.X : 580.;
            Breakables.Add(MoveTemp(BW));
            continue;
        }

        if(Part.Type==Ground || Part.Type==Grip || Part.Type==Ice || Part.Type==Ramp)
            Surfaces.Add(Box);
        if(Part.Type==Rebound)
            ReboundSurfaces.Add(Box);
        Supports(Root,WInfo.Backdrop,Part,Data.Door.X);
    }

    for(const FProp& Pr : Data.Props)
    {
        if(Pr.Mesh) Model(Root,Pr.Mesh,Pr.Pos,Pr.Scale,Pr.Rot);
        else Street::Shape(Root,Pr.Pos,Pr.Scale,Pr.Color,Pr.Rot,TEXT("Cube"),Pr.Glow);
    }

    BuildBackdrop(Root,WInfo.Backdrop,StageBounds());
}

void ACourier::ResetGimmicks()
{
    for(auto& LP : LaunchPads) LP.LastTriggeredAt=-10.;
    for(auto& M : MovingPlatforms)
    {
        if(IsValid(M.Pivot))
        {
            const FVector InitPos=M.BaseCenter+M.Amp*FMath::Sin(double(M.Phase));
            M.Pivot->SetRelativeLocation(InitPos,false,nullptr,ETeleportType::TeleportPhysics);
        }
    }
    for(auto& C : CrumblePads)
    {
        C.TriggeredAt=-1.;
        C.bFallen=false;
        if(IsValid(C.Pivot))
        {
            C.Pivot->SetRelativeLocation(C.BaseCenter,false,nullptr,ETeleportType::TeleportPhysics);
            C.Pivot->SetVisibility(true,true);
        }
        if(IsValid(C.Box)) C.Box->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    }
    for(auto& B : Breakables)
    {
        B.bBroken=false;
        if(IsValid(B.Box)) B.Box->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        if(IsValid(B.Mesh)) B.Mesh->SetVisibility(true,true);
    }
}

void ACourier::UpdateGimmicks(float Dt,double Now)
{
    // 1. Animate wind streaks even before start so players read airflow on ready screen
    for(auto& W : WindZones)
    {
        for(int32 I=0; I<W.Streaks.Num(); ++I)
        {
            if(!IsValid(W.Streaks[I])) continue;
            const double Ang=(2.*UE_DOUBLE_PI*I)/FMath::Max(1,W.Streaks.Num());
            const double RX=FMath::Cos(Ang)*W.Size.X*0.32;
            const double RY=FMath::Sin(Ang)*W.Size.Y*0.32;
            const double Cycle=FMath::Fmod(Now*1.35+I*0.17,1.0);
            const double Z=40.+Cycle*(W.Size.Z-80.);
            W.Streaks[I]->SetRelativeLocation(W.BaseBottom+FVector(RX,RY,Z));
        }
    }

    if(!bStarted || Finished()) return;
    const double RunT=Now-StartedAt;

    // 2. Deterministic sinusoidal moving platforms (+ carry standing courier)
    for(auto& M : MovingPlatforms)
    {
        if(!IsValid(M.Pivot)) continue;
        const FVector OldWorld=M.Pivot->GetComponentLocation();
        const FVector NewRel=M.BaseCenter+M.Amp*FMath::Sin(RunT*double(M.Rate)+double(M.Phase));
        M.Pivot->SetRelativeLocation(NewRel,false,nullptr,ETeleportType::TeleportPhysics);
        const FVector Delta=M.Pivot->GetComponentLocation()-OldWorld;
        if(Touch && StandingSurface==M.Box && Body->IsSimulatingPhysics() && !Delta.IsNearlyZero())
        {
            Body->AddWorldOffset(Delta,false,nullptr,ETeleportType::TeleportPhysics);
            Previous+=Delta;
        }
    }

    // 3. Crumbling pads: shake for Delay seconds after first touch, then collapse
    for(auto& C : CrumblePads)
    {
        if(!IsValid(C.Pivot) || !IsValid(C.Box)) continue;
        if(!C.bFallen && C.TriggeredAt<0. && Touch && StandingSurface==C.Box)
        {
            C.TriggeredAt=Now;
            Sound(TEXT("CrumbleWarn"),0.66f,1.f);
        }
        if(C.TriggeredAt>=0. && !C.bFallen)
        {
            const double Age=Now-C.TriggeredAt;
            if(Age>=C.Delay)
            {
                C.bFallen=true;
                C.Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Sound(TEXT("CrumbleDrop"),0.64f,1.f);
                SpawnPuff(C.Pivot->GetComponentLocation(),FVector(0,0,40),95,210,Street::Cream,0.34,0.45f);
            }
            else
            {
                const double Jitter=6.5*(0.4+0.6*(Age/C.Delay));
                const FVector Shake(FMath::Sin(Age*75.)*Jitter,FMath::Cos(Age*92.)*Jitter,0.);
                C.Pivot->SetRelativeLocation(C.BaseCenter+Shake,false,nullptr,ETeleportType::TeleportPhysics);
            }
        }
        else if(C.bFallen)
        {
            const double FallAge=Now-(C.TriggeredAt+C.Delay);
            const double Drop=FMath::Min(C.DropDepth,0.5*900.*FallAge*FallAge);
            C.Pivot->SetRelativeLocation(C.BaseCenter-FVector(0,0,Drop),false,nullptr,ETeleportType::TeleportPhysics);
            if(Drop>=C.DropDepth) C.Pivot->SetVisibility(false,true);
        }
    }

    // 4. LaunchPads: auto-catapult both normal courier & exploded cabinet
    if(Body->IsSimulatingPhysics())
    {
        const FVector Here=CabinetCenter();
        for(auto& LP : LaunchPads)
        {
            if(!IsValid(LP.Box) || Now-LP.LastTriggeredAt<0.28) continue;
            bool bHit=false;
            if(!bBlown)
            {
                for(int I=0; I<2; ++I)
                {
                    FHitResult Hit;
                    const FVector P=PadWorld(I);
                    if(GetWorld()->LineTraceSingleByChannel(Hit,P+FVector(0,0,8),P-FVector(0,0,Radius+10.),
                        ECC_Visibility,FCollisionQueryParams(NAME_None,false,this)) && Hit.GetComponent()==LP.Box)
                    { bHit=true; break; }
                }
            }
            if(!bHit)
            {
                FVector Closest=FVector::ZeroVector;
                const float Dist=LP.Box->GetClosestPointOnCollision(Here,Closest);
                if(Dist>=0.f && Dist<86.f && Here.Z>LP.Box->GetComponentLocation().Z)
                    bHit=true;
            }
            if(bHit)
            {
                LP.LastTriggeredAt=Now;
                // Deterministic crisp catapult velocity
                Body->SetPhysicsLinearVelocity(LP.Impulse);
                bTakingOff=true;
                bCharging=false;
                Charge=0.;
                if(!bBlown)
                {
                    bTrackingJump=true;
                    LastFlightRotation=GetActorQuat();
                    FlipDegrees=0.;
                }
                ReleasedAt=Now;
                Stroke=1.0;
                AddCameraShake(11.f);
                SpawnPuff(LP.Box->GetComponentLocation()+FVector(0,0,26),FVector(0,0,90),85,220,Street::Mint,0.32,1.2f);
                Sound(TEXT("PadBounce"),0.78f,1.f);
            }
        }
    }

    // 5. WindZones: smooth continuous updraft/crosswind acceleration (works in normal & burst flight!)
    if(Body->IsSimulatingPhysics())
    {
        const FVector Here=CabinetCenter();
        for(const auto& W : WindZones)
        {
            if(!IsValid(W.Volume)) continue;
            const FVector Local=W.Volume->GetComponentTransform().InverseTransformPosition(Here);
            const FVector Ext=W.Volume->GetUnscaledBoxExtent()+FVector(36,61,70);
            if(FMath::Abs(Local.X)<=Ext.X && FMath::Abs(Local.Y)<=Ext.Y && FMath::Abs(Local.Z)<=Ext.Z)
                Body->AddImpulse(W.Accel*Dt,NAME_None,true);
        }
    }

    // 6. Breakable tempered glass walls: shatter on high speed (>=MinSpeed) or exploded cabinet
    if(Body->IsSimulatingPhysics())
    {
        const FVector Here=CabinetCenter();
        const FVector CurVel=Body->GetPhysicsLinearVelocity();
        const double BestSpd=FMath::Max(CurVel.Size(),LastBodyVel.Size());
        const FVector CarryVel=(CurVel.Size()>=LastBodyVel.Size() ? CurVel : LastBodyVel);
        const FVector Ahead=Here+CarryVel*FMath::Max(double(Dt)*1.8,0.045);
        for(auto& B : Breakables)
        {
            if(B.bBroken || !IsValid(B.Box)) continue;
            FVector Closest=FVector::ZeroVector;
            const float DistNow=B.Box->GetClosestPointOnCollision(Here,Closest);
            const float DistAhead=B.Box->GetClosestPointOnCollision(Ahead,Closest);
            const float MinDist=(DistNow>=0.f && DistAhead>=0.f) ? FMath::Min(DistNow,DistAhead)
                              : (DistNow>=0.f ? DistNow : DistAhead);
            if(MinDist>=0.f && MinDist<115.f && (bBlown || BestSpd>=B.MinSpeed))
            {
                B.bBroken=true;
                B.Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                if(IsValid(B.Mesh)) B.Mesh->SetVisibility(false,true);
                if(CarryVel.Size()>100.) Body->SetPhysicsLinearVelocity(CarryVel*0.95);
                AddCameraShake(13.f);
                SpawnGlassShards(B.Box->GetComponentLocation(),B.Size,CarryVel);
                Sound(TEXT("GlassBreak"),0.82f,FMath::RandRange(0.95f,1.06f));
            }
        }
    }
}
