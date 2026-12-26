# Building Vibe Zoo

You need Linux on x86-64, Python 3, and:

| What | Where from | Version used |
| --- | --- | --- |
| fm1-base, with its submodule | github.com/charlesvestal/fm1-base | commit `290bd39f` |
| pi32v2 LLVM, the open compiler | github.com/jvitkauskas/pi32v2-llvm | release `pi32v2-23.1.8-3` |
| three files of JieLi's AC79 SDK (Apache-2.0), for a package only | gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK | tag `AC79NN_SDK_V1.2.1_2023-12-13` |

```sh
export FM1B=/path/to/fm1-base
export FM1B_OPEN_TC=/path/to/pi32v2-llvm-23.1.8-3-linux-x64/bin
export AC79_SDK=/path/to/fw-AC79_AIoT_SDK       # cpu/wl82/tools/: uboot.boot, cfg_tool.bin, cfg/eq_cfg_hw.bin

python3 $FM1B/tools/build.py app --host          # a simulator for this computer
python3 $FM1B/tools/build.py app                 # app/build/vibezoo.fwsc
python3 $FM1B/tools/build.py app --release 1.3.1   # a release, with its own version
```

fm1-base checks the SDK's files by their SHA-256. Never replace them with others.

## Tests

`test/hb.sh` builds the simulator. `app/build/host/vibezoo_host test/one_minute.txt OUTDIR` plays a script on it and saves
pictures of the screen; the other `.txt` files work the same way.

`test/mk.sh` builds the engine alone (gcc, numpy). Then, in `test/`: `python3 fm1.py`, `more.py`, `added.py`, `build.py`,
`fit.py`, `foreign.py`, `riffs.py`, `fx.py`, `roll.py`, `lift.py`, `pick.py`, `mixer.py`, `octave.py`, `knob2.py`, `start.py`; `python3 same.py e_FM1 1 6` compares it with the browser's engine it was ported from
(`test/ref/`). `clips_same.py`, and a part of `fx.py`, compare with version 1.0:
they need `test/e_FM1v12.so`, which is `e_FM1.so` built from the tag `v1.0`. `OLD=e_FM1v15 python3 clips_same.py 0` does the same for version 1.2 (tag `v1.2`), and `e_FM1v20` for 1.3 (tag `v1.3`). `test/asan.sh 1 2 3` lets random hands loose on the whole firmware, and `test/cut.c` cuts the
power in the middle of saves.

## What is where

- `app/`: the firmware. `hp.c`, `dsp.h`, `patches.h`, `cast.h`, `edit.h` are the music; `fm1.h` is saving; `app.c` is the panel
  and the screen. `art.h`, `logo.h`, `voice.h` and `wt.h` are made by `tools/`.
- `browser/`: the version that runs in a browser. `sh build.sh`, then `python3 pack.py`, makes `index.html`.
- `art/`: the drawings.

## Things to know before changing it

- Never change the format of a save without keeping old saves readable.
- Every firmware has its own identity: change `id_prefix`, the name and the USB names in `app/fm1.toml` if you make a different one.
- To leave the Hidden Forest logo out, as a changed version has to, remove `#define LOGO_FIRST` from `app/app.h`.
- The sound runs in an interrupt and can break into the main loop at any point; the top of `app/fm1.h` explains the rules.
- No doubles in the engine, and use `div_` instead of dividing by a constant beside loads in hot code.
