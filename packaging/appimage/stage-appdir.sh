#!/bin/sh
set -eu

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
ROOT_DIR=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)

DIST_BIN="${DIST_BIN:-$ROOT_DIR/obj-x86_64/dist/bin}"
APPDIR="${APPDIR:-$ROOT_DIR/obj-x86_64/appimage/ClassicMoz27.AppDir}"
LOGO_SOURCE="$ROOT_DIR/mozilla/xpfe/global/resources/content/classicmoz27logo.gif"

if [ ! -x "$DIST_BIN/classicmoz27-bin" ]; then
  echo "stage-appdir: missing runtime binary $DIST_BIN/classicmoz27-bin" >&2
  echo "stage-appdir: build the application first with: make -C $ROOT_DIR/obj-x86_64 -j8" >&2
  exit 1
fi

if [ ! -f "$LOGO_SOURCE" ]; then
  echo "stage-appdir: missing logo source $LOGO_SOURCE" >&2
  exit 1
fi

if command -v magick >/dev/null 2>&1; then
  ICON_TOOL=magick
elif command -v convert >/dev/null 2>&1; then
  ICON_TOOL=convert
else
  echo "stage-appdir: ImageMagick (magick or convert) is required for the icon" >&2
  exit 1
fi

if ! command -v python3 >/dev/null 2>&1; then
  echo "stage-appdir: python3 is required for shared-library staging" >&2
  exit 1
fi

rm -rf "$APPDIR"
mkdir -p "$APPDIR/usr/bin" "$APPDIR/usr/lib/classicmoz27" \
         "$APPDIR/usr/share/applications" \
         "$APPDIR/usr/share/icons/hicolor/256x256/apps"

# Copy runtime files with symlinks dereferenced; the build-tree dist/bin
# contains symlinks back into obj-x86_64 and the source tree.
cp -aL "$DIST_BIN/." "$APPDIR/usr/lib/classicmoz27/"
rm -f "$APPDIR/usr/lib/classicmoz27/classicmoz27" \
      "$APPDIR/usr/lib/classicmoz27/run-mozilla.sh"

python3 "$SCRIPT_DIR/stage-libs.py" "$APPDIR/usr/lib/classicmoz27"

install -m 755 "$SCRIPT_DIR/AppRun" "$APPDIR/AppRun"
ln -s ../../AppRun "$APPDIR/usr/bin/classicmoz27"
install -m 644 "$SCRIPT_DIR/classicmoz27.desktop" "$APPDIR/classicmoz27.desktop"
install -m 644 "$SCRIPT_DIR/classicmoz27.desktop" \
  "$APPDIR/usr/share/applications/classicmoz27.desktop"

"$ICON_TOOL" "$LOGO_SOURCE" -background none -resize 256x256 \
  "$APPDIR/usr/share/icons/hicolor/256x256/apps/classicmoz27.png"
cp "$APPDIR/usr/share/icons/hicolor/256x256/apps/classicmoz27.png" \
   "$APPDIR/classicmoz27.png"
ln -s classicmoz27.png "$APPDIR/.DirIcon"

printf 'Staged AppDir at %s\n' "$APPDIR"
