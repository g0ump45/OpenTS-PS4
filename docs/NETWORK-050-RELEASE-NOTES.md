# LAN Test 0.5.0

This build replaces the disabled PS4 UDP socket factory with a native OpenOrbis implementation. It enables LAN in both the artwork and fallback menus. The existing multiplayer lobby, map/rule selection, chat, transport and Co-Commanders engine paths can now use it. Internet/public rooms remain disabled because the authenticated HTTPS/WebSocket relay and public-profile bridge have not been ported.

## Install and test

Install OpenTS-PS4-0.5.0-lan-test.pkg and launch **OpenTS LAN Test 0.5.0**. It is a separate title OTPS40022, SFO version 00.54, content IV0000-OTPS40022_00-OPENTSPS4ENGN050. Existing installed game files `/data/opents-ps4/data`, settings and saves `/data/opents-ps4/user` are reused. No new game download or movies are required. The 0.4.13 fast scaler is retained.

1. Connect devices to the same local network by Wi-Fi or Ethernet. A guest network or client isolation can prevent discovery. Use matching builds/protocol and game data.
2. Open Tiberian Sun, then **LAN**. Choose **Host Lobby** on one device and **Find LAN Hosts** on the other. The **Host IP** screen now queries PS4 NetCtl and keeps an unavailable/error message on screen if necessary.
3. For a normal match choose the map/rules and sides. For a shared campaign select **Multiplayer Modes â†’ Co-Commander**, then an installed mission. Have both players select **Ready**, then the host selects **Start Game**.
4. Check movement/orders, independent cameras, lobby/chat input and reconnect/quit. Complete campaigns and all Co-Commanders scenarios are not certified by a startup test.
5. Send USB `/opents-ps4/logs/opents-ps4.log` if a network operation fails. New markers include PS4_NET_INIT, PS4_NET_OPEN, PS4_NET_OPTION, PS4_NET_BIND, PS4_NET_INTERFACE and PS4_NET_RANDOM. The existing five-second video timings remain available.

## Android compatibility

This engine snapshot uses lobby protocol **13** and Co-Commander content marker **10**. The pinned public Android 1.4.3 APK was inspected without running it: its packet writer emits protocol **12**, and its native library contains Co-Commander content marker **8**. Its SHA256 matches the published asset. Do not expect that APK to join this build. Changing one version byte is not a compatibility fix: the content fingerprints and shared-campaign behavior also differ. Cross-play needs an aligned, tested Android/PS4 source baseline. The public repository tag's source also differs from the released APK's newer multiplayer code. See evidence/network-050-android-compatibility.json.

## Implementation and validation

The native adapter uses IPv4 nonblocking datagrams, ephemeral guest ports, the existing network-order IPXAddressClass address contract, broadcast/interface data from NetCtl, and bounded receive polling. It handles would-block, reset, oversized/truncated packets, bind/option failure, cleanup and reopen. It never tears down shared network services already used by setup. PS4 random-service calls replace desktop random_device in the network UI; entropy failure is reported rather than replaced with predictable room credentials. The network menu catches service exceptions and displays a persistent error dialog.

The host adapter translates the real SDK ABI into real Linux UDP sockets. It is compiled only for host tests. Local tests cover UDP payload/reply, no-data polling, directed broadcast calculation, truncation, nonblocking failure cleanup, entropy failure, Co-Commanders content/ready/chat/start handshake, and the full LAN host menu. Two full engine processes, bound to separate loopback addresses through that Orbis ABI adapter, opened the real LAN menu and launched Co-Commanders GDI1A.MAP. Both reached frame 180 (network game type 3), captured their battlefield and exited with code 0. This is a startup/short-simulation check, not a completed campaign or cross-device console test. Full raw paired-engine results are retained separately. Native checks verify socket/entropy imports, early logging, package layout and absence of host-only pair automation. No physical console networking test is claimed.

The PS4 SDK omits types for some exports; the errno and random declarations are narrowly corrected at the platform boundary. Socket-option constants follow the Orbis/FreeBSD socket ABI. Relevant references: OpenOrbis PS4Toolchain include/orbis/Net.h, NetCtl.h and _types/net.h; https://github.com/red-prig/fpPS4/blob/main/src/ps4_libscenet.pas and https://github.com/shadps4-emu/shadPS4. No external implementation code is copied.

## Remaining Android work

Public directory/relay/profile/history integration, compatibility with released Android APKs, native mouse/keyboard input, and the remaining save/load/production/Firestorm acceptance checks are still open. See ANDROID-PARITY.md. This is a private development test, not a full-parity release.
