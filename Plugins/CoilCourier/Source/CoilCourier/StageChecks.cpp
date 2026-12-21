#include "Courier.h"
#if !UE_BUILD_SHIPPING
#include "StageData.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif

void ACourier::CheckStages(float Dt)
{
    static const bool Photo=FParse::Param(FCommandLine::Get(),TEXT("CoilStagePhoto"));
    if(!Photo) return;
    static int32 Frame=0;
    ++Frame;
#if WITH_EDITOR
    if(Frame==24) FAssetCompilingManager::Get().FinishAllCompilation();
#endif
    if(Frame==50)
    {
        TInlineComponentArray<UStaticMeshComponent*> Components(Course);
        for(const auto* Comp:Components)
            if(Comp->GetStaticMesh() && Comp->GetStaticMesh()->GetPathName().StartsWith(TEXT("/CoilCourier/Stages/")))
                UE_LOG(LogTemp,Display,TEXT("STAGE ART %02d %s %s size=%s"),Stage,*Comp->GetStaticMesh()->GetName(),
                    *Comp->GetComponentLocation().ToString(),*Comp->Bounds.BoxExtent.ToString());
        FScreenshotRequest::RequestScreenshot(false);
    }
    if(Frame==55)
    {
        if(Stage==10) FPlatformMisc::RequestExit(false);
        else RequestStage(Stage+1);
        Frame=0;
    }
}

