#include "Courier.h"
#include "CourierMenuLayout.h"
#include "CourierTuning.h"
#include "StageData.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

void ACourier::EnsureRecordArrays()
{
    if(!Records) return;
    const int32 N=Stages::Count();
    if(Records->BestScores.Num()<N) Records->BestScores.SetNumZeroed(N);
    if(Records->NormalCleared.Num()<N) Records->NormalCleared.SetNumZeroed(N);
    if(Records->BurstCleared.Num()<N) Records->BurstCleared.SetNumZeroed(N);
    // Migrate legacy saves that only stored BestScores
    for(int32 I=0; I<N; ++I)
    {
        if(Records->BestScores[I]>0 && !Records->NormalCleared[I] && !Records->BurstCleared[I])
        {
            if(Records->BestScores[I]>=1000) Records->NormalCleared[I]=true;
            else Records->BurstCleared[I]=true;
        }
    }
    Records->BgmVolume=FMath::Clamp(Records->BgmVolume,0.f,1.f);
    Records->SfxVolume=FMath::Clamp(Records->SfxVolume,0.f,1.f);
    Records->SelectedSkin=FMath::Clamp(Records->SelectedSkin,0,SkinCount-1);
}

void ACourier::InitMenus()
{
    RecordSlot=TEXT("VendingDelivery_Bests");
#if !UE_BUILD_SHIPPING
    if(!UseTransitions() || FParse::Param(FCommandLine::Get(),TEXT("CoilUIVerify")))
    {
        Screen=EScreen::Playing;
        RecordSlot.Reset();
        UpdateMenuInputMode();
        return;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("CoilMenuCheck")))
        RecordSlot=TEXT("VendingDelivery_Test_")+FGuid::NewGuid().ToString();
#endif
    if(UGameplayStatics::DoesSaveGameExist(RecordSlot,0))
        Records=Cast<UCourierRecords>(UGameplayStatics::LoadGameFromSlot(RecordSlot,0));
    if(!Records) Records=NewObject<UCourierRecords>(this);
    EnsureRecordArrays();
    ApplySkin();
    UpdateMenuInputMode();
}

int32 ACourier::LastOpenStage() const
{
    if(!Records || bPreviewAll) return Stages::Count();
    int32 N=1;
    while(N<Records->BestScores.Num() && Records->BestScores[N-1]>0) ++N;
    return FMath::Min(N,Stages::Count());
}

bool ACourier::CanEnter(int32 Number) const
{
    return !Records || (Number>=1 && Number<=LastOpenStage());
}

int32 ACourier::TotalStars() const
{
    if(!Records) return 0;
    int32 Sum=0;
    for(int32 S : Records->BestScores) Sum+=CourierTuning::StarsForScore(S);
    return Sum;
}

int32 ACourier::TotalBurstBadges() const
{
    if(!Records) return 0;
    int32 Sum=0;
    for(bool B : Records->BurstCleared) if(B) ++Sum;
    return Sum;
}

int32 ACourier::WorldStars(int32 WorldIdx) const
{
    if(!Records) return 0;
    int32 First=1, Num=0;
    Stages::WorldStageRange(WorldIdx,First,Num);
    int32 Sum=0;
    for(int32 I=0; I<Num; ++I)
    {
        const int32 Idx=First-1+I;
        if(Records->BestScores.IsValidIndex(Idx))
            Sum+=CourierTuning::StarsForScore(Records->BestScores[Idx]);
    }
    return Sum;
}

bool ACourier::IsSkinUnlocked(int32 SkinIdx) const
{
    if(SkinIdx<=0) return true;
    if(bPreviewAll) return true;
    const int32 Stars=TotalStars();
    const int32 Bursts=TotalBurstBadges();
    if(SkinIdx==1) return Stars>=12;
    if(SkinIdx==2) return Stars>=36 || Bursts>=8;
    if(SkinIdx==3) return Stars>=60 || Bursts>=15;
    return false;
}

void ACourier::RequestStage(int32 Number)
{
    if(Records && (!CanSelect() || Screen==EScreen::Departure || bScreenChange)) return;
    if(CanEnter(Number)) PendingStage=Number;
}

