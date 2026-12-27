#include "Courier.h"
#include "CourierMenuLayout.h"
#include "BonusPuzzle.h"
#include "CourierTuning.h"
#include "StageData.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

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

void ACourier::RequestStage(int32 Number)
{
    if(Records && (!CanSelect() || Screen==EScreen::Departure || bScreenChange)) return;
#if !UE_BUILD_SHIPPING
    // Only digit actions call RequestStage. In normal play Shift remains solely slow motion.
    if(bPreviewAll)
    {
        if(const auto* PC=Cast<APlayerController>(GetController()))
        {
            if(PC->IsInputKeyDown(EKeys::LeftControl) || PC->IsInputKeyDown(EKeys::RightControl)) Number+=20;
            else if(PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift)) Number+=10;
        }
    }
#endif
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
    if(bPreviewAll || RecordSlot.IsEmpty() || !Records) return;
    if(!UGameplayStatics::SaveGameToSlot(Records,RecordSlot,0))
        UE_LOG(LogTemp,Warning,TEXT("Could not save stage %d best score"),Stage);
}

bool ACourier::CanOpenBonus() const
{
    // Reaching the final stage or previewing a course does not count as a clear.
    const int32 LastCourse=Stages::Count()-1;
    return Records && Records->BestScores.IsValidIndex(LastCourse) && Records->BestScores[LastCourse]>0;
}

int32 ACourier::EarnedPieces() const
{
    return FMath::Clamp(TotalStars(),0,CourierMenu::Bonus::Goal);
}

void ACourier::ShowBonusPieces(int32 From,int32 To)
{
    BonusTarget=FMath::Clamp(To,0,CourierMenu::Bonus::Goal);
    BonusFrom=FMath::Clamp(From,0,BonusTarget);
    BonusStartedAt=GetWorld()->GetRealTimeSeconds();
}

float ACourier::BonusProgress() const
{
    if(BonusFrom==BonusTarget) return BonusTarget;
    const double Age=GetWorld()->GetRealTimeSeconds()-BonusStartedAt;
    const double Step=FMath::Min(.22,2.45/(BonusTarget-BonusFrom));
    return FMath::Clamp(float(BonusFrom+Age/Step),float(BonusFrom),float(BonusTarget));
}

void ACourier::UpdateMenuInputMode()
{
    MenuHover={};
    if(auto* PC=Cast<APlayerController>(GetController()))
    {
        PC->bShowMouseCursor=Screen==EScreen::Title || Screen==EScreen::Select || Screen==EScreen::Help || Screen==EScreen::Bonus;
        if(PC->bShowMouseCursor)
            PC->SetInputMode(FInputModeGameAndUI().SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock).SetHideCursorDuringCapture(false));
        else
            PC->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
    }
}

void ACourier::StartScreenChange(EScreen Target)
{
    if(Target==EScreen::Bonus && !CanOpenBonus())
    {
        BonusNoticeUntil=GetWorld()->GetRealTimeSeconds()+2.;
        Sound(TEXT("UI_ButtonPop"),.6f,.72f);
        return;
    }
    BonusNoticeUntil=-1.;
    if(Target==EScreen::Select && !CanSelect()) return;
    if(Target==EScreen::Playing && !CanEnter(SelectedStage)) return;
    bSettingsOpen=false;
    MenuHover={};
    bScreenChange=true;
    bHideHUD=false;
    WipeTarget=Target;
    StartResetWipe();
}

void ACourier::CompleteScreenChange()
{
    const bool bFromBonus=Screen==EScreen::Bonus;
    Screen=WipeTarget;
    if(Screen==EScreen::Playing)
    {
        LoadStage(SelectedStage);
    }
    else
    {
        ResetRun();
        if(Screen==EScreen::Title) TitleChoice=bFromBonus ? 3 : 0;
        else if(Screen==EScreen::Bonus)
        {
            ShowBonusPieces(LastViewedPieces,EarnedPieces());
            // Let the existing wipe finish before assembling any newly earned pieces.
            BonusStartedAt+=.36;
        }
        else if(Screen==EScreen::Help) HelpTab=0;
        else if(Screen==EScreen::Select) SelectedWorld=Stages::Get(SelectedStage).World;
        PlayBgm(TEXT("BGM_City"));
    }
    UpdateMenuInputMode();
}