// Executed after the legacy flat-course tests. Fixtures place the cabinet at the
// actual level triggers and platforms; separate runs below use controls only.
int32 ACourier::RunStageChecks(float Dt)
{
    using namespace Stages;
    static int32 Step=0, F=0, Bad=0;
    auto Expect=[&](bool OK,const TCHAR* Desc)
    {
        if(!OK) ++Bad;
        UE_LOG(LogTemp,Display,TEXT("COIL %s ST%02d %s"),OK?TEXT("PASS"):TEXT("FAIL"),Stage,Desc);
    };
    auto Pose=[&](FVector Pos,FRotator R=FRotator::ZeroRotator)
    {
        if(Body->IsSimulatingPhysics())
        {
            Body->SetPhysicsLinearVelocity(FVector::ZeroVector);
            Body->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
        }
        Body->SetWorldLocationAndRotation(Pos,R,false,nullptr,ETeleportType::TeleportPhysics);
        Previous=Pos;
    };
    auto Key=[&](FKey K,EInputEvent E)
    {
        CastChecked<APlayerController>(GetController())->InputKey(FInputKeyEventArgs(
            nullptr,FInputDeviceId::CreateFromInternalId(0),K,E,FPlatformTime::Cycles64()));
    };
    const double Now=GetWorld()->GetTimeSeconds();
    Held=0;
    ++F;
    if(!Step)
    {
        if(F==1) Key(EKeys::Zero,IE_Pressed);
        if(F==3) Key(EKeys::Zero,IE_Released);
        if(F==5) { Expect(Stage==10,TEXT("0 via Enhanced Input")); Held=ChangeRoute; }
        if(F==6)
        {
            Expect(Stage==1,TEXT("T cycles back to 01"));
            SelectStage(1);
            Step=1; F=0;
        }
        return -1;
    }
    if(Step<=10)
    {
        const auto& Data=Layouts[Step-1];
        if(F==1)
        {
            if(Stage!=Step) { Expect(false,TEXT("advance")); SelectStage(Step); }
            Expect(Vista==Data.Theme && Touch==BothFeet && !bStarted && Rings.Num()==Data.Rings.Num()
                && CourseMaterials.Num()==Data.Parts.Num() && Goal->GetComponentLocation().Equals(Data.Door)
                && Goal->GetUnscaledBoxExtent().Equals(Data.GoalSize*.5),TEXT("course geometry / spawn / theme"));
            bool Pads=true;
            int Count=0;
            for(const FPart& Part:Data.Parts)
            {
                if(Part.Type!=Ground && Part.Type!=Grip && Part.Type!=Ice && Part.Type!=Ramp) continue;
                ++Count;
                // The centre of the first street is inside the pedestrian barrier.
                const FVector Surface=Part.Center+Part.Rotation.RotateVector({Stage==1?-200.:0.,0,Part.Size.Z*.5});
                Pose(Surface+Part.Rotation.RotateVector({0,0,StartHeight}),Part.Rotation);
                UpdatePads();
                Pads&=Touch==BothFeet;
                if(!Touch) UE_LOG(LogTemp,Display,TEXT("COIL MISS %s"),*Surface.ToString());
            }
            Expect(Pads && Count==Surfaces.Num(),TEXT("two feet on each landing surface"));
            if(Stage==3 || Stage==9 || Stage==10)
            {
                const FVector Slot=Stage==3?FVector(680,0,430):Stage==9?FVector(1380,0,430):FVector(2120,40,600);
                const auto BlockedAt=[&](FVector Extent)
                {
                    return GetWorld()->SweepTestByChannel(Slot-FVector(150,0,0),Slot+FVector(150,0,0),
                        FQuat::Identity,ECC_Visibility,FCollisionShape::MakeBox(Extent),FCollisionQueryParams(NAME_None,false,this));
                };
                Expect(!BlockedAt(Body->GetScaledBoxExtent()) && BlockedAt({36,104,70}) &&
                    BlockedAt({36,61,130}),TEXT("slot passes bare body but blocks arms and head"));
            }
            if(Stage==1)
            {
                Pose({360,0,StartHeight+85});
                UpdatePads();
                Expect(Touch==0,TEXT("guard cannot serve as a launch pad"));
            }
            ResetRun();
            Held=Spring;
        }
        if(F>=2 && F<2+2*Rings.Num())
        {
            // Stay inside each pickup across two frames, in reverse order.
            const int Index=Rings.Num()-1-(F-2)/2;
            Pose(Data.Rings[Index]);
        }
        if(F==2+2*Rings.Num())
        {
            bool Hidden=true;
            for(int32 I=0;I<Rings.Num();++I) Hidden&=Collected[I] && !Rings[I]->GetChildComponent(0)->IsVisible();
            Expect(Hidden && FMath::IsNearlyEqual(Deadline-StartedAt,10.+2.*Rings.Num(),.001),
                TEXT("all real rings add two seconds each exactly once"));
            Held=Retry;
        }
        if(F==3+2*Rings.Num())
        {
            bool Visible=true;
            for(int32 I=0;I<Rings.Num();++I) Visible&=!Collected[I] && Rings[I]->GetChildComponent(0)->IsVisible();
            Expect(Visible && !bStarted && Remaining()==10. && SlowSecondsLeft==6.,TEXT("R restores clock / rings / slow"));
            Held=ForwardLean;
        }
        if(F==4+2*Rings.Num()) Pose(Data.Door);
        if(F==5+2*Rings.Num())
        {
            Expect(Score.Base==1000 && Awards==1,TEXT("porch scores normal delivery"));
            Held=Advance;
            ++Step; F=0;
        }
        return -1;
    }
    if(Step==11)
    {
        if(F==1) Expect(Stage==1,TEXT("final Enter wraps to 01"));
        Held=Spring;
        if(F*Dt>14.5)
        {
            Expect(bBlown && Finished() && !Score.Base && GetActorLocation().X<340.,
                TEXT("guard stops the natural prone blast"));
            Held=Retry; ++Step; F=0;
        }
        return -1;
    }
    if(Step==12)
    {
        if(F>=2)
        {
            Held=Spring;
            if(F*Dt>.25) Held|=ForwardLean;
            if(LaunchCount || Tilt()>=27.) Held=0;
        }
        if(F*Dt>4.8)
        {
            Expect(Score.Base==1000 && LaunchCount==1 && Collected[0],TEXT("clear guard from controls and take ring"));
            Held=Advance; ++Step; F=0;
        }
        return -1;
    }
    if(Step==13)
    {
        if(F==1) { Expect(Stage==2,TEXT("Enter after guard jump")); RequestStage(4); }
        if(F==2) Held=Spring;
        if(F==3)
        {
            Pose({500,0,236},{-90,0,0});
            UpdatePads();
            Expect(!Touch && !Airborne(),TEXT("fallen cabinet rests on elevated roof"));
            Pose({500,0,350},{-90,0,0});
            UpdatePads();
            Expect(!Touch && Airborne(),TEXT("air control above roof"));
            Pose({500,0,328}); Held=Spring;
        }
        if(F>3 && F*Dt<1.) Held=Spring;
        if(F*Dt>1.2)
        {
            Expect(LaunchCount==1 && GetActorLocation().Z>365.,TEXT("charge and fire on raised platform"));
            ++Step; F=0;
        }
        return -1;
    }
    return Bad;
}
#endif
