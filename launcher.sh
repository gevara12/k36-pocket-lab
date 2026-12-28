#!/bin/bash
# Native dArkOS port. All graphics and sound effects are inside the executable.
set -u
here=$(dirname -- "$(readlink -f -- "$0")")
cd -- "$here/pocket-@GAME@" || exit 1
export POCKET_PROFILE_DIR="$here/.pocket-lab/profiles"
export SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-kmsdrm}"
export SDL_VIDEO_KMSDRM_REQUIRE_DRM_MASTER=1
export SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS=1
export SDL_AUDIODRIVER=alsa AUDIODEV=default
unset SDL_AUDIO_DEVICE_NAME
export LC_ALL=C.UTF-8
ulimit -c 0 || true
# Read-only media still allow play. Display any save failure inside the game.
if [ -w . ] && : > "@GAME@.log"; then
    exec >> "@GAME@.log" 2>&1
fi
exec ./@GAME@
