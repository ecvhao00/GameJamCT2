#include "Courier.h"
#if !UE_BUILD_SHIPPING
#include "CourierTuning.h"
#include "StageData.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"

// Run with -game -benchmark -fps=60 -CoilMenuCheck. Exercises title, departure,
// 5-world stage select, dual badges, skin unlocks, and save persistence.
void ACourier::CheckMenus()
{
    static const bool Enabled=FParse::Param(FCommandLine::Get(),TEXT("CoilMenuCheck"));
    if(!Enabled) return;
    static int Frame=0,Failures=0;
    ++Frame;
    auto Test=[](bool Ok,const TCHAR* Label)
    {
        if(!Ok) ++Failures;
        UE_LOG(LogTemp,Display,TEXT("MENU TEST %s %s"),Ok?TEXT("PASS"):TEXT("FAIL"),Label);
    };
    auto Key=[](APlayerController* PC,FKey K,EInputEvent Event)
    {
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,Event,FPlatformTime::Cycles64()));
    };
    auto Tap=[&](int At,FKey K)
    {
        if(Frame==At || Frame==At+2)
            Key(CastChecked<APlayerController>(GetController()),K,Frame==At ? IE_Pressed : IE_Released);
    };
    auto Shot=[](const TCHAR* Name)
    {
        FString Dir;
        if(FParse::Value(FCommandLine::Get(),TEXT("CoilMenuShots="),Dir))
            FScreenshotRequest::RequestScreenshot(FPaths::Combine(Dir,FString(Name)+TEXT(".png")),false,false);
    };
    if(Frame==40)
    {
        using CourierTuning::StarsForScore;
        Test(Screen==EScreen::Title && !bStarted,TEXT("title ready"));
        Test(!StarsForScore(0) && StarsForScore(700)==1 && StarsForScore(1099)==1 &&
            StarsForScore(1100)==2 && StarsForScore(1399)==2 && StarsForScore(1400)==3,TEXT("star thresholds"));
        Shot(TEXT("Title"));
    }
    Tap(44,EKeys::S);
    Tap(48,EKeys::Zero);
    if(Frame==51) Test(!CanSelect() && Screen==EScreen::Title && TitleChoice==2,TEXT("selection locked, down skips to help"));
    Tap(52,EKeys::W);
    if(Frame==56) Test(!CanSelect() && Screen==EScreen::Title && TitleChoice==0,TEXT("up returns to start before first departure"));
    Tap(60,EKeys::Enter);
    Tap(115,EKeys::Zero);
    Tap(233,EKeys::Escape);
    Tap(280,EKeys::SpaceBar);
    Tap(355,EKeys::T);
    if(Frame==380)
        Test(Screen==EScreen::Departure && Stage==1 && !bStarted && Remaining()==10.,TEXT("intro cannot be interrupted"));
    if(Frame==419)
    {
        const auto* Save=Cast<UCourierRecords>(UGameplayStatics::LoadGameFromSlot(RecordSlot,0));
        Test(Screen==EScreen::Playing && CanSelect() && Save && Save->bSawDeparture && !bStarted && Remaining()==10.,TEXT("first entry saved, ready at 10 s"));
    }
    Tap(420,EKeys::Zero);
    Tap(425,EKeys::T);
    if(Frame==430) Test(Stage==1 && LastOpenStage()==1,TEXT("locked shortcuts"));
    Tap(455,EKeys::Escape);
    Tap(504,EKeys::D);
    Tap(508,EKeys::Two);
    if(Frame==515)
    {
        Test(Screen==EScreen::Select && SelectedStage==1 && SelectedWorld==0,TEXT("locked cards"));
        Shot(TEXT("Locked"));
    }
    Tap(519,EKeys::BackSpace);
    Tap(570,EKeys::SpaceBar);
    if(Frame==615) Test(Stage==1 && Screen==EScreen::Playing && !bStarted,TEXT("subsequent start skips reveal"));
    Tap(617,EKeys::SpaceBar);
    if(Frame==623)
    {
        Test(bStarted,TEXT("gameplay input"));
        Finish(0,TEXT("test"));
        Test(LastOpenStage()==1,TEXT("failure cannot unlock"));
        SelectStage(1);
        bTimeEligible=false;
        bBlown=true;
        Finish(700,TEXT(""));
        Test(LastOpenStage()==2 && Records->BestScores[0]==700 && Records->BurstCleared[0] && !Records->NormalCleared[0],
            TEXT("one-star burst clear records burst badge and unlocks 02"));
    }
    Tap(629,EKeys::Enter);
    if(Frame==638)
    {
        Test(Stage==2,TEXT("advance to newly unlocked course"));
        bStarted=true;
        Deadline=GetWorld()->GetTimeSeconds()+2.;
        StartedAt=GetWorld()->GetTimeSeconds()-6.;
        Finish(1000,TEXT(""));
        Test(Records->BestScores[1]==1100 && Records->NormalCleared[1] && LastOpenStage()==3,TEXT("perfect plus 100 unlocks 03"));
    }
    Tap(642,EKeys::Enter);
    if(Frame==649)
    {
        Flips=1;
        bStarted=true;
        StartedAt=GetWorld()->GetTimeSeconds()-3;
        Deadline=GetWorld()->GetTimeSeconds()+9;
        Finish(1000,TEXT(""));
        const auto* Saved=Cast<UCourierRecords>(UGameplayStatics::LoadGameFromSlot(RecordSlot,0));
        Test(Stage==3 && LastOpenStage()==4 && Saved && Saved->BestScores[2]==1750 && Saved->NormalCleared[2],TEXT("saved three-star clear"));
    }
    Tap(655,EKeys::SpaceBar);
    Tap(670,EKeys::R);
    if(Frame==717)
    {
        bTimeEligible=false;
        bBlown=true;
        Finish(700,TEXT(""));
        Test(Records->BestScores[2]==1750 && Records->NormalCleared[2] && Records->BurstCleared[2] && LastOpenStage()==4,
            TEXT("replay burst keeps higher best and adds burst badge"));
    }
    Tap(722,EKeys::Escape);
    Tap(770,EKeys::Four);
    if(Frame==778)
    {
        Test(Screen==EScreen::Select && SelectedStage==4 && SelectedWorld==0,TEXT("pick unlocked course"));
        Shot(TEXT("Ratings"));
    }
    auto Chord=[&](int At)
    {
        Tap(At,EKeys::F9);
        for(FKey K : {EKeys::LeftControl,EKeys::LeftShift})
            if(Frame==At-2 || Frame==At+4) Key(CastChecked<APlayerController>(GetController()),K,Frame<At ? IE_Pressed : IE_Released);
    };
    Chord(784);
    Tap(792,EKeys::E);
    if(Frame==798)
    {
        Test(bPreviewAll && SelectedWorld==1 && LastOpenStage()==Stages::Count(),TEXT("session preview unlocks all worlds and E switches world tab"));
        SelectStage(Stages::Count());
        Finish(1000,TEXT(""));
        Test(Records->BestScores[Stages::Count()-1]==0,TEXT("preview cannot write records"));
        ResetRun();
    }
    Chord(806);
    if(Frame==815)
    {
        Test(!bPreviewAll && SelectedStage==4 && LastOpenStage()==4,TEXT("restore campaign locks"));
        for(int N=4;N<=Stages::Count();N++)
        {
            SelectStage(N);
            Flips=1;
            bStarted=true;
            StartedAt=GetWorld()->GetTimeSeconds()-3;
            Deadline=GetWorld()->GetTimeSeconds()+9;
            Finish(1000,TEXT(""));
            Test(Stage==N && LastOpenStage()==FMath::Min(Stages::Count(),N+1),TEXT("one course per clear"));
        }
        Test(TotalStars()>=80 && IsSkinUnlocked(1) && IsSkinUnlocked(2) && IsSkinUnlocked(3),TEXT("star mastery unlocks all skins"));
        StartScreenChange(EScreen::Help);
    }
    if(Frame==860)
    {
        Test(Screen==EScreen::Help && HelpTab==0,TEXT("help screen opens on controls tab"));
        Shot(TEXT("Help_0"));
    }
    Tap(864,EKeys::D);
    if(Frame==868)
    {
        Test(Screen==EScreen::Help && HelpTab==1,TEXT("help tab switches to objects"));
    }
    Tap(872,EKeys::Right);
    if(Frame==876)
    {
        Test(Screen==EScreen::Help && HelpTab==2,TEXT("help tab switches to tips"));
    }
    Tap(880,EKeys::Escape);
    if(Frame==930)
    {
        Test(Screen==EScreen::Title && TitleChoice==0,TEXT("esc exits help back to title"));
        UGameplayStatics::DeleteGameInSlot(RecordSlot,0);
        UE_LOG(LogTemp,Display,TEXT("MENU TEST END failures=%d"),Failures);
        FPlatformMisc::RequestExit(false);
    }
}
#endif
