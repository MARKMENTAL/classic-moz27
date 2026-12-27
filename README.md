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
  build-essential gcc-14 g++-14 \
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
- **Scope:** mail/news, LDAP, accessibility, Xprint, JSD, extensions, Java,
  and crypto are disabled in the current `.mozconfig`.
- The legacy `-CreateProfile` command emits a nonzero exit status after
  creating the profile; subsequent `-P <name>` launches work normally.
