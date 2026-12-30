// UIManager.h - fonts, menus, HUD, subtitles. Draws in 2D on top of the finished frame.
#pragma once
#include "SaveSystem.h"
#include "World.h"
#include "LevelManager.h"

enum class UiAction { None, NewGame, Continue, OpenMissions, OpenSettings, OpenCredits, Exit, Back, StartMission, Resume, Restart, SaveGame, MainMenu, NextMission, SettingsChanged, DisplayChanged, Upgrade, OpenShop, Difficulty };

class UIManager {
public:
    void Load(); void Unload();
    void Begin(int w, int h, bool mouse, float dt); // once per frame, before any screen
    UiAction MainMenu(const Profile& p, AudioManager& a);
    UiAction MissionSelect(const Profile& p, AudioManager& a, int& mission);
    UiAction SettingsMenu(Settings& s, AudioManager& a, bool inGame);
    UiAction Pause(AudioManager& a, bool canSave, const char* note, int difficulty, int points);
    UiAction Shop(AudioManager& a, int& points, int* owned);                  // buys at once; returns Back or Upgrade when something was bought
    int ChooseDifficulty(AudioManager& a, int current);                       // before a new game: 0..3, -1 nothing yet, -2 back
    Rectangle PowerTile(int i) const; void Powers(const World& w, float open); // the quick menu while playing
    UiAction Debrief(Profile& p, AudioManager& a, const World& w, int mission, int newNames, int totalNames, int& upgrade);
    UiAction Credits(AudioManager& a, float t);
    bool Confirm(AudioManager& a, const char* q, bool& yes); // true once answered
    void Loading(int mission, float t);
    void Hud(const World& w, const Settings& s, float wheel);  // wheel: how far the weapon wheel is open, 0..1
    void PrepareMap(const World& w);                            // renders the minimap; call outside any other render target
    void Wheel(const World& w, float open, int category, int pick, Vector2 aim);
    int enemiesOnMap = 0;
    void Note(const Interactable& n);
    void NameToast(const Interactable& n, float t);
    void Toast(const char* text, float alpha);
    void Cinematic(const char* text, float alpha, float bars, bool skippable);
    void Death(float t, const char* why);
    void TitleCard(const char* small, const char* big, float alpha);
    void Fade(float a, Color c = BLACK);
    void ResetFocus(int row = 0) { sel = row; }
    Font title{}, body{};
private:
    bool ownTitle = false, ownBody = false; float s = 1; int W = 0, H = 0; int sel = 0, count = 0; bool mouse = true, moved = false; float dt = 0, clock = 0; int hoverLast = -1;
    void Text(Font& f, const char* t, float x, float y, float size, Color c, int align = 0, float spacing = 0);
    float Wrap(Font& f, const std::string& t, float x, float y, float width, float size, Color c, int align = 0, bool draw = true);
    bool Item(const char* label, float x, float y, float w, AudioManager& a, bool enabled = true, const char* right = nullptr);
    RenderTexture2D map{}; Texture2D navTex{}; int navLevel = -1; float hpLag = 1, hpShow = 1, arShow = 0, bossLag = 1, iconT = 1; int iconFor = -1;
    void DrawMap(const World& w, float cx, float cy, float r); void Compass(const World& w, float cx, float y); void Icon(const World& w, int id, float cx, float cy, float width, Color c);
    int Adjust(float x, float y, float w); // -1/+1 when the focused row is changed sideways
    void Nav(int n, AudioManager& a); void Panel(float x, float y, float w, float h, float alpha = 0.78f);
    bool Hover(float x, float y, float w, float h) const;
};
