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
  --remote NAME       Git remote whose branch tip is the baseline (default:
                      github when configured, otherwise origin)
  --range RANGE       Restrict generated notes to a local Git revision range
  --output FILE       Write Markdown to FILE instead of stdout
  --update-changelog  Update CHANGELOG.md in place from local Git history
  -h, --help          Show this help
EOF
}

APPIMAGE=
OUTPUT=
RANGE=
REMOTE=
UPDATE_CHANGELOG=0

while [ $# -gt 0 ]; do
  case "$1" in
    --appimage)
      [ $# -ge 2 ] || { usage >&2; exit 2; }
      APPIMAGE=$2
      shift 2
      ;;
    --remote)
      [ $# -ge 2 ] || { usage >&2; exit 2; }
      REMOTE=$2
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

BASE_REF=
BASE_COMMIT=
BASE_COMMIT_SHORT=
if [ -z "$RANGE" ]; then
  if [ -n "$REMOTE" ]; then
    if ! git remote get-url "$REMOTE" >/dev/null 2>&1; then
      echo "generate-release-notes: remote not found: $REMOTE" >&2
      exit 1
    fi
  elif git remote get-url github >/dev/null 2>&1; then
    REMOTE=github
  elif git remote get-url origin >/dev/null 2>&1; then
    REMOTE=origin
  else
    echo "generate-release-notes: no github or origin remote configured; use --remote NAME or --range RANGE" >&2
    exit 1
  fi

  if ! BRANCH=$(git symbolic-ref --short -q HEAD); then
    echo "generate-release-notes: detached HEAD; use --range RANGE" >&2
    exit 1
  fi

  BASE_REF="$REMOTE/$BRANCH"
  REMOTE_SHA=
  if REMOTE_OUTPUT=$(git ls-remote --heads "$REMOTE" "refs/heads/$BRANCH" 2>/dev/null); then
    REMOTE_LINES=$(printf '%s\n' "$REMOTE_OUTPUT" | sed '/^$/d' | wc -l | tr -d ' ')
    if [ "$REMOTE_LINES" -eq 1 ]; then
      REMOTE_SHA=$(printf '%s\n' "$REMOTE_OUTPUT" | awk 'NR == 1 { print $1 }')
      REMOTE_REF=$(printf '%s\n' "$REMOTE_OUTPUT" | awk 'NR == 1 { print $2 }')
      if [ "$REMOTE_REF" != "refs/heads/$BRANCH" ]; then
        REMOTE_SHA=
      fi
      case "$REMOTE_SHA" in
        ''|*[!0-9a-f]*) REMOTE_SHA= ;;
      esac
      if [ "${#REMOTE_SHA}" -ne 40 ]; then
        REMOTE_SHA=
      fi
    fi
  fi

  if [ -n "$REMOTE_SHA" ]; then
    BASE_COMMIT=$REMOTE_SHA
    if ! git cat-file -e "${BASE_COMMIT}^{commit}" 2>/dev/null; then
      if ! git fetch --no-tags --quiet "$REMOTE" "$BRANCH" 2>/dev/null; then
        echo "generate-release-notes: unable to fetch $BASE_REF ($BASE_COMMIT)" >&2
        exit 1
      fi
      if ! git cat-file -e "${BASE_COMMIT}^{commit}" 2>/dev/null; then
        echo "generate-release-notes: fetched $BASE_REF but commit $BASE_COMMIT is unavailable" >&2
        exit 1
      fi
    fi
  else
    echo "generate-release-notes: warning: could not determine $BASE_REF from remote $REMOTE; using local tracking ref" >&2
    if ! BASE_COMMIT=$(git rev-parse --verify -q "refs/remotes/$BASE_REF^{commit}"); then
      echo "generate-release-notes: no local tracking ref refs/remotes/$BASE_REF found; use --range RANGE" >&2
      exit 1
    fi
  fi

  BASE_COMMIT_SHORT=$(printf '%.7s' "$BASE_COMMIT")
  RANGE="$BASE_COMMIT..HEAD"
fi

if ! COMMIT_COUNT=$(git rev-list --count "$RANGE" 2>/dev/null); then
  echo "generate-release-notes: invalid revision range: $RANGE" >&2
  exit 1
fi

write_no_new_commits() {
  printf '# ClassicMoz27 Release Notes\n\n'
  printf 'Release notes generated from the local ClassicMoz27 Git repository.\n\n'
  printf '## Unreleased\n\n'
  if [ -n "$BASE_REF" ]; then
    printf 'No new commits since `%s` (`%s`).\n' "$BASE_REF" "$BASE_COMMIT_SHORT"
  else
    printf 'No new commits in range `%s`.\n' "$RANGE"
  fi
  if [ -n "$APPIMAGE_NAME" ]; then
    cat <<EOF

## AppImage Verification

**Artifact:** \`$APPIMAGE_NAME\`

**SHA-256:** \`$APPIMAGE_SHA256\`

Verify your downloaded AppImage before running it:

\`\`\`bash
sha256sum $APPIMAGE_NAME
\`\`\`

Compare the hash printed for your downloaded file with the SHA-256 above. If the hashes differ, do not run it.

Alternatively, use the sidecar file:

\`\`\`bash
sha256sum -c $APPIMAGE_NAME.sha256
\`\`\`
EOF
  fi
}

if [ "$COMMIT_COUNT" -eq 0 ]; then
  if [ "$UPDATE_CHANGELOG" -eq 1 ]; then
    if [ -n "$BASE_REF" ]; then
      echo "generate-release-notes: no new commits since $BASE_REF ($BASE_COMMIT_SHORT); CHANGELOG.md unchanged" >&2
    else
      echo "generate-release-notes: no commits in range $RANGE; CHANGELOG.md unchanged" >&2
    fi
    exit 0
  fi
  if [ -n "$OUTPUT" ]; then
    write_no_new_commits > "$OUTPUT"
  else
    write_no_new_commits
  fi
  exit 0
fi

run_git_changelog() {
  MODE=$1
  set -- --config-file "$CONFIG" --filter-commits "$RANGE" \
    --jinja-context only_latest=true \
    --jinja-context "document_title=ClassicMoz27 Release Notes"
  if [ -n "$BASE_REF" ]; then
    set -- "$@" --jinja-context "base_ref=$BASE_REF" \
      --jinja-context "base_commit=$BASE_COMMIT"
  fi
  if [ "$MODE" = update ]; then
    set -- "$@" --in-place --output "$ROOT_DIR/CHANGELOG.md"
  else
    if [ -n "$APPIMAGE_NAME" ]; then
      set -- "$@" --jinja-context "appimage_name=$APPIMAGE_NAME" \
        --jinja-context "appimage_sha256=$APPIMAGE_SHA256"
    fi
    if [ -n "$OUTPUT" ]; then
      set -- "$@" --output "$OUTPUT"
    fi
  fi
  git-changelog "$@"
}

if [ "$UPDATE_CHANGELOG" -eq 1 ]; then
  run_git_changelog update
fi

run_git_changelog output
