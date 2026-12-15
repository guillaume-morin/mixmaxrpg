#!/bin/sh
# play.sh -- update to the latest version, build, then start MinMaxRPG.
# Usage: ./play.sh   (from anywhere; saves are never touched)
set -e
cd "$(dirname "$0")"

for tool in git cmake make cc; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        echo "Missing '$tool'. See the Quick play section of README.md (step 1)." >&2
        exit 1
    fi
done

# Get the latest code. Keep playing the current version if offline or if
# local changes block the update.
git pull --ff-only || echo "Could not update; starting the current version."

make run
