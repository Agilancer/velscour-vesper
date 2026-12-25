// the console's own pages, in the game's lettering but to be read from a sofa: built into its menus (console.py puts this at the end of q3_ui/ui_menu.c, in place of its main menu)
// A page is one function that lists its rows. It is run to draw them, and run again when a button is pressed: the row that is chosen then answers -1 or 1 (left, right) or 2 (A)
static const struct { const char *model, *name; } vv_fighters[] = { { "sarge", "Sarge" }, { "major", "Major" }, { "sergei", "Sergei" }, { "skelebot", "Skelebot" }, { "kyonshi", "Kyonshi" }, { "gargoyle", "Gargoyle" }, { "liz", "Liz" }, { "tony", "Tony" }, { "smarine", "Grunt" }, { "assassin", "Assassin" }, { "penguin", "Penguin" },
	{ "merman", "Merman" }, { "beret", "Beret" }, { "sarge/classic", "Grism" }, { "sarge/indigo", "Andriy" }, { "beret/headcrash", "Headcrash" }, { "beret/macho", "Morgan" }, { "gargoyle/stone", "Broadklin" }, { "gargoyle/tech", "Cyber-Garg" }, { "assassin/ghost", "Ghost" }, { "skelebot/metal", "Metalbot" }, { "smarine/orange", "S_Marine" } };
#define FIGHTERS ((int)ARRAY_LEN( vv_fighters ))
static const char *vv_strengths[] = { "gentle", "fair", "hard", "fierce", "merciless" };
static const struct { const char *name, *type; int gt; } vv_games[] = { { "free for all", "ffa", GT_FFA }, { "duel", "tourney", GT_TOURNAMENT }, { "teams", "team", GT_TEAM }, { "capture the flag", "ctf", GT_CTF } };
static menuframework_s vv_menu;
static void (*vv_page)( void ), (*vv_from[8])( void ); static int vv_deep, vv_sel, vv_sels[8], vv_n, vv_y, vv_in, vv_who, vv_plr, vv_held, vv_next, vv_again;
static uiPlayerInfo_t vv_info; static char vv_shown[MAX_QPATH];
static vec4_t vv_white = { .93f, .95f, 1, 1 }, vv_soft = { .62f, .7f, .84f, 1 }, vv_gold = { 1, .78f, .3f, 1 }, vv_dim = { .4f, .45f, .55f, 1 }, vv_line = { .16f, .42f, .8f, .55f };
static int VV_Int( const char *n ) { return trap_Cvar_VariableIntegerValue( n ); }
static const char *VV_P( const char *n ) { return Com_LocalPlayerCvarName( vv_plr, n ); }
static int VV_Turn( int v, int d, int lo, int hi ) { v += d; return v < lo ? hi : v > hi ? lo : v; }
static void VV_Text( int x, int y, const char *s, int style, vec4_t c ) { UI_DrawProportionalString( x, y, s, style | UI_DROPSHADOW, c ); }
static void VV_Fill( float x, float y, float w, float h, float r, float g, float b, float a ) { vec4_t c; c[0] = r; c[1] = g; c[2] = b; c[3] = a; CG_FillRect( x, y, w, h, c ); }
static void VV_Go( void (*p)( void ) ) { vv_from[vv_deep] = vv_page; vv_sels[vv_deep++] = vv_sel; vv_page = p; vv_sel = 0; }
static qboolean VV_Back( void ) { if ( !vv_deep ) return qfalse; vv_page = vv_from[--vv_deep]; vv_sel = vv_sels[vv_deep]; return qtrue; }
static void VV_Behind( const char *map ) {          // the arena's picture over the whole screen, whatever its shape, with a dark hem on the left for the rows to stand on
	qhandle_t h = trap_R_RegisterShaderNoMip( va( "levelshots/%s", map ) ); vec4_t c = { .8f, .8f, .85f, 1 };
	CG_SetScreenPlacement( PLACE_STRETCH, PLACE_STRETCH ); if ( !h ) h = uis.menuBackNoLogoShader; CG_DrawPicColor( 0, 0, 640, 480, h, c ); VV_Fill( 0, 0, 640, 480, .02f, .03f, .07f, .42f ); CG_PopScreenPlacement(); }
