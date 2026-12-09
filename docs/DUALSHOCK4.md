# OpenTS-PS4 0.4 - DualShock 4 campaign controls

This native PS4 controls-test build has not been physically tested on a console. Local validation feeds raw Orbis-shaped controller samples through the real engine input path. Console builds use `scePadReadState`; host replay is excluded from the native executable.

## Default controls

| Control | Action |
| --- | --- |
| Left stick | Move cursor |
| D-pad | Fine cursor movement |
| Right stick | Pan battlefield camera |
| Cross | Select, issue contextual move/attack orders, confirm menu/sidebar buttons |
| Hold Cross + left stick | Drag a selection box |
| Circle | Cancel / right click / back |
| L2 held | Precision cursor at one-quarter speed |
| R2 held + Cross/drag | Add to selection (Shift) |
| Square | Select same unit type |
| Triangle | Attack move at cursor |
| L1 / R1 | Zoom out / in |
| L3 | Place ready building, then position with cursor and Cross |
| R3 | Deploy selected units, including an MCV |
| L2 held + R3 | Stop selected units |
| Touchpad click | Control groups and Jump to Base |
| Options | Pause/options, menu back, full-screen movie skip |

The PS button remains with the console. Share remains a console system action. In 0.5.2, one-finger touchpad swipe pans the camera and two-finger pinch changes zoom; physical gesture acceptance is pending. Orders retain the game's ownership, visibility and placement rules. Controls respect scripted mission input locks. The camera stick is disabled while dragging or while a dialog owns input.

Open **Options > Game Controls > Controls > DS4 Guide** for an on-screen reference. Action remapping and cursor speed use PlayStation labels. Mappings save to `/data/opents-ps4/user/DS4-CONTROLS.cfg`, separate from handheld mappings. To restore defaults after a bad mapping, close the app and rename `DS4-CONTROLS.cfg` before launching again. The table describes defaults. L2/R2 modifiers are fixed; remapping another action to R3 takes precedence over its deployment shortcut.

The existing save-name widget uses D-pad to choose letters, Cross to insert, Circle to delete and Options to confirm. A full hosted-engine controller save/load round trip passed in 0.5.2; physical console acceptance remains open. The test versions share the user folder: back up existing `Saved Games` before testing saves across versions.

## First console test

1. Keep your existing homebrew-enabled firmware/environment. Install `OpenTS-PS4-0.4-controls-test.pkg` with your current package installer. It uses separate title ID `OTPS40004`, version `00.40`; earlier builds are preserved.
2. Supply complete game data under `/data/opents-ps4/data`, `/mnt/usb0/opents-ps4/data` or `/mnt/usb1/opents-ps4/data`. No original game archives are included.
3. Put a single line `safe` in `/data/opents-ps4/user/display.cfg` for the locally validated 640x480 logical layout. Audio is optional for this visual test; the current user has no speakers.
4. Start with both sticks centred and every button released. Use the pad assigned to the console's initial logged-in user. This version supports one pad/user, without user switching or multiple-controller assignment.
5. Select Tiberian Sun, New Campaign, campaign and difficulty using cursor/Cross. Wait for scripted opening scenes to release control. Select a friendly unit and order it to move on visible ground. Then test drag selection, right-stick camera, L2 precision, R2 additive selection and Circle cancel.
6. Test Options/resume. On a base-building mission or skirmish, try R3 deployment, sidebar production and L3 placement. Use Touchpad click for groups/base.
7. Disconnect while holding Cross. The click should release. Reconnect, centre both sticks and release all buttons/triggers before resuming; held input is intentionally not replayed. Repeat after leaving and returning to the application.
8. Collect `/data/opents-ps4/user/menu.log`. Report firmware, homebrew/GoldHEN version, connection type, mission and the exact failing control. No firmware modification is needed.

## Implementation

Direct OpenOrbis pad reads replace SDL joystick input for the engine. Every sample replaces all axes/buttons, including neutral values. Disconnection or read failure releases held input, then waits for neutral before re-arming. Invalid handles are retried. Only handles opened by this layer are closed.

Cursor travel uses elapsed time, a 20% deadzone, gradual response and fractional pixel accumulation. Long stalls contribute at most 50 ms of motion. Presentation/zoom mapping remains in the existing engine path. Pointer movement also updates building-placement previews through the engine mouse-move handler. The PS4 target restores the rectangle corner/validity getters that the imported source had replaced with independent fields. This corrects the 16-pixel disagreement between battlefield hit tests, real clicks and render origins. Both complete engines were rebuilt with the corrected rectangle layout.

Useful log markers: `PS4_PAD_INIT`, `PS4_PAD_OPEN`, `PS4_PAD_CONNECTION`, `PS4_PAD_READ_FAILED`, `PS4_GAMEPLAY_START`, `PS4_GAMEPLAY_TICK`.

The backend audit found stale-neutral filtering and inconsistent right-stick indices in the [upstream SDL PS4 joystick source](https://github.com/OpenOrbis/SDL-PS4/blob/master/src/joystick/ps4/SDL_sysjoystick.c). Direct reads avoid those mappings. Native-transport tests use the real SDK pad declarations with OS calls mocked.

See [validation results](CONTROLS-RESULTS.md). Native controller behavior, long sessions, all missions, campaign completion and save/load still need physical PS4 testing. Networking remains disabled.
