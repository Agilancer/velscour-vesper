# Nanosaur 2: see shelf/pangea
. "$R/shelf/pangea/pangea.sh"; pangea Nanosaur2 56cac5bc849a8eb90b3fa84e3826b2cadc1d4855 69ee58bd06d4e9ab76b472c15ca5b6e06672be73; version Source/Headers Nanosaur2 "Nanosaur 2" io.jor.nanosaur2 2 1 1
# no keyboard or mouse to set up, no window, no screen to choose, no red and green glasses; what it says of keys it says of buttons
S=Source/Screens/Settings.c; swap $S "	{kMIPick, STR_GRAPHICS,			.next='graf'}," ''; swap $S "	{kMIPick, STR_CONFIGURE_KEYBOARD, .next='keyb' }," ''; swap $S "	{kMIPick, STR_CONFIGURE_MOUSE, .next='mous' }," ''; cut $S "	{.id='graf'," "	{.id='soun'},"; cut $S "	{ .id='keyb' }," "	{ .id = 'gpad',"
sed -i 's/^\(Boolean.*gUserPrefersGamepad = \)false;/\1true;/' Source/System/Input.c; sed -i 's/^Press ESC to go back,/Press B to go back,/' Data/System/strings.csv
swap Source/Screens/MainMenu.c '	else if (IsKeyDown(SDL_SCANCODE_T))' '	else if (0)'
# the ground and the models stay with the graphics chip (still.h); no asking after every stroke whether it went well
M=Source/3D/MetaObjects.c; still Source/Headers $M; ground $M Source/Terrain/Terrain.c; thin Source/3D/OGL_Support.c
swap Source/System/File.c '	SDL_memset(canvas, 0, cw * ch * 4);				// *4 => 32-bit RBGA' '	for (int i = 0; i < cw * ch; i++) ((uint32_t *)canvas)[i] = SDL_SwapLE32(0xff000000u);      // (black, not a hole: so thin.h sees a solid picture at the edge of the world as well)'
game nanosaur2 Source "" MP3; cp -r Data "$O/"; licence LICENSE.md