static void VV_Title( const char *s ) { VV_Text( 24, 26, s, UI_LEFT | UI_BIGFONT, vv_white ); VV_Fill( 24, 62, 592, 2, vv_line[0], vv_line[1], vv_line[2], vv_line[3] ); }
static int VV_Row( const char *label, const char *value ) {
	int i = vv_n++, y = vv_y, on = i == vv_sel; vv_y += 34; if ( vv_in ) return on ? vv_in == 3 ? 0 : vv_in : 0;
	if ( on ) { VV_Fill( 16, y - 4, 400, 31, .1f, .28f, .6f, .75f ); VV_Fill( 16, y - 4, 4, 31, 1, .78f, .3f, 1 ); }
	UI_DrawProportionalString( 30, y, label, UI_LEFT | UI_DROPSHADOW | UI_SMALLFONT, on ? vv_white : vv_soft );
	if ( value ) UI_DrawProportionalString( 406, y, on ? va( "< %s >", value ) : value, UI_RIGHT | UI_DROPSHADOW | UI_SMALLFONT, on ? vv_gold : vv_white );
	return 0; }
static void VV_Foot( const char *s ) { if ( !vv_in ) { VV_Fill( 24, 440, 592, 1, vv_line[0], vv_line[1], vv_line[2], vv_line[3] ); UI_DrawProportionalString( 320, 448, s, UI_CENTER | UI_SMALLFONT | UI_DROPSHADOW, vv_soft ); } }
static void VV_Note( int y, const char *s, vec4_t c ) { if ( !vv_in ) UI_DrawProportionalString( 30, y, s, UI_LEFT | UI_SMALLFONT | UI_DROPSHADOW, c ); }
static void VV_Logo( void ) {          // "open arena", which turns a little
	refdef_t r; refEntity_t e; vec3_t o = { 300, 0, -32 }, g; float x = 60, y = 5, w = 520, h = 160; memset( &r, 0, sizeof r ); memset( &e, 0, sizeof e ); r.rdflags = RDF_NOWORLDMODEL; AxisClear( r.viewaxis ); CG_AdjustFrom640( &x, &y, &w, &h ); r.x = x; r.y = y; r.width = w; r.height = h; r.fov_x = 60; r.fov_y = 31.6f; r.time = uis.realtime; trap_R_ClearScene();
	VectorSet( g, 0, 180 + 5 * sin( uis.realtime / 5000.0f ), 0 ); AnglesToAxis( g, e.axis ); e.hModel = s_main.bannerModel; VectorCopy( o, e.origin ); VectorCopy( o, e.lightingOrigin ); VectorCopy( o, e.oldorigin ); e.renderfx = RF_LIGHTING_ORIGIN | RF_NOSHADOW; CG_AddRefEntityWithMinLight( &e ); trap_R_RenderScene( &r ); }
// ---- arenas and fighters
static const char *VV_Key( const char *info, const char *k ) { static char b[4][128]; static int n; n = ( n + 1 ) & 3; Q_strncpyz( b[n], Info_ValueForKey( info, k ), sizeof b[n] ); return b[n]; }
static qboolean VV_Has( const char *info, const char *type ) { return strstr( va( " %s ", VV_Key( info, "type" ) ), va( " %s ", type ) ) != NULL; }
static const char *VV_Arena( const char *type, const char *map, int step ) {      // the arena <step> on from this one, among those made for this kind of fight
	const char *l[128]; int i, n = 0, at = 0; for ( i = 0; i < UI_GetNumArenas() && n < 128; i++ ) { const char *a = UI_GetArenaInfoByNumber( i ); if ( a && VV_Has( a, type ) ) { if ( !Q_stricmp( VV_Key( a, "map" ), map ) ) at = n; l[n++] = a; } }
	return n ? l[( at + step + n ) % n] : UI_GetArenaInfoByNumber( 0 ); }
static int VV_Fighter( const char *model ) { int i; for ( i = 0; i < FIGHTERS; i++ ) if ( !Q_stricmp( vv_fighters[i].model, model ) ) return i; return 0; }
static qhandle_t VV_Face( int f ) { char m[64], *s; Q_strncpyz( m, vv_fighters[f].model, sizeof m ); s = strchr( m, '/' ); if ( s ) *s++ = 0; else s = "default"; return trap_R_RegisterShaderNoMip( va( "models/players/%s/icon_%s", m, s ) ); }
static int VV_Of( int p ) { char m[MAX_QPATH]; trap_Cvar_VariableStringBuffer( Com_LocalPlayerCvarName( p, "model" ), m, sizeof m ); return VV_Fighter( m ); }
static void VV_Model( int f, float x, float y, float w, float h ) {
	vec3_t v; if ( strcmp( vv_shown, vv_fighters[f].model ) ) { Q_strncpyz( vv_shown, vv_fighters[f].model, sizeof vv_shown ); memset( &vv_info, 0, sizeof vv_info ); UI_PlayerInfo_SetModel( &vv_info, vv_shown, vv_shown, NULL ); VectorSet( v, 0, 180 - 24, 0 ); UI_PlayerInfo_SetInfo( &vv_info, vv_plr, LEGS_IDLE, TORSO_STAND, v, vec3_origin, WP_MACHINEGUN, qfalse ); }
	UI_DrawPlayer( x, y, w, h, &vv_info, uis.realtime / 2 ); }
