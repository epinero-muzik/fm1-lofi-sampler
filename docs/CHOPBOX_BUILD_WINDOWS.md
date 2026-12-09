# Building CHOPBOX OS on Windows (step by step)

Needs: Windows 10/11 (64 bit). Nothing else is installed beforehand; `curl.exe`, `tar.exe` and PowerShell are part of Windows.

1. **Install the JieLi toolchain 2.5.3.** Download <https://jl-update.oss-cn-shenzhen.aliyuncs.com/2.5.3.exe>, double-click it, accept the default install folder. Afterwards the file `C:\JL\pi32\bin\clang.exe` must exist (open File Explorer and look). If the installer put it somewhere else, use that folder instead of `C:\JL\pi32` below.
2. **Download the code.** Open <https://github.com/epinero-muzik/fm1-lofi-sampler/archive/refs/heads/chopbox-os.zip> (the ZIP of the `chopbox-os` branch).
3. **Unzip it to a short path.** Right-click the ZIP, *Extract All…*, choose `C:\fm1`. You get `C:\fm1\fm1-lofi-sampler-chopbox-os\`.
4. **Open PowerShell in the firmware folder.** Press the Windows key, type `PowerShell`, press Enter. Then type (Enter after each line):

       cd C:\fm1\fm1-lofi-sampler-chopbox-os\firmware

5. **Build.** One line (copy all of it):

       powershell -NoProfile -ExecutionPolicy Bypass -File .\sdk\Build.ps1 -FirmwareOnly -Toolchain 'C:\JL\pi32'

   It takes a few minutes. It ends with a line saying the build passed. Any red error stops it: copy the last 15 lines.
6. **Find the result:** `C:\fm1\fm1-lofi-sampler-chopbox-os\firmware\build\dx7\generated\FM1_OFFICIAL_OPEN.fwsc`
7. **Try it in the emulator.** Windows app: open PowerShell in the emulator folder and run `.\fm1-live.exe --fwsc "C:\fm1\fm1-lofi-sampler-chopbox-os\firmware\build\dx7\generated\FM1_OFFICIAL_OPEN.fwsc"`. Or the web emulator (joakimeriksson.github.io/fm1-emu) and pick the `.fwsc` file.

## If the build stops
- **`FM1 runtime heap is N bytes; need at least 49152`**: the firmware uses too much RAM. Open `firmware\app\lofi_engine.c` in Notepad, find `REC_SB_MAX = 250` and change it to `120` (about 5 s of recording instead of 10 s), save, run step 5 again. Keep halving until it passes. Copy the same edit into `core\lofi_engine.c`.
- **toolchain / manifest / hash mismatch**: the installed toolchain is not 2.5.3. Install exactly 2.5.3.
- **`-Wframe-larger-than` or section warnings**: real errors for the device, send them over.
- **app image N bytes (limit 453921)**: the program must be at most 453,921 bytes.
