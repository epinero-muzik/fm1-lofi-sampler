<p align="center">
  <img src="https://github.com/epinero-muzik/fm1-lofi-sampler/raw/main/docs/img/chopbox/00-cover.jpg" alt="CHOPBOX OS - a boom-bap sampler workflow for the M-VAVE FM-1" width="820">
</p>

<h3 align="center">Turn your M-VAVE FM-1 into a pocket boom-bap sampler.</h3>
<p align="center">Chop samples, sequence beats, build songs, all on the keyboard. Free and open source.<br><b>Made by Epinero</b></p>

---

> [!WARNING]
> **Early work-in-progress build.** It runs on a real FM-1, but expect rough edges and changes between versions.
> **Flashing replaces your FM-1's firmware. You do it at your own risk.** You can always flash a different firmware the same way.

## ⬇️ Downloads

| File | What it is |
|---|---|
| **`CHOPBOX-OS-v0.1.fwsc`** | **The firmware.** Flash this to your FM-1 with M-Flasher. |
| `FM1-Lofi-Editor.html` | The sample pack editor: load sounds, upload packs, back up and restore projects. Open it in **Chrome**. |
| `EP-Drums-Bass-Kit.lfp` | Epinero's drum kit and bass pack, ready to upload from the editor. |
| `Chopbox_OS_Guide.pdf` | The illustrated step-by-step guide (17 steps with pictures). |

Prefer not to download the editor? Use it online: **[epinero-muzik.github.io/chopbox-editor](https://epinero-muzik.github.io/chopbox-editor/FM1-Lofi-Editor.html)**

## 🔥 What it does

<p align="center">
  <img src="https://github.com/epinero-muzik/fm1-lofi-sampler/raw/main/docs/img/chopbox/release-collage.jpg" alt="Sequencer, chop, song mode and grid edit screens" width="820">
</p>

- 🥁 **Sequencer:** 8 patterns (A–H), choose the bar count, count-in, quantize, and overdub on a running loop
- 📱 **Record from your phone:** sample straight over USB-C. Arm it and recording starts when the sound does
- ✂️ **Auto-chop:** HITS finds the drum hits (up to 16 chops), or cut 4 / 8 / 16 even slices. Every chop lands on its own key
- 🎚️ **Trim and level:** set start, end and volume per chop, plus a volume per zone
- 🎹 **Zones:** drums, chops and chromatic bass, switched with OCT− / OCT+
- 🔁 **Undo and redo:** turn ALGORITHM left or right
- 🧩 **Grid edit:** add or delete single notes without re-recording
- 🎼 **Song mode:** chain patterns with repeats into a full arrangement
- 🔇 **Zone mute:** OCT− + OCT+ together, so you can record each part as its own stem
- 💾 **Saves everything:** patterns, settings and kept takes survive power-off. Back up the whole project to a `.chopbox` file

## 🚀 Get started

1. Download **`CHOPBOX-OS-v0.1.fwsc`** from this page.
2. Plug the FM-1 into a Windows computer with a USB-C cable.
3. Hold **REC** while you switch the FM-1 on. This puts it in Download Mode.
4. Open **M-Flasher**, choose the `.fwsc` file and click **FLASH**. Wait until it says done.
5. Open the editor in **Chrome**, click **CONNECT**, load `EP-Drums-Bass-Kit.lfp` (or your own WAVs) and click **UPLOAD**.
6. Press **HOME** and play. 🎶

📖 **Full walkthrough:** [Chopbox OS workflow guide](https://github.com/epinero-muzik/fm1-lofi-sampler/blob/main/docs/CHOPBOX_OS_GUIDE.md), or the PDF attached below.

## 🎛️ Quick reference

| To open | Press |
|---|---|
| Home (play the kit) | **HOME** |
| Sequencer / Grid edit | **SEQ** / **SEQ** twice |
| Edit (trim, per-key volume) | **EDIT** |
| Save / Song / REC In / Setup | **SAVE** once / twice / three times / four times |

## ⚠️ Good to know

- **Takes are short:** a recording is about 6 seconds. Chop it, then **keep** it (REC IN → turn SELECT right) so it survives power-off.
- **Uploading a new pack replaces the old one,** including takes you kept on the device. Back up first.
- **Mutes are not saved.** Everything is unmuted after a power cycle.
- **There's no export to a USB drive.** The FM-1's USB-C port works as a device, not a host. To get your music off it, record stems into your DAW over USB-C, or back up the project from the editor.
- **The editor needs Chrome** (Web MIDI).

## 🛠️ Source

Built automatically by GitHub from the [`chopbox-os`](https://github.com/epinero-muzik/fm1-lofi-sampler/tree/chopbox-os) branch.

---

<p align="center"><b>CHOPBOX OS — made by Epinero</b><br>If you make a beat with it, tag me. I want to hear it. 🔊</p>
