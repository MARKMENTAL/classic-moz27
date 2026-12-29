# AGENTS.md — ClassicMoz27

## 1. Project Overview & Mission
**ClassicMoz27** is a modern Linux port and build of the **Mozilla 1.0 (2002)** source tree (`mozilla-source-1.0.tar.*`). The goal is to compile and run the classic Gecko/XPCOM browser suite on modern x86_64 Linux using modern GCC or Clang, preserving the original architecture and UI while patching only what is strictly necessary for modern compilers, C/C++ standards, glibc, and Linux display/system libraries.

### Non-Goals
- Do NOT rewrite core Gecko, XPCOM, or SpiderMonkey into modern Rust/C++20 idioms.
- Do NOT replace the classic UI (XUL/Classic theme) with modern frameworks.
- Do NOT pull in heavy modern dependencies (e.g., Chromium/Blink, full Node toolchains, Snap/Flatpak wrappers).

---

## 2. Coding & Workflow Contract (For AI Agents & Humans)

### Development Workflow
- **70% Plan / 30% Build:** Before editing any `.c`, `.cpp`, `.h`, or build file, propose the exact root cause and minimal patch plan. Wait for human approval on cross-cutting changes (e.g., global compiler flags, NSPR/XPCOM ABI changes).
- **Atomic, Ticketed Edits:** One build error, warning class, or subsystem fix per change. Never bundle unrelated refactors.
- **Manual Diff Auditing:** All AI-generated diffs must be concise and easy to audit line-by-line in a terminal.

### Formatting & Style (C / C++ / Perl)
- When writing *new* helper code, shims, or scripts:
  - Opening curly braces `{` go on the **same line** for functions and control statements.
  - `else` keywords go on a **new line** (no K&R attached `} else {`, no Allman/GNU new-line opening braces).
- When *patching* existing Mozilla 1.0 code:
  - Match the surrounding file's indentation and comment style to keep diffs minimal.

### Build & Patch Hygiene
- Prefer minimal `#ifdef` guards or targeted compiler flags (`-std=gnu89`, `-std=gnu++98`, `-fpermissive`, etc.) over sweeping source rewrites when isolating legacy syntax.
- Never silently disable errors globally without documenting the exact flag and rationale in **Section 5 (Technical Decision Archive)**.

---

## 3. Target Environment & Toolchain
- **OS:** Modern Linux (x86_64; tested on Debian 13 / Trixie and Gentoo-like environments)
- **Compilers:** Modern GCC (13+/14+) or Clang (17+/18+)
- **Build System:** Legacy GNU Autotools (`autoconf 2.13` era) + GNU Make + Perl 5 + Python 3
- **Key Library Hurdles to Track:**
  - `glibc` modern headers (removed/deprecated functions, stricter prototypes)
  - `GTK+ 1.2` / `GDK` / `Xlib` / `Motif` (depending on toolkit target: GTK1 shim, Qt/X11, or GTK2/X11 port)
  - `libpng` / `libjpeg` / `zlib` (in-tree vs. system)
  - `NSS` / `NSPR` (modern OpenSSL/mbedTLS vs. patching legacy NSS/NSPR for modern Linux)

---

## 4. Code Map (Mozilla 1.0 Source Tree)

