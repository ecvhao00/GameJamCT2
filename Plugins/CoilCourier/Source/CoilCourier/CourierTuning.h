#pragma once

// Edit these values, save, and run Play.cmd with the editor closed.
// Speeds in cm/s, angular rates in degrees/s. Gravity lives in Config/DefaultEngine.ini.
namespace CourierTuning
{
    inline constexpr double MinLaunch = 290.;
    inline constexpr double FullLaunch = 670.;
    inline constexpr double SingleFootScale = .70;
    inline constexpr double ChargeSeconds = .60;
    inline constexpr double BurstSpeed = 780.;
    inline constexpr double PitchRate = 64.;
    inline constexpr double TurnRate = 100.;
    inline constexpr double AirAcceleration = 105.;
    inline constexpr double AirRotation = 96.;
    inline constexpr double FlipRate = 225.;
    inline constexpr double StartPush = 1.5; // One forward impulse in cm/s, once per run.
    inline constexpr float SlowFactor = .25f;
    inline constexpr double SlowBudgetSeconds = 6.; // Real seconds per run, independent of SlowFactor.

    inline constexpr double DegreesPerFlip = 300.;
    inline constexpr int32 TwoStarScore = 1100;
    inline constexpr int32 ThreeStarScore = 1400;
    inline constexpr int32 StarsForScore(int32 Points)
    {
        return Points>=ThreeStarScore ? 3 : Points>=TwoStarScore ? 2 : Points>0 ? 1 : 0;
    }
    inline constexpr int32 FlipPoints = 250;
    inline constexpr double FastArrival = 600.;
    inline constexpr int32 FastPoints = 200;
    inline constexpr int32 RemainingBonus(double Seconds)
    {
        return Seconds>=8. ? 300 : Seconds>=6. ? 200 : Seconds>=3. ? 100 : 0;
    }
    inline constexpr int32 DurationBonus(double Seconds)
    {
        return Seconds<=4. ? 200 : Seconds<=8. ? 100 : Seconds<=14. ? 50 : 0;
    }
    inline constexpr float SoleFriction = .32f;
    inline constexpr float SoleRestitution = .04f;
}
