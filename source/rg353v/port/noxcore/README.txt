Nox for the RG353V - a NoX Core fork for PortMaster handhelds
=============================================================

NoX Core is a modern, open-source client for Nox (Westwood Studios, 2000), with native controller
support: menus, gameplay and an on-screen keyboard. This is its port for PortMaster handhelds, with
changes for a 640 x 480 screen and a small ARM CPU. Licence: GPL-3.0 (LICENSE, NOTICE.txt,
THIRD_PARTY_NOTICES.txt). Source: https://github.com/retrogameworld/Nox-RG353V-Portmaster (a fork of https://github.com/mordentral/NoXCore).

NoX Core is made by MordenTral and the NoX Core authors - https://noxhub.net/ and
https://github.com/mordentral/NoXCore. All the credit for the game client goes to them.

Handheld port by retrogameworld - GitHub: https://github.com/retrogameworld/Nox-RG353V-Portmaster
                         Reddit: u/evillurkz

Everything is included except the game itself: you need your own copy of Nox (GOG is the easiest).

INSTALL
  1. Copy "NoX Core.sh" and this "noxcore" folder into your ports folder (roms/ports or roms2/ports).
  2. Copy everything from your Nox install folder into noxcore/gamedata/ (see the file there).
  3. Restart EmulationStation (or update the game list) and start Ports > NoX Core.

CONTROLS (built-in controller; any SDL gamepad and DualSense / DualShock work too)
  Left stick / D-pad   move, menus            A        interact / accept
  R2                   attack / cast           X Y B R1 L1   spell slots 1-5
  D-pad Up / Down      health / mana potion    L2 + Up  cure poison potion
  D-pad Left / Right   spell sets              Select   inventory   (L2 + Select: spell book)
  Start                menu                    L2 + Start  map
  Select + Start       quit (as other ports)
  R3 (right stick in)  screenshot: gamedata/nox1.bmp, nox2.bmp ...
  The on-screen prompts show the RG353V's own names and colours (A red, B yellow, X blue, Y green).
  With no USB / Bluetooth keyboard or mouse connected the game starts in controller mode directly.

OPTIONS (Options > Advanced)
  Smoothing (General): Smooth Movement or Match Server suit the handheld best.
  CRT Effect (More): Off, Subtle, Medium or Strong scanlines and mask. Its look is in
  shaders/crt.glslp (a RetroArch-style preset: change its numbers to taste).
  Battery Saver (General): 30 FPS, each frame shown for two refreshes (even pacing), and on the
  RK3566 lower clocks from the next start.
  Bloom (More): a soft glow round fire, spells and lights, at 60 FPS too. Its look is in
  shaders/bloom.glslp. Works with the CRT Effect.
  Softer Reds (More): strongly red colours (blood, the health tube, red robes) a little darker; the
  rest unchanged. How much is in shaders/colour.glslp.
  Frame Rate (More): the FPS counter.
  The volume buttons show a volume bar at the top of the screen.

UPDATING
  Hold L1 while starting Ports > NoX Core (Wi-Fi on): it checks GitHub for a newer release first,
  installs it if there is one (the program and the port's files), then the game starts as usual.
  Your gamedata folder (game files, saves, settings) is never touched.

PERFORMANCE
  Everything the game can show is prepared while it loads ("Loading..." at the start and before each
  level), so it runs at a steady 60 FPS without hitches while you play. Your own character, in what
  they wear and hold, is made ahead in the first seconds of a level and after each change of armour
  or weapon (a Conjurer's summons with the level). The launcher holds the CPU at
  1.6 GHz and the GPU at 600 MHz on the RK3566: full clocks overheated the chip into throttling, which
  stuttered. What the launcher detected (screen, memory, chip) is in device.txt.

FILES
  gamedata/noxcore.cfg   the settings (made from noxcore.cfg.default on the first start)
  gamedata/Save          your saves
  log.txt, noxcore-log.txt   logs, if something goes wrong (the session before: *.prev.txt)
  device.txt             what the launcher detected about the device

HD IMAGES (optional, big screens with 4 GB+ only: RG552 and the like)
  Put video_hd.nxp from the NoX Core HD image pack (noxhub.net) beside the noxcore program and turn on
  Options > Use HD Images. Each image is unpacked to 4 times its size (handheld GPUs can't read the
  pack's format), so it needs a lot of memory; at 640 x 480 (RG353V) it isn't worth it.

Unofficial fan project, not affiliated with or endorsed by Electronic Arts or Westwood Studios.
Nox is a trademark of Electronic Arts Inc.
