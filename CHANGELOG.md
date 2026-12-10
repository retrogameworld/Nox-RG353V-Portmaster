# Changelog

What changed in each release of Nox for the RG353V (a PortMaster handheld fork of NoX Core). The newest is at the top.

## v1.0.6 (2026-12-10)
- **Saved games keep the map, the character's enchantments and poison.** A solo save writes, beside its
  `Player.plr`, whether the map was open (`Player.minimap`) and the host's enchantments and poison
  (`Player.buffs`: each one's name, power, time left and the Force Field's strength, as the game saves a
  monster's); the save's folder copy takes them along. Loading puts the map back, casts each enchantment back once
  the map change's player reset is done (Treading Lightly, burning and the other spell-less ones set directly),
  and gives the poison back at its level. In-game loads and the character screen's Load both do it; older saves
  have no such files and load as before. The changes patch has these on top (`changes-vs-noxcore-ce4ca0e.patch`).

## v1.0.5 (2026-12-10)
- **NoX Core of 2026-12-09** (`ce4ca0e`) merged in: 8 upstream changes since `46b8d1b`, among them attack once per
  press as in the original game (holding R2 swings once; staffs that keep casting still do), smoother movement and
  no wobbling decorations, `nox.control` and levels 1-127 for `nox.setLevel` in mods, the control codes named as the
  original client sends them, and additions to NoX Core's experimental 3D view.
- **The spellbook award at 60 FPS** is now NoX Core's own: this port's fix went to NoX Core as a pull request
  (mordentral/NoXCore#43) and was merged with a clean-up on top; the port's copy gave way to it in the merge. The
  other overlap (the game's pointer while "Use a controller?" is asked with no mouse connected) keeps this port's
  change in NoX Core's new layout. The changes patch is now `changes-vs-noxcore-ce4ca0e.patch`.

## v1.0.4 (2026-12-09)
- **NoX Core of 2026-12-08** (`46b8d1b`) merged in: 16 upstream changes since `b4cbba9`, among them Simplified
  Chinese, Korean and Russian game text on any install, the language files in one sectioned format (the zip's
  `lang/` is the new one), the Han fonts for Chinese, faster server and client lookups, map sound loops found by every
  search, Replays on Multiplay's screen, a black start-up until the legal screen. The one overlap with this port's
  changes (the start of the event handler: the volume buttons, NoX Core's new update-check skip) keeps both.
  NoX Core's in-client updater stays off on the handheld (it needs a release's `updateloc.txt`; the port has its
  own L1 updater). The changes patch is now `changes-vs-noxcore-46b8d1b.patch`.

## v1.0.3 (2026-12-09)
- **A Ports menu picture:** `images/NoX Core.png` (the box, a screenshot and the logo) comes in the zip, for the
  Ports list on ArkOS. Nothing else changed: the program is v1.0.2's.

## v1.0.2 (2026-12-07)
- **R3 opens and closes the map** in one press (L2 + Start still does too), instead of taking a screenshot. F12 on
  a keyboard still takes one (`gamedata/nox1.bmp`, `nox2.bmp`...).

## v1.0.1 (2026-12-07)
- **The spellbook's pad prompt** ("L2 + Select") beside the book, stacked as "L2 +" over "Select": under the book it
  covered the spell-set arrows; in one row (a pair is at least 16 pixels high, some 60 wide) it didn't fit beside it.
- **"Loading..." centred:** its width was measured in the game's units and taken as screen pixels (half its width right
  of the middle); its capitals' middle now on the screen's.
- **R3 takes a screenshot** again (`gamedata/nox1.bmp`, `nox2.bmp`...): the handheld's way to take one in game.
- **The main menu's save list** (Solo > Load) reaches the box's right edge, as the in-game Load screen's already did.

## v1.0.0 (2026-12-06)
First release: NoX Core of 2026-12-04 (`b4cbba9`) as a PortMaster port, tested on the RG353V (ArkOS 2.0, PortMaster
2024.03).
- **Cross-built for aarch64 against glibc 2.30**; SDL3 with KMSDRM, OpenGL ES 2, ALSA / PulseAudio; classic page flips
  (no flicker) and double buffering.
- **The screen, memory and chip detected at start:** the game's size to fit the screen's shape (640 x 480 on 4:3),
  the preload budget to fit the memory, steady clocks on the RK3566.
- **A steady 60 FPS:** everything preloaded while loading (at start and for each level, floors included; a Conjurer's
  summons with each level), your own character's armour and weapons in their colours made ahead (again on each
  change), nothing thrown away while playing, the inventory drawn ahead.
- **Battery Saver:** 30 FPS paced to every other refresh, lower clocks.
- **Bloom** rebuilt for OpenGL ES 2 as a 3-pass GLSL preset (`shaders/bloom.glslp`), on the world only; holds 60 FPS
  and steps aside for a moment when a scene's effects already fill the GPU; works together with the CRT Effect.
- **CRT Effect** (Off / Subtle / Medium / Strong) through a RetroArch-style GLSL preset, with its own shader for
  640 x 480.
- **Softer Reds** (Options > More): strongly red colours a little darker through a one-pass shader; other colours
  unchanged.
- **Loading only loads:** while "Loading..." is up, the chapter screens' and fades' clock stands still and the sound
  is held (music, voices, sounds alike); the chapter screen's voice starts with its picture.
- **Handheld button names and colours** (L1 / L2 / Select / Start, A B X Y in the Anbernic colours, DualSense /
  DualShock colours), a real D-pad icon, letters centred; HUD prompts 1.6x larger (pairs 1.3x), kept above the
  screen's bottom.
- **Controller mode without asking** when no keyboard or mouse is connected; one-press Select + Start quit; A skips
  the logos, legal screen and chapter pictures.
- **The inventory's map square** opens and closes the map (NoX Core drew it but didn't answer it).
- **Save / load lists:** the date in one line ("12/6/26 15:30"), the list reaches the box's right edge in game and in
  the main menu's Solo screen, no focus frame round lists or self-lit buttons.
- **Speech and the first sounds** wait until a chapter's picture is gone and the level shows.
- **The spellbook's sparkles and the award's flying icon** smooth at 60 FPS; sparks and particles drawn glows first,
  then dots, in two batches (thousands of GPU draws a frame before on OpenGL ES 2).
- **The in-game menus** (quit menu, Options, save / load) play the focus sound as the controller moves.
- **A volume bar** in the game's style when the volume buttons are pressed (they no longer count as a key press).
  Camera judder at 60 FPS fixed (a once-a-second cache check missed a refresh).
- **Updates from GitHub** by holding L1 while starting NoX Core, keeping game files, saves and settings.
- The previous session's logs kept (`log.prev.txt`, `noxcore-log.prev.txt`).
