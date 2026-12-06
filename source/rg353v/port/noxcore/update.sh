#!/bin/bash
# NoX Core port updater: hold L1 while starting Ports > NoX Core (NoX Core.sh runs a copy of this from /tmp,
# so it can replace this file and the launcher while it runs). Checks this port's GitHub releases over
# Wi-Fi and installs a newer one: the program and the port's own files. Never touches noxcore/gamedata
# (your Nox files, saves and settings). Then the game starts as usual.

REPO="retrogameworld/Nox-RG353V-Portmaster"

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

CUR_TTY=/dev/tty0
$ESUDO chmod 666 $CUR_TTY
PORTDIR="/$directory/ports"
GAMEDIR="$PORTDIR/noxcore"
TMP=/tmp/noxcore-update
say() { echo "$*" > $CUR_TTY; }
# Back to the launcher (a fresh read of it, updated or not), which starts the game without asking again.
play() {
  sleep "${1:-3}"
  printf "\033c" > $CUR_TTY
  rm -f /tmp/noxcore-update.sh
  NOXCORE_UPDATE_CHECKED=1 exec bash "$PORTDIR/NoX Core.sh"
}

printf "\033c" > $CUR_TTY
say ""
say "  NoX Core - Update"
say "  ================="
say ""
CURRENT=$(cat "$GAMEDIR/VERSION" 2>/dev/null || echo "none")
say "  Installed: $CURRENT"
say "  Checking GitHub..."

INFO=$(curl -fsSL --max-time 20 "https://api.github.com/repos/$REPO/releases/latest" 2>/dev/null)
if [ -z "$INFO" ]; then
  say "  Couldn't reach GitHub. Is Wi-Fi on?"
  say "  Starting the game as it is..."
  play 5
fi
read -r LATEST URL < <(printf '%s' "$INFO" | python3 -c '
import json, sys
r = json.load(sys.stdin)
url = next((a["browser_download_url"] for a in r.get("assets", []) if a["name"].lower().endswith(".zip")), "")
print(r.get("tag_name", ""), url)')
if [ -z "$LATEST" ] || [ -z "$URL" ]; then
  say "  No release found on GitHub."
  play 5
fi
say "  Latest:    $LATEST"
if [ "$LATEST" = "$CURRENT" ]; then
  say ""
  say "  You have the latest version."
  play 3
fi

say ""
say "  Downloading $LATEST..."
rm -rf "$TMP" && mkdir -p "$TMP"
if ! curl -fsSL --max-time 600 -o "$TMP/update.zip" "$URL"; then
  say "  The download failed. Try again later."
  rm -rf "$TMP"; play 5
fi
say "  Unpacking..."
if ! unzip -q -o "$TMP/update.zip" -d "$TMP/new" || [ ! -f "$TMP/new/noxcore/noxcore" ]; then
  say "  The download is damaged. Try again later."
  rm -rf "$TMP"; play 5
fi

say "  Installing (your game files, saves and settings stay)..."
# The port's own files: everything in the release but noxcore/gamedata.
rm -rf "$TMP/new/noxcore/gamedata"
cp -rf "$TMP/new/noxcore/." "$GAMEDIR/"
chmod 755 "$GAMEDIR/noxcore"
for f in "$TMP/new/"*.sh; do
  [ -f "$f" ] && cp -f "$f" "$PORTDIR/" && chmod 755 "$PORTDIR/$(basename "$f")"
done
# (v1.0.0's separate Ports entry, now this: L1 at start.)
rm -f "$PORTDIR/NoX Core - Update.sh"
echo "$LATEST" > "$GAMEDIR/VERSION"
rm -rf "$TMP"
sync

say ""
say "  Updated to $LATEST. Starting the game..."
play 4
