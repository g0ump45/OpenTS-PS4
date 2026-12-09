# Android feature coverage — 0.5.0 update

Full Android feature parity is a requirement, not a completed claim. The PS4 build does **not** currently include every working Android feature. LAN now has a native UDP backend; Internet relay/directory/profile operations remain disabled. Inherited source and visible menu entries do not establish a working feature. This audit is separate from the scaler update.

## Reference

Compared against [OpenTS-A 1.4.3](https://github.com/g0ump45/OpenTS-A/releases/tag/1.4.3), the latest public release observed on 9 December 2026. Its tag and main resolve to `bbd5c60932f9cca40a2cc71f4fcd678cad497bbd`. The [README](https://github.com/g0ump45/OpenTS-A/blob/bbd5c60932f9cca40a2cc71f4fcd678cad497bbd/README.md), [Android game-file guide](https://github.com/g0ump45/OpenTS-A/blob/bbd5c60932f9cca40a2cc71f4fcd678cad497bbd/docs/ANDROID-GAME-FILES.md) and Android build selection were inspected. The released Co-Commanders preview advertises GDI Mission 1 and Nod Mission 1; the source contains additional campaign work. Do not treat unfinished Android development as certified release functionality.

The PS4 engine was imported from the newer local PortMaster tree described in PROVENANCE.md. Its broad engine source glob includes campaign, skirmish, save/load, autosave, unit/building logic and Android-derived menus. Platform overrides replace Android activities, graphics, audio and input. The complete upstream repository was not merged wholesale; desktop/Android platform exclusions alone are not evidence of a missing gameplay feature.

## Coverage and acceptance

| Feature group | PS4 state | Evidence / remaining check |
|---|---|---|
| Tiberian Sun GDI/Nod campaign engine | Included | Console 0.4.12 log shows GDI1A.MAP progressing to frame 6800; full campaigns, branch transitions and victory/defeat are not certified |
| Firestorm selector, missions and factions | Included core engine | Requires expansion data; PS4 Firestorm playthrough still needed |
| Skirmish, AI, maps and rules | Included | Historical host skirmish run passed; current console skirmish/settings coverage needed |
| Building placement and unit production | Included engine and DS4 actions | Host fixture completed refinery production/placement; later stage timed out awaiting barracks eligibility. No complete production-chain pass is claimed |
| Save/load, quicksave, autosave | Included engine and save dialogs | Not independently established on PS4. Existing production/save fixture failed before reaching its save/load stages; a successful round trip is still required |
| Game-file download, folder/ZIP import | PS4 equivalent implemented | Console installation succeeded; pinned lengths/hashes, cancellation/resume, extraction policy and data/saves separation retained |
| English/Spanish/German/French language choices | Included setup and language loader | English console download observed. Every language pack, translated tutorial/menu/font path still needs PS4 acceptance |
| Optional movies, faction intros, sidebar videos | VQALib and movie data handling included | Host intro playback observed. Full faction/Firestorm/sidebar movie and timing coverage remains open; movies need the full data option |
| Music, speech, effects, briefing narration | SDL device adapter plus inherited mixer/decoder | Host PCM and native callback evidence; physical sound not confirmed because the user's setup has no speakers |
| Unit orders, selection, deployment, attack move, groups/base, zoom | DS4 equivalents implemented | Controller fixtures and console selection/order logs exist. Every shortcut and mission context still needs acceptance |
| Touch gestures and touch panels | Adapted to DS4 controls | Pinch/drag/two-finger gestures are not copied literally; see DUALSHOCK4.md for zoom, camera, selection, right-click and groups |
| Touchpad swipes / Share button | Not implemented | Touchpad click opens groups; swipe gestures and Share are unassigned |
| Physical mouse/keyboard | Not established | No separate PS4 USB/Bluetooth HID adapter has been implemented or validated. Android mouse/keyboard support cannot be assumed from SDL key definitions |
| Display presets, custom logical resolution, cursor speed/remapping | Platform equivalents included | Software framebuffer output, logical display config and DS4-CONTROLS.cfg; Android GLES/bgfx is not the PS4 renderer |
| LAN host/discovery/join and multiplayer skirmish | Native UDP backend implemented in 0.5.0 | Actual Orbis ABI, real host UDP tests and full hosted-lobby check; physical PS4 peer/discovery acceptance still needed |
| Internet rooms, room codes and relay | Disabled | Android_Has_Relay returns false; Android_Open_Relay returns empty; Android_Room_Request returns an unavailable message |
| Lobby/in-game chat, public profiles and match history | UI/protocol source exists; not functional parity | Public directory/profile operations depend on the disabled request bridge. Real peer sessions and controller text-entry flows need porting/testing |
| Co-Commanders shared faction/camera/selections/production | LAN path now connected to native UDP; relay remains disabled | Two full host engines launched GDI1A.MAP and reached frame 180 over real loopback UDP through the Orbis ABI adapter. Requires matching protocol-13 builds/data and physical multi-client acceptance. Public Android 1.4.3 APK is protocol 12 and content format 8, versus this engine format 10 |
| Android app updater, provider/file picker and share/export activities | No direct PS4 implementation | PKG updates are installed privately through the existing console installer; game imports use the PS4 browser. No APK installer or Android activities can run on PS4 |
| Support/project links and credits | Adapted | Non-Android About displays URLs for a phone/PC; it does not open an Android browser activity |
| Mods, custom missions and save compatibility | Generic data loader retained; not certified | Validate actual packages/mission rules/save formats individually; data presence alone does not prove compatibility |

## Work needed for full parity

1. Native nonblocking UDP, service initialization, error/cleanup handling and interface/broadcast enumeration are implemented. Complete physical peer/discovery acceptance and align the Android/PS4 multiplayer protocol and content baseline.
2. Port the public-directory/profile HTTPS bridge and authenticated WebSocket relay with certificate and hostname validation. The existing PortMaster adapter depends on OpenSSL/POSIX networking; the PS4 setup downloader only implements bounded HTTPS file transfers and is not a relay implementation. Never embed private GitHub credentials in a console updater.
3. Validate peer discovery, lobby settings/chat, content/protocol mismatch handling, join/leave, disconnect/reconnect, multiplayer start and deterministic simulation before enabling Co-Commanders and public matches.
4. Add/validate platform equivalents for remaining native activities/HID/text input; retain controller-only access to all supported menu actions.
5. Complete independent save/load/autosave, production, Firestorm, campaign progression, languages and movie acceptance. Retained source must not be substituted for these results.

The 0.5.0 LAN PKG implements the UDP transport and enables LAN menus, while public relay/profile and platform-activity gaps remain. It remains a private performance-test build. Full feature parity is not yet complete.
