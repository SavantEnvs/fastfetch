#!/usr/bin/env bash
# mayhem/build.sh — sanitized fuzz build (harnesses + config CLI target) and the normal-flag test
# build. Runs in /mayhem as `mayhem`; re-runnable and offline (fastfetch has no fetched deps: its
# optional libraries are dlopen'd at runtime and yyjson is vendored in src/3rdparty).
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${STANDALONE_FUZZ_MAIN:=/opt/mayhem/StandaloneFuzzTargetMain.c}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
export CC CXX
cd "${SRC:-/mayhem}"

# Shared options: no LTO (breaks SanCov/standalone links), no git-derived version tweak, no Lua
# (format strings would otherwise execute Lua), no image logos (decoded by ImageMagick, not us).
COMMON=(-G Ninja -DENABLE_LTO=OFF -DSET_TWEAK=OFF -DBUILD_FLASHFETCH=OFF -DENABLE_LUA=OFF
        -DENABLE_IMAGE_LOGO=OFF -DINSTALL_LICENSE=OFF)

# 1) Fuzz build: the whole project (libfastfetch) gets the sanitizers + SanCov + DWARF 3.
#    Build type "Fuzz" is deliberately unknown to CMake so it adds no -O/-g of its own.
# -fno-sanitize=function: upstream passes typed comparators (ffStrbufEqual, ...) through the
# `bool (*)(const void*, const void*)` callback of FFlist; UBSan flags that on every run, which
# would block all iteration. ASan and the rest of UBSan stay on and halting.
RELAX="-fno-sanitize=function"
[ -n "$SANITIZER_FLAGS" ] || RELAX=""
FUZZ_FLAGS="$SANITIZER_FLAGS $RELAX -fsanitize=fuzzer-no-link $DEBUG_FLAGS -O1"
cmake -S mayhem/fuzz -B build-mayhem "${COMMON[@]}" -DCMAKE_BUILD_TYPE=Fuzz \
    -DCMAKE_C_FLAGS="$FUZZ_FLAGS" -DCMAKE_EXE_LINKER_FLAGS="$SANITIZER_FLAGS $RELAX $DEBUG_FLAGS" \
    -DFF_ENGINE_FLAGS="$LIB_FUZZING_ENGINE" -DFF_STANDALONE_MAIN="$STANDALONE_FUZZ_MAIN" \
    -DFF_LSAN_OFF="$PWD/mayhem/fuzz/lsan_off.c"   # LSan off at build time, linked into every binary
cmake --build build-mayhem -j"$MAYHEM_JOBS"
for b in fuzz_http fuzz_format fuzz_edid fuzz_pciids fuzz_properties fuzz_elf; do
    test -x "build-mayhem/$b" || { echo "missing $b" >&2; exit 1; }
    test -x "build-mayhem/$b-standalone" || { echo "missing $b-standalone" >&2; exit 1; }
done
test -x build-mayhem/fastfetch-mayhem || exit 1
test -x build-mayhem/fastfetch-argv || exit 1
test -x build-mayhem/fastfetch-config || exit 1
# fuzz-elf needs libelf support compiled in (libelf-dev in the image), or it only returns an error
grep -q FF_HAVE_ELF build-mayhem/build.ninja

# 2) Test build with upstream's normal flags (no sanitizers, no -gdwarf-3): upstream's unit tests
#    plus the plain fastfetch binary for the golden-output checks in test.sh.
cmake -S . -B build-tests "${COMMON[@]}" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTS=ON \
    -DCMAKE_C_FLAGS="$COVERAGE_FLAGS" -DCMAKE_EXE_LINKER_FLAGS="$COVERAGE_FLAGS"
cmake --build build-tests -j"$MAYHEM_JOBS"
