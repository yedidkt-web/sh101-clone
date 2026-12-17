#!/usr/bin/env bash
# Install the VST3 and AU bundles that were built by GitHub Actions.
#
# Usage:
#   1. Download the "macos-vst3-au-plugins" artifact and unzip it so that
#      "SH-101 Clone.vst3.zip" and "SH-101 Clone.component.zip" are together.
#   2. Run: ./scripts/install_macos_artifacts.sh [folder-with-zips]
#      Default folder: ~/Downloads/macos-vst3-au-plugins
set -euo pipefail

if [[ "$(uname -s)" != "Darwin" ]]; then
  echo "This script must run on macOS (Darwin). Current system: $(uname -s)" >&2
  exit 1
fi

SRC_DIR="${1:-$HOME/Downloads/macos-vst3-au-plugins}"
VST3_ZIP="$SRC_DIR/SH-101 Clone.vst3.zip"
AU_ZIP="$SRC_DIR/SH-101 Clone.component.zip"

for f in "$VST3_ZIP" "$AU_ZIP"; do
  if [[ ! -f "$f" ]]; then
    echo "Missing file: $f" >&2
    echo "Unzip the 'macos-vst3-au-plugins' artifact from GitHub Actions and pass its folder." >&2
    exit 1
  fi
done

TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

ditto -x -k "$VST3_ZIP" "$TMP/vst3"
ditto -x -k "$AU_ZIP" "$TMP/au"

VST3_BUNDLE="$(find "$TMP/vst3" -maxdepth 2 -name '*.vst3' -type d | head -n 1)"
AU_BUNDLE="$(find "$TMP/au" -maxdepth 2 -name '*.component' -type d | head -n 1)"

if [[ -z "$VST3_BUNDLE" || -z "$AU_BUNDLE" ]]; then
  echo "Could not find the .vst3 and .component bundles inside the zips." >&2
  exit 1
fi

VST3_DST="$HOME/Library/Audio/Plug-Ins/VST3/SH-101 Clone.vst3"
AU_DST="$HOME/Library/Audio/Plug-Ins/Components/SH-101 Clone.component"

mkdir -p "$HOME/Library/Audio/Plug-Ins/VST3" "$HOME/Library/Audio/Plug-Ins/Components"
rm -rf "$VST3_DST" "$AU_DST"
cp -R "$VST3_BUNDLE" "$VST3_DST"
cp -R "$AU_BUNDLE" "$AU_DST"

echo "Installed:"
echo "  $VST3_DST"
echo "  $AU_DST"
echo "Architectures:"
lipo -info "$VST3_DST/Contents/MacOS/SH-101 Clone" || true
lipo -info "$AU_DST/Contents/MacOS/SH-101 Clone" || true

killall -9 AudioComponentRegistrar 2>/dev/null || true
pluginkit -m -a -i com.customdsp.sh101clone >/dev/null 2>&1 || true

echo
echo "AU check (auval -v aumu Sh01 Cdsp):"
if auval -v aumu Sh01 Cdsp; then
  echo "AU validation: PASS"
else
  echo "AU validation: FAILED" >&2
  exit 2
fi

echo
echo "Done. Open Ableton Live and rescan plug-ins."
