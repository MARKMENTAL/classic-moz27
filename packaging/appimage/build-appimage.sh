#!/bin/sh
set -eu

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
ROOT_DIR=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)

OUT_DIR="${OUT_DIR:-$ROOT_DIR/obj-x86_64/appimage}"
mkdir -p "$OUT_DIR"
OUT_DIR=$(CDPATH= cd -- "$OUT_DIR" && pwd)
APPDIR="${APPDIR:-$OUT_DIR/ClassicMoz27.AppDir}"
DEFAULT_VERSION=$(git -C "$ROOT_DIR" describe --tags --always --dirty 2>/dev/null ||
  git -C "$ROOT_DIR" rev-parse --short HEAD)
VERSION="${VERSION:-$DEFAULT_VERSION}"
OUTPUT="${OUTPUT:-$OUT_DIR/ClassicMoz27-${VERSION}-x86_64.AppImage}"

if [ -n "${APPIMAGETOOL:-}" ]; then
  APPIMAGE_TOOL=$APPIMAGETOOL
elif command -v appimagetool >/dev/null 2>&1; then
  APPIMAGE_TOOL=appimagetool
elif [ -x "$ROOT_DIR/.tools/appimagetool-x86_64.AppImage" ]; then
  APPIMAGE_TOOL="$ROOT_DIR/.tools/appimagetool-x86_64.AppImage"
else
  echo "build-appimage: appimagetool not found." >&2
  echo "  Install it, set APPIMAGETOOL=/path/to/appimagetool, or place the" >&2
  echo "  official appimagetool-x86_64.AppImage at .tools/appimagetool-x86_64.AppImage." >&2
  exit 1
fi

if [ ! -x "$APPIMAGE_TOOL" ] && ! command -v "$APPIMAGE_TOOL" >/dev/null 2>&1; then
  echo "build-appimage: APPIMAGETOOL is not executable: $APPIMAGE_TOOL" >&2
  exit 1
fi

APPDIR="$APPDIR" "$SCRIPT_DIR/stage-appdir.sh"

rm -f "$OUTPUT" "$OUTPUT.sha256"
ARCH=x86_64 APPIMAGE_EXTRACT_AND_RUN=1 \
  "$APPIMAGE_TOOL" --no-appstream "$APPDIR" "$OUTPUT"
chmod +x "$OUTPUT"

HASH=$(sha256sum "$OUTPUT" | awk '{print $1}')
BASENAME=$(basename "$OUTPUT")
printf '%s  %s\n' "$HASH" "$BASENAME" > "$OUTPUT.sha256"
(cd "$(dirname "$OUTPUT")" && sha256sum -c "$BASENAME.sha256" >/dev/null)

case "$OUTPUT" in
  *.AppImage) NOTES_OUTPUT="${OUTPUT%.AppImage}-release-notes.md" ;;
  *) NOTES_OUTPUT="$OUTPUT-release-notes.md" ;;
esac
"$ROOT_DIR/packaging/changelog/generate-release-notes.sh" \
  --appimage "$OUTPUT" --output "$NOTES_OUTPUT"

printf 'Built AppImage: %s\n' "$OUTPUT"
printf 'SHA-256: %s\n' "$HASH"
printf 'Checksum file: %s.sha256\n' "$OUTPUT"
printf 'Release notes: %s\n' "$NOTES_OUTPUT"
