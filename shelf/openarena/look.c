// looking round with a stick (part of cgame/cg_input.c): how far it is pushed says how fast, slowly near its middle; "vv_look" is the speed at its rim, "vv_over" turns up and down over, "vv_help" is a hand with aiming:
// over one who can be hit the turning slows down, and follows a little, as long as a stick is moved
static vmCvar_t vv_look[MAX_SPLITVIEW], vv_over[MAX_SPLITVIEW], vv_help[MAX_SPLITVIEW];
static float VV_Aim( localPlayer_t *player, int lp, vec3_t off ) {
	playerState_t *ps = &player->predictedPlayerState; vec3_t eye, fwd, to, at, a; trace_t tr; float best = 0, d, l, cone; int i; VectorClear( off );
	if ( !cg.snap || cg.snap->playerNums[lp] == -1 || ps->pm_type != PM_NORMAL || ps->stats[STAT_HEALTH] <= 0 ) return 1;
	VectorCopy( ps->origin, eye ); eye[2] += ps->viewheight; AngleVectors( ps->viewangles, fwd, NULL, NULL );
	for ( i = 0; i < MAX_CLIENTS; i++ ) {
		centity_t *c = &cg_entities[i]; if ( !c->currentValid || c->currentState.eType != ET_PLAYER || i == ps->playerNum || c->currentState.eFlags & EF_DEAD || c->currentState.powerups & ( 1 << PW_INVIS ) ) continue;
		if ( cgs.gametype >= GT_TEAM && cgs.playerinfo[i].team == cgs.playerinfo[ps->playerNum].team ) continue;
		VectorCopy( c->lerpOrigin, at ); at[2] += 6; VectorSubtract( at, eye, to ); l = VectorNormalize( to ); if ( l < 32 || l > 2400 ) continue;
		d = DotProduct( to, fwd ); cone = cos( DEG2RAD( 2.2f ) + atan( 34 / l ) ); if ( d < cone || d <= best ) continue;
		CG_Trace( &tr, eye, NULL, NULL, at, ps->playerNum, CONTENTS_SOLID ); if ( tr.fraction < 1 ) continue;
		best = d; vectoangles( to, a ); off[YAW] = AngleSubtract( a[YAW], ps->viewangles[YAW] ); off[PITCH] = AngleSubtract( a[PITCH], ps->viewangles[PITCH] ); }
	return best > 0 ? .5f : 1; }
static float VV_Stick( localPlayer_t *player, kbutton_t *k ) { float dig, ana; CL_KeyStateSeparate( player, k, &dig, &ana ); return dig + pow( ana, 1.7f ); }
static void VV_Look( localPlayer_t *player, clientInput_t *ci, int lp, float secs ) {
	float rim = 50 + 26 * Com_Clamp( 1, 10, vv_look[lp].value ), x = VV_Stick( player, &ci->in_left ) - VV_Stick( player, &ci->in_right ), y = VV_Stick( player, &ci->in_lookdown ) - VV_Stick( player, &ci->in_lookup ), slow = 1; vec3_t off; qboolean run = ci->in_moveleft.active || ci->in_moveright.active || ci->in_forward.active || ci->in_back.active;
	if ( vv_over[lp].integer ) y = -y;
	if ( vv_help[lp].integer && ( x || y || run ) ) { slow = VV_Aim( player, lp, off ); if ( slow < 1 ) { float k = Com_Clamp( 0, .2f, 2.6f * secs ); player->viewangles[YAW] += off[YAW] * k; player->viewangles[PITCH] += off[PITCH] * k * .6f; } }
	if ( player->zoomed ) slow *= .45f;
	player->viewangles[YAW] += x * rim * slow * secs; player->viewangles[PITCH] += y * rim * .62f * slow * secs; }
static void VV_LookCvars( int i ) {
	trap_Cvar_Register( &vv_look[i], Com_LocalPlayerCvarName( i, "vv_look" ), "5", CVAR_ARCHIVE ); trap_Cvar_Register( &vv_over[i], Com_LocalPlayerCvarName( i, "vv_over" ), "0", CVAR_ARCHIVE ); trap_Cvar_Register( &vv_help[i], Com_LocalPlayerCvarName( i, "vv_help" ), "1", CVAR_ARCHIVE );
	if ( !i ) { static const char *d[][2] = { { "vv_game", "0" }, { "vv_humans", "4" }, { "vv_bots", "4" }, { "vv_side", "3" }, { "vv_skill", "2" }, { "vv_against", "0" }, { "vv_mins", "10" }, { "vv_frags", "15" }, { "vv_flags", "3" }, { "vv_map0", "oa_dm3" }, { "vv_map1", "oa_minia" }, { "vv_map2", "oa_dm5" }, { "vv_map3", "oa_ctf2" } }; int k; for ( k = 0; k < ARRAY_LEN( d ); k++ ) trap_Cvar_Register( NULL, d[k][0], d[k][1], CVAR_ARCHIVE ); } }