| Directory | Subsystem | Notes for ClassicMoz27 |
| :--- | :--- | :--- |
| `build/` | Build system & makefiles | `autoconf`, `config/rules.mk`, `.mozconfig` integration, compiler flag injection. |
| `nsprpub/` | Netscape Portable Runtime (NSPR) | Threads, sockets, timers, I/O abstraction. **First major compile milestone** (get standalone NSPR compiling on modern Linux first). |
| `xpcom/` | Cross-Platform Component Object Model | Core runtime, `nsCOMPtr`, reference counting, `xptcall` (architecture-specific assembly/ABI thunks for x86_64!). |
| `js/src/` | SpiderMonkey (JavaScript Engine) | Mostly self-contained C. Good early smoke-test target. Watch out for strict aliasing and 64-bit pointer truncation. |
| `security/nss/` | Network Security Services | TLS/crypto stack. Decide early whether to compile legacy NSS or stub/modernize TLS (see TD-004). |
| `netwerk/` | Necko (Networking) | HTTP/1.1, FTP, DNS, cache, socket transport. |
| `gfx/` | Graphics abstraction | Platform drawing (`src/gtk/`, `src/xlib/`). Key target for X11/Wayland (XWayland) compatibility. |
| `widget/` | Native OS UI widgets | Event loops, windows, menus, clipboard (`src/gtk/`, `src/xlib/`). |
| `layout/` | Gecko Layout Engine | HTML/CSS reflow, frames, rendering. Heavy C++ template/legacy syntax surface area. |
| `content/` | DOM & Content Model | HTML/XML/XUL content nodes. |
| `uriloader/` | URI Loading & DocShell | Navigation lifecycle. |
| `xpfe/` | Cross-Platform Front End | Browser chrome, XUL apps, Navigator UI, `xpfe/bootstrap/` (`nsAppRunner.cpp`). |
| `modules/` | Bundled third-party libs | `libimg/`, `libpr0n/`, `zlib/`, `libpng/`, `jpeg/`, `plugin/`. |

### Critical Architecture Bottleneck: `xpcom/reflect/xptcall/`
Mozilla 1.0 predates mainstream x86_64 Linux. `xpcom/reflect/xptcall/src/md/unix/` contains assembly stubs (`xptcinvoke` / `xptcstubs`) primarily for x86 (i386), PPC, Alpha, etc. Porting or backporting **x86_64 SysV ABI** `xptcall` stubs (or initially targeting 32-bit `-m32` multilib if desired) is one of the highest-impact decisions in this project.

---

## 5. Technical Decision Archive

Log all architectural and build decisions here using the format: `TD-XXX — Title (Status: Proposed | Accepted | Superseded)`.

### TD-001: Target Architecture Strategy (x86_64 vs. x86 `-m32`)
- **Status:** `Accepted`
- **Context:** Mozilla 1.0 has extensive 32-bit assumptions (pointer-to-`int` casts, `long` vs `PRInt32`, and missing x86_64 `xptcall` assembly stubs).
- **Options:**
  1. **Option A (Native x86_64):** Port `xptcall` for x86_64 SysV ABI and audit 64-bit pointer truncation across `xpcom/`, `js/src/`, and `layout/`.
  2. **Option B (32-bit `-m32` milestone first):** Compile with `-m32` against multilib headers to validate modern GCC/Clang + glibc compatibility first, then migrate to x86_64.
- **Decision:** Option A. Native x86_64 Linux is the bring-up target; `-m32` will not be used as an intermediate milestone.

### TD-002: C/C++ Standard & Compiler Flags Baseline
- **Status:** `Accepted`
- **Context:** Modern GCC/Clang default to C17/C23 and C++17+, which reject legacy K&R-style prototypes, implicit `int`, `register` keywords, and old C++ template/friend rules.
- **Decision:** Use GCC 14 as the bring-up compiler and defer Clang validation. Use `-std=gnu89` for C, `-std=gnu++98` for C++, and `-O0 -g`, with `-fcommon` and `-fno-strict-aliasing` retained as baseline flags. `-fpermissive` was removed after fixing the two non-conforming constructs it masked; do not reintroduce global warning suppressions without recording their rationale here.

### TD-003: Toolkit / Display Target (`gtk` vs. `xlib`)
- **Status:** `Accepted`
- **Context:** Mozilla 1.0 defaults to GTK+ 1.2 (which is long removed from most modern distros), though it also has a legacy `xlib` toolkit backend (`--enable-toolkit=xlib`).
- **Decision:** Use `--enable-default-toolkit=gtk2` with Debian's GTK 2.24 development packages. GTK 1.2 is not a bring-up target; the Xlib backend remains a fallback only.

