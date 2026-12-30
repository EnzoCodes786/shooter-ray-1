// LevelManager.h - builds a mission's level and hands its GPU data to the renderer.
#pragma once
#include "AudioManager.h"
#include "LevelBuilder.h"

class LevelManager {
public:
    static const int kMissions = 8;
    // Builds mission 1..8 into level. Music and ambience are synthesised in parallel.
    static void Load(Level& level, int mission, Renderer& r, AudioManager& audio);
    static const char* Title(int mission);
    static const char* Place(int mission);
    // Reports anything the player could not reach. Used by the test mode; returns the number of problems.
    static int Validate(const Level& level);
};
