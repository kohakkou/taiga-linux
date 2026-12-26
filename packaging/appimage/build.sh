#!/usr/bin/env bash
# Builds dist/Taiga-<version>-x86_64.AppImage inside a container.
#
#   build.sh                        # version from git, e.g. 2.0.0-alpha.linux.2-5-ge617f27a
#   build.sh 2.0.0-alpha.linux.3    # specific version
#
# Requires podman (or docker, via CONTAINER_ENGINE=docker).
set -euo pipefail

here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
root="$(cd "$here/../.." && pwd)"
engine="${CONTAINER_ENGINE:-podman}"
image=taiga-appimage-builder
# Compiled objects, kept between builds. To start over: podman volume rm taiga-appimage-ccache
cache=taiga-appimage-ccache

if grep -q '^-' <<<"$(git -C "$root" submodule status)"; then
  echo "Submodules are missing. Run: git submodule update --init" >&2
  exit 1
fi

# Identifies the build in the file name, so that friends can tell versions apart.
version="${1:-$(git -C "$root" describe --tags --match 'v*.linux.*' --always --dirty)}"
version="${version#v}"

"$engine" build -t "$image" -f "$here/Containerfile" "$here"

mkdir -p "$root/dist"
"$engine" run --rm \
  -e TAIGA_VERSION="$version" \
  -v "$root:/src:ro" \
  -v "$root/dist:/out" \
  -v "$cache:/ccache" \
  -e CCACHE_DIR=/ccache \
  "$image" bash /src/packaging/appimage/build-in-container.sh

echo "Done: $root/dist/Taiga-$version-x86_64.AppImage"
