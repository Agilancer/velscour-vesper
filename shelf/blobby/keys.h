// each blob: the stick or the cross runs, A jumps (and says yes), B or START leaves
#define ALSO
#define S(k) SDL_SCANCODE_##k
#define K(l, r, j) {S(j), S(ESCAPE), S(j), 0, S(ESCAPE), 0, S(ESCAPE), 0, 0, 0, 0, S(j), 0, S(l), S(r)}
#define M {S(RETURN), 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, S(UP), S(DOWN), S(LEFT), S(RIGHT)}
static const SDL_Scancode keys[][16] = {K(A, D, W), K(J, L, I)}, also[][16] = {M, M};
