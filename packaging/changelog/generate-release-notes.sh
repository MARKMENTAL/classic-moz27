#!/bin/sh
set -eu

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
ROOT_DIR=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)
CONFIG="$ROOT_DIR/.git-changelog.toml"

usage() {
  cat <<'EOF'
Usage: generate-release-notes.sh [OPTIONS]

Generate forge-agnostic Markdown release notes from the local Git repository.

Options:
  --appimage PATH     Include AppImage verification details for PATH
  --range RANGE       Restrict generated notes to a local Git revision range
  --output FILE       Write Markdown to FILE instead of stdout
  --update-changelog  Update CHANGELOG.md in place from local Git history
  -h, --help          Show this help
EOF
}

APPIMAGE=
OUTPUT=
RANGE=
UPDATE_CHANGELOG=0

while [ $# -gt 0 ]; do
  case "$1" in
    --appimage)
      [ $# -ge 2 ] || { usage >&2; exit 2; }
      APPIMAGE=$2
      shift 2
      ;;
    --range)
      [ $# -ge 2 ] || { usage >&2; exit 2; }
      RANGE=$2
      shift 2
      ;;
    --output)
      [ $# -ge 2 ] || { usage >&2; exit 2; }
      OUTPUT=$2
      shift 2
      ;;
    --update-changelog)
      UPDATE_CHANGELOG=1
      shift
      ;;
    -h|--help)
      usage
      exit 0
      ;;
    *)
      echo "generate-release-notes: unknown option: $1" >&2
      usage >&2
      exit 2
      ;;
  esac
done

if [ "$UPDATE_CHANGELOG" -eq 1 ] && [ -n "$RANGE" ]; then
  echo "generate-release-notes: --update-changelog cannot be combined with --range" >&2
  exit 2
fi

if ! command -v git-changelog >/dev/null 2>&1; then
  echo "generate-release-notes: git-changelog not found in PATH" >&2
  echo "  Install it with: pipx install git-changelog" >&2
  exit 1
fi

abspath() {
  case "$1" in
    /*) printf '%s\n' "$1" ;;
    *) printf '%s/%s\n' "$(pwd)" "$1" ;;
  esac
}

APPIMAGE_NAME=
APPIMAGE_SHA256=
if [ -n "$APPIMAGE" ]; then
  APPIMAGE=$(abspath "$APPIMAGE")
  if [ ! -f "$APPIMAGE" ]; then
    echo "generate-release-notes: AppImage not found: $APPIMAGE" >&2
    exit 1
  fi
  APPIMAGE_NAME=$(basename "$APPIMAGE")
  APPIMAGE_SHA256=$(sha256sum "$APPIMAGE" | awk '{print $1}')
  if [ -f "$APPIMAGE.sha256" ]; then
    EXPECTED=$(awk 'NR == 1 { print $1 }' "$APPIMAGE.sha256")
    if [ "$EXPECTED" != "$APPIMAGE_SHA256" ]; then
      echo "generate-release-notes: SHA-256 sidecar mismatch for $APPIMAGE" >&2
      exit 1
    fi
  fi
fi

if [ -n "$OUTPUT" ]; then
  OUTPUT=$(abspath "$OUTPUT")
  mkdir -p "$(dirname "$OUTPUT")"
fi

cd "$ROOT_DIR"

if [ "$UPDATE_CHANGELOG" -eq 1 ]; then
  git-changelog --config-file "$CONFIG" --in-place --output "$ROOT_DIR/CHANGELOG.md"
fi

set -- --config-file "$CONFIG"
if [ -n "$RANGE" ]; then
  set -- "$@" --filter-commits "$RANGE"
fi
set -- "$@" --jinja-context only_latest=true \
  --jinja-context "document_title=ClassicMoz27 Release Notes"
if [ -n "$APPIMAGE_NAME" ]; then
  set -- "$@" --jinja-context "appimage_name=$APPIMAGE_NAME" \
    --jinja-context "appimage_sha256=$APPIMAGE_SHA256"
fi
if [ -n "$OUTPUT" ]; then
  set -- "$@" --output "$OUTPUT"
fi

git-changelog "$@"
