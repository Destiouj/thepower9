#!/bin/sh
set -eu

here=$(cd "$(dirname "$0")" && pwd)
target=${1:-ppc}

case "$target" in
    host)
        cmake -S "$here" -B "$here/build/host" -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo
        cmake --build "$here/build/host"
        "$here/build/host/test_power9"
        ;;
    ppc)
        . "$here/toolchain/find.sh"
        VER=${PWR9_VERSION:-0.1.0}
        cmake -S "$here" -B "$here/build/ppc" -G Ninja \
            -DCMAKE_TOOLCHAIN_FILE="$RETRO68/powerpc-apple-macos/cmake/retroppc.toolchain.cmake" \
            -DCMAKE_BUILD_TYPE=RelWithDebInfo \
            -DPWR9_VERSION="$VER"
        cmake --build "$here/build/ppc"
        mkdir -p "$here/build/ppc/dist"
        cp "$here/build/ppc/ThePower9.bin" "$here/build/ppc/dist/ThePower9-${VER}.app.bin"
        python3 "$here/tools/binhex.py" "$here/build/ppc/dist/ThePower9-${VER}.app.bin" "$here/build/ppc/dist/ThePower9-${VER}.hqx"
        python3 "$here/tools/binhex.py" --compare "$here/build/ppc/dist/ThePower9-${VER}.hqx" "$here/build/ppc/dist/ThePower9-${VER}.app.bin"
        ls -lh "$here/build/ppc/dist/"
        ;;
    *)
        echo "usage: $0 [host|ppc]" >&2
        exit 2
        ;;
esac
