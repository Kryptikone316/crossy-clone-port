#!/bin/bash
# x86 test build with the headless back end. Output: build-host/crossy
set -e
cd "$(dirname "$0")"
mkdir -p build-host
g++ -std=gnu++14 ${OPT:--O2} -Wall -Wextra -Wno-unused-parameter -DCROSSY_NO_OGG -Isrc -Iplat -o build-host/crossy src/*.cpp sf3500/plat_host.cpp plat/sf3500_mixer.cpp plat/hwaudio.cpp -lpthread -ldl
ls -l build-host/crossy
