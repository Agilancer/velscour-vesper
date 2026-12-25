# Billy Frontier: see shelf/pangea
. "$R/shelf/pangea/pangea.sh"; pangea BillyFrontier 3c0b52af693552b69e924766f3447e6229f15c9b 69ee58bd06d4e9ab76b472c15ca5b6e06672be73; version Source/Headers BillyFrontier "Billy Frontier" io.jor.billyfrontier 1 1 2
# a pad for its mouse: pointer.h
I=Source/System/Input.c; cp "$R/shelf/billy/pointer.h" Source/Headers/; sed -i 's/^\(Boolean.*gUserPrefersGamepad = \)false;/\1true;/' $I; swap $I '#pragma mark -

/************************* INIT INPUT' '#include "pointer.h"

/************************* INIT INPUT'
swap $I '	SDL_GetMouseState(&windowX, &windowY);

	*x = windowX * gMouseDPIScaleX;
	*y = windowY * gMouseDPIScaleY;' '	(void)windowX; (void)windowY; *x = vv_x; *y = vv_y;'; swap $I 'uint32_t mouseButtons = SDL_GetMouseState(NULL, NULL);' 'uint32_t mouseButtons = vv_buttons;'; swap $I '	// Refresh the state of each mouse button' '	vv_pointer();'
pad() { swap $I "	[$1] =
	{" "	[$1] =
	{
		$2"; }
pad kNeed_Left '.userPad = {{kInputTypeAxisMinus, SDL_GAMEPAD_AXIS_LEFTX}}, .hardPad = {{kInputTypeButton, SDL_GAMEPAD_BUTTON_DPAD_LEFT}},'; pad kNeed_Right '.userPad = {{kInputTypeAxisPlus, SDL_GAMEPAD_AXIS_LEFTX}}, .hardPad = {{kInputTypeButton, SDL_GAMEPAD_BUTTON_DPAD_RIGHT}},'; pad kNeed_Jump '.hardPad = {{kInputTypeButton, SDL_GAMEPAD_BUTTON_SOUTH}},'
pad kNeed_UIUp '.userPad = {{kInputTypeAxisMinus, SDL_GAMEPAD_AXIS_LEFTY}},'; pad kNeed_UIDown '.userPad = {{kInputTypeAxisPlus, SDL_GAMEPAD_AXIS_LEFTY}},'; pad kNeed_UILeft '.userPad = {{kInputTypeAxisMinus, SDL_GAMEPAD_AXIS_LEFTX}},'; pad kNeed_UIRight '.userPad = {{kInputTypeAxisPlus, SDL_GAMEPAD_AXIS_LEFTX}},'
pad kNeed_UIBack '.userPad = {{kInputTypeButton, SDL_GAMEPAD_BUTTON_EAST}},'; swap $I '		.userKey = {SDL_SCANCODE_RETURN, SDL_SCANCODE_KP_ENTER},
		.hardPad = {{kInputTypeButton, SDL_GAMEPAD_BUTTON_BACK}},' '		.userKey = {SDL_SCANCODE_RETURN, SDL_SCANCODE_KP_ENTER},
		.hardPad = {{kInputTypeButton, SDL_GAMEPAD_BUTTON_SOUTH}},'
T=Source/System/Areas/Shootout.c; swap $T '	if (GetNeedState(kNeed_UILeft))
	{
		scroll = KEY_ROT_SPEED;
	}
	else if (GetNeedState(kNeed_UIRight))
	{
		scroll = -KEY_ROT_SPEED;
	}' '	extern float vv_turn; scroll = -KEY_ROT_SPEED * vv_turn;'
T=Source/System/Areas/Stampede.c; swap $T ' || (gMouseDeltaX < -10)' ''; swap $T ' || (gMouseDeltaX > 10)' ''; swap Source/Screens/Paused.c '	else if (gMouseDeltaY != 0)' '	else if (0)'
# its menus: the cross goes from line to line; no window, no screen to choose, no wheel, but how fast the crosshairs go
S=Source/Screens/MainMenu.c; swap $S '	kSettingsMenu_Fullscreen,
	kSettingsMenu_Display,
	kSettingsMenu_Antialiasing,
	kSettingsMenu_MouseWheelScrollSpeed,
	kSettingsMenu_InvertMouseWheel,
	kSettingsMenu_Spacer1,' '	kSettingsMenu_MouseWheelScrollSpeed,
	kSettingsMenu_Spacer1,'; swap $S '	kSettingsMenu_COUNT,
};' '	kSettingsMenu_COUNT, kSettingsMenu_Fullscreen, kSettingsMenu_Display, kSettingsMenu_Antialiasing, kSettingsMenu_InvertMouseWheel
};'; swap $S '"MOUSE WHEEL SPEED"' '"CROSSHAIRS SPEED"'; sed -i 's/^\(	gGamePrefs.mouseWheelScrollSpeed= \)0;/\11;/' Source/System/Main.c
swap $S 'static void MoveCursor(ObjNode *theNode)
{' 'void vv_step(const OGLPoint2D *at, int n);
static void MoveCursor(ObjNode *theNode)
{
	OGLPoint2D at[MAX_MENU_ITEMS]; int n = 0; for (int i = 0; i < MAX_MENU_ITEMS; i++) if (gMenuItems[i] && gMenuItems[i]->MoveCall && gMenuItemMaxX[i] > gMenuItemMinX[i] + 5) at[n++] = (OGLPoint2D){gMenuItemMinX[i] + SDL_min((gMenuItemMaxX[i] - gMenuItemMinX[i]) / 2, 60), gMenuItems[i]->Coord.y}; vv_step(at, n);'; swap $S '	if (gMenuMode != menuLevel)
	{' '	if (gMenuMode != menuLevel)
	{
		extern int vv_first; vv_first = 1;'
swap Source/Screens/BigBoard.c '	gCurrentMenuItem = -1;
	
	gPlayNow = false;' '	extern int vv_first; vv_first = 1; gCurrentMenuItem = -1; gPlayNow = false;'; swap Source/Screens/BigBoard.c 'static void MoveCursor(ObjNode *theNode)
{' 'void vv_step(const OGLPoint2D *at, int n);
static void MoveCursor(ObjNode *theNode)
{
	OGLPoint2D at[NUM_BIGBOARD_ITEMS]; int n = 0; for (int i = 0; i < NUM_BIGBOARD_ITEMS; i++) if (gBigBoardItems[i] && gBigBoardItems[i]->Kind >= 0) at[n++] = (OGLPoint2D){gBigBoardItems[i]->Coord.x, gBigBoardItems[i]->Coord.y}; vv_step(at, n);'
# a name for the list of the best, by pad
H=Source/Screens/HighScores.c; swap $H 'void NewScore(Boolean justShowScores)' '#include "spell.h"
void NewScore(Boolean justShowScores)'; swap $H '			if (GetNewKeyState(SDL_SCANCODE_RETURN) ||' "			char *name = gHighScores[gNewScoreSlot].name; int at = gCursorIndex; if (name[0] == ' ' || !name[0]) name[0] = 'A';
			spell(name, &at, MAX_NAME_LENGTH, GetNeedState(kNeed_UIUp), GetNeedState(kNeed_UIDown), GetNewNeedState(kNeed_UIConfirm) || GetNewNeedState(kNeed_UIRight), GetNewNeedState(kNeed_UIBack) || GetNewNeedState(kNeed_UILeft)); gCursorIndex = at; for (int i = 0; i < MAX_NAME_LENGTH; i++) if (!name[i]) name[i] = ' ';
			if (GetNewNeedState(kNeed_UIPause) || GetNewKeyState(SDL_SCANCODE_RETURN) ||"
# the ground and the models stay with the graphics chip (still.h); no asking after every stroke whether it went well
M=Source/3D/MetaObjects.c; still Source/Headers $M; ground $M Source/Terrain/Terrain.c; thin Source/3D/OGL_Support.c
swap Source/Screens/Infobar.c 'gCrosshairsCoord.y, 50, SPRITE' 'gCrosshairsCoord.y, 62, SPRITE'
game billy Source "" MP3; cp -r Data "$O/"; licence LICENSE.md
# crosshairs to be seen from a sofa, and the key which says "on you go" is Y
python3 - "$O/Data/Sprites" <<'P'
import sys; from PIL import Image, ImageFilter, ImageDraw, ImageFont, ImageChops
f = sys.argv[1] + '/cursor/cursor000.png'; im = Image.open(f).convert('RGBA'); a = im.getchannel('A'); wide = a.filter(ImageFilter.MaxFilter(3)); dark = wide.filter(ImageFilter.MaxFilter(3)).filter(ImageFilter.GaussianBlur(1.2)); ring = ImageChops.lighter(wide.filter(ImageFilter.GaussianBlur(.6)), a)
out = Image.new('RGBA', im.size); out.paste((10, 14, 8, 255), mask=dark.point(lambda v: v * 3 // 4)); lit = Image.new('RGBA', im.size, (190, 255, 120, 255)); lit.putalpha(ring); out.alpha_composite(lit); ImageDraw.Draw(out).ellipse((59, 59, 68, 68), fill=(255, 70, 40, 255)); out.save(f)
f = sys.argv[1] + '/infobar/infobar011.png'; im = Image.open(f).convert('RGBA'); bare = im.crop((76, 0, 100, 128))
for x in range(14, 76, 24): im.paste(bare.crop((0, 0, min(24, 76 - x), 128)), (x, 0))
ImageDraw.Draw(im).text((64, 66), 'Y', font=ImageFont.load_default(58), fill=(20, 22, 26, 255), anchor='mm', stroke_width=2, stroke_fill=(20, 22, 26, 255)); im.save(f)
P
