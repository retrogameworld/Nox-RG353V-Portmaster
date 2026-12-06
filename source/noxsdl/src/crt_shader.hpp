// (noxcore-arkos) CrtShader: the frame through a RetroArch GLSL shader preset (.glslp, or one .glsl) on
// SDL's OpenGL ES 2 renderer - Options' CRT Effect. The GPU renderer (Vulkan, Direct3D) has its own
// shaders and doesn't use this.
//
// RetroArch's legacy GLSL format: one file per pass with VERTEX / FRAGMENT sections, attributes
// VertexCoord / TexCoord, uniforms MVPMatrix, Texture, InputSize, TextureSize, OutputSize,
// FrameCount, FrameDirection, OrigTexture / OrigInputSize / OrigTextureSize, and #pragma parameter
// floats. A preset's passes with scale_type (source, viewport, absolute), scale(_x/_y) and
// filter_linear; its parameter values override the shaders' defaults.
#pragma once

#include <SDL3/SDL.h>

#include <filesystem>
#include <memory>
#include <string>

namespace noxsdl {

class CrtShader {
public:
    /// The preset (.glslp) or a single shader (.glsl) loaded and compiled on `renderer`'s context;
    /// nullptr (logged) when it isn't SDL's opengles2 renderer or anything fails.
    static std::unique_ptr<CrtShader> load(SDL_Renderer* renderer, const std::filesystem::path& preset);
    ~CrtShader();
    CrtShader(const CrtShader&) = delete;
    CrtShader& operator=(const CrtShader&) = delete;

    /// Draws `source` (a render-target texture of SDL's) through the passes onto the window's
    /// framebuffer at `viewport` (pixels from the top left, of an output `outputW` x `outputH`).
    /// Call with the renderer's target the window and its queue flushed; every GL state SDL keeps
    /// is put back. False when it couldn't (the caller then draws the frame plainly).
    /// `toTexture`: the renderer's target is one of SDL's textures (another effect reads it next), whose
    /// rows go top first - the picture is drawn the other way up from the window's.
    /// `which`: All the passes; Early, all but the last (into their own targets: nothing drawn on the
    /// renderer's target); Last, the last alone over what Early made (false if it hasn't). Bloom makes its
    /// glow from the world before the HUD and windows go over it (Early), and adds it at the frame's end (Last).
    enum class Passes { All, Early, Last };
    bool draw(SDL_Texture* source, const SDL_Rect& viewport, int outputW, int outputH, bool toTexture = false,
              Passes which = Passes::All);

    const std::string& name() const;
    /// The preset's strength times `s` (1: as written): its SCANLINES and MASK_DARK scaled (at most 1),
    /// its BRIGHTNESS' boost over 1 scaled the same.
    void setStrength(float s);
    /// The passes before the last run every `frames` draws only (1: each), the last pass each draw over
    /// what they made last: for Bloom, whose glow is worked out at 30 a second and added over every frame.
    void setRefreshEvery(int frames);

    struct Impl;

private:
    explicit CrtShader(std::unique_ptr<Impl> impl);
    std::unique_ptr<Impl> impl_;
};

} // namespace noxsdl
