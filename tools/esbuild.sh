#!/bin/sh
# tools/esbuild.sh <file> [x64 or arm64]: esbuild (MIT; github.com/evanw/esbuild), which makes one file of a game's modules: here when the card is made, and on the console when it fetches a
# newer version. One version, by its checksum, from npm's own registry.
set -eu; v=0.28.2 a=${2:-$(case $(uname -m) in aarch64|arm64) echo arm64 ;; *) echo x64 ;; esac)}
case $a in x64) s=4xTZr1FUmSoQW4XIWmit3tzQrUTZM+N3P0XV8xROKYF50XfI7xeO90+1bZvNwxIufQ9hDQVRJH5YhgPVF8A/HQ== ;; arm64) s=pW4AC0P3it8c7do9MVM4p51FzHzdM/TZrerurgRcHJ2WTa1VQ1CIq18xncfpBJw4ojkiZZrKW2yIBWBP92j6Ug== ;; *) echo "no esbuild for $a" >&2; exit 2 ;; esac
[ -x "$1" ] && [ "$("$1" --version 2>/dev/null)" = $v ] && exit 0; t=$(mktemp -d); trap 'rm -rf "$t"' EXIT
curl -fsSL --retry 4 -o "$t/a.tgz" "https://registry.npmjs.org/@esbuild/linux-$a/-/linux-$a-$v.tgz"
[ "$(openssl dgst -sha512 -binary "$t/a.tgz" | base64 -w0)" = "$s" ] || { echo "that is not esbuild $v for $a" >&2; exit 1; }
tar -xzf "$t/a.tgz" -C "$t" --no-same-owner package/bin/esbuild; mkdir -p "$(dirname "$1")"; install -m755 "$t/package/bin/esbuild" "$1"; echo "esbuild $v for $a"
