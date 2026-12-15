# Chopbox OS — Workflow Guide

**A boom-bap sampler workflow for the M-VAVE FM-1 — by Epinero**

![Chopbox OS](img/chopbox/00-cover.jpg)

This guide walks through the whole workflow, from flashing the firmware to backing up your finished song. With Chopbox OS you get a sample sequencer, chops on the keys, song mode, undo and redo, per-sound volume, and recording straight from your phone over USB-C.

> **Work in progress:** Chopbox OS is still being developed, so details can change between versions.

---

## Quick reference

**Pages**

| To open | Press |
|---|---|
| Home (play the kit) | **HOME** |
| Sequencer | **SEQ** |
| Grid edit | **SEQ** twice |
| Edit (trim, per-key volume) | **EDIT** |
| Save page | **SAVE** once |
| Song mode | **SAVE** twice |
| REC In (record from phone) | **SAVE** three times |
| Setup (click volume) | **SAVE** four times |

**Knobs on Home**

| Knob | Does |
|---|---|
| K1 | Speed |
| K2 | Zone volume |
| K3 | Octave |
| K4 | Zone |

**Handy moves**

- **ALGORITHM left / right:** undo / redo
- **OCT− and OCT+:** switch zones (drums, bass, chops)
- **OCT− + OCT+ together:** mute or unmute the current zone

---

## Step 1 — Flash the firmware

![Connect the FM-1 to your computer](img/chopbox/01a-connect.jpg)

