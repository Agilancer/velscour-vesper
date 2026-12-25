# LibreQuake 0.09: the whole of Quake's game made anew (it is not quite finished, and says so), on QuakeSpasm: plain C on SDL 2, which knows game controllers by itself. It draws with the OpenGL of the nineties.
src sezero/quakespasm 45ceb518f0f87c7c3bf141e5c6fb8d22d8251f9f
fetch full.zip 623e463b35811216244f9ba15e0c45abc1765288650b5e3d36a899b35e4bcf3d https://github.com/lavenderdotpet/LibreQuake/releases/download/v0.09-beta/full.zip
cd Quake
swap sys_sdl_unix.c '	pwent = getpwuid( getuid() );' '	pwent = getenv("HOME") ? NULL : getpwuid( getuid() );'
swap sys_sdl_unix.c '	if (pwent == NULL)
		perror("getpwuid");
	else' '	if (pwent)'
swap in_sdl.c '	if (!joy_active_controller)
		return;

	// emit key events for controller buttons' '	if (!joy_active_controller) {                          // (SDL forgets every waiting event when the filter for the mouse is set, "a pad has come" too: so it is looked for)
		for (i = 0; i < SDL_NumJoysticks() && !joy_active_controller; i++) if (SDL_IsGameController(i) && (joy_active_controller = SDL_GameControllerOpen(i)) != NULL) joy_active_instaceid = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(joy_active_controller));
		if (!joy_active_controller) return;
	}

	// emit key events for controller buttons'
swap menu.c 'case 1:
			M_Menu_MultiPlayer_f ();
			break;

		case 2:
			M_Menu_Options_f ();
			break;

		case 3:
			M_Menu_Help_f ();
			break;

		case 4:
			M_Menu_Quit_f ();
			break;' 'case 1:
			M_Menu_Options_f ();
			break;

		case 2:
			if (sv.active && !cls.demoplayback && !SCR_ModalMessage("Leave the game?\n\nA yes     B no\n", 0.0f)) break;
			key_dest = key_console;
			Host_Quit_f ();
			break;'
