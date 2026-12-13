# OpenTS-PS4

**OpenTS-PS4** brings *Command & Conquer: Tiberian Sun* and its *Firestorm* expansion to PlayStation 4. It’s a free, unofficial port of [OpenTS](https://github.com/OpenTS-Developers/OpenTS), maintained by **GEARS0FUMP45**, alongside [OpenTS-A for Android](https://github.com/g0ump45/OpenTS-A).

Play the original campaigns and skirmishes with a DualShock 4 and a compact tactical panel styled to match the game. Multiplayer includes LAN matches and experimental public lobbies, with room codes, chat, player profiles and match history.

**Co-Commanders** is a campaign co-op mode where two players share a faction while using independent cameras and colour-coded selections. Check the release notes for available missions, matching builds and testing limits.

## Install on PS4

1. On a **PS4 already set up to run homebrew packages**, download the **PKG** under **Assets** on the [Releases page](https://github.com/g0ump45/OpenTS-PS4/releases). The current release is [OpenTS-PS4 v1.0](https://github.com/g0ump45/OpenTS-PS4/releases/tag/v1.0), marked as a prerelease.
2. Copy the PKG to USB and install it using your existing **GoldHEN Package Installer**. Launch **OpenTS-PS4 (C&C TS & FS)**.
3. If game files are missing, choose your language and **Download freeware game files**. Keep setup open until installation finishes, then select **Start game**. Campaign movies are an optional larger download.
4. Alternatively, use **Choose installation folder** or **Choose ZIP** to import a complete installation. For manual USB setup, put all game data in `USB:/opents-ps4/data/`, with `TIBSUN.MIX` directly inside that folder. One MIX file alone is not a complete installation.

Downloads and imports install to `/data/opents-ps4/data` on the internal drive. Saves and settings stay separately in `/data/opents-ps4/user`. See the [game-file guide](docs/GAME-DATA.md) for languages, imports and folder layouts.

For updates, close the game, back up saves and install the new PKG over the existing app. Keep your game-data and user folders; another game-file download is unnecessary when the installation is complete. File management, USB save backups and update information are under **About OpenTS-PS4 → PS4 Files and Updates**.

## DualShock 4 controls

| Control | Action |
| --- | --- |
| Left stick | Move the cursor |
| D-pad | Fine cursor movement |
| Right stick | Pan the battlefield |
| Cross | Select, issue move/attack orders or confirm a button |
| Hold Cross and move the cursor | Draw a selection box |
| Circle | Cancel, right-click or go back |
| Hold L2 | Precision cursor movement |
| Hold R2 while selecting | Add to the selection |
| Square | Select units of the same type |
| Triangle | Attack-move at the cursor |
| L1 / R1 | Zoom out / in |
| L3 | Place a ready building, then position it and confirm with Cross |
| R3 / L2 + R3 | Deploy / stop selected units |
| Touchpad click | Control groups and Jump to Base |
| Options | Open Options, return from menus or skip a fullscreen movie |

Touchpad swipes also pan the camera, and a two-finger pinch changes zoom. Open **Options → Game Controls** for controller remapping, cursor settings and the on-screen DS4 guide. See the [controller reference](docs/DUALSHOCK4.md) for more detail; its historical test sections describe older builds.

The tactical panel has **Menu | Base | Info** above **Groups + | Orders +**. Expand Orders for Attack Move, Stop, Guard, Deploy and Cancel. Press **Info**, then choose a build icon or an owned unit; holding a production icon does not open information.

Open **Menu → Game Controls → Tactical Buttons / Help** to adjust button size, spacing and top/bottom/hidden placement, or open help. The controls guide appears only when requested.

## Multiplayer

For LAN, connect both devices to the same network and open the LAN menu. For public games, open **Internet**, choose **Host Lobby → Public** on one device, and **Browse Public Rooms** on the other. Both players should appear in the lobby and select Ready before the host starts.

Cross-platform play with Android, ARM64 and RISC-V requires matching **protocol 13** builds and the same game data, maps and expansion selection. The corrected Android **1.4.4, version code 47** includes the public-lobby configuration. Older protocol 11/12 builds are incompatible.

Public lobbies are experimental. Full physical four-platform matches and the previously reported Android desync still need tester confirmation; matching protocol numbers alone do not guarantee a desync-free game.

## Reporting a problem

Please [raise an issue](https://github.com/g0ump45/OpenTS-PS4/issues) with the release/PKG filename, PS4 model, firmware and GoldHEN version, mission or map, and steps to reproduce the problem. For multiplayer, include the other devices/builds and which device hosted.

Insert a writable USB containing an `opents-ps4` folder before launch. Collect `USB:/opents-ps4/logs/opents-ps4.log` after closing the app. The internal fallback is `/data/opents-ps4/user/menu.log`. Older diagnostic reports can be exported through **PS4 Files and Updates → Recover diagnostic logs**.

## Building from source

Use the corresponding **source ZIP attached to the release** for that exact PKG. Release snapshots can contain changes ahead of the default branch. The [build guide](docs/BUILD.md) and [source provenance](docs/PROVENANCE.md) describe the OpenOrbis setup and earlier build milestones.

## Support

Support is optional. All features stay free. Donations do not buy game files or content. Support development on [Ko-fi](https://ko-fi.com/gears0fump45) or [GitHub Sponsors](https://github.com/sponsors/g0ump45). You can also find **Support OpenTS-PS4** under **About OpenTS-PS4** in the game.

## Special thanks

A big thank-you to **Mark Feuerborn** for his ideas, suggestions, testing and bug reports across the OpenTS ports. His detailed logs and screenshots have helped improve controls, display behaviour, campaign playback and multiplayer.

Mark also ported **Dune II to an ESP32 microcontroller**. Check out his project on [Mark Feuerborn’s GitHub](https://github.com/MarkFeuerborn).

## Credits and licence

Thanks to the [OpenTS developers](https://github.com/OpenTS-Developers/OpenTS) for the engine, and the [OpenOrbis project](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) for the PS4 toolchain.

**Westwood Studios** created Tiberian Sun and Firestorm, and **Electronic Arts** published them. OpenTS-PS4 is an unofficial community project, independent of Electronic Arts and Sony. Game names and assets belong to their respective rights holders.

See [LICENSE.md](LICENSE.md) for GPLv3 and additional terms, and [third-party notices](docs/THIRD-PARTY.md) for dependency credits and licences.
