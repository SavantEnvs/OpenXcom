#!/usr/bin/env bash
#
# mayhem/build.sh — build OpenXcom's fuzz harnesses and the engine self-test.
#
# Upstream builds one GUI executable (CMake add_executable / src/Makefile.simple) and has no library
# target, so mayhem/engine.mk compiles every engine source but src/main.cpp into a static archive,
# twice, incrementally (re-runs only rebuild what changed):
#   build/mayhem-fuzz  ASan+UBSan+SanCov, DWARF 3 — linked into each harness (fuzzer + -standalone)
#   build/mayhem-test  normal flags — linked into mayhem/selftest (run by mayhem/test.sh)
# Both dirs are under build/, which upstream's .gitignore already covers.
# Dependencies (SDL 1.2, SDL_mixer, SDL_image, SDL_gfx, yaml-cpp, GL) are apt packages in the image.
set -euo pipefail

[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${SRC:=/mayhem}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"

# SanCov on the engine objects too (not just the harness), so the fuzzer sees edges in the
# fuzzed code; only when the engine is libFuzzer.
COV_FLAGS=""
case "$LIB_FUZZING_ENGINE" in *-fsanitize=fuzzer*) COV_FLAGS="-fsanitize=fuzzer-no-link" ;; esac

LIBS="$(pkg-config --libs sdl yaml-cpp) -lSDL_gfx -lSDL_mixer -lSDL_image -lGL -ldl -lpthread -lm"

# 1) sanitized engine archive
make -f mayhem/engine.mk -j"$MAYHEM_JOBS" OBJDIR=build/mayhem-fuzz CXX="$CXX" \
  EXTRA_CXXFLAGS="-O1 $SANITIZER_FLAGS $COV_FLAGS $DEBUG_FLAGS"
FUZZLIB=build/mayhem-fuzz/libopenxcom.a

# 2) harnesses: libFuzzer binary + standalone reproducer each
OUT=build/mayhem-fuzz/harness
mkdir -p "$OUT"
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.cc -o "$OUT/lsan_off.o"
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$OUT/standalone_main.o"
CXXH="-std=c++11 -O1 $(pkg-config --cflags sdl yaml-cpp)"
for t in unicode surface surfaceset language soundcat musiccat terrain; do
  $CXX $CXXH $SANITIZER_FLAGS $COV_FLAGS $DEBUG_FLAGS -c "mayhem/harnesses/fuzz_$t.cpp" -o "$OUT/fuzz_$t.o"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "$OUT/fuzz_$t.o" "$OUT/lsan_off.o" \
    "$FUZZLIB" $LIBS -o "$SRC/fuzz_$t"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS "$OUT/fuzz_$t.o" "$OUT/standalone_main.o" "$OUT/lsan_off.o" \
    "$FUZZLIB" $LIBS -o "$SRC/fuzz_$t-standalone"
done

# 3) self-test with the project's normal flags (independent of the sanitized build)
env -u CFLAGS -u CXXFLAGS make -f mayhem/engine.mk -j"$MAYHEM_JOBS" OBJDIR=build/mayhem-test CXX="$CXX" \
  EXTRA_CXXFLAGS="-O2 $COVERAGE_FLAGS"
$CXX -std=c++11 -O2 $COVERAGE_FLAGS $(pkg-config --cflags sdl yaml-cpp) mayhem/selftest/selftest.cpp \
  build/mayhem-test/libopenxcom.a $LIBS $COVERAGE_FLAGS -o build/mayhem-test/selftest
