# OpenTS-PS4 Public Multiplayer Test 0.5.1

Private experimental build for the user's PS4 Pro, firmware 11.00 / GoldHEN 2.4b18.9. No firmware changes. Physical PS4-to-Android acceptance is still required.

## Install and connect

1. Install `OpenTS-PS4-0.5.1-public-test.pkg` and open **OpenTS Online Test 0.5.1**. This is a separate title, **OTPS40023**, app version **00.55**. Existing builds remain available.
2. Existing game files at `/data/opents-ps4/data` are reused. For manual USB data, use `USB:/opents-ps4/data` (the console mounts this under `/mnt/usb0/opents-ps4/data`). Settings, saves and profiles use `/data/opents-ps4/user`. See [GAME-DATA.md](GAME-DATA.md); another download is unnecessary if the game already starts.
3. Choose Tiberian Sun → **Internet**. Leave **Compatibility: Android 1.4.3** selected on PS4. Use the released Android **1.4.3 Co-Commanders Preview** on the phone. Both peers need matching game files, language and expansion selection.
4. **My Profile → Create Profile** creates a public display name and match profile. Use the controller cursor and Cross on the onscreen letters, then Save. Profile creation is optional for joining a game. Names and match history are public; authentication keys stay in the console's internal `multiplayer-profiles.json`. Do not share that file.
5. On either device choose **Host Lobby → Public**. On the other choose **Browse Public Rooms**, Refresh, and select the host's room. The room directory and authenticated WebSocket relay avoid port forwarding. Wait for both players to appear before readying up.
6. Start with **Classic VS** on the same installed multiplayer map. For shared campaign play choose **Multiplayer Modes → Co-Commander**, then GDI Mission 1 or Nod Mission 1. Both players must have matching content and be ready before the host starts.
7. For PS4 0.5.0 peers, switch the compatibility button to **PS4 0.5.0 / protocol 13** on this build. That mode retains the newer campaign continuation. Android 1.4.3 mode uses protocol 12, content marker 8, only the opening two co-op missions, and the older movie completion behavior. It does not continue automatically into the next mission.

For LAN, use **Local Wi-Fi** on the same network and choose the same compatibility mode. The setting returns to Android 1.4.3 when the PS4 application restarts. Optional movie files are not needed to play; use the same movie-data choice on both devices for the first crossplay test. Audio is not required as a diagnostic.

## Changes

- Enabled Internet menus and replaced the PS4 public-room/profile stubs with the shared Android-compatible directory, profile and relay adapter.
- Built Mbed TLS 3.6.8 from a pinned official archive with custom SceNet TCP/DNS callbacks and PS4 secure randomness. TLS 1.2, trust-chain, server hostname and certificate date checks are required. Connections, reads and writes have deadlines; relay queues and packet sizes remain bounded. No TLS verification bypass is present.
- Reused the bundled Mozilla roots already carried by setup. The relay endpoint is `https://opents-a-game-relay.g0ump45digital.workers.dev`. A custom HTTPS origin can be placed on the first line of `/data/opents-ps4/user/multiplayer.cfg`.
- Added Android 1.4.3 compatibility using the recovered protocol-12 lobby baseline, matching event/packet ABI checks, content marker and campaign/movie restrictions. A version-byte change alone is not treated as proof of compatibility.
- Profile credentials use a temporary file, mode 0600, sync and atomic rename. Room listings are filtered by the selected protocol. Wrong owner credentials are rejected by the service. Relay shutdown joins its worker and closes owned connections without terminating setup's shared networking services.

## Validation and limits

See the retained `evidence/network-051-*` and `engine-051-*` results.

- Native OpenOrbis ELF/eboot/PKG build and extracted-file/layout checks passed. The early logger, absence of IFUNCs and unwanted renderer calls, TCP/DNS/TLS imports, and exclusion of fixture CA/peer automation were checked.
- Local verified HTTPS/WebSocket tests passed: profile creation/edit/read/list/select/history, room listing/filtering/ownership, lobby chat/readiness/start, gameplay-channel routing, and rejection of untrusted certificates and wrong hostnames.
- A read-only GET of the real public directory passed; no public test profiles, room listings or chat messages were created.
- The PS4 protocol-12 lobby connected to the independently compiled recovered protocol-12 implementation, exchanged content/roster/chat and completed launch.
- Two full hosted PS4-platform engines loaded GDI1A.MAP through the authenticated local TLS relay, both reached simulation frame 180 and exited 0. All 21 logged state samples matched through frame 160. This is a short same-platform simulation check, not proof of Android-to-PS4 deterministic play.
- A premature stale-binary run and an unreliable multi-threaded TLS fixture run were discarded. The final executable was SHA256-matched before acceptance, and the corrected fixture gives each TLS connection one I/O owner. Discarded logs are labelled separately; normal EOFs at test shutdown are expected.

 Local tests use the PS4 TLS and socket code through a Linux implementation of the Orbis API, not a physical console. The recovered old lobby is independently compiled for compatibility checks; it is not an Android device. Native build and PKG checks do not establish console TLS behavior or cross-platform deterministic gameplay.

Full Android feature parity, all multiplayer scenarios, long matches, disconnect recovery, all campaign progression and physical audio remain unverified. The older Android movie-sync behavior is retained only in its compatibility mode. Keep the existing working PKGs for comparison.

If connection or gameplay fails, close the application and send `USB:/opents-ps4/logs/opents-ps4.log` (or the root fallback `OpenTS-PS4.log`). Logs include the selected protocol and relay error, without profile keys or authorization headers. Also report which device hosted, the map, whether the lobby appeared, and whether the failure occurred before or after Start. No speakers are needed.
