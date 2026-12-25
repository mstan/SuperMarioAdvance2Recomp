# Super Mario Advance 2 Recomp

> **Experimental preview.** This recompilation is a byproduct of developing
> [gbarecomp](https://github.com/mstan/gbarecomp): the games are the proving
> ground, while the reusable framework is the larger goal. This is not a
> finished commercial port, so expect rough edges and please report problems.
> For more context, read
> [Recomp + AI: 5 Months Later »](https://1379.tech/recomp-ai-5-months-later/).

Static recompilation of **Super Mario Advance 2: Super Mario World** for
Windows. It runs the original Game Boy Advance game as a native desktop
application and includes an optional Adaptive Widescreen mod.

The game ROM and Nintendo GBA BIOS are **not included**. You must provide your
own legally obtained dumps.

## Status

The game boots and runs through its opening and attract sequence. The current
`v0.0.3` build is an experimental release, and the widescreen work is still
being refined scene by scene. Back up important saves and report any
repeatable gameplay or visual problems.

## Quick start

1. Download the Windows zip from [Releases](../../releases) and extract it.
2. Run `SuperMarioWorldRecomp.exe`.
3. In the launcher, select your **Super Mario Advance 2: Super Mario World
   (USA/Australia)** ROM and retail GBA BIOS.
4. Configure display, audio, controls, and mods, then select **Play**.

The launcher remembers valid files after the first setup. Enable **Skip
launcher on boot** if you want later launches to go directly into the game.

## Adaptive Widescreen

**Adaptive Widescreen** is enabled for new installations. It renders
additional game content at the sides instead of stretching the original
240×160 image.

Existing saved choices are preserved. Menus and HUD elements remain in the original
safe area, while supported gameplay scenes can expand up to 9:5. Some scenes
intentionally retain the original view where the game does not prepare enough
off-screen level or actor data.

For smoother pixel edges, enable **Pixel Smoothing** in the launcher's **Mods**
page and select HQ2x, HQ3x, HQ4x, xBR or ScaleFX before Play. Only one filter
applies at a time, and existing selections are kept. This
optional display filter is disabled by default and leaves game behavior unchanged.
It uses additional CPU time and memory. xBR is by Hyllian and ScaleFX by
Sp00kyFox; their MIT notices are in `licenses`. The replaceable HQx library and
its LGPL source are included under `third-party/hqx`.

The Mods page also includes **SNES-style Colors** by Asaki and **Restored Bongos
and Horn** by Weario. Both restorations and their original notices are included.
Enable either control before Play; no patch download or file selection is needed.
Both remain off by default. See
[restoration details and credits](docs/RESTORATION.md).

**Gameplay Diagnostics → Record Gameplay** is also available in Mods. It is
on by default and saves a bounded rolling recording in `diagnostics/replays`
beside the game for troubleshooting. Turn it off there to stop recording;
the choice is remembered independently of widescreen, filters and restoration.
An existing recording preference is preserved when updating.

## Features

- Native Windows x64 application
- ROM and BIOS setup through the shared
  [recomp-ui](https://github.com/mstan/recomp-ui) launcher
- Optional Adaptive Widescreen mod
- Keyboard and modern game-controller support
- Windowed and fullscreen play with configurable presentation
- In-game settings menu
- Cartridge saves and save states

## Controls

| GBA control | Keyboard |
|---|---|
| D-Pad | Arrow keys |
| A / B | X / Z |
| Start | Enter |
| Select | Right Shift |
| L / R | C / V |

Use **Shift+F1-F9** to save a state and **F1-F9** to load one. Controls can be
changed from the launcher.

## Building from source

Initialize the pinned engine, front end and their nested dependencies:

```sh
git clone --recurse-submodules https://github.com/mstan/SuperMarioAdvance2Recomp.git
cd SuperMarioAdvance2Recomp
```

Use Python 3.11+, CMake, Ninja, a C++20 compiler and SDL2/OpenGL development
libraries. Windows builds use the MSYS2 MinGW64 toolchain. The engine's shared
entry point validates the original inputs and pins, then generates guest code
inside the build tree and builds the title:

```sh
python gbarecomp/tools/consumer_build.py --project-root . --rom <original.gba> --bios <gba_bios.bin> --build-dir build --profile quick --jobs 2
```

Supply the supported original ROM listed in `baserom.md` or the title config.
The original file remains unchanged. The engine selects its native execution
and rendering paths by default; LLE is a separate named engine build.

To create a distributable from the default branch, use the shared release
build and packager:

```sh
python gbarecomp/tools/consumer_build.py --project-root . --rom <original.gba> --bios <gba_bios.bin> --build-dir build-release --profile release --package --jobs 2
```

Packaging checks the release profile and stages the shared runtime, front end,
licenses and title-owned data described by `release.json`. Original inputs,
ROM-derived source, saves, caches and local paths stay out of the package.

The three unchanged USA restoration IPS files and their original notices are
tracked under `restoration/` and staged by the shared engine build and packager.
The game validates each bundled file's exact size and SHA-1 before applying
the selected changes in memory. No archive or patch input is needed to build.
See [restoration details](docs/RESTORATION.md).

## License

For this project's code covered by the [PolyForm Noncommercial License](LICENSE),
[PERMISSIONS.md](PERMISSIONS.md) grants standing permission for voluntary
donations, sponsorships, and advertising revenue, including support for broader
development initiatives. Payment must not buy access to the software, games
built with it, or their updates, features, or game content, including early access.

Matthew Stanley has authority from the relevant copyright holders to grant
these permissions for the project's PolyForm-covered code. Third-party
components and code explicitly licensed under other terms retain those terms.

PolyForm Noncommercial 1.0.0 — see [`LICENSE`](LICENSE). Third-party
components retain their own licenses.

## Legal

This is an unofficial, non-commercial preservation and research project. It
is not affiliated with or endorsed by Nintendo. Mario and related names,
characters, artwork, and game data are trademarks or copyrights of their
respective owners.

No copyrighted game ROM or Nintendo BIOS data is distributed by this project.

---

Part of the **R.A.I.D. — Retro AI Development** static-recompilation
community.