### TD-004: TLS / NSS Strategy
- **Status:** `Accepted`
- **Context:** Mozilla 1.0's bundled NSS only speaks SSLv3 / TLS 1.0, which will fail against modern HTTPS servers.
- **Decision:** Disable crypto/PSM and omit Java support during bring-up. Initial verification targets local files and plain HTTP only. Modern TLS 1.2/1.3 (via external proxy or NSS/mbedTLS shim) is deferred to Phase 5+. Since TLS socket providers are absent, actual HTTPS document navigation reports the intentional “secure connection support is not included” message; failed HTTPS subresources embedded in an HTTP page fail closed individually and must not turn the successfully loaded HTTP document into a failed document load.

### TD-005: Brand & Binary Naming (`ClassicMoz27`)
- **Status:** `Accepted`
- **Decision:** Output binaries, profile directories (e.g., `~/.classicmoz27`), and window titles/user-agent strings will be branded as `ClassicMoz27`.

### TD-006: x86_64 AppImage Packaging
- **Status:** `Accepted`
- **Context:** ClassicMoz27 needs a portable x86_64 Linux artifact without requiring a system install, while preserving the existing out-of-tree build and `~/.classicmoz27` profile location.
- **Decision:** Build a self-contained AppDir under ignored `obj-x86_64/appimage/` from the dereferenced `obj-x86_64/dist/bin` runtime, bundle non-glibc shared-library dependencies, run the browser through a minimal `AppRun`, and package with `appimagetool` as `ClassicMoz27-<version>-x86_64.AppImage`. The build also emits a standard `.sha256` sidecar and release notes containing the artifact checksum and verification instructions.

### TD-007: Forge-Agnostic Release Notes
- **Status:** `Accepted`
- **Context:** Release notes should be reproducible from local Git history without coupling to a hosted forge API or generating provider-specific links.
- **Decision:** Use the pipx-installed `git-changelog` CLI with `.git-changelog.toml` and a local Jinja template that renders plain Markdown sections and short commit hashes only. Disable provider URL inference/ref parsing and generate release notes through `packaging/changelog/generate-release-notes.sh`; when given `--appimage`, recompute its SHA-256 and include local verification instructions.

### TD-008: Composer / WYSIWYG Editor Removal
- **Status:** `Accepted`
- **Context:** ClassicMoz27 does not need the standalone HTML Composer application or the WYSIWYG HTML editing engine. HTML form text controls still require the legacy plaintext editor core.
- **Decision:** Remove the Composer application UI, menus, preferences, themes, dialogs, HTML editor library, Composer embedding layer (`nsEditorShell`/`nsEditingSession`), editor box object, and editor-specific find hooks. Keep `editor/libeditor/base`, `text`, `editor/txmgr`, and `editor/txtsvc` with plaintext-only registration for text controls. Mail/news remains disabled; its unbuilt compose source still references the removed editor shell and would need a plaintext port if re-enabled.

### TD-009: Default-Deny JavaScript and DNS-Pinned Site Policy
- **Status:** `Accepted`
- **Context:** Page JavaScript is disabled by default to reduce XSS and malicious-script exposure. Public HTTP sites need a narrow, user-approved exception; LAN, localhost, and local files are separate trust domains.
- **Decision:** Disable page JavaScript globally (`javascript.enabled=false`, not consulted as an allow-all override). Add `nsJavascriptSitePolicy` in `caps` as the single owner of permission state:
  - Public HTTP allowlist entries are added/re-approved only when the system resolver, `1.1.1.1`, and `8.8.8.8` return identical non-empty, globally routable A/AAAA address sets. The canonical set is pinned and rechecked against the system resolver at runtime and when the Scripts & Windows panel opens. Mismatch or DNS failure marks the site `needs-review`, disables JS, persists the state, and shows a yellow caution warning requiring re-approval.
  - Public hostnames resolving to private/loopback addresses never inherit LAN/localhost trust.
  - Independent default-off toggles control LAN (`javascript.allow.lan`), localhost (`javascript.allow.localhost`), and `file://` (`javascript.allow.file`) pages.
  - Direct DNS queries use bounded UDP/53 timeouts, transaction-ID/source/question validation, and fail closed on malformed, truncated, or blocked responses. Truncated responses are rejected rather than accepted; TCP fallback is a follow-up.
  - Plaintext DNS to the public resolvers is unauthenticated without DNSSEC/DoT/DoH (TLS remains deferred under TD-004); consensus is defense-in-depth, not cryptographic authentication. Public resolver queries also disclose visited domains.

