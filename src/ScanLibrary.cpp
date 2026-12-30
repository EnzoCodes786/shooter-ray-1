#include "ScanLibrary.h"
#include <atomic>
#include <cstring>
#include <thread>
#include <unordered_map>

ScanLibrary& Scans() { static ScanLibrary s; return s; }

void LoadParallel(int n, const std::function<void(int)>& f) {
    std::atomic<int> next{0}; std::vector<std::thread> pool; int t = std::clamp((int)std::thread::hardware_concurrency() - 1, 1, 12);
    for (int i = 0; i < t; i++) pool.emplace_back([&] { for (int k; (k = next++) < n;) f(k); });
    for (auto& p : pool) p.join();
}
Image LoadSurfaceImage(const std::string& path, bool half) {
    if (!FileExists(path.c_str())) return {};
    Image i = LoadImage(path.c_str()); if (!i.data) return {};
    if (i.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) ImageFormat(&i, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    if (half && i.width >= 1024) { // 2x2 box filter; all four channels are data, so no alpha weighting
        int w = i.width / 2, h = i.height / 2; auto* s = (unsigned char*)i.data; auto* d = (unsigned char*)MemAlloc(w * h * 4);
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) for (int c = 0; c < 4; c++) { int a = (y * 2 * i.width + x * 2) * 4 + c; d[(y * w + x) * 4 + c] = (unsigned char)((s[a] + s[a + 4] + s[a + i.width * 4] + s[a + i.width * 4 + 4] + 2) / 4); }
        MemFree(i.data); i.data = d; i.width = w; i.height = h;
    }
    return i;
}
Texture2D UploadSurface(Image& img) {
    Texture2D t = LoadTextureFromImage(img); UnloadImage(img); img = {};
    GenTextureMipmaps(&t); SetTextureFilter(t, TEXTURE_FILTER_TRILINEAR); SetTextureFilter(t, TEXTURE_FILTER_ANISOTROPIC_16X); SetTextureWrap(t, TEXTURE_WRAP_REPEAT);
    return t;
}