1. Download the firmware file (`CHOPBOX-OS-v0.1.fwsc`) from the **Releases** page: [github.com/epinero-muzik/fm1-lofi-sampler/releases/latest](https://github.com/epinero-muzik/fm1-lofi-sampler/releases/latest).
2. Plug the FM-1 into your Windows computer with a USB-C cable.
3. Hold the **REC** button while you switch the FM-1 on. This puts it in **Download Mode**.
4. Open **M-Flasher**.
5. Choose the `.fwsc` firmware file.
6. Click **FLASH** and wait until it says done.

![Flash with M-Flasher](img/chopbox/01b-flash.jpg)

---

## Step 2 — Load a sample pack

![FM-1 Lofi Editor](img/chopbox/02-editor.jpg)

1. Open the **FM-1 Lofi Editor** in **Chrome**: download `FM1-Lofi-Editor.html` from the Releases page, or use it online at [epinero-muzik.github.io/chopbox-editor](https://epinero-muzik.github.io/chopbox-editor/FM1-Lofi-Editor.html). It only works in Chrome, because it needs Web MIDI.
2. Plug the FM-1 into your computer over USB-C.
3. Click **CONNECT**.
4. Add your WAV files onto the keys, or import an `.lfp` pack, such as `EP-Drums-Bass-Kit.lfp` from the Releases page.
5. Click **UPLOAD** and wait for the bar to finish.

> **Note:** Uploading replaces the old pack on the FM-1. It also removes any takes you added on the device.

---

## Step 3 — Home: play the kit

![Home page](img/chopbox/03-home.jpg)

1. Press **HOME**.
2. Press the keys to play your drums.
3. Use the four knobs: **K1** Speed, **K2** Zone Volume, **K3** Octave, **K4** Zone.
4. Press **OCT−** or **OCT+** to switch banks, such as drums, bass and chops.

---

## Step 4 — Record a pattern

![Sequencer page](img/chopbox/04a-seq.jpg)

1. Press **SEQ**.
2. Turn **K2** to choose how many bars.
3. Turn **SELECT** to choose a pattern, **A** to **H**.
4. Press **REC** and wait for the count-in.
5. Tap your drums on the keys. Every hit is drawn on the grid as you play.
6. Turn **K1 (Quantize)** to snap your hits to the beat.
7. Press **PLAY** to hear your loop.

![Loop playing back](img/chopbox/04b-play.jpg)

---

## Step 5 — Overdub

![Overdub on top](img/chopbox/05-overdub.jpg)

1. Leave the loop running.
2. Press **REC** again.
3. Layer more hits on top: a hat, a ghost snare, a fill.

---

## Step 6 — Undo and redo

![Undo and redo](img/chopbox/06-undo.jpg)

- Turn **ALGORITHM** left to undo the last pass. It can go back several steps.
- Went back too far? Turn **ALGORITHM** right to redo.

---

## Step 7 — Record a sample from your phone

![Phone to FM-1 over USB-C](img/chopbox/07a-phone.jpg)

1. Press **SAVE** three times to open **REC IN**.
2. Plug your phone into the FM-1's USB-C port and cue up your song.
3. Turn **K1** to pick the style.
4. Turn **K2** to set where recording starts.

![REC IN page](img/chopbox/07b-rec-in.jpg)

5. Turn **K3** right to arm. The screen shows **ARMED** and waits for sound on USB-C.

![Armed](img/chopbox/07c-armed.jpg)

6. Press play on your phone. Recording starts by itself.
7. You get about **6 seconds**. Press **REC**, or turn **K3** left, to stop.

![Recording](img/chopbox/07d-recording.jpg)

---

## Step 8 — Chop it

![Chop it](img/chopbox/08a-chop.jpg)

Turn **K4 (After)** to decide how the take is cut:

| Setting | What it does |
|---|---|
| **HITS** | Finds the drum transients and makes up to 16 chops |
| **4 / 8 / 16 EVEN** | Cuts equal slices |
| **NONE** | Keeps one whole sample |

Each chop lands on its own key, so play them. Press **EDIT** to trim the start and end of a chop. **K3** sets that key's volume.

![Play the chops](img/chopbox/08b-play-chops.jpg)

---

## Step 9 — Keep it: add the take to your pack

![Keep it](img/chopbox/09a-keep.jpg)

1. Go back to **REC IN**.
2. Turn **SELECT** right. The take is added to your pack and survives power-off.
3. **Do not switch the FM-1 off while it saves.**

![Added](img/chopbox/09b-added.jpg)

> **Warning:** Uploading a new pack from the web editor wipes takes you added on the device. Back up first (Step 17).

---

## Step 10 — Zones and bass

![Zones and bass](img/chopbox/10-zones.jpg)

- Samples live in **zones**. **OCT−** and **OCT+** switch between them.
- Drums sit on the **kit** zone. In the **bass** zones the keys play pitch.
- Bass plays one note at a time, so notes never overlap.
- If a bass sounds too high or too low, change **K3 (Octave)**.

---

## Step 11 — Volumes

**One key:** In **EDIT**, **K3** sets the volume of just the selected key. 100 is normal.

![Volume per key](img/chopbox/11a-key-volume.jpg)

**A whole zone:** On **HOME**, **K2 (Zone Volume)** changes a whole bank, so you can mix drums and chops separately.

![Volume per zone](img/chopbox/11b-zone-volume.jpg)

**Click (metronome):** Press **SAVE** four times to open **SETUP**. **K1** sets the click volume from 0 to 10.

![Click volume](img/chopbox/11c-click.jpg)

---

## Step 12 — Copy and clear

![Copy and clear](img/chopbox/12a-copy.jpg)

On the **SAVE** page:

- Turn **K4** to copy the pattern to the next slot.
- Turn **K2** left to clear **only the current zone**. For example, you can remove the drums and keep your chop pattern.
- Changed your mind? **ALGORITHM** left (undo) brings it back.

![Cleared one zone](img/chopbox/12b-clear.jpg)

---

## Step 13 — Song mode

![Song mode](img/chopbox/13a-song.jpg)

1. Press **SAVE** twice to open **SONG**.
2. Press keys **1–8** to add patterns **A–H** to your song, in order.
3. Turn **K1** to switch song mode on.
4. Turn **K2** to step through the song, and **K4** to set repeats.
5. Press **PLAY** to run the arrangement.

![Song playing](img/chopbox/13b-song-play.jpg)

---

## Step 14 — Save everything

![Save everything](img/chopbox/14-save.jpg)

1. Press **SAVE** once to open the Save page.
2. Turn **K1** right. Your patterns and settings are saved.

They come back after power-off. Saves are tied to your key layout, so if you load new sounds on the same keys, your patterns stay.

---

## Step 15 — Grid edit

Fix one note without re-recording the whole loop.

![Grid edit](img/chopbox/15a-grid.jpg)

1. Press **SEQ** twice to open **GRID EDIT**. Keys run down the side and time runs across the top, for the zone you're on.
2. Move the cursor:
   - **K1** moves left and right (time).
   - **K2** moves up and down (keys).
   - Or press a key to jump to its row.
3. Turn **SELECT** right to **add** a note at the cursor.

![Add a note](img/chopbox/15b-add.jpg)

4. Turn **SELECT** left to **delete** the note under the cursor. Wrong one? **ALGORITHM** left undoes it.

![Delete a note](img/chopbox/15c-delete.jpg)

5. Turn **K3** to switch zones. Each zone has its own grid.
6. Press **SEQ** again to leave.

![One window per zone](img/chopbox/15d-zones.jpg)

---

## Step 16 — Mute zones, for stems

Record each part separately into your DAW.

![Mute zones](img/chopbox/16a-mute.jpg)

1. Pick a zone.
2. Press **OCT−** and **OCT+** at the same time. A red **MUTE** shows at the top and the zone's notes turn gray.
3. Press both again to unmute.

![Zone muted](img/chopbox/16b-muted.jpg)

**To record stems:** Mute every zone except one, press **PLAY**, and record that run in your DAW. Then swap and record the next zone.

![Record each zone as its own stem](img/chopbox/16c-stems.jpg)

> **Note:** Mutes are not saved. Everything is unmuted after you power off and on.

---

## Step 17 — Back up your whole project

![Project backup](img/chopbox/17a-backup.jpg)

1. On the FM-1, press **SAVE**, then turn **K1** right, so everything is saved.
2. Open the **FM-1 Lofi Editor** in Chrome and go to **Project backup**.
3. Click **CONNECT** and pick the FM-1.
4. Click **BACKUP FROM FM-1**. The editor reads your sounds, chops, patterns and song, and saves one `.chopbox` file on your computer.

![Backup saved](img/chopbox/17b-backup-save.jpg)

**To restore:** Click **RESTORE TO FM-1** and pick the `.chopbox` file.

> **Restore replaces what's on the FM-1.** Takes you added to the pack are included. A take that is only in memory, and not added yet, is not.

---

## That's the workflow

Flash → load a pack → sequence → record → chop → build a song → save.

The firmware is open source on GitHub: **epinero-muzik / fm1-lofi-sampler**.

*Chopbox OS — by Epinero*
