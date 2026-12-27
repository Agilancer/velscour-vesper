# Velscour: the game's own scripts and pictures at one commit, made ready by games/velscour/pack.py, and the player they run in (games/page, games/velscour; docs/VELSCOUR.md)
AT=238754993810c435b8930b9db9a702e4f27a218f; mkdir -p "$W/src"; cd "$W/src"; git init -q; git remote add origin https://github.com/Agilancer/velscour
git sparse-checkout set --no-cone /index.html /src/ /css/ /tools/ /assets/{audio,fx,props,sprites,tiles,ui}/; git fetch -q --depth 1 --filter=blob:none origin "$AT"; git -c advice.detachedHead=false checkout -q "$AT"; [ "$(git rev-parse HEAD)" = "$AT" ]
cd "$R"; tools/esbuild.sh "$B/esbuild"; ESBUILD=$B/esbuild python3 games/velscour/pack.py "$W/src" "$O"; rm -rf "$W/src"
make -s CFLAGS="-O2 -pipe $CPU" build/velscour-game; install -s -m755 build/velscour-game "$O/velscour"
licence games/velscour/fonts/*.txt
