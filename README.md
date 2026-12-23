# Vibe Zoo

**Fun and simple house and techno loop making firmware for the FM-1.** Seven animals each play their own style. Pick one, press PLAY/STOP, add a bass. It sounds good
in a minute, even if you have never made music. Everything underneath can be edited when you want more.

![The seven animals and the key wheel](docs/img/screens.png)

## Made for Mira

Every zoo needs a first visitor. Ours is my daughter, Mira, and I made Vibe Zoo for her.

So the front gate is wide open: pick an animal, press PLAY/STOP, and something is dancing. There are no menus to get
through first and no wrong notes to hit. Wander further in and the paths keep going, with riffs to reshape, steps to move
and sounds to take apart and rebuild. Stay by the gate or get lost out the back. Both are good days at the zoo.

## Meet the animals

| Animal | Plays |
| --- | --- |
| Tusk | house |
| Stretch | indie dance |
| Humphrey | tech house |
| Sssven | techno |
| Squelch | acid |
| Leroy | funk and disco |
| Toco | Latin tech house |

- 56 songs to start from, and new riffs for as long as you turn the knob
- Drums, bass, chords, lead and ear candy, each a loop of a 1/4 bar to 4 bars
- Everything you play lands in key and in time; keys are shown as Camelot codes and by name (8A / A minor)
- Build ups, drops, echo, stutter, tape stop and more on the black keys
- 48 clips, saved on the FM-1, and the last 1 to 4 bars you played live can be kept
- Edit every step and every sound, and save sounds of your own
- Records straight into a computer over USB
- The screen always says what a button or knob does, by the name printed on the FM-1

## Try it, install it

> Version 1.0 is being tested on a real FM-1. The install file appears under Releases when that is done.

- **[Play it in your browser](https://hiddenforest-ent.github.io/vibe-zoo/)** first, on a phone or a computer. No FM-1 needed.
- **Install it:** get the file from [Releases](https://github.com/hiddenforest-ent/vibe-zoo/releases/latest) and follow [INSTALL.md](INSTALL.md). Make a backup first. It is free and at your own risk.
- **Learn it:** [docs/MANUAL.md](docs/MANUAL.md), two pages.
- **Build it:** [BUILDING.md](BUILDING.md).

> **Which FM-1s?** Tested on a real FM-1 with the first memory chip (`0x856014`). FM-1s sold since autumn 2026 can have a
> newer one (`0xB36014`): the code supports it, but so far it has only run in an emulator. If you have one, please read
> [INSTALL.md](INSTALL.md) first and tell us how it goes.

## Licence and thanks

The code is free software under the [Mozilla Public License 2.0](LICENSE). The Hidden Forest logo is not part of that.
[LICENSING.md](LICENSING.md) has the details.

Vibe Zoo is built on [fm1-base](https://github.com/charlesvestal/fm1-base) by Charles Vestal and
[felucca-bsp](https://github.com/hugelton/felucca-bsp) by Leo Kuroshita (Hügelton Instruments), with work by many others,
who are named in [fm1-base's credits](https://github.com/charlesvestal/fm1-base/blob/main/CREDITS.md). Thanks also to
Julius Vitkauskas for M-Flasher and the open compiler, and Joakim Eriksson for the FM-1 emulator.

The animals were inspired by [PurpleMonkey](https://github.com/Quixotic7/PurpleMonkeyFM1) by Quixotic7, an FM-1 firmware
for small children with animal friends on the screen. None of its art or code is used.

Vibe Zoo was written with a lot of help from Claude, an AI by Anthropic.

Vibe Zoo is not made, endorsed or supported by M-VAVE. FM-1 and M-VAVE are their owners' names.
