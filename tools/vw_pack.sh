#!/bin/sh
# tools/vw_pack.sh <the browser game> <out folder>: Vesperwrithe as /usr/share/vesperwrithe has it: the repository's src and assets as they are (without what the library entry says to skip),
# game.js made of them, and two files the console's updater goes by: `listing` (what lies there, as git names it) and `version` (which commit, and its day).
set -eu; cd "$(dirname "$0")/.."; here=$PWD src=$(cd "$1" && pwd); mkdir -p "$2"; out=$(cd "$2" && pwd); read -r repo commit <games/vesperwrithe/SOURCE; esb=${ESBUILD:-$here/build/esbuild}
rm -rf "${out:?}/src" "$out/assets" "$out/game.js" "$out/listing" "$out/version"; skip=$(sed -n 's/^skip=//p' share/library/vesperwrithe.game)
(cd "$src"; set -f; set -- src assets; for s in $skip; do case $s in \**) set -- "$@" "--exclude=$s" ;; */*) set -- "$@" "--exclude=$s" "--exclude=$s/*" ;; esac; done; a=; b=; for w in "$@"; do case $w in --*) a="$a $w" ;; *) b="$b $w" ;; esac; done; tar -cf - $a $b) | tar -xf - -C "$out"
(cd "$out"; echo "vesper-listing 1 $commit main"; find src assets -type f | LC_ALL=C sort >.names; sed "s#^#$out/#" .names | git hash-object --no-filters --stdin-paths >.sums; xargs -d '\n' stat -c %s <.names | paste -d ' ' .sums - .names) >"$out/.listing"; rm -f "$out/.names" "$out/.sums"; mv "$out/.listing" "$out/listing"
printf 'commit=%s\nbranch=main\ndate=%s\n' "$commit" "$(date -u -d "@$(stat -c %Y "$src/index.html")" +%Y-%m-%d)" >"$out/version"
tools/esbuild.sh "$esb"; VV_ESBUILD=$esb VV_SLAB=$here/games/vesperwrithe/slab.js system/bin/vesperwrithe-build "$out"
echo "$repo at $commit: $(wc -l <"$out/listing") files, $(du -sh "$out" | cut -f1)"
