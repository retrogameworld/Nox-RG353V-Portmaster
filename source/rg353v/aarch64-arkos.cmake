# CMake toolchain: aarch64 for ArkOS (RK3566, glibc 2.30) using the crosstool-ng toolchain
# and the merged sysroot /opt/nox-sysroot (toolchain sysroot + Debian 10 arm64 dev headers).
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)

set(TC /opt/x-tools/aarch64-unknown-linux-gnu)
set(CMAKE_C_COMPILER   ${TC}/bin/aarch64-unknown-linux-gnu-gcc)
set(CMAKE_CXX_COMPILER ${TC}/bin/aarch64-unknown-linux-gnu-g++)
set(CMAKE_AR           ${TC}/bin/aarch64-unknown-linux-gnu-ar CACHE FILEPATH "")
set(CMAKE_RANLIB       ${TC}/bin/aarch64-unknown-linux-gnu-ranlib CACHE FILEPATH "")
set(CMAKE_STRIP        ${TC}/bin/aarch64-unknown-linux-gnu-strip CACHE FILEPATH "")

set(CMAKE_SYSROOT /opt/nox-sysroot)
set(CMAKE_LIBRARY_ARCHITECTURE aarch64-linux-gnu)

# RK3566 = Cortex-A55
set(CMAKE_C_FLAGS_INIT   "-mcpu=cortex-a55")
set(CMAKE_CXX_FLAGS_INIT "-mcpu=cortex-a55")
set(CMAKE_EXE_LINKER_FLAGS_INIT "-static-libstdc++ -static-libgcc -Wl,--as-needed")

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

set(ENV{PKG_CONFIG_SYSROOT_DIR} /opt/nox-sysroot)
set(ENV{PKG_CONFIG_LIBDIR} "/opt/nox-sysroot/usr/lib/aarch64-linux-gnu/pkgconfig:/opt/nox-sysroot/usr/share/pkgconfig:/opt/nox-sysroot/usr/lib/pkgconfig")
set(ENV{PKG_CONFIG_PATH} "")
