#!/usr/bin/env bash
# Installs In-Your-Phase (VST3 + CLAP) for the current user, or for everyone with --system.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
VST3="$HOME/.vst3"; CLAP="$HOME/.clap"
if [ "${1:-}" = "--system" ]; then VST3="/usr/lib/vst3"; CLAP="/usr/lib/clap"; fi
mkdir -p "$VST3" "$CLAP"; rm -rf "$VST3/In-Your-Phase.vst3"
cp -R "$HERE/VST3/In-Your-Phase.vst3" "$VST3/"; cp "$HERE/CLAP/In-Your-Phase.clap" "$CLAP/"
echo "Installed VST3 to $VST3 and CLAP to $CLAP"
