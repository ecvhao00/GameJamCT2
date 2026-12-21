#include "Courier.h"
#if !UE_BUILD_SHIPPING
#include "StageData.h"
#include "CourierTuning.h"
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
    if(Step || F<4 || F>=9) Held=0;
    ++F;
    if(!Step)
    {
        if(F==1) Key(EKeys::Zero,IE_Pressed);
        if(F==3) Key(EKeys::Zero,IE_Released);
        if(F==5) { Expect(Stage==10,TEXT("0 via Enhanced Input")); Key(EKeys::Tab,IE_Pressed); }
        if(F==8)
        {
            Expect((Held&ViewMap) && !bStarted && Remaining()==10.,TEXT("Tab previews before start"));
            Key(EKeys::Tab,IE_Released);
        }
        if(F==11) Held=ChangeRoute;
        if(F==12)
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
            TInlineComponentArray<UStaticMeshComponent*> Art(Course);
            int32 Meshes=0;
            bool Bounds=true;
            for(const auto* M:Art)
            {
                if(!M->GetStaticMesh() || !M->GetStaticMesh()->GetPathName().StartsWith(TEXT("/CoilCourier/Stages/"))) continue;
                ++Meshes;
                Bounds&=M->GetCollisionEnabled()==ECollisionEnabled::NoCollision && M->Bounds.BoxExtent.GetMax()>20.;
            }
            Expect(Bounds && Meshes>=Data.Rings.Num()+2,TEXT("centimetre-scale art, no mesh collisions"));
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
            for(int32 I=0;I<Rings.Num();++I)
            {
                const auto& Art=TimeVisuals[I];
                Hidden&=Collected[I] && Art.Watch && !Art.Watch->IsVisible()
                    && Rings[I]->GetComponentLocation().Equals(Data.Rings[I])
                    && Rings[I]->GetUnscaledBoxExtent().Equals(FVector(35,47,56));
            }
            // The last watch was collected two frames ago. Its shell is still expanding.
            const auto& Popping=TimeVisuals[0];
            Hidden&=Popping.Film && Popping.Bubble && Popping.Bubble->IsVisible()
                && Popping.Bubble->GetRelativeScale3D().X>1.;
            Expect(Hidden && FMath::IsNearlyEqual(Deadline-StartedAt,10.+2.*Rings.Num(),.001),
                TEXT("fixed triggers award +2 once, watch hidden, bubble expands"));
            Held=Retry;
        }
        if(F==3+2*Rings.Num())
        {
            bool Visible=true;
            for(int32 I=0;I<Rings.Num();++I)
            {
                const auto& Art=TimeVisuals[I];
                Visible&=!Collected[I] && Art.Watch && Art.Watch->IsVisible()
                    && Art.Bubble && Art.Bubble->IsVisible() && Art.PopStart<0.
                    && Art.Bubble->GetRelativeScale3D().Equals(FVector(1,-1,1))
                    && Art.Watch->GetRelativeLocation().Equals(Art.Bubble->GetRelativeLocation());
            }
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
            Expect(Score.Base==1000 && LaunchCount==1 && Collected[0] &&
                TimeVisuals[0].Bubble && !TimeVisuals[0].Bubble->IsVisible(),
                TEXT("clear guard from controls, take watch and retire bubble"));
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
    // Independent, full-charge launches. Start each arc at rest with both feet
    // on a prescribed launch mark. No teleporting or steering during flight.
    // Target is an index into the stage's landable surfaces, or -1 for a goal.
    struct FArc { int32 Level; FVector From, To; int32 Target; double BlastTilt=0.; };
    static const FArc Arcs[]={
        {1,{0,0,0},{720,0,0},-1},
        {2,{0,0,0},{550,65,0},1}, {2,{550,65,0},{620,660,0},-1},
        {3,{0,0,0},{651,-436,0},0}, {3,{651,-436,0},{1160,-70,0},-1},
        {4,{0,0,0},{500,0,200},1}, {4,{500,0,200},{980,180,400},2},
        {4,{980,180,400},{1500,0,580},-1},
        {5,{0,0,0},{620,-60,40},1}, {5,{620,-60,40},{1250,80,80},2},
        {5,{1250,80,80},{1900,0,80},-1},
        {5,{0,0,0},{580,-380,0},3}, {5,{580,-380,0},{1240,-360,40},4},
        {5,{1240,-360,40},{1900,0,80},-1},
        {6,{0,0,0},{650,0,0},1}, {6,{680,0,0},{1390,220,-40},3},
        {6,{1510,220,-40},{2200,0,0},-1},
        {7,{0,0,0},{406,216,280},1}, {7,{490,240,280},{1340,0,160},-1},
        {7,{0,0,0},{560,-290,52},2}, {7,{560,-290,52},{1100,-290,100},3},
        {7,{1100,-290,100},{1400,0,160},-1},
        {8,{0,0,0},{670,0,0},1}, {8,{670,0,0},{680,-540,40},2},
        {8,{680,-540,40},{1320,-560,40},-1},
        {9,{0,0,0},{820,0,0},1}, {9,{820,0,0},{1325,404,140},2},
        {9,{1440,420,140},{1820,40,140},-1},
        {10,{0,0,0},{640,-100,100},1}, {10,{640,-100,100},{1240,80,140},2},
        {10,{1550,0,142},{2050,-288,340},4}, {10,{2050,-288,340},{2680,-85,240},-1},
        {1,{0,0,0},{720,0,0},-1,21},
        {1,{0,0,0},{720,383,0},-1,70},
        {2,{0,0,0},{720,-25,0},-1,70},
        {4,{620,0,200},{1500,0,580},-1,31},
        {5,{620,-60,40},{1900,0,80},-1,44},
        {6,{940,0,2},{2200,0,0},-1,44.5},
        {7,{220,0,0},{1400,0,160},-1,42},
        {8,{760,-140,0},{716,-560,40},-1,64},
        {3,{0,0,0},{1160,0,0},-1,41.5},
        {9,{820,0,0},{1820,0,140},-1,41.5},
        {10,{1540,80,142},{2680,0,240},-1,41}
    };
    const int32 Arc=Step-14;
    if(Arc>=UE_ARRAY_COUNT(Arcs)) return Bad;
    const auto& A=Arcs[Arc];
    static double Angle;
    static bool Launched, Reflected;
    const bool Bank=A.BlastTilt && ((Stage==1 && A.To.Y>0) || Stage==2 || Stage==8);
    if(F==1)
    {
        if(Stage!=A.Level) RequestStage(A.Level);
        else Held=Retry;
        Launched=Reflected=false;
    }
    if(F==2) Held=Spring;
    if(F==3)
    {
        const FVector D=A.To-A.From;
        const double G=-GetWorld()->GetGravityZ(), V2=FMath::Square(CourierTuning::FullLaunch);
        const double Discriminant=V2*V2-G*(G*D.SizeSquared2D()+2*D.Z*V2);
        Angle=A.BlastTilt ? A.BlastTilt : FMath::RadiansToDegrees(FMath::Atan2(
            G*D.Size2D(),V2+FMath::Sqrt(FMath::Max(0.,Discriminant))));
        const FRotator R(-Angle,D.Rotation().Yaw,0);
        Pose(A.From+FVector(0,0,Radius)+R.RotateVector({0,0,StartHeight-Radius}),R);
        UpdatePads();
        Launched=Touch==BothFeet && (A.BlastTilt || Discriminant>=0.);
        if(A.BlastTilt) Deadline=Now;
        else ChargeAt=Now-1.;
    }
    if(F<=3) return -1;
    if(Bank && bBlown && !Finished())
    {
        const FVector V=Body->GetPhysicsLinearVelocity();
        Reflected|=(Stage==1 && GetActorLocation().Y>120 && V.Y<-40) ||
            (Stage==2 && V.Y>200) || (Stage==8 && V.X>200);
    }
    bool Landed=false;
    if(A.Target>=0 && Touch && F*Dt>.35)
    {
        for(int I=0; I<2; ++I)
        {
            FHitResult Hit;
            const FVector Contact=PadWorld(I);
            if(GetWorld()->LineTraceSingleByChannel(Hit,Contact+FVector(0,0,4),Contact-FVector(0,0,Radius+4),
                ECC_Visibility,FCollisionQueryParams(NAME_None,false,this)) && Hit.GetComponent()==Surfaces[A.Target])
                Landed=true;
        }
    }
    if(Landed || Finished() || F*Dt>3.3)
    {
        const bool Passed=Launched && (!Bank || Reflected) && (A.Target>=0 ? Landed : Score.Base==(A.BlastTilt?700:1000));
        UE_LOG(LogTemp,Display,TEXT("COIL ROUTE %02d ST%02d %s launched=%d tilt=%.2f pos=%s score=%d"),
            Arc+1,Stage,Passed?TEXT("ok"):TEXT("miss"),int(Launched),Angle,*GetActorLocation().ToString(),Score.Base);
        Expect(Passed,Bank?TEXT("banked burst to door"):A.BlastTilt?TEXT("burst arc to door"):A.Target<0?TEXT("jump arc to door"):TEXT("jump to target pad"));
        ++Step; F=0;
    }
    return -1;
}
#endif
