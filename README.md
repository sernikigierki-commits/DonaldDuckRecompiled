<div align="center">
  <img src="docs/branding/recomp-logo.webp" alt="Donald Duck: Quack Attack Recompiled" width="680" />

  # Donald Duck: Quack Attack Recompiled

  **THE DUCK IS BACK.**

  An unofficial native PC static recompilation of *Disney's Donald Duck: Quack Attack*,<br /> also known as *Donald Duck: Goin' Quackers*.

  ![Linux](https://img.shields.io/badge/Linux-x86__64-FCC624?logo=linux&logoColor=black)
  ![Windows](https://img.shields.io/badge/Windows-x64-0078D4)
  ![Renderer](https://img.shields.io/badge/Renderer-OpenGL-5586A4?logo=opengl&logoColor=white)
  ![Languages](https://img.shields.io/badge/Languages-14-FFD500)
  ![Status](https://img.shields.io/badge/Status-Development%20preview-orange)

  [About](#about) · [Features](#features) · [Installation](#installation) · [Technical overview](#technical-overview) · [Credits](#credits)

  <img src="docs/screenshots/donald-gameplay.webp" alt="Donald Duck in an in-game scene running in the recompilation" width="960" />

  <sub>Captured from the recompiled game.</sub>
</div>

> [!IMPORTANT]
> This is a fan-made preservation project, not an official release or a standalone copy of the game. Original game data is required. The current source export is a development preview; a fully reproducible clean-clone build and a redistributable release are still being prepared.

## About

After **Mickey's Wild Adventure Recompiled**, I wanted to bring another game from my childhood back to modern PCs. Donald Duck: Quack Attack is a game I grew up with, and this project is my way of keeping it playable without losing what made it special.

Rather than recreating the game from scratch in a new engine, this project statically recompiles the original PC executable and supplies the platform services that it expects. The aim is to preserve the original gameplay, levels, animations, regional voices and personality while improving compatibility with modern systems.

Development started with the Polish PC edition, then expanded to other regional releases, modern graphics, audio, input, video playback, native saves and a graphical installation workflow for Linux and Windows.

## Features

| Area | Features implemented in local development builds |
| --- | --- |
| Native execution | x86-64 Linux and Windows targets; no Wine required by the native game on its supported host OS |
| Graphics | Hardware-accelerated OpenGL renderer; DirectDraw/Direct3D compatibility; texture, depth and alpha-blending support |
| Display | Expanded in-game resolution selector, windowed/fullscreen modes, saved display preferences and widescreen/HUD adjustments |
| Audio | Original gameplay music and sound effects; original regional voice tracks; compatibility for the game's legacy audio modules |
| Movies | PS2-derived intro and ending video restoration, with localized PC audio; FFmpeg-based playback and subtitle support |
| Input | SDL-based keyboard and controller integration, including D-pad work |
| Saves | Native autosave, slot selection and on-screen notifications; persistent game saves across regional profiles |
| Localization | 14 language entries across the supported regional editions; Polish and Czech cutscene subtitles |
| Installation | Graphical builders for Linux and Windows, original-disc import, integrity checks, additional-language import and launch shortcuts |

These are features of the developer builds, not a guarantee of full compatibility across every GPU, operating system, controller or disc pressing. The source export does not yet contain every build input needed to reproduce them.

## Supported regional editions

| Original PC edition | Language profiles |
| --- | --- |
| UK — Quack Attack | English, French, German, Spanish, Italian |
| USA — Goin' Quackers | English, French, German, Spanish, Italian |
| Nordic | Dutch, Swedish, Norwegian, Danish, Finnish |
| Poland | Polish |
| Brazil | Brazilian Portuguese |
| Czech Republic | Czech |
| Russian / Fargus | Russian; requires a supported UK or USA base and the necessary original regional inputs |

**14 unique languages** are represented; the UK and USA editions share five of them. Only audited disc/data revisions are accepted. UK and USA are distinct inputs even though their language lists overlap.

## Installation

### Before you start

- A legally obtained, supported original PC edition of the game (disc image or the appropriate local inputs accepted by the builder).
- A compatible x86-64 Linux or Windows computer.
- A complete, matching builder for your platform, once a distributable release is available.
- For the current restored-movie workflow, the matching local PS2-derived video inputs and required manifests. A PC disc alone does not supply these video streams.

### Linux

The local developer builder can be launched with `start-builder.sh`, or from its prepared self-extracting `.run` package. When using an unpacked complete builder:

```bash
bash start-builder.sh
```

### Windows

The local developer builder uses `Builder.exe` or the prepared self-extracting Windows builder. The Windows application bundles its own Python/Qt runtime and required native libraries in the complete developer package; users do not need a compiler to use that package.

### Import and play

1. Start the compatible builder for your platform.
2. Select a game installation directory and the correct regional edition of your original disc.
3. Import the original data. The builder checks known revisions and required assets rather than accepting arbitrary disc images.
4. Add other supported language editions if desired and supply the matching local movie inputs when required.
5. Launch the installed game through the builder or generated shortcut.

An installed game is intended to run independently of the builder. Keep existing saves when updating. Do not mix engines, manifests or resources from unrelated checkpoints.

### Improved PlayStation 2 cutscenes

Donald Duck: Quack Attack Recompiled features improved
512p cinematics sourced from the original PlayStation 2
edition, providing better video quality than the original
PC release.

The game builder uses two video-only files:

```text
assets/movies/intro.mkv
assets/movies/ending.mkv
```

Features include:

- Higher-quality 512p opening and ending cinematics.
- Localized audio sourced from the original PC editions.
- Automatic audio selection based on the chosen language.
- Polish and Czech subtitle support.
- External SRT subtitle files.
- Video integrity verification using SHA-256 hashes.

This approach combines the improved visual quality of the
PlayStation 2 cinematics with the original PC localizations,
preserving the authentic experience across supported languages.

The original copyrighted video files are not distributed
with the source code. Users must provide the required
assets from their own copy of the game.

## Technical overview

```text
Original PC executable + original game data
                  |
        PCRecomp / analysis / lifting
                  |
       Generated C + native runtime
                  |
     Win32 HLE / legacy API adapters
                  |
  OpenGL + SDL / audio / FFmpeg / input
                  |
        Native Linux or Windows game
```

The recompilation is based on the [PCRecomp](https://github.com/sp00nznet/pcrecomp) ecosystem, using lifted code, the 32-bit recompilation runtime and Win32 high-level emulation (HLE). Donald-specific work supplies the missing behavior and modern platform integration required by the original game's DirectDraw/Direct3D-era interfaces.

Early investigation included OpenSpace asset analysis with Raymap and Unity. That was a research/inspection path, not the runtime of the final native recompilation.

### Development milestones

| Stage | Work |
| --- | --- |
| Initial investigation | PC disc extraction, OpenSpace asset inspection, executable analysis and static recompilation groundwork |
| Early runtime integration | Win32 HLE, legacy DirectDraw, startup and game-loop investigation |
| STEP 104–105 | FMV playback, localized audio, subtitles and legacy gameplay audio integration |
| STEP 106–118 | Hardware OpenGL, display settings, controllers, UI/font and multilingual improvements |
| STEP 119 | Regional disc import and graphical Linux builder |
| STEP 120 | Native Windows port, native platform adapters, CMake and Windows packaging |
| STEP 121–122 | Native autosave, Windows integration, responsive builders and resolution enumeration fixes |
| STEP 122L4 | Linux engine recovery and resolution-policy fix; full link succeeded with no lost symbols in the reported symbol comparison |

### Validation status

- Linux hardware OpenGL was exercised on AMD Radeon 760M and NVIDIA GeForce RTX 4050.
- A Windows developer build was tested on a physical Windows machine, including the earlier resolution-menu fix and autosave. Later rebuilt packages still need their own regression tests.
- The Linux STEP 122L4 report records a successful compile/link and no missing symbols. It explicitly records runtime as unverified and `applied: false` for that run; it is not evidence that the final patch has been installed everywhere.
- Full completion of the game, broad hardware compatibility and clean-clone reproducibility are not yet certified.

## Building from source

The local development projects use C/C++, Python, GCC/Clang, CMake and Ninja. Windows builds additionally use a MinGW-w64 cross-toolchain and native Windows libraries. Linux needs the corresponding development packages for SDL2, SDL2_ttf, OpenGL/EGL, FFmpeg and libass. Builder preparation also uses Python/PySide6 and archive/media tools.

The existing source-review export omits generated translation units, locally supplied original game assets, binary deltas, runtime bundles and manifests. Therefore, a generic `cmake --build` command on a fresh clone is **not** presently sufficient to build the complete game. The historical build scripts are useful developer references, not verified public installation instructions.

Expected source organization:

```text
linux/                 Linux source and builder candidates
windows/               Windows source, port and builder candidates
docs/                  Screenshots and project documentation
CREDITS.md              Dependencies and acknowledgements
README.md              Project overview
```

## Credits

### Project and original game

- **Kacperek** — Donald Duck: Quack Attack Recompiled; project direction, integration, development and testing. Also the creator of Mickey's Wild Adventure Recompiled.
- **The original Ubisoft development and publishing teams** — the original game and its regional PC/console releases.
- **Disney** — Donald Duck, the characters and original intellectual property.

### Recompilation and reverse engineering — special thanks

| Project / contributor | Contribution to this project |
| --- | --- |
| [sp00nznet / PCRecomp](https://github.com/sp00nznet/pcrecomp) | Core static recompilation toolkit and runtime foundation, including Win32 HLE. Special thanks to sp00nznet and all upstream contributors. |
| [sp00nznet / Nocturne](https://github.com/sp00nznet/nocturne) | Reference and inspiration for native PC static recompilation and difficult legacy-runtime issues. |
| [cpressland / Theme Park World Recomp](https://github.com/cpressland/tpw-recomp) | Reference for PCRecomp-based native PC ports and Win32HLE/renderer integration. |
| [Capstone](https://www.capstone-engine.org/) | Disassembly and executable analysis during early reverse engineering. |
| [byvar / Raymap](https://github.com/byvar/raymap) | Early exploration of the OpenSpace game data, levels, geometry and textures. |
| [wagrenier / PssMux](https://github.com/wagrenier/PssMux) | PS2 PSS video investigation and extraction workflow. |

### Libraries and tools

Special thanks to the developers and contributors of [SDL](https://www.libsdl.org/), [SDL_ttf](https://github.com/libsdl-org/SDL_ttf), [OpenGL](https://www.opengl.org/), [FFmpeg](https://ffmpeg.org/), [libass](https://github.com/libass/libass), [vgmstream](https://github.com/vgmstream/vgmstream), [Python](https://www.python.org/), [Qt for Python / PySide6](https://doc.qt.io/qtforpython-6/), [7-Zip](https://www.7-zip.org/), [UnRAR](https://www.rarlab.com/), [NSIS](https://nsis.sourceforge.io/), [GCC](https://gcc.gnu.org/), [LLVM/Clang](https://clang.llvm.org/), [MinGW-w64](https://www.mingw-w64.org/), [MSYS2](https://www.msys2.org/), [CMake](https://cmake.org/), [Ninja](https://ninja-build.org/) and [Wine](https://www.winehq.org/).

See **[CREDITS.md](CREDITS.md)** for the expanded list, the distinction between runtime dependencies and research tools, and third-party licensing notes.

Thanks also to the preservation, reverse-engineering and recompilation communities.

## Roadmap

### Completed

- [x] Native Linux support
- [x] Native Windows support
- [x] Hardware-accelerated OpenGL rendering
- [x] Modern resolution and fullscreen support
- [x] Native controller support
- [x] Support for 14 languages
- [x] Restored PS2 cutscenes
- [x] Autosave system
- [x] Cross-platform game builder

### Future plans

- [ ] RetroAchievements integration
- [ ] Improved performance and compatibility
- [ ] Port to every device imaginable
- [ ] Achieve worldwide duck domination

## Reporting issues

Please include your operating system, GPU/driver, build or checkpoint, disc edition, steps to reproduce and relevant logs. Do not upload original game files, disc images, saves containing private information or unredacted personal paths. Screenshots of the problem are useful.

## Legal and licensing

This is an independent, unofficial fan project. It is not affiliated with, sponsored by or endorsed by Disney or Ubisoft. All original game characters, graphics, music, cinematics and other intellectual property belong to their respective rights holders.

No original game disc image or original game executable is intentionally distributed in this source export. Users must supply their own legally obtained game data. Screenshots and project branding are illustrative fan-project material incorporating original game imagery; their inclusion does not transfer rights to that imagery.

Upstream code and third-party components retain their respective licenses and copyright notices. The project is undergoing source and asset review; no blanket license is asserted for original game code, assets or third-party components. Attribution is not a substitute for permission or license compliance.

---

<div align="center">
  <strong>For the game we grew up with.</strong><br />
  <em>Someone has to keep the duck alive.</em>
</div>