void ACourier::RecordScore()
{
    if(!Records || bPreviewAll || !Records->BestScores.IsValidIndex(Stage-1)) return;
    EnsureRecordArrays();
    const int32 Idx=Stage-1;
    ++Records->TotalDeliveries;
    Records->TotalFlips+=Flips;

    bool bDirty=true;
    int32& Best=Records->BestScores[Idx];
    if(Score.Total()>Best)
    {
        bNewRecord=(Best>0);
        Best=Score.Total();
    }
    if(bBlown)
    {
        if(!Records->BurstCleared[Idx]) { Records->BurstCleared[Idx]=true; bNewBurstBadge=true; }
    }
    else
    {
        if(!Records->NormalCleared[Idx]) { Records->NormalCleared[Idx]=true; bNewNormalBadge=true; }
    }
    if(bDirty) SaveRecords();
}

void ACourier::SaveRecords()
{
    if(RecordSlot.IsEmpty() || !Records) return;
    if(!UGameplayStatics::SaveGameToSlot(Records,RecordSlot,0))
        UE_LOG(LogTemp,Warning,TEXT("Could not save stage %d best score"),Stage);
}

void ACourier::UpdateMenuInputMode()
{
    if(auto* PC=Cast<APlayerController>(GetController()))
    {
        PC->bShowMouseCursor=Screen==EScreen::Title || Screen==EScreen::Select || Screen==EScreen::Help;
        if(PC->bShowMouseCursor)
            PC->SetInputMode(FInputModeGameAndUI().SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock).SetHideCursorDuringCapture(false));
        else
            PC->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
    }
}

void ACourier::StartScreenChange(EScreen Target)
{
    if(Target==EScreen::Select && !CanSelect()) return;
    if(Target==EScreen::Playing && !CanEnter(SelectedStage)) return;
    bSettingsOpen=false;
    bScreenChange=true;
    bHideHUD=false;
    WipeTarget=Target;
    StartResetWipe();
}

void ACourier::CompleteScreenChange()
{
    Screen=WipeTarget;
    if(Screen==EScreen::Playing)
    {
        LoadStage(SelectedStage);
    }
    else
    {
        ResetRun();
        if(Screen==EScreen::Title) TitleChoice=0;
        else if(Screen==EScreen::Help) HelpTab=0;
        else if(Screen==EScreen::Select) SelectedWorld=Stages::Get(SelectedStage).World;
        PlayBgm(TEXT("BGM_City"));
    }
    UpdateMenuInputMode();
}

