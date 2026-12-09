# Game data, first-run setup, saves and logs

## Current build: LAN Test 0.5.0

If game files are already installed, launch **OpenTS LAN Test 0.5.0**. It detects `/data/opents-ps4/data` and opens the engine directly. You do not need to download or import again, and movie archives remain optional. This build replaces the PS4 engine presentation path that triggered the reported SDL software-renderer viewport assertion. It writes RGB565 frames and the cursor to the SDL window framebuffer using surface blits, without creating an SDL renderer or using its command queue. Engine initialization and resize detection use the surface dimensions rather than querying an absent renderer. The current build uses cached nearest-neighbour scaling for 32-bit output, retains the pacing fix and logs aggregate display timings every five seconds. Setup, saves/settings, installed data, HTTPS trust and USB logging are retained.

## First-run setup

If no usable game data is found, the app opens **Install game files**, following the Android first-run flow. You can select English, Spanish, German or French, download the freeware packages, choose an installed game folder, or choose a ZIP containing one installation. The screen is drawn without game assets, so setup works before TIBSUN.MIX is installed.

Use the DualShock 4 D-pad to select a row, Cross to confirm, and Circle to go back or cancel a running installation. Select the language row to cycle languages; Left/Right also change it. Download opens a size/storage confirmation. For English, choose **Game + campaigns + music â€” 147 MB** to install all playable mission data and music, or **Also include campaign movies â€” 1.24 GB** for the larger download. Movies are optional; allow 1 GB free for the smaller install or 3 GB with movies. Keep the screen open and the network connected. Cancelled downloads retain their partial files; choosing Download again resumes them. Every completed archive is checked against its pinned length and SHA256 before extraction. A failed check appears on screen and in the log.

Choose folder and Choose ZIP open a browser for USB0, USB1 or `/data/opents-ps4`. For a folder, navigate to the installed game's root and select **Use this installation folder**. ZIP selection imports directly. Nested INI, MIX and MOVIES layouts are supported. Choose one installation, not a disc image or an executable installer. Copies preserve settings and saves and exclude executable files. Only data files are imported; LANGUAGE.DLL is parsed as text-resource data and is never executed.

**Downloads and imports install to `/data/opents-ps4/data` on the PS4 internal drive.** You do not have to prepare a data folder when using Download. The app creates its own storage. After completion select **Start game**, or close and relaunch from the PS menu. If installation was interrupted while committing files, the pending marker returns you to setup until a retry succeeds.

The setup screen now uses two buffers and waits for the vertical-sync flip before reusing the previous display buffer. It redraws only when the displayed information changes. HTTPS loads a bundled Mozilla CA list into the native HTTP context with certificate/hostname/date checks enabled, and uses keepalive connections to retain the custom trust on affected firmware paths. The certificate bundle is compiled into the app, so the current-process filesystem access change cannot hide it. Errors include their hexadecimal code on screen and in the USB log.

The menu and installer have local test coverage, including actual English freeware package extraction/install and installed-file CRC checks. Native display, HTTPS/TLS, archive extraction, language rendering and the full engine still require testing on the console. A successful host test is not a claim that the PS4 game starts.

## Manual data placement

You may still place a complete legally obtained installation directly on USB:

```text
USB root/
  opents-ps4/
    data/
      tibsun.mix
      local.mix
      [all remaining complete game data]
    logs/
      opents-ps4.log
```

On your PC's current USB drive that is **`J:\opents-ps4\data`**. On PS4 it is `/mnt/usb0/opents-ps4/data` or `/mnt/usb1/opents-ps4/data`. MIX names are detected without regard to case. `tibsun.mix` must be directly inside `data`; it identifies an installation but is not the entire game. Some installations have a loose `local.mix`; the freeware installer keeps it inside TIBSUN.MIX, so a separate copy is not required.

The internal manual destination is `/data/opents-ps4/data`. Search order is internal, USB0, USB1 and `/app0/data`. Game files are not bundled with the PKG or source archive. Existing complete data skips first-run setup.

For imports, the source folder or ZIP may be elsewhere on the USB: the browser locates it, then copies the supported game data to internal storage. Leave several GB free internally; allow roughly 3 GB for English setup, 4 GB for Spanish, 4.5 GB for German and 3.5 GB for French. The PS4 storage API has not yet been validated, so these are guidance amounts; storage write errors stop setup and appear in the log.

## Saves and settings

Saves and settings remain at **`/data/opents-ps4/user`**, separate from game data and logs. Setup never imports SUN.INI, KEYBOARD.INI, DDRAW.INI, SPAWN files or QUEST saves over these. Language choice and managed language filenames are recorded in the data directory. English setup is the safest first console test; localized game text/voice/movie support follows the Android data packages and resource reader but still needs native verification.

## USB logs

Insert the writable USB before launching and keep it connected. The new engine uses the current-process GoldHEN SDK access method confirmed by your USB Raw Reply Test 0.4.7. It requests access before opening the engine logger. It does not modify console firmware.

Logging prefers USB0, then USB1. The drive must already contain either the `opents-ps4` folder or the `OpenTS-PS4-USB-TEST.log` created by 0.4.7, to distinguish the real drive from empty mount placeholders. Your successful test log provides that anchor. Logs append to **`opents-ps4/logs/opents-ps4.log`**; if the nested folder cannot be opened, the root fallback is **`OpenTS-PS4.log`**. If no writable USB is available, use `/data/opents-ps4/user/menu.log` internally. Existing internal reports are copied to USB when possible.

Application stdout/stderr and startup stages are unbuffered, with synchronous writes where supported. This cannot capture PS4 system crash dumps or failures before the application logger. Close the app before removing USB. Share `opents-ps4/logs/opents-ps4.log` (or the root fallback) after a test.


## Managing files after installation (0.5.2)

Open main-menu Options → Game Controls → About → PS4 Files and Updates. Manage game files closes the app after confirmation; reopen it to run setup. Downloads/imports still install to `/data/opents-ps4/data`; a manual USB install goes in `USB:/opents-ps4/data`. Saves remain in `/data/opents-ps4/user/Saved Games`. Back up saves exports a separate copy to `USB:/opents-ps4/exports/saves-…` and keeps originals and profile credentials separate. Private PKG updates use the console's existing package installer. No new game download is needed when the existing data is complete.
