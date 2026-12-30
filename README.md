# CARILLON

*Every dusk the bells ring, and the valley forgets who it lost.*

**Created by Aryan Qayum, indie developer.**

A story-driven single-player FPS in C++20 and raylib 5.5 for Windows 10/11: 8 missions, 3 bosses, 16 weapons, 2 endings.

**To play:** start `Carillon.exe`. Keep the `assets` folder beside it.

## Controls

| Action | Key | Action | Key |
| --- | --- | --- | --- |
| Move | W A S D | Interact | E |
| Look | Mouse | Grenade | G |
| Sprint | Shift | Rifle-butt strike | V |
| Crouch | Ctrl or C | Torch | F |
| Jump | Space | **Weapon wheel** | Hold Q or the middle mouse button |
| Fire | Left mouse; hold to keep firing with any weapon | Weapon type | 1 to 8; again for the other weapon of that type |
| Aim | Right mouse | Next weapon | Mouse wheel |
| Reload | R | Inspect weapon | X |
| Save | F5, outside combat | Pause | Esc |
| Fullscreen | F11 | **Powers** | T, then 1 to 6 or a click |

An empty weapon reloads by itself. In the weapon wheel, move the mouse to a type, scroll to change the weapon, and let go to draw it. Time slows while it is open.

Space skips cinematics. Menus use the mouse, or the arrow keys and Enter.

## Weapons

| Key | Type | Weapons (mission where found) |
| --- | --- | --- |
| 1 | Sidearms | Kestrel 9 (1), Toller .50 heavy pistol (6) |
| 2 | Submachine guns | Rook 45 (1), Wasp SD, silenced (1) |
| 3 | Rifles | HR-4 (3), C7 Concord, burst (5) |
| 4 | Shotguns | Drover 12, pump (2), Magpie, automatic (2) |
| 5 | Marksman | Long Merrow, bolt action (4), Sarn DMR (4, 8) |
| 6 | Heavy | Harrow machine gun (3, 8), Kiln flamethrower (3) |
| 7 | Launchers | Thumper grenade launcher (5, 8), Toll rocket launcher (7, 8) |
| 8 | Special | Quill crossbow, silent, bolts can be picked up (2), Choir Lance charged beam (6) |

## Points and powers

Kills, name tags and finished missions earn points: more for stronger enemies, head shots and unnoticed kills, and more on higher difficulty. Points buy powers in the Powers Shop (main menu, pause menu, after a mission) or directly with T, which slows time. Points earned since the last checkpoint are lost on dying.

| Key | Power | Points | Effect |
| --- | --- | --- | --- |
| 1 | Combat Drone | 150 | Flies beside you and shoots enemies for 30 seconds. One is free at the start |
| 2 | Strike Swarm | 220 | Flying bombs hit up to five enemies in sight |
| 3 | Energy Shield | 120 | Takes 80 % of all damage for 12 seconds |
| 4 | Bell Time | 140 | Enemies move at a third of their speed for 8 seconds |
| 5 | Recon Pulse | 60 | Shows every enemy through walls for 20 seconds |
| 6 | Field Medic | 90 | Restores all health and armour |

## Difficulty

Easy, Normal, Hard or Nightmare: chosen for a new game and changeable at any time in the pause menu. Every mission is also harder than the one before: enemies are tougher, aim better, notice you sooner and carry better weapons, from pistols in the first mission to burst rifles, machine guns and rotary guns in the last. A dying enemy drops the weapon, and you can take it.

## Minimap

The round map turns with you and shows walls, cover, doors, pickups, explosive barrels and the objective within 32 m. **Enemies appear only within 18 m** (the dashed ring) and fade in from 15 to 18 m. A chevron means an enemy is above or below you.

## Playing tips

- Health refills only to the end of the current third. Medkits do the rest.
- Marksmen show a laser and a glint before they fire. Break the line of sight.
- Killing a squad leader lowers the squad's morale.
- Brass name tags are hidden in every mission. Every three give an upgrade point.
- **Retry assist** (Easy and Normal only): from the second death at one checkpoint, damage taken drops by 12 % per death, to at most 60 % less, until the next checkpoint. A message says when it is active.

