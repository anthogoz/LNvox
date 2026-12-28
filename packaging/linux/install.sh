#!/bin/sh
# Installs LNvox for the current user. Run "./install.sh remove" to uninstall.
set -eu
cd "$(dirname "$0")"
bin="$HOME/.local/bin"
rm -rf "$HOME/.vst3/LNvox.vst3" "$HOME/.lv2/LNvox.lv2" "$HOME/.clap/LNvox.clap" "$bin/LNvox"
if [ "${1:-}" = remove ]; then echo "LNvox removed."; exit 0; fi
mkdir -p "$HOME/.vst3" "$HOME/.lv2" "$HOME/.clap" "$bin"
cp -R LNvox.vst3 "$HOME/.vst3/"
cp -R LNvox.lv2 "$HOME/.lv2/"
cp LNvox.clap "$HOME/.clap/"
cp LNvox "$bin/"
echo "LNvox installed. Rescan plugins in your DAW, or run $bin/LNvox."
