#include "Courier.h"
#include "Components/BoxComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/World.h"
#include "PhysicsEngine/PhysicsConstraintComponent.h"

// Display rounding is intentionally kept out of the arbitration below.
double ACourier::Remaining() const
{
    if(!bStarted) return 10;
    return bBlown || Finished() ? 0. : FMath::Max(0.,Deadline-GetWorld()->GetTimeSeconds());
}

void ACourier::Detonate(double Now)
{
    bBlown=true;
    BurstAt=Now;
    Deadline=0;
    bCharging=false;
    Charge=0;
    Touch=WaitForAir=0;
    Pin(0);
    FVector Direction=GetActorUpVector();
    const FVector Velocity=Body->GetPhysicsLinearVelocity();
    const FVector Spin=Body->GetPhysicsAngularVelocityInRadians();
    Scatter();
    for(int I=0;I<2;++I)
    {
        Feet[I]->UnWeldFromParent();
        Feet[I]->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Legs[I]->SetVisibility(false,true);
    }
    Bomb->SetVisibility(false,true);
    Body->SetCenterOfMass(FVector::ZeroVector);
    Body->SetPhysicsLinearVelocity(Velocity);
    Body->SetPhysicsAngularVelocityInRadians(Spin);
    Body->AddImpulse(Direction*1100,NAME_None,true);
    Sound(TEXT("Burst"));
}

void ACourier::Finish(int32 Points,const TCHAR* Reason)
{
    if(Finished()) return;
    Score=Points;
    Failure=Reason;
    Deadline=0;
    Charge=0;
    bCharging=false;
    Pin(0);
    if(Score)
    {
        ++Awards;
        Sound(Score==700?TEXT("Delivered"):TEXT("Chime"));
    }
    Body->SetPhysicsLinearVelocity(FVector::ZeroVector);
    Body->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
    Body->SetCenterOfMass(FVector::ZeroVector);
    Body->SetSimulatePhysics(false);
}

void ACourier::Resolve(double Now,float Dt,uint16 Down,uint16 Press,uint16 Release)
{
    const FVector Here=GetActorLocation();
    const FCollisionShape Cabinet=FCollisionShape::MakeBox(Body->GetUnscaledBoxExtent());
    FCollisionQueryParams Query(SCENE_QUERY_STAT(CourierBody),false,this);
    Query.bFindInitialOverlaps=true;
    // Do not use the welded assembly bounds. Feet and flying parts cannot collect or score.
    TArray<FHitResult> Hits;
    GetWorld()->SweepMultiByObjectType(Hits,Previous,Here,GetActorQuat(),
        FCollisionObjectQueryParams(ECC_WorldDynamic),Cabinet,Query);
    bool bBonus=false;
    for(const auto& Hit: Hits)
    {
        if(Hit.GetComponent()==Goal) { Finish(bBlown?700:1000,TEXT("")); return; }
        if(Hit.GetComponent()==Pickup) bBonus=true;
    }
    if(Here.Z < -210)
    {
        Finish(0,TEXT("코스 이탈"));
        return;
    }
    if(!bBlown)
    {
        if(bBonus && !bConsumed)
        {
            bConsumed=true;
            Pickup->SetVisibility(false,true);
            Deadline+=2.;
            BonusUntil=Now+1.;
            Sound(TEXT("Bonus"));
        }
        if(Now>=Deadline) { Detonate(Now); return; }
        const int Seconds=FMath::CeilToInt(Deadline-Now);
        if(Seconds<=3 && Seconds!=LastBeep) Sound(TEXT("Beep"));
        LastBeep=Seconds;
        Move(Dt,Now,Down,Press,Release);
        return;
    }
    // A near-zero upward sweep gap alone never counts as a stop in free flight.
    const bool Slow=Body->GetPhysicsLinearVelocity().Size()<10 &&
        Body->GetPhysicsAngularVelocityInDegrees().Size()<10;
    FHitResult Ground;
    const bool Resting=Slow && GetWorld()->SweepSingleByChannel(Ground,Here+FVector(0,0,4),Here-FVector(0,0,2.5),
        GetActorQuat(),ECC_Visibility,Cabinet,Query) && Ground.Normal.Z>0.65;
    Rest=Resting?Rest+Dt:0;
    if(Rest>=.75) Finish(0,TEXT("폭발 후 정지"));
    else if(Now-BurstAt>=5.) Finish(0,TEXT("폭발 후 5초 경과"));
}
