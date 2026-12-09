# OpenTS-PS4 Android Coverage Test 0.5.2

Private test build: **OpenTS Features Test 0.5.2**, title **OTPS40024**, app version **00.56**. Install `OpenTS-PS4-0.5.2-features-test.pkg`. Existing game files and saves are reused; earlier PKGs are preserved. No console firmware changes.

## Added PS4 equivalents

- Native keyboard and mouse adapters, with optional runtime module lookup. Missing HID services leave controller input available. Includes letters/numbers/function/navigation keys, modifiers, repeat, mouse buttons, relative cursor movement and wheel zoom. Focus loss, unplugging and reconnecting release/rearm input. Keyboard and mouse share the cursor with the DS4; the SDL mouse backend is not assumed to exist on PS4.
- Touchpad one-finger swipe pans the battlefield; two-finger pinch changes zoom. Touchpad click retains control groups. The Share and PS buttons retain the console's system functions.
- **Options → Game Controls → About → PS4 Files and Updates** provides save backups, setup reopening, USB update guidance and the last export location. Some artwork menus show Options directly; choose About from Game Controls.
- **Back up saves to USB** creates a fresh folder under `USB:/opents-ps4/exports/saves-…`. It preserves original saves and excludes profile keys/game data. `COMPLETE.txt` marks success; an interrupted export is marked incomplete. Backups run from the main menu. Restore instructions are included in each backup.
- **Manage game files** closes the app after confirmation. Reopen it to choose language, download, or import a folder/ZIP again. Setup runs before graphics initialization, avoiding competing video outputs. Data installs to `/data/opents-ps4/data`; manual USB data belongs in `USB:/opents-ps4/data`. Saves/settings remain at `/data/opents-ps4/user`.
- Lobby **Copy Code** writes `USB:/opents-ps4/exports/room-code.txt`. Chat reports similarly write `chat-report.txt`. Paste Code reads a 32-character code from `USB:/opents-ps4/room-code.txt` or the exported code file. If USB is unavailable, the app retains an internal copy and shows its location. These actions export files; they do not email anyone automatically.
- Host IP details can fetch public IPv4 over verified HTTPS. Public relay rooms still need no port forwarding.
- PS4 updates use the existing GoldHEN Package Installer. The app lists OpenTS PKGs found at the USB root and explains installation. It checks the PKG header only; use the supplied SHA256 sums. Android's automatic APK downloader/install-provider is replaced by this **manual private PKG workflow**. The app does not contain GitHub credentials or publish a public update feed.

## Correct Android compatibility choice

The two retained Android packages are different:

| Android package | Actual manifest | Multiplayer |
|---|---|---|
| Normal Android 1.4.3, SHA256 starting `c3848fa47a66371d` | versionName 1.4.3, versionCode 42 | Protocol 13, Co-Commander content 10 |
| Co-Commanders Preview APK attached to public release tag 1.4.3, SHA256 starting `7640288cd6b81d1c` | versionName 1.4.2, versionCode 41 | Protocol 12, Co-Commander content 8 |

**0.5.2 defaults to Android 1.4.3 / PS4 (13)**. This includes the newer campaign mission selector and continuation implementation. For the older public preview, select **Released Android preview (12)**. That mode intentionally offers only GDI Mission 1/Nod Mission 1 and no automatic continuation. Version labels alone do not establish compatible multiplayer builds. Both peers must also use matching game files/language/expansion state. The older 0.5.1 menu's Android label was too broad; this build corrects it.

## What has been checked

The coverage inventory in [ANDROID-PARITY.md](ANDROID-PARITY.md) distinguishes included engine functionality, PS4 replacements and physical acceptance. Input/USB tests exercise key edges/modifiers/repeat, focus/rearm, rollover, mouse disconnect, gestures, safe exports, backup preservation, profile-key exclusion, link rejection, PKG filtering and the setup request.

Both selectable lobby formats passed independent recovered-source peer tests. Two final engines also reached the first GDI mission over the TLS relay in the default protocol-13 mode; all 21 logged state samples matched through frame 160, and both reached simulation frame 180 and exited normally. These are same-platform host checks, not physical Android-to-PS4 certification.

The independent full-engine campaign save/load test saved at frame 1359, advanced the world, restored the exact frame/credits/owned structures/infantry positions and health, and resumed simulation. It does not claim a complete production chain or campaign playthrough. The old combined production fixture's unavailable-barracks stage is not proof that saving or infantry production is missing.

Native builds, package extraction/import audits and local hosted-engine tests are not physical PS4 testing. Real keyboard/mouse compatibility, touch gestures, every language/movie/Firestorm mission, long cross-platform matches and full campaign completion still need console/device acceptance. The user has no speakers, so sound is not an acceptance requirement they can verify visually.

The opening GDI tutorial can temporarily lock orders while its script runs, even without audible speakers. Wait for the mission instructions.

For a first test, keep the USB inserted, start a campaign, use Options to save, advance briefly, and load that save. Then try Internet with the matching compatibility mode. Send `USB:/opents-ps4/logs/opents-ps4.log` if anything fails. Existing console firmware 11.00 / GoldHEN 2.4b18.9 is retained.
