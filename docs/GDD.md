# CARILLON: Game Design Document

**Creator:** Aryan Qayum, indie developer

*Every dusk the bells ring, and the valley forgets who it lost.*

Single-player, story-driven FPS. 8 missions, 3 boss encounters, 2 endings. C++20 and raylib 5.5, Windows 10/11.

---

## 1. Concept

Nine years ago an eleven-year civil war in the river country of **Halvern** ended overnight. People credit the **Concord**, a treaty. The real cause is the **Carillon**: a network of bell towers whose dusk tone stops grief from settling into memory. Nobody seeks revenge, because nobody remembers having anyone to avenge.

You are **Ansa Reik**, a tower technician and former army sapper, deaf in one ear. One evening the tower you maintain fails to ring, and you remember that you had a brother.

**Pillars**

1. **Combat is a conversation with a squad.** Enemies share information, suppress, flank and break when their leader falls.
2. **Names are the treasure.** Collectibles are brass name tags of forgotten people. They also buy upgrades.
3. **Sound is the antagonist.** Bells are in the skyline, the plot, the score and the final boss's attacks.
4. **Nobody is wrong for free.** The villain ended a war. The hero has something to answer for.

**Visual identity:** ink-dark blues, wet stone, bone-white text and bell bronze. Bronze always means *the Carillon*. Titles are carved capitals; the HUD is a thin field-engineer's readout.

---

## 2. World history

| Year | Event |
| --- | --- |
| -20 | Upland mines and lowland ports of Halvern split over the Sarn river tolls. The **Partition War** begins. |
| -9 | Ceasefire. Refugees from both sides cross **Merrow Bridge**. It is blown with 4,112 people on it. |
| -9 | Three weeks of reprisals. Then acoustics engineer **Halden Roe** switches on a prototype bell. The killing stops in a night. |
| -9 to 0 | Forty towers go up. The **Provosts** keep order. Clerks remove names from the records and do not recall doing it. |
| 0 | Relay 14 in Orsholt misses its dusk bell. The game starts. |

**How the Carillon works.** The tone interferes with how the sleeping mind files loss. It has to be heard daily, and in both ears for full effect. People who are deaf, partly deaf or far underground slowly begin to remember.

### Factions

| Faction | Look | Behaviour |
| --- | --- | --- |
| **Provosts** | Slate-blue coats, steel helmets, amber visors | Disciplined: cover, suppression, flanking under a squad leader |
| **Ashcoats** | Rust and ash rags, wrapped ears | War veterans who deafened themselves to keep their memories. Aggressive, poor morale |
| **The Choir** | White coats, blank porcelain masks, cyan slit | People rung so often that nothing is left. They share awareness instantly and never retreat |

---

## 3. Characters

**Ansa Reik, 38, protagonist.** Served in the 9th River Engineers, and is deaf in the left ear from a blast she cannot place. Dry, methodical, counts under her breath when frightened, as sappers count fuses. *Arc:* from wanting her brother back, to accepting what she did to lose him.

**"Wick", a voice on a dead army frequency.** Warm, tired, knows sapper slang and Ansa's childhood nickname, "Ans". Will not say who he is. *Truth:* he is Tobin.

**Dov Marrash, 51, surgeon.** Lowlander; the other side in the war. Burst his own eardrums and runs a clinic in the flooded metro. Reads lips and speaks too loudly. *Arc:* learns that the woman he patches up destroyed the bridge his wife was on, and must decide what to do with that.

**Ilke Sorrel, 19, ledger-keeper.** Every morning she copies the names of the dead from yesterday's page, because by then she has forgotten them. She has filled 61 ledgers. *Arc:* from copying names to reading them aloud.

**Warden-Colonel Brandt Eke, boss.** Runs the bell foundry. Knows what the bells do and is grateful: he has forgotten what he did in the war, and will kill to keep it that way.

**Captain Vesna Lorne, boss.** Choir marksman, once Ansa's closest friend in the 9th. Has been rung daily for nine years. In her last moments the mask breaks and she knows Ansa's name.

**Director Halden Roe, 66, antagonist.** Lost three daughters at Merrow. Built the Carillon because reprisals were about to kill everyone else's. He has never listened to it: *"Someone had to remember why."* Courteous, exact, and exhausted. He signed the order for the bridge, on bad intelligence.

**Tobin Reik.** Ansa's younger brother. He was on the bridge and lived for three days under the rubble, calling out the names of the people around him. Rescuers who heard him grew calm. Roe built the bell around that voice, and Tobin has been wired into it since.

---

## 4. Plot

**Act I: the missed bell (M1 to M3).** Relay 14 fails. Ansa, sent to fix it, stands in a silent dusk for the first time in nine years and remembers Tobin. A voice called Wick tells her not to repair the relay. The Provosts arrive to "correct" her. She escapes through the flooded metro, meets Dov, and wrecks the foundry that casts new bells.