// ---- a tournament: the arenas one after another, four to a round, the next round open when all of this one are won
static void VV_Meet( const char *arena ) { trap_Cvar_SetValue( "cl_localPlayers", 1 ); UI_ForceMenuOff(); UI_SPArena_Start( arena ); }
static int vv_rank, vv_level;
static void VV_After( void ) {              // after a fight of a tournament, over the three on their places
	static const char *place[] = { "You won", "Second place", "Third place", "Beaten" }; int cur = UI_GetCurrentGame(), n = UI_GetNumSPArenas(), next = vv_level + 1; const char *a;
	if ( cur < 0 || cur >= n ) next = -1; else if ( next >= n || next / ARENAS_PER_TIER > cur / ARENAS_PER_TIER ) next = cur;
	if ( !vv_in ) { CG_SetScreenPlacement( PLACE_STRETCH, PLACE_STRETCH ); VV_Fill( 0, 300, 640, 180, .02f, .03f, .07f, .6f ); CG_PopScreenPlacement(); VV_Title( place[vv_rank > 3 ? 3 : vv_rank - 1] ); if ( vv_rank == 1 ) VV_Text( 616, 34, next < 0 ? "champion of every arena" : next / ARENAS_PER_TIER > vv_level / ARENAS_PER_TIER ? "the next round is open" : "", UI_RIGHT | UI_SMALLFONT, vv_gold ); }
	vv_y = 318; if ( vv_rank > 1 && VV_Row( "once more", NULL ) == 2 ) { UI_ForceMenuOff(); trap_Cmd_ExecuteText( EXEC_APPEND, "map_restart 0\n" ); return; }
	if ( next >= 0 && next != vv_level ) { a = UI_GetArenaInfoByNumber( next ); if ( VV_Row( "on to", VV_Key( a, "longname" ) ) == 2 ) { trap_Cvar_SetValue( "ui_spSelection", next ); VV_Meet( a ); return; } }
	if ( vv_rank == 1 && VV_Row( "once more", NULL ) == 2 ) { UI_ForceMenuOff(); trap_Cmd_ExecuteText( EXEC_APPEND, "map_restart 0\n" ); return; }
	if ( VV_Row( "to the arenas", NULL ) == 2 ) { UI_ForceMenuOff(); trap_Cmd_ExecuteText( EXEC_APPEND, "disconnect; levelselect\n" ); return; } }
