# Progress

## Phases

- [x] 1. Design document: story, missions, systems, architecture
- [x] 2. Core: window, loop, input, fixed-step simulation, camera, collision
- [x] 3. Combat: 16 weapons in 8 types, recoil, hit detection, armour, grenades, effects
- [x] 4. Enemy AI: senses, squads, cover, flanking, retreat, 5 archetypes, 3 bosses
- [x] 5. Missions 1 to 8, dialogue, cinematics, both endings
- [x] 6. Audio, menus, HUD, settings, saves, upgrades
- [x] 7. Optimisation, balance, automated tests
- [x] 8. Build script, documentation, package
- [x] 9. Scanned textures and props, Ultra preset, new characters, new animation
- [x] 10. Minimap, weapon wheel, compass, kill feed; 9 new weapons placed in the missions
- [ ] Playtest by people

## Last verification

Windows 11, RTX 3050 6GB Laptop GPU, GCC 15.2, final build.

| Check | Result |
| --- | --- |
| Build | No warnings |
| Level validation | 0 problems in 8 missions |
| Autopilot, invulnerable, every checkpoint saved and reloaded | 8 of 8 missions completed |
| UI test, real frame loop | Passed: menus, saving, damaged saves, death, both endings, weapon wheel, keys 1 to 8, minimap range (17 m shown, 19 m hidden) |
| Weapon test | Passed: all 16 fire, hit and reload; silenced ones do not alert a guard |
| Without `assets` | Mission 1 plays with generated textures, built-in shapes, shaders and font |

### Frame time at 1080p, first 15 s of each mission

Average / 99th percentile in ms, on mains power; 16.7 ms is 60 FPS.

| Mission | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Ultra | 11.7 / 14.9 | 6.4 / 7.5 | 10.6 / 13.2 | 14.5 / 16.6 | 11.9 / 13.4 | 5.3 / 7.0 | 10.6 / 12.7 | 11.8 / 14.4 |
| High | 9.9 / 13.4 | 5.0 / 6.1 | 8.3 / 10.5 | 11.0 / 13.0 | 8.9 / 11.9 | 4.2 / 5.8 | 8.1 / 10.3 | 9.2 / 11.9 |

On battery the card slows down: Ultra then averaged about 15.5 ms in missions 1 and 4, with the slowest frames near 20 ms. Use High or Medium there.

Memory in mission 4 on Ultra: 2.9 GB RAM, 2.3 GB on the graphics card.

### Deaths of the automated player

| Mission | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Easy (then "Story") | 0 | 0 | 1 | 0 | 0 | 2 | 0 | 0 |
| Normal (then "Standard") | 0 | 1 | 8 | 0 | 1 | 6 | 0 | 11 |
| Hard | 1 | not finished | not finished | 9 | 5 | not finished | 0 | not finished |

One run each. The bot aims and takes cover worse than a person would and uses only plain automatic weapons, so read these as a comparison between missions. Nobody has confirmed that missions 2, 3, 6 and 8 can be finished on Hard without cheats.

## Not verified

- Balance, feel, pacing and sound mix, by a person
- Long sessions and frame times late in each mission
- Windows 10, other graphics cards, the Visual Studio compiler

## Decisions to keep

- Yaw 0 looks along -Z; positive yaw turns towards +X.
- Missions are data (objectives and events) so that a save can be restored by replaying them.
- Enemy accuracy and damage scale separately: `Skill()` for spread, `hurt[]` for damage, both in `EnemyAI.cpp`.
- Marksmen take aim in turn (`World::marksmanT`), never together.
- Boss doors lock only once the player is well inside.
- Shaders load from disk first. The build embeds a copy as the fallback.

- Weapon ids and mission items are only ever appended: saves refer to them by number.
- Loading a mission must not call `ApplySettings()`: it would override the difficulty chosen by a test.
- Leaves are drawn depth-first, then shaded once (both passes are needed: without the second they are invisible, and no automated test notices). Distant shadows are redrawn every other frame.

## Creator credit and Android

- [x] Creator "Aryan Qayum, indie developer" on the main menu, loading screen, credits, in the file properties of Carillon.exe and in the documents
- [x] Android version in its own folder, `carillon-android` (see its README.md)

## 1.2.0: harder missions, powers, new lighting

- [x] Difficulty grows with every mission (`World::Stage()`), on top of Easy, Normal, Hard, Nightmare
- [x] Enemy weapon hierarchy (`GunFor` in Enemy.cpp); the dying drop their weapon
- [x] Holding fire works with every weapon; empty weapons reload by themselves; steadier aim and aim assist
- [x] Points and six powers (`Powers.h`), shop, quick menu on T
- [x] High and Ultra: temporal anti-aliasing at output size (`taa.fs`), bounced light with ambient occlusion (`gi.fs`, `gifilter.fs`), sun shadows that soften with distance, contact shadows, analytic reflections, lit clouds and mountains, soft particles
- [x] Frame rate: GPU timer and automatic picture size (`Game::KeepPace`), frame rate limit, 60 per second in menus, small distant objects skipped

Decisions: the lit shader reads bounced light and occlusion of the previous frame, so corners darken mostly in indirect light (45 % of the effect also reaches direct light). The scene's alpha channel marks smoke, fire and tracers for `taa.fs`. The sky is drawn after everything solid. `KeepPace` changes only the 3D picture; everything at output size survives, so a change is not visible. The table of autopilot deaths above was measured before 1.2.0.
