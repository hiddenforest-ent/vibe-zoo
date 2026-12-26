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
- **It's ready for small hands.** It starts in [little hands mode](#little-hands-mode), where every black key plays a note too, so a palm on the
  keys makes music, not chaos. Hold **ARP** for 2 seconds to swap those notes for effects.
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

Small hands go for the biggest handful of keys they can find. So Vibe Zoo starts in a mode made for them: every key plays
music, the black ones too, always in key. Grab a fistful and it still sounds good. The black keys follow the instrument you
picked: notes on the bass, whole chords on the chords, drums on the drums.

**Want the effects?** Hold **ARP** for 2 seconds and the black keys become build ups, drops, snare rolls, echoes and more. Hold it
again to go back. The screen tells you when it changes, and the FM-1 remembers your choice when you switch it off.

## What you can do with it

- **Start from 56 songs**. Most open with just a few parts playing, and the rest wait for you to bring them in with a tap
- **Turn a knob for new riffs** whenever you want them
- **Build loops** of a 1/4 bar to 4 bars from drums, bass, chords, lead and ear candy
- **Perform them** with build ups, drops, snare rolls, echo, stutter, tape stop and more on the black keys (hold **ARP** for 2 seconds to switch them on), set how strong
  each one is, and let them land right on the start of the loop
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
- **The black keys join in.** In [little hands mode](#little-hands-mode), which is how Vibe Zoo starts, they play notes in key like the rest.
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

**Can a very young child play it?** Yes, with an adult nearby. It starts in [little hands mode](#little-hands-mode), where every black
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
| **SELECT** | Animal. Your notes stay, the sounds, drums and speed become the new animal's | Which animal plays this part, for mash-ups |
| **PRESETS** | Song: eight for each animal, and a blank one to build from nothing | This part's sound, or the drum kit: the animal's own first, then the other animals', then yours |
| **ALGORITHM** | New riffs for the whole song | A new riff for this part only |
| **KNOB1** | Energy: how full the drums are | This part's level |
| **KNOB2** | Tone: darker to the left, thinner to the right | Delay: a slow click for its time, a spin for how much |
| **KNOB3** | Bounce: how much the rhythm swings | Reverb: how much room this part gets |
| **KNOB4** | Reverb | Release: how long the sound rings on |

While you hold the drums, KNOB2 to KNOB4 do what they do on their own. Holding an instrument works on the edit pages too. A
new song, animal or riff comes in on the next bar, so the beat never trips.

**The mixer: tap ARP.** KNOB1 to KNOB4 become energy, high, mid and low, to turn the highs, mids and lows of the whole song up
or down. The middle is normal, all the way down takes that band out, and all the way up makes it twice as loud. Another tap on
**ARP** brings tone, bounce and reverb back to the knobs. While the mixer is on, the screen shows H, M and L under ALGORITHM. Your mix stays, also over new songs and clips, until you switch off
or tap **HOME** twice.

**Delay for one part:** hold its button and turn **KNOB2**. A slow click changes the delay's time: 1/4, 1/2, 3/4 or 1 beat. A spin
changes how much delay there is. The time is the same for all parts, and a whole beat needs 80 BPM or more. A part's delay and
reverb start from what its sound has anyway. Once you set a part's reverb yourself, the big reverb knob no longer moves it.
Both are kept with loops and clips.

**ALGORITHM** listens to how you turn it. One click is a small change, a quick spin is a fresh idea, and turning back undoes
the last one. While parts are still missing, each click adds the next.

### Instruments

**FX** is the drums, **SEL** the bass, **ENV** the chords, **LFO** the lead and **EDIT** the ear candy.

| Do this | What happens |
| --- | --- |
| Tap | Brings the part in. Its button winks while a part is waiting. After that, picks it for the white keys, and one more tap switches it off or on |
| Hold it a moment | Shows what the knobs do for this part, without switching it off |
| Hold and tap a white key | Picks one of the animal's ready-made riffs, up to 16 of them. On the drums, the first white key switches the snare or clap off and on |
| Hold and press **OCT-** or **OCT+** | A shorter or longer loop: 1/4, 1/2, 1, 2 or 4 bars |
| Hold and tap **REC** | Adds what you just played on it, up to the last 4 bars, to the loop |
| Hold and tap **SAVE** | Saves only this part as a clip |
| Hold and tap **GLO** | Gives this part a key of its own (not the drums) |

With the drums picked, holding a white key for half a second turns that drum off or on in the loop, when little hands mode is off.

### Buttons

| Button | What it does |
| --- | --- |
| **PLAY/STOP** | Play and stop. Hold it and turn **KNOB1** for the speed, 60 to 180 BPM. Hold it and tap **HOME** for the song's own speed. Until then, the speed you set stays when you change songs |
| **GLO** | Key and speed, see below |
| **SAVE** | Opens your clips. Hold it to save the loop that is playing |
| **REC** | Keeps the last 1 to 4 bars you played live. White keys 1 to 4 pick how many. **REC** again saves them, and so does waiting 5 seconds. **HOME** calls it off |
| **SEQ** | Hold it to open the [edit pages](#edit-pages-hold-seq) |
| **HOME** | Back to the animal. Tap it twice there to put the four knobs and the effects back as they were |
| **HOME** + **OCT-** / **OCT+** | Undo and redo |
| **OCT-**, **OCT+** | The white keys an octave down or up, for the part you picked (not the drums), up to two octaves higher. With an effect on: its timing. On the [edit pages](#edit-pages-hold-seq): the whole riff an octave down or up |
| **ARP** | Tap it for the [mixer](#knobs): high, mid and low on the knobs. Hold it for 2 seconds to switch the black keys from notes to effects. Hold it again for little hands mode, which is how Vibe Zoo starts: the black keys play notes in key. Pressing another button while you hold it calls it off |

### Key and speed (GLO)

Tap **GLO** to open this page, and **GLO** or **HOME** to leave it.

| Control | What it sets |
| --- | --- |
| **KNOB1** | The key, one step round the key wheel at a time |
| **KNOB2** | Minor or major |
| **KNOB3** | The speed |
| Hold **GLO** and press **OCT-** or **OCT+** | The size of the reverb, 10 to 100% |

A key you set stays when you change songs.

**A key for one part:** hold its button and tap **GLO**. **KNOB3** switches between its own key and the song's, **KNOB1** picks the
key and **KNOB2** minor or major. Tap another instrument's button to set that one.

Four more scales are on the chords page: dorian, phrygian, mixolydian and harmonic minor.

### Effects

**Hold ARP for 2 seconds first.** Vibe Zoo starts in little hands mode, where the black keys play notes. After that they are
effects, from left to right. They work while the music plays, and stop when it stops.

1. **Hold a key to set the effect up.** Nothing changes in the sound yet, and the screen says LET GO TO START. **OCT-** and
   **OCT+** set its timing, **KNOB1** to **KNOB4** its strength. Take as long as you like.
2. **Let go, and it lands in time.** Most effects wait for the loop to come round, so they start on the one. The table shows which
   start at once. While an effect waits, its key winks and the screen counts down, first the bars and then
   the last four beats: 4, 3, 2, 1. Another tap calls it off, except for the build up.
3. **Tap the key again to switch it off.**

**Changed your mind?** While you hold an effect's key, press any other effect key. Letting go then starts
nothing. For two effects, tap them one after the other.

The loop here is the longest one among the parts that are playing, and at least one bar. "At once" is the next 16th note.

| Key | Effect | Starts | Timing, from **OCT-** to **OCT+** | Usual |
| --- | --- | --- | --- | --- |
| **OP1** | Stutter | At once | 1/16 beat to 1 beat | 1/2 beat |
| **OP2** | Roll: a steady snare roll over the other parts | On the next bar | 1/4 to 1/32 notes | 1/8 notes |
| **OP3** | Tape stop | At once | 1/2 beat to 1 bar | 1/2 bar |
| **OP4** | Build up: only the drop ends it | With the loop | 1 bar to 8 bars | 4 bars |
| **OP5** | Drop: lands with a crash, clears the effects you switched on and brings the parts back in | With the loop | | |
| **OP6** | Low sweep | With the loop | 1 bar to 8 bars | 2 bars |
| **PIT** | High sweep | With the loop | 1 bar to 8 bars | 2 bars |
| **GLO** (the black key) | Echo | At once | 1/4 beat to 1 beat | 3/4 beat |
| **MONO** | Fill: a busy drum fill that leads into the loop's start, and then ends by itself | In the loop's last bar | | |
| **POLY** | No kick | At once | | |
| The last one, with no name | The animal's own move | With the loop | | |

- **Own moves:** Tusk has a piano solo, Stretch half speed, Humphrey a camel ride, Sssven a hiss, Squelch a frog hop, Leroy a slap
  solo and Toco a conga solo.
- **Together:** effects can run at the same time. Only stutter, tape stop and Stretch's half speed swap with each other, and so
  do the two sweeps.
- **Build up, then drop:** tap both, one after the other, and you get one loop of build up and then the drop, right on the one.
- **Strength:** hold an effect's key and turn any of **KNOB1** to **KNOB4**, 10 to 100%. The roll starts at 75%.
- **Timing:** **OCT+** makes an effect longer and **OCT-** shorter. The roll is the exception: **OCT+** makes it faster. They set
  the effect whose key you hold, or else the last one you switched on. The longest stutter needs a speed of 100 BPM or more, and the longest echo 80.
- **Choose what the drop brings back:** hold **OP5** and all five instrument buttons light up. Tap one to leave it out, tap it
  again to put it back, and let go. Until it lands you can hold the key again to change your pick. A part you left out stays off until you switch it on.
  The next drop starts from all again.
- **Hold the drop** a little longer and it also puts tone, reverb and the mixer's high, mid and low back as it lands, also when
  you leave instruments out. A quick tap leaves them alone, and so does changing the drop's strength while you hold it.
- **Hold the key of an effect that is on** to look at its settings. Only a short tap switches it off.
- The settings stay until you switch off or tap **HOME** twice.

### Clips (SAVE)

There is room for 48 clips, up to 16 for each animal.

| Control | What it does |
| --- | --- |
| A white key | Plays that clip, from the next bar. If nothing is playing, it starts the music |
| **SELECT** | Whose clips you see |
| **SAVE** or **HOME** | Back to the animal |

A star marks a clip you played live. When there is no room left, the screen asks which clip to swap: tap its white key, or **HOME** to leave them all as they are.

### Edit pages (hold SEQ)

**SELECT** turns the page, **PRESETS** picks the sound or kit, and **ALGORITHM** makes the part busier or simpler. The instrument buttons
choose the part, **SEQ** goes back to the steps, and **HOME** leaves. Hold an instrument's button and the knobs do what they do
outside the edit pages. On the sound, shape and envelope pages the white keys still play.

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
  it, and once more to take it out. **SEQ** goes to the next bar. A note can last 1 to 16 steps. "How often" is always, or 90, 75, 50, 25 or 10% of the time, so a loop can keep surprising you. Hold a
  step and turn **KNOB1** to make just that note brighter or darker (not on drums). On ear candy made of effects, **KNOB1** picks the effect: zap, blip, chirp, riser and
  more.
- **Octaves:** **OCT-** and **OCT+** move the whole riff of the part by an octave, on any of these pages. The steps page shows it,
  such as +1, and it is saved with your loops and clips. The drums have no octave.
- **Kit:** a white key picks the drum and plays it. Hold it and turn **KNOB1** for its brightness.
- **Envelope:** hold the instrument's button and **KNOB3** becomes sustain.
- **Chords:** white keys 1 to 6 pick the scale (minor, major, dorian, phrygian, mixolydian, harmonic minor). Keys 9 to 15
  bring in new chords in the style of each animal, different ones at every tap. A chord for bar 2, 3 or 4 makes a shorter chord
  loop long enough to hear it.
- **Your own sounds:** on the sound, shape and envelope pages, change something, then tap **SAVE** to keep the sound as yours. There is room for 64,
  and they come after the animals' own when you turn **PRESETS**. Hold **SAVE** to remove one.
<!-- /controls -->
