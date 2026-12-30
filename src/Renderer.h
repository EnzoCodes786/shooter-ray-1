// Renderer.h - HDR frame: shadow cascades, forward PBR, bounced light and occlusion, volumetrics, temporal anti-aliasing, bloom, grading.
#pragma once
#include "Core.h"
#include "MeshBuilder.h"
#include <functional>
#include <unordered_map>

enum class Weather { None, Rain, Snow, Ash, Embers, Drips, Motes };

// Everything that defines the mood of a level. Colours are linear and may exceed 1.
struct Environment {
    Vector3 sunDir{0.4f, 0.6f, 0.3f}, sunCol{1, 1, 1};
    Vector3 ambSky{0.2f, 0.22f, 0.26f}, ambGround{0.08f, 0.08f, 0.08f};
    Vector3 skyTop{0.1f, 0.16f, 0.3f}, skyHorizon{0.4f, 0.4f, 0.45f};
    Vector3 fogCol{0.3f, 0.32f, 0.36f};
    float fogDensity = 0.012f, fogFalloff = 0.06f, fogBase = 0, volumetric = 1;
    float clouds = 0.5f, stars = 0, ridge = 0.16f;
    float wet = 0, snow = 0;
    float exposure = 1, contrast = 1.06f, saturation = 1, bloom = 0.09f;
    Vector3 tint{1, 1, 1};
    Weather weather = Weather::None;
    struct Roof { Vector4 area; float top; }; // x0, z0, x1, z1: snow does not settle below these
    std::vector<Roof> roofs;
};

struct PointLight {
    Vector3 pos{}; float range = 10;
    Vector3 col{1, 1, 1};
    int tile = -1; // slot in the occlusion atlas, -1 = casts no shadow
};

struct SurfaceTex;
struct DrawItem {
    const Mesh* mesh = nullptr; const Mesh* far = nullptr; // far: simplified, for shadows and distance
    const SurfaceTex* scan = nullptr;                       // photo-scanned model: own textures, metalness per pixel
    Mat mat = M_PLAIN;
    Matrix xf{};
    const Matrix* bones = nullptr;
    int boneCount = 0;
    BoundingBox box{};       // world space, for culling
    bool foliage = false;
    bool movable = false;    // no snow or puddles on things that move
    bool castsShadow = true;
    float glow = 1;
    Vector3 tint{1, 1, 1};
    unsigned texOverride = 0; // replaces the albedo texture (signs)
};

struct PostFx { float damage = 0, lowHealth = 0, chroma = 0, flash = 0; };
struct Torch { Vector3 pos{}, dir{0, 0, -1}; float on = 0; };

struct QualityPreset {
    int level;           // 0 low, 1 medium, 2 high, 3 ultra
    float scale;
    int shadowSize, lights, volSteps;
    bool ssao, fxaa, reflections, farShadows;
    bool taa, gi;        // temporal anti-aliasing; bounced light with occlusion (replaces ssao)
};

// Thin wrapper that caches uniform locations by name.
class Program {
public:
    Shader sh{};
    void Load(const char* vs, const char* fs);
    void Unload() { if (sh.id) UnloadShader(sh); sh = {}; loc.clear(); }
    int Loc(const char* n);
    void F(const char* n, float v), I(const char* n, int v), V2(const char* n, Vector2 v), V3f(const char* n, Vector3 v), V4(const char* n, Vector4 v);
    void V4v(const char* n, const Vector4* v, int c), M(const char* n, const Matrix& m), Mv(const char* n, const Matrix* m, int c);
    void Tex(const char* n, int slot, unsigned id);
private:
    std::unordered_map<std::string, int> loc;
};

class TextureFactory;
class Particles;

class Renderer {
public:
    bool Init(TextureFactory* tex);
    void Shutdown();
    bool dense = false, builtDense = false; // set before Resize for levels full of leaves
    void Resize(int w, int h, int quality); // output size and preset
    float adapt = 1; int save = 0;          // set by Game to hold the frame rate: size of the 3D picture, and effects given up (0..2)
    double GpuTime() const { return gpuMs; } // milliseconds of a recent frame, 0 when the driver cannot tell
    static std::string GpuName();
    void Cut() { havePrev = false; histOn = false; } // the view jumped: forget earlier frames
    void SetOcclusionAtlas(const std::vector<float>& data); // 512x512 distances

    // --- per frame ---
    void Begin(const Camera3D& cam, const Environment& env, float time);
    void Submit(const DrawItem& d) { items.push_back(d); }
    void SubmitView(const DrawItem& d) { viewItems.push_back(d); } // first-person weapon
    void AddLight(const PointLight& l) { lights.push_back(l); }
    void Render(Particles& fx, const Torch& torch, const PostFx& post, float viewFov, unsigned targetFbo);

    struct Stats { int drawn = 0, culled = 0, shadow = 0, lights = 0; } stats;
    int Width() const { return outW; }
    int Height() const { return outH; }
    const QualityPreset& Quality() const { return q; }
    bool Visible(const BoundingBox& b) const;
    // Side view of a model on a transparent background, for the HUD.
    RenderTexture2D Icon(int w, int h, const std::function<void()>& submit, Vector3 centre, float width);

private:
    struct Target { unsigned fbo = 0, tex = 0, depth = 0; int w = 0, h = 0; };
    Target MakeTarget(int w, int h, bool hdr, bool depth, bool linear = true);
    void Free(Target& t);
    void Bind(const Target& t);
    void Pass(Program& p, const Target* dst, unsigned fbo = 0); // full-screen draw
    void ShadowPass();
    void DrawList(std::vector<DrawItem>& list, Program& p, bool shadow);
    void SetScene(Program& p);
    void SetLights(Program& p, const Torch& t);
    void PickLights();

    TextureFactory* tex = nullptr;
    Material mats[M_COUNT]{}, depthMat{};
    Program lit, depth, sky, particle, ssao, blur, volume, down, up, composite, fxaa, gi, giFilter, taa;
    Target scene[2], aoRaw, aoBlur, vol, volBlur, ldr, bloom[6], shadow[2], giRaw, giHist[2], hist[2];
    int cur = 0;
    unsigned octTex = 0, whiteTex = 0, blackTex = 0;
    QualityPreset q{};
    int outW = 0, outH = 0;
    float builtAdapt = 1; int builtSave = 0, builtQuality = -1, hcur = 0; bool histOn = false; float smallest = 0;
    unsigned query[4]{}, frame = 0; bool asked[4]{}; double gpuMs = 0; void TimerBegin(); void TimerEnd();
    Vector2 jitter{}; Matrix jproj{};

    Camera3D cam{};
    Environment env;
    float time = 0;
    Matrix view{}, proj{}, vp{}, invVP{}, prevVP{}, shadowMat[2]{};
    bool havePrev = false; unsigned tick = 0;
    Vector4 planes[6]{};
    std::vector<DrawItem> items, viewItems;
    std::vector<PointLight> lights;
    Vector4 lp[24]{}, lc[24]{};
    int lightCount = 0;
};
