# Android feature coverage — 0.5.2 update

The shared gameplay systems and audited Android app functions have engine implementations or PS4 equivalents. **Full physical acceptance is incomplete.** Android activities use PS4 controls, file tools and the system PKG installer; automatic Android APK updating becomes manual private PKG installation. Code presence alone does not establish working console behavior. See PARITY-052-RELEASE-NOTES.md for installation and the exact remaining limits.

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
| Save/load, quicksave, autosave | Included engine and save dialogs | Independent full hosted-engine campaign save/load round trip passed: exact frame/credits/buildings/infantry positions and health restored, simulation resumed. Physical saves and autosave acceptance remain open |
| Game-file download, folder/ZIP import | PS4 equivalent implemented | Console installation succeeded; pinned lengths/hashes, cancellation/resume, extraction policy and data/saves separation retained |
| English/Spanish/German/French language choices | Included setup and language loader | English console download observed. Every language pack, translated tutorial/menu/font path still needs PS4 acceptance |
| Optional movies, faction intros, sidebar videos | VQALib and movie data handling included | Host intro playback observed. Full faction/Firestorm/sidebar movie and timing coverage remains open; movies need the full data option |
| Music, speech, effects, briefing narration | SDL device adapter plus inherited mixer/decoder | Host PCM and native callback evidence; physical sound not confirmed because the user's setup has no speakers |
| Unit orders, selection, deployment, attack move, groups/base, zoom | DS4 equivalents implemented | Controller fixtures and console selection/order logs exist. Every shortcut and mission context still needs acceptance |
| Touch gestures and touch panels | Adapted to DS4 controls | Pinch/drag/two-finger gestures are not copied literally; see DUALSHOCK4.md for zoom, camera, selection, right-click and groups |
| Touchpad gestures / system buttons | Added PS4 gesture equivalents | One-finger camera pan and two-finger pinch zoom; click retains groups. Share and PS remain console system actions. Decoder tests passed; physical gestures pending |
| Physical mouse/keyboard | Optional native SDK adapter added | Runtime-resolved keyboard/mouse APIs, HID ABI checks, key/modifier/repeat/focus tests and mouse decoder tests. Supported physical USB/Bluetooth devices depend on PS4 OS/driver acceptance; SDL definitions are not used as proof |
| Display presets, custom logical resolution, cursor speed/remapping | Platform equivalents included | Software framebuffer output, logical display config and DS4-CONTROLS.cfg; Android GLES/bgfx is not the PS4 renderer |
| LAN host/discovery/join and multiplayer skirmish | Native UDP backend implemented in 0.5.0 | Actual Orbis ABI, real host UDP tests and full hosted-lobby check; physical PS4 peer/discovery acceptance still needed |
| Internet rooms, room codes and relay | PS4 TLS/SceNet implementation included | Authenticated local REST/WebSocket tests; console connectivity and phone crossplay pending |
| Lobby/in-game chat, public profiles and match history | Public request bridge and relay included | Local profile CRUD/selection/history and lobby chat tested; physical controller/peer acceptance pending |
| Co-Commanders shared faction/camera/selections/production | UDP and authenticated TLS relay paths connected | Two final 0.5.1 full host engines reached simulation frame 180 through the TLS relay; 21 state samples matched through frame 160. The 0.5.0 UDP startup evidence is also retained. 0.5.2 defaults to the actual normal Android 1.4.3 package: protocol 13/content 10 with campaign continuation. The older released preview uses selectable protocol 12/content 8 and only the first GDI/Nod missions. The public preview APK manifest says 1.4.2 despite its release tag. Physical multi-client deterministic-play acceptance is pending |
| App updates, file picker and share/export | PS4 replacements included | Main-menu setup reopening, folder/ZIP browser, USB room-code/chat-report exports and save backups. Private updates use USB PKGs and the system installer; automatic Android APK download is not reproduced |
| Support/project links and credits | Adapted | Non-Android About displays URLs for a phone/PC; it does not open an Android browser activity |
| Mods, custom missions and save compatibility | Generic data loader retained; not certified | Validate actual packages/mission rules/save formats individually; data presence alone does not prove compatibility |

## Work needed for full parity

1. Native nonblocking UDP, service initialization, error/cleanup handling and interface/broadcast enumeration are implemented. Complete physical peer/discovery acceptance and align the Android/PS4 multiplayer protocol and content baseline.
2. Complete physical directory/profile/relay acceptance. 0.5.1 implements the shared request/relay adapter using pinned Mbed TLS and SceNet with certificate/hostname verification. Never embed private GitHub credentials in a console updater.
3. Validate peer discovery, lobby settings/chat, content/protocol mismatch handling, join/leave, disconnect/reconnect, multiplayer start and deterministic simulation on PS4/Android before calling Co-Commanders and public matches production-ready.
4. Complete physical acceptance of the new optional HID, gestures, setup reopening, exports and controller text-entry paths. Controller-only menu access is retained.
5. Complete independent save/load/autosave, production, Firestorm, campaign progression, languages and movie acceptance. Retained source must not be substituted for these results.

The 0.5.2 private test PKG includes the audited PS4 replacements and corrects Android package compatibility labels. Automatic Android APK updating uses the documented manual PS4 workflow. Physical hardware and complete gameplay acceptance remain incomplete; do not describe this as every Android feature certified on PS4.


## App activity inventory

The APK manifest activities are LauncherActivity, GameFilesActivity, GameActivity, ConnectionHelpActivity, HostAddressActivity and UpdatesActivity, plus UpdateApkProvider. They map to PS4 startup/data detection, first-run/manage-files setup, the shared engine with native video/audio/input, controller-readable connection help, local/public IPv4 details, and the manual private USB PKG update flow. GameActivity's clipboard and report intents map to explicit USB text exports; chat entry uses the existing controller keyboard. None of these equivalents sends email, exposes private profile keys or changes firmware.

Reference evidence includes the actual APK manifests, normal-1.4.3 protocol disassembly and content-marker hashes in evidence/parity-052-*. The normal package is versionCode 42/protocol13/content10; the preview is versionCode 41/protocol12/content8. The support links/credits remain viewable URLs on PS4. Gestures preserve the same gameplay actions through the DS4 rather than requiring a touchscreen.
