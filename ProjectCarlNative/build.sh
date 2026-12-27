#!/usr/bin/env bash
# PROJECT CARL - native build script.
#
#   ./build.sh              build the linux test binary, the tests and the windows executable
#   ./build.sh linux        only build the linux test binary and the tests
#   ./build.sh windows      only build ProjectCarl.exe
#   ./build.sh release      build everything and pack the windows release archive
#   ./build.sh test         build and run the native regression tests
#
# The compiler is Zig (bundled through the ziglang pip package):
#   python3 -m venv .venv && .venv/bin/pip install ziglang
set -euo pipefail

cd "$(dirname "$0")"

ZIG="${ZIG:-}"
if [ -z "$ZIG" ]; then
    ZIG="$(python3 -c 'import ziglang,os;print(os.path.join(os.path.dirname(ziglang.__file__),"zig"))' 2>/dev/null || true)"
fi
if [ -z "$ZIG" ] || [ ! -x "$ZIG" ]; then
    echo "zig compiler not found. Install it with:" >&2
    echo "  python3 -m venv .venv && .venv/bin/pip install ziglang" >&2
    exit 1
fi

OUT="build"
mkdir -p "$OUT"

SOURCES="src/render.c src/sim.c src/physics.c src/game.c src/hud.c"
CFLAGS="-O2 -Wall -Wextra -Wno-unused-parameter"

TARGET="${1:-all}"

build_linux() {
    echo "==> linux (test) build"
    "$ZIG" cc $CFLAGS -o "$OUT/projectcarl-linux" $SOURCES src/main.c src/platform_linux.c
}

build_tests() {
    echo "==> native regression tests"
    "$ZIG" cc $CFLAGS -o "$OUT/tests" tests/test_sim.c src/sim.c src/render.c src/physics.c
    "$OUT/tests"

    echo "==> native lifecycle and stress tests"
    "$ZIG" cc $CFLAGS -o "$OUT/tests_lifecycle" tests/test_lifecycle.c \
        src/game.c src/hud.c src/sim.c src/render.c src/physics.c
    "$OUT/tests_lifecycle"
}

build_windows() {
    echo "==> windows build"
    # -Wl,--subsystem,windows selects the GUI subsystem so no console window appears.
    "$ZIG" cc -target x86_64-windows-gnu -DPC_WINDOWS $CFLAGS \
        -Wl,--subsystem,windows \
        -o "$OUT/ProjectCarl.exe" $SOURCES src/main.c src/platform_win.c \
        -luser32 -lgdi32
}

build_release() {
    echo "==> release package"
    rm -rf "$OUT/ProjectCarl"
    mkdir -p "$OUT/ProjectCarl"
    cp "$OUT/ProjectCarl.exe" "$OUT/ProjectCarl/"
    cp README.md "$OUT/ProjectCarl/" 2>/dev/null || true
    cp -r docs "$OUT/ProjectCarl/" 2>/dev/null || true
    ( cd "$OUT" && zip -r -9 ProjectCarl-Windows-x64.zip ProjectCarl >/dev/null )
    echo "  $OUT/ProjectCarl-Windows-x64.zip"
}

case "$TARGET" in
    linux)   build_linux ;;
    tests)   build_tests ;;
    windows) build_windows ;;
    release) build_linux; build_tests; build_windows; build_release ;;
    test)    build_linux; build_tests ;;
    all)     build_linux; build_tests; build_windows ;;
    *)       echo "unknown target '$TARGET'" >&2; exit 1 ;;
esac

echo
echo "done:"
ls -la "$OUT" | sed 's/^/  /'