**Act II: the ledgers (M4 to M6).** Ilke has a ledger with the Merrow dead. Ansa finds her camp burned and Ilke taken. In Fort Calder she frees her.
> **Twist 1:** Tobin's name is already in the ledger, three times, in Ansa's own handwriting. She has remembered before, and been corrected before.

In Ward Zero she looks for whoever ordered it.
> **Twist 2:** *Patient One* is Ansa Reik. The first person ever rung was a volunteer. She signed the form herself.

**Act III: the bridge and the bell (M7 to M8).** To know why, she goes back to Merrow.
> **Twist 3:** The charges on the bridge were hers. She was told it was an armoured column. She counted from ten and turned the key, and her brother was on the bridge.

Dov hears it over the open radio. After a silence he says he will still be at the extraction point.

In the mountain under the Great Bell she faces Roe, and the bell's heart.
> **Twist 4:** Wick is Tobin. The bell is made of him, and it keeps him alive.

### Endings (player's choice)

- **Silence the bell.** Ansa and Tobin count down from ten together. The valley wakes up weeping. It does not go back to war: people stand on both banks of the Sarn and read names across the water. Ansa reads hers first, then says what she did.
- **Let it ring.** Tobin lives, and so does the peace. Ansa takes off the ear-guard and listens. In the last scene she climbs Relay 14 with her tool bag. She has a feeling she forgot something. The bell rings, and it passes.

---

## 5. Missions

Every mission has a narrated cinematic introduction, a run of objectives with checkpoints, in-mission dialogue, name tags to find, a closing scene and a debrief with upgrades.

| # | Mission | Environment and light | Enemies | What is different | New weapon |
| --- | --- | --- | --- | --- | --- |
| 1 | **Dusk Shift** | Orsholt, abandoned city quarter. Rain at dusk | Provosts | Teaches movement, combat and interaction; first holdout | Kestrel 9 pistol, Rook 45 SMG |
| 2 | **The Drowned Line** | Flooded metro and pump station. Dark; torch needed | Ashcoats | Close quarters in the dark; restore the pumps | Drover 12 shotgun |
| 3 | **The Casting Floor** | Bell foundry, industrial. Night, molten bronze | Provosts, heavies | Sabotage in any order. **Boss: Eke** | HR-4 rifle |
| 4 | **Ledger Wood** | Pine forest and burned camp. Dawn fog | Ashcoats, snipers | Long sightlines, stealth, exploration | Long Merrow sniper rifle |
| 5 | **Fort Calder** | Mountain military base. Snow, daylight | Provosts, leaders | Break in, free Ilke, hold the yard | C7 burst rifle |
| 6 | **Ward Zero** | Underground research lab. Clinical white | Choir | Investigation, then an ambush. **Boss: Lorne** | Toller .50 hand cannon |
| 7 | **Merrow** | Ruined river bridge. Ash-grey noon | Choir and Provosts | Long bridge assault, then a timed escape | none |
| 8 | **The Great Bell** | Concord headquarters in the mountain. Night | All Concord forces | Final assault. **Boss: Roe.** Final choice | none |

---

## 6. Systems

### Player
Walk 4.3 m/s, sprint 6.8, crouch 2.2. Coyote time and jump buffering; automatic step-up. 100 health that regenerates only up to the current third, plus armour that absorbs 65% of damage. Fixed 120 Hz movement with interpolated rendering. Torch, frag grenades, and a rifle-butt strike. On Story and Standard a retry assist lowers damage after repeated deaths at one checkpoint.

### Weapons (data-driven, `WeaponDef` table)

Eight types with two weapons each. Keys 1 to 8 and the weapon wheel follow the types.

| Weapon | Class | Dmg | RPM | Mag | Character |
| --- | --- | --- | --- | --- | --- |
| Kestrel 9 | Pistol | 26 | 400 semi | 15 | Accurate, fast to draw |
| Toller .50 | Heavy pistol | 74 | 150 semi | 7 | Huge kick, pierces armour |
| Rook 45 | SMG | 19 | 850 auto | 32 | Climbs right; best moving |
| HR-4 | Assault rifle | 27 | 640 auto | 30 | Predictable S-shaped recoil |
| C7 Concord | Burst rifle | 31 | 3-round burst | 27 | Tight bursts, slow cadence |
| Drover 12 | Shotgun | 13 x 9 | 75 pump | 8 | Shell-by-shell reload |
| Long Merrow | Sniper | 150 | 45 bolt | 5 | Scope with sway; one-shots infantry to the head |
| Wasp SD | Silenced SMG | 23 | 720 auto | 30 | Heard only close by |
| Magpie | Automatic shotgun | 9 x 9 | 230 auto | 12 | Room clearing, wide spread |
| Sarn DMR | Marksman rifle | 66 | 280 semi | 12 | Scoped follow-up shots |
| Harrow | Belt-fed machine gun | 30 | 620 auto | 100 | Heavy; slows movement; long reload |
| Kiln | Flamethrower | 7 per tick + burning | 900 stream | 120 | Short range; sets enemies and ground alight |
| Thumper | Grenade launcher | 150 blast | 85 semi | 6 | Arcing shells, loaded one by one |
| Toll | Rocket launcher | 420 blast | single | 1 | Straight, large blast |
| Quill | Crossbow | 185 | single | 1 | Silent; bolts stick and can be recovered |
| Choir Lance | Beam | 230 | 70 charged | 8 | Hold to charge; pierces a line of enemies |

