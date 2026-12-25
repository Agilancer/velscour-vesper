# what is changed in Spearmint and its game code for the console: run by build.sh as "console.py <engine> <game> <this folder>"
import re, sys
eng, gam, own = sys.argv[1:4]
def edit(f, *pairs):
    s = open(f, encoding='latin-1').read()
    for a, b in pairs:
        if s.count(a) != 1: sys.exit(f'error: {f}: {s.count(a)} times: {a[:200]}')
        s = s.replace(a, b)
    open(f, 'w', encoding='latin-1').write(s)
def function(f, head, new):                # a whole function of theirs, from its first line to the brace that ends it
    s = open(f, encoding='latin-1').read(); a = s.find('\n' + head)
    if a < 0 or s.find('\n' + head, a + 1) >= 0: sys.exit(f'error: {f}: {head}')
    b = s.index('\n}', a) + 2; open(f, 'w', encoding='latin-1').write(s[:a + 1] + new + s[b:])
E = eng + '/code/'; G = gam + '/code/'
# ---- the engine: the whole screen, SDL's clock (a halt by the console's menu does no harm then), no network between two pictures, the console's pads
edit(E + 'sdl/sdl_glimp.c', ('		SDL_SetWindowMinimumSize( SDL_window,', '		SDL_GetWindowSize( SDL_window, &glConfig.vidWidth, &glConfig.vidHeight ); glConfig.windowAspect = (float)glConfig.vidWidth / (float)glConfig.vidHeight;\n		SDL_SetWindowMinimumSize( SDL_window,'))
edit(E + 'sys/sys_unix.c', ('	gettimeofday(&tp, NULL);\n\n	if (!sys_timeBase)', '	return (int)SDL_GetTicks();\n	if (!sys_timeBase)'), ('#include "../qcommon/q_shared.h"', '#include "SDL.h"\n#include "../qcommon/q_shared.h"'))
edit(E + 'qcommon/common.c', ('			NET_Sleep(0);\n		else\n			NET_Sleep(timeVal - 1);', '			SDL_Delay(1);\n		else\n			SDL_Delay(timeVal);'), ('#include "q_shared.h"', '#include "SDL.h"\n#include <malloc.h>\n#include <sys/mman.h>\n#include <unistd.h>\n#include "q_shared.h"'))
f = E + 'sdl/sdl_input.c'; function(f, 'static void IN_InitJoystick( void )', '#include "' + own + '/pads.c"\n'); function(f, 'static void IN_ShutdownJoystick( void )', ''); function(f, 'static void IN_JoyMove( void )', '')
edit(f, ('	if( !mouseActive )\n	{\n		SDL_GetMouseState( &x, &y );\n		IN_SetUIMousePosition( 0, x, y );\n	}\n', ''))
# ---- light: the arenas are dark on a television, so what is dim in the light they were built with is lifted (its colour kept); the screen's own brightness is never touched, it is the console's too
edit(E + 'sdl/sdl_glimp.c', ('	glConfig.deviceSupportsGamma = !r_ignorehwgamma->integer &&\n		SDL_SetWindowBrightness( SDL_window, 1.0f ) >= 0;', '	glConfig.deviceSupportsGamma = qfalse;'))
edit(E + 'renderergl1/tr_bsp.c', ('		b = b * 255 / max;\n	}\n\n	out[0] = r;', """		b = b * 255 / max;
	}
	{ static int lift[256]; int i, m; if ( !lift[255] ) for ( i = 1; i < 256; i++ ) lift[i] = 256 * 255 * pow( i / 255.0, 1 / 2.3 ) / i;      // (in 256ths)
	m = r > g ? r : g; m = lift[m > b ? m : b]; r = r * m >> 8; g = g * m >> 8; b = b * m >> 8; }

	out[0] = r;"""))
function(E + 'renderergl1/tr_surface.c', 'static void RB_SurfaceAxis( void )', 'static void RB_SurfaceAxis( void ) {}')      # (three lines where a model is not there)
# ---- what only its makers want to read stays off the screen; pictures at half their size where there is a gigabyte or less
f = E + 'client/snd_dma.c'; t = open(f, encoding='latin-1').read(); assert t.count('Com_Printf( S_COLOR_YELLOW') >= 2; open(f, 'w', encoding='latin-1').write(t.replace('Com_Printf( S_COLOR_YELLOW', 'Com_DPrintf( S_COLOR_YELLOW'))
# ---- room for sounds is taken as they come (it was all written to at once, a hundred megabytes of it)
edit(E + 'client/snd_mem.c', ('	if (freelist == NULL) {\n', '	if (freelist == NULL && vv_fresh < vv_most) {\n		inUse -= sizeof(sndBuffer); totalInUse += sizeof(sndBuffer); v = vv_fresh++; v->next = NULL; return v;\n	}\n	if (freelist == NULL) {\n'), ('static	int inUse = 0;\n', 'static	sndBuffer	*vv_fresh, *vv_most;\nstatic	int inUse = 0;\n'),
     ('	q = p + scs;\n	while (--q > p)\n		*(sndBuffer **)q = q-1;\n	\n	*(sndBuffer **)q = NULL;\n	freelist = p + scs - 1;\n', '	q = p + scs; vv_fresh = p; vv_most = q; freelist = NULL;\n'))