## Settings and saves

Settings: quality (Low, Medium, High, Ultra), resolution, fullscreen, vsync, smooth frame rate, difficulty, aim assist (Off, Normal, Strong), mouse sensitivity, field of view, and separate master, music and effects volumes.

**Smooth frame rate** (Automatic by default) aims for 60 frames per second, or for the **frame rate limit** if you set one (60, 72, 90, 120 or 144). On a 144 Hz screen a limit of 72 or 60 keeps a laptop cooler and the motion more even. When the graphics card needs longer, the 3D picture is computed a little smaller and brought back to full size from earlier frames; the interface always stays sharp. Aim assist slows the mouse slightly near an enemy and draws the view gently towards the target while you aim or fire; Strong does more.

Saves are readable text in the `saves` folder beside the game: `campaign.sav`, `settings.ini` and a `.bak` of each. A damaged save is detected and the backup is used. Delete the folder to start afresh.

## Building

Needs CMake 3.20+, Ninja and MinGW-w64 GCC with C++20 (developed with GCC 15.2). Run `build.bat`, or:

```
cmake -S . -B build -G Ninja
cmake --build build
```

raylib is taken from `C:/raylib` (`include/raylib.h`, `lib/libraylib.a`). For another folder add `-DRAYLIB_DIR=D:/path`. If it is not there, CMake downloads and builds raylib 5.5.

If that download stops with "SSL peer certificate ... was not OK", CMake has no certificate list. Point it to one, for example the one in Git for Windows:

```
cmake -S . -B build -G Ninja "-DCMAKE_TLS_CAINFO=C:/Program Files/Git/mingw64/etc/ssl/certs/ca-bundle.crt"
```

The Visual Studio compiler has not been tried.

## Assets and licences

Everything needed is already in the `assets` folder (about 640 MB). Buildings, vehicles, characters, most weapons, animation, music, sounds and voices are generated by the code. Surface textures and some props are scans from Poly Haven, all **CC0** (public domain, no attribution required; the authors are thanked in the credits).

| Item | Source | Licence | Location |
| --- | --- | --- | --- |
| Cinzel | github.com/google/fonts, `ofl/cinzel` | SIL OFL 1.1 | `assets/fonts/Cinzel.ttf` |
| Barlow Condensed Medium | github.com/google/fonts, `ofl/barlowcondensed` | SIL OFL 1.1 | `assets/fonts/BarlowCondensed-Medium.ttf` |
| raylib 5.5 | github.com/raysan5/raylib | zlib | linked into the program |
| Shaders | written for this game | same as the game | `assets/shaders` |

The font licence texts are in `assets/fonts`. If any file is missing, the game uses a built-in or generated replacement and writes a warning to its log.

`python tools/fetch_assets.py` downloads the scans again and repacks them (needs numpy and Pillow).

<details><summary>All scans: source and destination</summary>

