#!/bin/bash
# tools/homebrew.sh <folder to work in> <folder for the result>: the free games that come with the consoles of old (games/homebrew/LIST), each from its own source at the commit named there.
# The result is /usr/share/vesper/roms: <console>/<what it is called>.<its ending>, beside each an .about (who made it, on what terms, where its source is), and licences/<what it is called>.txt with the whole text.
# A game is the same file whatever machine builds it. Needs cc65, bison, flex, Python with Pillow, and rustup. A result that is there already is left alone.
set -euo pipefail; cd "$(dirname "$0")/.."; G=$PWD/games/homebrew; W=$(mkdir -p "$1"; cd "$1"; pwd) O=$(mkdir -p "$2"; cd "$2"; pwd); RUST=nightly-2026-12-13
AT=$(cat "$G"/* tools/homebrew.sh | sha256sum | cut -c1-40); [ "$(cat "$O/.at" 2>/dev/null)" = "$AT" ] && { echo "homebrew: there already"; exit 0; }
get() { rm -rf "${W:?}/$1"; mkdir -p "$W/$1"; curl -fsSL --retry 4 -o "$W/$1.tgz" "https://codeload.github.com/$2/tar.gz/$3"; [ "$({ zcat "$W/$1.tgz" 2>/dev/null || true; } | git get-tar-commit-id)" = "$3" ] || { echo "that is not $2 at $3" >&2; return 1; }; tar -xzf "$W/$1.tgz" -C "$W/$1" --strip-components=1 --no-same-owner; rm -f "$W/$1.tgz"; }
line() { grep -v '^#' "$G/LIST" | sed 's/ *| */|/g;s/ *$//' | grep "^[a-z]*|$1|"; }       # a game's line, by its name
src() { get "$1" "$(line "$2" | cut -d'|' -f4)" "$(line "$2" | cut -d'|' -f5)"; }
done_() {                                                                     # <folder> <name> <the built file> <ending>
  local l c by from at lic text also link; l=$(line "$2"); IFS='|' read -r c _ by from at lic text also link <<<"$l"; mkdir -p "$O/$c" "$O/licences"; cp "$3" "$O/$c/$2.$4"; chmod 644 "$O/$c/$2.$4"; printf 'by=%s\nlicence=%s\nfrom=github.com/%s\nat=%s\nalso=%s\n' "$by" "$lic" "$from" "$at" "$also" >"$O/$c/$2.about"
  { echo "$2, by $by. $lic.${also:+ $also.}${link:+ $link}"; echo "Its source: https://github.com/$from at $at; how it was built: tools/homebrew.sh in https://github.com/Agilancer/velscour-vesper."; echo; cat "$W/$1/$text"; } >"$O/licences/$2.txt"; echo "$c: $2, $(($(stat -c %s "$3") / 1024)) KB"
}
# The Game Boy's assembler (RGBDS, MIT), as each of the two wants it.
ucity() { get rgbds-new gbdev/rgbds 92bfe5d930c07dd4672b148f811305aa294d6e6f; make -s -C "$W/rgbds-new" -j2 rgbasm rgblink rgbfix; src ucity 'µCity'; make -s -C "$W/ucity" -j2 RGBDS="$W/rgbds-new/" ucity.gbc; done_ ucity 'µCity' "$W/ucity/ucity.gbc" gbc; }
carazu() { get rgbds-old gbdev/rgbds 0759c98d913e3d4d21207a8886a319c85add2041; make -s -C "$W/rgbds-old" -j2 YACC='bison -y' CFLAGS='-O2 -w -fcommon' WARNFLAGS= rgbasm rgblink rgbfix; src carazu Carazu; PATH=$W/rgbds-old:$PATH make -s -C "$W/carazu"; done_ carazu Carazu "$W/carazu/rom/carazu.gb" gb; }
annalog() { src annalog Annalog; make -s -C "$W/annalog" -j2 GIT_REV=f4600b7 out/annalog.nes; done_ annalog Annalog "$W/annalog/out/annalog.nes" nes; }
thwaite() { src thwaite Thwaite; make -s -C "$W/thwaite" thwaite.nes; done_ thwaite Thwaite "$W/thwaite/thwaite.nes" nes; }
castle() {                                                                    # (its Makefiles ask for programs nobody has any more: castle.py does what they did, and these stand in for them)
  src castle 'Castle Platformer'; get castle/snesdev-common undisbeliever/1gam-common aeefd05495cbe78910c1f402cdb0a132d4c169ac; mkdir -p "$W/castle/bin" "$W/castle/none"; for t in pcx2snes ucon64 convert composite; do printf '#!/bin/sh\nexit 0\n' >"$W/castle/none/$t"; chmod +x "$W/castle/none/$t"; done
  python3 "$G/castle.py" "$W/castle"; local b=$W/castle/bin/Castle_Platformer.sfc; PATH=$W/castle/none:$PATH make -s -C "$W/castle" -o resources dirs "$b" BINARY="$b"; python3 "$G/castle.py" "$W/castle" "$b"; done_ castle 'Castle Platformer' "$b" sfc; }
dragon() { src dragon "Dragon's Castle"; done_ dragon "Dragon's Castle" "$W/dragon/witch.bin" gen; }      # (its author keeps the finished game beside the source; the assembler it is written for is not free)
advance() {                                                                   # Rust, at one fixed day; its libraries at the versions the .lock files name
  rustup toolchain list | grep -q "^$RUST" || rustup toolchain install "$RUST" --profile minimal -c rust-src --no-self-update; src agb 'The Hat Chooses the Wizard'; cp "$G/gbafix.lock" "$W/agb/Cargo.lock"; (cd "$W/agb/agb-gbafix"; cargo "+$RUST" build -q --locked --release --target-dir "$W/agb/t0")
  local d n t k; while IFS='|' read -r d n t k; do cp "$G/$k.lock" "$W/agb/examples/$d/Cargo.lock"; (cd "$W/agb/examples/$d"; cargo "+$RUST" build -q --locked --release --target-dir "$W/agb/t1"); "$W/agb/t0/release/agb-gbafix" --title "$t" --gamecode "${t:0:4}" --makercode GC "$W/agb/t1/thumbv4t-none-eabi/release/$d" -o "$W/$d.gba"; done_ agb "$n" "$W/$d.gba" gba; done <<'L'
the-hat-chooses-the-wizard|The Hat Chooses the Wizard|HATWIZARD|hat
the-dungeon-puzzlers-lament|The Dungeon Puzzler's Lament|DUNGLAMENT|dungeon
L
}
rm -rf "${O:?}"/*; P=(); N=(ucity carazu annalog thwaite castle dragon advance); for g in "${N[@]}"; do (set -e; "$g") >"$W/$g.log" 2>&1 & P+=($!); done; bad=0
for i in "${!P[@]}"; do if wait "${P[$i]}"; then tail -n 2 "$W/${N[$i]}.log" | grep '^[a-z]*: '; else bad=1; echo "homebrew: ${N[$i]} failed"; tail -n 25 "$W/${N[$i]}.log"; fi; done; [ $bad = 0 ]
n=$(find "$O" -name '*.about' | wc -l); [ "$n" = "$(grep -c '^[a-z]' "$G/LIST")" ]; echo "$AT" >"$O/.at"; echo "homebrew: $n games, $(du -sk "$O" | cut -f1) KB"
