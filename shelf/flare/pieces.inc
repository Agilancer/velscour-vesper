// pieces.inc: a picture wider or higher than 2048 is kept in pieces: a Raspberry Pi 3 takes no greater ones. Three of Flare's are. In src/SDLHardwareRenderDevice.cpp; what is air in a piece is left out
struct Piece { SDL_Rect at; SDL_Texture *tex; };
struct Pieces { int w, h; std::vector<Piece> of; };
static Pieces *pieces_of(SDL_Renderer *r, SDL_Surface *s0) {
	SDL_Surface *s = SDL_ConvertSurfaceFormat(s0, SDL_PIXELFORMAT_RGBA32, 0); if (!s) return NULL; Pieces *p = new Pieces; p->w = s->w; p->h = s->h; const int T = 1024;
	for (int Y = 0; Y < s->h; Y += T) for (int X = 0; X < s->w; X += T) {
		int x0 = T, y0 = T, x1 = -1, y1 = -1; for (int y = 0; y < SDL_min(T, s->h - Y); y++) { const Uint8 *l = static_cast<Uint8 *>(s->pixels) + (Y + y) * s->pitch + X * 4; for (int x = 0; x < SDL_min(T, s->w - X); x++) if (l[x * 4 + 3]) x0 = SDL_min(x0, x), x1 = SDL_max(x1, x), y0 = SDL_min(y0, y), y1 = y; }
		if (x1 < 0) continue; Piece q; q.at.x = X + x0; q.at.y = Y + y0; q.at.w = x1 - x0 + 1; q.at.h = y1 - y0 + 1; q.tex = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, q.at.w, q.at.h); if (!q.tex) continue;
		SDL_UpdateTexture(q.tex, NULL, static_cast<Uint8 *>(s->pixels) + q.at.y * s->pitch + q.at.x * 4, s->pitch); p->of.push_back(q);
	}
	SDL_FreeSurface(s); return p;
}
static void pieces_go(Pieces *p) { for (size_t i = 0; i < p->of.size(); i++) SDL_DestroyTexture(p->of[i].tex); delete p; }
static void take(SDLHardwareImage *im, SDL_Surface *s) { if (!s) return; if (s->w > 2048 || s->h > 2048) im->pieces = pieces_of(im->renderer, s); else im->surface = SDL_CreateTextureFromSurface(im->renderer, s); SDL_FreeSurface(s); }
// draws a part of any picture: `to` is as large as `from` wherever a great one is drawn
static int copy(SDL_Renderer *r, SDLHardwareImage *im, const SDL_Rect *from, const SDL_Rect *to, SDL_BlendMode mode, const Color &c, Uint8 a) {
	if (!im->pieces) { SDL_SetTextureBlendMode(im->surface, mode); SDL_SetTextureColorMod(im->surface, c.r, c.g, c.b); SDL_SetTextureAlphaMod(im->surface, a); return SDL_RenderCopy(r, im->surface, from, to); }
	for (size_t i = 0; i < im->pieces->of.size(); i++) { Piece &q = im->pieces->of[i]; SDL_Rect b; if (!SDL_IntersectRect(&q.at, from, &b)) continue; SDL_Rect u = {b.x - q.at.x, b.y - q.at.y, b.w, b.h}, v = {to->x + b.x - from->x, to->y + b.y - from->y, b.w, b.h};
		SDL_SetTextureBlendMode(q.tex, mode); SDL_SetTextureColorMod(q.tex, c.r, c.g, c.b); SDL_SetTextureAlphaMod(q.tex, a); if (SDL_RenderCopy(r, q.tex, &u, &v)) return -1; }
	return 0;
}
