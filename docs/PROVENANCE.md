# Source provenance and preservation

Imported `engine/` from local `fixes-20261208/arm64`, without editing it. All **1,423 files** were compared by SHA256 after copying; see `evidence/engine-import-manifest.json`. This local development tree contains later work than the ARM64 repository's default branch and is not represented as an exact checkout of that branch.

GitHub default branches inspected read-only on 8 December 2026:

| Repository | Visibility | Revision observed |
|---|---|---|
| g0ump45/OpenTS-A | Public | `bbd5c60932f9cca40a2cc71f4fcd678cad497bbd` |
| g0ump45/OpenTS-ARM64 | Public | `4c717554b330d1c031a6d5e680a1af2d32ae49e2` |
| g0ump45/OpenTS-RISCV | Private | `bffbe083eab9bdce746ebe18d4b76c30c4e2f1ff` |

Only the newly created **private** `g0ump45/OpenTS-PS4` repository receives this work. No existing repository branches, releases or visibility settings were changed. The original local builds remain in place. `evidence/existing-builds-manifest.json` records all 31 pre-existing files in the workspace's `dist/` directory; their hashes are verified again before delivery. PS4 development tools live separately in `ps4-work/`, and PS4 code lives in `OpenTS-PS4/`.

The existing root license was copied from `multiplayer-20261205/source/LICENSE.md`; source notices and dependency licenses remain in the snapshot. No game archives, console firmware, credentials or SDK downloads are part of the source commit.

OpenOrbis download SHA256: `3c7cd5bb593ca74fa1c13fd59f3938dc0fc07985167f7275063019e63abe4526`.

Ubuntu OpenSSL compatibility package SHA256: `7cf39d70a639017d1dd7c8d36daa2258063608688e449fddf40ffdd46f992a78`.

## Engine menu milestone

The 0.2 milestone intentionally edits the engine inside this repository to add PS4 compatibility and menu presentation. The original imported tree remains available in commit `0b65be11262ee4029e5e1e96409887f62685519a` and the untouched external `fixes-20261208/arm64` source. The initial engine manifest describes that baseline, not the edited 0.2 files. `evidence/pre-menu-builds-manifest.json` records all 35 distribution files present before menu development, including the 0.1 boot-test artifacts; final delivery checks verify those files remain unchanged.

## Audio/gameplay milestone

Version 0.3 continues from commit `a9ae4a1e0a656b0ac31c5f67cf955f5df42d1823`. It adds SDL audio and gameplay diagnostics, adjusts menu test readiness, and fixes renderer-reference cleanup during object destruction. Edits stay inside this private PS4 repository. `evidence/pre-playtest-builds-manifest.json` records the 39 pre-existing distribution files, including the 0.1 and 0.2 artifacts; all are verified unchanged before delivery. Short PCM recordings in the work bundle are local validation output and are not console captures.

## DualShock 4 milestone

Version 0.4 continues from commit `0d2a3037dc0c5a455830a73b53402f6abef7ba9b`. It adds a direct OpenOrbis pad transport, PS4 cursor/camera controls, safe drag cancellation and reconnection, restored PS4 computed rectangle properties, pointer/selection diagnostics, PlayStation labels, a guide and host regression fixtures. Only the private PS4 source tree is edited. `evidence/pre-controls-builds-manifest.json` records all 43 pre-existing distribution files, including 0.1, 0.2 and 0.3. The imported engine baseline remains described by the original manifest; the external PortMaster source is preserved.
