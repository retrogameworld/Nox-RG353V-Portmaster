// (noxcore-arkos) VolumeOsd: a volume bar over the game when the handheld's volume buttons are pressed.
// Handheld firmwares change the volume themselves (ArkOS's ogage: the mixer's Master) and show nothing over
// a game; this watches the same buttons (the input devices with KEY_VOLUMEUP / KEY_VOLUMEDOWN) on a thread
// of its own, reads the new level from the mixer (amixer) and shows it for a moment. Linux only.
#pragma once

#include <SDL3/SDL.h>

#include <atomic>
#include <memory>
#include <thread>
#include <vector>

namespace noxsdl {

class Font;

class VolumeOsd {
public:
    /// Started when some input device has volume buttons; nullptr otherwise (and off Linux).
    static std::unique_ptr<VolumeOsd> start();
    ~VolumeOsd();
    VolumeOsd(const VolumeOsd&) = delete;
    VolumeOsd& operator=(const VolumeOsd&) = delete;

    /// The bar at the top of the frame (output pixels w x h), while it's showing.
    void draw(SDL_Renderer* renderer, Font* font, int w, int h);

private:
    VolumeOsd() = default;
    void run();

    std::vector<int> fds_;
    std::thread thread_;
    std::atomic<bool> stop_{false};
    std::atomic<int> level_{-1};             ///< 0-100, -1 unknown
    std::atomic<std::uint64_t> shownMs_{0};  ///< SDL_GetTicks() of the last change
};

} // namespace noxsdl