bool ACourier::HandleMenus(uint16 Press)
{
    using namespace CourierMenu;
    if(Screen==EScreen::Departure)
    {
        UpdateDeparture();
        return true;
    }
    if(bScreenChange)
    {
        PendingStage=INDEX_NONE;
        Blocked=Held;
        return true;
    }
    if(Screen==EScreen::Playing)
    {
        if(!CanSelect() || !(Press&MenuBack) || WipeState!=EWipeState::None) return false;
        SelectedStage=FMath::Clamp(Stage,1,Stages::Count());
        SelectedWorld=Stages::Get(SelectedStage).World;
        PendingStage=INDEX_NONE;
        StartScreenChange(EScreen::Select);
        return true;
    }

    APlayerController* PC=Cast<APlayerController>(GetController());
    if(!PC) return true;
    const auto Key=[PC](FKey K){return PC->WasInputKeyJustPressed(K);};
    if(Screen==EScreen::Select && Key(EKeys::F9) &&
        (PC->IsInputKeyDown(EKeys::LeftControl) || PC->IsInputKeyDown(EKeys::RightControl)) &&
        (PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift)))
    {
        bPreviewAll=!bPreviewAll;
        SelectedStage=FMath::Min(SelectedStage,LastOpenStage());
        SelectedWorld=Stages::Get(SelectedStage).World;
        PendingStage=INDEX_NONE;
        ApplySkin();
        return true;
    }
    const bool Confirm=(Press&(Spring|Advance))!=0;
    const bool Up=(Press&ForwardLean) || Key(EKeys::Up);
    const bool Down=(Press&BackLean) || Key(EKeys::Down);
    const bool Left=(Press&TurnLeft) || Key(EKeys::Left);
    const bool Right=(Press&TurnRight) || Key(EKeys::Right);
    int32 Width=0,Height=0;
    PC->GetViewportSize(Width,Height);
    FMenuFrame Frame(Width,Height);
    float X=0,Y=0;
    const bool HasPointer=Frame.Scale>0 && PC->GetMousePosition(X,Y);
    const FVector2D Mouse=HasPointer ? (FVector2D(X,Y)-Frame.Origin)/Frame.Scale : FVector2D(-1,-1);
    const bool Click=HasPointer && Key(EKeys::LeftMouseButton);
    const bool Moved=HasPointer && !Mouse.Equals(LastPointer,0.5);
    LastPointer=Mouse;

    // Volume settings overlay (Title or Select)
    if(bSettingsOpen)
    {
        PendingStage=INDEX_NONE;
        if((Press&MenuBack) || (Click && SettingsClose.Contains(Mouse)))
        {
            bSettingsOpen=false;
            Sound(TEXT("UI_TypeTick"),0.42f);
            return true;
        }
        auto Adjust=[this](float& Target,float Delta)
        {
            if(!Records) return;
            Target=FMath::Clamp(FMath::RoundToFloat((Target+Delta)*10.f)/10.f,0.f,1.f);
            SaveRecords();
            Sound(TEXT("UI_TypeTick"),0.48f);
        };
        if(Records && Click)
        {
            if(BgmMinus.Contains(Mouse)) Adjust(Records->BgmVolume,-0.1f);
            else if(BgmPlus.Contains(Mouse)) Adjust(Records->BgmVolume,0.1f);
            else if(SfxMinus.Contains(Mouse)) Adjust(Records->SfxVolume,-0.1f);
            else if(SfxPlus.Contains(Mouse)) Adjust(Records->SfxVolume,0.1f);
        }
        return true;
    }

    const int32 Number=PendingStage;
    PendingStage=INDEX_NONE;
    if(Press&MenuBack)
    {
        if(Screen==EScreen::Select || Screen==EScreen::Help) StartScreenChange(EScreen::Title);
        return true;
    }
    if(Screen==EScreen::Help)
    {
        const int32 PrevTab=HelpTab;
        if(Left)  HelpTab=(HelpTab+2)%3;
        if(Right || (Press&ViewMap)) HelpTab=(HelpTab+1)%3;
        if(Key(EKeys::One))   HelpTab=0;
        if(Key(EKeys::Two))   HelpTab=1;
        if(Key(EKeys::Three)) HelpTab=2;
        if(Click)
        {
            if(Back.Contains(Mouse)) { StartScreenChange(EScreen::Title); return true; }
            for(int32 I=0; I<3; ++I)
                if(HelpTabBtn(I).Contains(Mouse)) HelpTab=I;
        }
        if(HelpTab!=PrevTab) Sound(TEXT("UI_TypeTick"),0.42f);
        return true;
    }
    if(Number!=INDEX_NONE && CanSelect() && CanEnter(Number))
    {
        if(Screen==EScreen::Title) StartScreenChange(EScreen::Select);
        else if(Number==SelectedStage) StartScreenChange(EScreen::Playing);
        SelectedStage=Number;
        SelectedWorld=Stages::Get(SelectedStage).World;
        return true;
    }

    if(Screen==EScreen::Title)
    {
        if(Click && TitleSettings.Contains(Mouse))
        {
            bSettingsOpen=true;
            Sound(TEXT("UI_TypeTick"),0.42f);
            return true;
        }
        const int32 PreviousChoice=TitleChoice;
        if(Up)
        {
            if(CanSelect()) TitleChoice=(TitleChoice+2)%3;
            else TitleChoice=(TitleChoice==0 ? 2 : 0);
        }
        else if(Down)
        {
            if(CanSelect()) TitleChoice=(TitleChoice+1)%3;
            else TitleChoice=(TitleChoice==0 ? 2 : 0);
        }
        const bool OnStart=Start.Contains(Mouse);
        const bool OnChoose=CanSelect() && Choose.Contains(Mouse);
        const bool OnHelp=Help.Contains(Mouse);
        if((Moved || Click) && (OnStart || OnChoose || OnHelp))
            TitleChoice=OnStart ? 0 : OnChoose ? 1 : 2;
        if(PreviousChoice!=TitleChoice) Sound(TEXT("UI_TypeTick"),0.42f);
        if(Confirm || (Click && (OnStart || OnChoose || OnHelp)))
        {
            if(TitleChoice==2)
            {
                StartScreenChange(EScreen::Help);
                return true;
            }
            if(TitleChoice==0) SelectedStage=1;
            if(TitleChoice==0 && !CanSelect())
            {
                Screen=EScreen::Departure;
                DepartureStart=GetWorld()->GetRealTimeSeconds();
                Blocked=Held;
                UpdateMenuInputMode();
                return true;
            }
            SelectedWorld=Stages::Get(SelectedStage).World;
            StartScreenChange(TitleChoice==0 ? EScreen::Playing : EScreen::Select);
        }
        return true;
    }

    // STAGE SELECT (5-World Tabs + 3x2 Card Grid)
    const int32 PreviousStage=SelectedStage;
    const int32 Open=LastOpenStage();
    SelectedStage=FMath::Clamp(SelectedStage,1,Open);
    SelectedWorld=FMath::Clamp(SelectedWorld,0,Stages::WorldCount()-1);

    int32 FirstInWorld=1, WorldLen=0;
    Stages::WorldStageRange(SelectedWorld,FirstInWorld,WorldLen);

    auto SwitchWorld=[&](int32 WIdx)
    {
        int32 F1=1, Len=0;
        Stages::WorldStageRange(WIdx,F1,Len);
        if(F1<=Open)
        {
            SelectedWorld=WIdx;
            if(SelectedStage<F1 || SelectedStage>=F1+Len)
                SelectedStage=F1;
            Sound(TEXT("UI_TypeTick"),0.42f);
        }
    };

    // World tab shortcuts: Q / E / Tab
    if(Key(EKeys::Q))
    {
        for(int32 Step=1; Step<=Stages::WorldCount(); ++Step)
        {
            const int32 Cand=(SelectedWorld+Stages::WorldCount()-Step)%Stages::WorldCount();
            int32 F1=1, Len=0; Stages::WorldStageRange(Cand,F1,Len);
            if(F1<=Open) { SwitchWorld(Cand); break; }
        }
    }
    if(Key(EKeys::E) || (Press&ViewMap))
    {
        for(int32 Step=1; Step<=Stages::WorldCount(); ++Step)
        {
            const int32 Cand=(SelectedWorld+Step)%Stages::WorldCount();
            int32 F1=1, Len=0; Stages::WorldStageRange(Cand,F1,Len);
            if(F1<=Open) { SwitchWorld(Cand); break; }
        }
    }

    // Recompute range after potential world switch
    Stages::WorldStageRange(SelectedWorld,FirstInWorld,WorldLen);
    int32 Local=SelectedStage-FirstInWorld;
    const int32 OpenInWorld=FMath::Clamp(Open-FirstInWorld+1,0,WorldLen);
    if((Up || Down) && OpenInWorld>3)
    {
        const int32 NextLocal=Local>=3 ? Local-3 : FMath::Min(Local+3,OpenInWorld-1);
        SelectedStage=FirstInWorld+NextLocal;
    }
    if(Left || Right)
    {
        const int32 ZeroIdx=(SelectedStage-1+(Right?1:Open-1))%Open;
        SelectedStage=ZeroIdx+1;
        SelectedWorld=Stages::Get(SelectedStage).World;
    }

    if(Click)
    {
        if(Back.Contains(Mouse)) { StartScreenChange(EScreen::Title); return true; }
        if(SelectSetBtn.Contains(Mouse))
        {
            bSettingsOpen=true;
            Sound(TEXT("UI_TypeTick"),0.42f);
            return true;
        }
        if(SelectSkinBtn.Contains(Mouse) && Records)
        {
            for(int32 Step=1; Step<=SkinCount; ++Step)
            {
                const int32 Cand=(Records->SelectedSkin+Step)%SkinCount;
                if(IsSkinUnlocked(Cand))
                {
                    Records->SelectedSkin=Cand;
                    ApplySkin();
                    SaveRecords();
                    Sound(TEXT("UI_ButtonPop"),0.55f,1.08f);
                    break;
                }
            }
            return true;
        }
        for(int32 WIdx=0; WIdx<Stages::WorldCount(); ++WIdx)
        {
            if(WorldTab(WIdx).Contains(Mouse)) { SwitchWorld(WIdx); return true; }
        }
        Stages::WorldStageRange(SelectedWorld,FirstInWorld,WorldLen);
        for(int32 I=0; I<WorldLen; ++I)
        {
            const int32 CandStage=FirstInWorld+I;
            if(CandStage<=Open && Card(I).Contains(Mouse))
            {
                SelectedStage=CandStage;
                break;
            }
        }
    }

    if(SelectedStage!=PreviousStage) Sound(TEXT("UI_TypeTick"),0.40f);
    if(Confirm || (Click && Go.Contains(Mouse))) StartScreenChange(EScreen::Playing);
    return true;
}
