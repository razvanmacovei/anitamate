#!/usr/bin/env bash
# The firmware version, from the last v* tag. On the tag itself: the tag ("v1.10.1"). Past it: a pre-release of the
# next patch ("v1.10.0-6-gabc1234" becomes "v1.10.1-<commits>-gabc1234"), so a build after a tag always reads newer than any
# build before it, whatever the commit count (a moved tag reset the count once: v1.10.0-82 then v1.10.0-6).
# Used by the firmware build (scripts/auto_firmware_version.py) and the nightly workflow, so both agree.
set -euo pipefail
v="$(git describe --tags --dirty --match 'v*')"
# The count is every commit on the branch, not since the tag: it only grows, so moving a tag never makes a newer
# build read older (v1.10.1-7 was installed, then v1.10.0 moved onto that commit and the count would restart at 1).
if [[ "$v" =~ ^v([0-9]+)\.([0-9]+)\.([0-9]+)-[0-9]+-(g.*)$ ]]; then
    v="v${BASH_REMATCH[1]}.${BASH_REMATCH[2]}.$((BASH_REMATCH[3] + 1))-$(git rev-list --count HEAD)-${BASH_REMATCH[4]}"
fi
echo "$v"
