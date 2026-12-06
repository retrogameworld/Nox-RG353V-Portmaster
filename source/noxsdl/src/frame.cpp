// The frame's way to the screen: drawn into a target of the game's area (letterboxed) or put
// through the gamma ramp (beginFrame / endFrame), presented with --frame-stats' counts, a movie's
// frame, and the screenshots (F12's, --screenshot's).

#include "app.hpp"
#include "backend_hooks.hpp"
#if NOX_PRIVATE_TOOLS
#include "dev_hooks.hpp"
#endif

#include "noxcore/io/file.hpp"
#include "noxcore/io/png.hpp"
#include "noxcore/strings/l10n.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <string_view>
#include <cstdint>
#include <filesystem>
#include <format>
#include <string>
#include <utility>
#include <vector>

namespace fs = std::filesystem;

namespace noxsdl {

/// Reads back the frame just rendered and writes it to --screenshot's path as a PNG; false if SDL can't read it.
bool saveScreenshot(App& app)
{
    SDL_Surface* shot = SDL_RenderReadPixels(app.renderer, nullptr);
    if (!shot) {
        SDL_Log("SDL_RenderReadPixels failed: %s", SDL_GetError());
        return false;
    }
    SDL_Surface* rgba = SDL_ConvertSurface(shot, SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(shot);
    if (!rgba) {
        return false;
    }
    std::vector<std::uint8_t> pixels(static_cast<std::size_t>(rgba->w) * rgba->h * 4);
    // Row by row: the surface's pitch can be wider than its pixels.
    for (int y = 0; y < rgba->h; ++y) {
        const auto* row = static_cast<const std::uint8_t*>(rgba->pixels) + static_cast<std::size_t>(y) * rgba->pitch;
        std::copy(row, row + static_cast<std::size_t>(rgba->w) * 4,
                  pixels.begin() + static_cast<std::ptrdiff_t>(y) * rgba->w * 4);
    }
    nox::writeFileBytes(app.screenshot, nox::encodePng(rgba->w, rgba->h, pixels));
    SDL_Log("saved %s (%dx%d) at %.0f,%.0f", app.screenshot.c_str(), rgba->w, rgba->h, app.camera.x, app.camera.y);
    SDL_DestroySurface(rgba);
    return true;
}

namespace {

/// Options' gamma above 1, with the GPU renderer's gamma shader to put it on.
bool gammaRamp(const App& app)
{
    return app.gamma > 1 && app.shaders && app.shaders->gamma();
}

/// (noxcore-arkos) Options' Bloom on the GLES2 renderer this frame: on and loaded (at 60 FPS too: its passes
/// are mostly at a quarter of the picture's size).
bool glesBloomNow(const App& app)
{
    return app.glesBloom && app.glesBloomOn && SDL_GetTicks() >= app.bloomOffUntilMs;
}

/// The display's refresh rate (60 if it doesn't say).
float displayRefresh(App& app)
{
    static float refresh = 0;
    if (refresh <= 0) {
        const SDL_DisplayMode* mode = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(app.window));
        refresh = mode && mode->refresh_rate > 1 ? mode->refresh_rate : 60.0f;
    }
    return refresh;
}

/// (noxcore-arkos) Bloom steps aside while the GPU can't keep up (a lightning storm's effects): three frames late
/// in a row (each frame on time takes a quarter off the count) and it's off for 1.5 s - 3, 6, at most 8 if it
/// has to again within 10 s - so the frame rate holds and a heavy scene's glow, bright anyway, goes for a moment.
void bloomBackOff(App& app, std::uint64_t previousPresentNs)
{
    if (!app.glesBloom || !app.glesBloomOn || previousPresentNs == 0) {
        return;
    }
    const std::uint64_t nowMs = SDL_GetTicks();
    if (nowMs < app.bloomOffUntilMs) {
        return; // (these frames are without it)
    }
    const double period = 1e9 / displayRefresh(app) * (app.batterySaver ? 2 : 1);
    const bool late = static_cast<double>(app.presentedNs - previousPresentNs) > period * 1.4;
    app.bloomMisses = late ? app.bloomMisses + 1 : std::max(0.0f, app.bloomMisses - 0.25f);
    if (app.bloomMisses >= 3) {
        app.bloomBackOffMs = app.bloomLastOffMs != 0 && nowMs - app.bloomLastOffMs < 10000
                                 ? std::min<std::uint64_t>(app.bloomBackOffMs * 2, 8000)
                                 : 1500;
        app.bloomLastOffMs = nowMs;
        app.bloomOffUntilMs = nowMs + app.bloomBackOffMs;
        app.bloomMisses = 0;
        SDL_Log("bloom: off for %llu ms (frames late: the GPU behind)", static_cast<unsigned long long>(app.bloomBackOffMs));
    }
}

/// The gamma shader set for the next draws: each channel to the power 1 / (1 + (gamma - 1) / 6).
void setGammaShader(App& app)
{
    const struct {
        float params[4];
    } uniforms{{1.0f / (1.0f + static_cast<float>(app.gamma - 1) / 6.0f), 0, 0, 0}};
    SDL_SetGPURenderStateFragmentUniforms(app.shaders->gamma(), 0, &uniforms, sizeof(uniforms));
    SDL_SetGPURenderState(app.renderer, app.shaders->gamma());
}

/// `target` a render target of w x h (opaque: no blending), made again when it's another size;
/// false if it can't be made.
bool fitTarget(SDL_Renderer* renderer, SDL_Texture*& target, int w, int h)
{
    float tw = 0, th = 0;
    if (target && SDL_GetTextureSize(target, &tw, &th) && (static_cast<int>(tw) != w || static_cast<int>(th) != h)) {
        SDL_DestroyTexture(target);
        target = nullptr;
    }
    if (!target) {
        // (noxcore-arkos) On SDL's GLES2 renderer its own format (ABGR8888: RGBA bytes): RGBA8888 isn't
        // one, and SDL wraps such a texture round a converted one, whose GL texture the CRT Effect
        // (crt_shader.hpp) can't get at.
        const char* rendererName = SDL_GetRendererName(renderer);
        const SDL_PixelFormat format = rendererName && std::string_view(rendererName) == "opengles2" ? SDL_PIXELFORMAT_ABGR8888
                                                                                                    : SDL_PIXELFORMAT_RGBA8888;
        target = SDL_CreateTexture(renderer, format, SDL_TEXTUREACCESS_TARGET, w, h);
        if (!target) {
            return false;
        }
        SDL_SetTextureBlendMode(target, SDL_BLENDMODE_NONE);
    }
    return true;
}

} // namespace

/// The frame starts: with gamma above 1 (and the GPU renderer's gamma shader), drawn into a
/// texture the size of the output, for endFrame to put on the screen through the ramp.
void beginFrame(App& app)
{
    padModeFrame(app); // ((noxcpp) the question which to play with, when it's due)
    padMenuFrame(app); // ((noxcpp) the pad: which window has it, held directions; nothing without one)
    if (!gammaRamp(app) && !app.letterboxed && !(app.crt && app.crtOn) && !glesBloomNow(app) && !(app.colour && app.colourOn)) {
        return;
    }
    int w = 0, h = 0;
    SDL_GetCurrentRenderOutputSize(app.renderer, &w, &h);
    if (app.letterboxed) { // (the game's area alone: everything sizes itself to the target)
        w = static_cast<int>(app.gameArea.w);
        h = static_cast<int>(app.gameArea.h);
    }
    if (fitTarget(app.renderer, app.gammaTarget, w, h)) {
        SDL_SetRenderTarget(app.renderer, app.gammaTarget);
    }
}

namespace {

/// ScreenShot (F12): the frame just drawn (the render target's) as nox<n>.bmp in the settings folder, n
/// counting from 1. The exe starts again at 1 each run and writes over what's there; here the next
/// free number.
void saveF12Screenshot(App& app)
{
    SDL_Surface* shot = SDL_RenderReadPixels(app.renderer, nullptr);
    if (!shot) {
        return;
    }
    const auto& directory = backend::settingsDirectory(app.gameDir);
    fs::path path;
    std::error_code ec;
    bool available = false;
    do {
        path = directory / ("nox" + std::to_string(++app.screenshotNumber) + ".bmp");
        available = !fs::exists(path, ec) && !ec;
    } while (!available && !ec && app.screenshotNumber < 100000);
    const bool saved = available && SDL_SaveBMP(shot, nox::pathUtf8(path).c_str());
    SDL_DestroySurface(shot);
    if (app.console) {
        app.console->print(nox::l10n::format(saved ? NOX_TR("game.screenshot.saved", "screenshot: {path}")
                                                   : NOX_TR("game.screenshot.failed", "screenshot: couldn't write {path}"),
                                             {{"path", nox::pathUtf8(path)}}),
                           saved ? Yellow : Red);
    }
}

} // namespace

/// The frame ends: through the gamma ramp onto the screen (each channel to the power
/// 1 / (1 + (gamma - 1) / 6)), then an F12 screenshot of it. A play-test in the editor's Map
/// panel keeps it in its texture for the panel (through the ramp into one of its own: playTestGamma).
void endFrame(App& app)
{
    // (noxcore-arkos) The volume bar over everything (into the frame's target: through the CRT effect too).
    if (app.volumeOsd) {
        int ow = 0, oh = 0;
        SDL_GetCurrentRenderOutputSize(app.renderer, &ow, &oh);
        app.volumeOsd->draw(app.renderer, app.font.get(), ow, oh);
    }
    if (gameInPanel(app) && app.gammaTarget && SDL_GetRenderTarget(app.renderer) == app.gammaTarget) {
        app.playTestFrame = app.gammaTarget;
        if (gammaRamp(app)) {
            // Through the ramp into a texture of its own for the panel.
            float tw = 0, th = 0;
            SDL_GetTextureSize(app.gammaTarget, &tw, &th);
            if (fitTarget(app.renderer, app.playTestGamma, static_cast<int>(tw), static_cast<int>(th))) {
                SDL_SetRenderTarget(app.renderer, app.playTestGamma);
                setGammaShader(app);
                SDL_RenderTexture(app.renderer, app.gammaTarget, nullptr, nullptr);
                SDL_SetGPURenderState(app.renderer, nullptr);
                app.playTestFrame = app.playTestGamma;
            }
        }
        if (std::exchange(app.screenshotWanted, false)) {
            saveF12Screenshot(app); // (the game's frame alone)
        }
        SDL_SetRenderTarget(app.renderer, nullptr);
        return;
    }
    // (noxcore-arkos) The frame's target: gammaTarget, or bloomTarget once prepareBloom put the world with its glow
    // there (the HUD and windows then drawn over it, unglowed).
    SDL_Texture* const frameTarget = SDL_GetRenderTarget(app.renderer);
    if (app.gammaTarget && frameTarget && (frameTarget == app.gammaTarget || (app.bloomPrepared && frameTarget == app.bloomTarget))) {
        SDL_SetRenderTarget(app.renderer, nullptr);
        const bool gamma = gammaRamp(app);
        if (app.letterboxed) { // the bars
            SDL_SetRenderDrawColor(app.renderer, 0, 0, 0, SDL_ALPHA_OPAQUE);
            SDL_RenderClear(app.renderer);
        }
        // (noxcore-arkos) Options' CRT Effect: through its shader passes (crt_shader.hpp) instead.
        bool crtDrawn = false;
        SDL_Texture* picture = frameTarget;
        int ow = 0, oh = 0;
        SDL_GetCurrentRenderOutputSize(app.renderer, &ow, &oh);
        const SDL_Rect area = app.letterboxed ? SDL_Rect{static_cast<int>(app.gameArea.x), static_cast<int>(app.gameArea.y),
                                                         static_cast<int>(app.gameArea.w), static_cast<int>(app.gameArea.h)}
                                              : SDL_Rect{0, 0, ow, oh};
        const bool crt = app.crt && app.crtOn && !gamma;
        // (noxcore-arkos) Softer Reds: the frame's colours, straight onto the window, or into colourTarget for the
        // CRT Effect after it.
        if (app.colour && app.colourOn && !gamma) {
            if (crt) {
                float tw = 0, th = 0;
                SDL_GetTextureSize(picture, &tw, &th);
                const int iw = static_cast<int>(tw), ih = static_cast<int>(th);
                if (fitTarget(app.renderer, app.colourTarget, iw, ih)) {
                    SDL_SetRenderTarget(app.renderer, app.colourTarget);
                    SDL_FlushRenderer(app.renderer);
                    if (app.colour->draw(picture, SDL_Rect{0, 0, iw, ih}, iw, ih, true)) {
                        picture = app.colourTarget;
                    }
                    SDL_SetRenderTarget(app.renderer, nullptr);
                }
            } else {
                SDL_FlushRenderer(app.renderer); // (the bars' clear first)
                crtDrawn = app.colour->draw(picture, area, ow, oh);
            }
        }
        if (crt && !crtDrawn) {
            SDL_FlushRenderer(app.renderer); // (the bars' clear first; the GL state SDL keeps is put back)
            crtDrawn = app.crt->draw(picture, area, ow, oh);
        }
        if (!crtDrawn) {
        if (gamma) {
            setGammaShader(app);
        }
        SDL_RenderTexture(app.renderer, picture, nullptr, app.letterboxed ? &app.gameArea : nullptr);
        if (gamma) {
            SDL_SetGPURenderState(app.renderer, nullptr);
        }
        }
    }
    if (std::exchange(app.screenshotWanted, false)) {
        saveF12Screenshot(app);
    }
    app.bloomPrepared = false; // (noxcore-arkos) made again by the next frame's world
}

/// (noxcore-arkos) Bloom on the world alone: the world just drawn (gammaTarget) through the bloom's passes into
/// bloomTarget, which the rest of the frame - the HUD, the windows, the book, a chapter's picture - is then drawn
/// into, over the glow and unglowed. (Added over the finished frame, the glow lit the interface up too.)
void prepareBloom(App& app)
{
    app.bloomPrepared = false;
    if (!glesBloomNow(app) || gammaRamp(app) || !app.gammaTarget || SDL_GetRenderTarget(app.renderer) != app.gammaTarget) {
        return;
    }
    float tw = 0, th = 0;
    SDL_GetTextureSize(app.gammaTarget, &tw, &th);
    const int w = static_cast<int>(tw), h = static_cast<int>(th);
    if (!fitTarget(app.renderer, app.bloomTarget, w, h)) {
        return;
    }
    SDL_SetRenderTarget(app.renderer, app.bloomTarget);
    SDL_FlushRenderer(app.renderer); // (the world drawn first; SDL's GL state is put back after)
    if (app.glesBloom->draw(app.gammaTarget, SDL_Rect{0, 0, w, h}, w, h, true)) {
        app.bloomPrepared = true;
    } else {
        SDL_SetRenderTarget(app.renderer, app.gammaTarget); // (couldn't: the frame goes on plainly)
    }
}

namespace {

/// --frame-stats: this frame's time noted; every 5 s the spread logged.
void noteFrameStats(App& app)
{
    const std::uint64_t now = SDL_GetTicksNS();
    if (app.lastPresentNs != 0) {
        app.frameTimes.push_back(static_cast<float>(now - app.lastPresentNs) / 1e6f);
    }
    app.lastPresentNs = now;
    const std::uint64_t ms = now / 1000000;
    if (app.frameStatsSince == 0) {
        app.frameStatsSince = ms;
        app.madeBefore = app.sprites ? app.sprites->made() : 0;
        return;
    }
    if (ms - app.frameStatsSince < 5000 || app.frameTimes.empty()) {
        return;
    }
    auto t = app.frameTimes;
    std::sort(t.begin(), t.end());
    double sum = 0;
    for (const float f : t) {
        sum += f;
    }
    const auto over = std::count_if(t.begin(), t.end(), [](float f) { return f > 33.4f; });
    const std::size_t made = app.sprites ? app.sprites->made() : 0;
    const SpriteCache::LoadStats loads = app.sprites ? app.sprites->takeLoadStats() : SpriteCache::LoadStats{};
    SDL_Log("frames: %zu in %.1f s, avg %.2f ms, p99 %.2f ms, worst %.2f ms, %d over 33 ms; %zu images made (%zu HD in "
            "the frame wanting them, %.1f ms; %zu floor waits, %.1f ms), %zu MB of textures, %zu sprites held, %zu effects",
            t.size(), static_cast<double>(ms - app.frameStatsSince) / 1000.0, sum / static_cast<double>(t.size()),
            static_cast<double>(t[t.size() * 99 / 100]), static_cast<double>(t.back()), static_cast<int>(over), made - app.madeBefore,
            loads.misses, loads.missMs, loads.waits, loads.waitMs, app.sprites ? app.sprites->textureBytes() >> 20 : 0,
            app.sprites ? app.sprites->loaded() : 0, app.effects ? app.effects->size() : 0);
    if (app.sprites) {
        if (const std::string madeNow = app.sprites->takeMadeSummary(); !madeNow.empty()) {
            SDL_Log("made on demand: %s", madeNow.c_str()); // (noxcore-arkos)
        }
    }
    if (!app.frameWork.empty() && app.frameWork.size() == app.framePresent.size()) {
        // (noxcore-arkos) The frames past 20 ms (a refresh missed): their work and their present's wait.
        std::size_t slow = 0;
        double work = 0, wait = 0, workMax = 0, waitMax = 0;
        for (std::size_t i = 0; i < app.frameWork.size(); ++i) {
            const double w = app.frameWork[i], q = app.framePresent[i];
            if (w + q > 20.0) {
                ++slow;
                work += w;
                wait += q;
                workMax = std::max(workMax, w);
                waitMax = std::max(waitMax, q);
            }
        }
        auto all = app.frameWork;
        std::sort(all.begin(), all.end());
        SDL_Log("frame work: median %.2f ms, p99 %.2f ms; %zu slow frames: work avg %.2f (max %.2f) ms, present wait avg %.2f "
                "(max %.2f) ms",
                static_cast<double>(all[all.size() / 2]), static_cast<double>(all[all.size() * 99 / 100]), slow,
                slow ? work / static_cast<double>(slow) : 0.0, workMax, slow ? wait / static_cast<double>(slow) : 0.0, waitMax);
    }
    app.frameWork.clear();
    app.framePresent.clear();
    if (!app.worldDrawTimes.empty()) {
        // The 2D world's draw on this thread (floor, scene, a session's pending edits), less the GPU's own time.
        auto w = app.worldDrawTimes;
        std::sort(w.begin(), w.end());
        double total = 0;
        for (const float v : w) total += v;
        SDL_Log("world draw: avg %.3f ms, median %.3f ms, p99 %.3f ms over %zu frames%s", total / static_cast<double>(w.size()),
                static_cast<double>(w[w.size() / 2]), static_cast<double>(w[w.size() * 99 / 100]), w.size(),
                app.view && app.view->hasPending() ? " (pending edits drawn)" : "");
        app.worldDrawTimes.clear();
    }
    app.frameTimes.clear();
    app.frameStatsSince = ms;
    app.madeBefore = made;
}

} // namespace

/// The frame shown (the game we host runs on its own thread meanwhile: LocalHost), then the
/// sprite cache puts in the HD images decoded meanwhile.
void present(App& app)
{
    if (app.host) {
        app.host->publishClient(); // (our client as this frame leaves it, for the host's reads)
    }
#if NOX_PRIVATE_TOOLS
    if (app.live) {
        const auto& world = app.live->client().world();
        if (const auto ours = world.drawables().find(app.live->client().netCode()); ours != world.drawables().end()) {
            devhooks::gameView(static_cast<float>(ours->second.x), static_cast<float>(ours->second.y), app.camera.left(), app.camera.top(), app.camera.zoom,
                               app.letterboxed ? app.gameArea.x : 0.0f, app.letterboxed ? app.gameArea.y : 0.0f);
        }
    }
    devhooks::beforePresent(app.renderer);
#endif
    // (noxcore-arkos) Battery Saver: 30 FPS, each frame on screen for exactly two refreshes. The last
    // present returned at a vblank (vsync, double buffering); this one waits past the next vblank before
    // it's handed over, so it shows at the one after - even pacing (45 FPS on a 60 Hz screen couldn't be).
    if (app.batterySaver && app.presentedNs != 0) {
        static float refresh = 0;
        if (refresh <= 0) {
            const SDL_DisplayMode* mode = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(app.window));
            refresh = mode && mode->refresh_rate > 1 ? mode->refresh_rate : 60.0f;
        }
        // (just past the refresh between: the GPU has the most of the next one for this frame)
        const auto due = app.presentedNs + static_cast<std::uint64_t>(1.03e9 / refresh);
        if (const std::uint64_t now = SDL_GetTicksNS(); now < due) {
            SDL_DelayPrecise(due - now);
        }
    }
    const std::uint64_t handOverNs = SDL_GetTicksNS();
    const std::uint64_t previousPresentNs = app.presentedNs;
    SDL_RenderPresent(app.renderer);
    app.presentedNs = SDL_GetTicksNS();
    bloomBackOff(app, previousPresentNs);
    if (app.frameStats && app.lastPresentNs != 0) {
        // (noxcore-arkos) Each frame's own work (last present's return to this hand-over) and its present's
        // wait (the GPU finishing, the flip), for where a slow frame's time went.
        app.frameWork.push_back(static_cast<float>(handOverNs - app.lastPresentNs) / 1e6f);
        app.framePresent.push_back(static_cast<float>(app.presentedNs - handOverNs) / 1e6f);
        // A frame whose own work ran long: where its time went, point to point (App::frameMarks).
        if (handOverNs - app.lastPresentNs > 12'000'000 && app.frameMarks[0] >= app.lastPresentNs) {
            static constexpr const char* kParts[] = {"events", "host+audio", "network", "map+look", "sounds+client",
                                                     "scene prep", "world draw", "hud+windows", "frame end"};
            std::string parts;
            std::uint64_t at = app.lastPresentNs;
            for (std::size_t i = 0; i < app.frameMarks.size(); ++i) {
                if (app.frameMarks[i] >= at) {
                    parts += std::format("{} {:.1f}, ", kParts[i], static_cast<double>(app.frameMarks[i] - at) / 1e6);
                    at = app.frameMarks[i];
                }
            }
            parts += std::format("to present {:.1f}", static_cast<double>(handOverNs - at) / 1e6);
            SDL_Log("slow frame: %.1f ms of work: %s ms", static_cast<double>(handOverNs - app.lastPresentNs) / 1e6, parts.c_str());
        }
    }
    app.frameMarks = {};
    if (app.sprites) {
        // (HD decodes put in place, what wasn't drawn for a while let go: SpriteCache.)
        app.sprites->endFrame(SDL_GetTicks());
    }
    if (app.frameStats) {
        noteFrameStats(app);
    }
}

/// A frame of the movie playing, over the whole window (no gamma ramp, no pointer); a
/// --screenshot run's shot once it's due.
SDL_AppResult showMovie(App& app, bool shotReady)
{
    int w = 0;
    int h = 0;
    SDL_GetCurrentRenderOutputSize(app.renderer, &w, &h);
    const auto area = backend::usableRenderArea(app.renderer);
    if (area) {
        SDL_SetRenderViewport(app.renderer, &*area);
        w = area->w;
        h = area->h;
    }
    app.movie->draw(w, h);
    if (area) SDL_SetRenderViewport(app.renderer, nullptr);
    if (shotReady && SDL_GetTicks() >= static_cast<std::uint64_t>(app.shotAfterSeconds * 1000)) {
        app.shotTaken = true;
        SDL_Log("movie: %s frame %d", app.movie->hd() ? "HD" : "VQA", app.movie->frame());
        return saveScreenshot(app) ? SDL_APP_SUCCESS : SDL_APP_FAILURE;
    }
    present(app);
    return SDL_APP_CONTINUE;
}

} // namespace noxsdl
