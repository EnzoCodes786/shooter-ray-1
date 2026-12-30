// Mission 1, Dusk Shift: an abandoned city quarter in the rain.
#include "../LevelBuilder.h"
#include "../Weapon.h"
using enum Speaker; using enum EnemyType;

void BuildMission1(LevelBuilder& b) {
    Level& L = b.L; Environment& e = L.env; const Faction P = Faction::Provost;
    e.sunDir = {-0.45f, 0.24f, -0.75f}; e.sunCol = {1.15f, 0.55f, 0.32f}; e.ambSky = {0.15f, 0.17f, 0.23f}; e.ambGround = {0.07f, 0.06f, 0.065f}; e.skyTop = {0.05f, 0.07f, 0.13f}; e.skyHorizon = {0.42f, 0.25f, 0.21f};
    e.fogCol = {0.14f, 0.125f, 0.15f}; e.fogDensity = 0.013f; e.fogFalloff = 0.05f; e.wet = 1; e.clouds = 0.85f; e.weather = Weather::Rain; e.exposure = 1.35f; e.volumetric = 1.2f; e.ridge = 0.1f;
    L.start = {0, 0.1f, 40}; L.startYaw = 0; L.killY = -8;

    // --- street ---
    b.Road(-7, -55, 7, 50, true); b.Floor(-11, -55, -7, 50, 0.15f, M_PAVING); b.Floor(7, -55, 11, 50, 0.15f, M_PAVING);
    for (float s : {-7.0f, 7.0f}) for (float z = -55; z < 50; z += 3) b.Deco({s, 0.075f, z + 1.5f}, {0.24f, 0.155f, 2.96f}, M_CONCRETE, {190, 190, 186, 255});
    b.Floor(11, -24, 44, 12, 0.15f, M_PAVING, {200, 196, 190, 255});
    const Vector3 E{1, 0, 0}, Wt{-1, 0, 0}, N{0, 0, -1}, S{0, 0, 1};
    int i = 0; for (float z : {42.0f, 26.0f, 10.0f, -6.0f, -22.0f, -38.0f}) { b.Building(-17, z, 12, 16, 13 + (i * 7) % 12, i, E); i++; } b.Building(-17, -50.5f, 12, 9, 17, 1, E);
    b.Building(17.5f, 43, 13, 14, 18, 3, Wt); b.Building(17.5f, 28, 13, 16, 14, 0, Wt); b.Building(17.5f, 15, 13, 10, 21, 2, Wt); b.Building(17.5f, -6, 13, 24, 17, 0, {1, 1, 0}); b.Building(17.5f, -30, 13, 16, 13, 1, Wt); b.Building(17.5f, -46.5f, 13, 17, 20, 0, Wt);
    b.Building(0, 56, 46, 10, 19, 1, N);
    // Courtyard.
    b.Building(34, -30, 20, 12, 15, 0, S); b.Building(50, -6, 12, 48, 12, 1, Wt); b.Building(34, 18, 20, 12, 16, 3, N);
    // The street is blocked by a collapsed front, which forces the detour.
    b.Rubble(-3, -4, 7, 130); b.Rubble(4, -3, 5, 70); for (float x : {-8.0f, -4.0f, 0.5f, 4.5f, 8.5f}) b.Boulder(x, -4 + b.rng.R(-1, 1), 2.6f, 0.8f); b.Barrier(-11, -4, 11, -4);
    b.Beam({-9, 0.5f, -5}, {-2, 5.5f, -7}, 0.35f); b.Beam({5, 0.3f, -2}, {9, 6, -6}, 0.3f);
    // Dressing.
    b.Van(-4.2f, 24, 0.0f, {66, 82, 104, 255}, true); b.Car(4.6f, 30, 0, {116, 40, 34, 255}); b.Car(-4.9f, 8, 0, {90, 96, 92, 255}, true); b.Car(4.4f, 14, PI, {52, 70, 84, 255}); b.Car(0.5f, -27, PI / 2, {110, 108, 96, 255}, true); b.Car(-4.6f, -42, 0, {44, 58, 52, 255}); b.Van(4.2f, -46, PI, {150, 148, 138, 255});
    for (float z : {36.0f, 14.0f, -14.0f, -34.0f, -52.0f}) { b.StreetLamp(-7.6f, z, PI / 2, z != 14.0f); b.StreetLamp(7.6f, z - 8, -PI / 2, z != -14.0f); }
    b.Kiosk(-9, 31, PI / 2); b.Bench(9.4f, 22, -PI / 2); b.Bench(-9.6f, -30, PI / 2); b.Jersey(-3, -20, true, 2); b.Jersey(4, -33, true, 2); b.Sandbags(-2, -38, true, 3.4f); b.Crate(6, -24, 1.0f); b.Crate(9.4f, -40, 1.1f, 0.15f); b.Explosive(2.4f, -39.4f); b.Explosive(-6, -50);
    b.SignText({-10.92f, 3.2f, 26}, -PI / 2 + PI, 3.4f, "ORSHOLT - QUARTER 9", {230, 220, 200, 255}, {40, 60, 64, 255});
    b.SignText({10.93f, 2.4f, 30}, PI / 2 + PI, 2.6f, "THE BELL KEEPS THE PEACE", {214, 152, 74, 255}, {30, 32, 38, 255}); b.SignText({10.93f, 2.4f, -30}, PI / 2 + PI, 2.6f, "SLEEP WELL, HALVERN", {214, 152, 74, 255}, {30, 32, 38, 255});
    b.SignText({24.06f, 2.3f, 1}, PI / 2, 2.2f, "THEY HAD NAMES", {220, 210, 190, 255}, {80, 44, 36, 255});
    // Courtyard props and cover.
    b.CrateStack(30, -3, 3); b.CrateStack(37, -12, 8); b.Container(40, 0, false, {90, 104, 96, 255}, 0.15f); b.Jersey(29, -14, false, 2); b.Sandbags(34.5f, 5, true, 3); b.DeadTree(33, -7, 7); b.Bench(27, 8, 0); b.BarrelProp(41.5f, -9, {120, 124, 120, 255}, 0.15f); b.Explosive(36, -15, 0.15f); b.WallLamp({24.1f, 3.4f, -12}, E, {1, 0.65f, 0.35f}, 14, 12); b.WallLamp({43.9f, 3.6f, -4}, Wt, {1, 0.65f, 0.35f}, 15, 12, 0, 0.6f); b.WallLamp({34, 3.4f, 11.9f}, N, {0.8f, 0.85f, 1}, 12, 9);
    // --- plaza and relay 14 ---
    b.Floor(-32, -100, 32, -55, 0, M_PAVING, {214, 210, 204, 255});
    b.Building(-38, -90, 12, 20, 16, 0, E); b.Building(-38, -63, 12, 18, 14, 1, E); b.Building(-41, -76, 10, 10, 9, 3, E); b.Building(38, -78, 12, 46, 18, 3, Wt); b.Building(-16, -106, 32, 12, 15, 1, S); b.Building(16, -106, 32, 12, 21, 2, S); b.Building(-29, -49, 12, 12, 15, 3, S); b.Building(30, -49, 12, 12, 13, 0, S);
    b.Relay(0, -78, 26); b.Kiosk(14, -66, 0); b.Jersey(-8, -66, true, 3); b.Jersey(9, -74, false, 2); b.Jersey(-10, -84, false, 2); b.Sandbags(2, -90, true, 4); b.Sandbags(18, -84, false, 3.5f); b.CrateStack(-18, -72, 5); b.CrateStack(22, -72, 6); b.Van(-14, -92, 0.0f, {66, 82, 104, 255}, true); b.Car(24, -90, PI / 2, {92, 88, 80, 255}); b.Bench(-22, -62, 0); b.Bench(6, -60, 0); b.DeadTree(-24, -94, 8); b.DeadTree(25, -62, 7); b.Explosive(12, -88); b.Explosive(-19, -86);
    b.StreetLamp(-14, -60, PI, true); b.StreetLamp(16, -60, PI, true); b.StreetLamp(-22, -96, 0, true); b.StreetLamp(24, -97, 0, true); b.Light({0, 5, -78}, {1, 0.6f, 0.25f}, 16, 14);
    // Metro house: a small room with a locked door.
    b.Wall({-30, 0, -80}, {-24, 0, -80}, 3.6f, 0.3f, M_TILE); b.Wall({-30, 0, -73}, {-24, 0, -73}, 3.6f, 0.3f, M_TILE); b.Wall({-24, 0, -80}, {-24, 0, -73}, 3.6f, 0.3f, M_TILE, WHITE, {{3.5f, 2.4f, 2.6f}}); b.Wall({-30, 0, -80}, {-30, 0, -73}, 3.6f, 0.3f, M_TILE); b.Ceiling(-30, -80, -24, -73, 3.6f, M_CONCRETE); int metro = b.AddDoor({-24, 0, -76.5f}, false, 2.4f, 2.6f, true); b.CeilingLamp({-27, 3.55f, -76.5f}, {0.7f, 0.9f, 1}, 10, 9, 0, 0.4f); b.SignText({-23.8f, 3.05f, -76.5f}, PI / 2, 2.6f, "METRO", {240, 236, 220, 255}, {30, 74, 92, 255}, 0.03f);

    // --- items ---
    b.Weapon({-2.7f, 0.02f, 21.5f}, W_PISTOL, 1); b.Item(ItemKind::Medkit, {8.6f, 0.15f, 18}); b.Item(ItemKind::Ammo, {30, 0.15f, -20}); b.Item(ItemKind::Armor, {39, 0.15f, 8}); b.Item(ItemKind::Armor, {8.6f, 0.15f, -24}); b.Weapon({28.5f, 0.15f, -21.5f}, W_SMG); b.Item(ItemKind::Ammo, {-8.6f, 0.15f, -36}); b.Item(ItemKind::Medkit, {9.6f, 0.15f, -50}); b.Item(ItemKind::Ammo, {4, 0, -88}); b.Item(ItemKind::Ammo, {-20, 0, -66}); b.Item(ItemKind::Medkit, {20, 0, -80}); b.Item(ItemKind::Grenade, {-6, 0, -92}); b.Item(ItemKind::Armor, {16, 0, -68});
    b.Name({9.6f, 0.15f, 36}, "Hanne Dorrit, 31", "Tram conductor. Someone scratched under the name: she sang on the late line."); b.Name({42, 0.15f, 10}, "Josef Amsel, 9", "The tag is on a child's bootlace. The knot was tied by an adult."); b.Name({-9.8f, 0.15f, -47}, "Ruta Kell, 58", "Baker. Two loaves are carved on the back, one crossed out."); b.Name({28, 0, -98}, "Unknown man", "Merrow Bridge. Grey coat. He was holding a dog.");
    b.Note({8.8f, 0.17f, 27}, "Provost notice", "Residents of Quarter 9 are reminded that the evening bell is a public health measure.\n\nIf you find a photograph of a person you do not know in your home, hand it in at any post. You are not in trouble.");
    b.Note({26, 0.17f, -21}, "Page from a diary", "I set four places at the table again. There are three of us. I have done it every night this week and nobody says anything, they just move the plate.");
    for (int k = 0; k < 3; k++) b.Use(ItemKind::Switch, k == 0 ? V3(0, 0, -74.4f) : k == 1 ? V3(4.6f, 0, -78) : V3(-4.6f, 0, -78), k == 0 ? 0 : k == 1 ? PI / 2 + PI : -PI / 2 + PI, "Pull the relay fuse", 10, 1.2f);

    // --- enemies ---
    b.Enemy(Infantry, P, {34, 0.15f, 1}, 0, PI, {{34, 0.15f, 1}, {28, 0.15f, 4}, {26, 0.15f, -8}}); b.Enemy(Infantry, P, {31, 0.15f, -18}, 0, PI, {{31, 0.15f, -18}, {40, 0.15f, -19}, {42, 0.15f, -12}}); b.Enemy(Infantry, P, {26, 0.15f, -20}, 0, PI);
    b.Enemy(Infantry, P, {-2, 0, -34}, 1, PI, {{-2, 0, -34}, {-5, 0, -26}}); b.Enemy(Infantry, P, {-9, 0.15f, -44}, 1, PI, {{-9, 0.15f, -44}, {8.5f, 0.15f, -44}}); b.Enemy(Leader, P, {0, 0, -46}, 1, PI); b.Enemy(Infantry, P, {2, 0, -50}, 1, PI);
    for (auto p : {V3(29, 0, -97), V3(28, 0, -60), V3(-29, 0, -97)}) b.Enemy(Infantry, P, p, 2, 0, {}, true);
    for (auto p : {V3(29, 0, -58), V3(-27, 0, -97)}) b.Enemy(Infantry, P, p, 3, 0, {}, true); b.Enemy(Leader, P, {29, 0, -94}, 3, 0, {}, true);

    // --- script ---
    L.opening = {Say(Ansa, "Relay 14, Orsholt. Dusk bell did not ring. Nine years and it has never not rung.", 2), Say(Ansa, "Quiet. It is so quiet. Why do my hands hurt?", 9), Say(Wick, "...anyone on this band... Reik? Ans, is that you? Do not go back to the van without the pistol.", 16)};
    { auto& g = b.Goal(Objective::Use, "Take the pistol beside the patrol van", {-2.7f, 0, 21.5f}); g.tag = 1; g.done = {Say(Ansa, "Nobody calls me Ans. Who is this?"), Say(Wick, "Call me Wick. Listen: that relay did not break. Somebody stopped it, and the Provosts are on their way to start it again."), Say(Wick, "The street is down ahead. Take the alley on your right.")}; }
    { auto& g = b.Goal(Objective::Reach, "Go through the courtyard", {20, 0.15f, -20}, 4); g.done = {Say(Ansa, "They shot first. They never even asked my name."), Say(Wick, "They have one job, and it is making sure nobody asks for names.")}; }
    { auto& g = b.Goal(Objective::Reach, "Reach Relay 14", {0, 0, -64}, 7); g.done = {Say(Ansa, "Wick. I had a brother. Tobin. I had a brother, and I forgot him."), Say(Wick, "...Yes. You did. The bell did that. If it rings tonight you will lose him again."), Say(Wick, "Three fuses, one in each cabinet. Pull them.")}; }
    { auto& g = b.Goal(Objective::Use, "Pull the three relay fuses", {0, 0, -74}); g.tag = 10; g.count = 3; g.done = {Ev(Event::Lights, -1), Say(Provost, "Relay 14, step away from the cabinet! You are unwell! We can help you!")}; }
    { auto& g = b.Goal(Objective::Hold, "Hold the plaza until the metro opens", {0, 0, 0}); g.time = 70; g.start = {Ev(Event::Alarm), Ev(Event::Spawn, 2, 2), Say(Wick, "I am in the metro controls. Give me a minute. Stay behind something thick.", 3), Say(Ansa, "Ten. Nine. Eight.", 14), Say(Wick, "Sapper's count. Good. Keep counting.", 17), Ev(Event::Spawn, 3, 32), Say(Provost, "Flank her! Get around the kiosk!", 34)}; g.done = {Ev(Event::Unlock, metro)}; }
    { auto& g = b.Goal(Objective::Reach, "Escape into the metro", {-27, 0, -76.5f}, 2.2f); g.start = {Say(Wick, "Door is open, west side of the plaza. Go down. The deep tunnels are the only place in this city the bell does not reach.")}; }

    b.Weapon({-18.4f, 0, -67.2f}, W_WASP); b.Item(ItemKind::Ammo, {-17, 0, -67.5f}); // stays last: saved games refer to items by number
    L.intro = {{V3(9, 13, 20), V3(6, 11, -6), V3(-2, 12, -60), V3(0, 16, -78), 6.5f, "Nine years ago the war in Halvern stopped overnight. People say it was the treaty."},
               {V3(-9, 2.2f, 33), V3(-6, 2.0f, 27), V3(3, 1.4f, 20), V3(4, 1.5f, 12), 6, "Every evening since, the towers have rung, and everyone has slept well."},
               {V3(6, 3, -58), V3(9, 2.5f, -64), V3(0, 14, -78), V3(0, 24, -78), 6.5f, "Tonight, in Orsholt, one of them did not. They sent a technician. Her name is Ansa Reik."}};
    L.outro = {{V3(-14, 2, -77.5f), V3(-18, 1.8f, -76.8f), V3(-24, 1.6f, -76.5f), V3(-24, 1.6f, -76.5f), 5, "She goes down into the dark with a stranger's voice in her good ear."}, {V3(12, 6, -60), V3(16, 15, -56), V3(0, 24, -78), V3(0, 28, -78), 6.5f, "Above her, for the first night in nine years, a quarter of the city dreams of people it cannot name."}};
}
