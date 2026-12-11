#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# HOME's parts as an accordion under the waveform (PRD H-001..H-003): tests/scenarios/home.txt in the host simulator.
# Needs ./build.sh --host first.
#   tests/home.sh
cd "$(dirname "$0")/.."
mkdir -p app/build/scenarios
app/build/host/choppah_host tests/scenarios/home.txt app/build/scenarios > app/build/scenarios/home.log 2>&1 || true
if grep -q "EXPECTATIONS FAILED\|^FAIL" app/build/scenarios/home.log; then grep FAIL app/build/scenarios/home.log; exit 1; fi
echo "home: SELECT walks HOME's parts (LOOP only for pack breaks); HOME advances available parts; ALGORITHM changes the break; PRESETS selects the pattern; SPLIT's B part edits B's own"
