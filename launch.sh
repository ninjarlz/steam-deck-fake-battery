#!/usr/bin/env bash
set -e

if (( $# == 0 )); then
    printf 'Usage: %s COMMAND [ARG ...]\n' "$0" >&2
    exit 2
fi

directory=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)
library="$directory/libfakebattery.so"
if [[ ! -r $library || $library == *:* || $library =~ [[:space:]] ]]; then
    printf 'Cannot preload library (missing, unreadable, or path contains a separator): %s\n' "$library" >&2
    exit 1
fi

export FAKE_BATTERY=1
export LD_PRELOAD="$library${LD_PRELOAD:+:$LD_PRELOAD}"
exec "$@"
