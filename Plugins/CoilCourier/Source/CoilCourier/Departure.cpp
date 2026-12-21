#include "Courier.h"
#include "Camera/CameraTypes.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

double ACourier::DepartureAge() const
{
    return FMath::Max(0.,GetWorld()->GetRealTimeSeconds()-DepartureStart);
}

void ACourier::UpdateDeparture()
{
    PendingStage=INDEX_NONE;
    Blocked=Held;
    const double Age=DepartureAge();
    struct FCue { double Time; const TCHAR* Clip; float Gain,Pitch; };
    static const FCue Cues[]={
        {.16,TEXT("UI_IllustSwoosh"),.6f,1.18f},
        {.46,TEXT("UI_RowDone"),.45f,1.12f},
        {1.28,TEXT("UI_WipeOut"),.34f,.76f},
        {2.30,TEXT("Beep"),.45f,.96f},
        {3.28,TEXT("UI_TotalSlam"),.7f,.83f},
        {4.07,TEXT("UI_ToneSlide"),.38f,.82f}
    };
    while(DepartureCue<UE_ARRAY_COUNT(Cues) && Age>=Cues[DepartureCue].Time)
    {
        const FCue& Cue=Cues[DepartureCue++];
        if(Age-Cue.Time<.25) Sound(Cue.Clip,Cue.Gain,Cue.Pitch);
    }
    if(Age<5.65) return;
    // A quit during the reveal should not consume the first launch.
    Records->bSawDeparture=true;
    SaveRecords();
    Screen=EScreen::Playing;
    LastResetRealAt=GetWorld()->GetRealTimeSeconds();
}

// The live level is behind the title. Use the real head as the opening camera target
// and the collision-corrected follow view as the endpoint, with no second pawn or cut.
void ACourier::DepartureCamera(FMinimalViewInfo& View) const
{
    const double T=DepartureAge();
    auto Ease=[T](double A,double B)
    {
        const double X=FMath::Clamp((T-A)/(B-A),0.,1.);
        return X*X*(3.-2.*X);
    };
    const double Recenter=Ease(.96,2.20);
    const double Pull=Ease(1.32,3.55);
    const double Orbit=Ease(3.80,5.60);
    const FVector Head=HeadMesh->GetComponentLocation();
    const FVector Hero=GetActorLocation()+FVector(0,0,6);
    const FVector Aim=FMath::Lerp(Head,Hero,Pull);
    const double Distance=142.+11.*Recenter+336.*Pull;
    const FRotator Facing(-10.+4.*Pull,10.*Pull,0.);
    const FVector Near=Aim-Facing.Vector()*Distance;
    // Arc up and around the courier, landing exactly on the normal gameplay camera.
    const FVector EndAim=View.Location+View.Rotation.Vector()*740.;
    View.Location=FMath::Lerp(Near,View.Location,Orbit)+FVector(-75.,0.,65.)*FMath::Sin(Orbit*UE_DOUBLE_PI);
    View.Rotation=(FMath::Lerp(Aim,EndAim,Orbit)-View.Location).Rotation();
    const double Punch=FMath::Clamp((T-3.28)/.42,0.,1.);
    View.FOV=FMath::Lerp(47.+14.*Pull,double(View.FOV),Orbit)
        -3.5*FMath::Sin(Punch*UE_DOUBLE_PI)*FMath::Square(1.-Punch);

    int32 W=0,H=0;
    if(auto* PC=Cast<APlayerController>(GetController())) PC->GetViewportSize(W,H);
    const double Scale=FMath::Min(W/1280.,H/720.);
    if(Scale>0.)
    {
        View.OffCenterProjectionOffset=FVector2D(-644.*Scale/W,120.*Scale/H)*(1.-Recenter);
    }
}
