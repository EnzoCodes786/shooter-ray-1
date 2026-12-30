// ScanLibrary.h - photo-scanned models (assets/models). Every user keeps a procedural fallback for a missing file.
#pragma once
#include "Renderer.h"
#include "TextureFactory.h"
#include <functional>
#include <map>

struct ScanModel {
    struct Part { std::string name; int tex = 0; Mesh mesh{}, far{}; bool hasFar = false; BoundingBox box{}; };
    std::vector<Part> parts; std::vector<SurfaceTex> tex; BoundingBox box{};
    // Draws the parts whose name starts with the given text, or ends with it after a leading star (all when empty).
    void Submit(Renderer& r, const Matrix& xf, const char* only = "", bool view = false, bool movable = true, Vector3 tint = {1, 1, 1}, bool shadow = true) const;
    BoundingBox Box(const char* only) const;
};
class ScanLibrary {
public:
    void Load(bool half);                      // half: textures at half size, for the Low preset
    void Unload();
    const ScanModel* Get(const char* name) const { auto i = models.find(name); return i == models.end() ? nullptr : &i->second; }
    int Count() const { return (int)models.size(); }
private:
    std::map<std::string, ScanModel> models;
};
ScanLibrary& Scans();
void LoadParallel(int n, const std::function<void(int)>& f); // runs f(0..n-1) on worker threads
Texture2D UploadSurface(Image& img);                         // mipmapped, anisotropic; frees the image
Image LoadSurfaceImage(const std::string& path, bool half);  // RGBA8, or an empty image
