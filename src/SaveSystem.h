// SaveSystem.h - settings, campaign progress and mission snapshots as readable key=value files.
#pragma once
#include "MissionManager.h"
#include "Player.h"
#include "Powers.h"

struct Settings {
    int width = 1920, height = 1080; bool fullscreen = false, vsync = true, invertY = false, subtitles = true;
    int quality = 3, difficulty = 1, aimAssist = 1; bool dynamic = true; int fpsLimit = 0; // fpsLimit: 0 none. aimAssist: 0 off, 1 normal, 2 strong. dynamic: picture size follows the load
    float sensitivity = 1, fov = 80, master = 0.8f, music = 0.7f, sfx = 0.9f;
};
struct Profile {
    int unlocked = 0;                     // highest mission available, 0 = no campaign yet
    int completed = 0;                    // bit per mission
    int points = 0, namesSpent = 0, ending = 0;  // ending: bit 0 silence, bit 1 ring
    int credits = 0, powers[PW_COUNT]{1};  // earned points and the powers bought with them; one drone to start with
    int upgrades[UP_COUNT]{};
    Arsenal::Slot slot[W_COUNT];          // loadout carried into the next mission
    int weapon = 0;
    std::set<int> names;                  // mission * 1000 + item index
    Snapshot snap;
};
class SaveSystem {
public:
    static bool Load(Profile& p);         // falls back to the previous save when the file is damaged
    static bool Save(const Profile& p);
    static void Load(Settings& s);
    static bool Save(const Settings& s);
};
