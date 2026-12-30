// Mission 4, Ledger Wood: a pine forest in dawn fog. Long sightlines, snipers and exploration.
#include "../LevelBuilder.h"
#include "../Weapon.h"
using enum Speaker; using enum EnemyType;

static float Bump(float x, float z, float cx, float cz, float r) { float d = sqrtf((x - cx) * (x - cx) + (z - cz) * (z - cz)); return Smooth(1 - d / r); }
static float Height(float x, float z) {
    float h = 1.7f * sinf(x * 0.052f + 1.3f) * cosf(z * 0.047f) + 1.1f * sinf(x * 0.11f + z * 0.07f) + 0.35f * sinf(x * 0.31f) * cosf(z * 0.27f);
    float edge = std::max(fabsf(x) - 66, 0.0f); h += edge * edge * 0.022f; edge = std::max(fabsf(z) - 90, 0.0f); h += edge * edge * 0.05f; // valley sides close the level
    // A worn path and level ground at the places that matter.
    float path = expf(-powf((x - 9 * sinf(z * 0.05f)) / 4.5f, 2)); h = Mix(h, h * 0.35f, path);
    for (auto s : {V3(-10, 0.6f, 30), V3(42, 1.8f, -6), V3(-46, 1.6f, -22), V3(22, 1.4f, -34), V3(-20, 1.0f, -56)}) h = Mix(h, s.y, Bump(x, z, s.x, s.z, 13) );
    { float fx = std::max(fabsf(x - 4) - 9, 0.0f), fz = std::max(fabsf(z + 78) - 8, 0.0f), d = sqrtf(fx * fx + fz * fz); h = Mix(0.5f, h, Smooth(d / 8)); }
    return h;
}
void BuildMission4(LevelBuilder& b) {
    Level& L = b.L; Environment& e = L.env; const Faction A = Faction::Ashcoat;
    e.sunDir = {0.62f, 0.3f, -0.55f}; e.sunCol = {3.0f, 2.0f, 1.25f}; e.ambSky = {0.24f, 0.28f, 0.34f}; e.ambGround = {0.10f, 0.095f, 0.075f}; e.skyTop = {0.16f, 0.26f, 0.42f}; e.skyHorizon = {0.75f, 0.56f, 0.42f}; e.fogCol = {0.42f, 0.38f, 0.36f}; e.fogDensity = 0.017f; e.fogFalloff = 0.10f; e.fogBase = 0; e.clouds = 0.35f; e.ridge = 0.3f; e.exposure = 0.95f; e.volumetric = 1.5f; e.weather = Weather::Motes; e.saturation = 1.05f;
    b.Terrain(-100, -100, 200, 2, M_GROUND, {225, 220, 205, 255}, S_DIRT, Height); L.start = {0, Height(0, 86) + 0.1f, 86}; for (float s : {-1.0f, 1.0f}) { b.Barrier(s * 84, -96, s * 84, 96); b.Barrier(-84, s * 94, 84, s * 94); }
    // Forest: rejection sampling around the path and the sites.
    auto keep = [&](float x, float z, float m) { if (fabsf(x - 9 * sinf(z * 0.05f)) < 3.2f + m) return false; for (auto s : {V3(-10, 9, 30), V3(42, 6, -6), V3(-46, 6, -22), V3(22, 4, -34), V3(-20, 4, -56), V3(4, 14, -78), V3(0, 5, 86)}) if ((x - s.x) * (x - s.x) + (z - s.z) * (z - s.z) < (s.y + m) * (s.y + m)) return false; return true; };
    std::vector<Vector2> placed; for (int i = 0; i < 1500 && placed.size() < 300; i++) { float x = b.rng.R(-88, 88), z = b.rng.R(-94, 94); if (!keep(x, z, 0.5f)) continue; bool ok = true; for (auto& p : placed) if ((p.x - x) * (p.x - x) + (p.y - z) * (p.y - z) < 14) { ok = false; break; } if (!ok) continue; placed.push_back({x, z}); if (b.rng.Chance(0.12f)) b.DeadTree(x, z, b.rng.R(6, 10)); else b.Pine(x, z, b.rng.R(9, 17)); }
    for (int i = 0; i < 46; i++) { float x = b.rng.R(-70, 70), z = b.rng.R(-88, 88); if (keep(x, z, 0)) { if (b.rng.Chance(0.72f)) b.Boulder(x, z, b.rng.R(0.7f, 1.9f)); else b.Log(x, z, b.rng.Chance(0.5f) ? 0 : PI / 2, b.rng.R(3, 5)); } }
    for (int i = 0; i < 260; i++) { float x = b.rng.R(-72, 72), z = b.rng.R(-90, 90); b.Grass(x, z, 2.4f, 9, b.rng.Chance(0.4f) ? Color{150, 140, 90, 255} : Color{104, 128, 70, 255}); }
    // --- the burned camp ---
    b.Tent(-15, 34, 0, true); b.Tent(-6, 26, PI / 2, true); b.Tent(-14, 24, PI, false); b.Fire(-10, 30); b.Crate(-5, 33, 0.9f); b.Crate(-17, 29, 1); b.Log(-10, 34.5f, PI / 2, 3.4f); b.L.vents.push_back({{-15, b.Y(-15, 34) + 0.8f, 34}, {0, 1, 0}, 1}); b.Rubble(-7, 29, 2, 12);
    // --- the hunter's blind and the shrine of names ---
    b.Wall({39, 1.8f, -11}, {46, 1.8f, -11}, 2.6f, 0.2f, M_WOOD, {170, 150, 130, 255}, {{3.5f, 2.4f, 1.0f, 1.1f}}, S_WOOD); b.Wall({46, 1.8f, -11}, {46, 1.8f, -4}, 2.6f, 0.2f, M_WOOD, {170, 150, 130, 255}, {}, S_WOOD); b.Ceiling(38.6f, -11.4f, 46.4f, -5, 4.4f, M_WOOD, {150, 130, 110, 255}); for (float x : {39.0f, 42.0f}) b.Block({x, 3.1f, -5.2f}, {0.16f, 2.6f, 0.16f}, M_WOOD, {150, 130, 110, 255}, S_WOOD); b.Crate(44.8f, -9.6f, 0.9f);
    for (int i = 0; i < 9; i++) { float a = i * 0.7f, x = -46 + cosf(a) * 5, z = -22 + sinf(a) * 5; if (i == 1) continue; b.Block({x, b.Y(x, z) + 0.85f, z}, {0.7f, 1.9f, 0.34f}, M_ROCK, {200, 198, 190, 255}); } for (int i = 0; i < 26; i++) { float a = b.rng.R(0, 6.28f), r = b.rng.R(0.4f, 3.6f); Vector3 p{-46 + cosf(a) * r, 0, -22 + sinf(a) * r}; p.y = b.Y(p.x, p.z); b.Glow(p + V3(0, 0.05f, 0), {0.05f, 0.1f, 0.05f}, {255, 180, 90, 255}, 0.5f); } b.Light({-46, b.Y(-46, -22) + 0.9f, -22}, {1, 0.6f, 0.25f}, 9, 6, 0, 0.3f);
    // --- towers ---
    b.WatchTower(22, -34, 6.5f, 0); b.WatchTower(-20, -56, 6.5f, 0);
    // --- ranger station ---
    float fy = 0.62f; b.Room(-3, -84, 11, -72, fy, 3.4f, M_WOOD, M_WOOD, M_WOOD, {176, 156, 134, 255}, {190, 170, 150, 255}, {{7, 2.2f, 1.1f, 1.1f}}, {{7, 1.8f, 2.5f}}, {{6, 2, 1.1f, 1.1f}}, {{6, 2, 1.1f, 1.1f}}); b.Block({4, fy - 0.2f, -71}, {3, 0.4f, 1.6f}, M_WOOD, {150, 130, 110, 255}, S_WOOD); b.mb.M(M_RUST, {130, 120, 114, 255}); b.mb.Wedge({4, fy + 4.4f, -81}, {15.6f, 1.6f, 7}); b.Desk(1, -82.8f, PI, false, fy); b.Shelf(10.4f, -80, -PI / 2, fy); b.Bed(9.6f, -74.4f, 0, fy); b.Cabinet(-2.4f, -76, PI / 2, fy); b.CeilingLamp({4, fy + 3.35f, -78}, {1, 0.75f, 0.45f}, 12, 11); b.Use(ItemKind::Console, {5.6f, fy, -82.7f}, 0, "Use the radio", 41, 1.0f); b.StreetLamp(14, -70, 0, true);
    // --- items ---
    b.Use(ItemKind::Console, {-14, 0, 29.5f}, PI / 2, "Search the cart for a ledger", 40, 1.5f); b.Use(ItemKind::Console, {42.6f, 0, -10}, 0, "Search the desk for a ledger", 40, 1.5f); b.Use(ItemKind::Console, {-46, 0, -25}, 0, "Take the ledger from the altar", 40, 1.5f);
    b.Weapon({41, 1.82f, -7.5f}, W_SNIPER); b.Item(ItemKind::Ammo, {44, 1.82f, -6}); b.Item(ItemKind::Medkit, {-4, 0, 36}); b.Item(ItemKind::Ammo, {-18, 0, 25}); b.Item(ItemKind::Ammo, {2, 0, 62}); b.Item(ItemKind::Armor, {-43, 0, -19}); b.Item(ItemKind::Ammo, {-49, 0, -18}); b.Item(ItemKind::Medkit, {24, 0, -30}); b.Item(ItemKind::Ammo, {-17, 0, -52}); b.Item(ItemKind::Medkit, {8, fy, -74}); b.Item(ItemKind::Ammo, {-1.6f, fy, -73.4f}); b.Item(ItemKind::Grenade, {8.4f, fy, -83}); b.Item(ItemKind::Armor, {-1.8f, fy, -82.6f});
    b.Name({-46, 0, -19.6f}, "The Vey sisters", "Ana, Dorte, Liv. Upland side of the bridge. Ilke drew a flower for each."); b.Name({52, 0, 36}, "Private Holm", "Buried by the enemy, properly, with his boots on."); b.Name({-58, 0, 52}, "Dog, brown", "Followed the column to Merrow. Ilke gave him a line as well."); b.Name({9.8f, fy, -77}, "Ranger Bette Olin", "Kept the high paths open for both sides, and was thanked by neither.");
    b.Note({-8.5f, b.Y(-8.5f, 28) + 0.02f, 28}, "Ilke's rules", "1. Copy yesterday's page before breakfast.\n2. Do not stop to ask why.\n3. If the handwriting is not mine, copy it anyway.\n4. If I cry, that is only the bell not quite working. Keep going."); b.Note({1, fy + 0.8f, -82.8f}, "Ranger's log", "Provost trucks went up to Calder at first light with the ledger girl in the back. She was reciting. I could hear it from the ridge. They let her, I think because none of them knew what it was.");
    // --- enemies ---
    b.Enemy(Infantry, A, {4, 0, 52}, 0, PI, {{4, 0, 52}, {8, 0, 42}}); b.Enemy(Infantry, A, {-8, 0, 36}, 1, PI, {{-8, 0, 36}, {-18, 0, 32}, {-12, 0, 22}}); b.Enemy(Infantry, A, {-4, 0, 22}, 1, PI); b.Enemy(Elite, A, {-16, 0, 20}, 1, PI);
    b.Enemy(Infantry, A, {36, 0, 4}, 2, PI, {{36, 0, 4}, {46, 0, 2}}); b.Enemy(Leader, A, {34, 0, -8}, 2, PI); b.Enemy(Infantry, A, {30, 0, -2}, 2, PI); b.Enemy(Infantry, A, {-38, 0, -14}, 3, PI, {{-38, 0, -14}, {-50, 0, -12}}); b.Enemy(Heavy, A, {-40, 0, -28}, 3, PI); b.Enemy(Infantry, A, {-52, 0, -28}, 3, PI);
    b.Enemy(Sniper, A, {22, b.Y(22, -34) + 6.62f, -34}, 4, PI); b.Enemy(Sniper, A, {-20, b.Y(-20, -56) + 6.62f, -56}, 4, PI); b.Enemy(Infantry, A, {-14, 0, -48}, 5, PI, {{-14, 0, -48}, {4, 0, -46}}); b.Enemy(Infantry, A, {12, 0, -52}, 5, PI);
    for (auto p : {V3(-22, 0, -78), V3(-20, 0, -72), V3(28, 0, -80), V3(26, 0, -70)}) b.Enemy(Infantry, A, p, 6, 0, {}, true); b.Enemy(Elite, A, {4, 0, -56}, 6, 0, {}, true); b.Enemy(Leader, A, {24, 0, -76}, 6, 0, {}, true);
    // --- script ---
    L.opening = {Say(Wick, "You should be able to hear birds. Tell me if you can hear birds.", 2), Say(Ansa, "On the right side. Yes.", 6), Say(Wick, "Good. I have missed birds.", 8.5f)};
    b.Goal(Objective::Reach, "Find Ilke's camp", {-10, 0, 30}, 8).done = {Say(Ansa, "Burned this morning. No bodies. Dov, there is no girl here."), Say(Dov, "She hides her books in three places. Always three. FIND THE BOOKS, then find the girl.")};
    { auto& g = b.Goal(Objective::Use, "Recover the three ledgers", {-10, 0, 0}); g.tag = 40; g.count = 3; g.done = {Say(Ansa, "The last one opens at Merrow. Four thousand names. Reik, Tobin. He is here."), Say(Ansa, "He was on the bridge."), Say(Wick, "...I am sorry, Ans. I wanted you to have the birds first.")}; }
    { auto& g = b.Goal(Objective::Kill, "Take out the watchtower snipers", {0, 0, -44}); g.tag = 4; g.start = {Say(Dov, "The ranger station has a radio. Two towers watch the path. Watch for the glint, then MOVE.", 7)}; }
    b.Goal(Objective::Reach, "Reach the ranger station", {4, fy, -78}, 3.5f);
    { auto& g = b.Goal(Objective::Use, "Listen on the station radio", {5.6f, fy, -81}); g.tag = 41; g.done = {Say(Provost, "Calder, this is transport two. One prisoner. She will not stop reading. Names, just names. Orders?"), Say(Roe, "Let her read. Give her water. I shall come and listen myself."), Say(Wick, "That is him. That is Halden Roe."), Say(Ashcoat, "The bell woman is in the station! She has the books!")}; }
    { auto& g = b.Goal(Objective::Kill, "Defend the station", {4, fy, -78}); g.tag = 6; g.start = {Ev(Event::Spawn, 6, 0)}; g.done = {Say(Ansa, "Dov. Which way is Fort Calder?"), Say(Dov, "Up. It is always up.")}; }
    b.Weapon({-44.4f, 0, -20}, W_DMR); // stays last: saved games refer to items by number
    L.intro = {{V3(-30, 15, 88), V3(-12, 11, 74), V3(10, 3, 30), V3(4, 2, 10), 7, "Above Tarn the bells arrive late and thin, and the trees take what is left."}, {V3(-9.5f, 3.6f, 38), V3(-10, 3, 36), V3(-10, 1.2f, 28), V3(-11, 1, 27), 6.5f, "A girl lives here who writes down the dead. She has filled sixty-one ledgers. She does not know why she started."}};
    L.outro = {{V3(12, 4.5f, -62), V3(16, 7, -58), V3(4, 2, -76), V3(2, 6, -84), 6, "The handwriting changes at the bottom of the page. It takes Ansa a moment to see why it looks familiar."}, {V3(-34, 5, -10), V3(-38, 4, -14), V3(-46, 1.5f, -22), V3(-46, 1.5f, -22), 6.5f, "It is hers."}};
}
