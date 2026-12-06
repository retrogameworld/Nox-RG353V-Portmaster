#!/bin/bash
# PORTMASTER: noxcore.zip, NoX Core.sh
# NoX Core (https://github.com/mordentral/NoXCore, GPL-3.0) - a modern client for Nox (Westwood, 2000).
# Built for ArkOS on RK3566 (aarch64, glibc 2.30). Uses only control.txt, so it works with old PortMaster.

PORTNAME="NoX Core"

if [ -d "/opt/system/Tools/PortMaster/" ]; then
  controlfolder="/opt/system/Tools/PortMaster"
elif [ -d "/opt/tools/PortMaster/" ]; then
  controlfolder="/opt/tools/PortMaster"
elif [ -d "$XDG_DATA_HOME/PortMaster/" ]; then
  controlfolder="$XDG_DATA_HOME/PortMaster"
else
  controlfolder="/roms/ports/PortMaster"
fi

source "$controlfolder/control.txt"
get_controls

CUR_TTY=/dev/tty0
$ESUDO chmod 666 $CUR_TTY

GAMEDIR="/$directory/ports/noxcore"
DATADIR="$GAMEDIR/gamedata"
cd "$GAMEDIR" || exit 1

printf "\033c" > $CUR_TTY

# L1 held while starting: check GitHub for a newer version of the port first (noxcore/update.sh, run from
# a copy in /tmp so it can replace the port's files, this one included), then the game starts as usual.
if [ -z "$NOXCORE_UPDATE_CHECKED" ] && [ -f "$GAMEDIR/update.sh" ] && python3 "$GAMEDIR/l1held.py" 2>/dev/null; then
  cp -f "$GAMEDIR/update.sh" /tmp/noxcore-update.sh && exec bash /tmp/noxcore-update.sh
fi

# The console's blinking cursor redraws its cell several times a second (it made the text flicker):
# off while the game runs, back on at the end.
CURSOR_BLINK=$(cat /sys/class/graphics/fbcon/cursor_blink 2>/dev/null)
echo 0 | $ESUDO tee /sys/class/graphics/fbcon/cursor_blink > /dev/null 2>&1
printf "\033[?25l" > $CUR_TTY
# "Loading..." in the middle in white while the game starts (till its first picture). A plain colour: on this
# console's 512-character font a bright one (bold) draws the letters from the font's other half - "|oading".
ROWS=30; COLS=80
read -r ROWS COLS < <(stty -F $CUR_TTY size 2>/dev/null) || true
[ "${ROWS:-0}" -gt 0 ] 2>/dev/null || ROWS=30; [ "${COLS:-0}" -gt 0 ] 2>/dev/null || COLS=80
printf "\033[2J\033[%d;%dH\033[0;37mLoading...\033[0m" $((ROWS / 2)) $(((COLS - 10) / 2 + 1)) > $CUR_TTY

# The game's files (any letter case): thing.bin, gamedata.bin, video.bag ...
if [ -z "$(find "$DATADIR" -maxdepth 1 -iname thing.bin 2>/dev/null)" ]; then
  echo "Nox game files are missing." > $CUR_TTY
  echo "Copy your Nox install (GOG) into ports/noxcore/gamedata - see README.txt." > $CUR_TTY
  sleep 6
  $ESUDO systemctl restart oga_events &
  printf "\033c" > $CUR_TTY
  exit 1
fi

# Device-friendly settings on first run (the game keeps its own noxcore.cfg after that).
if [ ! -f "$DATADIR/noxcore.cfg" ]; then
  cp "$GAMEDIR/noxcore.cfg.default" "$DATADIR/noxcore.cfg"
fi

# ---- The device: its chip, screen and memory ----------------------------------------------------------
SOC=$(tr -d '\0' < /proc/device-tree/compatible 2>/dev/null)
MEM_MB=$(awk '/^MemTotal/ { print int($2 / 1024) }' /proc/meminfo)
BATTERY_SAVER=0
grep -q '^BatterySaver = 1' "$DATADIR/noxcore.cfg" 2>/dev/null && BATTERY_SAVER=1

# The screen's size: the connected display's first (preferred) mode, else the framebuffer's.
SCREEN=""
for c in /sys/class/drm/card*-*; do
  if [ "$(cat "$c/status" 2>/dev/null)" = "connected" ]; then
    SCREEN=$(head -n 1 "$c/modes" 2>/dev/null) && [ -n "$SCREEN" ] && break
  fi
done
[ -z "$SCREEN" ] && SCREEN=$(tr ',' 'x' < /sys/class/graphics/fb0/virtual_size 2>/dev/null)
SCREEN_W=$(echo "$SCREEN" | cut -dx -f1 | tr -cd '0-9'); SCREEN_H=$(echo "$SCREEN" | cut -dx -f2 | tr -cd '0-9')
[ -z "$SCREEN_W" ] || [ -z "$SCREEN_H" ] || [ "$SCREEN_H" -eq 0 ] && { SCREEN_W=640; SCREEN_H=480; }
[ "$SCREEN_H" -gt "$SCREEN_W" ] && { t=$SCREEN_W; SCREEN_W=$SCREEN_H; SCREEN_H=$t; }  # (a portrait panel turned)
# The game's own size nearest the screen's shape: 4:3 (and square) 640 x 480, wider 1024 x 576 (16:9),
# wider still 1376 x 576 (21:9). The picture fills the screen; nothing is stretched out of shape.
ASPECT100=$((SCREEN_W * 100 / SCREEN_H))
if [ "$ASPECT100" -lt 155 ]; then GAME_MODE=640x480
elif [ "$ASPECT100" -lt 205 ]; then GAME_MODE=1024x576
else GAME_MODE=1376x576; fi

