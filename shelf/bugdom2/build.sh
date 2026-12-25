# Bugdom 2: see shelf/pangea
. "$R/shelf/pangea/pangea.sh"; pangea Bugdom2 a0e59762400447706c2a15e052837c1f9a7e8dae 69ee58bd06d4e9ab76b472c15ca5b6e06672be73; version Source/Headers Bugdom2 "Bugdom 2" io.jor.bugdom2 4 0 1
# no keyboard or mouse to set up, no window, no screen to choose, no red and green glasses
S=Source/Screens/SettingsScreen.c; swap $S "	{.type = kMIPick, .text = STR_VIDEO_SETTINGS, .next = 'vide' },
	{.type = kMISpacer},
	{.type = kMIPick, .text = STR_CONFIGURE_KEYBOARD, .next = 'keyb' },
	{.type = kMIPick, .text = STR_CONFIGURE_MOUSE, .next = 'mous' }," ''; cut $S "	{.id='vide'}," "	{.id='gpad'},"; cut $S "	{.id='mous', .callback" "	{ .id=0 }		// end of menu tree"
sed -i 's/^\(Boolean.*gUserPrefersGamepad = \)false;/\1true;/' Source/System/Input.c
# the ground and the models stay with the graphics chip (still.h); no asking after every stroke whether it went well
M=Source/3D/MetaObjects.c; still Source/Headers $M; ground $M Source/Terrain/Terrain.c; thin Source/3D/OGL_Support.c
game bugdom2 Source ""; cp -r Data "$O/"; licence LICENSE.md
