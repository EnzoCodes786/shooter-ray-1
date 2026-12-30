#include "AudioManager.h"
#include "Particles.h"
#include "Level.h"
#include <atomic>
#include <cstring>
#include <thread>

static Sound ToSound(const Synth::Buf& b) {
    Wave w{}; w.frameCount = (unsigned)b.size(); w.sampleRate = Synth::RATE; w.sampleSize = 16; w.channels = 1;
    std::vector<int16_t> d(b.size());
    for (size_t i = 0; i < b.size(); i++) d[i] = (int16_t)(std::clamp(b[i], -1.0f, 1.0f) * 32000);
    w.data = d.data();
    return LoadSoundFromWave(w); // copies the samples
}
void AudioManager::Init(bool mute) {
    silent = mute;
    if (!silent) InitAudioDevice();
    ready = !silent && IsAudioDeviceReady();
    if (!ready && !silent) TraceLog(LOG_WARNING, "AUDIO: no output device, continuing without sound");
}
void AudioManager::GenerateAll() {
    if (!ready) return;
    const int syls = VOICE_COUNT * 16, total = SFX_COUNT + syls;
    std::atomic<int> next{0};
    auto work = [&] { for (int i; (i = next++) < total;) {
        if (i < SFX_COUNT) raw[i] = Synth::Effect((Sfx)i);
        else { int k = i - SFX_COUNT; rawSyl[k / 16][(k / 2) % 8][k & 1] = Synth::Syllable((VoiceKind)(k / 16), (k / 2) % 8, k & 1); }
    } };
    std::vector<std::thread> p;
    for (int i = 0; i < std::max(1, (int)std::thread::hardware_concurrency() - 1); i++) p.emplace_back(work);
    for (auto& t : p) t.join();
}
void AudioManager::UploadAll() {
    if (!ready) return;
    for (int i = 0; i < SFX_COUNT; i++) {
        bank[i].s[0] = ToSound(raw[i]); raw[i] = {};
        for (int k = 1; k < kVoices; k++) bank[i].s[k] = LoadSoundAlias(bank[i].s[0]);
    }
    for (int v = 0; v < VOICE_COUNT; v++) for (int i = 0; i < 8; i++) for (int r = 0; r < 2; r++) { syl[v][i][r] = ToSound(rawSyl[v][i][r]); rawSyl[v][i][r] = {}; }
}
void AudioManager::Shutdown() {
    if (!ready) return;
    StopLevel();
    for (auto& b : bank) if (b.s[0].frameCount) { for (int k = 1; k < kVoices; k++) UnloadSoundAlias(b.s[k]); UnloadSound(b.s[0]); }
    for (auto& v : syl) for (auto& i : v) for (auto& s : i) if (s.frameCount) UnloadSound(s);
    CloseAudioDevice();
    ready = false;
}
void AudioManager::Emit(Sfx s, float vol, float pan, float pitch) {
    if (!ready || vol < 0.004f) return;
    Bank& b = bank[s]; Sound& v = b.s[b.next];
    b.next = (b.next + 1) % kVoices;
    if (!v.frameCount) return;
    StopSound(v);
    SetSoundVolume(v, Sat(vol) * vSfx * vMaster); SetSoundPitch(v, pitch); SetSoundPan(v, pan);
    PlaySound(v);
}
void AudioManager::Play(Sfx s, float vol, float pitch) { Emit(s, vol, 0.5f, pitch); }
float AudioManager::Pan(Vector3 p) const {
    Vector3 d = Norm(Flat(p - ear)), r{-earFwd.z, 0, earFwd.x};
    return 0.5f - 0.36f * Dot(d, Norm(r)) * Sat(Dist(p, ear) / 2.0f); // raylib: 1 = left
}
void AudioManager::PlayAt(Sfx s, Vector3 p, float vol, float range, float pitch, float occ) {
    float d = Dist(p, ear); if (d > range) return;
    float a = 1 - d / range;
    Emit(s, vol * a * a * (1 - 0.55f * occ), Pan(p), pitch * (1 - 0.06f * occ));
}
void AudioManager::Footstep(int surf, Vector3 p, float vol, bool own) {
    static const Sfx t[8] = {SFX_STEP_STONE, SFX_STEP_METAL, SFX_STEP_DIRT, SFX_STEP_DIRT, SFX_STEP_SNOW, SFX_STEP_DIRT, SFX_STEP_WATER, SFX_STEP_STONE};
    Sfx s = (Sfx)(t[surf & 7] + GRng().I(0, 1)); float pt = GRng().R(0.92f, 1.08f);
    if (own) Play(s, vol, pt); else PlayAt(s, p, vol, 26, pt);
}
static VoiceKind VoiceOf(int sp) {
    switch ((Speaker)sp) {
    case Speaker::Ansa: case Speaker::Lorne: return VOICE_WOMAN;
    case Speaker::Ilke: return VOICE_GIRL;
    case Speaker::Dov: case Speaker::Eke: case Speaker::Ashcoat: return VOICE_DEEP;
    case Speaker::Narrator: return VOICE_CHOIR;
    default: return VOICE_MAN;
    }
}
void AudioManager::Speak(int sp, const std::string& text, bool radio) {
    speech.clear();
    if (!ready || (Speaker)sp == Speaker::Narrator) return;
    // Roughly one fragment per vowel group, with pauses at punctuation. The words are in the subtitles.
    float t = clock + 0.05f; uint32_t h = 2166136261u; bool vowel = false; VoiceKind v = VoiceOf(sp);
    for (char c : text) {
        h = (h ^ (unsigned char)c) * 16777619u;
        bool vw = strchr("aeiouyAEIOUY", c) != nullptr;
        if (vw && !vowel) { speech.push_back({v, (int)(h >> 9) % 8, radio, t, 0.42f, 0.5f}); t += 0.145f + ((h >> 4) % 30) * 0.001f; }
        vowel = vw;
        if (c == '.' || c == '?' || c == '!') t += 0.3f; else if (c == ',' || c == ':') t += 0.16f; else if (c == ' ') t += 0.025f;
    }
}
void AudioManager::Bark(int sp, Vector3 p) {
    float d = Dist(p, ear); if (!ready || d > 45 || speech.size() > 14) return;
    float a = 1 - d / 45, t = clock; int n = GRng().I(2, 4); VoiceKind v = sp == (int)Speaker::Lorne ? VOICE_CHOIR : VoiceOf(sp);
    for (int i = 0; i < n; i++) { speech.push_back({v, GRng().I(0, 7), true, t, 0.7f * a * a, Pan(p)}); t += 0.13f; }
}
void AudioManager::PrepareLevel(int theme, Ambience a) {
    if (!ready) return;
    std::thread t1([&] { wCalm = Synth::ToWav(Synth::MusicLoop(theme, false), Synth::MUSIC_RATE, 2); });
    std::thread t2([&] { wCombat = Synth::ToWav(Synth::MusicLoop(theme, true), Synth::MUSIC_RATE, 2); });
    wAmb = Synth::ToWav(Synth::AmbienceLoop(a), Synth::MUSIC_RATE, 2);
    t1.join(); t2.join();
}
void AudioManager::StartLevel() {
    if (!ready || wCalm.empty()) return;
    calm = LoadMusicStreamFromMemory(".wav", wCalm.data(), (int)wCalm.size());
    combat = LoadMusicStreamFromMemory(".wav", wCombat.data(), (int)wCombat.size());
    amb = LoadMusicStreamFromMemory(".wav", wAmb.data(), (int)wAmb.size());
    calm.looping = combat.looping = amb.looping = true;
    for (Music* m : {&calm, &combat, &amb}) { SetMusicVolume(*m, 0); PlayMusicStream(*m); }
    playing = true; fade = 0; mix = 0;
}
void AudioManager::StopLevel() {
    speech.clear();
    if (!playing) return;
    for (Music* m : {&calm, &combat, &amb}) { StopMusicStream(*m); UnloadMusicStream(*m); *m = {}; }
    playing = false;
}
void AudioManager::Update(float dt, float want, bool paused) {
    if (!ready) return;
    if (!paused) clock += dt;
    std::erase_if(speech, [&](const Pending& p) {
        if (p.at > clock || paused) return false;
        Sound& s = syl[p.v][p.i][p.radio];
        StopSound(s); SetSoundVolume(s, p.vol * vSfx * vMaster); SetSoundPan(s, p.pan); PlaySound(s);
        return true;
    });
    if (!playing) return;
    fade = std::min(1.0f, fade + dt * 0.5f);
    mix = Approach(mix, want, dt * (want > mix ? 0.6f : 0.18f));
    float m = vMusic * vMaster * fade * (paused ? 0.35f : 1.0f) * (speech.empty() ? 1.0f : 0.6f);
    SetMusicVolume(calm, m * 0.75f * (1 - mix * 0.65f)); SetMusicVolume(combat, m * 0.7f * mix);
    SetMusicVolume(amb, vSfx * vMaster * fade * (paused ? 0.2f : 0.5f));
    UpdateMusicStream(calm); UpdateMusicStream(combat); UpdateMusicStream(amb);
}
