# Mu-cade: D, drawn with old OpenGL (OLDGL); what falls and is pushed is worked out by ODE (BSD), linked in, in singles
. "$R/shelf/abagames/aba.sh"; src M-HT/mucade 2d05364106233b0303066658f738d5bd2c8a5268; ours; wide; G=sources/src/abagames/mcd; U=sources/src/abagames/util; home $G/prefmanager.d PREF_FILE_NAME; home $G/replay.d 'dir ~ "/" ~ fileName'
get "$W/ode" odedevs/ode dfb68c622743be9029adb0b82ef8e595785854b3
cmake -S "$W/ode" -B "$W/ode/b" -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_FLAGS="$CPU" -DCMAKE_CXX_FLAGS="$CPU" -DBUILD_SHARED_LIBS=OFF -DODE_DOUBLE_PRECISION=OFF -DODE_NO_TRIMESH=ON -DODE_WITH_OPCODE=OFF -DODE_NO_BUILTIN_THREADING_IMPL=ON -DODE_NO_THREADING_INTF=ON -DODE_WITH_DEMOS=OFF -DODE_WITH_TESTS=OFF; cmake --build "$W/ode/b" -j "$J"
licence "$W/ode/LICENSE-BSD"; mv "$O/licences/LICENSE-BSD" "$O/licences/ODE.txt"; EXTRA=$(find "$W/ode/b" -name 'libode*.a'); export EXTRA
# it knew the ODE of 2006: what has changed its shape since, and that it wants to be started
C=sources/import/ode; swap $C/contact.d '  dContactSlip1		= 0x080,
  dContactSlip2		= 0x100,' '  dContactMotionN	= 0x080,
  dContactSlip1		= 0x100,
  dContactSlip2		= 0x200,'
swap $C/contact.d '  dContactApprox1	= 0x3000' '  dContactApprox1	= 0x7000'
swap $C/contact.d '  dReal mu2;
  dReal bounce;' '  dReal mu2;
  dReal rho, rho2, rhoN;
  dReal bounce;'
swap $C/contact.d '  dReal motion1,motion2;
  dReal slip1,slip2;' '  dReal motion1,motion2,motionN;
  dReal slip1,slip2;
  dReal inward_force_limit;'
swap $C/contact.d '  dGeomID g1,g2;' '  dGeomID g1,g2;
  int side1,side2;'
swap $C/collision.d 'void dCloseODE();' 'void dCloseODE(); void dInitODE();'; swap $U/ode/world.d '    world = dWorldCreate();' '    dInitODE(); world = dWorldCreate();'
# both sticks, as they are on our pads
P=$U/sdl/twinstickpad.d; swap $P 'private import bindbc.sdl;' 'private import bindbc.sdl;
private import own;'
swap $P '    if (stick) {
      state.left.x = adjustAxis(SDL_JoystickGetAxis(stick, 0));
      state.left.y = -adjustAxis(SDL_JoystickGetAxis(stick, 1));' '    {
      state.left.x = adjustAxis(aba_axis(0, 0)); state.left.y = -adjustAxis(aba_axis(0, 1));'
swap $P '        if (enableAxis5)
          rx = SDL_JoystickGetAxis(stick, 4);
        else
          rx = SDL_JoystickGetAxis(stick, 2);
        ry = SDL_JoystickGetAxis(stick, 3);' '        rx = aba_axis(0, 2); ry = aba_axis(0, 3);'
swap $P '    } else {
      state.left.x = state.left.y = state.right.x = state.right.y = 0;
    }' '    }'
# BACK stops the game first, and gives it up only then
swap $G/gamemanager.d '        if (state == GameState.IN_GAME)
          startTitle();' '        if (state == GameState.IN_GAME && !_isGameOver && !paused) { paused = true; pauseCnt = 0; }
        else if (state == GameState.IN_GAME)
          startTitle();'
swap $G/gamemanager.d '          Letter.drawString("PAUSE", 290, 420, 7);' '          Letter.drawString("PAUSE", 290, 420, 7);
        Letter.drawString("A OR RIGHT STICK FIRES   B CUTS THE TAIL OFF", 122, 360, 5); Letter.drawString("START GO ON   BACK GIVE UP", 205, 385, 5);'
swap $G/title.d '      Letter.drawString("PUSH SHOT BUTTON TO START", 200, 430, 5);' '      Letter.drawString("PRESS A TO START", 246, 430, 5);'
OLDGL=1 DMORE=-fversion=dSINGLE aba mucade bulletml; mv images sounds barrage "$O/"
