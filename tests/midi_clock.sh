#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# External MIDI clock: fitted USB timestamps, no-Start transport pickup and long-run tempo stability (midi.txt); the
# map, the channel, song position and START / CONTINUE against the clock's 16ths (midimap.txt); two CHOPPAHs (or a DAW)
# on one link, the clock and the transport passed on but never back where they came from, a clock learnt in half a beat
# (midi_link.txt); GLOBAL's LINK over Bluetooth, a follower in a chain passing the clock down (link.txt); CLOCK IN x2 (clock_x2.txt).
# Needs ./build.sh --host.
set -e
cd "$(dirname "$0")/.."
mkdir -p app/build/scenarios
for s in midi midimap midi_link link link_auto clock_x2; do
    status=0
    app/build/host/choppah_host tests/scenarios/$s.txt app/build/scenarios > app/build/scenarios/midi_clock_$s.log 2>&1 || status=$?
    if [ "$status" -ne 0 ] || grep -Eq "EXPECTATIONS FAILED|^FAIL" app/build/scenarios/midi_clock_$s.log; then
        grep FAIL app/build/scenarios/midi_clock_$s.log
        echo "midi_clock: $s.txt failed"
        exit 1
    fi
done
echo "midi_clock: clock in/out, no-Start pickup, long-run tempo, BLE route, the map, song position, a link without loops, GLOBAL's LINK and a chain, CLOCK IN x2"
