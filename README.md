# ClassicMoz27

ClassicMoz27 is a modern Linux port of **Mozilla 1.0 (2002)** for x86_64 Linux,
using the GTK2 toolkit backend and the classic Mozilla UI. The source lives in
`mozilla/`; the application is branded as `ClassicMoz27` and uses
`~/.classicmoz27` for its profile data.

The current bring-up target is Debian 13 amd64 with GCC/G++ 14 and GTK 2.24.
The build intentionally keeps the legacy C/C++ dialects (`gnu89` / `gnu++98`)
and in-tree graphics/crypto stack while patching only what modern compilers,
glibc, and Linux require.

## Prerequisites

On Debian 13, install the compiler, GTK2, libIDL, X11, and archive tools:

```bash
sudo apt-get update
sudo apt-get install -y \
  build-essential gcc-14 g++-14 python3 \
  libgtk2.0-dev libglib2.0-dev libidl-dev \
  libx11-dev pkg-config zip unzip perl
```

Notes:

- GCC/G++ 14.2 is the validated compiler. Clang has not been validated yet.
- The pre-generated `mozilla/configure` is used for a normal build; Autoconf
  2.13 is only needed if you regenerate `configure` from
  `mozilla/configure.in`. Use the local Autoconf 2.13 binary at
  `.tools/autoconf-2.13/bin/autoconf`, not the system Autoconf (2.72 on
  Debian 13).
- The repo-local `.mozconfig` disables mail/news, LDAP, accessibility, Xprint,
  JSD, extensions, crypto/PSM, FreeType, and Xft.

For AppImage packaging and release-note generation, also ensure ImageMagick,
Python 3, and `git-changelog` are available:

```bash
sudo apt-get install -y imagemagick
pipx install git-changelog
```

The `appimagetool` utility is not bundled; provide it via `APPIMAGETOOL`,
`PATH`, or an ignored `.tools/appimagetool-x86_64.AppImage` download.

## Configure and Build

From the repository root:

```bash
mkdir -p obj-x86_64
cd obj-x86_64
MOZCONFIG="$PWD/../.mozconfig" ../mozilla/configure
make -j"$(nproc)"
```

The build is out-of-tree. The resulting binaries, libraries, chrome, and
component modules are under `obj-x86_64/dist/`:

- `obj-x86_64/dist/bin/classicmoz27-bin` - browser binary
- `obj-x86_64/dist/bin/classicmoz27` - launcher shell script
- `obj-x86_64/dist/lib/` - shared libraries
- `obj-x86_64/dist/bin/components/` - XPCOM components

If you edit `mozilla/configure.in`, regenerate the configure script with the
local Autoconf 2.13 before reconfiguring:

```bash
cd mozilla
../.tools/autoconf-2.13/bin/autoconf
```

## Build ID and Version Display

The displayed Build ID in the browser window title and the `about:` page is the
current 12-character Git commit ID (`git rev-parse --short=12 HEAD`), generated
at build time by `mozilla/config/build_commit.py`. It appears as
`Build ID: <commit-id>` in the title and immediately below the AMD64 port line
on `about:`. If Git metadata is unavailable, the generator falls back to
`0000000000`. Python 3 is required for build-ID and `about:` page generation;
the internal numeric `NS_BUILD_ID` used by XPInstall/component autoregistration
remains separate from the displayed commit ID.

## Install

The configure default prefix is `/usr/local`. To stage an install first without
writing to the system prefix:

```bash
# From the repository root
make -C obj-x86_64 install DESTDIR=/tmp/classicmoz27-stage
```

This places the application under
`/tmp/classicmoz27-stage/usr/local/` (for example
`/tmp/classicmoz27-stage/usr/local/bin/classicmoz27` and the runtime under
`/usr/local/lib/mozilla-1.0.0` inside the stage). To install into the configured
prefix directly:

```bash
make -C obj-x86_64 install
```

To use a different installation prefix, add an `ac_add_options --prefix=/path`
line to `.mozconfig` and reconfigure before building.

The installed launcher knows the configured lib directory. For a staged
`DESTDIR` install, point `MOZILLA_FIVE_HOME` at the staged runtime directory:

