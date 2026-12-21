#include "Courier.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "PhysicalMaterials/PhysicalMaterial.h"

namespace Street
{
constexpr uint32 Ink=0x17243F, Navy=0x213455, Blue=0x2471BC, Mint=0x21F7BB, Cream=0xFFF4D7;
constexpr uint32 Red=0xF44335, Gold=0xFFB522, Teal=0x168688, Glass=0x7FDFF1;
FLinearColor Color(uint32 C)
{
    return FLinearColor::FromSRGBColor(FColor(C>>16,(C>>8)&255,C&255));
}

template<typename T=USceneComponent>
T* Node(AActor* Owner,USceneComponent* Parent,FVector P)
{
    T* C=NewObject<T>(Owner);
    if(Parent) C->SetupAttachment(Parent);
    else Owner->SetRootComponent(C);
    C->SetRelativeLocation(P);
    C->RegisterComponent();
    return C;
}

UStaticMeshComponent* Shape(USceneComponent* Parent,FVector P,FVector Size,uint32 C,
    FRotator R=FRotator::ZeroRotator,const TCHAR* Kind=TEXT("Cube"),float Glow=0.32f)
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

void ACourier::MakeMachine()
{
    using namespace Street;
    Housing=Node(this,Body,FVector::ZeroVector);
    Shape(Housing,{0,0,0},{68,108,164},Red);
    Shape(Housing,{0,0,78},{71,111,9},Cream);
    Shape(Housing,{0,0,-78},{71,111,9},Ink);
    // The dispenser faces the camera. The striped upper lip points downrange.
    Shape(Housing,{-35,0,30},{4,93,79},Cream);
    Shape(Housing,{-38,0,30},{3,86,68},Navy);
    for(int J=0;J<3;++J)
    {
        for(int K=0;K<6;++K)
        {
            uint32 C[]={Mint,Gold,Red,Glass,Cream,Gold};
            Shape(Housing,{-40.,K*13.-32.5,J*21.+13},{9,9,15},C[(J+K)%6],{},TEXT("Cylinder"));
            Shape(Housing,{-40.,K*13.-32.5,J*21.+15},{9.4,9.4,3},Cream,{},TEXT("Cylinder"));
        }
        Shape(Housing,{-41,0,21.*J+3},{6,84,3},Cream);
    }
    Shape(Housing,{-36,-31,-25},{5,24,27},Ink);
    Shape(Housing,{-39,-31,-19},{3,15,7},Mint);
    Shape(Housing,{-36,6,-54},{6,70,22},Ink);
    Shape(Housing,{-40,6,-47},{4,64,5},Navy);
    for(int Sign:{-1,1})
    {
        Shape(Housing,{0,Sign*54.,11},{32,3,32},Cream,{45,0,0});
        Shape(Housing,{0,Sign*56.,11},{15,3,15},Red,{45,0,0});
        Shape(Housing,{24,Sign*50.,87},{11,9,12},Gold);
    }
    Bomb=Node(this,Housing,{0,0,101});
    Ball(Bomb,{0,0,0},{44,44,44},Ink);
    Shape(Bomb,{0,0,21},{16,16,10},Gold);
    Shape(Bomb,{0,0,32},{5,5,14},Ink);
    Ball(Bomb,{0,0,40},{11,11,11},Red);
    Shape(Bomb,{-21,0,2},{4,28,9},Red);
    for(int I=0;I<2;++I)
    {
        Legs[I]=Node(this,Body,Pad(I));
        Ball(Legs[I],{0,0,0},{39,39,26},Ink);
        Shape(Legs[I],{0,0,6},{39,39,5},Mint,{},TEXT("Cylinder"));
        Pistons[I]=Shape(Legs[I],{0,0,24},{10,10,39},Navy,{},TEXT("Cylinder"));
        Coils[I]=Node(this,Legs[I],{0,0,7});
        Helix(Coils[I]);
        Shape(Housing,{0,Pad(I).Y,-81},{37,37,5},Gold,{},TEXT("Cylinder"));
    }
}

void ACourier::MakeCourse()
{
    using namespace Street;
    if(Course) Course->Destroy();
    Course=GetWorld()->SpawnActor<AActor>();
    auto* Root=Node(Course,nullptr,FVector::ZeroVector);
    Root->SetWorldRotation(FRotator(0,bSide?30:0,0));
    Floor=Solid(Root,{0,0,-25},{4200,3200,50});
    Shape(Root,{0,0,-26},{4200,3200,51},0x72C78D);
    Shape(Root,{0,0,-4},{4200,635,8},0x597193);
    for(int S:{-1,1})
    {
        Shape(Root,{0,305.*S,0},{4200,7,1},Cream);
        Shape(Root,{0,367.*S,0},{4200,91,1},0xCEDBD0);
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
    Pickup=Node<UBoxComponent>(Course,Root,{355,0,413});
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
    Shape(Root,{987,0,216},{330,665,432},0xFFCD86);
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
        Shape(Root,{985,175.*S,471},{440,393,31},Red,{-0.,0,19.*S});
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
    // A striped canopy, chimney and gate posts frame the destination.
    Shape(Root,{1020,222,522},{72,69,182},0x99443D);
    Shape(Root,{1020,222,610},{87,85,19},Cream);
    for(int I=-5;I<=5;++I)
        Shape(Root,{794,I*21.,342},{97,21,13},I%2?Red:Cream,{14,0,0});
    for(int S:{-1,1})
    {
        Shape(Root,{710,294.*S,49},{102,55,96},0x44A460);
        Ball(Root,{710,294.*S,98},{118,74,71},0x7BD643);
        Shape(Root,{575,275.*S,89},{10,10,178},Navy);
        Shape(Root,{575,275.*S,179},{31,31,36},Cream,{},TEXT("Cube"),1.6f);
        Shape(Root,{575,275.*S,202},{43,43,9},Ink);
    }
    for(int S:{-1,1})
        for(int I=0;I<8;++I)
        {
            double X=400.*I-1180, Y=S*(548.+(I%3)*125);
            Shape(Root,{X,Y,112},{33,33,224},0x81583F,{},TEXT("Cylinder"));
            Ball(Root,{X,Y,240},{218,218,250.0+(I%2)*110},I%2?0x27AB79:0x82D84D);
            Ball(Root,{X-41,Y-36,329},{121,121,124},0x95D84B);
            const double Top=449.+I%3*100;
            Shape(Root,{X,1150.*S,Top*.5},{365,415,Top},I%2?0xE7AA89:0x8FC0C2);
            Shape(Root,{X,1150.*S,Top},{391,438,22},Cream);
            for(int K:{-1,1})
            {
                Shape(Root,{X+K*85.,937.*S,Top-116},{102,14,126},Navy);
                Shape(Root,{X+K*85.,929.*S,Top-116},{87,8,110},K==1?Glass:Cream);
                Shape(Root,{X+K*85.,925.*S,Top-116},{7,9,112},Navy);
            }
        }
    // Sky panels are distant and non-colliding.
    for(int J=0;J<4;++J)
    {
        FRotator R(0,90.*J,0);
        auto* Sky=Shape(Root,R.Vector()*6500,{10,13100,14000},0x6AC6F2,R,TEXT("Cube"),1.1f);
        Sky->SetCastShadow(false);
        for(int K=0;K<5;++K)
            Ball(Root,R.RotateVector({5200.,2100.*K-4200.,890.+K%2*650}),{1310,1540,410},Cream)->SetCastShadow(false);
    }
}

void ACourier::Scatter()
{
    using namespace Street;
    for(int I=0;I<2;++I)
    {
        auto* Part=GetWorld()->SpawnActor<AActor>();
        auto* Base=Node<UBoxComponent>(Part,nullptr,PadWorld(I));
        Base->SetBoxExtent({16,16,24});
        Base->SetCollisionProfileName(TEXT("PhysicsActor"));
        Base->SetCollisionResponseToChannel(ECC_PhysicsBody,ECR_Ignore);
        Base->SetCollisionResponseToChannel(ECC_Visibility,ECR_Ignore);
        Base->SetGenerateOverlapEvents(false);
        Base->SetWorldRotation(GetActorQuat());
        Helix(Node(Part,Base,{0,0,-17}));
        Ball(Base,{0,0,-17},{39,39,17},Ink);
        Base->SetSimulatePhysics(true);
        Base->SetPhysicsLinearVelocity(Body->GetPhysicsLinearVelocity()+FVector(-145,I?260:-260,340));
        Base->SetPhysicsAngularVelocityInDegrees({420,310,120});
        Debris.Add(Part);
    }
    Flare=GetWorld()->SpawnActor<AActor>();
    auto* Boom=Node(Flare,nullptr,GetActorLocation());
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
