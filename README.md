# Crossy Road Clone for the Datafrog SF3500

Hop a chicken, duck, cat, pigeon, squirrel, bulldog, crow, rabbit or goat across endless roads of traffic. Built for the SF3500 handheld (MIPS32r2, 640x360 picture, pad controls); the sources also build a headless x86 test version.

## Disclaimer

Crossy Road Clone is an unofficial fan project. It is not affiliated with, endorsed by, or connected to Hipster Whale, Yodo1, or the "Crossy Road" game or trademark. It is an original, from-scratch game inspired by the open-source "Crossy Clone" by hydroshiba and Group 01 (22CLC06), 2023. It contains none of that project's code or assets, and none of Crossy Road's code, artwork or sounds: the code, artwork, sound effects and music are all original to this port and released under the MIT licence (see LICENSE).

## Building

- `tools/build_assets.py crossy.pak` draws the sprites and synthesises the sound effects (Python with numpy and Pillow).
- `./build_host.sh` builds the x86 test version, `./build_sf3500.sh` the device binary (Codescape GCC 6.3 / glibc 2.20 toolchain linked at `work/toolchain`), `./package.sh` assembles the card folder.
- `music/` holds the scripts and MIDI files for the three tracks; they are rendered with the FluidR3 GM sound font (MIT, Frank Wen).
