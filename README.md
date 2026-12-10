# Nox - NoX Core for the RG353V (PortMaster handheld fork)

**Nox** (Westwood Studios, 2000) on the **Anbernic RG353V** and other ARM Linux handhelds, as a **PortMaster port**:
unzip it into your ports folder, add your own game files, and it shows up under **Ports**, with full controller
support, a steady 60 FPS, a CRT effect, Bloom and a battery saver.

![Nox in NoX Core](docs/screenshot.png)
*Nox in NoX Core: a Wizard's Lightning spell.*

**This is a fork of [NoX Core](https://github.com/mordentral/NoXCore)** by **[MordenTral](https://github.com/mordentral)**
and the NoX Core authors ([noxhub.net](https://noxhub.net/)): a modern open-source client for Nox, written from
scratch, that plays like the original and speaks its network protocol. NoX Core is made for desktop PCs; this fork
makes it run, and play well, on a handheld with a small ARM CPU, an OpenGL ES GPU and 2 GB of memory. All the credit
for NoX Core goes to its authors.

**No game files are or will be included.** You need your own copy of Nox (the [GOG version](https://www.gog.com/game/nox)
is the easiest).

The Windows handheld version (ASUS ROG Ally X) is its own project:
[Nox-Windows-RogAllyX](https://github.com/retrogameworld/Nox-Windows-RogAllyX).

## What's new in v1.0.6 (2026-12-10)
- **Saved games come back exactly as you left them.** Until now, loading a save closed the map, took off every
  buff (Force Field, Haste, the protections, Treading Lightly...) and cured poison: a free cure. Now a save also
  keeps:
  - **the map**, open or closed;
  - **every enchantment on your character**, good or bad, with the time it had left (and the Force Field's
    remaining strength), for every class;
  - **poison**, at the same level.

  It works for loading in a game and from the character screen. Saves made before v1.0.6 don't hold this, so they
  still load the old way.

## What's new in v1.0.5 (2026-12-10)
- **NoX Core of 2026-12-09** (`ce4ca0e`), 8 changes newer than v1.0.4's (`46b8d1b`), with all of this port's own
  changes on top. Among NoX Core's:
  - **Attack once per press**, as in the original game: holding **R2** swings once; press again to swing again.
    Staffs that keep casting (Chain Lightning, the Oblivion Orb) still keep going from one press.
  - **Smoother movement** and no more wobbling decorations.
  - **The spellbook award smooth at 60 FPS** is now part of NoX Core itself: this port's fix, sent to NoX Core as a
    pull request and merged by its author with a clean-up on top. The port now uses NoX Core's version.
  - For mods: `nox.control` reads a player's current control, `nox.setLevel` takes levels 1-127, and the control
    codes are named as the original client sends them.

## What's new in v1.0.4 (2026-12-09)
- **NoX Core of 2026-12-08** (`46b8d1b`), 16 changes newer than v1.0.3's (`b4cbba9`), with all of this port's own
  changes on top. Among NoX Core's: game text in **Simplified Chinese**, **Korean** and **Russian** on any install,
  the language files in one sectioned format, faster lookups in the server and client (indexes and grids), map
  sound loops found by every search, Replays moved to Multiplay's screen, and a black start-up until the legal
  screen. NoX Core's own updater stays off here (the port keeps its L1 updater).

## What's new in v1.0.3 (2026-12-09)
- **A Ports menu picture** in the zip: `images/NoX Core.png` (the box, a screenshot and the logo).

![The Ports menu picture](docs/preview.png)

v1.0.2 made R3 open and close the map. v1.0.1 put the spellbook's prompt beside the book and centred "Loading..."; all the releases are in
[CHANGELOG.md](CHANGELOG.md).

v1.0.0 was the first release: NoX Core of 2026-12-04 (`b4cbba9`) as a PortMaster port, with everything in
[Differences from NoX Core](#differences-from-nox-core), tested on the RG353V (ArkOS 2.0, PortMaster 2024.03).

## Differences from NoX Core

| | NoX Core | This fork |
|---|---|---|
| Platform | Windows and Linux PCs (x86-64, Vulkan / Direct3D) | ARM Linux handhelds (aarch64, glibc 2.30, KMS/DRM, OpenGL ES 2), as a PortMaster port |
| Drawing | SDL's GPU renderer (Vulkan) | SDL's OpenGL ES 2 renderer on KMS/DRM, classic page flips (no flicker), double buffered |
| Frame rate on the RG353V | 100-340 ms hitches whenever new art is first drawn | a steady 60 FPS: everything is prepared while loading |
| Screen | opens at 16:9 1024 x 576 | the screen's own shape: 640 x 480 on the RG353V |
| Bloom | Vulkan only (greyed out on OpenGL ES) | rebuilt for OpenGL ES 2 (a 3-pass GLSL preset) |
| CRT effect | none | Options > More > CRT Effect: Off / Subtle / Medium / Strong |
| Softer Reds | none | Options > More: strong reds a little darker (in HD FX's place, which needs Vulkan) |
| Battery Saver | none | 30 FPS with even pacing and lower clocks (in Win Mouse Accel's place) |
| Loading | a black screen | "Loading..." while levels load; sound and the chapter screens' clock wait meanwhile |
| Button names | Xbox's (LB, LT, View, Menu) | the handheld's own: L1 / R1 / L2 / R2, Select / Start |
| Button prompts | plain grey buttons | A B X Y in the Anbernic colours, PlayStation symbols coloured, a real D-pad icon, letters centred; 1.6x larger on the spell bar (pairs 1.3x), always on screen |
| "Use a controller?" | asked at every start | answered by the launcher: controller mode unless a USB / Bluetooth keyboard or mouse is connected |
| Quitting | several presses of Select + Start | one press |
| Inventory's map square | drawn, but does nothing | opens and closes the map |
| Loading a saved game | the map closed, every buff and poison gone | as it was saved: the map, the character's enchantments with their time left, poison |
| Save / load lists | the time wraps; highlight stops short of the box | date and time on one line; highlight fills the row (in game and in the main menu) |
| Skipping logos and chapter pictures | B only | A or B |
| Captain's speech, first sounds, music | start under the chapter picture or "Loading..." | wait until the level is shown |
| Volume buttons | count as key presses; no volume shown | a volume bar in the game's style; not taken as keys |
| Updating | download a new version | hold **L1** while starting NoX Core |

Everything else is NoX Core as it is: the game, the campaign, mods, its Options and Controller screens.

## Requirements
- **Your own copy of Nox** (GOG, Origin or the CD): its game files.
- **A 64-bit ARM handheld with PortMaster** and 2 GB of memory, a KMS/DRM display with OpenGL ES 2, ALSA or
  PulseAudio, glibc 2.30 or newer:

| | |
|---|---|
| **Tested** | Anbernic **RG353V**: ArkOS 2.0 (02092025), PortMaster 2024.03 |
| **Should work** | Other 64-bit ARM handhelds with PortMaster and 2 GB RAM: RG353VS/M/P, RG503, RGB30, RG35XX-H family and others, on ArkOS, ROCKNIX, Knulli, muOS, AmberELEC... |
| **1 GB devices** | Run with a lighter preload (each level's art only); expect some first-time hitches |

Works with **old PortMaster versions** too: the launcher only uses PortMaster's `control.txt`. The launcher writes
what it detected to `noxcore/device.txt`.

## Setup
1. **Download** **NoxRG353V_PortMaster_v1.0.6.zip** from [Releases](https://github.com/retrogameworld/Nox-RG353V-Portmaster/releases).
2. **Unzip it into your ports folder**, the same folder your other ports' `.sh` files are in (on ArkOS `roms/ports`,
   or `roms2/ports` with two SD cards). You get:
   ```
   ports/
     NoX Core.sh              <- the game
     noxcore/
       noxcore                <- the program
       gamedata/              <- your Nox files go here
       update.sh              <- the updater (hold L1 while starting NoX Core)
       shaders/  fonts/  lang/  mods/  README.txt ...
   ```
3. **Copy your Nox files** into `noxcore/gamedata/`: everything from your Nox install folder (on PC usually
   `C:\GOG Games\Nox`): `thing.bin`, `gamedata.bin`, `video.bag`, `video.idx`, `Audio.bag`, `Audio.idx`, `nox.csf`,
   `default.cfg` and the `maps`, `MUSIC`, `MOVIES` and `Dialog` folders. The `.exe` and `.dll` files aren't needed.
   Letter case doesn't matter. Bring your `Save` folder along to keep your saves.
4. **Restart EmulationStation** (or update the game list): **NoX Core** appears under **Ports**. Its picture is
   `images/NoX Core.png` (from the zip, in your ports folder's `images`): pick it in the entry's metadata if the list
   doesn't show it.

The first start takes a few seconds longer while it prepares the game's art; after that, levels load in a moment.

## Updating to a new version
With Wi-Fi on, **hold L1 while starting Ports > NoX Core**. It checks this repository's latest release and, if it's
newer, downloads it and replaces the program and the port's files; then the game starts as usual. It never touches
`noxcore/gamedata` (your game files, saves and settings). Or download the new zip and unzip it over the old one
(`gamedata` isn't in it). What changed is in [CHANGELOG.md](CHANGELOG.md) and "What's new" at the top of this page.

## How it runs
1. **Ports > NoX Core** starts `NoX Core.sh`. It finds PortMaster's `control.txt`, checks that the game files are in
   `noxcore/gamedata`, and looks at the device: the screen's size and shape (KMS/DRM), the memory, the chip
   (written to `noxcore/device.txt`). Holding **L1** here runs the updater first.
2. It prints a gold **"Loading..."** on the screen, sets up SDL for the handheld (KMS/DRM classic page flips, double
   buffering, one-press quit), on the RK3566 holds steady clocks (CPU 1.608 GHz, GPU 600 MHz), starts PortMaster's
   gptokeyb for Select + Start, and starts `noxcore` at the screen's shape (640 x 480 full screen on the RG353V), in
   controller mode unless a keyboard or mouse is connected.
3. NoX Core draws with SDL's OpenGL ES 2 renderer, prepares the whole session's art behind "Loading...", plays the
   logos (A or B skips) and opens the main menu.
4. Each level loads behind "Loading...": its walls, objects, monsters and floors are made then, and your character's
   look is made ahead; sound waits until the level shows. Then 60 FPS (30 with Battery Saver).
5. Select + Start quits back to EmulationStation; the firmware's own clock settings come back.

## Controls
On the built-in controls; any SDL gamepad works, DualSense / DualShock included (with their own symbols).

| Button | In the game | In menus |
|---|---|---|
| Left stick / D-pad | move | move the focus |
| **R2** | attack / cast at the target | |
| **A** | interact (talk, open, pick up) | accept |
| **X / Y / B / R1 / L1** | spell or ability slots 1-5 | B: back |
| D-pad **Up / Down** | drink a health / mana potion | |
| D-pad **Left / Right** | previous / next spell set (Warrior: swap weapons / cure poison) | |
| **L2 + Up** | drink a cure-poison potion | |
| **L2 + Down** | swap weapons | |
| **Select** | inventory | |
| **L2 + Select** | spell book | |
| **Start** | game menu | back |
| **L2 + Start** | map | |
| **L2 + Right / Left** | chat / team chat (on-screen keyboard) | |
| **L3** | jump | |
| **R3** | map (as L2 + Start) | |
| **Select + Start** | **quit to the menu** (like other ports) | |
| **A or B** | skip the logos, the legal screen and a chapter's picture | |

The buttons can be remapped in the game: **Options > Controller**.

## Options
The game's own **Options > Advanced** panel, with the port's additions:

| Option | Where | What |
|---|---|---|
| **CRT Effect** | More tab | Off / **Subtle** / Medium / Strong scanlines and mask |
| **Battery Saver (30 FPS)** | General tab | 30 FPS and lower clocks (see [below](#battery-saver-why-30-fps-and-not-45)) |
| **Bloom** | More tab | a soft glow round fire, spells and lights (see [below](#bloom)) |
| **Softer Reds** | More tab | strongly red colours (blood, the health tube, red robes) a little darker, the rest unchanged |
| **Smoothing** | General tab | how movement between the game's 30 updates a second is drawn; Smooth Movement suits the handheld |
| **Frame Rate** | More tab | the FPS counter at the top right |

Settings are kept in `noxcore/gamedata/noxcore.cfg`. The CRT effect's look is in `noxcore/shaders/crt.glslp`, the
bloom's in `noxcore/shaders/bloom.glslp`, Softer Reds' in `noxcore/shaders/colour.glslp` (`RED_SOFTEN`,
`RED_DESATURATE`). The game's colours are the original's; a handheld's screen just shows its reds more vividly than a
PC monitor.

## What works
- The whole game: the campaign (Warrior, Wizard, Conjurer), quests and NoX Core's own modes, from your own files
- The controller everywhere: menus, gameplay, the spell book, the inventory, the on-screen keyboard
- A steady 60 FPS on the RG353V; 30 FPS Battery Saver
- 640 x 480 full screen on 4:3 screens, 1024 x 576 on 16:9, 1376 x 576 on wider ones
- CRT Effect, Bloom, Softer Reds; one-press quit; L1 updates

## Known issues
- **Tested on the RG353V (ArkOS) only** so far. Other devices are supported by the launcher's detection, not by
  testing.
- **The NoX Core HD image pack** (from [noxhub.net](https://noxhub.net/)) is for **big screens with 4 GB of memory or
  more**, such as the RG552 (1920 x 1152): put `video_hd.nxp` in the `noxcore` folder and turn on Options > Use HD
  Images. Handheld GPUs can't read its compressed format (BC7), so each image is unpacked to 4 times its size in
  memory. On 640 x 480 screens it isn't worth it, and a 2 GB device runs short of memory.
- Online play uses NoX Core's own networking and hasn't been tested from the handheld.
- NoX Core's Pixel Light and Smooth Spell FX stay greyed out (Vulkan only).

## Planned
- More devices tested; NoX Core's newer changes merged in as they come.

## How it works
NoX Core is written for desktop PCs: Windows and Linux, a fast CPU, a Vulkan or Direct3D GPU, a desktop window.
A handheld like the RG353V has none of that: a 1.8 GHz four-core Cortex-A55, a Mali-G52 that speaks only OpenGL ES,
2 GB of memory shared with the GPU, no desktop at all, and on ArkOS a 2019 Ubuntu base. This is what it took. Every
change is marked `(noxcore-arkos)` in the source; the full difference from NoX Core is
[`source/rg353v/changes-vs-noxcore-ce4ca0e.patch`](source/rg353v/changes-vs-noxcore-ce4ca0e.patch).

### Building NoX Core for a 2019 handheld system
- **A cross compiler made for the device's system.** NoX Core is C++20 (it uses `<format>`), which needs GCC 13 or
  newer; ArkOS runs on Ubuntu 19.10 with **glibc 2.30**, and a program built against a newer glibc won't start
  there. So the build uses a **crosstool-ng toolchain**: GCC 14 with glibc 2.30 and Linux 4.19 headers, for aarch64.
  The C++ runtime is linked in statically (`-static-libstdc++ -static-libgcc`), so the old system's libstdc++ doesn't
  matter. The result needs nothing newer than glibc 2.30, which every current firmware has.
- **SDL3, built in.** NoX Core builds its own SDL3 statically. For a handheld it's built with the **KMSDRM** video
  driver (drawing straight to the display, no desktop), **OpenGL ES 2**, **ALSA** and **PulseAudio** (loaded at run
  time), udev and HIDAPI for controllers, and none of X11, Wayland or Vulkan (`SDL_UNIX_CONSOLE_BUILD`). The headers
  those need (libdrm, gbm, EGL, GLES, ALSA, udev) come from **Debian 10's arm64 packages**, older than the device's own,
  so nothing newer can creep in.
- The build is done on a PC (Linux or WSL2) and checked: `objdump` must show nothing newer than `GLIBC_2.30`.

### Drawing: OpenGL ES, KMSDRM and the flicker
- **No Vulkan, so OpenGL ES.** NoX Core prefers SDL's GPU renderer (Vulkan); the RG353V's Mali driver has none, so it
  falls back to SDL's **OpenGL ES 2 renderer**. Everything is still drawn by the GPU.
- **The flicker.** SDL 3.4 uses KMSDRM's newer *atomic* page flips with fences. On the RK3566's 4.19 kernel and Mali
  driver that flickered mid-screen. The launcher sets `SDL_KMSDRM_ATOMIC=0`: the classic page flip, the same one SDL2
  (every other port) uses.
- **Even frame pacing.** `SDL_VIDEO_DOUBLE_BUFFER=1`: each frame waits for its own screen refresh instead of queuing a
  third buffer, which evens out the pacing and lowers input lag.
- **4:3.** Fresh, NoX Core opens at 16:9 1024 x 576. The launcher starts it at the screen's own shape: 640 x 480 on the
  RG353V (see [Adapting to the device](#adapting-to-the-device)).

### The CRT effect
New code in NoX Core (`crt_shader.cpp`) that runs a **RetroArch-style GLSL shader preset** on SDL's OpenGL ES renderer:
1. **Where it hooks in.** NoX Core already draws each frame into an off-screen texture (for its gamma ramp). With the
   CRT Effect on, that texture is always used, and at the end of the frame it goes through the shader passes instead of
   being copied to the screen.
2. **The preset loader** reads RetroArch's `.glslp` format: `shaders = N`, each `shaderN` file, `filter_linearN`,
   `scale_typeN` / `scale_type_xN` / `scale_type_yN` (source, viewport, absolute), `scaleN` / `scale_xN` / `scale_yN`,
   and parameter values. A single `.glsl` works too.
3. **The shader compiler** takes RetroArch's legacy GLSL format (one file with `VERTEX` and `FRAGMENT` sections),
   compiles it as GLSL ES 1.00 with `PARAMETER_UNIFORM` defined, reads its `#pragma parameter` lines, and binds the
   attributes RetroArch shaders expect (`VertexCoord`, `TexCoord`, `COLOR`).
4. **Each pass** gets RetroArch's uniforms (`MVPMatrix`, `Texture`, `InputSize`, `TextureSize`, `OutputSize`,
   `FrameCount`, `FrameDirection`, `OrigTexture`, `OrigInputSize`, `OrigTextureSize` and the parameters); each
   intermediate pass renders into its own framebuffer; the last draws to the screen.
5. **Living next to SDL.** The CRT pass saves everything SDL's renderer caches (program, framebuffer, viewport,
   blending, scissor, bound textures, vertex array states, the source texture's filtering and wrapping) and puts it
   back exactly, so SDL never notices.
6. **One catch:** the frame texture was `RGBA8888`, which SDL's GLES2 renderer doesn't have natively; SDL silently
   wrapped it round a converted copy and the shader got texture 0. On GLES2 the frame texture is now `ABGR8888`.

**The look.** RetroArch's CRT shaders are made for 320 x 224 pictures scaled up several times; NoX is 640 x 480 on a
640 x 480 screen, so the port has its own shader, `nox-crt.glsl`: **scanlines** on every other line (a 240-line CRT's
look), softened on bright pixels; an **aperture mask** dimming every other column, fading on bright colours; a little
more **brightness** to make up for both. Subtle / Medium / Strong scale the preset's strengths (1x, 2x, 3x);
`shaders/crt.glslp` holds the numbers (`SCANLINES`, `SCAN_FADE`, `MASK_DARK`, `MASK_FADE`, `BRIGHTNESS`). Any other
RetroArch GLSL preset can be dropped in as `crt.glslp`.

### Bloom
NoX Core's own Bloom is written for its Vulkan path. Here it's rebuilt as a RetroArch GLSL preset of three passes
(`shaders/bloom.glslp`), run by the same loader:
1. **Bright parts** at a quarter of the picture's size (160 x 120): four bilinear taps per 4 x 4 block, what's under
   `BLOOM_THRESHOLD` dropped and eased in over `BLOOM_KNEE`.
2. **Blurred** both ways at once at that size: 9 bilinear taps, `BLOOM_SPREAD` texels apart.
3. **Added back** over the original picture as a screen blend, `BLOOM_STRENGTH` of it.

It holds 60 FPS on the RG353V. When a scene's own effects already fill the GPU's time it **steps aside**: three late
frames in a row and it's off for 1.5 seconds. It glows **the world alone**: the HUD, the windows, the spellbook and the
chapter pictures are drawn over it unglowed. With the CRT effect on, the glowing picture goes through it as usual.

### 60 FPS without hitches: preloading
NoX Core reads Nox's art from the game's 2000-era archive (`video.bag`: some 140 000 small, compressed,
palette-based images) **the first time each image is drawn**. On the handheld, walking into a new area meant hundreds
of new images at once: frames of **100 to 340 ms**. Measured with NoX Core's frame statistics, then changed:
- **At startup**, everything any level can need is made at once: every spell and ability icon, every effect and spell
  animation, every item, weapon and armour piece and the whole interface, in a few seconds behind "Loading...".
- **At each level's load**, its walls, objects, monsters and **floors** (each tile blended with its edges) are made:
  about 7 500 images, about 2 seconds. Playing a Conjurer, every creature you can summon is made too.
- **Your own character** is made ahead in the exact colours of what you wear and hold, every move and facing, a few
  milliseconds a frame from the level's start and again whenever you change armour or weapon.
- **Nothing is thrown away for age** while it fits the memory budget (640 MB on a 2 GB device).
- **The inventory is drawn once off screen** as each level's items arrive, so it opens smoothly the first time.

The result: **0 images made while playing** and every frame within the 60 FPS budget.

### Heat, clocks and stutter
The RK3566 slows itself down at **70 C**, and at full clocks NoX Core took it to 83 C: its clocks bounced, and that
showed as stutter. On the RK3566 the launcher holds **steady clocks below the maximum: CPU 1.608 GHz, GPU 600 MHz**,
memory at full speed: about 64 C and an even 60 FPS. (ArkOS puts its own clock settings back when the game exits.)

### Battery Saver: why 30 FPS and not 45
The screen refreshes 60 times a second. **30 FPS** shows every frame for exactly two refreshes: perfectly even. **45
FPS** can't be even on a 60 Hz screen (17 ms, 33 ms, 17 ms...), a constant judder. And Nox's world runs at 30 updates
a second, so 30 FPS loses only the smoothing in between. Each present returns at a refresh; with Battery Saver on, the
next frame is handed over just after the following refresh, so it's shown on the one after. On the RK3566 it also
starts the game at a lower CPU clock (1.416 GHz).

### Controller prompts for a handheld
NoX Core shows Xbox names for any standard pad. Handhelds are SDL "standard" pads mapped by their printed letters, so
for those the port shows **L1 / R1 / L2 / R2**, **Select / Start**, and:
- **A B X Y in the Anbernic colours** (A red, B yellow, X blue, Y green), solid discs with a dark rim and a thin light
  ring, a thin outline round the white letters.
- **Letters centred by their ink**, not their advance width.
- **A real D-pad icon**: a plus-shaped pad with the direction meant lit gold and an arrow in it.
- **Prompts 1.6 times larger** on the spell bar, potions and weapon swap (pairs like "L2 + Select" 1.3x), kept on
  screen.
- **The spellbook's "L2 + Select"** stacked beside the book, "L2 +" over "Select": in one row a pair is some 60 pixels
  wide, and under the book it covered the spell-set arrows.
- **DualSense / DualShock** show cross, circle, square and triangle in their own colours.

### Quitting, skipping and input
- **Select + Start** uses PortMaster's gptokeyb in kill-only mode. Its SIGTERM became a quit request that NoX Core
  answered by leaving the game for the menu, so it took several presses. The launcher sets `SDL_NO_SIGNAL_HANDLERS=1`:
  the game exits at once.
- **Controller mode straight away**: the launcher answers NoX Core's "controller or mouse and keyboard?" question
  (`--input-mode pad`) unless a USB or Bluetooth keyboard or mouse is connected; a controller's own parts (a
  DualSense's touchpad, motion sensors) don't count. No stray mouse pointer is drawn without a mouse.
- **A skips** the logos, the legal screen and a chapter's picture, as B (Escape) did.
- **The inventory's map square** now opens and closes the map (NoX Core drew it, but nothing answered it).
- **Save / load lists** reach their box's edge, show the date and time on one line, and get no focus frame (their
  selected line shows it).

### Voices, sounds and music around loading and chapter screens
NoX Core plays all speech on one channel. A level's first NPC line (the captain's) arrived while the chapter's picture
was still up, took that channel, and skipping the picture stopped it for good. Now speech, the level's first sounds
and its music (a loaded save's or the level's own track) wait until the chapter screen is gone and the level is
shown; nothing plays under "Loading...".

### The spellbook award at 60 FPS
The award's sparkles and flying icon are stepped 30 times a second, so at 60 FPS each position showed twice. They're
now drawn between their steps (measured from the frame they were stepped to), the trail's sparks thrown one at each
step and one halfway, and all the glows drawn before all the dots: drawn one by one, a burst plus its trails was
thousands of GPU draws a frame on OpenGL ES 2. Since v1.0.5 this is part of NoX Core itself: it went to NoX Core
as a pull request and its author merged it.

### The volume bar
Handheld firmwares change the volume themselves and can't draw over a game. NoX Core now watches the volume buttons
itself (`volume_osd.cpp`): a small thread reads the input devices that have `KEY_VOLUMEUP` / `KEY_VOLUMEDOWN`, reads
the new level from the mixer (`amixer`), and the game draws a "Volume" panel with a 20-segment gold bar for a second
and a half. The buttons no longer count as key presses for the game (they skipped the intro).

### Adapting to the device
The launcher looks at the device before it starts the game, and writes what it found to `noxcore/device.txt`:
- **The screen**: the game's own size nearest its shape: 4:3 and square screens 640 x 480, 16:9 1024 x 576, wider
  1376 x 576. Full screen, nothing stretched.
- **The memory**: how much art may be preloaded: 640 MB on 2 GB devices, 1 GB above 3 GB, 256 MB with a lighter
  preload on 1 GB devices (`NOX_SPRITE_BUDGET_MB`, `NOX_PRELOAD=lite`).
- **The chip**: the fixed clocks only on the RK3566, whose numbers they are.

## Optional system extras
`source/rg353v/extras/` has three optional tweaks for ArkOS on RK3566 devices. None is needed to play.

| Extra | What |
|---|---|
| `zram` | 1 GB of compressed RAM swap at every boot: heavy games and ports can't run out of memory |
| `volume-click` | a short tick at each volume-button press, at the new volume, heard over any game |
| `controllers` | lets games talk to DualSense / DualShock 4 pads directly: SDL's full driver over USB and Bluetooth |

On the handheld (SSH or a terminal): `bash install-extras.sh zram volume-click controllers`;
`bash install-extras.sh remove` takes them away again.

## Troubleshooting

| | |
|---|---|
| **"Nox game files are missing"** | the files aren't in `noxcore/gamedata/` itself (not a subfolder of it); `thing.bin` must be there |
| **Black screen, back to the menu** | look at `noxcore/log.txt` and `noxcore/noxcore-log.txt` (the session before is kept as `log.prev.txt` and `noxcore-log.prev.txt`) |
| **Wrong screen size** | see `noxcore/device.txt` (what the launcher detected) and open an issue with it |
| **Stutter on a non-RK3566 device** | your firmware's CPU governor: set it to performance for the port if it has a per-game setting |
| **The updater can't reach GitHub** | turn Wi-Fi on; it needs `curl` and `unzip` (every common firmware has them) |
| **DualSense not detected** | pair it in your firmware's Bluetooth menu (hold Share + PS until the light flashes) |

## Source code and license
The source is in the [`source`](source) folder: NoX Core with these changes. The port's own files (the launcher, the
updater, the shaders, the build scripts, the extras) are in [`source/rg353v`](source/rg353v). It is **open source
under the GNU GPL version 3 or later**, as NoX Core is (see [LICENSE](LICENSE), `source/NOTICE.txt` and
`source/THIRD_PARTY_NOTICES.txt`).

To build, on x86-64 Linux (Debian 12/13, Ubuntu 24.04 or WSL2), as root:
```sh
bash source/rg353v/build-toolchain.sh        # GCC 14 + glibc 2.30 aarch64 cross compiler (crosstool-ng; ~30 min, once)
bash source/rg353v/fetch-sysroot-extras.sh   # Debian 10 arm64 headers SDL needs (drm, gbm, EGL, GLES, ALSA, udev)
bash source/rg353v/build-noxcore.sh          # builds source/ -> source/rg353v/dist/
bash source/rg353v/make-release.sh           # -> dist/NoxRG353V_PortMaster_<version>.zip
```

The source contains no game files or game art.

## Credits
- **NoX Core** by MordenTral and the NoX Core authors (with contributions from Vsevolod, Mack Stump and others),
  GPL-3.0-or-later: the game client, its controller support, the on-screen keyboard, the HD image pack, the modes and
  almost everything you see ([github.com/mordentral/NoXCore](https://github.com/mordentral/NoXCore),
  [noxhub.net](https://noxhub.net/))
- **SDL3**, **zstd**, **Luau**, **miniupnpc** and the other libraries NoX Core uses, under their own licenses
  (`THIRD_PARTY_NOTICES.txt`); the fonts under the SIL Open Font License
- **PortMaster**: the launcher follows its conventions (`control.txt`, gptokeyb)
- RG353V fork: the handheld changes, launcher, shaders and scripts by retrogameworld (GitHub
  [retrogameworld](https://github.com/retrogameworld), Reddit [u/evillurkz](https://www.reddit.com/user/evillurkz))

Nox is a trademark of Electronic Arts Inc. Anbernic is a trademark of its owner. This project is not affiliated with or
endorsed by Electronic Arts, Westwood Studios or Anbernic.
