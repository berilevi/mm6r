#!/usr/bin/env bash
# Builds, tests and packs mm6r on macOS or Linux, from the dependencies on.
# The package goes into dist/: mm6r.app in a .zip, or a .tar.gz.
#
# Usage: scripts/build.sh [options]
#   --game DIR          a folder of the installed game: the tests that need its data run too
#   --install-packages  Linux: let Conan install the system's packages it needs (sudo)
#   --no-tests          leave the tests out
#
# Needs a C++20 compiler (macOS: Xcode's command line tools; Linux: GCC 13 or
# newer), git and Python 3.9 or newer with venv. Everything else (Conan, CMake,
# Ninja, the libraries) is fetched into MM6R_TOOLS (default ~/.cache/mm6r-build),
# nothing of it into the system. The first build takes long: it compiles the
# libraries too.
set -euo pipefail

game="" install="" tests=1
while [ $# -gt 0 ]; do
    case "$1" in
    --game) [ -d "${2:-}" ] || { echo "--game: no such folder: ${2:-}" >&2; exit 2; }
        game="$(cd "$2" && pwd)"; shift ;;
    --install-packages) install=1 ;;
    --no-tests) tests="" ;;
    -h | --help) sed -n '2,16s/^# \{0,1\}//p' "$0"; exit 0 ;;
    *) echo "unknown option: $1 (see --help)" >&2; exit 2 ;;
    esac
    shift
done
missing() { echo "$1" >&2; exit 1; }

cd "$(dirname "$0")/.."
command -v python3 >/dev/null || missing "Python 3 is missing"
conf=()
case "$(uname -s)" in
Darwin)
    xcrun --find clang++ >/dev/null 2>&1 || missing "no compiler: run  xcode-select --install"
    # The oldest macOS the program runs on.
    conf+=(-s:a "os.version=${MM6R_MACOS:-13.3}") ;;
Linux)
    command -v "${CXX:-c++}" >/dev/null || missing "no C++ compiler (Debian, Ubuntu: apt install build-essential)"
    command -v pkg-config >/dev/null || missing "pkg-config is missing"
    if [ -n "$install" ]; then
        conf+=(-c tools.system.package_manager:mode=install)
        [ "$(id -u)" = 0 ] || conf+=(-c tools.system.package_manager:sudo=True)
    fi ;;
*) missing "macOS and Linux only; for Windows see README.md" ;;
esac

tools="${MM6R_TOOLS:-$HOME/.cache/mm6r-build}"
export CONAN_HOME="${CONAN_HOME:-$tools/conan}" PATH="$tools/venv/bin:$PATH"
if [ ! -x "$tools/venv/bin/conan" ]; then
    python3 -m venv "$tools/venv" || missing "python3 has no venv (Debian, Ubuntu: apt install python3-venv)"
    "$tools/venv/bin/python" -m pip install --quiet --upgrade pip
    "$tools/venv/bin/python" -m pip install --quiet conan cmake ninja $([ "$(uname -s)" = Darwin ] || echo patchelf)
fi
[ -f "$CONAN_HOME/profiles/default" ] || conan profile detect

# No path of this machine in the program: __FILE__ of the libraries and of mm6r.
map="['-ffile-prefix-map=$CONAN_HOME=conan','-ffile-prefix-map=$PWD=mm6r']"
if [ "$(uname -s)" = Darwin ]; then
    # bgfx's own CMakeLists.txt sets CMAKE_CXX_FLAGS anew there and loses the flags above.
    printf 'add_compile_options("-ffile-prefix-map=%s=conan")\n' "$CONAN_HOME" >"$tools/prefix-map.cmake"
    conf+=(-c:h "bgfx/*:tools.cmake.cmaketoolchain:user_toolchain=['$tools/prefix-map.cmake']")
fi
if ! conan install . -pr:a conan/profiles/release --output-folder=build/ci --build=missing \
    -c:h "*:tools.build:cflags+=$map" -c:h "*:tools.build:cxxflags+=$map" \
    ${conf[@]+"${conf[@]}"}; then
    [ "$(uname -s)" = Darwin ] || [ -n "$install" ] ||
        echo "If system packages are missing, run again with --install-packages" >&2
    exit 1
fi
# Afresh: the paths of the libraries kept from the last time may be gone.
# Warnings are told and do not stop it: a compiler newer than the project knows has new ones.
# No run paths: they are folders of this machine, and nothing is loaded from them.
cmake --fresh --preset ci -DMM6R_WARNINGS_AS_ERRORS=OFF -DCMAKE_SKIP_RPATH=ON
cmake --build --preset ci
if [ -n "$tests" ]; then
    if [ -n "$game" ]; then export MM6R_DATA_PATH="$game"; else unset MM6R_DATA_PATH; fi
    ctest --preset ci
fi
python scripts/package_unix.py --build build/ci --out "${MM6R_DIST:-dist}"