static void VV_Tournament( void ) {
	int at = VV_Int( "ui_spSelection" ), cur = UI_GetCurrentGame(), n = UI_GetNumSPArenas(), k = (int)Com_Clamp( 1, 5, trap_Cvar_VariableValue( "g_spSkill" ) ), score = 0, skill = 0, d, open, i, x; const char *a; char b[256], *p, *w;
	if ( cur < 0 || cur >= n ) cur = n - 1;
	if ( at < 0 || at >= n ) at = cur;
	a = UI_GetArenaInfoByNumber( at ); open = at / ARENAS_PER_TIER <= cur / ARENAS_PER_TIER; UI_GetBestScore( at, &score, &skill );
	if ( !vv_in ) { VV_Behind( VV_Key( a, "map" ) ); VV_Title( "Tournament" ); VV_Text( 616, 34, va( "round %d of %d", at / ARENAS_PER_TIER + 1, n / ARENAS_PER_TIER ), UI_RIGHT | UI_SMALLFONT, vv_gold ); }
	vv_y = 84; if ( VV_Row( open ? "fight" : "not open yet", NULL ) == 2 ) { if ( open ) { VV_Meet( a ); return; } trap_S_StartLocalSound( menu_buzz_sound, CHAN_LOCAL_SOUND ); }
	d = VV_Row( "arena", va( "%d of %d", at % ARENAS_PER_TIER + 1, ARENAS_PER_TIER ) ); if ( d ) trap_Cvar_SetValue( "ui_spSelection", VV_Turn( at, d == 2 ? 1 : d, 0, n - 1 ) );
	d = VV_Row( "the machine is", vv_strengths[k - 1] ); if ( d ) trap_Cvar_SetValue( "g_spSkill", VV_Turn( k, d == 2 ? 1 : d, 1, 5 ) );
	if ( vv_in ) return;
	VV_Text( 24, 232, VV_Key( a, "longname" ), UI_LEFT, vv_white ); VV_Note( 262, score ? va( "your best: %s place, against %s", score == 1 ? "first" : score == 2 ? "second" : score == 3 ? "third" : "a later", skill ? vv_strengths[skill - 1] : "" ) : open ? "not won yet" : "win every arena of the round before", score == 1 ? vv_gold : vv_soft );
	VV_Note( 306, va( "first to %s, against", VV_Key( a, "fraglimit" ) ), vv_soft ); Q_strncpyz( b, Info_ValueForKey( a, "bots" ), sizeof b );
	for ( p = b, x = 30; *p; ) { for ( w = p; *p && *p != ' '; ) p++; if ( *p ) *p++ = 0; for ( i = 0; i < FIGHTERS && Q_stricmp( vv_fighters[i].name, w ); i++ ) ; if ( i < FIGHTERS && x < 560 ) { CG_DrawPic( x, 336, 60, 60, VV_Face( i ) ); UI_DrawProportionalString( x + 30, 400, vv_fighters[i].name, UI_CENTER | UI_SMALLFONT | UI_DROPSHADOW, vv_white ); x += 108; } }
	VV_Foot( "win to go on: the first place counts" ); }
// ---- a fight of one's own making, for one to four of you
static int VV_Pads( void ) { int n = VV_Int( "vv_pads" ); return n < 1 ? 1 : n > UI_MaxSplitView() ? UI_MaxSplitView() : n; }
static void VV_Begin( const char *arena, int g, int hum, int bots, int side, int skill, int limit, int mins, int against ) {
	int i, f, used[FIGHTERS], team[2] = { 0, 0 }, bits = 0, seed = trap_Milliseconds(); char map[64]; Q_strncpyz( map, VV_Key( arena, "map" ), sizeof map ); memset( used, 0, sizeof used );
	for ( i = 0; i < 4; i++ ) trap_Cvar_Set( Com_LocalPlayerCvarName( i, "teampref" ), "" );
	for ( i = 0; i < hum; i++ ) { bits |= 1 << i; used[VV_Of( i )] = 1; if ( vv_games[g].gt >= GT_TEAM ) { int t = against ? i & 1 : 0; team[t]++; trap_Cvar_Set( Com_LocalPlayerCvarName( i, "teampref" ), t ? "blue" : "red" ); } }
	trap_Cvar_SetValue( "cl_localPlayers", bits ); trap_Cvar_SetValue( "ui_singlePlayerActive", 0 ); trap_Cvar_SetValue( "sv_maxclients", 16 ); trap_Cvar_SetValue( "timelimit", mins ); trap_Cvar_SetValue( "fraglimit", g == 3 ? 0 : limit ); trap_Cvar_SetValue( "capturelimit", g == 3 ? limit : 0 );
	trap_Cvar_SetValue( "g_friendlyfire", 0 ); trap_Cvar_SetValue( "g_doWarmup", 0 ); trap_Cvar_SetValue( "g_spSkill", skill ); trap_Cvar_SetValue( "bot_minplayers", 0 ); trap_Cvar_Set( "nextmap", "" );
	UI_ForceMenuOff(); trap_Cmd_ExecuteText( EXEC_APPEND, va( "wait ; wait ; g_gametype %d ; map %s\n", vv_games[g].gt, map ) ); if ( trap_Cvar_VariableValue( "sv_running" ) ) trap_Cmd_ExecuteText( EXEC_APPEND, "kickbots\n" ); trap_Cmd_ExecuteText( EXEC_APPEND, "wait 3\n" );
	if ( vv_games[g].gt >= GT_TEAM ) bots = side * 2 - hum;
	for ( i = 0; i < bots; i++ ) { const char *t = ""; do f = Q_rand( &seed ) & 0x7fff, f %= FIGHTERS; while ( used[f] ); used[f] = 1; if ( vv_games[g].gt >= GT_TEAM ) { int s = team[0] >= side ? 1 : team[1] >= side ? 0 : team[1] < team[0]; team[s]++; t = s ? "blue" : "red"; } trap_Cmd_ExecuteText( EXEC_APPEND, va( "addbot %s %d %s %d\n", vv_fighters[f].name, skill, t, i * 700 ) ); } }
