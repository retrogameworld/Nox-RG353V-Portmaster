#!/bin/bash
# Packs the release zip players download: dist/NoxRG353V_PortMaster_<version>.zip at the repository's top, to be
# unzipped straight into a ports folder:
#   NoX Core.sh, noxcore/ (the program, its fonts, languages and mod, the shaders, the settings' defaults, the
#   updater, readme, licences, VERSION, an empty gamedata/ with what to put in it), images/NoX Core.png (the
#   Ports menu picture).
# Needs source/rg353v/dist from build-noxcore.sh. The version is port/noxcore/VERSION.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
TOP="$(cd "$HERE/../.." && pwd)"
DIST="$HERE/dist"
VERSION=$(tr -d '\r\n' < "$HERE/port/noxcore/VERSION")
[ -f "$DIST/noxcore" ] || { echo "no source/rg353v/dist/noxcore: build first (build-noxcore.sh)"; exit 1; }
grep -q "^## $VERSION " "$TOP/CHANGELOG.md" || { echo "CHANGELOG.md has no $VERSION section"; exit 1; }

STAGE=$(mktemp -d)
mkdir -p "$STAGE/noxcore"
cp "$HERE/port/NoX Core.sh" "$STAGE/"
cp -r "$HERE/port/noxcore/." "$STAGE/noxcore/"
[ -d "$HERE/port/images" ] && cp -r "$HERE/port/images" "$STAGE/"   # the Ports menu picture (images/NoX Core.png)
cp -r "$DIST/." "$STAGE/noxcore/"
sed -i 's/\r$//' "$STAGE"/*.sh "$STAGE"/noxcore/*.sh
chmod 755 "$STAGE"/*.sh "$STAGE/noxcore/noxcore"

mkdir -p "$TOP/dist"
ZIP="$TOP/dist/NoxRG353V_PortMaster_$VERSION.zip"
rm -f "$ZIP"
PY=""; for p in python3 python; do "$p" -c "import zipfile" >/dev/null 2>&1 && { PY=$p; break; }; done; [ -n "$PY" ] || { echo "no working python"; exit 1; }
(cd "$STAGE" && "$PY" - "$ZIP" <<'PY'
import os, sys, zipfile, stat
out = sys.argv[1]
with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for root, dirs, files in os.walk("."):
        dirs.sort()
        for name in sorted(files):
            path = os.path.join(root, name)[2:]
            info = zipfile.ZipInfo.from_file(path, path)
            mode = 0o755 if name.endswith(".sh") or name == "noxcore" else 0o644
            info.create_system = 3  # (Unix: unzip applies the permissions)
            info.external_attr = (stat.S_IFREG | mode) << 16
            info.compress_type = zipfile.ZIP_DEFLATED
            with open(path, "rb") as f:
                z.writestr(info, f.read())
PY
)
rm -rf "$STAGE"
echo "$ZIP ($(du -h "$ZIP" | cut -f1))"
