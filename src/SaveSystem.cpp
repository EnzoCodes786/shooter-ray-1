#include "SaveSystem.h"
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
namespace fs = std::filesystem;

namespace Paths {
static std::string Root() {
    static std::string r = [] { std::string d = GetApplicationDirectory(); return DirectoryExists((d + "assets").c_str()) || !DirectoryExists((d + "../assets").c_str()) ? d : d + "../"; }();
    return r;
}
std::string Asset(const std::string& rel) { return Root() + "assets/" + rel; }
static std::string saveDir;
void UseSaveFolder(const std::string& d) { saveDir = d; }
std::string Save(const std::string& rel) {
    std::string d = saveDir.empty() ? Root() + "saves" : saveDir; std::error_code ec; fs::create_directories(d, ec);
    return d + "/" + rel;
}
}

namespace {
const int kVersion = 1;
using KV = std::map<std::string, std::string>;
uint32_t Check(const std::string& s) { uint32_t h = 2166136261u; for (unsigned char c : s) h = (h ^ c) * 16777619u; return h; }

bool ReadFile(const std::string& path, KV& kv) {
    std::ifstream f(path, std::ios::binary); if (!f) return false;
    std::string line, body; uint32_t want = 0; bool have = false;
    while (std::getline(f, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        auto e = line.find('='); if (e == std::string::npos) continue;
        std::string k = line.substr(0, e), v = line.substr(e + 1);
        if (k == "checksum") { want = (uint32_t)strtoul(v.c_str(), nullptr, 10); have = true; continue; }
        body += line + "\n"; kv[k] = v;
    }
    return have && want == Check(body);
}
// Written to a temporary file first, so a crash can never leave half a save behind.
bool WriteFile(const std::string& path, const std::string& head, const std::string& body) {
    std::string tmp = path + ".tmp";
    { std::ofstream f(tmp, std::ios::binary); if (!f) return false; f << head << body << "checksum=" << Check(body) << "\n"; f.flush(); if (!f) return false; }
    std::error_code ec; if (fs::exists(path, ec)) { KV old; if (ReadFile(path, old)) fs::copy_file(path, path + ".bak", fs::copy_options::overwrite_existing, ec); }
    fs::rename(tmp, path, ec);
    if (ec) TraceLog(LOG_WARNING, "SAVE: cannot write %s", path.c_str());
    return !ec;
}
struct Reader {
    KV& kv;
    float F(const char* k, float d) { auto i = kv.find(k); if (i == kv.end()) return d; float v = strtof(i->second.c_str(), nullptr); return std::isfinite(v) ? v : d; }
    int I(const char* k, int d, int lo, int hi) { auto i = kv.find(k); return i == kv.end() ? d : std::clamp(atoi(i->second.c_str()), lo, hi); }
    std::vector<int> L(const std::string& k) { std::vector<int> r; auto i = kv.find(k); if (i == kv.end()) return r; std::stringstream s(i->second); int v; while (s >> v) r.push_back(v); return r; }
};
template <class C> std::string Join(const C& c) { std::string s; for (int v : c) s += (s.empty() ? "" : " ") + std::to_string(v); return s; }
std::string Slots(const Arsenal::Slot* s) { std::vector<int> v; for (int i = 0; i < W_COUNT; i++) { v.push_back(s[i].owned); v.push_back(s[i].mag); v.push_back(s[i].reserve); } return Join(v); }
void Slots(const std::vector<int>& v, Arsenal::Slot* s) { for (int i = 0; i < W_COUNT && i * 3 + 2 < (int)v.size(); i++) s[i] = {v[i * 3] != 0, std::clamp(v[i * 3 + 1], 0, Def(i).mag), std::clamp(v[i * 3 + 2], 0, 999)}; }
bool NonNegative(const std::vector<int>& v) { for (int i : v) if (i < 0) return false; return true; }
}

bool SaveSystem::Save(const Profile& p) {
    std::ostringstream o;
    o << "version=" << kVersion << "\nunlocked=" << p.unlocked << "\ncompleted=" << p.completed << "\npoints=" << p.points << "\nnames_spent=" << p.namesSpent << "\nending=" << p.ending
      << "\ncredits=" << p.credits << "\npowers=" << Join(std::vector<int>(p.powers, p.powers + PW_COUNT)) << "\nupgrades=" << Join(std::vector<int>(p.upgrades, p.upgrades + UP_COUNT)) << "\nloadout=" << Slots(p.slot) << "\nweapon=" << p.weapon << "\nnames=" << Join(p.names) << "\n";
    const Snapshot& s = p.snap; o << "checkpoint=" << s.valid << "\n";
    if (s.valid) o << "cp_mission=" << s.mission << "\ncp_objective=" << s.objective << "\ncp_x=" << s.pos.x << "\ncp_y=" << s.pos.y << "\ncp_z=" << s.pos.z << "\ncp_yaw=" << s.yaw << "\ncp_health=" << s.hp << "\ncp_armour=" << s.armor
                   << "\ncp_grenades=" << s.grenades << "\ncp_torch=" << s.torch << "\ncp_time=" << s.time << "\ncp_kills=" << s.kills << "\ncp_shots=" << s.shots << "\ncp_hits=" << s.hits << "\ncp_weapon=" << s.weapon << "\ncp_loadout=" << Slots(s.slot) << "\ncp_dead=" << Join(s.dead) << "\ncp_used=" << Join(s.used) << "\ncp_fired=" << Join(s.fired) << "\ncp_barrels=" << Join(s.barrels) << "\ncp_names=" << Join(s.names) << "\n";
    return WriteFile(Paths::Save("campaign.sav"), "# CARILLON campaign. The checksum guards against damaged files.\n", o.str());
}
static bool ParseProfile(KV& kv, Profile& p) {
    Reader r{kv}; if (r.I("version", 0, 0, 99) != kVersion) return false;
    p = {}; p.unlocked = r.I("unlocked", 0, 0, 8); p.completed = r.I("completed", 0, 0, 255); p.points = r.I("points", 0, 0, 99); p.namesSpent = r.I("names_spent", 0, 0, 999); p.ending = r.I("ending", 0, 0, 3); p.weapon = r.I("weapon", 0, 0, W_COUNT - 1);
    p.credits = r.I("credits", 0, 0, 99999); auto w = r.L("powers"); for (int i = 0; i < PW_COUNT && i < (int)w.size(); i++) p.powers[i] = std::clamp(w[i], 0, kMaxPower);
    auto u = r.L("upgrades"); for (int i = 0; i < UP_COUNT && i < (int)u.size(); i++) p.upgrades[i] = std::clamp(u[i], 0, 3);
    Slots(r.L("loadout"), p.slot); for (int n : r.L("names")) p.names.insert(n);
    Snapshot& s = p.snap; s.valid = r.I("checkpoint", 0, 0, 1);
    if (s.valid) {
        s.mission = r.I("cp_mission", 1, 1, 8); s.objective = r.I("cp_objective", 0, 0, 99); s.pos = {r.F("cp_x", 0), r.F("cp_y", 0), r.F("cp_z", 0)}; s.yaw = r.F("cp_yaw", 0); s.hp = std::clamp(r.F("cp_health", 100), 1.0f, 200.0f); s.armor = std::clamp(r.F("cp_armour", 0), 0.0f, 200.0f);
        s.grenades = r.I("cp_grenades", 0, 0, 9); s.torch = r.I("cp_torch", 0, 0, 1); s.time = std::max(0.0f, r.F("cp_time", 0)); s.kills = r.I("cp_kills", 0, 0, 9999); s.shots = r.I("cp_shots", 0, 0, 999999); s.hits = r.I("cp_hits", 0, 0, 999999); s.weapon = r.I("cp_weapon", 0, 0, W_COUNT - 1); Slots(r.L("cp_loadout"), s.slot);
        s.dead = r.L("cp_dead"); s.used = r.L("cp_used"); s.fired = r.L("cp_fired"); s.barrels = r.L("cp_barrels"); s.names = r.L("cp_names");
        if (!NonNegative(s.dead) || !NonNegative(s.used) || !NonNegative(s.fired) || !NonNegative(s.barrels) || !NonNegative(s.names)) s.valid = false;
    }
    return true;
}
bool SaveSystem::Load(Profile& p) {
    std::string path = Paths::Save("campaign.sav");
    for (auto& f : {path, path + ".bak"}) { KV kv; if (ReadFile(f, kv) && ParseProfile(kv, p)) return true; if (FileExists(f.c_str())) TraceLog(LOG_WARNING, "SAVE: %s is damaged, trying the backup", f.c_str()); }
    p = {}; return false;
}
bool SaveSystem::Save(const Settings& s) {
    std::ostringstream o; o << "width=" << s.width << "\nheight=" << s.height << "\nfullscreen=" << s.fullscreen << "\nvsync=" << s.vsync << "\nquality=" << s.quality << "\ndifficulty=" << s.difficulty << "\nsensitivity=" << s.sensitivity << "\ninvert_y=" << s.invertY << "\nfov=" << s.fov << "\nmaster=" << s.master << "\nmusic=" << s.music << "\nsfx=" << s.sfx << "\nsubtitles=" << s.subtitles << "\naim_assist=" << s.aimAssist << "\ndynamic_resolution=" << s.dynamic << "\nfps_limit=" << s.fpsLimit << "\n";
    return WriteFile(Paths::Save("settings.ini"), "# CARILLON settings\n", o.str());
}
void SaveSystem::Load(Settings& s) {
    KV kv; ReadFile(Paths::Save("settings.ini"), kv); Reader r{kv}; // hand-edited settings are fine, values are clamped
    s.width = r.I("width", s.width, 640, 7680); s.height = r.I("height", s.height, 360, 4320); s.fullscreen = r.I("fullscreen", s.fullscreen, 0, 1); s.vsync = r.I("vsync", s.vsync, 0, 1); s.quality = r.I("quality", s.quality, 0, 3); s.difficulty = r.I("difficulty", s.difficulty, 0, 3); s.invertY = r.I("invert_y", s.invertY, 0, 1); s.subtitles = r.I("subtitles", s.subtitles, 0, 1);
    s.aimAssist = r.I("aim_assist", s.aimAssist, 0, 2); s.dynamic = r.I("dynamic_resolution", s.dynamic, 0, 1); s.fpsLimit = r.I("fps_limit", s.fpsLimit, 0, 240); if (s.fpsLimit && s.fpsLimit < 30) s.fpsLimit = 30;
    s.sensitivity = std::clamp(r.F("sensitivity", s.sensitivity), 0.1f, 4.0f); s.fov = std::clamp(r.F("fov", s.fov), 60.0f, 110.0f); s.master = Sat(r.F("master", s.master)); s.music = Sat(r.F("music", s.music)); s.sfx = Sat(r.F("sfx", s.sfx));
}