static void VV_Fight( void ) {
	int g = (int)Com_Clamp( 0, 3, VV_Int( "vv_game" ) ), pads = VV_Pads(), hum = (int)Com_Clamp( 1, g == 1 && pads > 2 ? 2 : pads, VV_Int( "vv_humans" ) ), bots = (int)Com_Clamp( hum > 1 ? 0 : 1, 7, VV_Int( "vv_bots" ) ), side = (int)Com_Clamp( ( hum + 1 ) / 2, 6, VV_Int( "vv_side" ) ), skill = (int)Com_Clamp( 1, 5, VV_Int( "vv_skill" ) ), against = VV_Int( "vv_against" ), mins = VV_Int( "vv_mins" ), limit = (int)Com_Clamp( g == 3 ? 1 : 5, g == 3 ? 10 : 100, VV_Int( g == 3 ? "vv_flags" : "vv_frags" ) ), d, i; char map[64]; const char *a;
	if ( hum > 2 && !against && side < hum ) side = hum;
	if ( hum == 2 && !against && side < 2 ) side = 2;
	trap_Cvar_VariableStringBuffer( va( "vv_map%d", g ), map, sizeof map ); a = VV_Arena( vv_games[g].type, map, 0 ); if ( !vv_in ) { VV_Behind( VV_Key( a, "map" ) ); VV_Title( "A fight of your own" ); }
	vv_y = 76; if ( VV_Row( "fight", NULL ) == 2 ) { VV_Begin( a, g, hum, g == 1 ? hum == 1 : bots, side, skill, limit, mins, against ); return; }
	d = VV_Row( "game", vv_games[g].name ); if ( d ) trap_Cvar_SetValue( "vv_game", VV_Turn( g, d == 2 ? 1 : d, 0, 3 ) );
	d = VV_Row( "arena", VV_Key( a, "longname" ) ); if ( d ) trap_Cvar_Set( va( "vv_map%d", g ), VV_Key( VV_Arena( vv_games[g].type, VV_Key( a, "map" ), d == 2 ? 1 : d ), "map" ) );
	d = VV_Row( "players", hum == 1 ? "one" : va( "%d on a split screen", hum ) ); if ( d ) trap_Cvar_SetValue( "vv_humans", VV_Turn( hum, d == 2 ? 1 : d, 1, g == 1 && pads > 2 ? 2 : pads ) );
	if ( g >= 2 ) { if ( hum > 1 ) { d = VV_Row( "you fight", against ? "one another" : "side by side" ); if ( d ) trap_Cvar_SetValue( "vv_against", !against ); } d = VV_Row( "in each team", va( "%d", side ) ); if ( d ) trap_Cvar_SetValue( "vv_side", VV_Turn( side, d == 2 ? 1 : d, 1, 6 ) ); }
	else if ( !g ) { d = VV_Row( "against the machine's", bots ? va( "%d", bots ) : "nobody" ); if ( d ) trap_Cvar_SetValue( "vv_bots", VV_Turn( bots, d == 2 ? 1 : d, hum > 1 ? 0 : 1, 7 ) ); }
	else bots = hum == 1;
	if ( bots || g >= 2 ) { d = VV_Row( "the machine is", vv_strengths[skill - 1] ); if ( d ) trap_Cvar_SetValue( "vv_skill", VV_Turn( skill, d == 2 ? 1 : d, 1, 5 ) ); }
	d = VV_Row( g == 3 ? "flags to win" : "hits to win", va( "%d", limit ) ); if ( d ) { d = d == 2 ? 1 : d; if ( g == 3 ) trap_Cvar_SetValue( "vv_flags", VV_Turn( limit, d, 1, 10 ) ); else trap_Cvar_SetValue( "vv_frags", VV_Turn( limit, d * 5, 5, 100 ) ); }
	d = VV_Row( "at most", mins ? va( "%d minutes", mins ) : "as long as it takes" ); if ( d ) trap_Cvar_SetValue( "vv_mins", VV_Turn( mins, d == 2 ? 5 : d * 5, 0, 30 ) );
	if ( vv_in ) return;
	for ( i = 0; i < hum; i++ ) { CG_DrawPic( 452 + i % 2 * 86, 84 + i / 2 * 100, 76, 76, VV_Face( VV_Of( i ) ) ); VV_Text( 490 + i % 2 * 86, 162 + i / 2 * 100, va( "%d", i + 1 ), UI_CENTER | UI_SMALLFONT, vv_white ); }
	VV_Foot( pads < 4 ? "start on another controller joins at any time" : "who fights as whom is in the settings" ); }
