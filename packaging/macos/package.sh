#!/bin/bash
# LNvox - AGPL-3.0-only
# package.sh <LNvox_artefacts/Release> <version> <dossier de sortie>
set -euo pipefail
artefacts=$1; version=$2; out=$3
here=$(cd "$(dirname "$0")/../.." && pwd)
root=$(mktemp -d); trap 'rm -rf "$root"' EXIT
plugins="$root/files/Library/Audio/Plug-Ins"
mkdir -p "$plugins/VST3" "$plugins/Components" "$plugins/CLAP" "$root/files/Applications" "$out"
cp -R "$artefacts/VST3/LNvox.vst3" "$plugins/VST3/"
cp -R "$artefacts/AU/LNvox.component" "$plugins/Components/"
cp -R "$artefacts/CLAP/LNvox.clap" "$plugins/CLAP/"
cp -R "$artefacts/Standalone/LNvox.app" "$root/files/Applications/"
# Signature locale seulement : sans compte Apple payant, macOS affichera un avertissement a l'ouverture.
for bundle in "$plugins"/*/LNvox.* "$root/files/Applications/LNvox.app"; do
  mkdir -p "$bundle/Contents/Resources"
  cp "$here/LICENSE" "$here/THIRD-PARTY-NOTICES.txt" "$bundle/Contents/Resources/"
  codesign --force --deep --sign - "$bundle"
  codesign --verify --strict "$bundle"
done
# Sans cela, l'installateur peut "suivre" une copie de l'app deplacee ailleurs. Seules les apps ont ce reglage.
pkgbuild --analyze --root "$root/files" "$root/components.plist" >/dev/null
i=0
while /usr/libexec/PlistBuddy -c "Print :$i" "$root/components.plist" >/dev/null 2>&1; do
  if /usr/libexec/PlistBuddy -c "Print :$i:BundleIsRelocatable" "$root/components.plist" >/dev/null 2>&1; then
    /usr/libexec/PlistBuddy -c "Set :$i:BundleIsRelocatable false" "$root/components.plist"
  fi
  i=$((i + 1))
done
pkgbuild --root "$root/files" --component-plist "$root/components.plist" --identifier com.lnkhey.lnvox.pkg \
  --version "$version" --install-location / "$out/LNvox-$version-macOS.pkg"
