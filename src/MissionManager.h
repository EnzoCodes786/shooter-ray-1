// MissionManager.h - objectives, triggers, delayed events, dialogue and checkpoints.
#pragma once
#include "Level.h"
#include "Weapon.h"
#include <deque>
#include <set>

// Complete restorable state of a mission in progress.
struct Snapshot {
    bool valid = false;
    int mission = 1, objective = 0;
    Vector3 pos{}; float yaw = 0, hp = 100, armor = 0; int grenades = 2; bool torch = false;
    float time = 0; int kills = 0, shots = 0, hits = 0; // debrief figures
    int weapon = 0; Arsenal::Slot slot[W_COUNT];
    std::vector<int> dead, used, fired, barrels, names;
};
struct DialogueLine { Speaker who; std::string text; float time = 0, length = 1; };

const char* SpeakerName(Speaker s);
Color SpeakerColor(Speaker s);

class World;
class MissionManager {
public:
    void Begin(World& w, const Snapshot* from); // from = nullptr starts fresh
    void Update(World& w, float dt);
    void Say(Speaker s, const std::string& t);
    void OnUsed(World& w, int item);
    void OnEnemyDead(int spawn, int group) { if (spawn >= 0) dead.insert(spawn); (void)group; }
    bool IsDead(int spawn) const { return dead.count(spawn) > 0; }
    Snapshot Capture(const World& w) const;

    int objective = 0, progress = 0; float timer = 0;
    bool complete = false, failed = false, checkpointReached = false, objectiveChanged = false;
    int choice = -1;                         // 0 = silence, 1 = ring
    const DialogueLine* Line() const { return lines.empty() ? nullptr : &lines.front(); }
    const Objective* Current(const World& w) const;
    bool Marker(const World& w, Vector3& out) const;
    std::vector<int> names;                  // item indices of name tags found
    float bannerT = 0;
    void ClearLines() { lines.clear(); }
    bool Busy() const { return !lines.empty() || !queue.empty(); }
private:
    struct Pending { Event e; float t; };
    std::deque<Pending> queue; std::deque<DialogueLine> lines; std::set<int> dead; std::set<int> spawned; float collapse = -1, reachT = 0;
    void Fire(World& w, const std::vector<Event>& ev, bool restore);
    void Apply(World& w, const Event& e, bool restore);
    void Enter(World& w, int index);
};
