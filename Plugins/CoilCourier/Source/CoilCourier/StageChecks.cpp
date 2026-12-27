#include "Courier.h"
#if !UE_BUILD_SHIPPING
#include "StageData.h"
#include "CourierTuning.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif

void ACourier::CheckStages(float Dt)
{
    static FString ThumbDir;
    static const bool bThumbCap=FParse::Value(FCommandLine::Get(),TEXT("CoilThumbCapture="),ThumbDir);
    if(bThumbCap)
    {
        static int32 Frame=0;
        static bool bInitStart=false;
        if(!bInitStart)
        {
            bInitStart=true;
            int32 StartStage=1;
            if(FParse::Value(FCommandLine::Get(),TEXT("CoilThumbStart="),StartStage) && StartStage>1 && StartStage<=Stages::Count())
                SelectStage(StartStage);
        }
        ++Frame;
#if WITH_EDITOR
        if(Frame==20) FAssetCompilingManager::Get().FinishAllCompilation();
#endif
        if(Frame==32)
        {
            const FString File=FPaths::Combine(ThumbDir,FString::Printf(TEXT("T_UI_StageThumb_%02d.png"),Stage));
            FScreenshotRequest::RequestScreenshot(File,false,false);
        }
        if(Frame==38)
        {
            if(Stage>=Stages::Count()) FPlatformMisc::RequestExit(false);
            else SelectStage(Stage+1);
            Frame=0;
        }
        return;
    }
    static const bool UIVerify=FParse::Param(FCommandLine::Get(),TEXT("CoilUIVerify"));
    if(UIVerify)
    {
        static int32 F=0;
        ++F;
#if WITH_EDITOR
        if(F==22) FAssetCompilingManager::Get().FinishAllCompilation();
#endif
        const double Now=GetWorld()->GetTimeSeconds();
        Held=0;
        if(F==40) { bHideHUD=false; FScreenshotRequest::RequestScreenshot(false); }
        if(F==48) Held=Retry;
        if(F==54) FScreenshotRequest::RequestScreenshot(false);
        if(F==74) FScreenshotRequest::RequestScreenshot(false);
        if(F==96) SelectStage(1);
        if(F==100) Held=Spring;
        if(F==103)
        {
            Flips=1;
            Body->SetWorldLocationAndRotation(FVector(660,0,165),FRotator(-12,0,0),false,nullptr,ETeleportType::TeleportPhysics);
            Body->SetPhysicsLinearVelocity(FVector(645,0,-60));
            StartedAt=Now-2.8;
            Deadline=Now+9.2;
            Previous=FVector(580,0,170);
        }
        if(F==155) FScreenshotRequest::RequestScreenshot(false);
        if(F==232) FScreenshotRequest::RequestScreenshot(false);
        if(F==335) FScreenshotRequest::RequestScreenshot(false);
        if(F==350) FScreenshotRequest::RequestScreenshot(false);
        if(F==368) FScreenshotRequest::RequestScreenshot(false);
        if(F==412) FScreenshotRequest::RequestScreenshot(false);
        if(F==425) SelectStage(1);
        if(F==429) Held=Spring;
        if(F==431) { Body->SetWorldLocationAndRotation(FVector(210,0,65),FRotator(-85,12,0),false,nullptr,ETeleportType::TeleportPhysics); Deadline=Now; }
        if(F==465 && !Finished()) Finish(0,TEXT("폭발 후 5초 경과"));
        if(F==492) FScreenshotRequest::RequestScreenshot(false);
        if(F==532) FScreenshotRequest::RequestScreenshot(false);
        if(F==563) FScreenshotRequest::RequestScreenshot(false);
        if(F>575) FPlatformMisc::RequestExit(false);
        return;
    }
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
        if(Stage>=Stages::Count()) FPlatformMisc::RequestExit(false);
        else SelectStage(Stage+1);
        Frame=0;
    }
}

