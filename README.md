# Vibe Zoo: easy house and techno firmware for the M-VAVE FM-1

**Fun and simple house and techno loop making firmware for the FM-1.** Vibe Zoo is free, open source custom firmware that
turns the M-VAVE FM-1 pocket synth into a beginner-friendly groovebox. Pick an animal, press PLAY/STOP, add a bass line, and
you have a track moving in under a minute.

**[Play it in your browser](https://hiddenforest-ent.github.io/vibe-zoo/)** · [Install it](INSTALL.md) · [Advanced controls](#advanced-controls) · [Manual](docs/MANUAL.md) · [Releases](https://github.com/hiddenforest-ent/vibe-zoo/releases)

![Vibe Zoo on the M-VAVE FM-1: seven cartoon animals, one for each style of dance music, and the key wheel](docs/img/screens.png)

## A first synth that sounds like a record

The first few minutes with a synth decide whether there will be a second few. Vibe Zoo is built for those minutes: for kids,
for teens, and for anyone of any age making music for the first time.

- **It sounds good straight away.** Every note lands in key and in time, so experimenting is always rewarded.
- **It teaches by doing.** Drums, bass, chords, lead: you build a track layer by layer and hear what each one brings.
- **The screen tells you what you're holding.** Every knob and button is named as you use it, by the name printed on the FM-1.
- **It's ready for small hands.** In [little hands mode](#little-hands-mode) every black key plays a note too, so a palm on the keys makes music,
  not chaos.
- **It grows with you.** When you're ready for step editing, sound design and song keys, they are already inside.

And if you have made music for years, it is a very quick way to get a house or techno idea going on the sofa.

## Made for Mira

Every zoo needs a first visitor. Ours is my daughter, Mira, and I made Vibe Zoo for her.

So the front gate is wide open: pick an animal, press PLAY/STOP, and something is dancing. There are no menus to get
through first and no wrong notes to hit. Wander further in and the paths keep going, with riffs to reshape, steps to move
and sounds to take apart and rebuild. Stay by the gate or get lost out the back. Both are good days at the zoo.

## Seven animals, seven styles of dance music

| Animal | Plays |
| --- | --- |
| Tusk the elephant | house |
| Stretch the giraffe | indie dance |
| Humphrey the camel | tech house |
| Sssven the snake | techno |
| Squelch the frog | acid |
| Leroy the lion | funk and disco |
| Toco the toucan | Latin tech house |

## Little hands mode

Small hands go for the biggest handful of keys they can find, and on the FM-1 some of those are effects. So there is a
mode for them. Hold **ARP** for 2 seconds and the black keys stop being effects and play notes instead, always in key,
like the white ones. Grab a fistful and it still sounds like music. They follow the instrument you picked: notes on the
bass, whole chords on the chords, drums on the drums. Hold **ARP** for 2 seconds again and the effects are back. It
stays the way you left it when you switch the FM-1 off, and a yellow sign on the screen shows when it is on.

## What you can do with it

- **Start from 56 songs**. They open with just a few parts playing, and the rest wait for you to bring them in with a tap
- **Turn a knob for new riffs** whenever you want them
- **Build loops** of a 1/4 bar to 4 bars from drums, bass, chords, lead and ear candy
- **Perform them** with build ups, drops, snare rolls, echo, stutter, tape stop and more on the black keys, and set how strong each one is
- **Keep the good ones:** 48 clips saved on the FM-1, and the last 1 to 4 bars you played live
- **Go deeper:** edit every step and every sound, and save sounds of your own ([advanced controls](#advanced-controls))
- **Stay in key**, [whichever key you press](#every-key-is-the-right-key)
- **Record** straight into a computer over USB

## Every key is the right key

Press any white key and it fits. Vibe Zoo knows the key of the song and lays only the notes of that scale across the 16 white
keys, so there is no wrong one to hit.

- **On bass, lead and ear candy,** each key is the next note of the scale: a little over two octaves of notes that belong.
- **On chords,** each key is a whole chord, built from the notes of the key.
- **On drums,** each key is a different drum.
- **The black keys can join in.** They usually play effects. [Little hands mode](#little-hands-mode) turns them into notes, in key like the rest.
- **In time, too.** While the loop plays, your notes line up with the beat, so a slightly late finger still sounds tight.
- **Change the key and everything follows,** the loop and the white keys alike. Press **GLO** and turn **KNOB1**.

The key is always on the screen, by name and as the Camelot code DJs use to mix (8A / A minor). A `*` means that one
instrument has a key of its own.

## Try it, then install it on your FM-1

- **[Play it in your browser](https://hiddenforest-ent.github.io/vibe-zoo/)** first, on a phone or a computer. No FM-1 needed.
- **Install it:** get the file from [Releases](https://github.com/hiddenforest-ent/vibe-zoo/releases/latest) and follow [INSTALL.md](INSTALL.md). Make a backup first. It is free and at your own risk.
- **Learn it:** [docs/MANUAL.md](docs/MANUAL.md), to keep beside the FM-1.
- **Build it:** [BUILDING.md](BUILDING.md).

> **Which FM-1s?** Tested on a real FM-1 with the first memory chip (`0x856014`). FM-1s sold since autumn 2026 can have a
> newer one (`0xB36014`): the code supports it, but so far it has only run in an emulator. If you have one, please read
> [INSTALL.md](INSTALL.md) first and tell us how it goes.

## Questions people ask

**Do I need to know any music?** No. The notes are always in key and in time.

**Do I need an FM-1 to try it?** No. The [browser version](https://hiddenforest-ent.github.io/vibe-zoo/) runs on a phone or a
computer, with the same animals, songs and sounds.

**Is it free?** Yes, free and open source.

**Can I go back to the original firmware?** Yes, if you make a backup before you install. [INSTALL.md](INSTALL.md) shows how.

**Can a very young child play it?** Yes, with an adult nearby. Switch on [little hands mode](#little-hands-mode) and every black
and white key plays a note that fits.

**Can a child install it?** An adult should do that part. It takes a computer and a USB cable. After that, just hand it over.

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

## Advanced controls

You don't need any of this to make a good loop. It is here for the day you wonder what else a button does. The names in bold
are the ones printed on the FM-1, and the screen tells you what a knob does as you turn it.

<!-- controls -->
### Knobs

| Knob | On its own | While you hold an instrument's button |
| --- | --- | --- |
| **MASTER** | Volume | |
| **SELECT** | Animal | Which animal plays this part, for mash-ups |
| **PRESETS** | Song | This part's sound, or the drum kit |
| **ALGORITHM** | New riffs for the whole song | A new riff for this part only |
| **KNOB1** | Energy: how full the drums are | This part's level |
| **KNOB2** | Tone: darker to the left, thinner to the right | Attack: how quickly the sound starts |
| **KNOB3** | Bounce: how much the rhythm swings | Length: short and tight, or long |
| **KNOB4** | Reverb | Release: how long the sound rings on |

While you hold the drums, KNOB2 to KNOB4 stay tone, bounce and reverb.

**ALGORITHM** listens to how you turn it. One click is a small change, a quick spin is a fresh idea, and turning back undoes
the last one. While parts are still missing, each click adds the next.

### Instruments

**FX** is the drums, **SEL** the bass, **ENV** the chords, **LFO** the lead and **EDIT** the ear candy.

| Do this | What happens |
| --- | --- |
| Tap | Brings the part in. Its button winks while a part is waiting. After that, picks it for the white keys, and one more tap switches it off or on |
| Hold and tap a white key | Picks one of the animal's ready-made riffs. On the drums, the first white key switches the snare or clap off and on |
| Hold and press **OCT-** or **OCT+** | A shorter or longer loop: 1/4, 1/2, 1, 2 or 4 bars |
| Hold and tap **REC** | Adds what you just played to the loop |
| Hold and tap **SAVE** | Saves only this part as a clip |
| Hold and tap **GLO** | Gives this part a key of its own (not the drums) |

With the drums picked, holding a white key turns that drum off or on in the loop. Little hands mode switches this off.

### Buttons

| Button | What it does |
| --- | --- |
| **PLAY/STOP** | Play and stop. Hold it and turn **KNOB1** for the speed, 60 to 180 BPM. Hold it and tap **HOME** for the song's own speed |
| **GLO** | Key and speed, see below |
| **SAVE** | Opens your clips. Hold it to save the loop that is playing |
| **REC** | Keeps the last 1 to 4 bars you played live. White keys 1 to 4 pick how many, and **REC** again saves them |
| **SEQ** | Hold it to open the edit pages |
| **HOME** | Back to the animal. Tap it twice there to put the four knobs and the effects back as they were |
| **HOME** + **OCT-** / **OCT+** | Undo and redo |
| **OCT-**, **OCT+** | The white keys an octave down or up. With an effect on: its timing |
| **ARP** | Hold it for 2 seconds for little hands mode: the black keys play notes in key instead of effects. Hold it again to switch back |

### Key and speed (GLO)

| Control | What it sets |
| --- | --- |
| **KNOB1** | The key, one step round the key wheel at a time |
| **KNOB2** | Minor or major |
| **KNOB3** | The speed. For an instrument's own key: whether it has one or follows the song |
| Hold **GLO** and press **OCT-** or **OCT+** | The size of the reverb, 10 to 100% |

Four more scales are on the chords page: dorian, phrygian, mixolydian and harmonic minor.

### Effects

The black keys, from left to right. A tap switches an effect on, another tap switches it off. In little hands mode these keys
play notes instead.

| Key | Effect | Timing, with **OCT-** and **OCT+** | Usual |
| --- | --- | --- | --- |
| **OP1** | Stutter | 1 beat to 1/16 beat | 1/2 beat |
| **OP2** | Roll: a steady snare roll over the other parts | 1/4 to 1/32 notes | 1/8 notes |
| **OP3** | Tape stop | 1 bar to 1/2 beat | 1/2 bar |
| **OP4** | Build up: stays on until you drop | 8 bars to 1 bar | 4 bars |
| **OP5** | Drop: lands on the next bar and clears the other effects | | |
| **OP6** | Low sweep | 8 bars to 1 bar | 2 bars |
| **PIT** | High sweep | 8 bars to 1 bar | 2 bars |
| **GLO** (the black key) | Echo | 1 beat to 1/4 beat | 3/4 beat |
| **MONO** | Fill | | |
| **POLY** | No kick | | |
| The last one, with no name | The animal's own move, such as Tusk's piano solo | | |

- **Strength:** hold an effect's key and turn any of **KNOB1** to **KNOB4**, 10 to 100%. The roll starts at 75%.
- **Timing:** **OCT-** and **OCT+** set the effect whose key you hold, or else the last one you switched on. The longest
  stutter needs a speed of 100 BPM or more, and the longest echo 80.
- **Hold the drop** a little longer and it also puts tone and reverb back.
- The settings stay until you switch off or tap **HOME** twice.

### Clips (SAVE)

There is room for 48 clips, up to 16 for each animal.

| Control | What it does |
| --- | --- |
| A white key | Plays that clip, from the next bar |
| **SELECT** | Whose clips you see |
| **SAVE** or **HOME** | Back to the animal |

A star marks a clip you played live. When there is no room left, the screen asks which clip to swap.

### Edit pages (hold SEQ)

**SELECT** turns the page, **PRESETS** picks the sound or kit, and **ALGORITHM** makes the part busier or simpler. The instrument buttons
choose the part, **SEQ** goes back to the steps, and **HOME** leaves.

![The edit pages of Vibe Zoo on the FM-1: steps, sound, shape, envelope, chords and drum kit](docs/img/edit.png)

| Page | KNOB1 | KNOB2 | KNOB3 | KNOB4 |
| --- | --- | --- | --- | --- |
| **Steps**, drums | Which drum | How hard | Pitch | How often |
| **Steps**, the rest | Note or chord | How hard | How long | How often |
| **Kit**, drums only | Pitch | Length | Level | Whose drum: borrow it from another animal |
| **Sound** | Bright | Bite: resonance | Snap: how sharply each note opens | Wobble: movement |
| **Shape** | Attack | Length | Shape: the character of the wave | Dirt: drive |
| **Envelope** | Attack | Hold | Decay | Release |
| **Chords** | Chord for bar 1 | Bar 2 | Bar 3 | Bar 4 |

- **Steps:** the white keys are the 16 steps of a bar. Tap an empty one to add a note. Tap a filled one to pick
  it, and once more to take it out. **SEQ** goes to the next bar. "How often" is always, or 90, 75, 50, 25 or 10% of the time, so a loop can keep surprising you. Hold a
  step and turn **KNOB1** to make just that note brighter or darker (not on drums).
- **Kit:** a white key picks the drum. Hold it and turn **KNOB1** for its brightness.
- **Envelope:** hold the instrument's button and **KNOB3** becomes sustain.
- **Chords:** white keys 1 to 6 pick the scale (minor, major, dorian, phrygian, mixolydian, harmonic minor). Keys 9 to 15
  bring in new chords in the style of each animal.
- **Your own sounds:** on the sound, shape and envelope pages, tap **SAVE** to keep the sound as yours. There is room for 64,
  and they come after the animals' own when you turn **PRESETS**. Hold **SAVE** to remove one.
<!-- /controls -->
