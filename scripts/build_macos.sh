#!/usr/bin/env bash
# Build SH-101 Clone Universal (arm64 + x86_64) on macOS, then install the
# VST3 and AU bundles through the CMake post-build step and verify the AU.
set -euo pipefail

cd "$(dirname "$0")/.."

if [[ "$(uname -s)" != "Darwin" ]]; then
  echo "This script must run on macOS (Darwin). Current system: $(uname -s)" >&2
  echo "On Linux use the manual commands in README.md." >&2
  exit 1
fi

for tool in cmake xcodebuild; do
  if ! command -v "$tool" >/dev/null 2>&1; then
    echo "Missing required tool: $tool" >&2
    echo "Install Xcode Command Line Tools with: xcode-select --install" >&2
    exit 1
  fi
done

BUILD_DIR="${SH101_BUILD_DIR:-build-macos}"
BUILD_TYPE="${SH101_BUILD_TYPE:-Release}"
ARCHS="${SH101_ARCHS:-arm64;x86_64}"

if ! command -v ninja >/dev/null 2>&1; then
  echo "Ninja not found; using the default CMake generator (Unix Makefiles)."
  GENERATOR_ARGS=()
else
  GENERATOR_ARGS=(-G Ninja)
fi

cmake -S . -B "$BUILD_DIR" "${GENERATOR_ARGS[@]}" \
  -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
  -DCMAKE_OSX_ARCHITECTURES="$ARCHS" \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 \
  -DSH101_AUTO_INSTALL=ON

cmake --build "$BUILD_DIR" --config "$BUILD_TYPE" --parallel \
  --target SH101Clone_VST3 SH101Clone_AU SH101Clone_Standalone

VST3_SRC="$BUILD_DIR/SH101Clone_artefacts/$BUILD_TYPE/VST3/SH-101 Clone.vst3"
AU_SRC="$BUILD_DIR/SH101Clone_artefacts/$BUILD_TYPE/AU/SH-101 Clone.component"
VST3_DST="$HOME/Library/Audio/Plug-Ins/VST3/SH-101 Clone.vst3"
AU_DST="$HOME/Library/Audio/Plug-Ins/Components/SH-101 Clone.component"

echo
echo "Build artefacts:"
echo "  $VST3_SRC"
echo "  $AU_SRC"
echo
echo "Installed plug-ins:"
echo "  $VST3_DST"
echo "  $AU_DST"
echo

# The Post-Build step copies the bundles. Copy once more here as a safety net
# in case the generator did not run the custom command (e.g. up-to-date build).
mkdir -p "$HOME/Library/Audio/Plug-Ins/VST3" "$HOME/Library/Audio/Plug-Ins/Components"
if [[ -d "$VST3_SRC" ]]; then
  rm -rf "$VST3_DST"
  cp -R "$VST3_SRC" "$VST3_DST"
fi
if [[ -d "$AU_SRC" ]]; then
  rm -rf "$AU_DST"
  cp -R "$AU_SRC" "$AU_DST"
fi

killall -9 AudioComponentRegistrar 2>/dev/null || true
pluginkit -m -a -i com.customdsp.sh101clone >/dev/null 2>&1 || true

echo "Architecture check:"
lipo -info "$VST3_DST/Contents/MacOS/SH-101 Clone" 2>/dev/null || true
lipo -info "$AU_DST/Contents/MacOS/SH-101 Clone" 2>/dev/null || true

echo
echo "AU validation (auval -v aumu Sh01 Cdsp):"
if auval -v aumu Sh01 Cdsp; then
  echo "AU validation: PASS"
else
  echo "AU validation: FAILED — inspect the auval output above." >&2
  exit 2
fi

if command -v pluginval >/dev/null 2>&1; then
  echo
  echo "pluginval — VST3:"
  pluginval --strictness-level 8 --validate-in-process --verbose "$VST3_DST" || echo "pluginval VST3 reported issues." >&2
  echo "pluginval — AU:"
  pluginval --strictness-level 8 --validate-in-process --verbose "$AU_DST" || echo "pluginval AU reported issues." >&2
else
  echo
  echo "pluginval is not installed. Install with: brew install --cask pluginval"
fi

echo
echo "Done. Restart Ableton Live (or press Rescan in Settings -> Plug-Ins)."