namespace {
struct Raw { std::string name; int tex; std::vector<float> v; }; // position, normal, uv per vertex
struct File { std::string name; std::vector<Raw> parts; std::vector<Image> img; bool ok = false; };

MeshData Convert(const std::vector<float>& v) {
    MeshData d; size_t n = v.size() / 8; d.pos.reserve(n * 3); d.nrm.reserve(n * 3); d.uv.reserve(n * 2); d.uv2.reserve(n * 2);
    for (size_t i = 0; i < n; i++) { const float* p = &v[i * 8]; d.pos.insert(d.pos.end(), p, p + 3); d.nrm.insert(d.nrm.end(), p + 3, p + 6); d.uv.insert(d.uv.end(), p + 6, p + 8); d.uv2.insert(d.uv2.end(), {0.0f, 0.99f}); }
    d.col.assign(n * 4, 255); return d;
}
// Distant version: vertices are merged on a grid and triangles that collapse are dropped.
std::vector<float> Simplify(const std::vector<float>& v, const BoundingBox& b, int grid) {
    Vector3 s = b.max - b.min; float cell = std::max({s.x, s.y, s.z}) / grid; std::unordered_map<int, std::pair<Vector3, int>> sum; size_t n = v.size() / 8; std::vector<int> key(n);
    for (size_t i = 0; i < n; i++) { Vector3 p{v[i * 8], v[i * 8 + 1], v[i * 8 + 2]}; int x = (int)((p.x - b.min.x) / cell), y = (int)((p.y - b.min.y) / cell), z = (int)((p.z - b.min.z) / cell); key[i] = x + y * 256 + z * 65536; auto& e = sum[key[i]]; e.first = e.first + p; e.second++; }
    std::vector<float> o;
    for (size_t t = 0; t + 2 < n; t += 3) {
        if (key[t] == key[t + 1] || key[t] == key[t + 2] || key[t + 1] == key[t + 2]) continue;
        for (int k = 0; k < 3; k++) { size_t i = t + k; auto& e = sum[key[i]]; Vector3 p = e.first * (1.0f / e.second); o.insert(o.end(), {p.x, p.y, p.z}); o.insert(o.end(), v.begin() + i * 8 + 3, v.begin() + i * 8 + 8); }
    }
    return o;
}
bool Read(const std::string& path, File& f) {
    int size = 0; unsigned char* d = LoadFileData(path.c_str(), &size); if (!d) return false;
    size_t at = 4; auto i32 = [&] { int r = 0; if (at + 4 <= (size_t)size) memcpy(&r, d + at, 4); at += 4; return r; };
    bool ok = size > 12 && !memcmp(d, "CMDL", 4); int mats = ok ? i32() : 0, parts = ok ? i32() : 0; ok = ok && mats > 0 && mats < 16 && parts > 0 && parts < 256;
    for (int k = 0; ok && k < parts; k++) {
        if (at + 56 > (size_t)size) { ok = false; break; }
        Raw r; r.name = std::string((char*)d + at, strnlen((char*)d + at, 48)); at += 48; r.tex = i32(); int n = i32();
        if (n < 3 || n % 3 || at + (size_t)n * 32 > (size_t)size || r.tex < 0 || r.tex >= mats) { ok = false; break; }
        r.v.resize((size_t)n * 8); memcpy(r.v.data(), d + at, (size_t)n * 32); at += (size_t)n * 32; f.parts.push_back(std::move(r));
    }
    f.img.resize(ok ? mats * 2 : 0); UnloadFileData(d); return ok;
}
}
void ScanLibrary::Load(bool half) {
    std::string dir = Paths::Asset("models"); if (!DirectoryExists(dir.c_str())) { TraceLog(LOG_WARNING, "SCAN: assets/models missing, using built-in shapes"); return; }
    FilePathList l = LoadDirectoryFilesEx(dir.c_str(), ".cmdl", false); std::vector<File> files(l.count);
    for (unsigned i = 0; i < l.count; i++) { files[i].name = GetFileNameWithoutExt(l.paths[i]); files[i].ok = Read(l.paths[i], files[i]); }
    UnloadDirectoryFiles(l);
    std::vector<std::pair<int, int>> jobs; for (int i = 0; i < (int)files.size(); i++) for (int k = 0; k < (int)files[i].img.size(); k++) jobs.push_back({i, k});
    LoadParallel((int)jobs.size(), [&](int j) { auto [i, k] = jobs[j]; files[i].img[k] = LoadSurfaceImage(dir + "/" + files[i].name + "_" + std::to_string(k / 2) + (k % 2 ? "_n.png" : "_a.png"), half); });
    for (auto& f : files) {
        for (auto& i : f.img) if (!i.data) f.ok = false;
        if (!f.ok) { TraceLog(LOG_WARNING, "SCAN: %s is damaged or incomplete, using the built-in shape", f.name.c_str()); for (auto& i : f.img) if (i.data) UnloadImage(i); continue; }
        ScanModel& m = models[f.name]; m.box = {{1e9f, 1e9f, 1e9f}, {-1e9f, -1e9f, -1e9f}};
        for (size_t k = 0; k < f.img.size(); k += 2) { SurfaceTex t; t.albedo = UploadSurface(f.img[k]); t.normal = UploadSurface(f.img[k + 1]); m.tex.push_back(t); }
        for (auto& r : f.parts) {
            ScanModel::Part p; p.name = r.name; p.tex = r.tex; MeshData d = Convert(r.v); p.box = d.Bounds(); p.mesh = d.Upload(); m.box.min = Vector3Min(m.box.min, p.box.min); m.box.max = Vector3Max(m.box.max, p.box.max);
            if (r.v.size() / 24 > 3500) { auto s = Simplify(r.v, p.box, 20); if (s.size() > 24 * 100) { p.far = Convert(s).Upload(); p.hasFar = true; } }
            m.parts.push_back(std::move(p));
        }
    }
    TraceLog(LOG_INFO, "SCAN: %d models", Count());
}
void ScanLibrary::Unload() { for (auto& [n, m] : models) { for (auto& p : m.parts) { UnloadMesh(p.mesh); if (p.hasFar) UnloadMesh(p.far); } for (auto& t : m.tex) { UnloadTexture(t.albedo); UnloadTexture(t.normal); } } models.clear(); }

BoundingBox TransformBox(const BoundingBox& b, const Matrix& m);
static bool Match(const std::string& n, const char* only) { size_t l = strlen(only); if (!l) return true; if (only[0] == '=') return n == only + 1; if (only[0] == '*') return n.size() >= l - 1 && !n.compare(n.size() - l + 1, l - 1, only + 1); return !n.compare(0, l, only); }
void ScanModel::Submit(Renderer& r, const Matrix& xf, const char* only, bool view, bool movable, Vector3 tint, bool shadow) const {
    for (auto& p : parts) {
        if (!Match(p.name, only)) continue;
        DrawItem d; d.mesh = &p.mesh; d.far = p.hasFar ? &p.far : nullptr; d.scan = &tex[p.tex]; d.xf = xf; d.box = TransformBox(p.box, xf); d.movable = movable; d.tint = tint; d.castsShadow = shadow;
        if (view) r.SubmitView(d); else r.Submit(d);
    }
}
BoundingBox ScanModel::Box(const char* only) const { BoundingBox b{{1e9f, 1e9f, 1e9f}, {-1e9f, -1e9f, -1e9f}}; for (auto& p : parts) if (Match(p.name, only)) { b.min = Vector3Min(b.min, p.box.min); b.max = Vector3Max(b.max, p.box.max); } return b.min.x > b.max.x ? box : b; }
