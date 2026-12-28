#!/bin/sh
# Install BlocksDS 2.1.0 on x86-64 Linux from its official Docker image,
# without needing Docker. Usage: tools/get_blocksds.sh [ROOT]
# Files go to ROOT/opt/wonderful (ROOT defaults to /).
set -eu
ROOT=${1:-/}
REPO=skylyrac/blocksds
# amd64 layers of slim-latest on 2026-12-28 that hold /opt/wonderful.
LAYERS="859231e3095b738d3f2a3bb32ceb651e419a0a715957cade0c694f70acec1f7f
2b7b5ca2ce41469ca8fc53d43f74b7e15bdbcd2e1bc6436c2e2fb57e5e1d4657"

if [ -e "$ROOT/opt/wonderful" ]; then
    echo "$ROOT/opt/wonderful already exists, nothing to do"
    exit 0
fi
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
TOKEN=$(curl -sSf "https://auth.docker.io/token?service=registry.docker.io&scope=repository:$REPO:pull" |
    sed 's/.*"token":"\([^"]*\)".*/\1/')
for sum in $LAYERS; do
    curl -sSfL -H "Authorization: Bearer $TOKEN" -o "$TMP/$sum" \
        "https://registry-1.docker.io/v2/$REPO/blobs/sha256:$sum"
    echo "$sum  $TMP/$sum" | sha256sum -c - >/dev/null
done
mkdir -p "$ROOT"
for sum in $LAYERS; do
    tar xzf "$TMP/$sum" -C "$ROOT" opt/wonderful
done
echo "BlocksDS installed in $ROOT/opt/wonderful"