# ---- what an arena took is given back when the next one comes: its large pieces have memory of their own, and the hunk's pages are let go of
edit(E + 'sys/sys_main.c', ('	Sys_CommandLineInit( &argc, &argv );\n', '	mallopt( M_MMAP_THRESHOLD, 1 << 17 );\n	Sys_CommandLineInit( &argc, &argv );\n'), ('int main( int argc, char **argv )\n', '#include <malloc.h>\nint main( int argc, char **argv )\n'))
edit(E + 'qcommon/common.c', ('	hunk_permanent = &hunk_low;\n	hunk_temp = &hunk_high;\n\n	Com_DPrintf( "Hunk_Clear', '	{ intptr_t pg = sysconf( _SC_PAGESIZE ) - 1, a = ( (intptr_t)s_hunkData + pg ) & ~pg, b = ( (intptr_t)s_hunkData + s_hunkTotal ) & ~pg; if ( s_hunkData ) madvise( (void *)a, b - a, MADV_DONTNEED ); malloc_trim( 0 ); }\n	hunk_permanent = &hunk_low;\n	hunk_temp = &hunk_high;\n\n	Com_DPrintf( "Hunk_Clear'))
# (nobody plays from another machine, so four pictures back are enough of what was where, not thirty-two: 58 MB)
f = E + 'server/sv_init.c'; t = open(f, encoding='latin-1').read(); assert t.count('* PACKET_BACKUP *') == 2; open(f, 'w', encoding='latin-1').write(t.replace('* PACKET_BACKUP *', '* 4 *'))
edit(E + 'client/cl_cgame.c', ('CL_MAX_SPLITVIEW * PACKET_BACKUP * MAX_SNAPSHOT_ENTITIES', 'CL_MAX_SPLITVIEW * 4 * MAX_SNAPSHOT_ENTITIES'))
# ---- large opaque pictures at 16 bits (tex16.c)
edit(E + 'renderergl1/tr_image.c', ('static void Upload32( int numTexLevels,', '#include "' + own + '/tex16.c"\nstatic void Upload32( int numTexLevels,'), ('	unsigned	*scaledBuffer = NULL;\n	unsigned	*resampledBuffer = NULL;\n	int			scaled_width, scaled_height;\n	int			i, c;\n', '	unsigned	*scaledBuffer = NULL;\n	unsigned	*resampledBuffer = NULL;\n	int			scaled_width, scaled_height;\n	int			i, c, small;\n'),
     ('	qglTexImage2D (GL_TEXTURE_2D, 0, internalFormat, scaled_width, scaled_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, scaledBuffer );\n\n	if (mipmap)\n', '	small = mipmap && !lightMap && samples == 3 && scaled_width * scaled_height >= 256 * 256;\n	if ( small ) VV_Tex16( 0, scaled_width, scaled_height, (byte *)scaledBuffer ); else\n	qglTexImage2D (GL_TEXTURE_2D, 0, internalFormat, scaled_width, scaled_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, scaledBuffer );\n\n	if (mipmap)\n'),
     ('			qglTexImage2D (GL_TEXTURE_2D, miplevel, internalFormat,', '			if ( small ) VV_Tex16( miplevel, scaled_width, scaled_height, (byte *)scaledBuffer ); else\n			qglTexImage2D (GL_TEXTURE_2D, miplevel, internalFormat,'))
