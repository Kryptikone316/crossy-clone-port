#!/bin/bash
# Cross build for the Datafrog SF3500 (MIPS32r2, little endian, hard float), Codescape GCC 6.3 / glibc 2.20 sysroot.
#   ./build_sf3500.sh           the release: build-sf3500/crossy.stripped.mipsel
#   TEST=1 ./build_sf3500.sh    the headless test back end for QEMU (build-sf3500-test/), never package it
# SF3500_TC=<buildroot host folder>, or a link to it at work/toolchain.
set -e
cd "$(dirname "$0")"
TC=${SF3500_TC:-$PWD/work/toolchain}
SYSROOT=$TC/mipsel-buildroot-linux-gnu/sysroot
CXX=$TC/bin/mips-mti-linux-gnu-g++
ARCH="-mips32r2 -mtune=74kc -mhard-float -EL --sysroot=$SYSROOT"
OUT=build-sf3500; PLATSRC=sf3500/plat_device.cpp
if [ -n "$TEST" ]; then OUT=build-sf3500-test; PLATSRC=sf3500/plat_host.cpp; fi
# -O2 on purpose; no fast-math
CXXFLAGS="$ARCH -O2 -std=gnu++14 -Wall -Wextra -Wno-unused-parameter -fno-strict-aliasing -DSF3500 -Isrc -Iplat"
mkdir -p $OUT
pids=()
for f in src/*.cpp $PLATSRC; do
  $CXX $CXXFLAGS -c $f -o $OUT/$(echo $f | tr / _).o & pids+=($!)
done
for f in hwdisp joykey hwaudio sf3500_mixer; do
  $CXX $ARCH -O2 -w -fno-exceptions -fno-rtti -Iplat -c plat/$f.cpp -o $OUT/plat_$f.o & pids+=($!)
done
for p in "${pids[@]}"; do wait $p; done
$CXX $ARCH $OUT/*.o -o $OUT/crossy.mipsel -lvorbisidec -logg -lpthread -ldl -lm
$TC/bin/mips-mti-linux-gnu-strip -o $OUT/crossy.stripped.mipsel $OUT/crossy.mipsel
ls -l $OUT/crossy*.mipsel
