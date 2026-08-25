#!/bin/sh
# prntf AppImage launcher: make the bundled Qt libraries and plugins take
# precedence over any system installation.
HERE="$(dirname "$(readlink -f "$0")")"
export LD_LIBRARY_PATH="$HERE/usr/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export QT_PLUGIN_PATH="$HERE/usr/plugins"
exec "$HERE/usr/bin/prntf" "$@"
