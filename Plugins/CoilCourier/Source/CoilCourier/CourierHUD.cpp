#include "Courier.h"
#include "StageData.h"
#include "CourierTuning.h"
#include "CanvasItem.h"
#include "CanvasTypes.h"
#include "Components/BoxComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/FontFace.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontMeasure.h"
#include "Fonts/SlateFontInfo.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
struct FScopedCanvasXform
{
    FCanvas* Raw=nullptr;
    FScopedCanvasXform(UCanvas* InCanvas,const FMatrix& M)
    {
        if(InCanvas && InCanvas->Canvas)
        {
            Raw=InCanvas->Canvas;
            Raw->PushRelativeTransform(M);
        }
    }
    ~FScopedCanvasXform()
    {
        if(Raw) Raw->PopTransform();
    }
};

static FMatrix MakeRotateAround(float PivotX,float PivotY,float Deg)
{
    const float Rad=FMath::DegreesToRadians(Deg);
    const float C=FMath::Cos(Rad), S=FMath::Sin(Rad);
    FMatrix Rot=FMatrix::Identity;
    Rot.M[0][0]= C; Rot.M[0][1]= S;
    Rot.M[1][0]=-S; Rot.M[1][1]= C;
    return FTranslationMatrix(FVector(-PivotX,-PivotY,0.))
        * Rot
        * FTranslationMatrix(FVector(PivotX,PivotY,0.));
}

static FMatrix MakeScaleRotateAround(float PivotX,float PivotY,float ScaleVal,float Deg)
{
    const float Rad=FMath::DegreesToRadians(Deg);
    const float C=FMath::Cos(Rad)*ScaleVal, S=FMath::Sin(Rad)*ScaleVal;
    FMatrix SR=FMatrix::Identity;
    SR.M[0][0]= C; SR.M[0][1]= S;
    SR.M[1][0]=-S; SR.M[1][1]= C;
    return FTranslationMatrix(FVector(-PivotX,-PivotY,0.))
        * SR
        * FTranslationMatrix(FVector(PivotX,PivotY,0.));
}

static FString FormatComma(int32 Value)
{
    const bool Neg=Value<0;
    FString Digits=FString::FromInt(FMath::Abs(Value));
    FString Out;
    const int32 Len=Digits.Len();
    for(int32 I=0; I<Len; ++I)
    {
        if(I>0 && (Len-I)%3==0) Out.AppendChar(TEXT(','));
        Out.AppendChar(Digits[I]);
    }
    return Neg ? FString(TEXT("-"))+Out : Out;
}

static FLinearColor SRGB(uint8 R,uint8 G,uint8 B,uint8 A=255)
{
    return FLinearColor::FromSRGBColor(FColor(R,G,B,A));
}
} // namespace

void ACourierHUD::LoadExternalTips()
{
    ExternalTips.Reset();
    TipsFall.Reset();
    TipsTumble.Reset();
    TipsBurst.Reset();
    TipsRetry.Reset();
    const FString Candidates[]={
        FPaths::Combine(FPaths::ProjectDir(),TEXT("Docs/SpringDrop_Tips.txt")),
        FPaths::Combine(FPaths::ProjectDir(),TEXT("Config/SpringDrop_Tips.txt")),
        FPaths::Combine(FPaths::ProjectDir(),TEXT("SpringDrop_Tips.txt"))
    };
    auto IsInSet=[](int32 Id,std::initializer_list<int32> List)
    {
        for(int32 V : List) if(V==Id) return true;
        return false;
    };
    for(const FString& Path : Candidates)
    {
        TArray<FString> Lines;
        if(!FPaths::FileExists(Path) || !FFileHelper::LoadFileToStringArray(Lines,*Path)) continue;
        for(FString Line : Lines)
        {
            if(Line.Len()>0 && Line[0]==0xFEFF) Line.RemoveAt(0);
            Line.TrimStartAndEndInline();
            if(Line.StartsWith(TEXT("---"))) break;
            if(Line.IsEmpty() || Line.StartsWith(TEXT("#")) || Line.StartsWith(TEXT("//")) ||
               Line.StartsWith(TEXT("[")) || Line.StartsWith(TEXT("-")) || Line.Contains(TEXT("팁 30종")))
                continue;
            int32 TipNum=0;
            if(Line.Len()>=4 && FChar::IsDigit(Line[0]) && FChar::IsDigit(Line[1]) && Line[2]==TEXT('.'))
            {
                TipNum=FCString::Atoi(*Line.Left(2));
                Line=Line.Mid(3).TrimStartAndEnd();
            }
            if(Line.IsEmpty()) continue;
            ExternalTips.AddUnique(Line);
            if(IsInSet(TipNum,{3,9,20,22,23})) TipsFall.AddUnique(Line);
            if(IsInSet(TipNum,{7,8,13,24,25})) TipsTumble.AddUnique(Line);
            if(IsInSet(TipNum,{14,15,16,17,30})) TipsBurst.AddUnique(Line);
            if(IsInSet(TipNum,{1,26,27,28,29})) TipsRetry.AddUnique(Line);
        }
        if(ExternalTips.Num()>0) break;
    }
}

void ACourierHUD::UpdateRandomTip(const ACourier* P,double RealNow)
{
    if(!P) return;
    const bool bStageChanged=(LastTipPoolStage!=P->Stage);
    if(bStageChanged)
    {
        LastTipPoolStage=P->Stage;
        TipBag.Reset();
        LastTipIndex=INDEX_NONE;
    }

    // Context-aware situational tip trigger on fall / tumble / burst fail / 3+ rapid retries!
    if(P->TipTriggerSerial!=LastTipTriggerSerial)
    {
        LastTipTriggerSerial=P->TipTriggerSerial;
        const TArray<FString>* Bucket=nullptr;
        if(P->ConsecutiveRetries>=3 && !TipsRetry.IsEmpty()) Bucket=&TipsRetry;
        else if(P->LastFailKind==ACourier::EFailKind::Fall && !TipsFall.IsEmpty()) Bucket=&TipsFall;
        else if(P->LastFailKind==ACourier::EFailKind::Tumble && !TipsTumble.IsEmpty()) Bucket=&TipsTumble;
        else if(P->LastFailKind==ACourier::EFailKind::BurstFail && !TipsBurst.IsEmpty()) Bucket=&TipsBurst;
        if(Bucket)
        {
            const int32 Pick=FMath::RandRange(0,Bucket->Num()-1);
            CurrentTip=(*Bucket)[Pick];
            TipChangedRealAt=RealNow;
            LastResetSeenRealAt=P->LastResetRealAt;
            return;
        }
    }

    TArray<FString> Pool;
    for(const FString& Ext : ExternalTips) Pool.AddUnique(Ext);

    if(P->Stage>0 && P->Stage<=Stages::Count())
        Pool.AddUnique(FString(Stages::Get(P->Stage).Hint));

    static const TCHAR* BuiltinTips[]={
        TEXT("WASD 기울기 · Space 충전 후 발사!"),
        TEXT("공중에서 W/S 길게 눌러 아크로바틱 공중제비! (+250점)"),
        TEXT("폭발하면 몸통만 날아갑니다! 넘어져도 끝까지 버텨보세요!"),
        TEXT("한 발만 접지된 상태에서는 발사 속력이 70%로 줄고 회전력이 섞입니다."),
        TEXT("W/S 기울이기 · A/D 회전 · Space 충전 후 놓기"),
        TEXT("왼쪽 Shift를 누르는 동안 0.25배속! W/S로 착지 각도를 맞춰 보세요."),
        TEXT("Tab을 누르고 있으면 출발 전에도 전체 코스 지도를 살펴볼 수 있어요!"),
        TEXT("공중의 비눗방울 회중시계에 몸통이 닿으면 제한시간 +2초!"),
        TEXT("도착 시 속력이 6 m/s 이상이면 고속 돌파 보너스 +200점!")
    };
    for(const TCHAR* Tip : BuiltinTips) Pool.AddUnique(FString(Tip));
    if(Pool.IsEmpty()) return;

    const bool bNewRun=(P->LastResetRealAt>LastResetSeenRealAt+0.01);
    if(bNewRun) LastResetSeenRealAt=P->LastResetRealAt;

    constexpr double TipInterval=5.5;
    const double SinceChange=RealNow-TipChangedRealAt;
    const bool bShouldRotate=CurrentTip.IsEmpty() || bStageChanged || (SinceChange>=TipInterval) || (bNewRun && SinceChange>=2.0);
    if(!bShouldRotate) return;

    if(TipBag.IsEmpty())
    {
        TipBag.Reserve(Pool.Num());
        for(int32 I=0; I<Pool.Num(); ++I) TipBag.Add(I);
        for(int32 I=TipBag.Num()-1; I>0; --I)
        {
            const int32 J=FMath::RandRange(0,I);
            TipBag.Swap(I,J);
        }
        if(TipBag.Num()>1 && TipBag.Last()==LastTipIndex)
            TipBag.Swap(0,TipBag.Num()-1);
    }

    const int32 Pick=FMath::Clamp(TipBag.Pop(),0,Pool.Num()-1);
    LastTipIndex=Pick;
    CurrentTip=Pool[Pick];
    TipChangedRealAt=RealNow;
}

