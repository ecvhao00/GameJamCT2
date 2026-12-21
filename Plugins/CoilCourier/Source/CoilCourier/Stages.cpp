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
// Keep interactive geometry in the coordinates from the layout.
static UStaticMeshComponent* Model(USceneComponent* Parent,const TCHAR* Name,FVector P,
    FVector Scale=FVector::OneVector,FRotator Rotation=FRotator::ZeroRotator)
{
    const FString Path=FString::Printf(TEXT("/CoilCourier/Stages/Meshes/SM_%s.SM_%s"),Name,Name);
    auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path);
    if(!ensureMsgf(Mesh,TEXT("Missing stage mesh %s"),*Path)) return nullptr;
#if WITH_EDITOR
    // A course can be swapped mid-frame. Build render data before registering
    // the first component, including on a cold editor asset cache.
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

// The side pillars and lintel are distinct colliders. The imported frame only spans
// part of the long wall in 03 and 09, so extend its outer ends without covering the slot.
static void Gate(USceneComponent* Root,int32 Number)
{
    if(Number==3)
    {
        Model(Root,TEXT("City_MailSlotWall"),{680,0,0});
        Shape(Root,{680,438,310},{70,164,620},0xC65538);
        Shape(Root,{680,440,626},{82,164,16},Cream);
    }
    if(Number==9)
    {
        Model(Root,TEXT("Desert_CanyonArch"),{420,0,0});
        Model(Root,TEXT("Desert_NeedleGate"),{1380,0,-30});
        for(int Side:{-1,1})
        {
            const double Outer=Side<0 ? 524. : 244.;
            const FVector P(1380,Side*(Outer+165.)*.5,315);
            Shape(Root,P,{70,Outer-165.,630},0xC65A34);
            Shape(Root,P+FVector(0,0,303),{78,Outer-165.,24},0x873727);
        }
        Shape(Root,{1380,0,620},{70,330,20},0x873727);
    }
    if(Number==10) Model(Root,TEXT("Desert_NeedleGate"),{2120,40,140});
}

static void Streetscape(USceneComponent* Root,int32 Number)
{
    if(Number==1)
    {
        for(int I=-3;I<=3;++I)
            Shape(Root,{360,46.*I,.6},{216,28,1},Cream);
        Model(Root,TEXT("City_StreetProp_TreeLamp"),{145,-396,0},{.78,.78,.78});
        Model(Root,TEXT("City_StreetProp_TreeLamp"),{544,370,0},{.76,.76,.76});
    }
    if(Number==2)
    {
        Model(Root,TEXT("City_StreetProp_TreeLamp"),{145,520,220},{.65,.65,.65});
        for(int I=0;I<4;++I)
            Shape(Root,{620,140.+100*I,.9},{116,16,1},Cream);
    }
    if(Number==3)
    {
        for(int I=0;I<4;++I)
            Shape(Root,{400.+160*I,-410,.8},{72,12,1},Gold);
        Model(Root,TEXT("City_StreetProp_TreeLamp"),{1080,358,0});
    }
    if(Number>=5 && Number<=7)
    {
        auto* Lake=Shape(Root,{1000,0,-234},{6200,5500,28},0x43BADA);
        ApplyMat(Lake,TEXT("MI_K_AlpineLake"));
        for(int Side:{-1,1})
        {
            for(int I=0;I<4;++I)
            {
                const FVector P(320.+667*I,Side*(1280.+275*(I%2)),-245.);
                const double S=.78+.17*((I+Side+2)%3);
                Model(Root,TEXT("Forest_SteppingStone"),P,{2.8,2.5,1});
                Model(Root,TEXT("Forest_ToyPine"),P+FVector(0,0,132),FVector(S));
                Model(Root,TEXT("Forest_ToyPine"),P+FVector(-108,92,132),FVector(S*.62));
            }
        }
    }
    if(Number>=8)
    {
        ApplyMat(Shape(Root,{1200,0,-530},{6700,5700,30},0xBC6044),TEXT("MI_K_CrackedDesert"));
        for(int I=0; I<4; ++I)
            for(int S:{-1,1})
            {
                const FVector P(250.+I*840,S*1630.+(I%2)*290-180,-535.);
                const double H=2.25+(I%3)*1.4;
                Model(Root,TEXT("Desert_MesaPlatform"),P,{1.25,1.2,H});
                Model(Root,TEXT("Desert_CeramicCactus"),P+FVector(0,0,H*140.),FVector(1.4));
            }
    }
}

