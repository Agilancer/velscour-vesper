# Noiz2sa: C and C++; it draws its own 640 by 480, which stands in the middle of the screen, on paper of its own colour
. "$R/shelf/abagames/aba.sh"; src M-HT/noiz2sa 2253d9cee2026311a5af9e4eeba66707263b5d9e; cgame noiz2sa.c
swap src/screen.c '  if ( (renderer = SDL_CreateRenderer(' '  SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "linear");
  if ( (renderer = SDL_CreateRenderer('
swap src/attractmanager.c '    drawStringBuf(psChr, 92, LAYER_HEIGHT/3, 20, 2, 16*2-10, 16*1-1, buf, 0);
  }' '    drawStringBuf(psChr, 92, LAYER_HEIGHT/3, 20, 2, 16*2-10, 16*1-1, buf, 0);
  }
  drawStringBuf("A SHOT   B SLOW", 65, 230, 8, 2, 16*2-10, 16*1-1, buf, 0); drawStringBuf("START GO ON", 65, 262, 8, 2, 16*2-10, 16*1-1, buf, 0); drawStringBuf("BACK GIVE UP", 65, 290, 8, 2, 16*2-10, 16*1-1, buf, 0);'
swap src/screen.c '  SDL_RenderCopy(renderer, texture, NULL, NULL);' '  SDL_SetRenderDrawColor(renderer, color[0].r, color[0].g, color[0].b, 255); SDL_RenderClear(renderer);      // (its paper goes on to the edges)
  SDL_RenderCopy(renderer, texture, NULL, NULL);'
aba noiz2sa bulletml; mv images sounds zako middle boss "$O/"