void ACourierHUD::EnsureAssets()
{
    if(bAssetsLoaded) return;
    bAssetsLoaded=true;

    UFontFace* BagelFace=LoadObject<UFontFace>(nullptr,TEXT("/CoilCourier/UI/Fonts/FF_BagelFatOne.FF_BagelFatOne"));
    UFontFace* BodyFace=LoadObject<UFontFace>(nullptr,TEXT("/CoilCourier/UI/Fonts/FF_DunggeunmisoB.FF_DunggeunmisoB"));

    auto BuildRuntimeFont=[&](UFontFace* Primary,UFontFace* Fallback) -> UFont*
    {
        if(!Primary && !Fallback) return nullptr;
        UFont* F=NewObject<UFont>(this);
        F->FontCacheType=EFontCacheType::Runtime;
        FCompositeFont& CF=F->GetMutableInternalCompositeFont();
        if(Primary)
        {
            FTypefaceEntry Entry(FName(TEXT("Regular")));
            Entry.Font=FFontData(Primary);
            CF.DefaultTypeface.Fonts.Add(MoveTemp(Entry));
        }
        if(Fallback)
        {
            FTypefaceEntry Entry(FName(TEXT("Regular")));
            Entry.Font=FFontData(Fallback);
            CF.FallbackTypeface.Typeface.Fonts.Add(MoveTemp(Entry));
        }
        return F;
    };

    DisplayFont=BuildRuntimeFont(BagelFace,BodyFace);
    BodyFont=BuildRuntimeFont(BodyFace,BagelFace);

    ResultBgTex=LoadObject<UTexture2D>(nullptr,TEXT("/CoilCourier/UI/Textures/T_UI_ResultBg.T_UI_ResultBg"));
    SuccessBurstTex=LoadObject<UTexture2D>(nullptr,TEXT("/CoilCourier/UI/Textures/T_UI_SuccessBurst.T_UI_SuccessBurst"));
    VictoryIllustTex=LoadObject<UTexture2D>(nullptr,TEXT("/CoilCourier/UI/Textures/T_UI_VictoryIllust.T_UI_VictoryIllust"));
    LoadExternalTips();
}

