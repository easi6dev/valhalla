# Cross-compile toolchain: amd64 host -> linux/arm64 target.
# Used by the arm64-natives stage of docker/Dockerfile.prod.
# clang is used because Ubuntu 22.04 ships no GCC 13 cross compiler for an
# amd64 host; the C++ standard library is still GCC 13's libstdc++ (arm64).
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)

set(CMAKE_C_COMPILER clang-18)
set(CMAKE_CXX_COMPILER clang++-18)
set(CMAKE_C_COMPILER_TARGET aarch64-linux-gnu)
set(CMAKE_CXX_COMPILER_TARGET aarch64-linux-gnu)
set(CMAKE_LIBRARY_ARCHITECTURE aarch64-linux-gnu)

# Boost 1.74 (jammy) trips clang >= 16 on out-of-range enum constants.
set(CMAKE_CXX_FLAGS_INIT "-Wno-enum-constexpr-conversion")

# --as-needed is Ubuntu GCC's default but not clang's. Without it, libraries
# that libspatialite's pkg-config lists but libvalhalla never calls (minizip,
# rttopo, freexl, proj, xml2) become DT_NEEDED entries, and the library fails
# to load on runtime images that do not ship them.
set(CMAKE_EXE_LINKER_FLAGS_INIT "-fuse-ld=lld -Wl,--as-needed")
set(CMAKE_SHARED_LINKER_FLAGS_INIT "-fuse-ld=lld -Wl,--as-needed")
set(CMAKE_MODULE_LINKER_FLAGS_INIT "-fuse-ld=lld -Wl,--as-needed")

# Build-time programs (protoc, spatialite) run on the host.
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
