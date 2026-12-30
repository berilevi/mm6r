# Building and testing on macOS and Linux

How to build, test and pack mm6r on macOS and Linux, what the build needs, and what differs between the platforms. The short version is in the `README.md`; Windows is built by the commands in `CLAUDE.md`.

## Environments

| | Compiler | Graphics | Built by |
| --- | --- | --- | --- |
| macOS 13.3 or newer | Apple clang (Xcode's command line tools) | Metal | `scripts/build.sh` |
| Linux, x86_64 and ARM (aarch64) | GCC 13 or newer (`std::format`) | Vulkan, else OpenGL | `scripts/build.sh`, or `scripts/build_docker.sh` in Ubuntu 24.04 |
| Windows | MSVC | Direct3D 12 | `CLAUDE.md`, "Commands" |

Needed before: git, Python 3.9 or newer with `venv`, a compiler, on Linux also `pkg-config`. The script fetches the rest (Conan, CMake, Ninja, on Linux `patchelf`).

## The scripts

- **`scripts/build.sh`**: dependencies, configure (preset `ci`: Release with tests), build, tests, package. `--install-packages` lets Conan install the system's development packages with `sudo` (Linux), `--game DIR` runs the tests with original data too, `--no-tests` leaves the tests out. Warnings of the compiler are printed and do not stop it, because a compiler newer than the project was tried with may have new ones; every other build (`CLAUDE.md`, CI) stops at them (`MM6R_WARNINGS_AS_ERRORS`, on by default).
- **`scripts/build_docker.sh [arm64|amd64] [game folder]`**: the same script in a container of `packaging/linux/Dockerfile`. The sources and the game are mounted read-only. The architecture that is not the host's is emulated and slow.
- **`scripts/package_unix.py`**: packs a finished build; called by both.

| Variable | Default | Meaning |
| --- | --- | --- |
| `MM6R_TOOLS` | `~/.cache/mm6r-build` | the build tools and Conan's packages; delete it to start over |
| `CONAN_HOME` | `$MM6R_TOOLS/conan` | another Conan home |
| `MM6R_MACOS` | `13.3` | the oldest macOS the program runs on |
| `MM6R_DIST` | `dist` | where the package goes |

The build is in `build/ci`. For daily work after the first run, `cmake --build --preset ci` and `ctest --preset ci` are enough, with `$MM6R_TOOLS/venv/bin` in `PATH`.

## Tests

- Without a game folder the tests that need original data or saves are skipped; a green run then says nothing about the game's real files (`10-testing.md`).
- Some data tests expect the copy the project was made with. With the GOG copy they fail: it has 2860 script events, not 2859, and no GrayFace patch.
- File names of the game differ in case between copies (`Games.lod`, `games.lod`). Linux tells them apart: open them through `core::Vfs`.
- A run without a person: `mm6r --press=Enter --shot=frame.png /path/to/mm6`, in a build with `MM6R_DEVELOPER_OPTIONS` (the presets `dev` and `release`). In a container without a display, under `xvfb-run` with Mesa's software Vulkan (`mesa-vulkan-drivers`).
- Software Vulkan is not a real driver: a change of the renderer needs a run on a real graphics card.
- A package is checked where it was not built: started in a plain `ubuntu:24.04` without the development packages. In the build's own container a missing library does not show.

## Packages

| | Contents | Checked by the script |
| --- | --- | --- |
| `mm6r-<version>-macos-<arch>.zip` | `mm6r.app`, signed ad hoc, not notarized, and `README.txt` (the mouse, the keys) | the signature, after unpacking with `unzip` |
| `mm6r-<version>-linux-<arch>.tar.gz` | `bin/mm6r`, `share/mm6r`, a menu entry and an icon | only the C and C++ libraries linked, no run path |

Both are checked for original data. Where an installed program reads and writes is in ADR-0017. A Linux package runs on systems with the glibc of the build system or a newer one: 2.39 for a package built in the container. AppImage, `.dmg`, notarization and packages in the release workflow are open (M14).

## What differs between the platforms

- **macOS**: Apple's library has `std::from_chars` for real numbers only from macOS 26 on; use `data::cellReal`. `std::format` needs macOS 13.3: that sets the oldest system.
- **Linux linkers**: Debian's and Ubuntu's link only the libraries that are called, Fedora's links all that are named; `src/CMakeLists.txt` asks for the first (`--as-needed`). Fedora needs `libstdc++-static` for one of the build tools.
- **Linux**: SDL loads X11, Wayland, xkbcommon and libdecor of the system at run time. `conanfile.py` makes Wayland and xkbcommon shared for that; with static ones the program is linked to libdecor. Without a desktop portal or zenity there is no folder dialog: give the game's folder as the argument.
- **ARM Linux**: a plain `char` is unsigned; compare the results of C libraries with 0 as `signed char`.