void ACourierHUD::DrawHUD()
{
    Super::DrawHUD();
#if !UE_BUILD_SHIPPING
    static const bool Overview=FParse::Param(FCommandLine::Get(),TEXT("CoilOverview"));
    if(Overview) return;
#endif
    ACourier* P=Cast<ACourier>(GetOwningPawn());
    if(!P || !P->Goal || !Canvas || P->bHideHUD) return;
    EnsureAssets();

    const float W=Canvas->SizeX, H=Canvas->SizeY;
    const float U=FMath::Min(W/1280.f,H/720.f);
    const double Now=GetWorld()->GetTimeSeconds();
    const double RealNow=GetWorld()->GetRealTimeSeconds();

    // Spring Drop Hyper-Pop Palette (Dohna Dohna value/saturation, Spring Drop hues)
    const FLinearColor Scarlet     = SRGB(0xFF,0x24,0x38);
    const FLinearColor ScarletLite = SRGB(0xFF,0x4F,0x60);
    const FLinearColor Mint        = SRGB(0x00,0xF5,0xB8);
    const FLinearColor Gold        = SRGB(0xFF,0xD2,0x1A);
    const FLinearColor Ink         = SRGB(0x11,0x19,0x33);
    const FLinearColor Cream       = SRGB(0xFF,0xFD,0xF5);

    auto MakeFont=[&](bool bDisplay,float PxSize) -> FSlateFontInfo
    {
        UFont* Obj=bDisplay ? (DisplayFont ? DisplayFont.Get() : GEngine->GetLargeFont())
                            : (BodyFont    ? BodyFont.Get()    : GEngine->GetLargeFont());
        const int32 Pt=FMath::Max(8,FMath::RoundToInt(PxSize*0.75f*U));
        return FSlateFontInfo(Obj,Pt,FName(TEXT("Regular")));
    };

    TSharedPtr<FSlateFontMeasure> MeasureSvc;
    if(FSlateApplication::IsInitialized() && FSlateApplication::Get().GetRenderer())
        MeasureSvc=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();

    auto MeasureText=[&](const FString& Str,const FSlateFontInfo& Info) -> FVector2D
    {
        if(MeasureSvc.IsValid()) return MeasureSvc->Measure(Str,Info);
        return FVector2D(Str.Len()*Info.Size*0.85,Info.Size*1.25);
    };

    // Crisp comic pop-art text: hard comic silhouette shadow + thick rounded ink stroke + vibrant fill
    // AlignX: 0=Left, 0.5=Center, 1=Right | AlignY: 0=Top, 0.5=Center, 1=Bottom
    auto DrawPopText=[&](const FString& Str,float X,float Y,bool bDisplay,float PxSize,
        const FLinearColor& FillCol,float StrokePx,const FLinearColor& ShadowCol,
        float ShdX,float ShdY,float AlignX=0.f,float AlignY=0.f) -> FVector2D
    {
        if(Str.IsEmpty()) return FVector2D::ZeroVector;
        const FSlateFontInfo Info=MakeFont(bDisplay,PxSize);
        const FVector2D Sz=MeasureText(Str,Info);
        const FVector2D Base(X-Sz.X*AlignX, Y-Sz.Y*AlignY);
        const FText Txt=FText::FromString(Str);

        auto Stamp=[&](const FVector2D& Pos,const FLinearColor& Col)
        {
            FCanvasTextItem Item(Pos,Txt,Info,Col);
            Canvas->DrawItem(Item);
        };

        const float R=StrokePx*U;
        const FVector2D Shd(ShdX*U,ShdY*U);

        // Pass 1: Bold comic silhouette drop-shadow
        if(ShadowCol.A>0.01f && (FMath::Abs(ShdX)>0.01f || FMath::Abs(ShdY)>0.01f))
        {
            if(R>=1.5f)
            {
                constexpr int32 NShd=8;
                for(int32 I=0; I<NShd; ++I)
                {
                    const float A=(2.f*UE_PI*I)/NShd;
                    Stamp(Base+Shd+FVector2D(FMath::Cos(A)*R,FMath::Sin(A)*R),ShadowCol);
                }
            }
            Stamp(Base+Shd,ShadowCol);
        }

        // Pass 2: Rounded comic midnight-ink outline (double ring when thick so zero gaps!)
        if(R>=0.5f)
        {
            const int32 NOut=R>=5.f ? 12 : 8;
            for(int32 I=0; I<NOut; ++I)
            {
                const float A=(2.f*UE_PI*I)/NOut;
                Stamp(Base+FVector2D(FMath::Cos(A)*R,FMath::Sin(A)*R),Ink);
            }
            if(R>=4.5f)
            {
                const float RInner=R*0.52f;
                for(int32 I=0; I<6; ++I)
                {
                    const float A=(2.f*UE_PI*I)/6.f+0.26f;
                    Stamp(Base+FVector2D(FMath::Cos(A)*RInner,FMath::Sin(A)*RInner),Ink);
                }
            }
        }

        // Pass 3: Crisp foreground fill
        Stamp(Base,FillCol);
        return Sz;
    };

    auto DrawPopBadge=[&](float CX,float CY,float BW,float BH,const FLinearColor& Fill,
        const FLinearColor& Border,float BorderPx,float ShdX,float ShdY)
    {
        const float B=BorderPx*U;
        if(FMath::Abs(ShdX)>0.01f || FMath::Abs(ShdY)>0.01f)
            DrawRect(Ink, CX-BW*0.5f-B+ShdX*U, CY-BH*0.5f-B+ShdY*U, BW+B*2.f, BH+B*2.f);
        if(B>0.f)
            DrawRect(Border, CX-BW*0.5f-B, CY-BH*0.5f-B, BW+B*2.f, BH+B*2.f);
        DrawRect(Fill, CX-BW*0.5f, CY-BH*0.5f, BW, BH);
    };

    const Stages::FStage* Course=(P->Stage>0 && P->Stage<=Stages::Count()) ? &Stages::Get(P->Stage) : nullptr;

    // =========================================================================
    // FINISHED STATES: Delivery Failed.. (1s -> auto-wipe) OR Delivery Success!! + Choreographed Result
    // =========================================================================
    if(P->Screen!=ACourier::EScreen::Playing)
    {
        DrawMenu(P);
    }
    else if(P->Finished())
    {
        const double Elapsed=FMath::Max(0.,RealNow-P->FinishedRealAt)+(P->Score.Base>0 ? P->ResultSkipOffset : 0.);
        if(!FMath::IsNearlyEqual(LastAudioFinishStamp,P->FinishedRealAt,1e-4))
        {
            LastAudioFinishStamp=P->FinishedRealAt;
            bSfxSlide=bSfxBounce=bSfxLoom=bSfxSlam=bSfxIllust=bSfxBtn1=bSfxBtn2=bSfxResultBgm=false;
            LastTypedChars=0;
            LastDoneRows=0;
        }

        // --- DELIVERY FAILED (시안 5 + 1.0s auto-wipe countdown) ---
        if(P->Score.Base==0)
        {
            DrawRect(SRGB(0x0A,0x0E,0x1E,0x52),0.f,0.f,W,H);

            const float PopT=FMath::Clamp((float)(Elapsed/0.18),0.f,1.f);
            const float PopScale=PopT<0.65f
                ? FMath::Lerp(0.55f,1.08f,PopT/0.65f)
                : FMath::Lerp(1.08f,1.00f,(PopT-0.65f)/0.35f);

            const float CX=W*0.5f, CY=H*0.43f;
            {
                FScopedCanvasXform Xf(Canvas,MakeScaleRotateAround(CX,CY,PopScale,-6.5f));
                DrawPopText(TEXT("Delivery"),  CX, CY-54.f*U, true, 96.f,  Cream,   8.5f, Ink, 9.f, 11.f, 0.5f, 0.5f);
                DrawPopText(TEXT("Failed...."),CX, CY+44.f*U, true, 100.f, Scarlet, 9.0f, Ink, 9.f, 11.f, 0.5f, 0.5f);
            }

            // Failure reason comic badge ("사유 : ...")
            const FString Tag=TEXT("사유 : ");
            const FString Why=P->Failure.IsEmpty() ? TEXT("배달 실패") : P->Failure;
            const FSlateFontInfo ReasonInfo=MakeFont(false,31.f);
            const FVector2D TagSz=MeasureText(Tag,ReasonInfo);
            const FVector2D WhySz=MeasureText(Why,ReasonInfo);
            const float TotalW=TagSz.X+WhySz.X;
            const float BoxW=TotalW+54.f*U;
            const float BoxH=FMath::Max(TagSz.Y,WhySz.Y)+22.f*U;
            const float RX=CX, RY=H*0.66f;
            {
                FScopedCanvasXform Xf(Canvas,MakeRotateAround(RX,RY,-4.f));
                DrawPopBadge(RX,RY,BoxW,BoxH,Ink,Scarlet,5.f,7.f,8.f);
                const float LeftX=RX-TotalW*0.5f;
                DrawPopText(Tag, LeftX,          RY, false, 31.f, Gold,  2.5f, Ink, 0.f, 0.f, 0.f, 0.5f);
                DrawPopText(Why, LeftX+TagSz.X,  RY, false, 31.f, Cream, 2.5f, Ink, 0.f, 0.f, 0.f, 0.5f);
            }

            // Bottom auto-retry badge + 1.0s progress bar
            const FString RetryStr=TEXT("잠시 후 다시 도전!  [R 즉시 재시작]");
            const FVector2D RetrySz=MeasureText(RetryStr,MakeFont(true,22.f));
            const float BX=CX, BY=H-52.f*U;
            const float BarW=RetrySz.X+48.f*U, BarH=RetrySz.Y+24.f*U;
            {
                FScopedCanvasXform Xf(Canvas,MakeRotateAround(BX,BY,-1.5f));
                DrawPopBadge(BX,BY,BarW,BarH,Ink,Gold,4.f,5.f,6.f);
                const float Prog=FMath::Clamp((float)(Elapsed/1.0),0.f,1.f);
                DrawRect(Gold, BX-BarW*0.5f, BY+BarH*0.5f-7.f*U, BarW*Prog, 7.f*U);
                DrawPopText(RetryStr, BX, BY-3.f*U, true, 22.f, Cream, 2.5f, Ink, 0.f, 0.f, 0.5f, 0.5f);
            }
        }
        else
        {
            // --- DELIVERY SUCCESS! Phase 0: Splash (0.00s ~ 0.72s, behind slide until 1.26s) ---
            constexpr double SlideStart=0.72;
            constexpr double ImpactTime=1.00;   // Tone bg hits left edge!
            constexpr double BounceEnd =1.26;   // Tone bg rebounds once ("퉁!") and settles!

            if(Elapsed < BounceEnd)
            {
                const float PopT=FMath::Clamp((float)(Elapsed/0.16),0.f,1.f);
                const float PopScale=PopT<0.60f
                    ? FMath::Lerp(0.45f,1.12f,PopT/0.60f)
                    : FMath::Lerp(1.12f,1.00f,(PopT-0.60f)/0.40f);

                const float CX=W*0.5f, CY=H*0.48f;
                if(SuccessBurstTex)
                {
                    const float BW=840.f*U*PopScale, BH=420.f*U*PopScale;
                    Canvas->K2_DrawTexture(SuccessBurstTex,
                        FVector2D(CX-BW*0.5f,CY-BH*0.5f),FVector2D(BW,BH),
                        FVector2D::ZeroVector,FVector2D::UnitVector,
                        FLinearColor::White,BLEND_Translucent,-3.f,FVector2D(0.5f,0.5f));
                }
                {
                    FScopedCanvasXform Xf(Canvas,MakeScaleRotateAround(CX,CY,PopScale,-7.f));
                    DrawPopText(TEXT("Delivery"),  CX, CY-52.f*U, true, 96.f,  Mint, 8.5f, Ink, 9.f, 11.f, 0.5f, 0.5f);
                    DrawPopText(TEXT("Success!!"), CX, CY+48.f*U, true, 108.f, Gold, 9.0f, Ink, 9.f, 11.f, 0.5f, 0.5f);
                }
            }

            // --- DELIVERY SUCCESS! Phase 1+: Tone Bg Slide -> Typing Rows -> Total Slam -> Illust Swoosh -> Actions ---
            if(Elapsed >= SlideStart)
            {
                float SlideOffsetX=0.f;
                if(Elapsed < ImpactTime)
                {
                    const float T=FMath::Clamp((float)((Elapsed-SlideStart)/(ImpactTime-SlideStart)),0.f,1.f);
                    SlideOffsetX=W*(1.f-FMath::Pow(T,2.2f));
                }
                else if(Elapsed < BounceEnd)
                {
                    const float B=FMath::Clamp((float)((Elapsed-ImpactTime)/(BounceEnd-ImpactTime)),0.f,1.f);
                    SlideOffsetX=W*0.068f*FMath::Sin(UE_PI*B);
                }

                // Pre-build breakdown rows so we know exact choreography timestamps
                const FCourierScore& S=P->Score;
                struct FRowData
                {
                    FString Label;
                    FString Value;
                    FLinearColor NameCol;
                    FLinearColor ValCol;
                    double RowStart=0., ValStart=0., ValEnd=0.;
                };
                TArray<FRowData> Rows;
                Rows.Add({
                    P->bBlown ? TEXT("대폭발 딜리버리") : TEXT("퍼펙트 딜리버리"),
                    FString::Printf(TEXT("+%s"),*FormatComma(S.Base)),
                    ScarletLite, Gold
                });
                const int32 TimePts=S.TimeLeft+S.Duration;
                Rows.Add({
                    P->bTimeEligible ? FString::Printf(TEXT("%.1f초 만에 도달"),S.Elapsed) : TEXT("시간 기록 (연습)"),
                    FString::Printf(TEXT("+%s"),*FormatComma(TimePts)),
                    Mint, Cream
                });
                Rows.Add({
                    FString::Printf(TEXT("아크로바틱 %d회"),P->Flips),
                    FString::Printf(TEXT("+%s"),*FormatComma(S.Stunts)),
                    Gold, Mint
                });
                if(S.Speed>0)
                {
                    Rows.Add({
                        FString::Printf(TEXT("고속 돌파 %.1fm/s"),S.ArrivalSpeed*0.01),
                        FString::Printf(TEXT("+%s"),*FormatComma(S.Speed)),
                        Cream, Gold
                    });
                }

                constexpr double HeaderStart=BounceEnd;      // 1.26s
                constexpr double HeaderDur  =0.14;
                constexpr double CharStep   =0.028;
                double Cursor=HeaderStart+HeaderDur;         // 1.40s
                for(FRowData& Row : Rows)
                {
                    Row.RowStart=Cursor;
                    const double LabelDur=FMath::Max(0.16,Row.Label.Len()*CharStep);
                    Row.ValStart=Row.RowStart+LabelDur+0.05;
                    const double ValDur=FMath::Max(0.10,Row.Value.Len()*CharStep);
                    Row.ValEnd=Row.ValStart+ValDur;
                    Cursor=Row.ValEnd+0.09;
                }
                const double TypingEnd   = Cursor;
                const double TotalStart  = TypingEnd+0.10;   // "총점 :" + underline whip in
                const double SlamStart   = TotalStart+0.08;  // Total number pops HUGE -> slams down!
                const double SlamHit     = SlamStart+0.36;   // Exact "딱!" impact moment
                const double IllustStart = SlamHit+0.22;     // Victory illust right->left swoosh ("슉~")
                const double ActionsStart= IllustStart+0.30; // Retry & Next Stage panels pop in

                // 1:1 Result Screen Choreography Audio Triggers!
                if(P->ResultSkipOffset>0.)
                {
                    if(!bSfxSlam) { bSfxSlam=true; P->Sound(TEXT("UI_TotalSlam"),0.82f,1.f); }
                    if(!bSfxResultBgm) { bSfxResultBgm=true; P->PlayBgm(TEXT("BGM_Result"),0.25f); }
                    bSfxSlide=bSfxBounce=bSfxLoom=bSfxIllust=bSfxBtn1=bSfxBtn2=true;
                    LastTypedChars=999; LastDoneRows=Rows.Num();
                }
                else
                {
                    if(!bSfxSlide && Elapsed>=SlideStart) { bSfxSlide=true; P->Sound(TEXT("UI_ToneSlide"),0.62f,1.f); }
                    if(!bSfxBounce && Elapsed>=ImpactTime) { bSfxBounce=true; P->Sound(TEXT("UI_ToneBounce"),0.68f,1.f); }
                    if(!bSfxResultBgm && Elapsed>=BounceEnd) { bSfxResultBgm=true; P->PlayBgm(TEXT("BGM_Result"),0.30f); }

                    int32 CurTyped=0, CurDoneRows=0;
                    for(const FRowData& Row : Rows)
                    {
                        if(Elapsed>=Row.RowStart)
                            CurTyped+=FMath::Clamp(FMath::FloorToInt((Elapsed-Row.RowStart)/CharStep)+1,0,Row.Label.Len());
                        if(Elapsed>=Row.ValStart)
                        {
                            const int32 V=FMath::Clamp(FMath::FloorToInt((Elapsed-Row.ValStart)/CharStep)+1,0,Row.Value.Len());
                            CurTyped+=V;
                            if(V>=Row.Value.Len()) ++CurDoneRows;
                        }
                    }
                    if(CurTyped>LastTypedChars)
                    {
                        LastTypedChars=CurTyped;
                        P->Sound(TEXT("UI_TypeTick"),0.36f,0.94f+float(CurTyped%5)*0.035f);
                    }
                    if(CurDoneRows>LastDoneRows)
                    {
                        LastDoneRows=CurDoneRows;
                        P->Sound(TEXT("UI_RowDone"),0.56f,0.96f+float(CurDoneRows-1)*0.08f);
                    }
                    if(!bSfxLoom && Elapsed>=SlamStart) { bSfxLoom=true; P->Sound(TEXT("UI_TotalLoom"),0.62f,1.f); }
                    if(!bSfxSlam && Elapsed>=SlamHit) { bSfxSlam=true; P->Sound(TEXT("UI_TotalSlam"),0.86f,1.f); }
                    if(!bSfxIllust && Elapsed>=IllustStart) { bSfxIllust=true; P->Sound(TEXT("UI_IllustSwoosh"),0.68f,1.f); }
                    if(!bSfxBtn1 && Elapsed>=ActionsStart) { bSfxBtn1=true; P->Sound(TEXT("UI_ButtonPop"),0.60f,1.00f); }
                    if(!bSfxBtn2 && Elapsed>=ActionsStart+0.12) { bSfxBtn2=true; P->Sound(TEXT("UI_ButtonPop"),0.64f,1.15f); }
                }

                // Micro screen shake on Total Score "딱지치기" slam impact!
                float ShakeX=0.f, ShakeY=0.f;
                if(Elapsed >= SlamHit && Elapsed < SlamHit+0.22)
                {
                    const float ST=(float)((Elapsed-SlamHit)/0.22);
                    const float Decay=FMath::Square(1.f-ST);
                    ShakeX=FMath::Sin((float)(Elapsed-SlamHit)*95.f)*11.f*U*Decay;
                    ShakeY=FMath::Cos((float)(Elapsed-SlamHit)*120.f)*9.f*U*Decay;
                }

                FScopedCanvasXform SlideXf(Canvas,FTranslationMatrix(FVector(SlideOffsetX+ShakeX,ShakeY,0.)));

                // 1. Unified seamless large-dot halftone background (drawn with bleed so screen shake shows no seams)
                if(ResultBgTex)
                {
                    const float Bleed=16.f*U;
                    Canvas->K2_DrawTexture(ResultBgTex,
                        FVector2D(-Bleed,-Bleed),FVector2D(W+Bleed*2.f,H+Bleed*2.f),
                        FVector2D::ZeroVector,FVector2D::UnitVector,
                        FLinearColor::White,BLEND_Translucent,0.f,FVector2D(0.5f,0.5f));
                }
                else
                {
                    DrawRect(SRGB(0x13,0x1E,0x3E),-16.f*U,-16.f*U,W+32.f*U,H+32.f*U);
                }

                // Only start drawing result contents AFTER the tone background slide & bounce completes!
                if(Elapsed >= BounceEnd)
                {
                    // 2. PHASE 4: Victory Illustration right->left swoosh ("슉~") — full-bleed 16:9 cut-in with ZERO cropped edges!
                    if(VictoryIllustTex && Elapsed >= IllustStart)
                    {
                        const float TexW=FMath::Max(1.f,(float)VictoryIllustTex->GetSizeX());
                        const float TexH=FMath::Max(1.f,(float)VictoryIllustTex->GetSizeY());
                        const float Aspect=TexW/TexH;
                        const bool bWide=(Aspect>1.25f);
                        const float IllH=bWide ? (H+12.f*U) : (740.f*U);
                        const float IllW=bWide ? FMath::Max(W+16.f*U,IllH*Aspect) : (IllH*Aspect);
                        const float TargetX=bWide ? (W-IllW+4.f*U) : (W-IllW-22.f*U);
                        const float TargetY=bWide ? (-6.f*U) : (-16.f*U);
                        const float RestRot=bWide ? 0.f : -3.f;
                        const float IP=FMath::Clamp((float)((Elapsed-IllustStart)/0.36),0.f,1.f);
                        float CurX=TargetX;
                        float CurRot=RestRot;
                        if(IP<0.68f)
                        {
                            const float T=IP/0.68f;
                            const float Ease=1.f-FMath::Pow(1.f-T,4.f);
                            CurX=FMath::Lerp(W+40.f*U,TargetX-22.f*U,Ease);
                            CurRot=FMath::Lerp(RestRot+5.f,RestRot-1.5f,Ease);
                        }
                        else
                        {
                            const float T=(IP-0.68f)/0.32f;
                            const float Ease=1.f-FMath::Square(1.f-T);
                            CurX=FMath::Lerp(TargetX-22.f*U,TargetX,Ease);
                            CurRot=FMath::Lerp(RestRot-1.5f,RestRot,Ease);
                        }

                        // Horizontal comic swoosh speed lines trailing behind the incoming illustration
                        if(IP<0.75f)
                        {
                            const float Fade=1.f-(IP/0.75f);
                            const float LineYs[5]={115.f,225.f,350.f,475.f,595.f};
                            const float LineLens[5]={340.f,470.f,520.f,420.f,310.f};
                            for(int32 L=0; L<5; ++L)
                            {
                                const float LW=LineLens[L]*U*Fade;
                                const float LX=FMath::Clamp(CurX+IllW*0.58f+(L%2?55.f:-25.f)*U,W*0.35f,W-LW);
                                const float LY=LineYs[L]*U;
                                const float LH=(L%2?7.f:11.f)*U*Fade;
                                FLinearColor SC=(L%2==0) ? Cream : Mint;
                                SC.A=0.82f*Fade;
                                DrawRect(SC,LX,LY,LW,LH);
                            }
                        }

                        Canvas->K2_DrawTexture(VictoryIllustTex,
                            FVector2D(CurX,TargetY),FVector2D(IllW,IllH),
                            FVector2D::ZeroVector,FVector2D::UnitVector,
                            FLinearColor::White,BLEND_Translucent,CurRot,FVector2D(0.5f,0.5f));
                    }

                    // 3. LEFT SCORE HEADER ("점수" + "STAGE 01 클리어!")
                    const float LeftX=54.f*U;
                    {
                        const float HT=FMath::Clamp((float)((Elapsed-HeaderStart)/HeaderDur),0.f,1.f);
                        const float HScale=HT<0.65f
                            ? FMath::Lerp(0.55f,1.08f,HT/0.65f)
                            : FMath::Lerp(1.08f,1.00f,(HT-0.65f)/0.35f);
                        FScopedCanvasXform Xf(Canvas,MakeScaleRotateAround(LeftX+140.f*U,88.f*U,HScale,-4.f));
                        const FVector2D TitleSz=DrawPopText(TEXT("점수"),LeftX,40.f*U,true,90.f,Gold,7.5f,Scarlet,7.f,8.f,0.f,0.f);
                        const FString ClearTag=Course
                            ? FString::Printf(TEXT("STAGE %02d 클리어!"),P->Stage)
                            : FString(TEXT("연습 코스 클리어!"));
                        DrawPopText(ClearTag,LeftX+TitleSz.X+18.f*U,64.f*U,false,24.f,Mint,3.8f,Ink,3.f,4.f,0.f,0.f);
                    }

                    // 4. PHASE 2: TYPEWRITER SCORE BREAKDOWN ROWS (top -> bottom, cleanly clear of foreground thumbs-up!)
                    const float RowRightX=LeftX+470.f*U;
                    const float RowSpacing=(Rows.Num()>=4 ? 70.f : 84.f)*U;
                    const float RowStartY=(Rows.Num()>=4 ? 220.f : 246.f)*U;
                    {
                        FScopedCanvasXform Xf(Canvas,MakeRotateAround(LeftX+230.f*U,RowStartY+RowSpacing,-5.5f));
                        const FSlateFontInfo ValFontInfo=MakeFont(true,42.f);
                        for(int32 I=0; I<Rows.Num(); ++I)
                        {
                            const FRowData& Row=Rows[I];
                            if(Elapsed < Row.RowStart) break;
                            const float RY=RowStartY+RowSpacing*I;

                            // Typewriter label (left -> right)
                            const int32 VisL=FMath::Clamp(FMath::FloorToInt((Elapsed-Row.RowStart)/CharStep)+1,0,Row.Label.Len());
                            const FString TypedLabel=Row.Label.Left(VisL);
                            const FVector2D TypedLSz=DrawPopText(TypedLabel, LeftX+4.f*U, RY, false, 33.f, Row.NameCol, 5.2f, Ink, 4.f, 5.f, 0.f, 0.5f);
                            if(VisL < Row.Label.Len())
                            {
                                // Crisp comic typewriter caret block while typing label
                                const float CX=LeftX+4.f*U+TypedLSz.X+5.f*U;
                                DrawRect(Ink,  CX-2.f*U, RY-18.f*U, 13.f*U, 36.f*U);
                                DrawRect(Gold, CX,       RY-16.f*U,  9.f*U, 32.f*U);
                            }

                            // Typewriter value (left -> right inside final right-aligned slot so zero jitter)
                            if(Elapsed >= Row.ValStart)
                            {
                                const int32 VisV=FMath::Clamp(FMath::FloorToInt((Elapsed-Row.ValStart)/CharStep)+1,0,Row.Value.Len());
                                const FString TypedVal=Row.Value.Left(VisV);
                                const FVector2D FullVSz=MeasureText(Row.Value,ValFontInfo);
                                const float ValLeftX=RowRightX-FullVSz.X;

                                float VScale=1.f;
                                if(VisV==Row.Value.Len() && Elapsed < Row.ValEnd+0.14)
                                {
                                    const float PT=(float)((Elapsed-Row.ValEnd)/0.14);
                                    VScale=FMath::Lerp(1.18f,1.00f,1.f-FMath::Square(1.f-PT));
                                }
                                FScopedCanvasXform PopXf(Canvas,MakeScaleRotateAround(ValLeftX+FullVSz.X*0.5f,RY,VScale,0.f));
                                const FVector2D TypedVSz=DrawPopText(TypedVal, ValLeftX, RY, true, 42.f, Row.ValCol, 5.8f, Ink, 5.f, 6.f, 0.f, 0.5f);
                                if(VisV < Row.Value.Len())
                                {
                                    const float CX=ValLeftX+TypedVSz.X+4.f*U;
                                    DrawRect(Ink,  CX-2.f*U, RY-20.f*U, 13.f*U, 40.f*U);
                                    DrawRect(Mint, CX,       RY-18.f*U,  9.f*U, 36.f*U);
                                }
                            }
                        }
                    }

                    // 5. PHASE 5: RETRY ("다시하기") & NEXT STAGE ("다음 스테이지") POP-ART ACTION PANELS
                    // Stacked neatly in the open bottom-right navy pocket so the full-bleed cap, face & thumbs-up are 100% unobstructed!
                    if(Elapsed >= ActionsStart)
                    {
                        // Panel A (Lower-Right Upper): 다시하기 [R]
                        const float RetryT=FMath::Clamp((float)((Elapsed-ActionsStart)/0.24),0.f,1.f);
                        const float RetrySlide=FMath::Lerp(210.f*U,0.f,1.f-FMath::Pow(1.f-RetryT,3.f));
                        const float RetryScale=RetryT<0.65f
                            ? FMath::Lerp(0.68f,1.08f,RetryT/0.65f)
                            : FMath::Lerp(1.08f,1.00f,(RetryT-0.65f)/0.35f);

                        const float RCX=W-132.f*U+RetrySlide, RCY=H-248.f*U;
                        const float RCW=210.f*U, RCH=96.f*U;
                        {
                            FScopedCanvasXform Xf(Canvas,MakeScaleRotateAround(RCX,RCY,RetryScale,3.5f));
                            DrawPopBadge(RCX,RCY,RCW,RCH,Ink,Gold,5.f,7.f,8.f);
                            DrawRect(Scarlet, RCX-RCW*0.5f, RCY-RCH*0.5f, RCW, 9.f*U);
                            DrawPopText(TEXT("다시하기"), RCX, RCY-14.f*U, true, 34.f, Gold, 4.8f, Ink, 3.f, 4.f, 0.5f, 0.5f);

                            const FString RKey=TEXT("R 키");
                            const FVector2D RKeySz=MeasureText(RKey,MakeFont(true,18.f));
                            const float PKW=RKeySz.X+26.f*U, PKH=RKeySz.Y+8.f*U;
                            DrawPopBadge(RCX,RCY+26.f*U,PKW,PKH,Scarlet,Cream,2.5f,3.f,3.f);
                            DrawPopText(RKey, RCX, RCY+26.f*U, true, 18.f, Cream, 2.f, Ink, 0.f, 0.f, 0.5f, 0.5f);
                        }

                        // Panel B (Bottom-Right Hero): 다음 스테이지 [ENTER ▶]
                        if(Elapsed >= ActionsStart+0.12)
                        {
                            const float NextT=FMath::Clamp((float)((Elapsed-(ActionsStart+0.12))/0.26),0.f,1.f);
                            const float NextSlide=FMath::Lerp(220.f*U,0.f,1.f-FMath::Pow(1.f-NextT,3.f));
                            const float NextScale=NextT<0.62f
                                ? FMath::Lerp(0.65f,1.10f,NextT/0.62f)
                                : FMath::Lerp(1.10f,1.00f,(NextT-0.62f)/0.38f);
                            const float IdlePulse=(NextT>=1.f)
                                ? (1.f+0.032f*FMath::Sin((float)(Elapsed-(ActionsStart+0.38))*5.2f))
                                : 1.f;

                            const float NCX=W-142.f*U+NextSlide, NCY=H-102.f*U;
                            const float NCW=232.f*U, NCH=126.f*U;
                            {
                                FScopedCanvasXform Xf(Canvas,MakeScaleRotateAround(NCX,NCY,NextScale,-3.5f));
                                DrawPopBadge(NCX,NCY,NCW,NCH,Ink,Mint,5.5f,8.f,9.f);
                                DrawRect(Gold, NCX-NCW*0.5f, NCY-NCH*0.5f, NCW, 9.f*U);

                                const FString L1=(Course && P->Stage==Stages::Count()) ? TEXT("처음부터") : (Course ? TEXT("다음") : TEXT("캠페인"));
                                const FString L2=(Course && P->Stage==Stages::Count()) ? TEXT("다시 배달") : (Course ? TEXT("스테이지") : TEXT("1번 시작"));
                                DrawPopText(L1, NCX, NCY-31.f*U, true, 31.f, Mint,  4.8f, Ink, 3.f, 4.f, 0.5f, 0.5f);
                                DrawPopText(L2, NCX, NCY+3.f*U,  true, 33.f, Cream, 4.8f, Ink, 3.f, 4.f, 0.5f, 0.5f);

                                const FString KeyStr=TEXT("ENTER ▶");
                                const FVector2D KeySz=MeasureText(KeyStr,MakeFont(true,20.f));
                                const float KW=KeySz.X+28.f*U, KH=KeySz.Y+10.f*U;
                                const float KCY=NCY+41.f*U;
                                FScopedCanvasXform PulseXf(Canvas,MakeScaleRotateAround(NCX,KCY,IdlePulse,0.f));
                                DrawPopBadge(NCX,KCY,KW,KH,Gold,Ink,3.f,4.f,4.f);
                                DrawPopText(KeyStr,NCX,KCY,true,20.f,Ink,0.f,FLinearColor::Transparent,0.f,0.f,0.5f,0.5f);
                            }

                            if(P->CanSelect())
                                DrawPopText(TEXT("ESC 코스 선택"), W-28.f*U, H-16.f*U, false, 16.f, Cream, 2.8f, Ink, 2.f, 2.f, 1.f, 1.f);
                        }

                        // Final stage grand clear lifetime summary badge
                        if(Course && P->Stage==Stages::Count() && P->Records)
                        {
                            const float GX=LeftX+265.f*U, GY=H-262.f*U;
                            FScopedCanvasXform GXf(Canvas,MakeRotateAround(GX,GY,-2.f));
                            DrawPopBadge(GX,GY,510.f*U,70.f*U,Ink,Gold,4.f,6.f,7.f);
                            DrawPopText(TEXT("GRAND CLEAR! 전 30코스 완주!"),GX,GY-16.f*U,true,22.f,Gold,2.5f,Ink,0.f,0.f,0.5f,0.5f);
                            const FString StatStr=FString::Printf(TEXT("배달 %d회 · 공중제비 %d회 · 폭발 %d회 · R %d회"),
                                P->Records->TotalDeliveries,P->Records->TotalFlips,P->Records->TotalBursts,P->Records->TotalRetries);
                            DrawPopText(StatStr,GX,GY+16.f*U,false,16.f,Mint,2.0f,Ink,0.f,0.f,0.5f,0.5f);
                        }
                    }

                    // 6. PHASE 3: BOTTOM-LEFT TOTAL SCORE ("총점 :" + HUGE ZOOM -> 딱지치기 SLAM!)
                    if(Course && Elapsed>=SlamHit)
                    {
                        DrawStars(LeftX+102.f*U,H-190.f*U,30.f*U,CourierTuning::StarsForScore(S.Total()),float(Elapsed-SlamHit));
                        float StampX=LeftX+218.f*U;
                        const float StampY=H-190.f*U;
                        if(P->bNewRecord)
                        {
                            FScopedCanvasXform RXf(Canvas,MakeRotateAround(StampX+76.f*U,StampY,-6.f));
                            DrawPopBadge(StampX+76.f*U,StampY,152.f*U,34.f*U,Scarlet,Gold,3.f,4.f,4.f);
                            DrawPopText(TEXT("NEW RECORD!"),StampX+76.f*U,StampY,true,18.f,Gold,2.f,Ink,0.f,0.f,0.5f,0.5f);
                            StampX+=166.f*U;
                        }
                        if(P->bNewBurstBadge)
                        {
                            FScopedCanvasXform BXf(Canvas,MakeRotateAround(StampX+78.f*U,StampY,-4.f));
                            DrawPopBadge(StampX+78.f*U,StampY,156.f*U,34.f*U,Gold,Ink,3.f,4.f,4.f);
                            DrawPopText(TEXT("폭발 배지 획득!"),StampX+78.f*U,StampY,true,17.f,Ink,0.f,FLinearColor::Transparent,0.f,0.f,0.5f,0.5f);
                        }
                        else if(P->bNewNormalBadge)
                        {
                            FScopedCanvasXform BXf(Canvas,MakeRotateAround(StampX+78.f*U,StampY,-4.f));
                            DrawPopBadge(StampX+78.f*U,StampY,156.f*U,34.f*U,Mint,Ink,3.f,4.f,4.f);
                            DrawPopText(TEXT("일반 배지 획득!"),StampX+78.f*U,StampY,true,17.f,Ink,0.f,FLinearColor::Transparent,0.f,0.f,0.5f,0.5f);
                        }
                    }
                    if(Elapsed >= TotalStart)
                    {
                        const float TotalY=H-92.f*U;
                        const float LblT=FMath::Clamp((float)((Elapsed-TotalStart)/0.12),0.f,1.f);
                        const float LblEase=1.f-FMath::Pow(1.f-LblT,3.f);

                        // Measure label & resting number center
                        const FString TotalStr=FormatComma(S.Total());
                        const FVector2D LblSz=MeasureText(TEXT("총점 :"),MakeFont(true,54.f));
                        const FVector2D NumSz=MeasureText(TotalStr,MakeFont(true,84.f));
                        const float RestNumCX=LeftX+LblSz.X+18.f*U+NumSz.X*0.5f;
                        const float RestNumCY=TotalY-4.f*U;

                        // Draw "총점 :" + Scarlet swoosh underline (flashes Gold on slam hit!)
                        {
                            const float SlideL=FMath::Lerp(-65.f*U,0.f,LblEase);
                            FScopedCanvasXform Xf(Canvas,MakeRotateAround(LeftX+250.f*U,TotalY,-2.f));
                            DrawPopText(TEXT("총점 :"),LeftX+SlideL,TotalY,true,54.f,Cream,6.2f,Ink,5.f,6.f,0.f,0.5f);

                            const float LineW=540.f*U*LblEase;
                            const bool bFlash=(Elapsed >= SlamHit && Elapsed < SlamHit+0.12);
                            const float KickY=bFlash ? 4.f*U : 0.f;
                            const float LineY=TotalY+48.f*U+KickY;
                            DrawRect(Ink,                 LeftX, LineY+5.f*U, LineW, 8.f*U);
                            DrawRect(bFlash?Gold:Scarlet, LeftX, LineY,       LineW, 8.f*U);
                        }

                        // Impact shockwave burst rays radiating from total score at SlamHit!
                        if(Elapsed >= SlamHit && Elapsed < SlamHit+0.30)
                        {
                            const float BT=(float)((Elapsed-SlamHit)/0.30);
                            const float OutEase=1.f-FMath::Pow(1.f-BT,3.f);
                            const float Fade=1.f-BT;
                            constexpr int32 NRays=10;
                            for(int32 R=0; R<NRays; ++R)
                            {
                                const float Deg=R*(360.f/NRays)+14.f;
                                const float Rad=FMath::DegreesToRadians(Deg);
                                const float Dist=FMath::Lerp(52.f*U,215.f*U,OutEase);
                                const float RX=RestNumCX+FMath::Cos(Rad)*Dist;
                                const float RY=RestNumCY+FMath::Sin(Rad)*Dist;
                                const float RW=FMath::Lerp(46.f*U,12.f*U,BT);
                                const float RH=FMath::Lerp(13.f*U,3.f*U,BT);
                                FLinearColor Col=(R%3==0) ? Gold : (R%3==1 ? Mint : Scarlet);
                                Col.A=Fade;
                                FLinearColor OutInk=Ink;
                                OutInk.A=Fade;
                                FScopedCanvasXform RayXf(Canvas,MakeRotateAround(RX,RY,Deg));
                                DrawRect(OutInk,RX-RW*0.5f-2.f*U,RY-RH*0.5f-2.f*U,RW+4.f*U,RH+4.f*U);
                                DrawRect(Col,   RX-RW*0.5f,      RY-RH*0.5f,      RW,     RH);
                            }
                        }

                        // Total Score Number: HUGE Loom -> Slam Down ("딱지치기") -> Elastic Rebound!
                        if(Elapsed >= SlamStart)
                        {
                            const double T=Elapsed-SlamStart;
                            const float BigCX=W*0.36f;
                            const float BigCY=H*0.50f;
                            float DrawCX=RestNumCX, DrawCY=RestNumCY;
                            float Scale=1.f, RotDeg=-2.f;
                            float ShdX=5.f, ShdY=6.f;
                            FLinearColor ShdCol=Scarlet;

                            if(T < 0.11)
                            {
                                // Rapid pop-swell to HUGE size (cocked back like a ddakji card!)
                                const float P1=FMath::Clamp((float)(T/0.11),0.f,1.f);
                                const float E=1.f-FMath::Pow(1.f-P1,3.f);
                                Scale=FMath::Lerp(0.45f,3.30f,E);
                                DrawCX=BigCX; DrawCY=BigCY;
                                RotDeg=FMath::Lerp(-14.f,10.f,E);
                                ShdX=26.f; ShdY=34.f; ShdCol=Ink;
                            }
                            else if(T < 0.24)
                            {
                                // Dramatic giant hang-time hover with anticipation tremble
                                const float P2=(float)((T-0.11)/0.13);
                                Scale=FMath::Lerp(3.30f,3.10f,P2);
                                DrawCX=BigCX+FMath::Sin((float)T*130.f)*2.5f*U;
                                DrawCY=BigCY+FMath::Cos((float)T*150.f)*2.0f*U;
                                RotDeg=10.f;
                                ShdX=26.f; ShdY=34.f; ShdCol=Ink;
                            }
                            else if(T < 0.36)
                            {
                                // THE SLAM! Cubic ease-in plummet straight onto resting position!
                                const float P3=FMath::Clamp((float)((T-0.24)/0.12),0.f,1.f);
                                const float E=P3*P3*P3;
                                Scale=FMath::Lerp(3.10f,0.84f,E);
                                DrawCX=FMath::Lerp(BigCX,RestNumCX,E);
                                DrawCY=FMath::Lerp(BigCY,RestNumCY,E);
                                RotDeg=FMath::Lerp(10.f,-5.5f,E);
                                ShdX=FMath::Lerp(26.f,5.f,E);
                                ShdY=FMath::Lerp(34.f,6.f,E);
                                ShdCol=P3>0.82f ? Scarlet : Ink;
                            }
                            else if(T < 0.62)
                            {
                                // Elastic "딱!" impact rebound & settle!
                                const float P4=FMath::Clamp((float)((T-0.36)/0.26),0.f,1.f);
                                if(P4 < 0.42f)
                                {
                                    const float Q=P4/0.42f;
                                    Scale=FMath::Lerp(0.84f,1.14f,1.f-FMath::Square(1.f-Q));
                                    RotDeg=FMath::Lerp(-5.5f,-0.8f,Q);
                                }
                                else if(P4 < 0.74f)
                                {
                                    const float Q=(P4-0.42f)/0.32f;
                                    Scale=FMath::Lerp(1.14f,0.97f,Q);
                                    RotDeg=FMath::Lerp(-0.8f,-2.5f,Q);
                                }
                                else
                                {
                                    const float Q=(P4-0.74f)/0.26f;
                                    Scale=FMath::Lerp(0.97f,1.00f,Q);
                                    RotDeg=FMath::Lerp(-2.5f,-2.0f,Q);
                                }
                            }

                            FScopedCanvasXform SlamXf(Canvas,MakeScaleRotateAround(DrawCX,DrawCY,Scale,RotDeg));
                            DrawPopText(TotalStr,DrawCX,DrawCY,true,84.f,Gold,7.2f,ShdCol,ShdX,ShdY,0.5f,0.5f);
                        }
                    }
                }
            }
        }
    }
    else
    {
        // =========================================================================
        // IN-GAME MINIMAL BORDERLESS HUD + SLOW-MO CYAN/INDIGO VIGNETTE + FLIP COUNTER ONLY
        // =========================================================================
        const float RealDt=FMath::Clamp(float(GetWorld()->GetTime().GetDeltaRealTimeSeconds()),0.001f,0.1f);
        const float TargetVig=P->bSlow ? 1.f : 0.f;
        SlowVignette=FMath::Lerp(SlowVignette,TargetVig,1.f-FMath::Exp(-14.f*RealDt));
        if(SlowVignette>0.01f)
        {
            // Layered soft cyan/indigo screen-edge vignette (zero 3s danger pulse)
            const float Bands[4]={14.f*U, 30.f*U, 54.f*U, 88.f*U};
            const float Alphas[4]={0.26f, 0.16f, 0.09f, 0.04f};
            for(int32 B=0; B<4; ++B)
            {
                const float T=Bands[B];
                FLinearColor VigCol=(B==0) ? SRGB(0x00,0xF5,0xD4) : SRGB(0x16,0x2B,0x78);
                VigCol.A=Alphas[B]*SlowVignette;
                DrawRect(VigCol, 0.f,   0.f,   W,   T);
                DrawRect(VigCol, 0.f,   H-T,   W,   T);
                DrawRect(VigCol, 0.f,   T,     T,   H-T*2.f);
                DrawRect(VigCol, W-T,   T,     T,   H-T*2.f);
            }
            // Crisp cyan corner brackets framing slow-mo focus
            FLinearColor CyanEdge=SRGB(0x28,0xF6,0xFF);
            CyanEdge.A=0.78f*SlowVignette;
            const float M=14.f*U, Len=34.f*U, Thk=4.f*U;
            DrawRect(CyanEdge, M, M, Len, Thk);         DrawRect(CyanEdge, M, M, Thk, Len);
            DrawRect(CyanEdge, W-M-Len, M, Len, Thk);   DrawRect(CyanEdge, W-M-Thk, M, Thk, Len);
            DrawRect(CyanEdge, M, H-M-Thk, Len, Thk);   DrawRect(CyanEdge, M, H-M-Len, Thk, Len);
            DrawRect(CyanEdge, W-M-Len, H-M-Thk, Len, Thk); DrawRect(CyanEdge, W-M-Thk, H-M-Len, Thk, Len);
        }

        // 1. TOP-LEFT: Borderless tilted STAGE 01 + Subtitle + Flip Counter (only when Flips > 0)
        {
            const float SX=28.f*U, SY=18.f*U;
            FScopedCanvasXform Xf(Canvas,MakeRotateAround(SX+110.f*U,SY+40.f*U,-3.5f));
            if(Course)
            {
                const FString Prefix=TEXT("STAGE ");
                const FString Num=FString::Printf(TEXT("%02d"),P->Stage);
                const FVector2D PreSz=DrawPopText(Prefix,SX,SY,true,46.f,Scarlet,5.5f,Ink,5.f,6.f,0.f,0.f);
                DrawPopText(Num,SX+PreSz.X,SY,true,46.f,Gold,5.5f,Ink,5.f,6.f,0.f,0.f);
                DrawPopText(Course->Title,SX+6.f*U,SY+50.f*U,false,23.f,Cream,3.8f,Ink,3.f,4.f,0.f,0.f);
            }
            else
            {
                const FVector2D PreSz=DrawPopText(TEXT("연습 "),SX,SY,true,44.f,Scarlet,5.5f,Ink,5.f,6.f,0.f,0.f);
                DrawPopText(TEXT("코스"),SX+PreSz.X,SY,true,44.f,Gold,5.5f,Ink,5.f,6.f,0.f,0.f);
                DrawPopText(P->bSide?TEXT("오른쪽 30°"):TEXT("정면 7 m"),SX+6.f*U,SY+50.f*U,false,23.f,Cream,3.8f,Ink,3.f,4.f,0.f,0.f);
            }
        }

        if(P->Flips!=LastShownFlips)
        {
            if(P->Flips>LastShownFlips) FlipHudPopReal=RealNow;
            LastShownFlips=P->Flips;
        }
        if(P->Flips>0 && !P->bBlown)
        {
            const float PopAge=FMath::Clamp(float((RealNow-FlipHudPopReal)/0.24),0.f,1.f);
            const float FScale=PopAge<0.45f
                ? FMath::Lerp(1.38f,0.96f,PopAge/0.45f)
                : FMath::Lerp(0.96f,1.00f,(PopAge-0.45f)/0.55f);
            const float FX=36.f*U, FY=106.f*U;
            FScopedCanvasXform FXf(Canvas,MakeScaleRotateAround(FX+90.f*U,FY+18.f*U,FScale,-4.5f));
            const FString FlipMain=FString::Printf(TEXT("FLIP x%d"),P->Flips);
            const FString FlipPts=FString::Printf(TEXT(" +%d"),P->Flips*CourierTuning::FlipPoints);
            const FVector2D MainSz=DrawPopText(FlipMain,FX,FY,true,34.f,Mint,4.8f,Ink,4.f,5.f,0.f,0.f);
            DrawPopText(FlipPts,FX+MainSz.X,FY+4.f*U,true,28.f,Gold,4.2f,Ink,3.f,4.f,0.f,0.f);
        }

        // 2. TOP-CENTER: Borderless giant 10.00 timer (+2.00 popup, 0.00 + Don't give up!)
        {
            const float TX=W*0.5f, TY=12.f*U;
            const bool bTimed=P->bClockEnabled;
            const double Rem=P->Remaining();
            const bool bDanger=P->bBlown || (bTimed && Rem<=3.0);

            {
                FScopedCanvasXform Xf(Canvas,MakeRotateAround(TX,TY+38.f*U,-2.f));
                if(bTimed)
                {
                    const FString ClockStr=P->bBlown ? TEXT("0.00") : FString::Printf(TEXT("%.2f"),Rem);
                    DrawPopText(ClockStr,TX,TY,true,74.f,bDanger?Scarlet:Cream,7.0f,bDanger?Gold:Scarlet,6.f,7.f,0.5f,0.f);
                }
                else
                {
                    DrawPopText(TEXT("무제한"),TX,TY+6.f*U,true,56.f,Mint,6.5f,Ink,5.f,6.f,0.5f,0.f);
                }
            }

            if(Now < P->BonusUntil && !P->bBlown)
            {
                const float Age=FMath::Clamp((float)((Now-P->BonusStart)/1.0),0.f,1.f);
                const float PopScale=Age<0.15f ? FMath::Lerp(0.6f,1.15f,Age/0.15f)
                                               : (Age<0.30f ? FMath::Lerp(1.15f,1.0f,(Age-0.15f)/0.15f) : 1.0f);
                const float FloatY=-18.f*Age*U;
                const float BX=TX+168.f*U, BY=TY+86.f*U+FloatY;
                FScopedCanvasXform Xf(Canvas,MakeScaleRotateAround(BX,BY,PopScale,-8.f));
                DrawPopText(TEXT("+2.00"),BX,BY,true,44.f,Mint,5.5f,Ink,4.f,5.f,0.5f,0.5f);
            }

            if(P->bBlown)
            {
                const float DY=TY+92.f*U;
                FScopedCanvasXform Xf(Canvas,MakeRotateAround(TX,DY,-4.f));
                DrawPopText(TEXT("Don't give up!"),TX,DY,true,48.f,Gold,6.0f,Scarlet,5.f,6.f,0.5f,0.f);
            }
        }

        // 3. TOP-RIGHT: Infinite SHIFT Slow-Mo key hint (no gauge)
        {
            const bool bActive=P->bSlow;
            const float RX=W-28.f*U, RY=22.f*U;
            const float Pulse=bActive ? (1.f+0.045f*FMath::Sin((float)RealNow*10.f)) : 1.f;
            FScopedCanvasXform Xf(Canvas,MakeScaleRotateAround(RX-95.f*U,RY+22.f*U,Pulse,2.f));

            const FString KeyStr=TEXT("SHIFT");
            const FString TitleStr=TEXT(" 슬로우 모션");
            const FVector2D KeySz=MeasureText(KeyStr,MakeFont(true,18.f));
            const FVector2D TitleSz=MeasureText(TitleStr,MakeFont(true,23.f));

            const float PillW=KeySz.X+22.f*U, PillH=KeySz.Y+8.f*U;
            const float TitleX=RX;
            const float PillCX=RX-TitleSz.X-PillW*0.5f-6.f*U;
            const float Row1CY=RY+14.f*U;

            DrawPopBadge(PillCX,Row1CY,PillW,PillH,bActive?Gold:Cream,Ink,2.5f,3.f,3.f);
            DrawPopText(KeyStr,PillCX,Row1CY,true,18.f,Ink,0.f,FLinearColor::Transparent,0.f,0.f,0.5f,0.5f);
            DrawPopText(TitleStr,TitleX,Row1CY,true,23.f,bActive?Gold:Cream,4.0f,Ink,3.f,4.f,1.f,0.5f);

            const FString SubStr=bActive ? TEXT("▶ 0.25배속 발동 중!") : TEXT("누르는 동안 시간 감속");
            DrawPopText(SubStr,RX,RY+44.f*U,false,16.f,bActive?Gold:Mint,3.2f,Ink,2.f,3.f,1.f,0.5f);
        }

        // 4. OFF-SCREEN GOAL INDICATOR
        const FVector Door=P->Goal->GetComponentLocation();
        FVector2D XY=FVector2D::ZeroVector;
        const bool bVisible=PlayerOwner && PlayerOwner->ProjectWorldLocationToScreen(Door,XY,true);
        if(!bVisible || XY.X<=0.f || XY.X>=W || XY.Y<=0.f || XY.Y>=H)
        {
            const FVector Dir=FRotator(0,P->CameraYaw-21,0).UnrotateVector(Door-P->GetActorLocation());
            const bool bRight=Dir.Y>=0.;
            const float EX=bRight ? (W-32.f*U) : (32.f*U);
            const float EY=H*0.5f;
            DrawPopText(bRight?TEXT("현관 ▶▶"):TEXT("◀◀ 현관"),EX,EY,true,30.f,Mint,4.5f,Ink,4.f,5.f,bRight?1.f:0.f,0.5f);
        }

        // 4. Random tips
        if(!P->bBlown)
        {
            UpdateRandomTip(P,RealNow);
            if(!CurrentTip.IsEmpty())
            {
                const float TipAge=FMath::Clamp((float)((RealNow-TipChangedRealAt)/0.18),0.f,1.f);
                const float TipScale=TipAge<0.6f
                    ? FMath::Lerp(0.84f,1.06f,TipAge/0.6f)
                    : FMath::Lerp(1.06f,1.00f,(TipAge-0.6f)/0.4f);

                const FString Tag=TEXT("TIP: ");
                const FSlateFontInfo TagInfo=MakeFont(true,28.f);
                const FSlateFontInfo MsgInfo=MakeFont(false,24.f);
                const FVector2D TagSz=MeasureText(Tag,TagInfo);
                const FVector2D MsgSz=MeasureText(CurrentTip,MsgInfo);
                const float TotalW=TagSz.X+MsgSz.X;
                const float TX=W*0.5f, TY=H-36.f*U;
                FScopedCanvasXform Xf(Canvas,MakeScaleRotateAround(TX,TY,TipScale,-1.f));
                const float LeftX=TX-TotalW*0.5f;
                DrawPopText(Tag,        LeftX,          TY-1.f*U, true,  28.f, Gold,  4.2f, Ink, 3.f, 4.f, 0.f, 0.5f);
                DrawPopText(CurrentTip, LeftX+TagSz.X,  TY,       false, 24.f, Cream, 3.8f, Ink, 3.f, 4.f, 0.f, 0.5f);
            }

            if(Course && (P->Held&ViewMap))
            {
                const FString MapExit=TEXT("Tab 떼면 돌아가기");
                DrawPopText(MapExit, W-28.f*U, H-32.f*U, false, 18.f, Mint, 3.2f, Ink, 2.f, 3.f, 1.f, 0.5f);
            }
        }
    }

    // =========================================================================
    // FULL-SCREEN HALFTONE TONE WIPE TRANSITION (R-key reset & Failure 1s auto-reset)
    // Drawn LAST so it sweeps smoothly OVER both in-game HUD and Delivery Failed / Result!
    // =========================================================================
    if(P->WipeState!=ACourier::EWipeState::None)
    {
        constexpr double CoverDur =0.24;
        constexpr double RevealDur=0.26;
        const double Age=FMath::Max(0.,RealNow-P->WipeStartReal);
        float WipeX=0.f;
        float BadgeScale=1.f;
        if(P->WipeState==ACourier::EWipeState::Covering)
        {
            const float T=FMath::Clamp((float)(Age/CoverDur),0.f,1.f);
            const float Ease=1.f-FMath::Pow(1.f-T,3.f);
            WipeX=W*(1.f-Ease);
            BadgeScale=FMath::Lerp(0.85f,1.08f,Ease);
        }
        else if(P->WipeState==ACourier::EWipeState::Hold)
        {
            WipeX=0.f;
            BadgeScale=1.02f;
        }
        else if(P->WipeState==ACourier::EWipeState::Revealing)
        {
            const float T=FMath::Clamp((float)(Age/RevealDur),0.f,1.f);
            const float Ease=FMath::Pow(T,2.4f);
            WipeX=-W*Ease;
            BadgeScale=FMath::Lerp(1.00f,0.92f,Ease);
        }

        FScopedCanvasXform WipeXf(Canvas,FTranslationMatrix(FVector(WipeX,0.,0.)));

        if(ResultBgTex)
        {
            Canvas->K2_DrawTexture(ResultBgTex,
                FVector2D(0.f,0.f),FVector2D(W,H),
                FVector2D::ZeroVector,FVector2D::UnitVector,
                FLinearColor::White,BLEND_Translucent,0.f,FVector2D(0.5f,0.5f));
        }
        else
        {
            DrawRect(SRGB(0x13,0x1E,0x3E),0.f,0.f,W,H);
        }

        // Bold pop-art comic leading & trailing edge stripes so the wipe reads razor-sharp in motion
        const float EdgeW=14.f*U, InkW=6.f*U;
        DrawRect(Ink,  -InkW,         0.f, InkW,  H);
        DrawRect(Mint,  0.f,          0.f, EdgeW, H);
        DrawRect(Ink,   EdgeW,        0.f, InkW,  H);
        DrawRect(Ink,   W-EdgeW-InkW, 0.f, InkW,  H);
        DrawRect(Gold,  W-EdgeW,      0.f, EdgeW, H);
        DrawRect(Ink,   W,            0.f, InkW,  H);

        // Centered punchy "RETRY!" pop-art stamp riding the halftone curtain
        const float CX=W*0.5f, CY=H*0.5f;
        FScopedCanvasXform StampXf(Canvas,MakeScaleRotateAround(CX,CY,BadgeScale,-6.f));
        const TCHAR* Label=TEXT("RETRY!!");
        if(P->bScreenChange)
            Label=P->WipeTarget==ACourier::EScreen::Playing ? TEXT("GO!!") :
                P->WipeTarget==ACourier::EScreen::Select ? TEXT("STAGE SELECT") :
                P->WipeTarget==ACourier::EScreen::Help ? TEXT("HELP!") :
                P->WipeTarget==ACourier::EScreen::Bonus ? TEXT("BONUS!") : TEXT("TITLE");
        DrawPopText(Label, CX, CY, true, 88.f, Gold, 8.5f, Scarlet, 8.f, 10.f, 0.5f, 0.5f);
    }
}