static void Platform(USceneComponent* Root,int32 Number,const FPart& Part)
{
    const FVector Size=Part.Size;
    const FVector P=Part.Center+FVector(0,0,Size.Z*.5);
    if(Number<=3 || (Number==4 && P.Z==0))
    {
        // Offset the overlapping halves of the L-shaped street to avoid coplanar faces.
        const FVector Z(0,0,Number==2 && P.Y>0 ? -.45 : 0.);
        ApplyMat(Shape(Root,Part.Center+Z,Size,0x627390),TEXT("MI_K_RoadCity"));
        for(int Side:{-1,1})
        {
            const double Y=Side*(Size.Y*.5-27);
            if(Number==2 && P.Y>0) continue;
            Shape(Root,P+FVector(0,Y,.2),{Size.X,40,1},0xD7DCD9);
            for(int I=0;I<Size.X/135.-1;++I)
                Shape(Root,P+FVector(85.+I*135.-Size.X*.5,Y*.79,.6),{66,8,1},Gold);
        }
    }
    else if(Number==4)
    {
        Model(Root,TEXT("City_RooftopPad"),P-FVector(0,0,200),{Size.X/360,Size.Y/400,1});
        if(P.Z>200)
        {
            const double H=P.Z-200;
            Shape(Root,{P.X,P.Y,H/2},{Size.X,Size.Y,H},0xD8916E);
            for(double Z=50; Z<H; Z+=96)
                for(int Col=-1; Col<=1; ++Col)
                    Shape(Root,{P.X-Size.X*.5,P.Y+Col*92,Z},{5,54,52},0x325882);
        }
    }
    else if(Number<=7)
    {
        if(Number==7 && P.Z==280)
            Model(Root,TEXT("Forest_CliffBluff"),P-FVector(0,0,280));
        else if(Size.X<=190 || (Number==7 && P.Z==100))
            Model(Root,TEXT("Forest_SteppingStone"),P-FVector(0,0,140),{Size.X/190,Size.Y/190,1});
        else
            Model(Root,TEXT("Forest_WoodPier"),P-FVector(0,0,90),{Size.X/320,Size.Y/300,1});
    }
    else
    {
        const double H=FMath::Max(140.,P.Z);
        Model(Root,TEXT("Desert_MesaPlatform"),P-FVector(0,0,H),{Size.X/420,Size.Y/400,H/140});
    }
}

// Recess visual supports inside the platform silhouette.
static void Supports(USceneComponent* Root,int32 Number,const FPart& Part)
{
    const FVector D=Part.Size;
    const FVector Top=Part.Center+FVector(0,0,D.Z*.5);
    if(Number<=3 || (Part.Type!=Ground && Part.Type!=Ice && Part.Type!=Ramp)) return;
    if(Number==4)
    {
        const FVector P(Top.X,Top.Y,-319);
        Shape(Root,P,{D.X-16,D.Y-16,634},0xB57258);
        for(int I=0; I<5; ++I)
            Shape(Root,P+FVector(0,0,98.*I-167),{D.X-6,D.Y-6,12},0x7F5047);
    }
    else if(Number<=7)
    {
        if(D.X<=190 || (Number==7 && (Top.Z==100 || Top.Z==280)))
            Model(Root,TEXT("Forest_SteppingStone"),{Top.X,Top.Y,-245},{D.X/225.,D.Y/225.,1.72});
        else
            for(int X:{-1,1})
                for(int Y:{-1,1})
                {
                    const double H=Top.Z+200.;
                    Shape(Root,{Top.X+D.X*.37*X,Top.Y+D.Y*.36*Y,Top.Z-40.-H/2},{28,28,H},0x784733);
                }
    }
    else
        Model(Root,TEXT("Desert_MesaPlatform"),{Top.X,Top.Y,-547},{D.X/506.,D.Y/480.,3.25});
    // Short landing marks on the playable islands, never on the scenery.
    if(Part.Type!=Ground || Top.X<270 || Top.X>=Layouts[Number-1].Door.X) return;
    for(int I:{-1,1})
    {
        const FVector P=Top+FVector(0,I*(D.Y*.5-32.),3.);
        Shape(Root,P,{D.X*.29,8,2},Cream);
        Shape(Root,P-FVector(0,I*11.,0),{D.X*.17,6,2},Gold);
    }
}

