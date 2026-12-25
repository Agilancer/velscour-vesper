# OpenArena 0.8.8 on Spearmint, the engine that lets four play on one screen: plain C on SDL 2, OpenGL of the nineties. The game's code is Spearmint's own (mint-arena), as two libraries the engine opens.
src zturtleman/spearmint c48bdf60e66d25b391f2be02a5b91c98b3464ce1
get "$W/game" zturtleman/mint-arena 482d52830e074996bb818ec4cf149a902c57f925
get "$W/patch" clover-moe/spearmint-patch-data 3efbbcae0c9210e19a353d1db909868187c3aa2f
A=$(cc -dumpmachine | cut -d- -f1)
printf '#define PRODUCT_VERSION "1.1"\n#define ARCH_STRING "%s"\n#define BASEGAME "baseoa"\n#define RENDERER_PREFIX "none-"\n#define MODDIR "baseoa"\n#define BASETA "missionpack"\n#define glState tr_glState\n#define glConfig tr_glConfig\n#define glRefConfig tr_glRefConfig\n' "$A" >"$W/vv.h"
python3 -I "$R/shelf/$ID/console.py" "$W/src" "$W/game" "$R/shelf/$ID"
export EXTRA="$(find /usr/lib -name libvorbisfile.a | head -1) $(find /usr/lib -name libvorbis.a | head -1) $(find /usr/lib -name libogg.a | head -1) $(find /usr/lib -name libz.a | head -1)"
M=$(cat "$R/shelf/$ID/engine.txt"); [ "$A" != x86_64 ] || M="$M code/asm/ftola.c code/asm/snapvector.c"
OLDGL=1 compile openarena "-include $W/vv.h -DUSE_ICON -DUSE_INTERNAL_JPEG -Icode/jpeg-8c -DUSE_CODEC_VORBIS -DBOTLIB -DNO_VM_COMPILED -DNDEBUG -fsigned-char -fno-strict-aliasing -ffast-math -fno-tree-vectorize -fvisibility=hidden" "" $M
cd "$W/game"; mkdir -p "$O/share/baseoa"
for m in cgame game; do mkdir -p "$W/m/$m"; D=GAME; [ $m = game ] || D=CGAME; grep "^$m " "$R/shelf/$ID/modules.txt" | cut -d' ' -f2 | xargs -P "$J" -I{} sh -c 'cc -Wno-implicit-function-declaration '"$FLAGS -include $W/vv.h -D$D"' -fPIC -fsigned-char -fvisibility=hidden -fno-strict-aliasing -ffast-math -fno-tree-vectorize -DNDEBUG -c "$1" -o "'"$W/m/$m"'/$(echo "$1" | tr / _).o"' _ {}; cc $FLAGS -shared -s "$W/m/$m/"*.o -lm -o "$O/share/baseoa/mint-${m}_$A.so"; done
# the data: OpenArena 0.8.8 and its players' first pack of arenas, as Ubuntu packs them (sound of its licences, which goes along). Laid over one another, thinned out and sized for a Pi by data.py; the fighters in next to nothing are not fetched
U=http://archive.ubuntu.com/ubuntu/pool/universe/o
fetch openarena-081-maps.deb 31b1ab053c3734c85b1909ca75323c826b1fff78c9b2925f8c7b4820c96d1237 $U/openarena-maps/openarena-081-maps_0.8.5split-14_all.deb
fetch openarena-081-misc.deb ea6c8f0ebd14f313c8b918552a497d3bae6b0281d198696e42cfbee927480095 $U/openarena-misc/openarena-081-misc_0.8.5split-14_all.deb
fetch openarena-081-players.deb ba89c56f7a2a84122c99163921edc9ddc6efbdec201d945be98b6dab2f957ca2 $U/openarena-players/openarena-081-players_0.8.5split-14_all.deb
fetch openarena-081-textures.deb 1676ef21bd0aef2d55453725b3c73f31a67a135f37547ec292c061038e2c7dd8 $U/openarena-textures/openarena-081-textures_0.8.5split-14_all.deb
fetch openarena-085-data.deb 67f8bec10b37283c5f6ab0f2104f61860f34cb11f782c8ef3983cc8473a51354 $U/openarena-085-data/openarena-085-data_0.8.5split-15_all.deb
fetch openarena-088-data.deb 407392aff1d4ca517bf849da50d228ba985544dafaf25f43bc0b28ce06c2d767 $U/openarena-088-data/openarena-088-data_0.8.8-13_all.deb
fetch openarena-data.deb 5c8230483285ff239e028e22f240b9ffecc1f5a44d94ab3696e6f549aae38b7d $U/openarena-data/openarena-data_0.8.5split-15_all.deb
fetch openarena-oacmp1.deb 8223667e96ee478ed9ba971b57ab6c584629efe4fa2cb8344bb244a5a55cbb0b $U/openarena-oacmp1/openarena-oacmp1_3-8_all.deb
mkdir -p "$W/deb"; for f in "$W"/openarena-*.deb; do dpkg-deb -x "$f" "$W/deb"; done
python3 -I "$R/shelf/$ID/data.py" "$W/deb" "$O/share/baseoa/pak0.pk3" "$O/openarena" "$O"/share/baseoa/*.so
P=$W/patch; cp -R "$P"/fallback-data/* "$P/baseoa/"* "$P/fonts" "$O/share/baseoa/"; cp "$P/spearmint-gamelist.txt" "$O/share/"; cp "$R/shelf/$ID"/*.cfg "$O/share/baseoa/"
D=$W/deb/usr/share/doc; licence "$W/src/COPYING.txt"; cp "$W/game/COPYING.txt" "$O/licences/game-code.txt" 2>/dev/null || true; cp "$P/LIBERATION_LICENSE.txt" "$P/M+FONTS_LICENSE.txt" "$O/licences/"; for f in "$D"/openarena-*; do n=${f##*/}; mkdir -p "$O/licences/$n"; cp -L "$f"/* "$O/licences/$n/"; rm -f "$O/licences/$n"/changelog.*; done