// Executed after the legacy flat-course tests. Exercises all 30 stages,
// all 5 new gimmicks, and deterministic physics route arcs across 30/60/120 Hz.
int32 ACourier::RunStageChecks(float Dt)
{
    using namespace Stages;
    const int32 TotalStages=Stages::Count();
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
        if(F==11) SelectStage(TotalStages);
        if(F==12) Held=ChangeRoute;
        if(F==13)
        {
            Expect(Stage==1,TEXT("T cycles from final stage back to 01"));
            SelectStage(1);
            Step=1; F=0;
        }
        return -1;
    }

    // Per-stage verification for ALL 30 stages!
    if(Step<=TotalStages)
    {
        const FStage& Data=Stages::Get(Step);
        if(F==1)
        {
            if(Stage!=Step) { Expect(false,TEXT("advance")); SelectStage(Step); }
            Expect(Vista==Data.World && Touch==BothFeet && !bStarted && Rings.Num()==Data.Rings.Num()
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
            Expect(Bounds && Meshes>=Data.Rings.Num()+1,TEXT("centimetre-scale art, no mesh collisions"));
            if(CrumblePads.Num())
            {
                const double Delays[]={0.,1.30,1.25,1.20,1.15};
                bool Correct=true;
                for(const auto& Pad:CrumblePads)
                    Correct&=FMath::IsNearlyEqual(Pad.Delay,Delays[Data.World],.001);
                Expect(Correct,TEXT("world crumble delay leaves full charge time"));
            }
            bool Pads=true;
            int32 Count=0;
            for(const FPart& Part:Data.Parts)
            {
                if(Part.Type!=Ground && Part.Type!=Grip && Part.Type!=Ice && Part.Type!=Ramp &&
                   Part.Type!=Moving && Part.Type!=Crumble) continue;
                ++Count;
                FVector Center=Part.Center;
                if(Part.Type==Moving) Center+=Part.Vec*FMath::Sin(double(Part.Phase));
                const FVector Surface=Center+Part.Rotation.RotateVector({Stage==1?-200.:0.,0,Part.Size.Z*.5});
                Pose(Surface+Part.Rotation.RotateVector({0,0,StartHeight}),Part.Rotation);
                UpdatePads();
                Pads&=Touch==BothFeet;
                if(!Touch) UE_LOG(LogTemp,Display,TEXT("COIL MISS ST%02d %s"),Stage,*Surface.ToString());
            }
            Expect(Pads && Count==Surfaces.Num(),TEXT("two feet on each landing surface"));
            if(Stage==3 || Stage==14 || Stage==15)
            {
                const FVector Slot=Stage==3?FVector(680,0,430):Stage==14?FVector(1380,0,430):FVector(2120,40,600);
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
            const int32 Index=Rings.Num()-1-(F-2)/2;
            Pose(Data.Rings[Index].Pos);
        }
        if(F==2+2*Rings.Num())
        {
            bool Hidden=true;
            for(int32 I=0;I<Rings.Num();++I)
            {
                const auto& Art=TimeVisuals[I];
                Hidden&=Collected[I] && Art.Watch && !Art.Watch->IsVisible()
                    && Rings[I]->GetComponentLocation().Equals(Data.Rings[I].Pos)
                    && Rings[I]->GetUnscaledBoxExtent().Equals(FVector(35,47,56));
            }
            if(Rings.Num()>0)
            {
                const auto& Popping=TimeVisuals[0];
                Hidden&=Popping.Film && Popping.Bubble && Popping.Bubble->IsVisible()
                    && Popping.Bubble->GetRelativeScale3D().X>1.;
            }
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
            Expect(Visible && !bStarted && Remaining()==10. && !bSlow,TEXT("R restores clock, rings and normal speed"));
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

    const int32 PostStage=Step-TotalStages;
    if(PostStage==1)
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
    if(PostStage==2)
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
    if(PostStage==3)
    {
        if(F==1) { Expect(Stage==2,TEXT("Enter after guard jump")); SelectStage(4); }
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

    // Gimmick determinism unit tests (PostStage 4..8)
    if(PostStage==4) // LaunchPad auto-catapult to Door (Stage 05)
    {
        if(F==1) SelectStage(5);
        if(F==2) Held=Spring;
        if(F==3) Pose({540,0,100+StartHeight+10.});
        if(Finished() || F*Dt>3.5)
        {
            Expect(Score.Base==1000,TEXT("LaunchPad catapults courier straight into penthouse door"));
            ++Step; F=0;
        }
        return -1;
    }
    if(PostStage==5) // Moving raft oscillation + carry (Stage 10)
    {
        if(F==1) SelectStage(10);
        if(F>=2) Held=Spring;
        if(F==3) Pose({600,0,40+StartHeight});
        if(F*Dt>1.0)
        {
            const bool MovedY=FMath::Abs(GetActorLocation().Y)>100.;
            Expect(MovedY && Touch==BothFeet,TEXT("Moving platform carries standing courier"));
            ++Step; F=0;
        }
        return -1;
    }
    if(PostStage==6) // Crumble pad collapses after Delay and resets on R (Stage 11)
    {
        static bool bChecked=false;
        if(F==1) { SelectStage(11); bChecked=false; }
        if(F>=2 && !bChecked) Held=Spring;
        if(F==3) Pose({580,0,StartHeight});
        if(!CrumblePads.Num())
        {
            Expect(false,TEXT("crumble fixture exists"));
            ++Step; F=0;
            return -1;
        }
        const auto& Pad=CrumblePads[0];
        const double SinceLanding=(F-3)*Dt;
        if(F==3+FMath::FloorToInt(Pad.Delay/Dt)-1)
            Expect(Pad.TriggeredAt>=0. && !Pad.bFallen &&
                Pad.Box->GetCollisionEnabled()==ECollisionEnabled::QueryAndPhysics,
                TEXT("crumble pad supports courier up to delay"));
        if(!bChecked && SinceLanding>Pad.Delay+.10)
        {
            bChecked=true;
            Expect(CrumblePads[0].bFallen && CrumblePads[0].Box->GetCollisionEnabled()==ECollisionEnabled::NoCollision,
                TEXT("Crumble pad collapses after standing delay"));
            Held=Retry;
        }
        else if(bChecked && SinceLanding>Pad.Delay+.30)
        {
            Expect(CrumblePads.Num()>0 && !CrumblePads[0].bFallen &&
                CrumblePads[0].Box->GetCollisionEnabled()==ECollisionEnabled::QueryAndPhysics,
                TEXT("R restores crumbled pad"));
            ++Step; F=0;
        }
        return -1;
    }
    if(PostStage==7) // WindZone lifts courier against gravity (Stage 16)
    {
        if(F==1) SelectStage(16);
        if(F==2) Held=Spring;
        if(F==3) Pose({940,0,280});
        if(F*Dt>0.9)
        {
            Expect(GetActorLocation().Z>320.,TEXT("WindZone updraft lifts courier upward"));
            ++Step; F=0;
        }
        return -1;
    }
    if(PostStage==8) // Breakable glass shatters on high speed / blast and resets on R (Stage 19)
    {
        static bool bChecked=false;
        if(F==1) { SelectStage(19); bChecked=false; }
        if(F==2) Held=Spring;
        if(F==3)
        {
            Pose({810,0,260});
            Body->SetPhysicsLinearVelocity({680,0,0});
        }
        if(!bChecked && F*Dt>0.45 && Breakables.Num()>0)
        {
            bChecked=true;
            Expect(Breakables[0].bBroken && GetActorLocation().X>960.,TEXT("Breakable glass shatters at high speed"));
            Held=Retry;
        }
        else if(bChecked && F*Dt>0.65)
        {
            Expect(Breakables.Num()>0 && !Breakables[0].bBroken &&
                Breakables[0].Box->GetCollisionEnabled()==ECollisionEnabled::QueryAndPhysics,
                TEXT("R restores shattered glass"));
            ++Step; F=0;
        }
        return -1;
    }

    // Verified physics launch arcs: all original 10 stages (now at 1..4, 7..9, 13..15) + key new stages!
    struct FArc { int32 Level; FVector From, To; int32 Target; double BlastTilt=0.; };
    static const FArc Arcs[]={
        // World 1 (Original 01..04 + New 05..06)
        {1,{0,0,0},{720,0,0},-1},
        {2,{0,0,0},{550,65,0},1}, {2,{550,65,0},{620,660,0},-1},
        {3,{0,0,0},{651,-436,0},0}, {3,{651,-436,0},{1160,-70,0},-1},
        {4,{0,0,0},{500,0,200},1}, {4,{500,0,200},{980,180,400},2},
        {4,{980,180,400},{1500,0,580},-1},
        {6,{0,0,0},{580,-120,140},1}, {6,{1680,140,380},{2160,0,420},-1},
        // World 2 (Original 05..07 -> 07..09 + New 11..12)
        {7,{0,0,0},{620,-60,40},1}, {7,{620,-60,40},{1250,80,80},2},
        {7,{1250,80,80},{1900,0,80},-1},
        {7,{0,0,0},{580,-380,0},3}, {7,{580,-380,0},{1240,-360,40},4},
        {7,{1240,-360,40},{1900,0,80},-1},
        {8,{0,0,0},{650,0,0},1}, {8,{680,0,0},{1390,220,-40},3},
        {8,{1510,220,-40},{2200,0,0},-1},
        {9,{0,0,0},{406,216,280},1}, {9,{490,240,280},{1340,0,160},-1},
        {9,{0,0,0},{560,-290,52},2}, {9,{560,-290,52},{1100,-290,100},3},
        {9,{1100,-290,100},{1400,0,160},-1},
        {11,{0,0,0},{580,0,0},1}, {11,{1700,120,80},{2180,0,100},-1},
        {12,{1980,-100,100},{2460,0,120},-1},
        // World 3 (Original 08..10 -> 13..15 + New 16,18)
        {13,{0,0,0},{670,0,0},1}, {13,{670,0,0},{680,-540,40},2},
        {13,{680,-540,40},{1320,-560,40},-1},
        {14,{0,0,0},{820,0,0},1}, {14,{820,0,0},{1325,404,140},2},
        {14,{1440,420,140},{1820,40,140},-1},
        {15,{0,0,0},{640,-100,100},1}, {15,{640,-100,100},{1240,80,140},2},
        {15,{1550,0,142},{2050,-288,340},4}, {15,{2050,-288,340},{2680,-85,240},-1},
        {16,{1240,0,140},{1860,0,200},-1},
        {18,{2500,-120,280},{2980,0,320},-1},
        // World 4 (New 19,21,23,24)
        {19,{0,0,0},{620,0,40},1}, {19,{1240,0,80},{1780,0,100},-1},
        {21,{1220,580,120},{1740,180,160},-1},
        {23,{1760,300,180},{2300,0,220},-1},
        {24,{3120,0,620},{3700,0,680},-1},
        // World 5 (New 25,27,29,30)
        {25,{2420,0,860},{3000,0,940},-1},
        {27,{2480,0,340},{3100,0,420},-1},
        {29,{3300,160,400},{3900,0,480},-1},
        {30,{3960,0,640},{4560,0,720},-1},
        // Newly eased jump segments, keeping the original off-centre takeoffs above.
        {26,{2480,-120,300},{3100,0,360},-1},
        {27,{1860,210,260},{2520,0,340},4},
        {28,{2200,-180,240},{2780,0,300},-1},
        {29,{2080,120,202},{2700,-100,300},5},
        {29,{2700,-100,300},{3300,100,400},6},
        {30,{0,0,0},{620,-100,100},1},
        // Burst shortcuts (Original 11 + New Burst verification!)
        {1,{0,0,0},{720,0,0},-1,21},
        {1,{0,0,0},{720,383,0},-1,70},
        {2,{0,0,0},{720,-25,0},-1,70},
        {4,{620,0,200},{1500,0,580},-1,31},
        {7,{620,-60,40},{1900,0,80},-1,44},
        {8,{940,0,2},{2200,0,0},-1,44.5},
        {9,{220,0,0},{1400,0,160},-1,42},
        {13,{760,-140,0},{716,-560,40},-1,64},
        {3,{0,0,0},{1160,0,0},-1,41.5},
        {14,{820,0,0},{1820,0,140},-1,41.5},
        {15,{1540,80,142},{2680,0,240},-1,41},
        {19,{740,0,40},{1780,0,100},-1,43},
        {23,{1320,0,120},{2300,0,220},-1,43}
    };
    const int32 Arc=PostStage-9;
    if(Arc>=UE_ARRAY_COUNT(Arcs))
    {
        // Reproduce the start shortcuts separately from the positive mid-course arcs.
        // Start on both feet, fire, then change only the attitude and expire the clock.
        struct FShot { int Level; double JumpTilt, Delay, BurstTilt, Yaw; };
        static const FShot Shots[]={
            {4,22,.65,62,0}, {6,22,.65,25,0}, {8,22,1.,25,0}, {10,22,1.35,25,0},
            {11,22,1.,25,0}, {12,22,.35,25,0}, {13,0,0,36,-15}, {13,38,.35,62,-23},
            {17,22,1.,25,-3.7}, {21,22,1.35,25,5.9}, {22,22,.15,25,0},
            {27,22,.15,38,0}, {28,22,.15,25,0}
        };
        const int Index=Arc-UE_ARRAY_COUNT(Arcs);
        if(Index>=UE_ARRAY_COUNT(Shots)) return Bad;
        const FShot& Shot=Shots[Index];
        static bool Fired,BlockedShot;
        static double ApproachSpeed;
        if(F==1)
        {
            SelectStage(Shot.Level);
            Fired=BlockedShot=false;
            ApproachSpeed=0.;
        }
        if(F==2) Held=Spring;
        if(F==3)
        {
            const FRotator R(-Shot.JumpTilt,Shot.Yaw,0);
            Pose(FVector(0,0,Radius)+R.RotateVector({0,0,StartHeight-Radius}),R);
            UpdatePads();
            Fired=Touch==BothFeet;
            ChargeAt=Now-1.;
        }
        if(F==3+FMath::RoundToInt(Shot.Delay/Dt))
        {
            Body->SetWorldRotation(FRotator(-Shot.BurstTilt,Shot.Yaw,0),false,nullptr,ETeleportType::TeleportPhysics);
            Deadline=Now;
        }
        if(bBlown && !Finished() && !BlockedShot)
        {
            const double Speed=Body->GetPhysicsLinearVelocity().Size2D();
            // A natural fall or loss of speed elsewhere must never count as an interception.
            if(ApproachSpeed>300. && Speed<ApproachSpeed*.86)
            {
                TArray<FOverlapResult> Hits;
                GetWorld()->OverlapMultiByChannel(Hits,GetActorLocation(),GetActorQuat(),ECC_Visibility,
                    FCollisionShape::MakeBox(Body->GetScaledBoxExtent()+FVector(16)),
                    FCollisionQueryParams(NAME_None,false,this));
                for(const FOverlapResult& Hit:Hits)
                    for(const auto& Part:Stages::Get(Stage).Parts)
                        if(Part.Visual==RouteBlocker && Hit.GetComponent() &&
                            Hit.GetComponent()->GetComponentLocation().Equals(Part.Center))
                            BlockedShot=true;
            }
            ApproachSpeed=FMath::Max(ApproachSpeed,Speed);
        }
        if(Finished() || F*Dt>7.)
        {
            UE_LOG(LogTemp,Display,TEXT("COIL BLOCK ST%02d launched=%d burst=%d hit=%d score=%d pos=%s"),
                Stage,int(Fired),int(bBlown),int(BlockedShot),Score.Base,*GetActorLocation().ToString());
            Expect(Fired && bBlown && BlockedShot && Finished() && !Score.Base,
                Shot.Delay ? TEXT("intercept spawn jump + burst") : TEXT("intercept stationary burst"));
            ++Step; F=0;
        }
        return -1;
    }
    const auto& A=Arcs[Arc];
    static double Angle;
    static bool Launched, Reflected;
    const bool Bank=A.BlastTilt && ((Stage==1 && A.To.Y>0) || Stage==2 || Stage==13);
    if(F==1)
    {
        if(Stage!=A.Level) SelectStage(A.Level);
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
            (Stage==2 && V.Y>200) || (Stage==13 && V.X>200);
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
