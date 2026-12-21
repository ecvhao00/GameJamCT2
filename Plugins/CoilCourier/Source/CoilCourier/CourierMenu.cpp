#include "Courier.h"
#include "CourierMenuLayout.h"
#include "StageData.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

void ACourier::InitMenus()
{
    RecordSlot=TEXT("VendingDelivery_Bests");
#if !UE_BUILD_SHIPPING
    // Existing photo and physics fixtures must never write to a player's save.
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
    Records->BestScores.SetNumZeroed(UE_ARRAY_COUNT(Stages::Layouts));
    UpdateMenuInputMode();
}

// An older save can contain clears after a gap. Only consecutive clears grant access.
int32 ACourier::LastOpenStage() const
{
    if(!Records || bPreviewAll) return UE_ARRAY_COUNT(Stages::Layouts);
    int32 N=1;
    while(N<Records->BestScores.Num() && Records->BestScores[N-1]>0) ++N;
    return N;
}

bool ACourier::CanEnter(int32 Number) const
{
    return !Records || (Number>=1 && Number<=LastOpenStage());
}

void ACourier::RequestStage(int32 Number)
{
    if(Records && (!CanSelect() || Screen==EScreen::Departure || bScreenChange)) return;
    if(CanEnter(Number)) PendingStage=Number;
}

void ACourier::RecordScore()
{
    if(!Records || bPreviewAll || !Records->BestScores.IsValidIndex(Stage-1)) return;
    int32& Best=Records->BestScores[Stage-1];
    if(Score.Total()<=Best) return;
    Best=Score.Total();
    SaveRecords();
}

void ACourier::SaveRecords()
{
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
        SelectedStage=FMath::Max(Stage,1);
        PendingStage=INDEX_NONE;
        StartScreenChange(EScreen::Select);
        return true;
    }

    APlayerController* PC=Cast<APlayerController>(GetController());
    if(!PC) return true;
    const auto Key=[PC](FKey K){return PC->WasInputKeyJustPressed(K);};
    // Session-only preview. Never show a shortcut or write scores in this mode.
    if(Screen==EScreen::Select && Key(EKeys::F9) &&
        (PC->IsInputKeyDown(EKeys::LeftControl) || PC->IsInputKeyDown(EKeys::RightControl)) &&
        (PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift)))
    {
        bPreviewAll=!bPreviewAll;
        SelectedStage=FMath::Min(SelectedStage,LastOpenStage());
        PendingStage=INDEX_NONE;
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
        return true;
    }

    if(Screen==EScreen::Title)
    {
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
                DepartureCue=0;
                Blocked=Held;
                UpdateMenuInputMode();
                Sound(TEXT("UI_ButtonPop"),.7f,1.15f);
                return true;
            }
            StartScreenChange(TitleChoice==0 ? EScreen::Playing : EScreen::Select);
        }
        return true;
    }

    const int32 PreviousStage=SelectedStage;
    int32 Index=SelectedStage-1;
    const int32 Open=LastOpenStage();
    if((Up || Down) && Open>5) Index=Index>=5 ? Index-5 : FMath::Min(Index+5,Open-1);
    if(Left || Right) Index=(Index+(Right?1:Open-1))%Open;
    if(Click)
    {
        if(Back.Contains(Mouse)) { StartScreenChange(EScreen::Title); return true; }
        for(int32 I=0;I<Open;++I) if(Card(I).Contains(Mouse)) Index=I;
    }
    SelectedStage=Index+1;
    if(SelectedStage!=PreviousStage) Sound(TEXT("UI_TypeTick"),0.40f);
    if(Confirm || (Click && Go.Contains(Mouse))) StartScreenChange(EScreen::Playing);
    return true;
}
