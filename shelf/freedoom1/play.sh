# play.sh <freedoom1 or freedoom2>: what it keeps is in ~/<that>; its settings begin as ours
K=$HOME/$1; mkdir -p "$K"; for f in default more; do [ -f "$K/$f.cfg" ] || cp "share/$f.cfg" "$K/"; done
exec ./freedoom -iwad "share/$1.wad" -config "$K/default.cfg" -extraconfig "$K/more.cfg" -savedir "$K"
