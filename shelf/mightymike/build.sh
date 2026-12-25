# Mighty Mike: see shelf/pangea
. "$R/shelf/pangea/pangea.sh"; pangea MightyMike fd98a629f7c795b20a6f79b8cf843d8a96a4ebbe 69ee58bd06d4e9ab76b472c15ca5b6e06672be73; version src/Headers MightyMike "Mighty Mike" io.jor.mightymike 3 0 3
# no keyboard to set up, no window, no screen to choose
S=src/Heart/SettingsScreen.c; swap $S '	{ .type = kMenuItem_Submenu, .submenu = {.caption = "configure keyboard",	.menu = gKeyboardMenu} },
' ''; swap $S '= "configure gamepad",' '= "buttons",'; swap $S '	{ .type = kMenuItem_Separator },
	{
		.type = kMenuItem_Cycler, .cycler =
		{
			.caption = "display mode",' '	{
		.type = kMenuItem_Cycler, .cycler =
		{
			.caption = "display mode",'; cut $S '	{
		.type = kMenuItem_Cycler, .cycler =
		{
			.caption = "display mode",' '	{ .type = kMenuItem_Separator },

#if EXPOSE_DITHERING'; cut $S '	{
		.type = kMenuItem_Cycler, .cycler =
		{
			.caption = "titlebar debug",' '	{ .type = kMenuItem_Action,'
swap $S '	if (gMenu == gVideoMenu)
	{
		{' '	if (0)
	{
		{'
swap $S '				case SDL_GAMEPAD_BUTTON_LEFT_STICK:			return "ls";' '				case SDL_GAMEPAD_BUTTON_SOUTH: return "a"; case SDL_GAMEPAD_BUTTON_EAST: return "b"; case SDL_GAMEPAD_BUTTON_WEST: return "x"; case SDL_GAMEPAD_BUTTON_NORTH: return "y"; case SDL_GAMEPAD_BUTTON_BACK: return "back"; case SDL_GAMEPAD_BUTTON_START: return "start";
				case SDL_GAMEPAD_BUTTON_DPAD_UP: return "up"; case SDL_GAMEPAD_BUTTON_DPAD_DOWN: return "down"; case SDL_GAMEPAD_BUTTON_DPAD_LEFT: return "left"; case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: return "right"; case SDL_GAMEPAD_BUTTON_LEFT_STICK: return "ls";'
# A shoots as well as the right trigger, since it is what a thumb lies on; X is left to nothing
swap src/Heart/InputDefaults.c '{GAPLUS(RIGHT_TRIGGER), GB(WEST)			}' '{GAPLUS(RIGHT_TRIGGER), GB(SOUTH)		}'
# a screen that is no whole number of times as high as the picture: every point twice as wide and high, and that drawn out softly. The graphics chip does it, not the processor
D=src/Drivers/SDLRender.c; swap $D 'static color_t*			gFinalFramebuffer	= NULL;' 'static color_t*			gFinalFramebuffer	= NULL; static SDL_Texture *twice = NULL;'; swap $D '	if (gSDLTexture)
	{' '	if (twice) { SDL_DestroyTexture(twice); twice = NULL; }
	if (gSDLTexture)
	{'
swap $D '(gEffectiveScalingType == kScaling_HQStretch) ? 2 : 1;' '1;'; swap $D '	GAME_ASSERT(gSDLTexture);' '	GAME_ASSERT(gSDLTexture); if (gEffectiveScalingType == kScaling_HQStretch && (twice = SDL_CreateTexture(gSDLRenderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, VISIBLE_WIDTH * 2, VISIBLE_HEIGHT * 2))) { SDL_SetTextureScaleMode(twice, SDL_SCALEMODE_LINEAR); crisp = true; }'
swap $D 'VISIBLE_HEIGHT, crisp ? SDL_LOGICAL' 'VISIBLE_HEIGHT, crisp && !twice ? SDL_LOGICAL'; swap $D '		pitch *= 2;' '		pitch *= 1;'
swap $D '	SDL_RenderClear(gSDLRenderer);
	success = SDL_RenderTexture(gSDLRenderer, gSDLTexture, NULL, NULL);' '	if (twice) { SDL_SetRenderTarget(gSDLRenderer, twice); SDL_RenderCopy(gSDLRenderer, gSDLTexture, NULL, NULL); SDL_SetRenderTarget(gSDLRenderer, NULL); }
	SDL_RenderClear(gSDLRenderer);
	success = SDL_RenderTexture(gSDLRenderer, twice ? twice : gSDLTexture, NULL, NULL);'
swap src/Heart/FilterThreads.c 'bool doX2 = gEffectiveScalingType == kScaling_HQStretch;' 'bool doX2 = false;'; swap src/Heart/FilterThreads.c '	if (gEffectiveScalingType == kScaling_HQStretch)' '	if (doX2)'
# a name for the list of the best, by pad
C=src/Heart/Cinema.c; swap $C 'void DoEnterName(short n)' '#include "spell.h"
void DoEnterName(short n)'; swap $C 'short		i=0;
Rect		eraseRect;' 'int		i=0;
Rect		eraseRect;'; swap $C "					/*  SEE IF BACK CHAR */" "		if (!HighScoreNames[n][0]) { HighScoreNames[n][0] = 'A'; HighScoreNames[n][1] = 0; } else
		if (!spell(HighScoreNames[n], &i, MAX_NAME_LENGTH, GetNeedState(kNeed_UIUp), GetNeedState(kNeed_UIDown), GetNewNeedState(kNeed_UIConfirm) || GetNewNeedState(kNeed_UIRight), GetNewNeedState(kNeed_UIBack) || GetNewNeedState(kNeed_UILeft))) goto still;
		theChar = HighScoreNames[n][i]; if (0) {}
					/*  SEE IF BACK CHAR */"; swap $C "			if (theChar >= 'a' && theChar <= 'z')
				theChar -= 0x20;					// convert to upper case

			HighScoreNames[n][i] = theChar;			// put char into string
			HighScoreNames[n][i+1] = '\0';
			i++;" ''; swap $C '		MoveObjects();
		DrawObjects();
		DumpUpdateRegions();

	} while (true);

exit:;' '		still:
		MoveObjects();
		DrawObjects();
		DumpUpdateRegions();

	} while (true);

exit:;'
game mightymike src ""; cp -r Data "$O/"; licence LICENSE.md
