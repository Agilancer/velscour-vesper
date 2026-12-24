#!/bin/sh
# tools/no_llvm.sh <root of the card>: a libLLVM with nothing in it, for <lib>/gl.
# Mesa is one library for every graphics chip, and bound to LLVM for the sake of those that have their shaders made by it. A Pi's does not, but
# whatever draws has to load and bind all of LLVM first: 20 MB read from the card, 7 MB of memory and a tenth of a second in each program, the pause
# menu too. This one has the same name and the same words in it, and each of them only says that it was called after all and ends the program;
# vesperd then goes back to the real one, which stays where it is. The browser always has the real one.
export LC_ALL=C; set -eu; R=${1%/}; G=$(ls "$R"/usr/lib/*-linux-gnu/libgallium*.so | head -1); so=$(readelf -d "$G" | sed -n 's/.*NEEDED.*\[\(libLLVM[^]]*\)\].*/\1/p'); [ -n "$so" ] || { echo "Mesa needs no LLVM here"; exit 0; }
real=$(ls "${G%/*}/$so" "$R"/usr/lib/llvm-*/lib/"$so" 2>/dev/null | head -1); t=$(mktemp -d); trap 'rm -rf "$t"' EXIT
nm -D --undefined-only "$G" | sed -n 's/^ *[UwvW] \([^@]*\)@\{1,2\}LLVM_.*/\1/p' | sort -u >"$t/want"; readelf -W --dyn-syms "$real" | awk 'NF >= 8 && $7 != "UND" {sub(/@.*/, "", $8); if ($8 != "") print $8, $4, $3}' | sort -u | awk '$1 != was {print; was = $1}' >"$t/have"
v=$(readelf -W --dyn-syms "$real" | sed -n 's/.*@@*\(LLVM_[0-9.]*\).*/\1/p' | head -1)
{ echo '#include <stdio.h>'; echo '#include <stdlib.h>'; echo '__attribute__((noreturn, visibility("hidden"))) void vv_no_llvm(void) { puts("no_llvm: Mesa wants LLVM after all"); fflush(stdout); abort(); }'; echo 'int LLVMIsMultithreaded(void) { return 1; }      // (all that is asked when Mesa is loaded)'; echo '__asm__('
  join "$t/want" "$t/have" | awk '$1 == "LLVMIsMultithreaded" {next} $2 == "OBJECT" {printf "\".data\\n.balign 16\\n.globl %s\\n.type %s, %%object\\n.size %s, %d\\n%s: .zero %d\\n.text\\n\"\n", $1, $1, $1, $3, $1, $3; next} {printf "\".globl %s\\n.type %s, %%function\\n.set %s, vv_no_llvm\\n\"\n", $1, $1, $1}'; echo ');'; } >"$t/s.c"
n=$(join "$t/want" "$t/have" | wc -l); [ "$n" -gt 50 ] && [ "$n" = "$(wc -l <"$t/want")" ] || { echo "not every word was found: $n of $(wc -l <"$t/want")" >&2; exit 1; }
printf '%s { global: *; };\n' "$v" >"$t/v"; mkdir -p "$R/usr/lib/vesper/gl"; ${CC:-cc} -shared -fPIC -O2 -s -Wl,-soname,"$so" -Wl,--version-script="$t/v" "$t/s.c" -o "$R/usr/lib/vesper/gl/$so"; echo "$so: $n words, $(stat -c %s "$R/usr/lib/vesper/gl/$so") bytes in place of $(stat -L -c %s "$real")"
