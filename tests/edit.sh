#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# EDIT, the session editor (docs/PRD_TAKE_EDITOR.md) in the host simulator: tests/scenarios/edit.txt records a take and
# walks it level by level (SESSION, PATTERN, BAR, EVENT), edits a hit, adds one, copies a bar, doubles the pattern and
# copies it into the next empty one; recording on EDIT (record.txt: the REC item, a count-in, MIDI at its velocity,
# MERGE, REPLACE, a punch); the pages that open EDIT (pages.txt, controls.txt, seq.txt) with it.
# Needs ./build.sh --host first.
#   tests/edit.sh
set -e
cd "$(dirname "$0")/.."
O=app/build/edit
H=app/build/host/choppah_host
mkdir -p "$O"
fail=0
for s in edit record pages controls seq edit_128; do
    D="$O/$s"
    mkdir -p "$D"
    if ! "$H" "tests/scenarios/$s.txt" "$D" > "$D/$s.log" 2>&1 || grep -q "^FAIL" "$D/$s.log"; then
        grep "^FAIL" "$D/$s.log" || tail -3 "$D/$s.log"
        echo "edit: $s.txt failed"
        fail=1
    fi
done
[ "$fail" = 0 ] && echo "edit: the session editor, every level, held"
exit "$fail"
