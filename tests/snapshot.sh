#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Snapshots (docs/PRD_PACKS.md §10.12): backup and restore over USB in the host simulator (tests/scenarios/backup.txt:
# the unsaved saved first, refused while playing, everything back, a damaged file changes nothing), then that real
# image through app/site/snapshot.js with a stand-in FM-1 (tests/snapshot.test.mjs). Needs ./build.sh --host first.
#   tests/snapshot.sh
set -e
cd "$(dirname "$0")/.."
O=app/build/snapshot
mkdir -p "$O"
app/build/host/choppah_host tests/scenarios/backup.txt "$O"
SNAPSHOT_IMAGE="$O/snap.chbk" node tests/snapshot.test.mjs