### TD-010: Chrome Theme Initialization and Pref Panel Callback Lifetime
- **Status:** `Accepted`
- **Context:** Browser chrome theming must work independently of page JavaScript enablement, including when page scripts are default-deny. `classicChromeThemes.js` was previously reached in the main browser only through nested XUL overlays and relied on a window load listener; preference panel callbacks also referenced panel-local globals after the panel iframe navigated away.
- **Decision:** Load `classicChromeThemes.js` directly from `navigator.xul` and explicitly call `ClassicChromeTheme.startupWindow(window)` / `shutdownWindow(window)` from `navigator.js` (using the existing idempotent guards). Treat the parent `pref.xul` window’s `ClassicChromeTheme` as the surviving helper for preference panels; `pref-themes.js` references `parent.ClassicChromeTheme` and `pref-themes.xul` does not load a second copy. The theme script remains a chrome document script and is not gated by page JavaScript policy.

### TD-011: Commit-ID Build Display and Address Bar Ctrl+A
- **Status:** `Accepted`
- **Context:** The title bar and `about:` page displayed the legacy numeric `build_number` value (`0000000000` for developer builds). The main URL bar is a XUL textbox wrapping an HTML input, and on Unix the HTML input bindings map Ctrl+A to Emacs `cmd_beginLine` while Alt+A maps to `cmd_selectAll`.
- **Decision:** Add a standard-library-only Python 3 helper (`mozilla/config/build_commit.py`) that derives a 12-character commit ID via `git rev-parse --short=12 HEAD` (falling back to `0000000000` without Git metadata) and substitutes it into generated `build.dtd` and generated `about.html` from templates. Leave numeric `NS_BUILD_ID`/`config/build_number` generation unchanged for XPInstall and component autoregistration. Add a URL-bar-scoped capturing keypress handler in `urlbarBindings.xml#urlbar` for Ctrl+A select-all, leaving Alt+A and non-address-bar text field bindings unchanged.

### TD-012: Remote-Baselined Release Notes
- **Status:** `Accepted`
- **Context:** Release notes previously ran `git-changelog` over all local history unless `--range` was passed, so commits already published to the remote were repeated in every generated note and changelog update.
- **Decision:** `packaging/changelog/generate-release-notes.sh` resolves the current branch and queries the latest tip of the `github` remote (falling back to `origin`) with `git ls-remote`, fetching the tip object if needed, and passes the automatic `<base>..HEAD` range to `git-changelog`. `--remote NAME` overrides remote selection; `--range RANGE` bypasses remote detection; offline lookup falls back to the local remote-tracking ref with a warning, and missing remote/ref errors with guidance to use `--range`. `--update-changelog` uses the same baseline range and leaves `CHANGELOG.md` untouched when there are no new commits; normal notes output reports the no-new-commits case explicitly. The template renders `Changes since <ref> (<short-hash>).` while keeping plain forge-agnostic Markdown with no provider API calls or links.

### TD-013: About Page User-Agent and Read-Only JavaScript Policy View
- **Status:** `Accepted`
- **Context:** `about.html.in` already contained the legacy `navigator.userAgent` script, but default-deny page scripting blocked it because `nsAbout::NewChannel` assigned the bare `about:` page an `about:` codebase principal. The page also needed to display current JavaScript policy state without turning into a preferences/control surface.
- **Decision:** Let the bare `about:` channel retain the chrome principal from its packaged `chrome://global/locale/about.html` resource, matching the chrome-page model used by `about:config`; this changes no global `CanExecuteScripts` rule or web-page default-deny behavior. The page runs the existing `navigator.userAgent` script and reads `nsIJavascriptSitePolicy` through read-only getters (`allowLAN`/`allowLocalhost`/`allowFile`, site count/host/port/approved IPs/state) to render green `YES`/red `NO` status tables. The page must not call policy setters, add/reapprove/remove site methods, or `refreshSites()`, so opening it has no profile or DNS side effects; policy changes and DNS rechecks remain in Scripts & Windows. `tests/test-about-page.py` guards the read-only getter surface and generated/packaged output.

