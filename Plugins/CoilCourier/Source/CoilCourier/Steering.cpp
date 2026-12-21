#include "Courier.h"
#include "Components/BoxComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/World.h"

// Anchored motion is a pivot with two controls. Chaos takes over as soon as
// the last foot releases. Rotating the heading cannot inject a tipping torque.
void ACourier::FreeBody()
{
    if(Body->IsSimulatingPhysics()) return;
    Body->SetSimulatePhysics(true);
    for(auto& Foot:Feet)
        if(!Foot->IsWelded()) Foot->WeldTo(Body);
    Body->SetPhysicsLinearVelocity(FVector::ZeroVector);
    Body->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
}

void ACourier::Pin(uint8 Mask)
{
    if(Mask==Anchors) return;
    const uint8 NewPads=Mask&~Anchors;
    Anchors=Mask;
    TurnSpeed=0.;
    if(!Mask)
    {
        FreeBody();
        return;
    }

    if(Body->IsSimulatingPhysics())
    {
        Body->SetPhysicsLinearVelocity(FVector::ZeroVector);
        Body->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
        Body->SetSimulatePhysics(false);
    }
    ReleasedAt=-1;
    const FRotator R=GetActorRotation();
    PivotYaw=R.Yaw;
    PivotTilt=-R.Pitch;
    PivotRoll=Mask==BothPads?0.:R.Roll;
    AnchorPoint=Mask==BothPads ? (PadWorld(0)+PadWorld(1))*.5 : PadWorld(Mask-1);
    AnchorPoint.Z=Radius;
    if(NewPads) Sound(TEXT("Latch"));
}

void ACourier::Aim(float Dt,int Lean,int Turn,uint16 Down)
{
    constexpr double DegreesPerSecond=48.;
    constexpr double Limit=55.;
    const bool Pair=Anchors==BothPads;
    const double Delta=FMath::Min(double(Dt),.10);
    // A/D held for air trim must not become a ground turn while the second
    // foot is still settling under a two-button landing request.
    const bool CatchBoth=(Down&BothPads)==BothPads;
    if(CatchBoth) TurnSpeed=0.;
    const double Desired=(Pair || CatchBoth) ? 0. : Turn*84.;
    // Integrate a short acceleration ramp exactly, even if the target rate
    // is reached partway through this frame.
    const double Rate=Turn?560.:840.;
    const double Ramp=FMath::Min(Delta,FMath::Abs(Desired-TurnSpeed)/Rate);
    const double NextSpeed=FMath::FInterpConstantTo(TurnSpeed,Desired,Delta,Rate);
    const double Yaw=FRotator::NormalizeAxis(PivotYaw+(TurnSpeed+NextSpeed)*.5*Ramp+NextSpeed*(Delta-Ramp));
    TurnSpeed=NextSpeed;
    // Releasing W/S holds the chosen angle. Never stand the cabinet up on its own.
    const double Pitch=Lean==0 ? PivotTilt :
        FMath::FInterpConstantTo(PivotTilt,Lean*Limit,Delta,DegreesPerSecond);
    // When the first foot catches, the other may settle onto the ground if requested.
    const double Roll=CatchBoth ?
        FMath::FInterpConstantTo(PivotRoll,0.,Delta,140.) : PivotRoll;
    const FQuat Q=FRotator(-Pitch,Yaw,Roll).Quaternion();
    const FVector Pivot=Pair ? (Pad(0)+Pad(1))*.5 : Pad(Anchors-1);
    const FVector Position=AnchorPoint-Q.RotateVector(Pivot);
    const FCollisionQueryParams Params(SCENE_QUERY_STAT(AnchorClearance),false,this);
    if(GetWorld()->OverlapBlockingTestByChannel(Position,Q,ECC_PhysicsBody,
        FCollisionShape::MakeBox(Body->GetUnscaledBoxExtent()-FVector(.75)),Params))
    {
        TurnSpeed=0.;
        return;
    }
    PivotYaw=Yaw;
    PivotTilt=Pitch;
    PivotRoll=Roll;
    SetActorLocationAndRotation(Position,Q,false,nullptr,ETeleportType::TeleportPhysics);
}

bool ACourier::Airborne() const
{
    // A tipped cabinet lying on the course is not airborne just because both
    // feet are clear. The porch stage has a single flat floor at world Z=0.
    return bStarted && !bBlown && !Finished() && !Anchors && !Touch &&
        Body->IsSimulatingPhysics() && Body->Bounds.GetBox().Min.Z>1.;
}

void ACourier::SteerAir(float Dt,int Lean,int Side)
{
    // Planar trims never supply vertical speed. Countersteering can level a
    // tilted cabinet. Releasing keys only damps rotation, not the current angle.
    const FRotator Frame(0,CameraYaw,0);
    const FVector Direction=Frame.RotateVector(FVector(Lean,Side,0).GetSafeNormal());
    if(!Direction.IsNearlyZero())
        Body->AddImpulse(Direction*(160.*Dt),NAME_None,true);

    const FVector Current=Frame.UnrotateVector(Body->GetPhysicsAngularVelocityInDegrees());
    const FVector Target(-Side*95.,Lean*95.,0.);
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