```bash
STAGE=/tmp/classicmoz27-stage/usr/local
DISPLAY=:0 \
MOZILLA_FIVE_HOME="$STAGE/lib/mozilla-1.0.0" \
"$STAGE/bin/classicmoz27" -P smoke \
  "file://$PWD/tests/classicmoz27-smoke.html"
```

After a normal install into `/usr/local`, run:

```bash
DISPLAY=:0 /usr/local/bin/classicmoz27 -P smoke \
  "file://$PWD/tests/classicmoz27-smoke.html"
```

## Run from the Build Tree

The direct binary uses the build-tree `dist/bin` as its home and needs the
build-tree libraries:

```bash
# From the repository root
export MOZILLA_FIVE_HOME="$PWD/obj-x86_64/dist/bin"
export LD_LIBRARY_PATH="$PWD/obj-x86_64/dist/lib"
export DISPLAY=:0

./obj-x86_64/dist/bin/classicmoz27-bin -P smoke \
  "file://$PWD/tests/classicmoz27-smoke.html"
```

If you are using a fresh `HOME` and have not created the `smoke` profile yet,
create it once first. This legacy create-profile command creates the profile
and then exits with a nonzero status:

```bash
HOME=/tmp/classicmoz27-home \
MOZILLA_FIVE_HOME="$PWD/obj-x86_64/dist/bin" \
LD_LIBRARY_PATH="$PWD/obj-x86_64/dist/lib" \
./obj-x86_64/dist/bin/classicmoz27-bin -CreateProfile smoke
```

You can also use your existing profile (omit `-P smoke`) or start the profile
manager with `-ProfileManager`. Use `-CreateProfile`, `-P`, and
`-ProfileManager` as shown; profile data is stored under
`~/.classicmoz27/`.

## Build x86_64 AppImage

After building the tree, stage a self-contained AppDir and package it:

```bash
packaging/appimage/build-appimage.sh
```

The script stages runtime files from `obj-x86_64/dist/bin`, dereferences
build-tree symlinks, bundles the required non-glibc shared libraries, creates
desktop/icon metadata, and runs `appimagetool` with architecture `x86_64`.
Artifacts are written under ignored `obj-x86_64/appimage/`:

- `ClassicMoz27.AppDir/` — staged self-contained AppDir
- `ClassicMoz27-<version>-x86_64.AppImage`
- `ClassicMoz27-<version>-x86_64.AppImage.sha256`
- `ClassicMoz27-<version>-release-notes.md`

Run the resulting AppImage directly, or via the extract-and-run fallback when
FUSE is unavailable:

```bash
./obj-x86_64/appimage/ClassicMoz27-<version>-x86_64.AppImage \
  "file://$PWD/tests/classicmoz27-smoke.html"

APPIMAGE_EXTRACT_AND_RUN=1 \
  ./obj-x86_64/appimage/ClassicMoz27-<version>-x86_64.AppImage \
  "file://$PWD/tests/classicmoz27-smoke.html"
```

The AppImage preserves normal `~/.classicmoz27` profile storage and does not
change the build-tree installation. `APPIMAGETOOL` may point to an installed
tool, or an official `appimagetool-x86_64.AppImage` can be placed at
`.tools/appimagetool-x86_64.AppImage`.

## Generate Release Notes

Release notes are generated locally from the Git history with `git-changelog`
and the forge-agnostic configuration in `.git-changelog.toml`. No GitHub,
GitLab, Forgejo, or other remote API is used, and generated notes contain no
forge-specific links. By default the script compares the current branch with
the latest tip of the `github` remote (or `origin` when no `github` remote is
configured) and generates notes for commits after that remote tip. The
generated header states the baseline, for example:

```markdown
Changes since `github/main` (`ae62446`).
```

