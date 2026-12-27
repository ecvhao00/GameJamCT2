#include "Courier.h"
#if !UE_BUILD_SHIPPING
#include "CourierTuning.h"
#include "BonusPuzzle.h"
#include "StageData.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"
#include "Sound/SoundBase.h"

// Run with -game -benchmark -fps=60 -CoilMenuCheck. Exercises title, departure,
// 5-world stage select, dual badges, audio settings, and save persistence.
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
    // Drive the same hit tests even with -nullrhi, without moving the OS cursor.
    using namespace CourierMenu;
    auto Point=[&](int At,FMenuRect B)
    {
        if(Frame==At) MenuTestPointer=FVector2D(B.X+B.W*.5f,B.Y+B.H*.5f);
    };
    Point(1,{});
    Point(16,Start);
    if(Frame==24)
    {
        Test(MenuHover.Current==Start && MenuHover.Amount(Start,GetWorld()->GetRealTimeSeconds())>1.f &&
            Screen==EScreen::Title && !bScreenChange,TEXT("already focused start springs on hover without activation"));
        Shot(TEXT("Hover_Start"));
    }
    Point(30,{});
    if(Frame==40)
    {
        using CourierTuning::StarsForScore;
        Test(MenuHover.Amount(Start,GetWorld()->GetRealTimeSeconds())==0.f,TEXT("pointer leave settles"));
        Test(Screen==EScreen::Title && !bStarted && !CanOpenBonus(),TEXT("title ready with bonus locked"));
        Test(!StarsForScore(0) && StarsForScore(700)==1 && StarsForScore(1099)==1 &&
            StarsForScore(1100)==2 && StarsForScore(1399)==2 && StarsForScore(1400)==3,TEXT("star thresholds"));
        Test(Sounds.FindRef(TEXT("ReboundHit")) && Sounds.FindRef(TEXT("PadBounce")),
            TEXT("pinball wall and launch pad sound assets loaded"));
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
    Point(499,Card(1));
    Tap(502,EKeys::LeftMouseButton);
    Tap(504,EKeys::D);
    Tap(508,EKeys::Two);
    if(Frame==515)
    {
        Test(Screen==EScreen::Select && SelectedStage==1 && SelectedWorld==0,TEXT("locked cards"));
        Shot(TEXT("Locked"));
    }
    Tap(519,EKeys::BackSpace);
    Point(522,{});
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
        Test(Records->BestScores[Stages::Count()-1]==0 && !CanOpenBonus(),TEXT("preview clear cannot unlock bonus"));
        ResetRun();
    }
    Chord(806);
    if(Frame==815)
    {
        Test(!bPreviewAll && SelectedStage==4 && LastOpenStage()==4,TEXT("restore campaign locks"));
        for(int N=4;N<=Stages::Count();N++)
        {
            if(N==Stages::Count())
                Test(CanEnter(N) && TotalStars()>=70 && !CanOpenBonus(),TEXT("70+ stars and access to 30 do not unlock bonus"));
            SelectStage(N);
            Flips=1;
            bStarted=true;
            StartedAt=GetWorld()->GetTimeSeconds()-3;
            Deadline=GetWorld()->GetTimeSeconds()+9;
            Finish(1000,TEXT(""));
            Test(Stage==N && LastOpenStage()==FMath::Min(Stages::Count(),N+1),TEXT("one course per clear"));
        }
        Test(CanOpenBonus() && TotalStars()>=80 && EarnedPieces()==CourierMenu::Bonus::Goal,TEXT("normal final clear unlocks completed illustration"));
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
        Shot(TEXT("Help_Tips"));
    }
    Tap(880,EKeys::Escape);
    if(Frame==930)
    {
        Test(Screen==EScreen::Title && TitleChoice==0,TEXT("esc exits help back to title"));
        // Re-use only the isolated test slot, now with a fresh first launch.
        UGameplayStatics::DeleteGameInSlot(RecordSlot,0);
        Records=NewObject<UCourierRecords>(this);
        EnsureRecordArrays();
        SelectStage(1);
        SelectedStage=1;
    }
    Chord(936);
    if(Frame==943)
    {
        Test(Screen==EScreen::Title && CanSelect() && bPreviewAll && !Records->bSawDeparture &&
            LastOpenStage()==Stages::Count(),TEXT("title preview bypasses first departure without consuming it"));
        StartScreenChange(EScreen::Playing);
    }
    Tap(990,EKeys::SpaceBar);
    if(Frame==994) Test(bStarted && bPreviewAll,TEXT("preview run started"));
    Tap(995,EKeys::LeftBracket);
    if(Frame==999) Test(Stage==30 && !bStarted,TEXT("previous during run wraps 01 to 30"));
    Tap(1000,EKeys::RightBracket);
    if(Frame==1004) Test(Stage==1,TEXT("next wraps 30 to 01"));

    const FKey Digits[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,
        EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine,EKeys::Zero};
    for(int I=0; I<Stages::Count(); ++I)
    {
        const int At=1010+I*7;
        if(I>=10 && (Frame==At-2 || Frame==At+3))
            Key(CastChecked<APlayerController>(GetController()),I>=20?EKeys::LeftControl:EKeys::LeftShift,
                Frame<At ? IE_Pressed : IE_Released);
        Tap(At,Digits[I%10]);
        if(Frame==At+4)
            Test(Stage==I+1 && !bStarted && !bSlow,TEXT("preview digit selects exact stage"));
    }
    Tap(1221,EKeys::SpaceBar);
    if(Frame==1226)
    {
        Test(Stage==30 && bStarted,TEXT("locked final stage runs in preview"));
        Records->BgmVolume=0.f;
        Records->SfxVolume=0.f;
        SaveRecords();
    }
    Chord(1230);
    if(Frame==1237)
    {
        Test(!bPreviewAll && !CanSelect() && Stage==1 && Screen==EScreen::Title &&
            LastOpenStage()==1 && !bStarted && !Records->bSawDeparture &&
            Records->SfxVolume==1.f && Records->BgmVolume==1.f && !Records->TotalPlaySeconds &&
            !UGameplayStatics::DoesSaveGameExist(RecordSlot,0),TEXT("exit during run restores pristine campaign"));
    }
    Tap(1240,EKeys::Enter);
    if(Frame==1246) Test(Screen==EScreen::Departure,TEXT("first departure is still available"));
    Chord(1250);
    if(Frame==1257) Test(bPreviewAll && Screen==EScreen::Playing && !Records->bSawDeparture,
        TEXT("preview can start during departure"));
    Chord(1262);
    if(Frame==1270) StartScreenChange(EScreen::Help);
    Chord(1320);
    if(Frame==1326) Test(Screen==EScreen::Help && bPreviewAll,TEXT("preview toggles on help"));
    Chord(1330);
    if(Frame==1337)
    {
        Test(!bPreviewAll && !CanSelect() && Screen==EScreen::Help,TEXT("help restores locks"));
        using namespace CourierMenu::Bonus;
        const auto& Layout=Pieces();
        bool bValid=Layout.Num()==CourierMenu::Bonus::Goal && Layout[0].Rect.Contains({Board.X,Board.Y}) &&
            Layout.Last().Rect.Contains({Board.X+Board.W*.5f,Board.Y+Board.H*.5f});
        double Area=0.;
        for(int I=0; I<Layout.Num(); ++I)
        {
            const auto A=Layout[I].Rect;
            Area+=A.W*A.H;
            for(int J=0; J<I; ++J)
            {
                const auto B=Layout[J].Rect;
                const float DX=FMath::Min(A.X+A.W,B.X+B.W)-FMath::Max(A.X,B.X);
                const float DY=FMath::Min(A.Y+A.H,B.Y+B.H)-FMath::Max(A.Y,B.Y);
                bValid&=DX<.01f || DY<.01f;
                if(J==I-1) bValid&=DX>=-.01f && DY>=-.01f && FMath::Max(DX,DY)>1.f;
            }
        }
        Test(bValid && FMath::Abs(Area-Board.W*Board.H)<1.,TEXT("70 contiguous puzzle pieces cover the postcard, face last"));
    }
    Tap(1340,EKeys::Escape);
    if(Frame==1383)
    {
        // 68 stars before the final delivery. Keep the same scores through the unlock.
        Records->bSawDeparture=true;
        for(int I=0; I<Stages::Count()-1; ++I)
        {
            Records->BestScores[I]=I<19 ? CourierTuning::ThreeStarScore : I==19 ? CourierTuning::TwoStarScore : 700;
            Records->BurstCleared[I]=true;
        }
        Test(CanEnter(30) && !CanOpenBonus() && TotalStars()==68,TEXT("final stage available but bonus still locked"));
    }
    Tap(1385,EKeys::Right);
    Tap(1390,EKeys::Enter);
    if(Frame==1410)
    {
        Test(Screen==EScreen::Title && TitleChoice==3 && !bScreenChange && !CanOpenBonus() &&
            BonusNoticeUntil>GetWorld()->GetRealTimeSeconds() && Sounds.FindRef(TEXT("UI_ButtonPop")),
            TEXT("locked bonus stays on title with timed notice and sound asset"));
        Shot(TEXT("Bonus_Locked"));
    }
    if(Frame==1485)
    {
        const int32 Final=Stages::Count()-1;
        Records->BestScores[Final]=700;
        Records->BurstCleared[Final]=true;
        SaveRecords();
        Records=CastChecked<UCourierRecords>(UGameplayStatics::LoadGameFromSlot(RecordSlot,0));
        Test(CanOpenBonus() && EarnedPieces()==69 && TotalBurstBadges()==30,
            TEXT("saved burst clear unlocks 69 pieces including earlier stars"));
        Shot(TEXT("Bonus_Title"));
    }
    Tap(1490,EKeys::Enter);
    if(Frame==1542)
        Test(Screen==EScreen::Bonus && BonusProgress()>0 && BonusProgress()<69,TEXT("automatic spiral assembly on entry"));
    if(Frame==1604) Shot(TEXT("Bonus_Half"));
    Tap(1610,EKeys::Enter);
    if(Frame==1615)
    {
        Test(BonusProgress()==69,TEXT("skip stops before the locked face"));
        Shot(TEXT("Bonus_69"));
    }
    Tap(1620,EKeys::Escape);
    if(Frame==1665)
    {
        Records->BestScores[23]=CourierTuning::TwoStarScore;
        SaveRecords();
        const auto* Saved=Cast<UCourierRecords>(UGameplayStatics::LoadGameFromSlot(RecordSlot,0));
        Test(Saved && Saved->BestScores==Records->BestScores && EarnedPieces()==70,TEXT("70th star persists in campaign scores"));
    }
    Tap(1670,EKeys::Enter);
    if(Frame==1730)
    {
        Test(Screen==EScreen::Bonus && BonusFrom==69 && BonusProgress()==70,TEXT("only the new final piece assembles"));
        Shot(TEXT("Bonus_70"));
    }
    Tap(1735,EKeys::SpaceBar);
    if(Frame==1742) Test(BonusProgress()<70 && EarnedPieces()==70,TEXT("replay keeps original record"));
    Chord(1750);
    Tap(1758,EKeys::Home);
    Tap(1763,EKeys::Right);
    if(Frame==1780)
    {
        Test(bPreviewAll && BonusProgress()==1 && TotalStars()==70,TEXT("preview one piece without changing score"));
        Shot(TEXT("Bonus_01"));
    }
    Tap(1785,EKeys::End);
    Tap(1801,EKeys::Left);
    if(Frame==1806) Test(BonusProgress()==69,TEXT("step backwards from completed preview"));
    Chord(1813);
    if(Frame==1820)
    {
        Test(!bPreviewAll && BonusProgress()==70 && TotalStars()==70,TEXT("restore actual puzzle after preview"));
        for(int I=0; I<Stages::Count(); ++I)
        {
            Records->BestScores[I]=CourierTuning::ThreeStarScore;
            if(!Records->BurstCleared[I]) Records->NormalCleared[I]=true;
        }
        Test(TotalStars()==90 && EarnedPieces()==70,TEXT("90 stars cap at 70 pieces"));
        Records->bSawDeparture=true;
        StartScreenChange(EScreen::Title);
    }
    Tap(1868,EKeys::O);
    Tap(1872,EKeys::Left);
    Tap(1876,EKeys::Down);
    Tap(1880,EKeys::Left);
    Tap(1884,EKeys::Left);
    Tap(1888,EKeys::Two);
    if(Frame==1893)
    {
        const auto* Saved=Cast<UCourierRecords>(UGameplayStatics::LoadGameFromSlot(RecordSlot,0));
        Test(Screen==EScreen::Title && bSettingsOpen && SettingsRow==1 && !bScreenChange,
            TEXT("title settings isolate stage shortcuts"));
        Test(Saved && FMath::IsNearlyEqual(Saved->BgmVolume,.9f),TEXT("music volume saved at 90 percent"));
        Test(Saved && FMath::IsNearlyEqual(Saved->SfxVolume,.8f),TEXT("effects volume saved at 80 percent"));
        Test(Saved && Saved->BestScores==Records->BestScores,TEXT("settings preserve scores"));
        Shot(TEXT("Settings"));
    }
    Tap(1896,EKeys::Escape);
    Tap(1901,EKeys::Two);
    if(Frame==1950)
    {
        Test(Screen==EScreen::Select && !bSettingsOpen && SelectedStage==2,TEXT("close title settings and pick stage"));
        Shot(TEXT("World1"));
    }
    Tap(1953,EKeys::O);
    Tap(1957,EKeys::Right);
    Tap(1961,EKeys::Right);
    Tap(1965,EKeys::E);
    if(Frame==1969)
        Test(bSettingsOpen && BgmVolScale()==1.f && FMath::IsNearlyEqual(SfxVolScale(),.8f)
            && SelectedStage==2 && SelectedWorld==0,TEXT("stage settings clamp music and isolate world input"));
    Tap(1971,EKeys::BackSpace);
    if(Frame==1975)
        Test(Screen==EScreen::Select && !bSettingsOpen && SelectedStage==2,TEXT("settings preserve selected card"));
    for(int W=1; W<Stages::WorldCount(); ++W)
    {
        const int At=1978+32*(W-1);
        const int Offset[]={0,5,5,5,2};
        Tap(At,EKeys::E);
        for(int I=0; I<Offset[W]; ++I) Tap(At+4*(I+1),EKeys::Right);
        if(Frame==At+26)
        {
            Test(SelectedWorld==W && SelectedStage==6*W+1+Offset[W],TEXT("navigate renamed stage cards"));
            Shot(*FString::Printf(TEXT("World%d"),W+1));
        }
    }
    Point(2110,Card(4));
    if(Frame==2124)
    {
        Test(MenuHover.Current==Card(4) && SelectedStage==27 && SelectedWorld==4 && !bScreenChange,
            TEXT("hover does not replace the selected delivery"));
        Shot(TEXT("Hover_Card"));
    }
    Tap(2126,EKeys::LeftMouseButton);
    Point(2131,WorldTab(1));
    if(Frame==2144)
    {
        Test(SelectedStage==29 && SelectedWorld==4 && MenuHover.Current==WorldTab(1),
            TEXT("card click selects, world tab hover preserves selection"));
        Shot(TEXT("Hover_Tab"));
    }
    Tap(2146,EKeys::LeftMouseButton);
    Point(2151,Go);
    if(Frame==2165)
    {
        Test(SelectedWorld==1 && SelectedStage==7 && MenuHover.Current==Go && !bScreenChange,
            TEXT("tab click switches, launch hover stays in menu"));
        Shot(TEXT("Hover_Go"));
    }
    Point(2166,Back);
    Tap(2168,EKeys::LeftMouseButton);
    Point(2172,{});
    Point(2218,Choose);
    if(Frame==2231)
    {
        Test(Screen==EScreen::Title && TitleChoice==1 && MenuHover.Current==Choose,TEXT("title stage select hover"));
        Shot(TEXT("Hover_Choose"));
    }
    Point(2233,QuitButton);
    if(Frame==2247)
    {
        Test(!bQuitOpen && MenuHover.Current==QuitButton && TitleChoice==4,TEXT("quit hover alone does not quit"));
        Shot(TEXT("Hover_Quit"));
    }
    Tap(2249,EKeys::LeftMouseButton);
    Tap(2253,EKeys::One);
    Tap(2257,EKeys::O);
    Point(2260,Start);
    Tap(2262,EKeys::LeftMouseButton);
    if(Frame==2266)
    {
        Test(bQuitOpen && !bQuitSelected && !bSettingsOpen && !bScreenChange && SelectedStage==7 &&
            MenuHover.Current==FMenuRect{},TEXT("quit defaults to cancel and blocks underlying buttons and shortcuts"));
        Shot(TEXT("Quit_Prompt"));
    }
    Tap(2268,EKeys::Enter);
    if(Frame==2272) Test(!bQuitOpen && Screen==EScreen::Title,TEXT("default confirm cancels quit"));
    Tap(2274,EKeys::Escape);
    Tap(2278,EKeys::Right);
    if(Frame==2282) Test(bQuitOpen && bQuitSelected,TEXT("keyboard selects quit"));
    Tap(2284,EKeys::Escape);
    if(Frame==2288) Test(!bQuitOpen && !bScreenChange,TEXT("escape cancels quit"));
    Point(2290,QuitButton);
    Tap(2292,EKeys::LeftMouseButton);
    Point(2296,QuitCancel);
    Tap(2298,EKeys::LeftMouseButton);
    if(Frame==2302) Test(!bQuitOpen && Screen==EScreen::Title,TEXT("mouse cancels quit"));
    Point(2304,QuitButton);
    Tap(2306,EKeys::LeftMouseButton);
    Point(2310,QuitAccept);
    if(Frame==2324)
    {
        Test(bQuitOpen && bQuitSelected && MenuHover.Current==QuitAccept,TEXT("explicit quit confirmation ready"));
        Shot(TEXT("Quit_Confirm"));
    }
    if(Frame==2330)
    {
        // Close the test game through the real button. A stalled quit must fail the run.
        UGameplayStatics::DeleteGameInSlot(RecordSlot,0);
        UE_LOG(LogTemp,Display,TEXT("MENU TEST END failures=%d"),Failures);
    }
    Tap(2330,EKeys::LeftMouseButton);
    if(Frame==2390)
    {
        Test(false,TEXT("game did not exit after quit click"));
        FPlatformMisc::RequestExit(false);
    }
}
#endif
