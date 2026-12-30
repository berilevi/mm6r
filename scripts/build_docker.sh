#!/usr/bin/env bash
# Builds the Linux package in a container (packaging/linux): scripts/build.sh on
# Ubuntu 24.04, so that the package runs on every system as new as that.
#
# Usage: scripts/build_docker.sh [arm64|amd64] [game folder]
#   The architecture is the Docker host's when not given; the other one is
#   emulated and slow. The game folder is mounted read-only, for the tests. The
#   package goes into dist/; the libraries and the build stay in Docker volumes.
set -euo pipefail

root="$(cd "$(dirname "$0")/.." && pwd)"
arch="${1:-$(docker version --format '{{.Server.Arch}}')}"
image="mm6r-build:${arch}"
mount=() args=(--install-packages)
if [ -n "${2:-}" ]; then
    mount=(-v "$(cd "$2" && pwd):/game:ro")
    args+=(--game /game)
fi

docker build --platform "linux/${arch}" -t "$image" "$root/packaging/linux"
mkdir -p "$root/dist"
docker run --rm --init --platform "linux/${arch}" -e "OWNER=$(id -u):$(id -g)" \
    -v "$root:/src:ro" -v "$root/dist:/out" -v "mm6r-build-${arch}:/work" \
    ${mount[@]+"${mount[@]}"} "$image" bash -euc '
        # The sources without what other builds made; a file changed gets the
        # time of now (its own may be older than the object made of it before).
        mkdir -p /work/tree
        rsync -rl --perms --checksum --delete --exclude=/build --exclude=/dist --exclude=/.git /src/ /work/tree/
        # The history, for the commit in the version of the program (crash reports).
        [ ! -d /src/.git ] || rsync -rl --times --delete /src/.git/ /work/tree/.git/
        rm -rf /work/dist
        MM6R_TOOLS=/work/tools MM6R_DIST=/work/dist /work/tree/scripts/build.sh "$@"
        cp /work/dist/*.tar.gz /out/
        chown "$OWNER" /out/*.tar.gz
    ' build "${args[@]}"
