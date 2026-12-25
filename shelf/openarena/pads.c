// the console's pads, one to a player (instead of the engine's own reading of joysticks, which looks for them once, as it starts): the first pad is player one's, whenever it comes
static SDL_GameController *vv_pad[CL_MAX_SPLITVIEW];
static struct { qboolean down[SDL_CONTROLLER_BUTTON_DPAD_RIGHT + 1]; int axis[SDL_CONTROLLER_AXIS_MAX]; } vv_was[CL_MAX_SPLITVIEW];
static void IN_InitJoystick( void ) {
	static const int B[] = { K_JOY_A, K_JOY_B, K_JOY_X, K_JOY_Y, K_JOY_BACK, K_JOY_GUIDE, K_JOY_START, K_JOY_LEFTSTICK, K_JOY_RIGHTSTICK, K_JOY_LEFTSHOULDER, K_JOY_RIGHTSHOULDER, K_JOY_DPAD_UP, K_JOY_DPAD_DOWN, K_JOY_DPAD_LEFT, K_JOY_DPAD_RIGHT };
	static const int A[][2] = { { K_JOY_LEFTSTICK_LEFT, K_JOY_LEFTSTICK_RIGHT }, { K_JOY_LEFTSTICK_UP, K_JOY_LEFTSTICK_DOWN }, { K_JOY_RIGHTSTICK_LEFT, K_JOY_RIGHTSTICK_RIGHT }, { K_JOY_RIGHTSTICK_UP, K_JOY_RIGHTSTICK_DOWN }, { -1, K_JOY_LEFTTRIGGER }, { -1, K_JOY_RIGHTTRIGGER } };
	static qboolean done; int i, k; joyevent_t e;
	SDL_InitSubSystem( SDL_INIT_GAMECONTROLLER );
	if ( done ) return;
	done = qtrue;
	for ( i = 0; i < CL_MAX_SPLITVIEW; i++ ) {
		CL_OpenJoystickRemap( i, va( "pad %d", i + 1 ), va( "pad%d", i + 1 ) );
		for ( k = 0; k < ARRAY_LEN( B ); k++ ) { memset( &e, 0, sizeof e ); e.type = JOYEVENT_BUTTON; e.value.button = k; CL_SetKeyForJoyEvent( i, &e, B[k] ); }
		for ( k = 0; k < ARRAY_LEN( A ) * 2; k++ ) if ( A[k / 2][k % 2] != -1 ) { memset( &e, 0, sizeof e ); e.type = JOYEVENT_AXIS; e.value.axis.num = k / 2; e.value.axis.sign = k % 2 ? 1 : -1; CL_SetKeyForJoyEvent( i, &e, A[k / 2][k % 2] ); }
	}
}
static void IN_ShutdownJoystick( void ) { }
static void IN_JoyMove( void ) {
	int i, k;
	{ static int pads = -1; if ( pads != SDL_NumJoysticks() ) { pads = SDL_NumJoysticks(); Cvar_SetValue( "vv_pads", pads ); } }
	SDL_GameControllerUpdate();
	for ( i = 0; i < CL_MAX_SPLITVIEW; i++ ) {
		if ( vv_pad[i] && !SDL_GameControllerGetAttached( vv_pad[i] ) ) { SDL_GameControllerClose( vv_pad[i] ); vv_pad[i] = NULL; }
		if ( !vv_pad[i] && i < SDL_NumJoysticks() ) vv_pad[i] = SDL_GameControllerOpen( i );
		for ( k = 0; k < ARRAY_LEN( vv_was[i].down ); k++ ) {
			qboolean d = vv_pad[i] && SDL_GameControllerGetButton( vv_pad[i], k );
			if ( d != vv_was[i].down[k] ) { vv_was[i].down[k] = d; Com_QueueEvent( in_eventTime, SE_JOYSTICK_BUTTON + i, k, d, 0, NULL ); }
		}
		for ( k = 0; k < ARRAY_LEN( vv_was[i].axis ); k++ ) {
			int v = vv_pad[i] ? SDL_GameControllerGetAxis( vv_pad[i], k ) : 0;
			if ( abs( v ) < 32767 * ( k >= SDL_CONTROLLER_AXIS_TRIGGERLEFT ? .25f : in_joystickThreshold[i]->value ) ) v = 0;
			if ( v != vv_was[i].axis[k] ) { vv_was[i].axis[k] = v; Com_QueueEvent( in_eventTime, SE_JOYSTICK_AXIS + i, k, v, 0, NULL ); }
		}
	}
}