// ---- settings
static void VV_Buttons( void ) {
	static const char *b[][2] = { { "left stick", "run" }, { "right stick", "look" }, { "right trigger", "fire" }, { "left trigger or A", "jump, swim up" }, { "B", "crouch, swim down" }, { "LB, RB", "weapon before, next" }, { "cross up", "rockets" }, { "cross right", "rail gun" }, { "cross down", "lightning" }, { "cross left", "shotgun" }, { "X", "use what you carry" }, { "Y, held", "look closer" }, { "back, held", "the scores" }, { "press right stick", "look straight ahead" }, { "start", "halt, or join" } };
	int i; if ( vv_in ) { if ( vv_in == 2 ) VV_Back(); return; } VV_Behind( "oa_dm3" ); VV_Title( "What the buttons do" ); vv_n = 1;
	for ( i = 0; i < ARRAY_LEN( b ); i++ ) { UI_DrawProportionalString( 60, 74 + i * 24, b[i][0], UI_LEFT | UI_SMALLFONT | UI_DROPSHADOW, vv_gold ); UI_DrawProportionalString( 330, 74 + i * 24, b[i][1], UI_LEFT | UI_SMALLFONT | UI_DROPSHADOW, vv_white ); } VV_Foot( "B goes back" ); }
static void VV_Player( void ) {
	static const char *col[] = { "red", "green", "yellow", "blue", "cyan", "magenta", "white" }; int f = VV_Of( vv_plr ), look, c, d; char pl[32]; Com_sprintf( pl, sizeof pl, "Player %d", vv_plr + 1 );
	look = (int)Com_Clamp( 1, 10, VV_Int( VV_P( "vv_look" ) ) ); c = (int)Com_Clamp( 1, 7, VV_Int( VV_P( "color1" ) ) );
	if ( !vv_in ) { VV_Behind( "oa_minia" ); VV_Title( pl ); }
	vv_y = 84; d = VV_Row( "fighter", vv_fighters[f].name ); if ( d ) { const char *m = vv_fighters[VV_Turn( f, d == 2 ? 1 : d, 0, FIGHTERS - 1 )].model; trap_Cvar_Set( VV_P( "model" ), m ); trap_Cvar_Set( VV_P( "headmodel" ), m ); trap_Cvar_Set( VV_P( "team_model" ), m ); trap_Cvar_Set( VV_P( "team_headmodel" ), m ); }
	d = VV_Row( "looks round", va( "%d of 10", look ) ); if ( d ) trap_Cvar_SetValue( VV_P( "vv_look" ), VV_Turn( look, d == 2 ? 1 : d, 1, 10 ) );
	d = VV_Row( "stick up looks", VV_Int( VV_P( "vv_over" ) ) ? "down" : "up" ); if ( d ) trap_Cvar_SetValue( VV_P( "vv_over" ), !VV_Int( VV_P( "vv_over" ) ) );
	d = VV_Row( "help with aiming", VV_Int( VV_P( "vv_help" ) ) ? "yes" : "no" ); if ( d ) trap_Cvar_SetValue( VV_P( "vv_help" ), !VV_Int( VV_P( "vv_help" ) ) );
	d = VV_Row( "changes weapon", VV_Int( VV_P( "cg_autoswitch" ) ) ? "when found" : "by hand" ); if ( d ) trap_Cvar_SetValue( VV_P( "cg_autoswitch" ), !VV_Int( VV_P( "cg_autoswitch" ) ) );
	d = VV_Row( "trail of the rail gun", col[c - 1] ); if ( d ) { c = VV_Turn( c, d == 2 ? 1 : d, 1, 7 ); trap_Cvar_SetValue( VV_P( "color1" ), c ); trap_Cvar_SetValue( VV_P( "color2" ), c % 7 + 1 ); }
	if ( vv_in ) return;
	VV_Model( f, 400, 60, 240, 380 ); VV_Foot( "B goes back" ); }
