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

    // Spring Drop Hyper-Pop Palette (Dohna Dohna value/saturation, Spring Drop hues)
    const FLinearColor Scarlet     = SRGB(0xFF,0x24,0x38);
    const FLinearColor ScarletLite = SRGB(0xFF,0x4F,0x60);
    const FLinearColor Mint        = SRGB(0x00,0xF5,0xB8);
    const FLinearColor Gold        = SRGB(0xFF,0xD2,0x1A);
    const FLinearColor Ink         = SRGB(0x11,0x19,0x33);
    const FLinearColor InkDim      = SRGB(0x11,0x19,0x33,0x96);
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

    const Stages::FStage* Course=P->Stage ? &Stages::Layouts[P->Stage-1] : nullptr;

    // =========================================================================
    // FINISHED STATES: 시안 4 (Delivery Success!!), 시안 6 (Slide + Bounce Result), 시안 5 (Delivery Failed..)
    // =========================================================================
    if(P->Finished())
    {
        const double ElapsedSinceFinish=FMath::Max(0.,Now-P->FinishedAt);

        // --- DELIVERY FAILED (시안 5) ---
        if(P->Score.Base==0)
        {
            // Subtle dark cinematic contrast wash so failure lettering pops over bright sky
            DrawRect(SRGB(0x0A,0x0E,0x1E,0x4E),0.f,0.f,W,H);

            const float PopT=FMath::Clamp((float)(ElapsedSinceFinish/0.18),0.f,1.f);
            const float PopScale=PopT<0.65f
                ? FMath::Lerp(0.55f,1.08f,PopT/0.65f)
                : FMath::Lerp(1.08f,1.00f,(PopT-0.65f)/0.35f);

            const float CX=W*0.5f, CY=H*0.44f;
            {
                FScopedCanvasXform Xf(Canvas,MakeScaleRotateAround(CX,CY,PopScale,-6.5f));
                DrawPopText(TEXT("Delivery"), CX, CY-54.f*U, true, 96.f, Cream,   8.5f, Ink, 9.f, 11.f, 0.5f, 0.5f);
                DrawPopText(TEXT("Failed.."), CX, CY+44.f*U, true, 102.f, Scarlet, 9.0f, Ink, 9.f, 11.f, 0.5f, 0.5f);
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
            const float RX=CX, RY=H*0.68f;
            {
                FScopedCanvasXform Xf(Canvas,MakeRotateAround(RX,RY,-4.f));
                DrawPopBadge(RX,RY,BoxW,BoxH,Ink,Scarlet,5.f,7.f,8.f);
                const float LeftX=RX-TotalW*0.5f;
                DrawPopText(Tag, LeftX,          RY, false, 31.f, Gold,  2.5f, Ink, 0.f, 0.f, 0.f, 0.5f);
                DrawPopText(Why, LeftX+TagSz.X,  RY, false, 31.f, Cream, 2.5f, Ink, 0.f, 0.f, 0.f, 0.5f);
            }

            // Bottom retry hint badge ("R 키로 다시 도전!")
            const FString RetryStr=TEXT("R 키로 다시 도전!");
            const FVector2D RetrySz=MeasureText(RetryStr,MakeFont(true,25.f));
            const float BX=CX, BY=H-46.f*U;
            {
                FScopedCanvasXform Xf(Canvas,MakeRotateAround(BX,BY,-1.5f));
                DrawPopBadge(BX,BY,RetrySz.X+44.f*U,RetrySz.Y+16.f*U,Gold,Ink,4.f,5.f,6.f);
                DrawPopText(RetryStr, BX, BY, true, 25.f, Ink, 0.f, FLinearColor::Transparent, 0.f, 0.f, 0.5f, 0.5f);
            }
            return;
        }

        // --- DELIVERY SUCCESS! Phase 1: 시안 4 Splash (0.00s ~ 0.72s, stays behind slide until 1.28s) ---
        constexpr double SlideStart=0.72;
        constexpr double ImpactTime=1.00;   // Hits left edge!
        constexpr double BounceEnd =1.26;   // Rebounds once ("퉁!") and settles full-screen!

        if(ElapsedSinceFinish < BounceEnd)
        {
            const float PopT=FMath::Clamp((float)(ElapsedSinceFinish/0.16),0.f,1.f);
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

        // --- DELIVERY SUCCESS! Phase 2: 시안 6 Full-Screen Result (slides right->left, 1 left-edge bounce "퉁!") ---
        if(ElapsedSinceFinish >= SlideStart)
        {
            float SlideOffsetX=0.f;
            if(ElapsedSinceFinish < ImpactTime)
            {
                // Fast punchy snap from right edge (W) to left edge (0)
                const float T=FMath::Clamp((float)((ElapsedSinceFinish-SlideStart)/(ImpactTime-SlideStart)),0.f,1.f);
                SlideOffsetX=W*(1.f-FMath::Pow(T,2.2f));
            }
            else if(ElapsedSinceFinish < BounceEnd)
            {
                // Hits left edge -> rebounds right once ("퉁!") -> snaps back to fill 100% screen!
                const float B=FMath::Clamp((float)((ElapsedSinceFinish-ImpactTime)/(BounceEnd-ImpactTime)),0.f,1.f);
                SlideOffsetX=W*0.068f*FMath::Sin(UE_PI*B);
            }

            FScopedCanvasXform SlideXf(Canvas,FTranslationMatrix(FVector(SlideOffsetX,0.,0.)));

            // 1. Unified seamless large-dot halftone background (NO center divider!)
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

            // 2. HUGE full-bleed character illustration (NO circular frame, NO vertical divider!)
            if(VictoryIllustTex)
            {
                const float IllSize=740.f*U;
                const float IllX=W-IllSize-22.f*U;
                const float IllY=-16.f*U;
                Canvas->K2_DrawTexture(VictoryIllustTex,
                    FVector2D(IllX,IllY),FVector2D(IllSize,IllSize),
                    FVector2D::ZeroVector,FVector2D::UnitVector,
                    FLinearColor::White,BLEND_Translucent,-3.f,FVector2D(0.5f,0.5f));
            }

            // 3. LEFT SCORE HEADER ("점수" + "STAGE 01 클리어!")
            const float LeftX=54.f*U;
            {
                FScopedCanvasXform Xf(Canvas,MakeRotateAround(LeftX+140.f*U,88.f*U,-4.f));
                const FVector2D TitleSz=DrawPopText(TEXT("점수"),LeftX,40.f*U,true,90.f,Gold,7.5f,Scarlet,7.f,8.f,0.f,0.f);
                const FString ClearTag=Course
                    ? FString::Printf(TEXT("STAGE %02d 클리어!"),P->Stage)
                    : FString(TEXT("연습 코스 클리어!"));
                DrawPopText(ClearTag,LeftX+TitleSz.X+18.f*U,64.f*U,false,24.f,Mint,3.8f,Ink,3.f,4.f,0.f,0.f);
            }

            // 4. BORDERLESS TILTED SCORE BREAKDOWN ROWS (sum matches FCourierScore::Total() 100%!)
            const FCourierScore& S=P->Score;
            struct FRowData { FString Label; FString Value; FLinearColor NameCol; FLinearColor ValCol; };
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

            const float RowRightX=LeftX+575.f*U;
            const float RowSpacing=(Rows.Num()>=4 ? 72.f : 86.f)*U;
            const float RowStartY=(Rows.Num()>=4 ? 228.f : 254.f)*U;
            {
                FScopedCanvasXform Xf(Canvas,MakeRotateAround(LeftX+280.f*U,RowStartY+RowSpacing,-5.5f));
                for(int32 I=0; I<Rows.Num(); ++I)
                {
                    const float RY=RowStartY+RowSpacing*I;
                    DrawPopText(Rows[I].Label, LeftX+6.f*U, RY, false, 36.f, Rows[I].NameCol, 4.8f, Ink, 4.f, 5.f, 0.f, 0.5f);
                    DrawPopText(Rows[I].Value, RowRightX,   RY, true,  46.f, Rows[I].ValCol,  5.5f, Ink, 5.f, 6.f, 1.f, 0.5f);
                }
            }

            // 5. BOTTOM-LEFT TOTAL SCORE ("총점 : 1,250" + Scarlet comic swoosh underline)
            const float TotalY=H-92.f*U;
            {
                FScopedCanvasXform Xf(Canvas,MakeRotateAround(LeftX+250.f*U,TotalY,-2.f));
                const FVector2D LblSz=DrawPopText(TEXT("총점 :"),LeftX,TotalY,true,54.f,Cream,6.2f,Ink,5.f,6.f,0.f,0.5f);
                DrawPopText(FormatComma(S.Total()),LeftX+LblSz.X+18.f*U,TotalY-4.f*U,true,84.f,Gold,7.2f,Scarlet,5.f,6.f,0.f,0.5f);
                // Scarlet comic swoosh underline with ink drop-shadow
                const float LineY=TotalY+48.f*U;
                DrawRect(Ink,     LeftX, LineY+5.f*U, 540.f*U, 8.f*U);
                DrawRect(Scarlet, LeftX, LineY,       540.f*U, 8.f*U);
            }

            // 6. TOP-RIGHT FLOATING CORNER ACTION ("스테이지 선택" / "1~0 · R 재도전")
            const float TRX=W-30.f*U, TRY=32.f*U;
            {
                FScopedCanvasXform Xf(Canvas,MakeRotateAround(TRX-80.f*U,TRY+50.f*U,5.f));
                DrawPopText(TEXT("스테이지"),       TRX, TRY,         true,  38.f, Gold,  5.5f, Ink, 5.f, 6.f, 1.f, 0.f);
                DrawPopText(TEXT("선택"),           TRX, TRY+40.f*U,  true,  38.f, Gold,  5.5f, Ink, 5.f, 6.f, 1.f, 0.f);
                DrawPopText(TEXT("1~0 · R 재도전"), TRX, TRY+88.f*U,  false, 18.f, Cream, 3.2f, Ink, 2.f, 3.f, 1.f, 0.f);
            }

            // 7. BOTTOM-RIGHT FLOATING CORNER ACTION ("다음 스테이지" / "ENTER ▶")
            const float BRX=W-30.f*U, BRY=H-36.f*U;
            {
                FScopedCanvasXform Xf(Canvas,MakeRotateAround(BRX-90.f*U,BRY-65.f*U,-4.f));
                const FString L1=(Course && P->Stage==10) ? TEXT("처음부터") : TEXT("다음");
                const FString L2=(Course && P->Stage==10) ? TEXT("다시 배달") : TEXT("스테이지");
                DrawPopText(L1, BRX, BRY-140.f*U, true, 46.f, Mint, 6.0f, Ink, 5.f, 6.f, 1.f, 0.f);
                DrawPopText(L2, BRX, BRY-94.f*U,  true, 46.f, Mint, 6.0f, Ink, 5.f, 6.f, 1.f, 0.f);

                const FString KeyStr=TEXT("ENTER ▶");
                const FVector2D KeySz=MeasureText(KeyStr,MakeFont(true,20.f));
                const float KW=KeySz.X+24.f*U, KH=KeySz.Y+10.f*U;
                const float KCX=BRX-KW*0.5f, KCY=BRY-22.f*U;
                DrawPopBadge(KCX,KCY,KW,KH,Gold,Ink,3.f,4.f,4.f);
                DrawPopText(KeyStr,KCX,KCY,true,20.f,Ink,0.f,FLinearColor::Transparent,0.f,0.f,0.5f,0.5f);
            }
        }
        return;
    }

    // =========================================================================
    // IN-GAME MINIMAL BORDERLESS HUD (시안 1, 시안 2, 시안 3 — Tab 지도도 동일 UI 통합!)
    // =========================================================================

    // 1. TOP-LEFT: Borderless tilted STAGE 01 + Subtitle (NO boxes or pill borders!)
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

    // 2. TOP-CENTER: Borderless giant 10.00 timer (+2.00 popup in 시안 2, 0.00 + Don't give up! in 시안 3)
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

        // 시안 2: Floating "+2.00" bonus popup when pocket-watch collected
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

        // 시안 3: "Don't give up!" shout directly under red 0.00 after detonation
        if(P->bBlown)
        {
            const float DY=TY+92.f*U;
            FScopedCanvasXform Xf(Canvas,MakeRotateAround(TX,DY,-4.f));
            DrawPopText(TEXT("Don't give up!"),TX,DY,true,48.f,Gold,6.0f,Scarlet,5.f,6.f,0.5f,0.f);
        }
    }

    // 3. TOP-RIGHT: Subtle borderless SHIFT Slow-Mo 6-pip bar (hidden during post-blast unless actively held)
    if(!P->bBlown || P->bSlow)
    {
        const double Left=P->SlowSecondsLeft;
        const bool bEmpty=Left<=0.0;
        const FLinearColor GaugeCol=bEmpty || Left<=1.0 ? Scarlet : P->bSlow ? Gold : Mint;
        const FString LabelA=TEXT("SHIFT 슬로우 ");
        const FString LabelB=bEmpty ? TEXT("소진")
            : P->bSlow ? FString::Printf(TEXT("×%.2f"),CourierTuning::SlowFactor)
                       : FString::Printf(TEXT("%.1fs"),FMath::CeilToDouble(Left*10.)/10.);

        const float RX=W-28.f*U, RY=22.f*U;
        FScopedCanvasXform Xf(Canvas,MakeRotateAround(RX-90.f*U,RY+22.f*U,2.f));

        const FSlateFontInfo Info=MakeFont(false,18.f);
        const FVector2D SzB=MeasureText(LabelB,Info);
        DrawPopText(LabelB, RX,         RY, false, 18.f, GaugeCol, 3.2f, Ink, 2.f, 3.f, 1.f, 0.f);
        DrawPopText(LabelA, RX-SzB.X,   RY, false, 18.f, Cream,    3.2f, Ink, 2.f, 3.f, 1.f, 0.f);

        constexpr int32 PipCount=6;
        const float PipW=26.f*U, PipH=12.f*U, Gap=6.f*U;
        const float TotalPipW=PipCount*PipW+(PipCount-1)*Gap;
        const float StartX=RX-TotalPipW;
        const float PipY=RY+28.f*U;
        const double Capacity=CourierTuning::SlowBudgetSeconds;
        for(int32 I=0; I<PipCount; ++I)
        {
            const float PX=StartX+I*(PipW+Gap);
            const double SegLow=(Capacity*I)/PipCount;
            const double SegHigh=(Capacity*(I+1))/PipCount;
            const float SegFill=FMath::Clamp((float)((Left-SegLow)/(SegHigh-SegLow)),0.f,1.f);
            // Ink border + drop shadow
            DrawRect(Ink, PX-2.f*U+2.f*U, PipY-2.f*U+3.f*U, PipW+4.f*U, PipH+4.f*U);
            DrawRect(Ink, PX-2.f*U,       PipY-2.f*U,       PipW+4.f*U, PipH+4.f*U);
            DrawRect(InkDim, PX, PipY, PipW, PipH);
            if(SegFill>0.01f) DrawRect(GaugeCol, PX, PipY, PipW*SegFill, PipH);
        }
    }

    // 4. OFF-SCREEN GOAL INDICATOR (Borderless pop text at left/right edge when porch is off-screen)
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

    // 5. BOTTOM-CENTER: Borderless TIP line (COMPLETELY REMOVED when bBlown == true -> 시안 3!)
    if(!P->bBlown)
    {
        FString TipMsg;
        if(Course && (P->Held&ViewMap))
        {
            TipMsg=FString(Course->Hint)+TEXT("  ·  Tab 떼기 돌아가기");
        }
        else if(!P->bStarted)
        {
            TipMsg=Course ? FString(Course->Hint) : FString(TEXT("WASD 기울기 · Space 충전 후 발사!"));
        }
        else if(P->Airborne())
        {
            TipMsg=TEXT("공중에서 W/S 길게 눌러 아크로바틱 공중제비!");
        }
        else if(!P->Touch)
        {
            TipMsg=P->bClockEnabled ? TEXT("폭발하면 몸통만 날아갑니다! 버텨보세요!")
                                    : TEXT("F6으로 시간을 켜서 폭발 배달에 도전하세요!");
        }
        else if(P->Touch!=ACourier::BothFeet)
        {
            TipMsg=TEXT("한 발 접지 · 발사 속력 70%");
        }
        else
        {
            TipMsg=TEXT("W/S 기울이기 · A/D 회전 · Space 충전 후 놓기");
        }

        const FString Tag=TEXT("TIP: ");
        const FSlateFontInfo TagInfo=MakeFont(true,28.f);
        const FSlateFontInfo MsgInfo=MakeFont(false,24.f);
        const FVector2D TagSz=MeasureText(Tag,TagInfo);
        const FVector2D MsgSz=MeasureText(TipMsg,MsgInfo);
        const float TotalW=TagSz.X+MsgSz.X;
        const float TX=W*0.5f, TY=H-36.f*U;
        FScopedCanvasXform Xf(Canvas,MakeRotateAround(TX,TY,-1.f));
        const float LeftX=TX-TotalW*0.5f;
        DrawPopText(Tag,    LeftX,          TY-1.f*U, true,  28.f, Gold,  4.2f, Ink, 3.f, 4.f, 0.f, 0.5f);
        DrawPopText(TipMsg, LeftX+TagSz.X,  TY,       false, 24.f, Cream, 3.8f, Ink, 3.f, 4.f, 0.f, 0.5f);
    }
}
