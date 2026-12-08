# DualShock 4 controls validation - 0.4

All results below are local Linux validation or cross-build/package inspection. **Physical PS4 tested: false.** Native pad reads, USB/Bluetooth behavior, display, sound routing and firmware compatibility still need a console.

## Full engine controller runs

The raw Orbis-shaped fixture feeds the same decoder and engine pad handler used by the native reader. It drives cursor axes and button states; it does not call unit selection/movement APIs to manufacture success. Menu choices go through the real UI. Native OS calls are mocked only in the separate transport unit test.

| Result | Campaign | Skirmish |
| --- | --- | --- |
| Scenario | GDI1A.MAP | G_CANYON.MAP |
| Session type | 0 | 5 |
| Final simulation frame | 1495 | 14382 |
| Process exit | 0 | 0 |
| Select friendly unit | Passed | Passed |
| Queue real move mission for selected unit | Passed | Passed |
| Unit position changes | Passed | Passed |
| Hold Cross and drag from empty selection | Passed | Passed |
| Right-stick camera, then neutral stability | Passed | Passed |
| Disconnect while holding Cross / neutral re-arm | Passed | Passed |
| Focus loss while holding Cross / neutral re-arm | Passed | Passed |
| Touchpad opens groups, Circle closes | Passed | Passed |
| Options opens and resumes pause menu | Passed | Passed |
| Invalid mixer samples | 0 | 0 |

The campaign's opening script was allowed to finish normally. No mission input lock or selection rule was bypassed, and assertions remain enabled. The host skirmish's fast simulation advances far more frames per wall-clock second; frame totals are not equal-duration benchmarks. The test waits for completed control actions before capturing and exiting. The final skirmish screenshot looks into shroud after the deliberate camera pan; it is not a startup or rendering failure.

`PS4_CONTROLLER_MOVE_QUEUED` verifies a `MEGAMISSION` / `MISSION_MOVE` event for the actual selected object. This avoids falsely rejecting legitimate pathfinding adjustments to a neighbouring destination cell. The later position check and empty-selection drag check exercise actual simulation and selection state. Stop-chord input is emitted before the drag and Circle clearing is asserted; the stop command itself is not independently certified by that combined marker. Deployment, production/placement, attack move, every zoom/modifier combination and save/load need additional coverage.

`PS4_AUTOPLAY_UNEXPECTED` in the post-start groups/options/return menus comes from the startup-only menu-target fixture; the separate controller sequence owns those later dialogs. Both final runs complete all required markers, capture once and exit normally.

## Campaign targeting blocker and fix

Before the geometry fix, the fixture's hit test found the intended infantry at press and release, but the real mouse-message handler found no object and selection stayed empty. The imported `TRect` had replaced its corner/validity accessors with independent fields: `TopLeft` stayed at 0,0 even when the battlefield's Y origin was 16. Renderer/hit-test calculations and real click dispatch therefore disagreed.

The PS4 target restores computed `TopLeft`, `TopRight`, `BottomLeft`, `BottomRight` and `IsValid` properties. `Rect` contains only X/Y/Width/Height again. Tests verify nonzero origins, changed/copy rectangles, validity, a 16-byte layout, four explicitly serialized values and the exact tactical frame/relative round trip. Both complete engines were rebuilt from clean Linux-local copies; all 1,442 copied source files match the retained source SHA256 manifest. No old/new rectangle layouts are mixed. After gameplay checks, selection logging was hardened to preserve the original assertion and avoid an extra class/type dereference; both targets were rebuilt/relinked. Control and geometry behavior were unchanged.

The before-fix trace is retained as `controls-campaign-before-geometry.txt`. The final campaign trace reports immediate selection success, a real queued movement event and completion of the controller sequence. This was an input-coordinate defect, not evidence that the selected infantry was deliberately unselectable.

## Pad reader checks

- Raw decoding: all 14 mapped buttons, signed stick extrema, right-stick indices, both triggers, recenter and disconnected neutral state passed.
- Native transport compiled against the actual SDK declarations with OS calls mocked: open/read, neutral values, same-handle reconnect, failed-read release/retry and owned-versus-borrowed handle closing passed.
- The native ELF contains no host raw-fixture injection, automated game-check/exit markers or mocked-transport test markers.

## Audio retained

| Local PCM measurement | Campaign | Skirmish |
| --- | --- | --- |
| Format | Stereo 16-bit, 48 kHz | Stereo 16-bit, 48 kHz |
| Captured seconds | 12.000 | 8.896 |
| Peak | 0.746338 | 0.567261 |
| RMS | 0.067046 | 0.040561 |
| Nonzero gameplay mixer samples | 7071632 | 845792 |

These are bounded local post-mixer recordings, not PS4 audio captures. Campaign recording starts at scenario start and includes the scripted opening; it does not cover every later controller action.

## Native artifacts and reproduction

OpenOrbis v0.5.4 / Clang-LLD 18 produced native ELF, OELF, eboot and a separately titled homebrew PKG (`OTPS40004`, version `00.40`). PKG magic, extracted executable/runtime-module byte comparisons, SFO and ELF inspection passed. Exact hashes are in `controls-artifacts.json` and the distribution SHA256 file. `controls-preservation.json` records unchanged hashes for all 43 previous distribution files and 1,423 original external source files.

Reproduction scripts: `build-controls.sh`, `build-controls-clean-lab.sh`, `test-geometry-host-lab.sh`, `test-pad-host-lab.sh`, `test-controls-host-lab.sh campaign`, `test-controls-host-lab.sh skirmish`, and `analyze-controls.py`. The lab scripts require the existing WSL tools/data setup described in [BUILD.md](BUILD.md). Complete game archives are intentionally not included.

Evidence: `controls-validation.json`, `controls-campaign-run.txt`, `controls-skirmish-run.txt`, the corresponding PNGs, `controls-pad-unit-run.txt`, `controls-geometry-run.txt`, both clean-build logs/snapshot checks and package inspection files.

Hardware play, all missions, campaign progression/completion, save compatibility and long-session stability remain unverified. No console firmware was changed.