static int VV_Share( const char *label, const char *cv, float most ) { int v = (int)( trap_Cvar_VariableValue( cv ) / most * 10 + .5f ), d = VV_Row( label, v ? va( "%d of 10", v ) : "off" ); if ( d ) trap_Cvar_SetValue( cv, VV_Turn( v, d == 2 ? 1 : d, 0, 10 ) * most / 10 ); return d; }
static void VV_Settings( void ) {
	int i, d, v; if ( !vv_in ) { VV_Behind( "am_galmevish2" ); VV_Title( "Settings" ); }
	vv_y = 84; for ( i = 0; i < 4; i++ ) { d = VV_Row( va( "player %d", i + 1 ), vv_fighters[VV_Of( i )].name ); if ( d ) { vv_plr = i; vv_shown[0] = 0; VV_Go( VV_Player ); return; } }
	VV_Share( "sounds", "s_volume", 1 ); VV_Share( "music", "s_musicvolume", .5f );
	v = VV_Int( "cg_splitviewVertical" ); d = VV_Row( "screen for two", v ? "side by side" : "top and bottom" ); if ( d ) trap_Cvar_SetValue( "cg_splitviewVertical", !v );
	v = VV_Int( "com_blood" ); d = VV_Row( "blood", v ? "yes" : "no" ); if ( d ) { trap_Cvar_SetValue( "com_blood", !v ); trap_Cvar_SetValue( "cg_gibs", !v ); }
	if ( VV_Row( "what the buttons do", NULL ) == 2 ) { VV_Go( VV_Buttons ); return; }
	VV_Foot( "B goes back" ); }
// ---- the first page, and the one of a halt
static void VV_Leave( void ) { trap_Cmd_ExecuteText( EXEC_APPEND, "quit\n" ); }
static void VV_Main( void ) {
	static const char *shots[] = { "oa_minia", "am_lavaarena", "oa_dm3", "suspended", "oa_thor", "am_galmevish2" };
	if ( !vv_in ) { VV_Behind( shots[uis.realtime / 9000 % ARRAY_LEN( shots )] ); VV_Logo(); }
	vv_y = 190; if ( VV_Row( "tournament", NULL ) == 2 ) { trap_Cvar_SetValue( "ui_spSelection", UI_GetCurrentGame() ); VV_Go( VV_Tournament ); return; }
	if ( VV_Row( "a fight of your own", NULL ) == 2 ) { VV_Go( VV_Fight ); return; }
	if ( VV_Row( "settings", NULL ) == 2 ) { VV_Go( VV_Settings ); return; }
	if ( VV_Row( "what the buttons do", NULL ) == 2 ) { VV_Go( VV_Buttons ); return; }
	if ( VV_Row( "leave", NULL ) == 2 ) { VV_Leave(); return; }
	VV_Foot( "OpenArena 0.8.8 on the Spearmint engine: free software, GPL" ); }
static void VV_Halt( void ) {
	int gt = VV_Int( "g_gametype" ), who = vv_who; if ( !vv_in ) { CG_SetScreenPlacement( PLACE_STRETCH, PLACE_STRETCH ); VV_Fill( 0, 0, 640, 480, .02f, .03f, .07f, .62f ); CG_PopScreenPlacement(); VV_Title( "Halt" ); VV_Text( 616, 34, va( "player %d", who + 1 ), UI_RIGHT | UI_SMALLFONT, vv_gold ); }
	vv_y = 100; if ( VV_Row( "go on", NULL ) == 2 ) { UI_ForceMenuOff(); return; }
	if ( gt >= GT_TEAM && VV_Row( "change sides", NULL ) == 2 ) { int n = cg.snap ? cg.snap->playerNums[who] : -1; const char *t = n >= 0 && cgs.playerinfo[n].team == TEAM_RED ? "blue" : "red"; UI_ForceMenuOff(); trap_Cmd_ExecuteText( EXEC_APPEND, va( "cmd %s %s\n", Com_LocalPlayerCvarName( who, "team" ), t ) ); return; }
	if ( who && VV_Row( "step out of the fight", NULL ) == 2 ) { UI_ForceMenuOff(); trap_Cmd_ExecuteText( EXEC_APPEND, va( "%ddropout\n", who + 1 ) ); return; }
	if ( VV_Row( "begin again", NULL ) == 2 ) { UI_ForceMenuOff(); trap_Cmd_ExecuteText( EXEC_APPEND, "map_restart 0\n" ); return; }
	if ( gt != GT_SINGLE_PLAYER && VV_Row( "another fight", NULL ) == 2 ) { VV_Go( VV_Fight ); return; }
	if ( VV_Row( "settings", NULL ) == 2 ) { VV_Go( VV_Settings ); return; }
	if ( VV_Row( "leave the fight", NULL ) == 2 ) { UI_ForceMenuOff(); trap_Cmd_ExecuteText( EXEC_APPEND, "disconnect\n" ); return; }
	VV_Foot( "the fight stands still" ); }