# ---- the game: START is the menu, or a player more; no arrow
# (the side a player was given stays his: the fourth of four comes in a moment later, and it was gone by then)
edit(G + 'cgame/cg_main.c', ('		trap_Cvar_Set( Com_LocalPlayerCvarName(i, "teampref"), "" );\n', ''))
edit(G + 'cgame/cg_draw.c', ('Press ESC and use the JOIN menu to play', 'START: choose a side'))
edit(G + 'cgame/cg_main.c', ('	// console key is hardcoded, so the user can never unbind it\n', """	{
		static const int start[] = { K_JOY_START, K_2JOY_START, K_3JOY_START, K_4JOY_START }; int i;
		for ( i = 0; i < CG_MaxSplitView(); i++ ) if ( key == start[i] ) {
			if ( !down ) return;
			if ( i && state == CA_ACTIVE && !Key_GetCatcher() && cg.snap && cg.snap->playerNums[i] == -1 && !cg_singlePlayer.integer ) { trap_Cmd_ExecuteText( EXEC_APPEND, va( "%ddropin\\n", i + 1 ) ); return; }
			UI_InGame_By( i ); key = K_ESCAPE; break;
		}
	}
	// console key is hardcoded, so the user can never unbind it
"""), ('		trap_Cmd_ExecuteText( EXEC_NOW, "cinematic idlogo.RoQ\\n" );\n', '		if ( 0 )\n'))
edit(G + 'q3_ui/ui_atoms.c', ('	CG_DrawPic( uis.cursorx-16, uis.cursory-16, 32, 32, uis.cursor);\n', ''))
# ---- its pages: ours (menus.c) for the first one, the tournament's, a fight's, the settings' and the halt's
f = G + 'q3_ui/ui_menu.c'; function(f, 'void UI_MainMenu( void )', ''); open(f, 'a').write('\nextern void UI_InGame_By( int who );\n#include "' + own + '/menus.c"\n')
function(G + 'q3_ui/ui_ingame.c', 'void UI_InGameMenu( void )', ''); f = G + 'q3_ui/ui_splevel.c'; function(f, 'void UI_SPLevelMenu( void )', ''); function(f, 'void UI_SPLevelMenu_f( void )', '')
function(G + 'q3_ui/ui_gameinfo.c', 'qboolean UI_ShowTierVideo( int tier )', 'qboolean UI_ShowTierVideo( int tier ) { return qfalse; }')      # (there are no such films)
edit(G + 'q3_ui/ui_sppostgame.c', ('		Menu_Draw( &postgameMenuInfo.menu );\n', '		UI_After( postgameMenuInfo.level, vv_rank ); return;\n'), ('	UI_SetBestScore( postgameMenuInfo.level, playerGameRank );', '	UI_SetBestScore( postgameMenuInfo.level, vv_rank = playerGameRank );'), ('static postgameMenuInfo_t	postgameMenuInfo;', 'void UI_After( int level, int rank );\nstatic int vv_rank;\nstatic postgameMenuInfo_t	postgameMenuInfo;'))
edit(G + 'cgame/cg_draw.c', ('	cg.cur_lc->scoreBoardShowing = CG_DrawScoreboard();\n}', '	cg.cur_lc->scoreBoardShowing = CG_DrawScoreboard();\n	if ( !Key_GetCatcher() ) UI_DrawProportionalString( 320, 448, "A: once more      START: another fight", UI_CENTER | UI_SMALLFONT | UI_DROPSHADOW, colorWhite );\n}'))
edit(G + 'game/bg_public.h', ('#define	MAX_ARENAS_TEXT		8192', '#define	MAX_ARENAS_TEXT		32768'))      # (seventy arenas in one list)
edit(G + 'cgame/cg_local.h', ('int CG_MaxSplitView(void);', 'int CG_MaxSplitView(void);\nvoid UI_InGame_By( int who );'))
# ---- looking with a stick: slow near its middle, as fast as is set at its rim; and a hand with aiming, for those who want it
edit(G + 'cgame/cg_input.c', ('void CG_AdjustAngles( localPlayer_t *player, clientInput_t *ci ) {\n	float	speed;', '#include "' + own + '/look.c"\nvoid CG_AdjustAngles( localPlayer_t *player, clientInput_t *ci ) {\n	float	speed;'),
     ('		speed = 0.001 * cg.frametime;\n	}\n', '		speed = 0.001 * cg.frametime;\n	}\n	VV_Look( player, ci, localPlayerNum, speed );\n	if ( 1 ) return;\n'),
     ('		trap_Cvar_Register( &cg_joystickThreshold[i], ', '		VV_LookCvars( i );\n		trap_Cvar_Register( &cg_joystickThreshold[i], '), ('		trap_Cvar_Update( &cg_joystickThreshold[i] );\n', '		trap_Cvar_Update( &cg_joystickThreshold[i] ); trap_Cvar_Update( &vv_look[i] ); trap_Cvar_Update( &vv_over[i] ); trap_Cvar_Update( &vv_help[i] );\n'))
