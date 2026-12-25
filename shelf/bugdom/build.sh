# Bugdom: see shelf/pangea
. "$R/shelf/pangea/pangea.sh"; pangea Bugdom 7d7ad9979a86a7a149a85611bb01b06a339f4805 69ee58bd06d4e9ab76b472c15ca5b6e06672be73; version src/Headers Bugdom Bugdom io.jor.bugdom 1 3 5
# no mouse to set up, no window, no screen to choose
S=src/Screens/SettingsScreen.c; cut $S '	{
		.kind = kCloverRange,' '	{
		.kind = kCycler,
		.ptr = &gGamePrefs.dragonflyControl'; cut $S '	{
		.kind = kCycler,
		.ptr = &gGamePrefs.fullscreen' '	{
		.kind = kCycler,
		.ptr = &gGamePrefs.lowDetail'; cut $S '	{
		.kind = kCycler,
		.ptr = &gGamePrefs.antialiasingLevel' '	// End sentinel'
# no arrow either: the cross or the stick goes from one thing to the next, and the one that is chosen glows (a plate) or breathes (a picture)
swap src/Headers/structs.h '	int32_t			PickID;' '	int32_t			PickID; bool PickPlate; float PickScale;'; swap src/QD3D/Pick.c '	quadNode->PickID = pickID;' '	quadNode->PickID = pickID; quadNode->PickPlate = true; quadMesh->diffuseColor = (TQ3ColorRGBA) {1, .95f, .5f, 1};'
sed -i '/\* PICK OBJECT \*/,$d' src/QD3D/Pick.c; cat >> src/QD3D/Pick.c <<'X'

int32_t gPick = -1; bool gPickRows; static bool gPicking, gStickBack;
static ObjNode *Chosen(void) { for (ObjNode *n = gFirstNodePtr; n; n = n->NextNode) if (n->IsPickable && n->PickID == gPick) return n; return NULL; }
void PickStart(int32_t first) { gPick = first; gPicking = true; gStickBack = false; }
void PickEnd(void) { gPicking = false; }
bool PickObject(int32_t *id) { if (!gPicking || !Chosen()) return false; *id = gPick; return true; }
int PickSide(void) { return GetNewKeyState(kKey_Right) - GetNewKeyState(kKey_Left); }
bool PickMove(void)                                             // true: he has pressed something
{
	static float t; t += gFramesPerSecondFrac; int x = PickSide(), y = GetNewKeyState(kKey_Backward) - GetNewKeyState(kKey_Forward); TQ3Vector2D s = GetThumbStickVector(false); bool far = fabsf(s.x) > .6f || fabsf(s.y) > .6f;
	if (far && gStickBack) { if (fabsf(s.x) > fabsf(s.y)) x = s.x > 0 ? 1 : -1; else y = s.y > 0 ? 1 : -1; }
	if (far || (fabsf(s.x) < .3f && fabsf(s.y) < .3f)) gStickBack = !far;
	bool pressed = x || y; if (gPickRows) x = 0;
	ObjNode *was = Chosen(), *best = NULL; float bs = 1e9f; TQ3Point3D a = {0, 0, 0}, b; if (was) Q3Point3D_Transform(&was->Coord, &gCameraWorldToFrustumMatrix, &a);
	if (x || y || !was) for (ObjNode *n = gFirstNodePtr; n; n = n->NextNode) if (n->IsPickable && n != was) {
		Q3Point3D_Transform(&n->Coord, &gCameraWorldToFrustumMatrix, &b); float dx = (b.x - a.x) * 1.78f, dy = a.y - b.y, along = x ? dx * x : dy * y, off = x ? fabsf(dy) : fabsf(dx), v = was ? along + off * (gPickRows ? .1f : 1.6f) : dy;
		if ((!was || along > .03f) && v < bs) { bs = v; best = n; } }
	if (best) { gPick = best->PickID; if (was) PlayEffect(EFFECT_SELECT); }
	for (ObjNode *n = gFirstNodePtr; n; n = n->NextNode) if (n->IsPickable) { bool on = n->PickID == gPick; if (n->PickPlate) { if (on) { n->StatusBits &= ~STATUS_BIT_HIDDEN; MakeObjectTransparent(n, .22f + .1f * sinf(t * 5)); } else n->StatusBits |= STATUS_BIT_HIDDEN; } else { if (!n->PickScale) n->PickScale = n->Scale.x; float k = n->PickScale * (on ? 1.16f + .06f * sinf(t * 5) : .92f); n->Scale = (TQ3Vector3D) {k, k, k}; UpdateObjectTransforms(n); } }
	return pressed;
}
X
swap src/Headers/pick.h 'bool PickObject(int mouseX, int mouseY, int32_t *pickID);' 'bool PickObject(int32_t *pickID); bool PickMove(void); int PickSide(void); void PickStart(int32_t first); void PickEnd(void); extern int32_t gPick; extern bool gPickRows;'
python3 - src <<'X'
import re, sys; from pathlib import Path; S = Path(sys.argv[1])
def do(f, *l):
    p = S / f; s = p.read_text(errors='surrogateescape')
    for a, b, n in l: assert s.count(a) == n, (f, a, s.count(a)); s = s.replace(a, b)
    p.write_text(s, errors='surrogateescape')
p = S / 'System/Input.c'; s = p.read_text(errors='surrogateescape'); a = s.index('void InitAnalogCursor(void)'); b = s.index('void WarpMouseToCenter(void)')
p.write_text(s[:a] + 'void InitAnalogCursor(void) { PickStart(-1); }\nvoid ShutdownAnalogCursor(void) { PickEnd(); }\nbool MoveAnalogCursor(int *x, int *y) { (void)x; (void)y; return PickMove(); }\nbool IsAnalogCursorClicked(void) { return GetNewKeyState(kKey_UI_PadConfirm); }\n\n' + s[b:], errors='surrogateescape')
do('Screens/MainMenu.c', ('PickObject(mouseX, mouseY, &gMenuSelection)', 'PickObject(&gMenuSelection)', 1), ('	InitAnalogCursor();\n', '	PickStart(gMenuSelection == kMenuChoice_TimedOut || gMenuSelection < 0 ? kMenuChoice_Play : gMenuSelection);\n', 1), ('	LoadASkeleton(SKELETON_TYPE_SPIDER);\n', '	LoadASkeleton(SKELETON_TYPE_SPIDER); LoadSoundBank(SOUNDBANK_MAIN);\n', 1), ('static int32_t		gMenuSelection;', 'static int32_t		gMenuSelection = kMenuChoice_TimedOut;', 1))
do('Screens/BonusScreen.c', ('PickObject(mouseX, mouseY, &id)', 'PickObject(&id)', 1), ('	InitAnalogCursor();\n', '	PickStart(0);\n', 1))
do('Screens/UIRoutines.c', ('PickObject(mouseX, mouseY, &pickID)', 'PickObject(&pickID)', 1))
do('Screens/AboutScreen.c', ('	for (int i = 0; i < 3; i++)', '	for (int i = 0; i < 2; i++)', 1))
do('Screens/FileSelect.c', ('		// Delete\n		if (canDelete)', '		// Delete\n		if (canDelete && saveDataValid)', 1), ('	DeleteSavedGame(fileNumber);\n', '	DeleteSavedGame(fileNumber); for (ObjNode *n = gFirstNodePtr, *m; n; n = m) { m = n->NextNode; if (n->IsPickable && n->PickID == (int32_t)(kPickBits_Delete | fileNumber)) DeleteObject(n); } gPick = kPickBits_Floppy | fileNumber;\n', 1))
do('Screens/SettingsScreen.c', ('		if (GetNewKeyState(kKey_UI_Cancel))', '		if (GetNewKeyState(kKey_UI_Cancel) || GetNewKeyState(kKey_UI_PadCancel) || GetNewKeyState(kKey_UI_PadBack))', 1), ('		if (pickID >= 0 && IsAnalogCursorClicked())', '		int side = pickID >= 0 && (pickID & PICKID_SETTING_CYCLER) && pickID != PICKID_SPIDER ? PickSide() : 0;\n		if (side || (pickID >= 0 && IsAnalogCursorClicked()))', 1),
   ('SettingEntry_Cycle(&gCurrentMenu[settingID], 1);', 'SettingEntry_Cycle(&gCurrentMenu[settingID], side ? side : 1);', 1), ('					MakeMSAAWarning();\n', '', 1), ('	bool done = false;\n', '	bool done = false; gPickRows = true;\n', 1), ('	SavePrefs(&gGamePrefs);', '	gPickRows = false; SavePrefs(&gGamePrefs);', 1))
X
shorts; game bugdom src "" QD3D; cp -r Data "$O/"; licence LICENSE.md