```bash
# Generate release notes since the github (or origin) remote tip
packaging/changelog/generate-release-notes.sh

# Check a specific remote instead
packaging/changelog/generate-release-notes.sh \
  --remote origin \
  --output /tmp/classicmoz27-release-notes.md

# Update the tracked CHANGELOG.md and write release notes for the latest entry
packaging/changelog/generate-release-notes.sh \
  --update-changelog \
  --output /tmp/classicmoz27-release-notes.md

# Generate notes for a specific local revision range (skips remote lookup)
packaging/changelog/generate-release-notes.sh \
  --range v0.1.0..HEAD \
  --output /tmp/classicmoz27-release-notes.md

# Include AppImage SHA-256 and verification instructions
packaging/changelog/generate-release-notes.sh \
  --appimage obj-x86_64/appimage/ClassicMoz27-<version>-x86_64.AppImage \
  --output obj-x86_64/appimage/ClassicMoz27-<version>-release-notes.md
```

The baseline is determined with `git ls-remote` against the selected remote
branch; if the remote tip object is not available locally, the script fetches
that branch first. When remote lookup fails (for example while offline), the
script warns on stderr and falls back to the local
`refs/remotes/<remote>/<branch>` tracking ref. If neither the remote nor a
local tracking ref can be resolved, it exits with an error and suggests
`--range`. `--range` always bypasses remote detection. `--update-changelog`
uses the same automatic baseline range and cannot be combined with `--range`;
if there are no new commits, it leaves `CHANGELOG.md` unchanged.

When `--appimage` is supplied, the script recomputes the SHA-256 directly from
the AppImage, verifies the matching `.sha256` sidecar when present, and embeds
the filename, hash, and verification commands in the release notes.

## JavaScript Policy and Editor Scope

ClassicMoz27 disables page JavaScript by default. The **Advanced → Scripts &
Windows** preferences panel provides:

- **Allowed public HTTP sites:** add an `http://` URL or hostname only after
  the system resolver, `1.1.1.1`, and `8.8.8.8` agree on the same non-empty set
  of public A/AAAA addresses. The approved address set is pinned in the
  profile. If the system resolver later returns a different set or fails, the
  site is marked `Needs review`, JavaScript is disabled for it, and a
  yellow/gold caution box asks you to review the site from a more secure
  browser before re-approving it.
- **Separate local toggles:** LAN, localhost, and `file://` JavaScript are
  independent, default-off checkboxes. Public hostnames that resolve to
  private or loopback addresses do not gain local permissions.
- **Fail-closed checks:** non-HTTP public schemes, raw IP literals, resolver
  disagreement, timeout, malformed or truncated DNS responses, and blocked
  outbound port 53 are refused. Plaintext DNS consensus is not DNSSEC/DoT/DoH;
  modern TLS remains deferred (TD-004).

The `about:` page displays the browser User-Agent and a read-only summary of
this policy: green `YES` / red `NO` statuses for LAN, localhost, and `file://`
JavaScript, plus the allowed public HTTP sites with their current
enabled/needs-review state and approved IP addresses. The page reads the
current policy state on load and has no profile or DNS side effects; changing
settings and rechecking DNS remain in **Advanced → Scripts & Windows**.

The Composer application and WYSIWYG HTML editor were removed. The legacy
plaintext editor core remains only for HTML form text controls; mail/news stays
disabled in `.mozconfig` (TD-008).

The JavaScript site policy service can also be exercised in `xpcshell`:

```bash
cat > /tmp/js-policy-smoke.js <<'EOF'
var p = Components.classes["@mozilla.org/javascript/site-policy;1"]
  .getService(Components.interfaces.nsIJavascriptSitePolicy);
print("sites=" + p.siteCount + " add=" + p.addSite("http://example.com/"));
EOF
MOZILLA_FIVE_HOME="$PWD/obj-x86_64/dist/bin" \
LD_LIBRARY_PATH="$PWD/obj-x86_64/dist/lib" \
./obj-x86_64/dist/bin/xpcshell /tmp/js-policy-smoke.js
```

For a browser beacon test, serve `tests/` over plain HTTP, add the site (or
enable the localhost toggle for `127.0.0.1`), and check whether
`GET /js-ran.png` appears in the HTTP server log.

## Testing

The following commands are run from the repository root with the build-tree
environment:

