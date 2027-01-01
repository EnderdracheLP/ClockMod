#pragma once

// Include the modloader header, which allows us to tell the modloader which mod this is, and the version etc.
#ifdef BS_1_40_8
#include "paper2_scotland2/shared/logger.hpp"
#else
#include "paper2_scotland2/logger.hpp"
#endif

// Define these functions here so that we can easily read configuration and log information from other files
Paper::ConstLoggerContext<9UL> logger();
void ReleaseClockObjects();

// Defining values here, so I can use them wherever the fuck I want to.
struct Config_t {
    bool InMPLobby = false;    // Checks if in MPLobby
    bool InMP = false;        // Checks if in MP
    float ClockY = -1.7;
    float ClockZ = 3.85;
    bool IsInSong = false;    // Checks if in a Song
//    bool InSettings = false;
    bool InRotationMap = false; // Checks if in a 360/90 Map
    bool noTextAndHUD = false;
};
extern Config_t Config;
#define MOD_EXPORT extern "C" __attribute__((visibility("default")))

// extern bool InMPLobby;
