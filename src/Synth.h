// Synth.h - generates every sound in the game as sample buffers. No audio files are used.
#pragma once
#include "Core.h"

enum Sfx {
    SFX_PISTOL, SFX_HEAVY, SFX_SMG, SFX_RIFLE, SFX_BURST, SFX_SHOTGUN, SFX_SNIPER, SFX_FAR, SFX_ROTARY,
    SFX_MAG_OUT, SFX_MAG_IN, SFX_BOLT, SFX_PUMP, SFX_SHELL, SFX_DRY, SFX_SWITCH,
    SFX_STEP_STONE, SFX_STEP_STONE2, SFX_STEP_METAL, SFX_STEP_METAL2, SFX_STEP_DIRT, SFX_STEP_DIRT2, SFX_STEP_SNOW, SFX_STEP_SNOW2, SFX_STEP_WATER, SFX_STEP_WATER2,
    SFX_LAND, SFX_HURT, SFX_HIT, SFX_KILL, SFX_ARMOR, SFX_IMPACT, SFX_IMPACT_METAL, SFX_WHIZ,
    SFX_EXPLOSION, SFX_PIN, SFX_BOUNCE, SFX_PICKUP, SFX_HEAL, SFX_NAMETAG,
    SFX_UI_MOVE, SFX_UI_OK, SFX_UI_BACK, SFX_OBJECTIVE, SFX_CHECKPOINT,
    SFX_BELL, SFX_BELL_GREAT, SFX_DOOR, SFX_ALARM, SFX_USE, SFX_HEART, SFX_SHOCK, SFX_GLINT, SFX_SMOKE, SFX_CRUMBLE, SFX_MELEE, SFX_BREAK,
    SFX_SUPPRESSED, SFX_AUTOSHOT, SFX_DMR, SFX_LMG, SFX_FLAME, SFX_THUMP, SFX_ROCKET, SFX_CROSSBOW, SFX_LANCE, SFX_CHARGE, SFX_WHEEL,
    SFX_COUNT
};
enum VoiceKind { VOICE_WOMAN, VOICE_MAN, VOICE_DEEP, VOICE_GIRL, VOICE_CHOIR, VOICE_COUNT };
enum Ambience { AMB_NONE, AMB_RAIN, AMB_TUNNEL, AMB_FOUNDRY, AMB_FOREST, AMB_SNOW, AMB_LAB, AMB_RIVER, AMB_BELL };

namespace Synth {
constexpr int RATE = 44100, MUSIC_RATE = 32000;
using Buf = std::vector<float>;
Buf Effect(Sfx id);
Buf Syllable(VoiceKind v, int index, bool radio);          // short voiced fragment, chained into speech
Buf AmbienceLoop(Ambience a);                              // stereo interleaved, seamless
Buf MusicLoop(int theme, bool combat);                     // stereo interleaved, seamless
std::vector<unsigned char> ToWav(const Buf& b, int rate, int channels);
}
