# OpenTS-PS4 — 0.3 audio and gameplay play test

The full engine builds natively for PS4 with a new SDL2 output adapter for its real audio mixer. Local Linux tests using the PS4 frontend started a campaign and a skirmish through the actual menus, advanced simulation, rendered battlefields, produced nonzero gameplay PCM and exited normally.

**No physical PS4 execution or audio output has been tested.** Firmware/homebrew compatibility and native controller/display/audio behavior remain unverified.

![Local campaign validation — Linux capture](evidence/play-campaign.png)

| Check | Result |
|---|---|
| Native engine, ELF/OELF/eboot and homebrew PKG | Built and extraction-verified |
| Local campaign: GDI1A.MAP | Frame 360, exit 0, gameplay audio captured |
| Local skirmish: G_CANYON.MAP | Frame 396, exit 0, gameplay audio captured |
| Audio format | Stereo, 48 kHz float mixer output; PCM capture validated |
| Device lifecycle and invalid-sample tests | Passed |
| Physical PS4 installation, sound and gameplay | Untested |

[Install/test guide](docs/PLAYTEST.md) · [detailed results](docs/PLAYTEST-RESULTS.md) · [skirmish capture](evidence/play-skirmish.png) · [source provenance](docs/PROVENANCE.md)

Build with `bash scripts/build-playtest.sh`. The package is `build/playtest-package/IV0000-OTPS40003_00-OPENTSPS4PLAY001.pkg`, development title ID `OTPS40003`, app version `00.30`. The inherited engine base version remains separate from the PS4 port milestone number.

Supply your complete, legally obtained game-data folder at `/data/opents-ps4/data` or `opents-ps4/data` on a console-readable USB drive. Logs/settings use `/data/opents-ps4/user/`; collect `menu.log` after console testing. The guide includes a conservative display configuration matching the local checks.

The audio callback connects the existing mixer/feeder/decoders to SDL, sanitizes invalid samples and reports callback activity. The campaign quit assertion found during testing was fixed by detaching renderer references safely during object destruction; normal rendering assertions remain enabled.

Networking remains disabled. Long playthroughs, mission completion/progression, save/load, native DS4 behavior, headset routing and firmware compatibility are not validated by these short tests. Native builds contain no autoplay or forced test-frame limit.

The original 0.1 boot test and 0.2 menu test remain available in their private draft releases and source commits. All 39 pre-existing distribution files and the original external PortMaster source are preserved. No original game archives, console firmware or credentials are included. The work bundle includes short local validation recordings.

Code is covered by [LICENSE.md](LICENSE.md) and the retained [third-party notices](docs/THIRD-PARTY.md). This repository and development releases remain private.
