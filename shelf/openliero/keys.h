// each worm: the stick or the cross walks and aims, A jumps (and says yes), X or the right trigger fires, B throws the ninja rope, Y digs, a shoulder held with left or right changes the weapon; START is the menu
#define ALSO
#define S(k) SDL_SCANCODE_##k
static const SDL_Scancode keys[][16] = {{S(LALT), S(LSHIFT), S(LCTRL), S(V), S(ESCAPE), S(V), S(ESCAPE), 0, 0, S(LSHIFT), S(LSHIFT), S(R), S(F), S(D), S(G), S(LCTRL)}, {S(U), S(P), S(O), S(N), S(ESCAPE), S(N), S(ESCAPE), 0, 0, S(P), S(P), S(I), S(K), S(J), S(L), S(O)}},
  also[][16] = {{S(RETURN), S(LALT), 0, 0, 0, 0, 0, 0, 0, 0, 0, S(UP), S(DOWN), S(LEFT), S(RIGHT)}, {S(RETURN), S(U), 0, 0, 0, 0, 0, 0, 0, 0, 0, S(UP), S(DOWN), S(LEFT), S(RIGHT)}};
