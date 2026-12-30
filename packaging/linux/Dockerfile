# The build environment of the Linux package (scripts/build_docker.sh). The
# libraries of the system come with scripts/build.sh --install-packages.
FROM ubuntu:24.04
RUN apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
        build-essential git ca-certificates pkg-config python3 python3-venv rsync
