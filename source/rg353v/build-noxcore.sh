#!/bin/bash
# Cross-builds NoX Core for ArkOS-type handhelds (aarch64, glibc 2.30) from this repository's source folder
# (NoX Core with the RG353V changes). Run on an x86-64 Linux (Debian 12/13, Ubuntu 24.04, WSL2) as root, after
# build-toolchain.sh and fetch-sysroot-extras.sh. Result: source/rg353v/dist/ (the stripped program and the files
# the build puts beside it); then make-release.sh packs the zip.
#
#   sudo bash source/rg353v/build-noxcore.sh
#
# The first build downloads NoX Core's pinned libraries (SDL3, zstd, Luau and others). DEPS=<a build's _deps
# folder> reuses sources already downloaded there instead.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
SRC_REPO="$(cd "$HERE/.." && pwd)"
TC=/opt/x-tools/aarch64-unknown-linux-gnu
SYSROOT=/opt/nox-sysroot
WORK=${WORK:-/root/nox-rg353v}
SRC=$WORK/src                    # built on the Linux disk: much faster than a Windows drive
BUILD=$WORK/build
DIST=$HERE/dist

# 1. The sysroot: the toolchain's glibc 2.30 + Debian 10's arm64 headers (drm, gbm, EGL, GLES, ALSA, udev).
if [ ! -f "$SYSROOT/.merged" ]; then
  rm -rf "$SYSROOT"
  cp -a "$TC/aarch64-unknown-linux-gnu/sysroot" "$SYSROOT"
  chmod -R u+w "$SYSROOT"
  cp -a /opt/sysroot-extras/. "$SYSROOT/"
  rm -f "$SYSROOT"/lib/aarch64-linux-gnu/libc.so* "$SYSROOT"/lib/aarch64-linux-gnu/libpthread* \
        "$SYSROOT"/lib/aarch64-linux-gnu/libm.so* "$SYSROOT"/lib/aarch64-linux-gnu/libdl* \
        "$SYSROOT"/lib/aarch64-linux-gnu/ld-* "$SYSROOT"/lib/aarch64-linux-gnu/librt*
  find "$SYSROOT" -type l | while read -r l; do
    t=$(readlink "$l"); case "$t" in /*) ln -sfn "$SYSROOT$t" "$l";; esac
  done
  touch "$SYSROOT/.merged"
fi

# 2. The source, copied to the Linux disk.
mkdir -p "$SRC"
rsync -a --delete --exclude /rg353v/dist --exclude /build "$SRC_REPO/" "$SRC/"
find "$SRC" -name '*.sh' -exec sed -i 's/\r$//' {} +

# 3. Configure and build (KMSDRM + GLES2 + ALSA; no X11/Wayland; no Vulkan).
DEPARGS=()
if [ -n "${DEPS:-}" ]; then
  for d in zstd miniz dr_mp3 bcdec stb_image luau sdl3 stb_truetype noto_sans noto_sans_license caudex \
           caudex_license miniupnpc imgui_docking; do
    DEPARGS+=("-DFETCHCONTENT_SOURCE_DIR_${d^^}=$DEPS/$d-src")
  done
  DEPARGS+=(-DFETCHCONTENT_FULLY_DISCONNECTED=ON)
fi
cmake -S "$SRC" -B "$BUILD" -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$HERE/aarch64-arkos.cmake" \
  -DCMAKE_BUILD_TYPE=Release \
  -DNOX_BUILD_VIDEOTOOLS=OFF -DNOX_TEST_COMMANDS=OFF \
  -DSDL_KMSDRM=ON -DSDL_KMSDRM_SHARED=ON \
  -DSDL_X11=OFF -DSDL_WAYLAND=OFF -DSDL_VULKAN=OFF -DSDL_OPENGL=OFF -DSDL_OPENGLES=ON \
  -DSDL_ALSA=ON -DSDL_ALSA_SHARED=ON -DSDL_PULSEAUDIO=ON -DSDL_PULSEAUDIO_SHARED=ON \
  -DSDL_PIPEWIRE=OFF -DSDL_JACK=OFF -DSDL_SNDIO=OFF \
  -DSDL_LIBUDEV=ON -DSDL_DBUS=ON -DSDL_IBUS=OFF -DSDL_HIDAPI=ON \
  -DSDL_RENDER_VULKAN=OFF -DSDL_UNIX_CONSOLE_BUILD=ON "${DEPARGS[@]}"
ninja -C "$BUILD"

# 4. dist/: the program (stripped) and what the build puts beside it.
rm -rf "$DIST" && mkdir -p "$DIST"
"$TC/bin/aarch64-unknown-linux-gnu-strip" -o "$DIST/noxcore" "$BUILD/noxsdl/noxcore"
cp -r "$BUILD/noxsdl/fonts" "$BUILD/noxsdl/lang" "$BUILD/noxsdl/mods" "$DIST/"
cp "$BUILD"/noxsdl/*-OFL.txt "$DIST/"
cp "$SRC/LICENSE" "$SRC/NOTICE.txt" "$SRC/THIRD_PARTY_NOTICES.txt" "$DIST/"
echo "glibc needed: $("$TC/bin/aarch64-unknown-linux-gnu-objdump" -T "$DIST/noxcore" | grep -o 'GLIBC_[0-9.]*' | sort -uV | tail -1)"
file "$DIST/noxcore"
echo "Built: $DIST"
