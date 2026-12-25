# Cro-Mag Rally: see shelf/pangea
. "$R/shelf/pangea/pangea.sh"; pangea CroMagRally 370fc175466d6ced3612afb7b171c958cb6b76e1 69ee58bd06d4e9ab76b472c15ca5b6e06672be73
version Source/Headers CroMagRally "Cro-Mag Rally" io.jor.cromagrally 3 0 2
# no keyboard to set up, no window, no screen to choose; what it says of keys it says of buttons
S=Source/Screens/Settings.c; swap $S ".next='ctrl'}" ".next='gpad'}"; cut $S '	{kMIPick, STR_GRAPHICS,' '	{kMIPick, STR_LANGUAGE,'; cut $S "	{.id='ctrl'}," "	{.id='soun'},"; cut $S "	{.id='graf'}," "	{.id='lang'},"; cut $S "	{ .id='keyb' }," "	{ .id='gpad' },"
swap Source/System/Input.c 'gUserPrefersGamepad = false;

static' 'gUserPrefersGamepad = true;

static'; D=Source/System/InputDefaults.c; swap $D '{ GAMINUS(LEFTX) }' '{ GAMINUS(LEFTX), GB(DPAD_LEFT) }'; swap $D '{ GAPLUS(LEFTX) }' '{ GAPLUS(LEFTX), GB(DPAD_RIGHT) }'
cut Data/System/strings.csv 'PRESS ESC TO GO BACK,APPUIE SUR ÉCHAP POUR' ' REVENIR EN ARRIÈRE' 'PRESS B TO GO BACK,APPUIE SUR B POUR'
python3 -I - Data/Images/MainMenuBackground.jpg <<'P'
import sys; from PIL import Image, ImageDraw, ImageFilter
im = Image.open(sys.argv[1]).convert('RGB'); q = im.crop((330, 416, 378, 480)); m = Image.new('L', q.size, 0); ImageDraw.Draw(m).rectangle((8, 8, 40, 64), fill=255); im.paste(q, (495, 416), m.filter(ImageFilter.GaussianBlur(3))); im.save(sys.argv[1], quality=95)      # (the key that is painted there: bare rock over it)
P
# the ground and the models stay with the graphics chip (still.h); no asking after every stroke whether it went well
M=Source/3D/MetaObjects.c; still Source/Headers $M
swap $M 'Boolean		useTexture = false;

			/**********************/' 'Boolean		useTexture = false; MOVertexArrayData lies = *data; const void *list[] = {data->points, data->normals, data->uvs, data->colorsByte, data->colorsFloat}; static const int size[] = {12, 12, 8, 4, 16};
	const int still = still_bind(data->numPoints, data->numTriangles * 3, data->triangles->vertexIndices, 5, list, size); if (still) { lies.points = (void *)list[0]; lies.normals = (void *)list[1]; lies.uvs = (void *)list[2]; lies.colorsByte = (void *)list[3]; lies.colorsFloat = (void *)list[4]; lies.triangles = NULL; data = &lies; }

			/**********************/'
swap $M 'GL_UNSIGNED_INT,&data->triangles[0]);' 'still ? GL_UNSIGNED_SHORT : GL_UNSIGNED_INT, data->triangles); if (still) still_done();'
T=Source/Terrain/Terrain.c; swap $T '		gSuperTileMemoryList[i].meshData = meshPtr;' '		gSuperTileMemoryList[i].meshData = meshPtr; still_keep(coordPtr);'
swap $T '	vertexPointList = meshData->points;' '	vertexPointList = meshData->points; still_change(vertexPointList);'
# the tracks to choose from hang on one sheet of 4096 pixels: twice what the Pi 3's chip takes. Two columns of them
python3 -I - Data/Sprites/trackselectsp Data/Sprites/trackselectmp <<'P'
import sys; from PIL import Image
for p in sys.argv[1:]:
    im = Image.open(p + '.png'); im.load(); L = open(p + '.txt').read().split('\n'); new = Image.new(im.mode, (1024, 1920))
    if im.mode == 'P': new.putpalette(im.getpalette())
    for i, l in enumerate(L[1:]):
        c = l.split('\t')
        if len(c) < 5: continue
        x, y, w, h = map(int, c[1:5]); assert (x, w, h) == (0, 512, 384), l; X, Y = i % 2 * 512, i // 2 * 384; new.paste(im.crop((x, y, x + w, y + h)), (X, Y)); c[1:3] = str(X), str(Y); L[i + 1] = '\t'.join(c)
    new.save(p + '.png'); open(p + '.txt', 'w').write('\n'.join(L))
P
game cromag Source "-DHQ_TERRAIN=1 -DENABLE_LOADING_SCREEN=0"; cp -r Data "$O/"; licence LICENSE.md