static void Dress(USceneComponent* Root,int32 Number,const FPart& Part)
{
    const FVector D=Part.Size;
    const FVector P=Part.Center;
    const FVector Bottom=P-FVector(0,0,D.Z/2);
    switch(Part.Type)
    {
    case Ground: Platform(Root,Number,Part); break;
    case Ice:
        Model(Root,Number==6?TEXT("Forest_IcePier"):TEXT("Desert_SaltFlatDeck"),Bottom,{D.X/520,1,1});
        break;
    case Grip: // Integrated in both low-friction deck meshes.
    case Frame: break;
    case Ramp:
        // The logs already have a 15-degree slope baked into the vertices.
        Model(Root,TEXT("Forest_LogRamp"),P-FVector(0,0,32));
        break;
    case Hazard:
        if(Number==1) Model(Root,TEXT("City_CrosswalkBarrier"),Bottom);
        else Model(Root,TEXT("Desert_CeramicCactus"),Bottom,{1.35,.78,.92});
        break;
    case Rebound:
        if(Number==6)
        {
            Shape(Root,P+FVector(0,0,23),{D.X,20,45},0xF26545);
            Shape(Root,P+FVector(0,0,42),{D.X,24,8},Cream);
        }
        else if(Number>=8)
            Model(Root,TEXT("Desert_PinballBumper"),Bottom,{D.X/420,D.Y/36,D.Z/240},Part.Rotation);
        else
            Model(Root,TEXT("City_ReboundWall"),Bottom,{D.X/440,D.Y/26,D.Z/120},Part.Rotation);
        break;
    case SolidWall:
        if(Number==9) break; // Canyon arch
        if(Number==7)
            Model(Root,TEXT("Forest_SteppingStone"),Bottom,{D.X/190,D.Y/190,D.Z/140});
        else
        {
            ApplyMat(Shape(Root,P,D,0xCD8262),TEXT("MI_K_HouseClayCity"));
            Shape(Root,P+FVector(0,0,D.Z/2-5),{D.X+5,D.Y+5,10},Cream);
            if(Number==2 && P.X<300)
                for(int I=-1;I<=1;++I)
                    Shape(Root,P+FVector(I*112.,-182,10),{78,8,100},0x2572AF);
        }
        break;
    }
}
}

void ACourier::AddTimePickup(USceneComponent* Root,FVector Center,double Yaw)
{
    // Only the children move. Keep the existing cabinet sweep and trigger at the level marker.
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
            // Expand the film at the point of contact, then retire it after the fade.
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

void ACourier::MakeStage(USceneComponent* Root)
{
    using namespace Stages;
    const FStage& Data=Layouts[Stage-1];
    Vista=Data.Theme;
    Goal=Trigger(Root,Data.Door,Data.GoalSize);
    Street::Solid(Root,Data.House,Data.HouseSize);
    // Place the painted mat over the real scoring volume, including the 90-degree corner.
    const TCHAR* Houses[]={TEXT("Goal_CityHouse"),TEXT("Goal_ForestBoathouse"),TEXT("Goal_DesertDiner")};
    const FVector MatOffsets[]={{265,0,0},{225,0,-17},{220,0,-20}};
    const FRotator Facing(0,Data.Yaw,0);
    const FVector Foot=Data.Door-FVector(0,0,Data.GoalSize.Z*.5);
    Model(Root,Houses[Vista],Foot+Facing.RotateVector(MatOffsets[Vista]),FVector::OneVector,Facing);

    for(const FVector& Center:Data.Rings)
    {
        AddTimePickup(Root,Center,(Stage==8 && Center.Y==-280) ? -90. : 0.);
    }
    for(const FPart& Part:Data.Parts)
    {
        auto* Box=Street::Solid(Root,Part.Center,Part.Size);
        Box->SetRelativeRotation(Part.Rotation);
        auto* Mat=NewObject<UPhysicalMaterial>(Course);
        CourseMaterials.Add(Mat);
        Mat->Friction=Part.Friction;
        Mat->Restitution=Part.Bounce;
        Mat->bOverrideFrictionCombineMode=Mat->bOverrideRestitutionCombineMode=true;
        Mat->FrictionCombineMode=Part.Type==Grip?EFrictionCombineMode::Max:EFrictionCombineMode::Min;
        Mat->RestitutionCombineMode=Part.Type==Rebound?EFrictionCombineMode::Max:
            Part.Type==Frame?EFrictionCombineMode::Average:EFrictionCombineMode::Min;
        Box->SetPhysMaterialOverride(Mat);
        if(Part.Type==Ground || Part.Type==Grip || Part.Type==Ice || Part.Type==Ramp)
            Surfaces.Add(Box);
        if(Part.Type==Rebound)
            ReboundSurfaces.Add(Box);
        Dress(Root,Stage,Part);
        Supports(Root,Stage,Part);
    }
    Gate(Root,Stage);
    Streetscape(Root,Stage);
}
