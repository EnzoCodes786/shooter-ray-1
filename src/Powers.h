// Powers.h - special powers, bought with the points earned in play.
#pragma once
enum PowerId { PW_DRONE, PW_SWARM, PW_SHIELD, PW_SLOW, PW_SCAN, PW_MEDIC, PW_COUNT }; // saved by index: only ever append
struct PowerInfo { const char* name; const char* text; int cost; float time; };
inline const PowerInfo kPowers[PW_COUNT] = {
    {"Combat Drone", "Flies beside you and shoots enemies for 30 seconds", 150, 30},
    {"Strike Swarm", "Small flying bombs hit up to five enemies in sight", 220, 0},
    {"Energy Shield", "Takes 80% of all damage for 12 seconds", 120, 12},
    {"Bell Time", "Enemies move at a third of their speed for 8 seconds", 140, 8},
    {"Recon Pulse", "Shows every enemy through walls for 20 seconds", 60, 20},
    {"Field Medic", "Restores all health and armour at once", 90, 0},
};
const int kMaxPower = 9; // of each kind
struct DifficultyInfo { const char* name; const char* text; float points; };
inline const DifficultyInfo kDifficulty[4] = {
    {"Easy", "Enemies miss more and hit softly. For the story.", 0.8f},
    {"Normal", "A fair fight that grows with every mission.", 1.0f},
    {"Hard", "Better weapons and sharper aim against you. 30% more points.", 1.3f},
    {"Nightmare", "Few mistakes allowed, no help after dying. 60% more points.", 1.6f},
};