---

## 6. Phased Bring-Up Milestones
- [x] **Phase 0 — Repo & Baseline:** Source imported, `.mozconfig` created, and GCC 14.2 + local Autoconf 2.13 documented. Configure probe completes; NSPR misidentifies `CPU_ARCH=x86` on x86_64 and is the first Phase 1 fix.
- [x] **Phase 1 — Core Foundations:** `nsprpub/` and `js/src/` build with GCC 14; NSPR core tests and a standalone SpiderMonkey smoke suite pass. Clang validation remains deferred under TD-002.
- [x] **Phase 2 — XPCOM & `xptcall`:** `xpcom` builds on x86_64. `TestXPTCInvoke`, the low-level `TestXPTCStub` dispatch test, and an XPConnect/xpcshell native-to-JS stub smoke test pass.
- [x] **Phase 3 — Graphics & Widget Layer:** `gfx`, `gfx2`, and GTK2 `widget` build; a synthetic `nsIWidget` toplevel window becomes visible and paints through the X11/GTK2 path. Xft/FreeType remain disabled per `.mozconfig`.
- [x] **Phase 4 — Full Suite Link & First Boot:** `classicmoz27` and `classicmoz27-bin` link, the app runs with ClassicMoz27 branding and `.classicmoz27` profile dir, and local HTML 4.01 plus plain HTTP smoke pages load and render in a GTK2 window.
- [x] **Phase 5 — Hardening & Modernization:** Cleaned startup/shutdown assertions, removed `-fpermissive` with a full rebuild, and validated multi-window JS/DOM and navigation smoke tests. Modern HTTPS remains deferred (TD-004); GTK2 clipboard support and occasional late-shutdown debug diagnostics remain follow-up items.
- [x] **Phase 6 — Misc Fixes:** Added the GTK2 text/unicode clipboard service (global and primary selection), cleaned late shutdown service lookups and JS component loader teardown so the component manager is not held past XPCOM shutdown, and added `README.md` for building, installing, running, and testing. Crypto/TLS remains deferred (TD-004); Xft/FreeType remain disabled; benign debug teardown diagnostics and Clang validation remain follow-ups.
- [x] **Phase 7 — Hardening & Composer Removal:** Removed the Composer/WYSIWYG editor while retaining plaintext text-control editing; made JavaScript default-deny with a consensus-pinned public HTTP allowlist, separate LAN/localhost/file toggles, and yellow caution warning on IP changes. HTTPS/DNSSEC/DoH and a truncated-response TCP fallback remain follow-ups.

---

## 7. Build & Quick Commands

Verified bring-up toolchain: GCC/G++ 14.2.0 on Debian 13 x86_64. Clang 19 is present but not used during bring-up. Autoconf 2.13 is installed under the ignored `.tools/autoconf-2.13/` directory; use its `bin/autoconf` (not system Autoconf 2.72) when regenerating `configure` from `configure.in`.

User-facing build, install, run, and test instructions are in [`README.md`](README.md).

```bash
# Out-of-tree configure and build (from repository root)
mkdir -p obj-x86_64
cd obj-x86_64
MOZCONFIG="$PWD/../.mozconfig" ../mozilla/configure
make -j8
```

```bash
# Regenerate the top-level configure script after editing mozilla/configure.in
cd mozilla
../.tools/autoconf-2.13/bin/autoconf
```

```bash
# Run a script in the built XPConnect shell (from obj-x86_64)
MOZILLA_FIVE_HOME="$PWD/dist/bin" LD_LIBRARY_PATH="$PWD/dist/lib" \
  ./dist/bin/xpcshell /path/to/script.js
```

