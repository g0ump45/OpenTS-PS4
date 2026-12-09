# OpenTS-PS4 0.5.8 — Earlier loading screen and PS4 labels

Private, unpublished PS4 test. Retains the cutscene fix the user confirmed working in 0.5.7. Android and other ports are unchanged.

## Startup

The user reports the remaining wait happens before the loading message. Historical log copying and desync-report recovery no longer run during startup. Current stdout/stderr logs still go immediately to USB when available, with internal fallback. Old internal logs and reports are retained. To export their history, open **About OpenTS-PS4 → PS4 Files and Updates → Recover diagnostic logs**. New desync reports still export when generated.

The loading message is now drawn as soon as the video presenter is ready, before controller/HID setup, drawing-surface allocation and audio initialization. This removes known historical I/O from the first-frame path and brings feedback forward; it is not a measured console launch-speed result. Timed stage logs remain enabled. Without the latest 0.5.7 console log, the exact remaining delay, including any console-loader time before application code, has not been established.

## Names and support

PS4 app titles, About buttons/headings, the port credit and relevant drawing diagnostics use **OpenTS-PS4**. The button now says **Support OpenTS-PS4** and opens the same donation menu. Ko-fi and GitHub Sponsors links are byte-for-byte unchanged. Original upstream credits, real download file identifiers/URLs and the shared multiplayer relay address remain intact. The Files and Updates screen shows version 0.5.8.

## Checks

Native build, source/archive hashes, package extraction and installed branding are checked. Native strings contain the PS4 labels and the existing donation links, without old About/Support labels. Logging tests prevent historical log reads before the first-frame marker and verify explicit recovery still exports them. The hosted app is checked for reaching its menu with old logs/reports present and displaying loading feedback before audio initialization. Android reference hashes remain unchanged. Physical console acceptance is still required.

## Install and data

Install **OpenTS-PS4-0.5.8-startup-test.pkg** over the existing app with GoldHEN Package Installer. Title ID OTPS40024 updates to app version 00.62. The installed name **OpenTS-PS4 (C&C TS & FS)** and case-art icon are retained.

Keep game files at **/data/opents-ps4/data** internally or **USB:/opents-ps4/data**. Downloads/imports install to the internal path. Keep existing movies, saves and Android 1.4.4 unchanged; no firmware changes are required.

If the wait persists, reconnect the USB to the PC so the timed **USB:/opents-ps4/logs/opents-ps4.log** can be read. Without USB, the active log is **/data/opents-ps4/user/menu.log**.
