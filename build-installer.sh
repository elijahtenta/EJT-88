#!/bin/bash
# Builds the plugin for Apple silicon and Intel Macs, then makes "<name> Installer.dmg" with a one-click installer.
# Usage: ./build-installer.sh [output folder]   (default: ~/Downloads)
set -euo pipefail
SRC="$(cd "$(dirname "$0")" && pwd)"
NAME="$(sed -n 's/^set(PLUGIN_TITLE "\(.*\)")/\1/p' "$SRC/CMakeLists.txt")"
MAKER="$(sed -n 's/^set(PLUGIN_MAKER "\(.*\)")/\1/p' "$SRC/CMakeLists.txt")"
VERSION="$(sed -n 's/^project(Plugin VERSION \([0-9.]*\).*/\1/p' "$SRC/CMakeLists.txt")"
ID="$(sed -n 's/^  BUNDLE_ID "\(.*\)"/\1/p' "$SRC/CMakeLists.txt")"
[ -n "$NAME" ] && [ -n "$MAKER" ] && [ -n "$VERSION" ] && [ -n "$ID" ] || { echo "Could not read the name, maker, version or ID from CMakeLists.txt"; exit 1; }
OUT="${1:-$HOME/Downloads}/$NAME Installer.dmg"
WORK="$(mktemp -d "${TMPDIR:-/tmp}/plugin-installer.XXXXXX")"
[ -e "$OUT" ] && { echo "Already there, not overwriting: $OUT"; exit 1; }

# PLUGIN_COPY is off, so the build itself doesn't touch the installed plugin.
cmake -S "$SRC" -B "$WORK/build" -DCMAKE_BUILD_TYPE=Release -DPLUGIN_COPY=OFF
cmake --build "$WORK/build" --config Release --target Plugin_AU --parallel

mkdir -p "$WORK/root" "$WORK/scripts" "$WORK/dmg"
ditto "$WORK/build/Plugin_artefacts/Release/AU/$NAME.component" "$WORK/root/$NAME.component"
codesign --force --deep --sign - "$WORK/root/$NAME.component"
codesign --verify --deep --strict "$WORK/root/$NAME.component"

# Without this, the installer would update any other copy of the plugin it finds (such as a build folder).
pkgbuild --analyze --root "$WORK/root" "$WORK/component.plist"
for key in BundleIsRelocatable BundleIsVersionChecked; do
  /usr/libexec/PlistBuddy -c "Set :0:$key false" "$WORK/component.plist" 2>/dev/null ||
    /usr/libexec/PlistBuddy -c "Add :0:$key bool false" "$WORK/component.plist"
done

# After installing: takes out this same plugin under an older name (0.1.0 was COMPRESSOR.component), since two copies with one
# code clash. Then makes macOS look for new plugins, so Logic sees it the next time it opens. "$2" is the folder it was installed to.
cat > "$WORK/scripts/postinstall" <<SH
#!/bin/bash
NAME="$NAME"; ID="$ID"
SH
cat >> "$WORK/scripts/postinstall" <<'SH'
if [ -n "$2" ] && [ -d "$2/$NAME.component" ]; then
  for old in "$2"/*.component; do
    [ "$old" != "$2/$NAME.component" ] && [ ! -L "$old" ] || continue
    [ "$(/usr/libexec/PlistBuddy -c 'Print :CFBundleIdentifier' "$old/Contents/Info.plist" 2>/dev/null)" = "$ID" ] && rm -rf "$old"
  done
fi
killall -9 AudioComponentRegistrar 2>/dev/null
exit 0
SH
chmod +x "$WORK/scripts/postinstall"

pkgbuild --root "$WORK/root" --component-plist "$WORK/component.plist" --scripts "$WORK/scripts" \
  --identifier "$ID.installer" --version "$VERSION" \
  --install-location "/Library/Audio/Plug-Ins/Components" "$WORK/component.pkg"

cat > "$WORK/distribution.xml" <<XML
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
  <title>$NAME</title>
  <options customize="never" require-scripts="false" hostArchitectures="arm64,x86_64"/>
  <domains enable_anywhere="false" enable_currentUserHome="true" enable_localSystem="true"/>
  <volume-check><allowed-os-versions><os-version min="12.0"/></allowed-os-versions></volume-check>
  <choices-outline><line choice="default"/></choices-outline>
  <choice id="default" title="$NAME"><pkg-ref id="$ID.installer"/></choice>
  <pkg-ref id="$ID.installer" version="$VERSION">component.pkg</pkg-ref>
</installer-gui-script>
XML
productbuild --distribution "$WORK/distribution.xml" --package-path "$WORK" "$WORK/dmg/Install $NAME.pkg"

cat > "$WORK/dmg/Read me.txt" <<TXT
$NAME - compressor for vocals (Audio Unit) for Logic Pro and GarageBand
Runs on Apple silicon and Intel Macs with macOS 12 or later.

1. Double-click "Install $NAME.pkg" and follow the steps.
   "Install for me only" needs no password.
2. If macOS says it can't check the installer, close that message, open
   System Settings > Privacy & Security, scroll down and click Open Anyway.
   On older macOS, Control-click the installer and choose Open.
3. Quit and reopen Logic. On a vocal track, click an Audio FX slot, then
   choose Audio Units > $MAKER > $NAME.
4. Play the vocal and press MATCH MY VOICE once. Then pick a preset.

To remove it, delete $NAME.component from Library/Audio/Plug-Ins/Components.
TXT
# The fonts and libraries inside the plugin ask that their licences travel with it.
JUCE="$WORK/build/_deps/juce-src/modules"
mkdir "$WORK/dmg/Licences"
cp "$SRC"/Assets/*-LICENSE.txt "$WORK/dmg/Licences/"
cp "$JUCE/juce_audio_plugin_client/AU/AudioUnitSDK/LICENSE.txt" "$WORK/dmg/Licences/AudioUnitSDK-LICENSE.txt"
cp "$JUCE/juce_audio_formats/codecs/flac/Flac Licence.txt" "$WORK/dmg/Licences/FLAC-LICENSE.txt"
cp "$JUCE/juce_audio_formats/codecs/oggvorbis/Ogg Vorbis Licence.txt" "$WORK/dmg/Licences/OggVorbis-LICENSE.txt"
cp "$JUCE/juce_graphics/image_formats/jpglib/README" "$WORK/dmg/Licences/JPEG-README.txt"
cp "$JUCE/juce_graphics/image_formats/pnglib/LICENSE" "$WORK/dmg/Licences/PNG-LICENSE.txt"
cp "$JUCE/juce_graphics/fonts/harfbuzz/COPYING" "$WORK/dmg/Licences/HarfBuzz-LICENSE.txt"
cp "$JUCE/juce_graphics/unicode/sheenbidi/LICENSE" "$WORK/dmg/Licences/SheenBidi-LICENSE.txt"
cp "$JUCE/juce_core/zip/zlib/README" "$WORK/dmg/Licences/zlib-README.txt"

hdiutil create -volname "$NAME" -srcfolder "$WORK/dmg" -format UDZO "$OUT"
hdiutil verify "$OUT"
echo "Package: $WORK/dmg/Install $NAME.pkg"
echo "Done: $OUT"