#if !UE_BUILD_SHIPPING
void ACourier::ToggleStagePreview()
{
    PendingStage=INDEX_NONE;
    Blocked=Held;
    const bool bWasChanging=bScreenChange;
    CancelResetWipe();
    bPreviewAll=!bPreviewAll;
    if(bPreviewAll)
    {
        // Settings are editable in preview, but must not mutate the live save.
        CampaignRecords=Records;
        Records=DuplicateObject<UCourierRecords>(CampaignRecords.Get(),this);
        if(Screen==EScreen::Departure)
        {
            Screen=EScreen::Playing;
            ResetRun();
        }
        else if(bWasChanging && Screen==EScreen::Playing) ResetRun();
    }
    else
    {
        Records=CampaignRecords;
        CampaignRecords=nullptr;
        SelectedStage=FMath::Clamp(SelectedStage,1,LastOpenStage());
        SelectedWorld=Stages::Get(SelectedStage).World;
        if(!CanSelect() && (Screen==EScreen::Select || Screen==EScreen::Playing))
            Screen=EScreen::Title;
        if(Screen==EScreen::Title) TitleChoice=0;

        // Discard any preview run before recording is restored. The first departure
        // always uses the live level behind the title, which must be stage one.
        if(Screen==EScreen::Playing) SelectStage(FMath::Clamp(Stage,1,LastOpenStage()));
        else if(!CanSelect() || !CanEnter(Stage))
        {
            LoadStage(1);
            SelectedWorld=Stages::Get(SelectedStage).World;
            PlayBgm(TEXT("BGM_City"));
        }
    }
    if(Screen==EScreen::Bonus) ShowBonusPieces(EarnedPieces(),EarnedPieces());
    UpdateMenuInputMode();
}
#endif

CourierMenu::FMenuRect ACourier::MenuHitTest(FVector2D Mouse) const
{
    using namespace CourierMenu;
    if(bQuitOpen)
    {
        if(QuitCancel.Contains(Mouse)) return QuitCancel;
        if(QuitAccept.Contains(Mouse)) return QuitAccept;
        return {};
    }
    if(bSettingsOpen)
    {
        if(SettingsClose.Contains(Mouse)) return SettingsClose;
        for(int Row=0; Row<2; ++Row)
            for(auto B : {VolumeMinus(Row),VolumePlus(Row),VolumeBar(Row)})
                if(B.Contains(Mouse)) return B;
        return {};
    }
    if((Screen==EScreen::Title || Screen==EScreen::Select) && SettingsButton.Contains(Mouse))
        return SettingsButton;
    if(Screen==EScreen::Title)
    {
        for(auto B : {Start,Choose,Help,BonusButton,QuitButton})
            if(B.Contains(Mouse)) return B;
    }
    else if(Back.Contains(Mouse)) return Back;
    else if(Screen==EScreen::Select)
    {
        if(Go.Contains(Mouse)) return Go;
        for(int W=0; W<Stages::WorldCount(); ++W)
            if(WorldTab(W).Contains(Mouse)) return WorldTab(W);
        int32 First=1, Count=0;
        Stages::WorldStageRange(SelectedWorld,First,Count);
        for(int I=0; I<Count; ++I)
            if(Card(I).Contains(Mouse)) return Card(I);
    }
    else if(Screen==EScreen::Help)
    {
        for(int I=0; I<3; ++I)
            if(HelpTabBtn(I).Contains(Mouse)) return HelpTabBtn(I);
    }
    else if(Screen==EScreen::Bonus && BonusTarget && BonusReplay.Contains(Mouse)) return BonusReplay;
    return {};
}

bool ACourier::HandleMenus(uint16 Press)
{
    using namespace CourierMenu;
    auto* PC=Cast<APlayerController>(GetController());
    if(!PC) return Screen!=EScreen::Playing;
    const auto Key=[PC](FKey K){return PC->WasInputKeyJustPressed(K);};
#if !UE_BUILD_SHIPPING
    if(!bQuitOpen && Records && Key(EKeys::F9) &&
        (PC->IsInputKeyDown(EKeys::LeftControl) || PC->IsInputKeyDown(EKeys::RightControl)) &&
        (PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift)))
    {
        ToggleStagePreview();
        return true;
    }
    if(bPreviewAll && Screen==EScreen::Playing)
    {
        const int Delta=int(Key(EKeys::RightBracket))-int(Key(EKeys::LeftBracket));
        const int Count=Stages::Count();
        if(Delta) PendingStage=(Stage-1+Delta+Count)%Count+1;
        if(PendingStage!=INDEX_NONE)
        {
            SelectedStage=PendingStage;
            SelectStage(SelectedStage);
            return true;
        }
    }
