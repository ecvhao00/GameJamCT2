#include "Courier.h"
#include "Components/BoxComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/World.h"

#include "CourierTuning.h"

void ACourier::StartPhysics()
{
    // Feet, head, and muscular arms weld into one rigid assembly until detonation blows them off.
    Body->SetSimulatePhysics(true);
    for(auto& Foot:Feet)
        if(!Foot->IsWelded()) Foot->WeldTo(Body);
    if(HeadCol && !HeadCol->IsWelded()) HeadCol->WeldTo(Body);
    for(auto& ArmCol:ArmCols)
        if(ArmCol && !ArmCol->IsWelded()) ArmCol->WeldTo(Body);
    Body->WakeAllRigidBodies();
}

void ACourier::SteerGround(float Dt,int Lean,int Turn)
{
    // Control rotation only. Ground friction and impacts determine the path.
    // A leaning cabinet continues to tip after release, so a short opposite
    // input buys more time to aim. There is no saved position or target pose.
    const FRotator Heading(0,GetActorRotation().Yaw,0);
    const FVector Current=Heading.UnrotateVector(Body->GetPhysicsAngularVelocityInDegrees());
    const double Angle=Tilt();
    const double Drift=FMath::Clamp(Angle*.32,-18.,18.);
    const double Pitch=Lean*CourierTuning::PitchRate+Drift;
    const double Yaw=Turn*CourierTuning::TurnRate;
    const FVector Target(0.,Pitch,Yaw);
    const double Blend=1.-FMath::Exp(-9.*Dt);
    FVector Rate=FMath::Lerp(Current,Target,Blend);
    Rate.X=FMath::Clamp(Rate.X,-120.,120.);
    Rate.Y=FMath::Clamp(Rate.Y,-100.,100.);
    Rate.Z=FMath::Clamp(Rate.Z,-125.,125.);
    Body->SetPhysicsAngularVelocityInDegrees(Heading.RotateVector(Rate));
}

bool ACourier::Airborne() const
{
    // A tipped cabinet lying on its side, muscular arm, or head is not airborne just because
    // both spring feet are clear. The porch stage has a single flat floor at world Z=0.
    if(!bStarted || bBlown || Finished() || Touch || !Body->IsSimulatingPhysics()) return false;
    double MinZ=Body->Bounds.GetBox().Min.Z;
    if(HeadCol && HeadCol->GetCollisionEnabled()!=ECollisionEnabled::NoCollision)
        MinZ=FMath::Min(MinZ,HeadCol->Bounds.GetBox().Min.Z);
    for(int I=0;I<2;++I)
        if(ArmCols[I] && ArmCols[I]->GetCollisionEnabled()!=ECollisionEnabled::NoCollision)
            MinZ=FMath::Min(MinZ,ArmCols[I]->Bounds.GetBox().Min.Z);
    return MinZ>1.;
}

void ACourier::SteerAir(float Dt,int Lean,int Side)
{
    // Planar trims never supply vertical speed. Countersteering can level a
    // tilted cabinet. Releasing keys only damps rotation, not the current angle.
    const FRotator Frame(0,CameraYaw,0);
    const FVector Direction=Frame.RotateVector(FVector(Lean,Side,0).GetSafeNormal());
    if(!Direction.IsNearlyZero())
        Body->AddImpulse(Direction*(CourierTuning::AirAcceleration*Dt),NAME_None,true);

    const FVector Current=Frame.UnrotateVector(Body->GetPhysicsAngularVelocityInDegrees());
    const FVector Target=FVector(-Side,Lean,0.)*CourierTuning::AirRotation;
    const double Blend=1.-FMath::Exp(-10.*Dt);
    FVector Rates=FMath::Lerp(Current,Target,Blend);
    Rates=Rates.GetClampedToMaxSize(175.);
    // Limit only outward rotation. Holding a direction can continue to trim
    // the flight path without flipping the cabinet. Opposite input stays live.
    const FVector Up=Frame.UnrotateVector(GetActorUpVector());
    const FVector Outward=FVector::CrossProduct(FVector::UpVector,Up).GetSafeNormal();
    const double Angle=FMath::RadiansToDegrees(FMath::Acos(Up.Z));
    const double Available=FMath::Max(0.,(55.-Angle)*6.);
    const double Excess=FVector::DotProduct(Rates,Outward)-Available;
    if(Excess>0.) Rates-=Outward*Excess;
    Body->SetPhysicsAngularVelocityInDegrees(Frame.RotateVector(Rates));
}
