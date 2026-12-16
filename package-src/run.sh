#!/bin/sh
set -u

PORT_DIR=/mnt/sdcard/roms/ports/crossy
cd "$PORT_DIR"
rm -f /mnt/sdcard/cubegm/port_error.txt
# Tremor (Ogg Vorbis) and libogg come with the port in lib/; the rest is the device's own
export LD_LIBRARY_PATH=$PORT_DIR/lib:/mnt/sdcard/cubegm/lib:/mnt/sdcard/cubegm/usr/lib:${LD_LIBRARY_PATH:-}

# Output goes to log.txt, with an exit code line. The previous run's log is kept as log.prev.txt, and the
# log of any run shorter than 10 seconds (a launch that dropped back to the front-end) as log.short.txt.
[ -f log.txt ] && cp log.txt log.prev.txt
: > log.txt
rc=0
t0=$(date +%s)
"$PORT_DIR/crossy.mipsel" < /dev/null >> log.txt 2>&1 || rc=$?
echo "EXIT CODE: $rc" >> log.txt
t1=$(date +%s)
if [ $((t1 - t0)) -lt 10 ]; then cp log.txt log.short.txt; fi
exit "$rc"
