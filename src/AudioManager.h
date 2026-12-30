// AudioManager.h - playback: pooled effects with distance and panning, speech, layered music, ambience.
#pragma once
#include "Synth.h"
#include <deque>
#include <string>

class AudioManager {
public:
    void Init(bool silent);
    void GenerateAll();              // CPU synthesis, call from a loading screen
    void UploadAll();
    void Shutdown();
    void SetVolumes(float master, float music, float sfx) { vMaster = master; vMusic = music; vSfx = sfx; }

    void Play(Sfx s, float vol = 1, float pitch = 1);
    // occlusion 0..1 muffles by volume; range is the distance at which the sound is inaudible.
    void PlayAt(Sfx s, Vector3 pos, float vol = 1, float range = 50, float pitch = 1, float occlusion = 0);
    void Footstep(int surface, Vector3 pos, float vol, bool own);
    void Speak(int speaker, const std::string& text, bool radio);
    void Bark(int speaker, Vector3 pos);       // short enemy shout
    void StopSpeech() { speech.clear(); }

    void SetListener(Vector3 p, Vector3 fwd) { ear = p; earFwd = fwd; }
    void PrepareLevel(int theme, Ambience amb); // CPU synthesis, safe on a worker thread
    void StartLevel();                          // main thread
    void StopLevel();
    void Update(float dt, float combat, bool paused);
private:
    static const int kVoices = 5;
    struct Bank { Sound s[kVoices]{}; int next = 0; };
    Bank bank[SFX_COUNT];
    Synth::Buf raw[SFX_COUNT], rawSyl[VOICE_COUNT][8][2];
    Sound syl[VOICE_COUNT][8][2]{};
    struct Pending { VoiceKind v; int i; bool radio; float at, vol, pan; };
    std::deque<Pending> speech;
    std::vector<unsigned char> wCalm, wCombat, wAmb;
    Music calm{}, combat{}, amb{};
    bool ready = false, silent = false, playing = false;
    float vMaster = 0.8f, vMusic = 0.7f, vSfx = 0.9f, mix = 0, fade = 0, clock = 0;
    Vector3 ear{}, earFwd{0, 0, -1};
    void Emit(Sfx s, float vol, float pan, float pitch);
    float Pan(Vector3 p) const;
};
