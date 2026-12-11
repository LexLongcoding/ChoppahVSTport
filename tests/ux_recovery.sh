#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Undo/A-B and guided quick-start acceptance in the host simulator.
set -e
cd "$(dirname "$0")/.."
H=app/build/host/choppah_host
O=app/build/ux_recovery
mkdir -p "$O" app/build/scenarios
for s in tests/scenarios/ux_edit_safety.txt tests/scenarios/ux_quick_start.txt; do
    n=$(basename "$s" .txt)
    log="$O/$n.log"
    "$H" "$s" app/build/scenarios > "$log" 2>&1 || { cat "$log"; exit 1; }
    if grep -Eq "EXPECTATIONS FAILED|FAIL" "$log"; then
        cat "$log"
        exit 1
    fi
    echo "$n: passed"
done
