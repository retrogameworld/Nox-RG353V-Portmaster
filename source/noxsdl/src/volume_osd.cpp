// (noxcore-arkos) VolumeOsd (volume_osd.hpp).
#include "volume_osd.hpp"

#include "text.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string>

#ifdef __linux__
#include <fcntl.h>
#include <linux/input.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <unistd.h>
#endif

namespace noxsdl {

namespace {

constexpr std::uint64_t kShowMs = 1500;  // on screen after the last press
constexpr std::uint64_t kFadeMs = 300;   // its last part fading out

#ifdef __linux__
/// The mixer's level, 0-100: "[35%]" in amixer's Master (or PCM) report; -1 if there's none.
int mixerLevel()
{
    for (const char* control : {"Master", "PCM", "Playback"}) {
        const std::string cmd = std::string("amixer sget '") + control + "' 2>/dev/null";
        FILE* p = popen(cmd.c_str(), "r");
        if (!p) {
            continue;
        }
        int level = -1;
        std::array<char, 256> line{};
        while (level < 0 && std::fgets(line.data(), static_cast<int>(line.size()), p)) {
            const std::string s(line.data());
            const auto open = s.find('[');
            const auto pct = s.find("%]", open == std::string::npos ? 0 : open);
            if (open != std::string::npos && pct != std::string::npos && pct > open) {
                level = std::atoi(s.c_str() + open + 1);
            }
        }
        pclose(p);
        if (level >= 0) {
            return std::clamp(level, 0, 100);
        }
    }
    return -1;
}

bool hasVolumeKeys(int fd)
{
    std::array<unsigned long, (KEY_MAX + 1 + 8 * sizeof(unsigned long) - 1) / (8 * sizeof(unsigned long))> bits{};
    if (ioctl(fd, EVIOCGBIT(EV_KEY, sizeof bits), bits.data()) < 0) {
        return false;
    }
    const auto has = [&](int key) {
        return (bits[static_cast<std::size_t>(key) / (8 * sizeof(unsigned long))] >> (key % (8 * sizeof(unsigned long)))) & 1UL;
    };
    return has(KEY_VOLUMEUP) || has(KEY_VOLUMEDOWN);
}
#endif

} // namespace

std::unique_ptr<VolumeOsd> VolumeOsd::start()
{
#ifdef __linux__
    std::unique_ptr<VolumeOsd> osd(new VolumeOsd());
    for (int i = 0; i < 32; ++i) {
        const std::string path = "/dev/input/event" + std::to_string(i);
        const int fd = open(path.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0) {
            continue;
        }
        if (hasVolumeKeys(fd)) {
            osd->fds_.push_back(fd);
        } else {
            close(fd);
        }
    }
    if (osd->fds_.empty()) {
        return nullptr;
    }
    SDL_Log("volume bar: watching %zu input device(s) with volume buttons", osd->fds_.size());
    osd->thread_ = std::thread([p = osd.get()] { p->run(); });
    return osd;
#else
    return nullptr;
#endif
}

VolumeOsd::~VolumeOsd()
{
    stop_ = true;
    if (thread_.joinable()) {
        thread_.join();
    }
#ifdef __linux__
    for (const int fd : fds_) {
        close(fd);
    }
#endif
}

void VolumeOsd::run()
{
#ifdef __linux__
    std::vector<pollfd> polls;
    for (const int fd : fds_) {
        polls.push_back({fd, POLLIN, 0});
    }
    while (!stop_) {
        if (poll(polls.data(), polls.size(), 100) <= 0) {
            continue;
        }
        bool pressed = false;
        for (const auto& p : polls) {
            if (!(p.revents & POLLIN)) {
                continue;
            }
            input_event ev{};
            while (read(p.fd, &ev, sizeof ev) == static_cast<ssize_t>(sizeof ev)) {
                if (ev.type == EV_KEY && (ev.code == KEY_VOLUMEUP || ev.code == KEY_VOLUMEDOWN) && ev.value != 0) {
                    pressed = true;
                }
            }
        }
        if (pressed) {
            SDL_Delay(90); // (the firmware sets the new level first)
            level_ = mixerLevel();
            shownMs_ = SDL_GetTicks();
        }
    }
#endif
}

void VolumeOsd::draw(SDL_Renderer* renderer, Font* font, int w, int h)
{
    const std::uint64_t shown = shownMs_.load();
    const int level = level_.load();
    if (shown == 0 || level < 0) {
        return;
    }
    const std::uint64_t age = SDL_GetTicks() - shown;
    if (age >= kShowMs) {
        return;
    }
    const float a = age + kFadeMs > kShowMs ? static_cast<float>(kShowMs - age) / kFadeMs : 1.0f;
    const auto alpha = [a](int v) { return static_cast<Uint8>(std::lround(v * a)); };
    // In the game's 640 x 480 units, scaled to the output: a panel at the top, centred.
    const float s = std::max(1.0f, std::min(static_cast<float>(w) / 640.0f, static_cast<float>(h) / 480.0f));
    const float pw = 236 * s, ph = 30 * s;
    const float px = std::round((static_cast<float>(w) - pw) / 2), py = std::round(14 * s);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    const auto fill = [&](float x, float y, float ww, float hh, int r, int g, int b, int al) {
        SDL_SetRenderDrawColor(renderer, static_cast<Uint8>(r), static_cast<Uint8>(g), static_cast<Uint8>(b), alpha(al));
        const SDL_FRect rc{x, y, ww, hh};
        SDL_RenderFillRect(renderer, &rc);
    };
    // The panel: near-black, a gold frame (the game's gold text colour), a darker gold inner line.
    fill(px, py, pw, ph, 8, 6, 4, 225);
    const float t = std::max(1.0f, std::round(1.5f * s));
    fill(px, py, pw, t, 230, 165, 65, 255);
    fill(px, py + ph - t, pw, t, 230, 165, 65, 255);
    fill(px, py, t, ph, 230, 165, 65, 255);
    fill(px + pw - t, py, t, ph, 230, 165, 65, 255);
    fill(px + t, py + t, pw - 2 * t, std::max(1.0f, s), 120, 82, 28, 255);
    // "Volume", the bar (20 segments), the percentage.
    const float gameScale = s;
    if (font) {
        font->drawGameText("Volume", (px + 8 * s) / gameScale, (py + 10 * s) / gameScale, gameScale, SDL_Color{230, 165, 65, alpha(255)});
        char pct[8];
        std::snprintf(pct, sizeof pct, "%d%%", level);
        const float tw = font->measureGameText(pct, gameScale);
        font->drawGameText(pct, (px + pw - 8 * s - tw) / gameScale, (py + 10 * s) / gameScale, gameScale, SDL_Color{240, 220, 170, alpha(255)});
    }
    constexpr int kSegments = 20;
    const float bx = px + 58 * s, bw = pw - 58 * s - 44 * s, by = py + 10 * s, bh = 10 * s;
    const float seg = bw / kSegments;
    const int lit = static_cast<int>(std::lround(level * kSegments / 100.0));
    for (int i = 0; i < kSegments; ++i) {
        const float x = bx + static_cast<float>(i) * seg;
        if (i < lit) {
            fill(x, by, seg - std::max(1.0f, s), bh, 240, 180, 42, 255);
        } else {
            fill(x, by, seg - std::max(1.0f, s), bh, 60, 44, 20, 200);
        }
    }
}

} // namespace noxsdl