### HUD
Rotating minimap (32 m; enemies only within 18 m), compass, objective marker, segmented health and armour, ammunition with weapon icon, kill feed, damage direction, grenade warning, boss bar, and a weapon wheel that slows time to 18 %.

### Enemy AI
Finite state machine per enemy plus a shared **squad blackboard**.

`Patrol -> Investigate -> Combat { TakeCover, Peek, Advance, Flank, Suppress } -> Search -> Patrol`, with `Retreat`, `EvadeGrenade`, `Stagger` and `Dead`.

- **Senses:** vision cone with a detection meter that depends on distance, stance, torch and fog. Hearing uses noise events: shots, footsteps, impacts, explosions.
- **Cover:** candidate cells are generated from the navigation grid and scored on protection, range, angle and crowding.
- **Squad:** limited attack tokens, one or two flankers, others suppress. A living leader enables flanking and grenades. Killing him lowers morale and can cause a retreat.
- **Archetypes:** infantry, heavy, sniper (visible glint before firing; they aim in turn), leader, elite, and bosses.

### Bosses
- **Eke:** rotary gun and a ground slam. Armoured, but the furnace pack on his back glows and is exposed after a slam. Calls reinforcements at 60% and 30%.
- **Lorne:** relocates between perches in smoke, with a warning glint before each shot. Rushes with an SMG when cornered.
- **Roe:** the Bellwright frame. Shielded until the resonator bells around the arena are broken. Emits shockwave rings that must be jumped.

### Progression
Each completed mission gives 2 points and every 3 name tags give 1. Upgrades: Vitality, Plating, Steady Hands, Quick Hands, Deep Pockets, Light Step (3 ranks each).

---

## 7. Technical architecture

```
main.cpp            command line, starts Game
Game                state machine, main loop, owns every system
|- Settings, SaveSystem      readable key=value files, atomic writes
|- Renderer                  HDR frame: shadow, scene, bounced light, volumetrics, temporal AA, bloom, grade
|  |- TextureFactory         loads scanned materials; generates any that are missing
|  |- ScanLibrary            scanned props and gun models (.cmdl), distant versions
|  |- MeshBuilder            all geometry, batched
|  '- Particles              pooled particles, decals, tracers, weather
|- AudioManager, Synth       every sound synthesised at start-up; spatial playback
|- LevelManager              builds a level from a mission script
|  |- LevelBuilder           reusable components: buildings, rooms, trees, props
|  |- levels/Mission01..08   layout, encounters, objectives (data)
|  |- Physics                AABB world in a uniform grid, height field, raycasts
|  '- NavGrid                walkability, A*, cover generation
|- MissionManager            objectives, triggers, events, checkpoints
|- Player, CameraController, Weapon, WeaponModels
|- EnemyManager, EnemyAI, CharacterModel (skinned, IK, verlet ragdoll)
|- UIManager, Hud            menus, subtitles; minimap, wheel, combat HUD
'- Autopilot                 plays missions unattended, for testing
```

**Decisions that hold for the whole project**

- **Only free, open assets, each with a fallback.** Surface textures and some props are Poly Haven scans (CC0); fonts are SIL OFL. Everything else, including all audio, is generated in code. The game still runs without any of the files.
- **Fixed-step simulation (120 Hz player, 60 Hz AI), variable-rate rendering.**
- **Levels are data after building.** Missions are lists of objectives and events, not callbacks, so a save can be restored by replaying events.
- **Static lights are shadowed.** At load, rays are traced on the CPU into an octahedral distance atlas that the shader samples.
- **Every mission must be finishable by the autopilot.** That is the regression test.

**Performance budget (1080p, RTX 3050): 16.6 ms.** Static geometry is merged by material and 24 m cell, then frustum-culled. Particles, decals and enemies are pooled.

## 8. Progress checklist

See `docs/PROGRESS.md`.
