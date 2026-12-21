#pragma once

// Edit these values, save, and run Play.cmd with the editor closed.
// Speeds in cm/s, angular rates in degrees/s. Gravity lives in Config/DefaultEngine.ini.
namespace CourierTuning
{
    inline constexpr double MinLaunch = 275.;
    inline constexpr double FullLaunch = 640.;
    inline constexpr double SingleFootScale = .70;
    inline constexpr double ChargeSeconds = .60;
    inline constexpr double BurstSpeed = 780.;
    inline constexpr double PitchRate = 58.;
    inline constexpr double TurnRate = 86.;
    inline constexpr double AirAcceleration = 105.;
    inline constexpr double AirRotation = 83.;
    inline constexpr float SoleFriction = .32f;
}
