#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# A controller that sends CC only (issue #6): tests/scenarios/midi_cc.txt in the host simulator, its expectations
# held (the break and the pattern by CC 40-43, PLAY by CC 44 and MMC, the black keys by CC 50-60). Needs ./build.sh --host.
#   tests/midi_cc.sh
set -e
cd "$(dirname "$0")/.."
mkdir -p app/build/scenarios
app/build/host/choppah_host tests/scenarios/midi_cc.txt app/build/scenarios > app/build/scenarios/midi_cc.log 2>&1 || true
if grep -q "EXPECTATIONS FAILED\|^FAIL" app/build/scenarios/midi_cc.log; then grep FAIL app/build/scenarios/midi_cc.log; exit 1; fi
echo "midi_cc: CC 40-44 and 50-60, MMC play and stop, as the manual's MIDI map says"
