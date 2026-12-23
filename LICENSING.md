# Licensing

**Vibe Zoo's source is under the Mozilla Public License 2.0** (`LICENSE`), file by file. If you change one of these files and
pass it on, publish your change to that file under the same licence. The animals' drawings and the screen pictures are covered too.

**The Hidden Forest name and logo are not.** `art/hidden-forest.png` and `app/logo.h` are Copyright (C) Hidden Forest, all rights
reserved. You may pass them on as part of an unchanged Vibe Zoo. Leave them out of a changed version (BUILDING.md says how).

| What | From | Licence |
| --- | --- | --- |
| The music engine, patterns, sounds, screens, drawings, tools and tests | Vibe Zoo | MPL-2.0 |
| The platform: hardware, USB, storage, updating, simulator (not in this repository) | [fm1-base](https://github.com/charlesvestal/fm1-base) and [felucca-bsp](https://github.com/hugelton/felucca-bsp) | MPL-2.0; its LICENSING.md lists every part |
| `app/app.h`, after fm1-base's template | fm1-base | MPL-2.0 |
| The letters in `app/art.h`, `art/BarlowSemiCondensed-Bold.ttf`, `browser/barlow800.woff2` | [Barlow](https://github.com/jpt/barlow) by The Barlow Project Authors | SIL OFL 1.1 (`LICENSES/OFL-1.1-Barlow.txt`) |
| Three start-up files inside a package (`uboot.boot`, `cfg_tool.bin`, `eq_cfg_hw.bin`; not in this repository) | JieLi's AC79 SDK, Copyright (c) Zhuhai Jieli Technology Co., Ltd., unchanged | Apache-2.0 (`LICENSES/Apache-2.0.txt`) |
| The spoken names in `app/voice.h` | made by us with [eSpeak NG](https://github.com/espeak-ng/espeak-ng), whose own code (GPL-3.0) is not included | MPL-2.0 |

There are no recordings or samples from anywhere else: every other sound is worked out by the code as it plays.

**Where a package's source is:** this repository at the release's tag, and fm1-base at the commit named in BUILDING.md.

No code of LOOM-8, PurpleMonkey or any other FM-1 firmware is used, beyond what is in fm1-base.