// ---- buttons, and the drawing
static int VV_Press( int key, qboolean again ) {      // what a button does here; 0: nothing, 1: moved, 2: chosen, 3: back
	static const int first[] = { K_FIRST_JOY, K_FIRST_2JOY, K_FIRST_3JOY, K_FIRST_4JOY }; int p, k = key, d = 0; void (*was)( void ) = vv_page;
	for ( p = 0; p < 4; p++ ) if ( key >= first[p] && key <= first[p] + K_LAST_JOY - K_FIRST_JOY ) { k = K_FIRST_JOY + key - first[p]; break; }
	switch ( k ) {
	case K_JOY_DPAD_UP: case K_JOY_LEFTSTICK_UP: case K_UPARROW: if ( vv_n ) vv_sel = ( vv_sel + vv_n - 1 ) % vv_n; break;
	case K_JOY_DPAD_DOWN: case K_JOY_LEFTSTICK_DOWN: case K_DOWNARROW: if ( vv_n ) vv_sel = ( vv_sel + 1 ) % vv_n; break;
	case K_JOY_DPAD_LEFT: case K_JOY_LEFTSTICK_LEFT: case K_LEFTARROW: d = -1; break;
	case K_JOY_DPAD_RIGHT: case K_JOY_LEFTSTICK_RIGHT: case K_RIGHTARROW: d = 1; break;
	case K_JOY_A: case K_ENTER: if ( again ) return 0; d = 2; break;
	case K_JOY_B: case K_ESCAPE: if ( again || vv_page == VV_After ) return 0; if ( !VV_Back() ) { if ( cg.connected ) UI_ForceMenuOff(); else return 0; } return 3;
	default: return 0; }
	if ( !again ) { vv_held = key; vv_next = uis.realtime + 420; }
	if ( d ) { vv_in = d; vv_n = 0; vv_page(); vv_in = 0; if ( uis.activemenu != &vv_menu ) return 2; if ( vv_page == was ) { vv_in = 3; vv_n = 0; vv_page(); vv_in = 0; if ( vv_sel >= vv_n ) vv_sel = vv_n - 1; } }
	return d == 2 ? 2 : 1; }
static sfxHandle_t VV_MenuKey( int key ) { switch ( VV_Press( key, qfalse ) ) { case 1: return menu_move_sound; case 2: return menu_in_sound; case 3: return menu_out_sound; } return menu_null_sound; }
static void VV_MenuDraw( void ) {
	if ( vv_held && uis.realtime > vv_next ) { if ( trap_Key_IsDown( vv_held ) ) { if ( VV_Press( vv_held, qtrue ) ) trap_S_StartLocalSound( menu_move_sound, CHAN_LOCAL_SOUND ); vv_next = uis.realtime + 110; if ( uis.activemenu != &vv_menu ) return; } else vv_held = 0; }
	vv_menu.fullscreen = vv_page != VV_Halt && vv_page != VV_After; vv_n = 0; vv_page(); if ( vv_sel >= vv_n && vv_n ) vv_sel = vv_n - 1; }
static void VV_Open( void (*page)( void ) ) { vv_menu.draw = VV_MenuDraw; vv_menu.key = VV_MenuKey; vv_menu.fullscreen = page != VV_Halt && page != VV_After; vv_page = page; vv_deep = vv_sel = vv_held = 0; uis.menusp = 0; UI_PushMenu( &vv_menu ); }
void UI_MainMenu( void ) {
	char e[1024]; CG_KillServer(); MainMenu_Cache(); trap_Cvar_VariableStringBuffer( "com_errorMessage", e, sizeof e ); if ( e[0] ) { Com_Printf( "%s\n", e ); trap_Cvar_Set( "com_errorMessage", "" ); }
	VV_Open( VV_Main ); trap_S_StopBackgroundTrack(); trap_S_StartBackgroundTrack( "music/oa01.ogg", "", 1.0f, 1.0f ); }
void UI_After( int level, int rank ) { vv_level = level; vv_rank = rank; VV_Open( VV_After ); }
void UI_InGameMenu( void ) { VV_Open( VV_Halt ); }
void UI_InGame_By( int who ) { vv_who = who; }
void UI_SPLevelMenu( void ) { UI_MainMenu(); VV_Go( VV_Tournament ); }
void UI_SPLevelMenu_f( void ) { UI_SPLevelMenu(); }