#endif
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
    FVector2D Mouse=HasPointer ? (FVector2D(X,Y)-Frame.Origin)/Frame.Scale : FVector2D(-1,-1);
#if !UE_BUILD_SHIPPING
    if(MenuTestPointer.IsSet()) Mouse=MenuTestPointer.GetValue();
#endif
    const bool Click=Key(EKeys::LeftMouseButton);
    const bool Moved=Mouse!=LastPointer;
    LastPointer=Mouse;
    const bool Navigating=Up || Down || Left || Right || (Press&ViewMap) || Key(EKeys::Q) || Key(EKeys::E);
    if(Click || Moved || Navigating)
        MenuHover.Set(Click || Moved ? MenuHitTest(Mouse) : FMenuRect{},GetWorld()->GetRealTimeSeconds());
    const FMenuRect Hit=MenuHover.Current;

    if(bQuitOpen)
    {
        PendingStage=INDEX_NONE;
        const bool WasSelected=bQuitSelected;
        if(Left || Right || (Press&ViewMap)) bQuitSelected=!bQuitSelected;
        if((Moved || Click) && (Hit==QuitCancel || Hit==QuitAccept)) bQuitSelected=Hit==QuitAccept;
        if((Press&MenuBack) || (Click && Hit==QuitCancel) || (Confirm && !bQuitSelected))
        {
            bQuitOpen=false;
            MenuHover={};
            Sound(TEXT("UI_TypeTick"),.42f);
        }
        else if((Click && Hit==QuitAccept) || (Confirm && bQuitSelected))
        {
            UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
        }
        else if(WasSelected!=bQuitSelected) Sound(TEXT("UI_TypeTick"),.35f);
        return true;
    }

    // Settings is a separate page over the originating menu. Swallow all stage
    // shortcuts while editing audio so closing it restores the same selection.
    const bool OptionsKey=Key(EKeys::O);
    if(bSettingsOpen)
    {
        PendingStage=INDEX_NONE;
        if((Press&MenuBack) || OptionsKey || (Click && Hit==SettingsClose))
        {
            bSettingsOpen=false;
            MenuHover={};
            Sound(TEXT("UI_TypeTick"),0.42f);
            return true;
        }
        const int32 PreviousRow=SettingsRow;
        if(Up || Down || (Press&ViewMap)) SettingsRow=1-SettingsRow;
        if(Click || Moved)
        {
            for(int32 Row=0; Row<2; ++Row)
                if(VolumeRow(Row).Contains(Mouse)) SettingsRow=Row;
        }
        if(PreviousRow!=SettingsRow) Sound(TEXT("UI_TypeTick"),0.35f);
        if(Records)
        {
            float& Volume=SettingsRow==0 ? Records->BgmVolume : Records->SfxVolume;
            const FMenuRect Bar=VolumeBar(SettingsRow);
            int32 Steps=FMath::RoundToInt(Volume*10.f);
            if(Right || (Click && Hit==VolumePlus(SettingsRow))) ++Steps;
            else if(Left || (Click && Hit==VolumeMinus(SettingsRow))) --Steps;
            else if(Click && Hit==Bar)
                Steps=FMath::RoundToInt(10.f*(Mouse.X-Bar.X)/Bar.W);
            else return true;
            const float Value=FMath::Clamp(Steps,0,10)/10.f;
            if(!FMath::IsNearlyEqual(Value,Volume))
            {
                Volume=Value;
                SaveRecords();
                Sound(TEXT("UI_TypeTick"),.48f);
            }
        }
        return true;
    }
    if((Screen==EScreen::Title || Screen==EScreen::Select) &&
        (OptionsKey || (Click && Hit==SettingsButton)))
    {
        PendingStage=INDEX_NONE;
        SettingsRow=0;
        BonusNoticeUntil=-1.;
        bSettingsOpen=true;
        MenuHover={};
        Sound(TEXT("UI_ButtonPop"),.55f);
        return true;
    }

    const int32 Number=PendingStage;
    PendingStage=INDEX_NONE;
    if(Screen==EScreen::Bonus)
    {
        if(!bPreviewAll) LastViewedPieces=FMath::Max(LastViewedPieces,FMath::FloorToInt(BonusProgress()));
        if((Press&MenuBack) || (Click && Hit==Back))
        {
            StartScreenChange(EScreen::Title);
            return true;
        }
#if !UE_BUILD_SHIPPING
        if(bPreviewAll && (Left || Right || Key(EKeys::Home) || Key(EKeys::End)))
        {
            const int32 Target=Key(EKeys::Home) ? 0 : Key(EKeys::End) ? Bonus::Goal :
                FMath::Clamp(BonusTarget+(Right?1:-1),0,Bonus::Goal);
            ShowBonusPieces(Target>BonusTarget ? Target-1 : Target,Target);
            Sound(TEXT("UI_TypeTick"),.48f);
            return true;
        }
#endif
        if(BonusTarget && (Confirm || (Click && Hit==BonusReplay)))
        {
            const bool bSkip=BonusProgress()<BonusTarget;
            ShowBonusPieces(bSkip ? BonusTarget : 0,BonusTarget);
            Sound(bSkip ? TEXT("UI_TypeTick") : TEXT("UI_IllustSwoosh"),.5f);
        }
        return true;
    }
    if((Press&MenuBack) && Screen!=EScreen::Title)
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
            if(Hit==Back) { StartScreenChange(EScreen::Title); return true; }
            for(int32 I=0; I<3; ++I)
                if(Hit==HelpTabBtn(I)) HelpTab=I;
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
        const int32 PreviousChoice=TitleChoice;
        if(Up || Down)
        {
            const int32 Step=Up ? -1 : 1;
            do { TitleChoice=(TitleChoice+5+Step)%5; }
            while(TitleChoice==1 && !CanSelect());
        }
        else if(Right) TitleChoice=3;
        else if(Left && TitleChoice>=3) TitleChoice=TitleChoice==4 ? 0 : 2;
        const bool OnStart=Hit==Start;
        const bool OnChoose=CanSelect() && Hit==Choose;
        const bool OnHelp=Hit==Help;
        const bool OnBonus=Hit==BonusButton;
        const bool OnButton=OnStart || OnChoose || OnHelp || OnBonus || Hit==QuitButton;
        if((Moved || Click) && OnButton)
            TitleChoice=OnStart ? 0 : OnChoose ? 1 : OnHelp ? 2 : OnBonus ? 3 : 4;
        if((Press&MenuBack) || (TitleChoice==4 && (Confirm || (Click && Hit==QuitButton))))
        {
            bQuitOpen=true;
            bQuitSelected=false;
            BonusNoticeUntil=-1.;
            MenuHover={};
            Sound(TEXT("UI_ButtonPop"),.55f);
            return true;
        }
        if(PreviousChoice!=TitleChoice && !(OnBonus && Click)) Sound(TEXT("UI_TypeTick"),0.42f);
        if(Confirm || (Click && OnButton))
        {
            if(TitleChoice==3)
            {
                StartScreenChange(EScreen::Bonus);
                return true;
            }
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
        if(Hit==Back) { StartScreenChange(EScreen::Title); return true; }
        for(int32 WIdx=0; WIdx<Stages::WorldCount(); ++WIdx)
        {
            if(Hit==WorldTab(WIdx)) { SwitchWorld(WIdx); return true; }
        }
        Stages::WorldStageRange(SelectedWorld,FirstInWorld,WorldLen);
        for(int32 I=0; I<WorldLen; ++I)
        {
            const int32 CandStage=FirstInWorld+I;
            if(CandStage<=Open && Hit==Card(I))
            {
                SelectedStage=CandStage;
                break;
            }
        }
    }

    if(SelectedStage!=PreviousStage) Sound(TEXT("UI_TypeTick"),0.40f);
    if(Confirm || (Click && Hit==Go)) StartScreenChange(EScreen::Playing);
    return true;
}
