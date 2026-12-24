#!/bin/sh
# tools/aces_fetch.sh <new folder>: the browser game at the commit games/aces/SOURCE names: its art, sounds and rules, for tools/aces_pack.py and
# tests/aces_parity.mjs. The archive says itself which commit it is of; another is refused.
set -eu; cd "$(dirname "$0")/.."; read -r repo commit <games/aces/SOURCE; mkdir -p "$1"; t=$(mktemp)
curl -fsSL --retry 4 -o "$t" "https://codeload.github.com/$repo/tar.gz/$commit"
[ "$(zcat "$t" 2>/dev/null | git get-tar-commit-id)" = "$commit" ] || { echo "that is not $repo at $commit" >&2; rm -f "$t"; exit 1; }
tar -xzf "$t" -C "$1" --strip-components=1 --no-same-owner; rm -f "$t"; echo "$repo at $commit"