```bash
export MOZILLA_FIVE_HOME="$PWD/obj-x86_64/dist/bin"
export LD_LIBRARY_PATH="$PWD/obj-x86_64/dist/lib"
```

Low-level XPTCall tests (not built by the default target):

```bash
make -C obj-x86_64/xpcom/reflect/xptcall/tests
./obj-x86_64/dist/bin/TestXPTCInvoke
./obj-x86_64/dist/bin/TestXPTCStub
```

XPConnect shell (`xpcshell`) smoke test:

```bash
printf 'print("xpcshell smoke ok");\n' > /tmp/xpcshell-smoke.js
./obj-x86_64/dist/bin/xpcshell /tmp/xpcshell-smoke.js
```

First-boot browser smoke test:

```bash
DISPLAY=:0 \
./obj-x86_64/dist/bin/classicmoz27-bin -P smoke \
  "file://$PWD/tests/classicmoz27-smoke.html"
```

You should see a window titled `ClassicMoz27 Local HTML Smoke` and the build
log should include a line showing that `classicmoz27-smoke.html` loaded
successfully. Close the window normally to test shutdown.

HTTP page with HTTPS subresources regression fixture:

```bash
python3 -m http.server 8123 --directory tests &
./obj-x86_64/dist/bin/classicmoz27-bin -P smoke \
  "http://127.0.0.1:8123/classicmoz27-http-https-subresources.html"
```

The HTTP document should load successfully and render its body; failed HTTPS
stylesheet/script subresource requests must not report
`Error loading URL http://... : 804b0033` for the HTTP document.

About page regression checks (the generated-output checks run when the build
tree exists):

```bash
python3 tests/test-about-page.py
```

## Known Limitations and Notes

- **Modern HTTPS/TLS is not implemented:** crypto/PSM is disabled (TD-004).
  Local files and plain HTTP work; modern TLS 1.2/1.3 is deferred. Opening an
  HTTPS URL displays an unsupported secure connection message instead of a
  PSM installation prompt.
- **Xft/FreeType are disabled:** expect a startup diagnostic
  `WARNING: freetype not compiled in` and legacy non-antialiased font
  rendering.
- **Debug builds still print benign late-shutdown messages:** examples include
  window watcher/frame manager teardown warnings and cache/plugin observer
  debug lines. Normal browser shutdown, xpcshell shutdown, and JS-component
  teardown complete without the component-manager reference assertion or
  late service-lookup denials.
- **GTK2 clipboard:** the text/unicode clipboard service is registered for the
  global and primary selection clipboards. Advanced format conversions are
  present but not exhaustively tested.
- **JavaScript policy:** page JavaScript is default-deny. Public HTTP
  allowlisting requires resolver consensus and stored IP pins (TD-009); plain
  DNS checks are unauthenticated and truncated DNS answers fail closed without
  TCP fallback. HTTPS sites are not covered until TLS support is restored.
- **HTTPS subresources on HTTP pages:** opening an `http://` page that references
  `https://` stylesheets, scripts, or other subresources fails those subresource
  loads closed (no TLS support), but the HTTP document itself still loads and
  reports success. Direct `https://` document navigation continues to show the
  intentional “secure connection support is not included” message (TD-004).
- **Chrome themes:** browser chrome theming is initialized directly by the
  chrome window and remains active independently of page JavaScript settings;
  preference-panel OK callbacks use the surviving parent preference window’s
  `ClassicChromeTheme` helper (TD-010).
- **Address bar selection:** `Ctrl+A` and `Alt+A` both select the entire URL in
  the address bar (`Ctrl+C`/`Ctrl+X` then work on the full URL). Other text
  fields retain the existing Unix text-control bindings.
- **Composer removed:** the WYSIWYG HTML editor and Composer UI are gone;
  plaintext form controls remain functional (TD-008).
- **Scope:** mail/news, LDAP, accessibility, Xprint, JSD, extensions, Java,
  and crypto are disabled in the current `.mozconfig`.
- The legacy `-CreateProfile` command emits a nonzero exit status after
  creating the profile; subsequent `-P <name>` launches work normally.
