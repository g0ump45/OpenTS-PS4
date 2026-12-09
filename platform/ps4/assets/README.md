# PS4 home-screen branding

Installed title: **OpenTS-PS4 (C&C TS & FS)**.

`tiberian-sun-front-cover.jpg` is the original Tiberian Sun retail front cover, retrieved from [MobyGames](https://www.mobygames.com/game/589/command-conquer-tiberian-sun/cover/group-191295/cover-517095/). Copyright remains with its respective owners (Westwood Studios / Electronic Arts); this artwork is not covered by the project's GPL license. Retained for the user's private package; this repository and its draft releases remain private.

`icon0.png` is a 512×512 RGB PNG made from that full cover with aspect ratio preserved and dark side margins. It preserves the title, soldier and original bottom branding; no artwork or lettering was redrawn. Source and icon hashes are recorded in `branding.json`.

The current package script reads the installed title and icon from `branding.json`. This takes effect on the next package build/install. Existing distributed PKGs and console installations are not altered by a source change. The diagnostic grid generator is retained for historical diagnostic packages.
