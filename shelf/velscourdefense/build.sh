# Velscour Defense: the game's own scripts, pictures and sounds at one commit, made ready by games/defense/pack.py, and the player they run in (games/page, games/velscour, games/defense; docs/DEFENSE.md)
AT=e5253f9c2f00ff431b84279e44939d41f5dfe960; mkdir -p "$W/src"; cd "$W/src"; git init -q; git remote add origin https://github.com/Agilancer/velscourdefense
git sparse-checkout set --no-cone /index.html /src/ /css/ /data/ /assets/; git fetch -q --depth 1 --filter=blob:none origin "$AT"; git -c advice.detachedHead=false checkout -q "$AT"; [ "$(git rev-parse HEAD)" = "$AT" ]
cd "$R"; tools/esbuild.sh "$B/esbuild"; ESBUILD=$B/esbuild python3 games/defense/pack.py "$W/src" "$O"; rm -rf "$W/src"
make -s CFLAGS="-O2 -pipe $CPU" build/defense-game; install -s -m755 build/defense-game "$O/velscourdefense"
licence games/velscour/fonts/*.txt
