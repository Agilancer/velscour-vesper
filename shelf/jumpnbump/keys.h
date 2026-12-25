// the four rabbits: the stick or the cross runs, A jumps (up does too), BACK leaves
#define K(l, r, j) {j, 0, 0, 0, SDL_SCANCODE_ESCAPE, 0, 0, 0, 0, 0, 0, j, 0, l, r}
static const SDL_Scancode keys[][16] = {K(SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT, SDL_SCANCODE_UP), K(SDL_SCANCODE_A, SDL_SCANCODE_D, SDL_SCANCODE_W), K(SDL_SCANCODE_J, SDL_SCANCODE_L, SDL_SCANCODE_I), K(SDL_SCANCODE_KP_4, SDL_SCANCODE_KP_6, SDL_SCANCODE_KP_8)};