# Memory: how much the preloaded art may take (more is smoother; the rest of the system needs room too).
if [ "${MEM_MB:-0}" -lt 1500 ]; then
  export NOX_SPRITE_BUDGET_MB=256 NOX_PRELOAD=lite   # 1 GB devices: each level's art only
elif [ "$MEM_MB" -lt 3000 ]; then
  export NOX_SPRITE_BUDGET_MB=640                    # 2 GB (RG353V...)
else
  export NOX_SPRITE_BUDGET_MB=1024
fi
echo "device: ${SOC:-unknown}; screen ${SCREEN_W}x${SCREEN_H} -> game ${GAME_MODE}; memory ${MEM_MB} MB -> art ${NOX_SPRITE_BUDGET_MB} MB${NOX_PRELOAD:+ (lite)}; battery saver ${BATTERY_SAVER}" > "$GAMEDIR/device.txt"

# Steady clocks on the RK3566 (RG353V/VS/M/P, RG503, RGB30...): fixed (no ramping up and down, which hitches)
# and below the maximum, which overheats the chip into thermal throttling (from 70 C) - that showed as
# stutter. CPU 1.608 GHz / GPU 600 MHz; Battery Saver CPU 1.416 GHz (each frame then has two refreshes of
# time; slower clocks missed some and paced unevenly). The memory clock at full speed in both: left to ramp,
# it slowed the GPU unpredictably. ArkOS's perfnorm puts them back on exit; other chips keep their own.
case "$SOC" in
  *rk3566*)
    CPU=/sys/devices/system/cpu/cpufreq/policy0
    GPU=$(ls -d /sys/class/devfreq/*.gpu 2>/dev/null | head -1)
    DMC=/sys/class/devfreq/dmc
    if [ "$BATTERY_SAVER" = 1 ]; then CPU_HZ=1416000; GPU_HZ=600000000; else CPU_HZ=1608000; GPU_HZ=600000000; fi
    echo userspace | $ESUDO tee $CPU/scaling_governor > /dev/null 2>&1
    echo $CPU_HZ | $ESUDO tee $CPU/scaling_setspeed > /dev/null 2>&1
    if [ -n "$GPU" ]; then
      echo userspace | $ESUDO tee $GPU/governor > /dev/null 2>&1
      echo $GPU_HZ | $ESUDO tee $GPU/userspace/set_freq > /dev/null 2>&1
    fi
    [ -e $DMC/governor ] && echo performance | $ESUDO tee $DMC/governor > /dev/null 2>&1
    ;;
esac

export SDL_GAMECONTROLLERCONFIG="$sdl_controllerconfig"
export SDL_VIDEO_DRIVER=kmsdrm
# (Sound: SDL's own choice - PulseAudio / PipeWire where the firmware runs one, else ALSA, as on ArkOS.)
# SDL 3.4's "atomic" KMSDRM path flickers on the RK3566 4.19 kernel + Mali driver; use the classic
# page flip, the same one SDL2 (every other port here) uses.
export SDL_KMSDRM_ATOMIC=0
# Each frame waits for its own vblank (no third queued buffer): even frame pacing, less lag.
export SDL_VIDEO_DOUBLE_BUFFER=1
# Select+Start (gptokeyb) sends SIGTERM. SDL turns that into a quit request, which NoX Core answers
# by leaving the game for the menus - so it took several presses. Without SDL's handler it exits at once.
export SDL_NO_SIGNAL_HANDLERS=1

# Controller mode straight away, unless a USB or Bluetooth keyboard or mouse is connected (the
# handheld's own buttons and touch screen don't count): then NoX Core asks which to play with.
INPUT_MODE="--input-mode pad"
# (A controller's own parts - a DualSense's touchpad and motion sensors, a pad's keys - don't count.)
if awk 'BEGIN { RS = "" }
        { d = tolower($0) }
        d ~ /bus=000[35]/ && d ~ /handlers=[^\n]*(kbd|mouse)/ &&
        d !~ /name="[^"]*(controller|gamepad|joystick|joypad|touchpad|motion|dualsense|dualshock|xbox|8bitdo)/ { found = 1 }
        END { exit !found }' /proc/bus/input/devices 2>/dev/null; then
  INPUT_MODE=""
fi

# Select+Start quits, like the other ports. Without a .gptk file gptokeyb only watches for that
# combination; the game reads the pad itself.
$ESUDO chmod 666 /dev/uinput
$GPTOKEYB "noxcore" &

# The last session's logs kept beside the new ones (log.prev.txt, noxcore-log.prev.txt).
[ -f "$GAMEDIR/log.txt" ] && mv -f "$GAMEDIR/log.txt" "$GAMEDIR/log.prev.txt"
[ -f "$GAMEDIR/noxcore-log.txt" ] && mv -f "$GAMEDIR/noxcore-log.txt" "$GAMEDIR/noxcore-log.prev.txt"

# Full screen at the screen's size, the game at the size nearest its shape (above).
./noxcore --game-dir "$DATADIR" --no-update-check $INPUT_MODE \
  --video-mode "$GAME_MODE" --size "${SCREEN_W}x${SCREEN_H}" --display fullscreen 2>&1 | tee "$GAMEDIR/log.txt"

$ESUDO kill -9 $(pidof gptokeyb) 2>/dev/null
[ -n "$CURSOR_BLINK" ] && echo "$CURSOR_BLINK" | $ESUDO tee /sys/class/graphics/fbcon/cursor_blink > /dev/null 2>&1
$ESUDO systemctl restart oga_events &
printf "\033c" > $CUR_TTY
