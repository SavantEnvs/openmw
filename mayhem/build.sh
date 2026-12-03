#!/usr/bin/env bash
#
# mayhem/build.sh — build OpenMW's file-format parser fuzz harnesses and the matching unit tests.
#
# Runs inside the commit image (mayhem/Dockerfile) as `mayhem` in /mayhem. Upstream's CMake build
# requires the whole engine stack (OpenGL, SDL2, OpenAL, FFmpeg, MyGUI, Qt, LuaJIT, ...) just to
# configure; the parsers fuzzed here only need OSG/glm/boost headers, zlib and lz4 (all apt). So
# mayhem/openmw-fuzz.mk compiles exactly the upstream sources those parsers live in —
# components/{nif,nifbullet,bgsm,spt,bsa,esm,esm3,esm4,toutf8,compiler,interpreter,settings} plus the helpers they call,
# the Fx lexer, l10n bundles, the Lua YAML loader (sol3 + Debian LuaJIT), DetourNavigator blob serialization (Debian recast) and esmtool's
# record/TES4 loaders — unmodified, with upstream's compile definitions.
#
#  1. the parsers with $SANITIZER_FLAGS $DEBUG_FLAGS  -> mayhem/build-fuzz/libopenmw-parsers.a
#  2. each harness twice: libFuzzer (/mayhem/fuzz_<x>) and run-once standalone (/mayhem/fuzz_<x>-standalone)
#  3. the same parsers with normal flags + upstream's unit tests for them (apps/components_tests
#     bsa/esm/esm3/toutf8/settings/fx lexer/lua yaml + apps/openmw_tests/mwscript)  -> mayhem/build-test/components-tests, which mayhem/test.sh runs.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${STANDALONE_FUZZ_MAIN:=/opt/mayhem/StandaloneFuzzTargetMain.c}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"

# make does not track compiler flags: drop a build dir whose objects were built with other flags.
flags_guard() { # <dir> <flags...>
  local dir="$1"; shift
  if [ -f "$dir/flags.txt" ] && [ "$(cat "$dir/flags.txt")" != "$*" ]; then rm -rf "$dir"; fi
  mkdir -p "$dir"; printf '%s' "$*" > "$dir/flags.txt"
}
TARGETS="fuzz_nif fuzz_esm3 fuzz_esm4 fuzz_bsa fuzz_bgsm fuzz_spt fuzz_mwscript fuzz_nifbullet fuzz_toutf8 fuzz_settings fuzz_fxlexer fuzz_l10n fuzz_navmeshdb fuzz_yaml"
LIBS="-lBulletCollision -lLinearMath -lz -llz4 -losg -lOpenThreads -lRecast -lyaml-cpp -licui18n -licuuc -lluajit-5.1 -lpthread"

# 1) sanitized parser library
# UBSan's `bool` check is relaxed (only when sanitizers are on): the parsers read on-disk flag bytes
# straight into `bool` fields (e.g. components/bgsm/file.cpp `stream.read(mGlassEnabled)`), so any
# byte other than 0/1 halts the run on the first mutation and hides every deeper bug. ASan and all
# other UBSan checks stay on and halting.
RELAX=""
[ -n "$SANITIZER_FLAGS" ] && RELAX="-fno-sanitize=bool"
FUZZ_FLAGS="-O1 $SANITIZER_FLAGS $RELAX $DEBUG_FLAGS -fsanitize=fuzzer-no-link"
flags_guard mayhem/build-fuzz "$CXX $FUZZ_FLAGS"
make -f mayhem/openmw-fuzz.mk -j"$MAYHEM_JOBS" OUT=mayhem/build-fuzz CXX="$CXX" FLAGS="$FUZZ_FLAGS"

# 2) harnesses
B=mayhem/build-fuzz
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o $B/standalone_main.o
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.cc -o $B/lsan_off.o
HFLAGS="-std=c++20 -DGLM_FORCE_CTOR_INIT -D__STDC_CONSTANT_MACROS -I. -Iextern -Iextern/Base64 -Iextern/smhasher/include -I/usr/include/bullet -Iextern/sol3 -Iextern/sol_config -I/usr/include/luajit-2.1 -I/usr/include/recastnavigation"
for t in $TARGETS; do
  $CXX -O1 $SANITIZER_FLAGS $RELAX $DEBUG_FLAGS -fsanitize=fuzzer-no-link $HFLAGS \
      -c mayhem/harnesses/$t.cpp -o $B/$t.o
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE $B/$t.o $B/lsan_off.o \
      $B/libopenmw-parsers.a $LIBS -o /mayhem/$t
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS $B/standalone_main.o $B/$t.o $B/lsan_off.o \
      $B/libopenmw-parsers.a $LIBS -o /mayhem/$t-standalone
done

# 3) unit tests (normal flags)
T=mayhem/build-test
flags_guard $T "$CXX -O1 $COVERAGE_FLAGS"
make -f mayhem/openmw-fuzz.mk -j"$MAYHEM_JOBS" OUT=$T CXX="$CXX" FLAGS="-O1 $COVERAGE_FLAGS" \
    SRCDIR="$SRC" LIBS="$LIBS" tests
echo "built: $TARGETS + $T/components-tests"