swap menu.c '#define	MAIN_ITEMS	5' '#define	MAIN_ITEMS	3'
swap menu.c '"Are you sure you want to\nstart a new game? (y/n)\n"' '"Leave this game\nand begin a new one?\n\nA yes     B no\n"'
swap pr_cmds.c '{"sv_aim", "1", CVAR_NONE}' '{"sv_aim", "0.93", CVAR_ARCHIVE}'
# the writing: a share of the screen's height, on any television
swap gl_screen.c 'cvar_t		scr_menuscale =' 'cvar_t		vv_size = {"vv_size", "0.8", CVAR_ARCHIVE};
qboolean	vv_asking;
static void VV_Size (void)
{
	static float was; static int high; float s = vid.height / 200.0f * vv_size.value;
	if (was == vv_size.value && high == vid.height) return;
	was = vv_size.value; high = vid.height;
	Cvar_SetValueQuick (&scr_menuscale, s); Cvar_SetValueQuick (&scr_conscale, s * .6f); Cvar_SetValueQuick (&scr_sbarscale, s * .75f); Cvar_SetValueQuick (&scr_crosshairscale, s * .5f);
}
cvar_t		scr_menuscale ='
swap gl_screen.c '	Cvar_RegisterVariable (&scr_menuscale);' '	Cvar_RegisterVariable (&scr_menuscale); Cvar_RegisterVariable (&vv_size);'
swap gl_screen.c 'void SCR_UpdateScreen (void)
{' 'void SCR_UpdateScreen (void)
{
	VV_Size ();'
# a question: drawn as long as it stands there, and answered by a press, never by a button that is still down
swap gl_screen.c '	Key_BeginInputGrab ();
	do
	{' '	Key_BeginInputGrab ();
	vv_asking = true;
	do
	{
		scr_drawdialog = true; SCR_UpdateScreen (); scr_drawdialog = false;'
swap gl_screen.c '	Key_EndInputGrab ();

//' '	Key_EndInputGrab ();
	vv_asking = false;

//'
swap in_sdl.c '			if (currenttime >= *timer)' '			extern qboolean vv_asking;
			if (currenttime >= *timer && !vv_asking)'
swap host_cmd.c '	Con_Printf ("Saving game to %s...\n", name);' '	Con_Printf ("Saved\n");'
swap host_cmd.c '	Host_SyncExternalFS();
	Con_Printf ("done.\n");' '	Host_SyncExternalFS();'
swap host_cmd.c '	Con_Printf ("Loading game from %s...\n", name);' ''
# the light: lifted where it is dark, for a television, as the light maps are made (the engine's own "gamma" copies the whole screen at every picture)
swap gl_rlight.c 'int R_LightPoint (vec3_t p)' 'cvar_t	vv_light = {"vv_light", "0.52", CVAR_ARCHIVE};
unsigned	vv_lift[1024];
void VV_Light_f (cvar_t *var)
{
	int i; for (i = 0; i < 1024; i++) vv_lift[i] = i < 1 ? 256 : i < 255 ? (unsigned)(256 * 255 / (float)i * powf (i / 255.0f, CLAMP (0.25f, vv_light.value, 1.0f))) : 256;
	R_RebuildAllLightmaps ();
}
int R_LightPoint (vec3_t p)'
swap gl_rlight.c '	RecursiveLightPoint (lightcolor, cl.worldmodel->nodes, p, p, end, &maxdist);' '	RecursiveLightPoint (lightcolor, cl.worldmodel->nodes, p, p, end, &maxdist);
	{ float m = q_max (lightcolor[0], q_max (lightcolor[1], lightcolor[2])); m = vv_lift[(int)CLAMP (0, m, 1023)] / 256.0f; VectorScale (lightcolor, m, lightcolor); }'
swap r_brush.c '// bound, invert, and shift
// store:' '	for (bl = blocklights, i = 0; i < size; i++, bl += 3)
	{
		extern unsigned vv_lift[1024];
		unsigned m = q_max (bl[0], q_max (bl[1], bl[2])) >> 8, k;
		if (m > 0 && m < 255) k = vv_lift[m], bl[0] = bl[0] * k >> 8, bl[1] = bl[1] * k >> 8, bl[2] = bl[2] * k >> 8;
	}
// bound, invert, and shift
// store:'
swap gl_rmisc.c '	Cvar_SetCallback (&gl_overbright, GL_Overbright_f);' '	Cvar_SetCallback (&gl_overbright, GL_Overbright_f);
	{ extern cvar_t vv_light; extern void VV_Light_f (cvar_t *); Cvar_RegisterVariable (&vv_light); Cvar_SetCallback (&vv_light, VV_Light_f); VV_Light_f (&vv_light); }'
python3 -I - menu.c "$R/shelf/$ID/menus.c" <<'P'
import sys                                               # the settings and the buttons: pages of the console's own
f, own = sys.argv[1:3]; s = open(f, encoding='latin-1').read(); a, b = s.index('enum\n{\n\tOPT_CUSTOMIZE = 0,'), s.index('//=============================================================================\n/* VIDEO MENU */')
open(f, 'w', encoding='latin-1').write(s[:a] + open(own, encoding='latin-1').read() + '\n' + s[b:])
P
export EXTRA="$(find /usr/lib -name libvorbisfile.a | head -1) $(find /usr/lib -name libvorbis.a | head -1) $(find /usr/lib -name libogg.a | head -1)"
M='bgmusic snd_codec snd_wave snd_vorbis snd_dma snd_mix snd_mem snd_sdl cd_null in_sdl gl_vidsdl net_bsd net_udp pl_linux sys_sdl_unix main_sdl gl_refrag gl_rlight gl_rmain gl_fog gl_rmisc r_part r_world gl_screen gl_sky gl_warp gl_draw image gl_texmgr gl_mesh r_sprite r_alias r_brush gl_model strlcat strlcpy net_dgrm net_loop net_main chase cl_demo cl_input cl_main cl_parse cl_tent console keys menu sbar view wad cmd common miniz crc cvar cfgfile host host_cmd mathlib pr_cmds pr_edict pr_exec sv_main sv_move sv_phys sv_user world zone'
OLDGL=1 compile quakespasm "-DUSE_SDL2 -DDO_USERDIRS=1 -DUSE_CODEC_WAVE -DUSE_CODEC_VORBIS -DNDEBUG -fno-strict-aliasing" "" $(for f in $M; do echo $f.c; done)
mkdir -p "$O/share" "$W/lq"; python3 -I -c 'import sys, zipfile; zipfile.ZipFile(sys.argv[1]).extractall(sys.argv[2])' "$W/full.zip" "$W/lq"; D="$O/share/id1"; mkdir -p "$D"; cp -R "$W/lq/full/id1/"{pak0.pak,pak1.pak,music} "$D/"
python3 -I "$R/shelf/$ID/pak.py" "$D/pak0.pak" "$D/pak2.pak" "$R/shelf/$ID/default.cfg" "$R/shelf/$ID/quake.rc" "$R/shelf/$ID/weapons.cfg"
licence "$W/lq/full/id1/docs/COPYING" "$W/lq/full/id1/docs/CREDITS" "$W/src/LICENSE.txt"; mkdir -p "$O/licences/sounds"; cp "$W/lq/full/id1/docs/freedoom-docs/"{COPYING.adoc,CREDITS} "$O/licences/sounds/"
