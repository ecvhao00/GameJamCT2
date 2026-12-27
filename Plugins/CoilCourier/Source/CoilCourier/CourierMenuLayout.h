#pragma once
#include "CoreMinimal.h"

// All menu geometry, including pointer hit tests, uses the same centred 16:9 space.
namespace CourierMenu
{
    struct FMenuFrame
    {
        float Scale;
        FVector2D Origin;
        FMenuFrame(float Width,float Height)
            : Scale(FMath::Min(Width/1280.f,Height/720.f)),
              Origin((Width-1280*Scale)/2,(Height-720*Scale)/2) {}
    };
    struct FMenuRect
    {
        float X,Y,W,H;
        bool Contains(FVector2D P) const { return P.X>=X && P.X<X+W && P.Y>=Y && P.Y<Y+H; }
        bool operator==(const FMenuRect&) const = default;
    };

    // Animate the paint only. Hit tests always use the stationary menu rectangles.
    struct FMenuHover
    {
        FMenuRect Current{}, Previous{};
        double ChangedAt=0.;
        float From=0.f, Returning=0.f;

        float Amount(FMenuRect Button,double Now) const
        {
            const float Age=float(Now-ChangedAt);
            if(Button==Previous) return Returning*(1.f-FMath::SmoothStep(0.f,.105f,Age));
            if(Button!=Current) return 0.f;
            // One short spring, then settle completely while the pointer rests.
            const float T=FMath::Clamp(Age/.20f,0.f,1.f)-1.f;
            return 1.f+(1.f-From)*T*T*(3.2f*T+2.2f);
        }
        void Set(FMenuRect Next,double Now)
        {
            if(Next==Current) return;
            const float StartAmount=Next==Previous ? Amount(Next,Now) : 0.f;
            Returning=Amount(Current,Now);
            From=StartAmount;
            Previous=Current;
            Current=Next;
            ChangedAt=Now;
        }
    };
    inline constexpr FMenuRect Start {78,422,460,74};
    inline constexpr FMenuRect Choose{78,512,460,72};
    inline constexpr FMenuRect Help  {78,600,460,70};
    inline constexpr FMenuRect Back  {34,28,148,48};
    inline constexpr FMenuRect Go    {867,594,358,58};

    // Title / Select top utility buttons
    inline constexpr FMenuRect BonusButton{940,608,306,76};
    inline constexpr FMenuRect BonusReplay{980,26,266,52};
    inline constexpr FMenuRect SettingsButton{1188,21,60,60};
    inline constexpr FMenuRect QuitButton{1000,25,166,52};
    inline constexpr FMenuRect QuitCancel{407,378,216,62};
    inline constexpr FMenuRect QuitAccept{657,378,216,62};
    inline constexpr FMenuRect SettingsClose{509,509,262,62};
    inline constexpr FMenuRect VolumeRow(int32 Row)   { return {234,235.f+Row*122.f,812,98}; }
    inline constexpr FMenuRect VolumeMinus(int32 Row) { return {420,VolumeRow(Row).Y+20,58,58}; }
    inline constexpr FMenuRect VolumeBar(int32 Row)   { return {498,VolumeRow(Row).Y+28,316,42}; }
    inline constexpr FMenuRect VolumePlus(int32 Row)  { return {834,VolumeRow(Row).Y+20,58,58}; }

    inline constexpr FMenuRect HelpTabBtn(int32 Index)
    {
        return {446.f+Index*272.f,34.f,252.f,52.f};
    }
    // 5 World tabs above the 3x2 stage card grid
    inline constexpr FMenuRect WorldTab(int32 WorldIdx)
    {
        return {34.f+WorldIdx*159.f,92.f,150.f,48.f};
    }
    // 3 cols x 2 rows = 6 cards per world
    inline constexpr FMenuRect Card(int32 LocalIndex)
    {
        return {34.f+(LocalIndex%3)*268.f,154.f+(LocalIndex/3)*264.f,252.f,246.f};
    }
}
