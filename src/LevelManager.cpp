#include "LevelManager.h"
#include <thread>

struct MissionInfo { const char *title, *place; int music; Ambience amb; MissionBuilder build; };
static const MissionInfo kInfo[LevelManager::kMissions] = {
    {"Dusk Shift", "Orsholt, Quarter Nine", 0, AMB_RAIN, BuildMission1},
    {"The Drowned Line", "Orsholt metro, sealed section", 1, AMB_TUNNEL, BuildMission2},
    {"The Casting Floor", "Concord bell foundry, Tarn", 2, AMB_FOUNDRY, BuildMission3},
    {"Ledger Wood", "The high forest above Tarn", 3, AMB_FOREST, BuildMission4},
    {"Fort Calder", "Provost garrison, the north pass", 4, AMB_SNOW, BuildMission5},
    {"Ward Zero", "Concord acoustic institute, level -4", 1, AMB_LAB, BuildMission6},
    {"Merrow", "What is left of the bridge", 3, AMB_RIVER, BuildMission7},
    {"The Great Bell", "Concord headquarters, Mount Sarn", 4, AMB_BELL, BuildMission8},
};
const char* LevelManager::Title(int m) { return kInfo[std::clamp(m, 1, kMissions) - 1].title; }
const char* LevelManager::Place(int m) { return kInfo[std::clamp(m, 1, kMissions) - 1].place; }

void LevelManager::Load(Level& level, int m, Renderer& r, AudioManager& audio) {
    m = std::clamp(m, 1, kMissions);
    const MissionInfo& info = kInfo[m - 1];
    audio.StopLevel();
    level.Unload();
    level.index = m; level.title = info.title; level.subtitle = info.place; level.music = info.music; level.ambience = info.amb;
    std::thread music([&] { audio.PrepareLevel(info.music, info.amb); });
    LevelBuilder b(level, 1000 + m);
    info.build(b);
    b.Finish({level.start});
    r.SetOcclusionAtlas(b.atlas);
    music.join();
    audio.StartLevel();
    TraceLog(LOG_INFO, "LEVEL %d: %d chunks, %d colliders, %d lights, %d nav cells, %d enemies", m, (int)level.chunks.size(), (int)level.world.boxes.size(), (int)level.lights.size(), level.nav.WalkableCount(), (int)level.spawns.size());
}

int LevelManager::Validate(const Level& L) {
    int bad = 0; std::vector<Vector3> path;
    auto check = [&](const char* what, int i, Vector3 p, float r) {
        Vector3 q; bool ok = L.nav.Nearest(p, q, r) && fabsf(q.y - p.y) < 2.2f && L.nav.FindPath(L.start, p, path, true) && DistXZ(path.back(), p) < r + 1;
        if (!ok) { bad++; printf("  UNREACHABLE %s %d at (%.1f, %.1f, %.1f)\n", what, i, p.x, p.y, p.z); }
    };
    for (int i = 0; i < (int)L.objectives.size(); i++) if (Len(L.objectives[i].target) > 0.01f) check("objective", i, L.objectives[i].target, 2.5f);
    for (int i = 0; i < (int)L.items.size(); i++) check("item", i, L.items[i].pos, 2.0f);
    for (int i = 0; i < (int)L.spawns.size(); i++) if (L.spawns[i].type != EnemyType::Sniper && L.spawns[i].type != EnemyType::BossLorne) check("enemy", i, L.spawns[i].pos, 1.2f);
    for (int i = 0; i < (int)L.spawns.size(); i++) for (auto& p : L.spawns[i].patrol) check("patrol of enemy", i, p, 1.5f);
    return bad;
}