| Surface | Source (CC0) | Location |
| --- | --- | --- |
| concrete_wall_006 | [polyhaven.com/a/concrete_wall_006](https://polyhaven.com/a/concrete_wall_006) | `assets/textures/concrete_a.png`, `concrete_n.png` |
| concrete_slab_wall_02 | [polyhaven.com/a/concrete_slab_wall_02](https://polyhaven.com/a/concrete_slab_wall_02) | `assets/textures/panel_a.png`, `panel_n.png` |
| red_brick_03 | [polyhaven.com/a/red_brick_03](https://polyhaven.com/a/red_brick_03) | `assets/textures/brick_a.png`, `brick_n.png` |
| asphalt_02 | [polyhaven.com/a/asphalt_02](https://polyhaven.com/a/asphalt_02) | `assets/textures/asphalt_a.png`, `asphalt_n.png` |
| metal_plate_02 | [polyhaven.com/a/metal_plate_02](https://polyhaven.com/a/metal_plate_02) | `assets/textures/metal_a.png`, `metal_n.png` |
| rusty_metal_04 | [polyhaven.com/a/rusty_metal_04](https://polyhaven.com/a/rusty_metal_04) | `assets/textures/rust_a.png`, `rust_n.png` |
| weathered_brown_planks | [polyhaven.com/a/weathered_brown_planks](https://polyhaven.com/a/weathered_brown_planks) | `assets/textures/wood_a.png`, `wood_n.png` |
| forrest_ground_01 | [polyhaven.com/a/forrest_ground_01](https://polyhaven.com/a/forrest_ground_01) | `assets/textures/ground_a.png`, `ground_n.png` |
| snow_02 | [polyhaven.com/a/snow_02](https://polyhaven.com/a/snow_02) | `assets/textures/snow_a.png`, `snow_n.png` |
| rock_face_03 | [polyhaven.com/a/rock_face_03](https://polyhaven.com/a/rock_face_03) | `assets/textures/rock_a.png`, `rock_n.png` |
| long_white_tiles | [polyhaven.com/a/long_white_tiles](https://polyhaven.com/a/long_white_tiles) | `assets/textures/tile_a.png`, `tile_n.png` |
| peeling_painted_wall | [polyhaven.com/a/peeling_painted_wall](https://polyhaven.com/a/peeling_painted_wall) | `assets/textures/plaster_a.png`, `plaster_n.png` |
| denim_fabric_04 | [polyhaven.com/a/denim_fabric_04](https://polyhaven.com/a/denim_fabric_04) | `assets/textures/cloth_a.png`, `cloth_n.png` |
| pavement_03 | [polyhaven.com/a/pavement_03](https://polyhaven.com/a/pavement_03) | `assets/textures/paving_a.png`, `paving_n.png` |
| marble_01 | [polyhaven.com/a/marble_01](https://polyhaven.com/a/marble_01) | `assets/textures/marble_a.png`, `marble_n.png` |
| walnut_veneer | [polyhaven.com/a/walnut_veneer](https://polyhaven.com/a/walnut_veneer) | `assets/textures/walnut_a.png`, `walnut_n.png` |
| brown_leather | [polyhaven.com/a/brown_leather](https://polyhaven.com/a/brown_leather) | `assets/textures/leather_a.png`, `leather_n.png` |
| pine_bark | [polyhaven.com/a/pine_bark](https://polyhaven.com/a/pine_bark) | `assets/textures/bark_a.png`, `bark_n.png` |
| hessian_230 | [polyhaven.com/a/hessian_230](https://polyhaven.com/a/hessian_230) | `assets/textures/hessian_a.png`, `hessian_n.png` |

| Model | Source (CC0) | Location |
| --- | --- | --- |
| service_pistol | [polyhaven.com/a/service_pistol](https://polyhaven.com/a/service_pistol) | `assets/models/service_pistol*` |
| bolt_action_rifle_7_62 | [polyhaven.com/a/bolt_action_rifle_7_62](https://polyhaven.com/a/bolt_action_rifle_7_62) | `assets/models/bolt_action_rifle_7_62*` |
| rock_07 | [polyhaven.com/a/rock_07](https://polyhaven.com/a/rock_07) | `assets/models/rock_07*` |
| rock_09 | [polyhaven.com/a/rock_09](https://polyhaven.com/a/rock_09) | `assets/models/rock_09*` |
| concrete_road_barrier | [polyhaven.com/a/concrete_road_barrier](https://polyhaven.com/a/concrete_road_barrier) | `assets/models/concrete_road_barrier*` |
| Barrel_01 | [polyhaven.com/a/Barrel_01](https://polyhaven.com/a/Barrel_01) | `assets/models/Barrel_01*` |
| barrel_03 | [polyhaven.com/a/barrel_03](https://polyhaven.com/a/barrel_03) | `assets/models/barrel_03*` |
| wooden_crate_01 | [polyhaven.com/a/wooden_crate_01](https://polyhaven.com/a/wooden_crate_01) | `assets/models/wooden_crate_01*` |
| old_military_crate | [polyhaven.com/a/old_military_crate](https://polyhaven.com/a/old_military_crate) | `assets/models/old_military_crate*` |
| ammo_box | [polyhaven.com/a/ammo_box](https://polyhaven.com/a/ammo_box) | `assets/models/ammo_box*` |
| metal_jerrycan_green | [polyhaven.com/a/metal_jerrycan_green](https://polyhaven.com/a/metal_jerrycan_green) | `assets/models/metal_jerrycan_green*` |
| covered_car | [polyhaven.com/a/covered_car](https://polyhaven.com/a/covered_car) | `assets/models/covered_car*` |
| old_tyre | [polyhaven.com/a/old_tyre](https://polyhaven.com/a/old_tyre) | `assets/models/old_tyre*` |
| trashbag | [polyhaven.com/a/trashbag](https://polyhaven.com/a/trashbag) | `assets/models/trashbag*` |
| metal_trash_can | [polyhaven.com/a/metal_trash_can](https://polyhaven.com/a/metal_trash_can) | `assets/models/metal_trash_can*` |
| utility_box_01 | [polyhaven.com/a/utility_box_01](https://polyhaven.com/a/utility_box_01) | `assets/models/utility_box_01*` |
| portable_generator | [polyhaven.com/a/portable_generator](https://polyhaven.com/a/portable_generator) | `assets/models/portable_generator*` |
| tree_stump_01 | [polyhaven.com/a/tree_stump_01](https://polyhaven.com/a/tree_stump_01) | `assets/models/tree_stump_01*` |
| cardboard_box_01 | [polyhaven.com/a/cardboard_box_01](https://polyhaven.com/a/cardboard_box_01) | `assets/models/cardboard_box_01*` |
| exterior_aircon_unit | [polyhaven.com/a/exterior_aircon_unit](https://polyhaven.com/a/exterior_aircon_unit) | `assets/models/exterior_aircon_unit*` |
| fern_02 | [polyhaven.com/a/fern_02](https://polyhaven.com/a/fern_02) | `assets/models/fern_02*` |
| dry_branches_medium_01 | [polyhaven.com/a/dry_branches_medium_01](https://polyhaven.com/a/dry_branches_medium_01) | `assets/models/dry_branches_medium_01*` |
| vintage_radio_transceiver | [polyhaven.com/a/vintage_radio_transceiver](https://polyhaven.com/a/vintage_radio_transceiver) | `assets/models/vintage_radio_transceiver*` |

</details>

## Known limits

- Characters speak in synthesised babble with subtitles, not recorded words.
- Characters, vehicles and most weapons are detailed procedural geometry, not sculpted or motion-captured art. They do not match a studio production.
- On battery power the graphics card slows down. Use High or Medium there.
- Keyboard and mouse only.
- Difficulty was tuned with an automated player. See [docs/PROGRESS.md](docs/PROGRESS.md).

## Test modes

These run hidden and do not touch your saves, except `--mission`, which is the normal game.

| Option | Does |
| --- | --- |
| `--mission N` | Starts mission N |
| `--test N` | The autopilot plays mission N, invulnerable. `--restore` also reloads every checkpoint; `--mortal --difficulty 0..3` lets it die |
| `--validate` | Checks level data: reachable goals, spawn points, items |
| `--uitest DIR` | Drives menus, saving, death and both endings with injected keys; writes to DIR |
| `--bench` | Frame times for every mission at 1080p. `--quality 0..3` picks the preset, `--mission N` limits it to one, `--frames N` shortens it. The automatic picture size is off here |
| `--weapontest DIR` | Fires, reloads and photographs all 16 weapons; checks which ones alert guards |
| `--tour --shots DIR` | A still from every cinematic |

Design: [docs/GDD.md](docs/GDD.md). Source layout: section 7 of that file.
