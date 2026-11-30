# Credits and third-party acknowledgements

Donald Duck: Quack Attack Recompiled — maintained by **Kacperek**.

This document credits the tools, projects and libraries used or consulted during development. It distinguishes direct dependencies from references and experiments. It is not a complete software bill of materials, a license grant, or a claim that upstream authors endorse this project.

## Static recompilation and research

| Upstream | Role |
| --- | --- |
| [PCRecomp — sp00nznet and contributors](https://github.com/sp00nznet/pcrecomp) | Principal recompilation foundation; executable analysis/lifting and the `recomp32` / `win32hle` runtime family. Upstream currently identifies its main license as MIT; retain the exact notices from the revision actually used, including separately licensed components. |
| [Nocturne — sp00nznet and contributors](https://github.com/sp00nznet/nocturne) | Related native recompilation project consulted for runtime approaches, including stack and exception-handling issues. Not asserted to be linked into Donald. |
| [Theme Park World Recomp — cpressland and contributors](https://github.com/cpressland/tpw-recomp) | Related PCRecomp/Win32HLE project studied for native port and graphics integration approaches. Not asserted to be linked into Donald. |
| [Capstone Engine](https://github.com/capstone-engine/capstone) | Early x86 disassembly; development history records version 5.0.7. |
| [Raymap — byvar and contributors](https://github.com/byvar/raymap) | OpenSpace map/data investigation and extraction experiments, including geometry and textures. |
| [Unity](https://unity.com/) | Host environment for the early Raymap inspection and asset export experiments; not used as the final game engine. |

## Runtime and multimedia

| Upstream | Role |
| --- | --- |
| [SDL](https://github.com/libsdl-org/SDL) | Native windowing, input/controller integration, graphics context and audio integration. SDL2 interfaces are used; actual packaged dependency versions must be checked against the build manifests. |
| [SDL_ttf](https://github.com/libsdl-org/SDL_ttf) | Font/text support; listed among native build dependencies. |
| [OpenGL / Khronos Group](https://www.khronos.org/opengl/) | Hardware rendering API; Linux EGL/GL and Windows WGL integration. |
| [Mesa](https://mesa3d.org/) | OpenGL implementation used in AMD Linux testing. |
| [FFmpeg and contributors](https://ffmpeg.org/) | Video/audio decoding, conversion, stream preparation and playback. Native build components include avformat, avcodec, avutil, swscale and swresample. |
| [libass](https://github.com/libass/libass) | Subtitle rendering in the FMV pipeline. |
| [vgmstream](https://github.com/vgmstream/vgmstream) | Game audio conversion and preparation in the builder. |
| [PipeWire](https://pipewire.org/) | Linux audio environment used during playback testing. |
| [Microsoft Windows / WASAPI](https://learn.microsoft.com/en-us/windows/win32/coreaudio/wasapi) | Native Windows platform audio integration. |

## Original media investigation and restoration

- [PssMux — wagrenier and contributors](https://github.com/wagrenier/PssMux): PS2 PSS stream discovery/extraction research. Upstream identifies its license as GPL-3.0; this is a tool credit, not a claim that its code is linked into the game.
- FFmpeg and vgmstream: preparation of video-only MKVs and localized audio, as described above.
- VGMToolbox was considered during the early PSS audio investigation; its role in the final pipeline has not been established.
- Original video, audio, font, characters and imagery remain the property of their respective rights holders. The original game audio DLLs `WAVPWBVR.DLL` and `APMP5BVR.DLL` are user-supplied original material, not open-source libraries authored by this project.

## Builder and build infrastructure

| Upstream | Role |
| --- | --- |
| [Python](https://www.python.org/) / Python Software Foundation | Import pipeline, diagnostics, scripts and builder runtime. |
| [Qt for Python / PySide6 and Shiboken](https://doc.qt.io/qtforpython-6/) | Cross-platform graphical builder and Windows bundled GUI runtime. |
| [7-Zip — Igor Pavlov and contributors](https://www.7-zip.org/) | Archive and disc-image extraction. |
| [UnRAR / RARLAB](https://www.rarlab.com/) | Extraction for regional archives, including the Fargus workflow. |
| [NSIS](https://nsis.sourceforge.io/) | Self-extracting Windows builder packaging. |
| [GCC](https://gcc.gnu.org/), [Clang/LLVM](https://clang.llvm.org/) | Native compilation and diagnostics. |
| [CMake](https://cmake.org/), [Ninja](https://ninja-build.org/) | Native build configuration and execution, particularly the Windows port. |
| [MinGW-w64](https://www.mingw-w64.org/) | Windows x64 cross-compilation and native Windows platform headers/libraries. |
| [MSYS2](https://www.msys2.org/) | UCRT64 dependency packages used for Windows multimedia and runtime staging. |
| [Wine](https://www.winehq.org/) | Windows compatibility and regression testing on Linux; not required for native Windows gameplay. |
| [Git](https://git-scm.com/) | Version control and development workflow. |

## Documentation and trailer

The trailer uses original game imagery and music; rights remain with their respective owners.

## Original game and community

Thanks to Ubisoft's original development and publishing teams, Disney, the localization teams behind the regional releases, the contributors to the upstream projects above, and everyone working to preserve classic PC games.

## License review before release

The Windows developer bundle contains additional transitive packages, including multimedia codecs, text/font libraries and compression libraries. The archived staging manifest and `licenses/` directory are the starting point for the complete package inventory. They include, among others, FreeType, HarfBuzz, FriBidi, fontconfig, libpng, zlib, x264, x265, libvorbis, libogg, libvpx, Opus and other MSYS2 packages. Do not treat this illustrative list as exhaustive.

Before publishing source or binaries:

1. Identify the exact upstream revisions and preserve their original LICENSE, NOTICE and copyright headers, including PCRecomp's separately licensed components.
2. Review the actual FFmpeg build configuration and bundled codecs. FFmpeg licensing depends on configuration and enabled components.
3. Review Qt/PySide6, UnRAR, NSIS, SDL and every bundled third-party package under the applicable license terms, including any source or relinking obligations.
4. Audit retained sources and patches for provenance and embedded original game material.
5. Do not distribute original game executables, audio DLLs, movies, music, fonts or other disc-derived materials without appropriate authorization.

This acknowledgements file does not replace the required legal notices or accompanying source obligations for any redistributed component. The project's own license remains to be settled after the source audit.
