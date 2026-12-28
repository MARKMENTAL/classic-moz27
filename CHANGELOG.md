# ClassicMoz27 Changelog

Release notes generated from the local ClassicMoz27 Git repository.

<!-- insertion marker -->
## Unreleased

### Documentation

- add forge-agnostic release notes workflow (`f671d3b`)
- document unsupported HTTPS message (`2876dd1`)

### Themes

- apply Starburst Halo throbber artwork (`1b6b2ba`)
- defer and coalesce preset changes (`733059d`)
- keep native scrollbar palette across windows (`5225a89`)
- publish native scrollbar palettes (`0dcdf33`)
- apply page control styling before load (`88d77f3`)
- remove accent gripper from themed scrollbars (`be10ac0`)
- theme HTML select menus and dropmarkers (`42dab97`)
- activate Classic scrollbars on native controls (`cf71e6b`)
- theme file input button and remaining chrome controls (`167f849`)
- theme remaining chrome and page form controls (`7d876df`)
- apply Classic colors across chrome windows (`67718f3`)
- persist Modern selection for Classic preset gate (`2e2ed5b`)
- gate Classic presets on active navigator skin (`6857e6c`)
- expose Classic presets in Themes prefs (`46b1ba9`)
- add Classic chrome color presets (`bcd531b`)
- refresh animated throbber with new 27 (`eaf5bfc`)
- restyle 27 on idle throbber artwork (`ec6095c`)
- animate Cyber Moziku throbber (`4cbff8e`)
- add CM/27 idle throbber artwork (`7f46ab5`)

### Widgets

- keep opaque fallback for GTK2 scrollbars (`9393939`)
- paint GTK2 native scrollbars with theme palette (`ef359ef`)

### Layout

- allow Classic rules on native anonymous controls (`88ef517`)

### Help

- document Classic scrollbar and select styling (`1c32947`)
- document Classic page form styling (`d49a9fd`)
- document Classic theme coverage (`b3d21fd`)
- document Classic chrome theme options (`40c41ce`)

### About

- replace ClassicMoz27 logo with lavender artwork (`249e27a`)
- use Cyber Moziku logo (`fcdacac`)
- use ClassicMoz27 logo (`1924dfe`)
- identify ClassicMoz27 port and credit Mark Robillard Jr (`3dc6385`)

### XUL

- fix menu open timer crash (`dbafc92`)

### DocShell

- replace obsolete PSM error message (`991559c`)

### Packaging

- build x86_64 AppImage from AppDir (`3c71e2e`)
- stage self-contained x86_64 AppDir (`4bd2883`)

### Misc

- Add build, install, run, and testing README (`ac044c5`)
- Release JS component loader state before shutdown completes (`9e3533b`)
- Avoid late service lookups during XPCOM shutdown (`eae7bf7`)
- Run profile shutdown notifications before XPCOM teardown (`40e8b15`)
- Add GTK2 clipboard service (`81c80e2`)
- Mark bring-up hardening and flag cleanup complete (`d851782`)
- Remove -fpermissive from bring-up flags (`2f4a390`)
- Fix C++ conformance issues blocking -fpermissive removal (`e05de74`)
- Do not fail shutdown without a clipboard service (`a85ce29`)
- Release xpcshell service references before XPCOM shutdown (`4c8b83f`)
- Remove nonexistent platform bookmarks stylesheet import (`21af998`)
- Mark full-suite link and first boot complete (`3211ba9`)
- Add local HTML first-boot smoke page (`0067ce8`)
- Brand the application as ClassicMoz27 (`9e2ff7a`)
- Fix permanent atom initialization on modern C++ (`13723a4`)
- Mark GTK2 graphics and widget bring-up complete (`b2cd8fa`)
- Fix duplicate GTK2 event parameter names (`2f392b2`)
- Mark XPCOM and xptcall bring-up complete (`3ebd8cd`)
- Add low-level xptcall stub dispatch test (`61ed6be`)
- Replace obsolete new.h includes with standard new (`ae988eb`)
- Fix xpidl warning macro for modern libIDL (`fc22b5a`)
- Add SysV AMD64 xptcall invoke and stub support (`5fa3663`)
- Mark NSPR and SpiderMonkey bring-up complete (`39a2571`)
- Fix x86_64 endian layout in SpiderMonkey fdlibm (`7da4bf8`)
- Fix NSPR positional printf va_list handling on x86_64 (`ca94c60`)
- Add x86_64 Linux CPU support to NSPR (`67ecf25`)
- Select the x86_64 NSPR Linux backend (`cd1a9a7`)
- Bootstrap ClassicMoz27 x86_64 build setup (`71c2599`)
- Import Mozilla 1.0 source and project guidance (`a3e08fd`)

<!-- insertion marker -->
