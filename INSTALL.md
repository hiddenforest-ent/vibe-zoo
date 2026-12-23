# Installing Vibe Zoo

This replaces the firmware on your M-VAVE FM-1. You can go back, if you make a backup first. It is free, comes with no
warranty and is at your own risk.

You need the FM-1, charged, a USB cable that carries data (some only charge), and a Windows, macOS or Linux computer.

## 1. Back up what is on it now

1. Get [M-Flasher](https://github.com/jvitkauskas/m-flasher), a free program by Julius Vitkauskas.
2. Connect the FM-1 and switch it on. Press **DOWNLOAD MODE** in M-Flasher.
3. **Back up** the whole flash and keep the file somewhere safe. It is the only way back to exactly what you had, your own
   sounds included.
4. Look at the memory chip's number that M-Flasher shows:
   - `0x856014`: the first chip. Vibe Zoo has been tested on a real FM-1 with this one.
   - `0xB36014`: the newer chip. Vibe Zoo supports it, but it has **not been tried on a real one yet**. Only go on if you are
     happy to be among the first, and have the backup. If the screen shows noise, tell us.

## 2. Install

1. Download `vibezoo-X.Y.fwsc` from this project's [Releases](https://github.com/hiddenforest-ent/vibe-zoo/releases/latest).
2. In M-Flasher, choose **Install firmware** and pick that file. Don't unplug anything until it says it is done.
3. Start the FM-1. You see the Hidden Forest leaf, then the seven animals. Press **PLAY/STOP**.

**Switching off:** wait about 10 seconds after the last thing you changed. Vibe Zoo saves by itself, and switching off in the
middle of a save can stop M-Flasher from connecting later. If that happens, see "If something goes wrong" below.

Updating to a later version works the same way and keeps your clips.

**What happens to old saves:** Vibe Zoo saves in the same part of the memory as other firmwares, and slowly writes over what
they kept there. That is why the backup matters.

## 3. Going back

In M-Flasher, put the FM-1 in download mode and **restore** your backup. That brings back the old firmware and everything
saved with it. Your Vibe Zoo clips are lost.

## If something goes wrong

- **M-Flasher won't connect and says "two reads of the flash differ":** a likely reason is that the FM-1 was switched off in the
  middle of a save. Saving again usually puts it right, and Vibe Zoo does that by itself shortly after every start:
  1. Start the FM-1 normally, leave it on for 15 seconds and switch it off. Then connect it again while holding **REC**.
  2. If that doesn't help, start it again and press **PLAY/STOP**. Turn **ALGORITHM** one click and wait 15 seconds, three
     times in all. Switch it off and connect it again.
- M-Flasher talks to the chip itself, so it usually works when the firmware does not start.
- The Firmware Hub's [rescue page](https://thefirmwarehub.com/tools/rescue/) goes through every case.
- Then open an issue here. Say which chip your FM-1 has, which version you installed and what was on it before.
