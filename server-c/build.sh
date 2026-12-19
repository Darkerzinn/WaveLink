#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$ROOT"
CC="${CC:-x86_64-w64-mingw32-gcc}"
WINDRES="${WINDRES:-x86_64-w64-mingw32-windres}"
BUILD_DIR="${BUILD_DIR:-build}"
DIST_DIR="${DIST_DIR:-dist}"
mkdir -p "$BUILD_DIR" "$DIST_DIR"
"$WINDRES" -O coff src/wavelink.rc -o "$BUILD_DIR/wavelink_resource.o"

COMMON_FLAGS=(
  -std=c11 -O2 -Wall -Wextra -Werror
  -DUNICODE -D_UNICODE -D_WIN32_WINNT=0x0601 -DWINVER=0x0601
  -ffunction-sections -fdata-sections
  -Isrc
)

"$CC" "${COMMON_FLAGS[@]}" \
  -municode -mwindows -static -static-libgcc \
  -Wl,--gc-sections -Wl,--nxcompat -Wl,--dynamicbase \
  src/main.c src/server_runtime.c src/wasapi_capture.c \
  src/wavelink_protocol.c "$BUILD_DIR/wavelink_resource.o" \
  -lws2_32 -lole32 -luuid -lpropsys -lshell32 -lcomctl32 \
  -lmsimg32 -lgdi32 -luser32 -lm \
  -o "$DIST_DIR/WaveLinkServerC-x64.exe"

"$CC" -std=c11 -O2 -Wall -Wextra -Werror -D_WIN32_WINNT=0x0601 \
  -static -static-libgcc -Isrc \
  src/wavelink_protocol.c tests/test_protocol.c \
  -o "$BUILD_DIR/test_protocol.exe"

if command -v gcc >/dev/null 2>&1; then
  gcc -std=c11 -Wall -Wextra -Werror -pedantic -Isrc \
    src/wavelink_protocol.c tests/test_protocol.c \
    -o "$BUILD_DIR/test_protocol"
  "$BUILD_DIR/test_protocol"
fi

case "$DIST_DIR" in
  /*) DIST_PATH="$DIST_DIR" ;;
  *) DIST_PATH="$ROOT/$DIST_DIR" ;;
esac
case "$BUILD_DIR" in
  /*) BUILD_PATH="$BUILD_DIR" ;;
  *) BUILD_PATH="$ROOT/$BUILD_DIR" ;;
esac

printf '\nBuild concluído:\n  %s\n  %s\n' \
  "$DIST_PATH/WaveLinkServerC-x64.exe" "$BUILD_PATH/test_protocol.exe"
