#!/bin/sh
# tools/game_fetch.sh <aces, jwj or vesperwrithe> <new folder>: a browser game at the commit games/<it>/SOURCE names: its art, sounds and rules, for tools/aces_pack.py, tools/jwj_pack.py and tools/vw_pack.sh
# and the tests that hold ours beside it. The archive says itself which commit it is of; another is refused.
set -eu; cd "$(dirname "$0")/.."; read -r repo commit <"games/$1/SOURCE"; mkdir -p "$2"; t=$(mktemp)
curl -fsSL --retry 4 -o "$t" "https://codeload.github.com/$repo/tar.gz/$commit"
[ "$(zcat "$t" 2>/dev/null | git get-tar-commit-id)" = "$commit" ] || { echo "that is not $repo at $commit" >&2; rm -f "$t"; exit 1; }
tar -xzf "$t" -C "$2" --strip-components=1 --no-same-owner; rm -f "$t"; echo "$repo at $commit"
