#!/usr/bin/env bash
# VoiceRack build helper.
# Reproduces the MSVC / Windows SDK / Ninja environment that the VoiceCleaner
# project has been building with (14.44.35207 + 10.0.26100.0), unset proxies.
#
# Args: [Debug|Release] [--bump]
#   --bump  increments the version before building. Packaging always bumps:
#           rule in VERSION.md, counter lives in project(VoiceRack VERSION x.y).
set -euo pipefail

unset HTTPS_PROXY https_proxy HTTP_PROXY http_proxy ALL_PROXY all_proxy || true

VC="C:/Program Files (x86)/Microsoft Visual Studio/2022/BuildTools/VC/Tools/MSVC/14.44.35207"
SDK="C:/Program Files (x86)/Windows Kits/10"
SDKVER="10.0.26100.0"

export PATH="/c/Program Files (x86)/Microsoft Visual Studio/2022/BuildTools/VC/Tools/MSVC/14.44.35207/bin/Hostx64/x64:/c/Program Files (x86)/Windows Kits/10/bin/$SDKVER/x64:$PATH"
export INCLUDE="$VC/include;$SDK/Include/$SDKVER/ucrt;$SDK/Include/$SDKVER/um;$SDK/Include/$SDKVER/shared"
export LIB="$VC/lib/x64;$SDK/Lib/$SDKVER/ucrt/x64;$SDK/Lib/$SDKVER/um/x64"

BUILD_TYPE="Debug"
BUMP=0

for arg in "$@"; do
    case "$arg" in
        Debug|Release) BUILD_TYPE="$arg" ;;
        --bump)        BUMP=1 ;;
        *) echo "build: unknown argument: $arg" >&2; exit 2 ;;
    esac
done

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

if [ "$BUMP" = "1" ]; then
    python "$PROJECT_DIR/tools/bump_version.py"
fi

VERSION="$(sed -nE 's/^project\(VoiceRack VERSION ([0-9]+\.[0-9]+).*/\1/p' "$PROJECT_DIR/CMakeLists.txt")"
echo "build: Voice Rack-$VERSION ($BUILD_TYPE)"

if [ "$BUILD_TYPE" = "Release" ]; then
    BUILD_DIR_NAME="build-release"
else
    BUILD_DIR_NAME="build-ninja"
fi

BUILD_DIR="$PROJECT_DIR/$BUILD_DIR_NAME"

cmake -S "$PROJECT_DIR" -B "$BUILD_DIR" -G Ninja \
    -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
    -DCMAKE_MT="$SDK/bin/$SDKVER/x64/mt.exe"
cmake --build "$BUILD_DIR" --parallel 8