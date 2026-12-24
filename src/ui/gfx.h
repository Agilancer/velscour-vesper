// Drawing. A batch of quads over OpenGL ES 2, which every Pi has: boxes (rounded, soft, ruled), pictures and letters.
// All in the console's own measure, 1080 units from top to bottom whatever the screen; colours are 0xRRGGBBAA.
#ifndef VV_GFX_H
#define VV_GFX_H
#include <stdbool.h>
#include <stdint.h>
typedef uint32_t Col;
typedef struct { unsigned id; int w, h; } Tex;
enum { F_TITLE, F_TEXT, F_BOLD, F_N };
enum { LEFT, CENTER, RIGHT };
extern float SW;                                        // how wide the screen is, in those units (1920 on a 16:9 one)

extern const char *gfx_dir, *gfx_fonts[F_N];            // where its fonts and pictures are (the console's own, unless a game says otherwise)
bool gfx_init(void);                                    // with a GL context made current
void gfx_begin(int pw, int ph, bool see_through);       // a frame of pw x ph real pixels
void gfx_end(void);
void gfx_sky(float t, const float tint[3], float a);    // the violet of the case's deck, a little mist over it, an ember at its foot (drawn small, then spread)

void push(void); void pop(void);                        // the drawing's place, slant and strength
void move(float x, float y); void zoom(float s, float cx, float cy); void turn(float angle, float cx, float cy); void slant(float k, float cx); void lean(float k, float cy); void fade(float a); void squash(float sx, float sy, float cx, float cy);
void clip(float x, float y, float w, float h); void unclip(void);

Col mix(Col a, Col b, float t); Col alpha(Col c, float a);
void box(float x, float y, float w, float h, float r, Col c);
void box2(float x, float y, float w, float h, float r, Col top, Col bottom);
void rule(float x, float y, float w, float h, float r, float thick, Col c);    // its outline
void soft(float x, float y, float w, float h, float r, float spread, Col c);   // a shadow or a glow round it; a glow's alpha may be 0 (it then only adds light)
void soft2(float x, float y, float w, float h, float r, float spread, Col top, Col bottom);
Col glow(Col c, float a);
Tex tex_load(const char *path); void tex_free(Tex *t);  // PNG or JPEG; halved until it is no more than 1024 on a side
Tex tex_load_full(const char *path);                    // as it is (2048 is the most an old Pi's chip takes)
void pic(const Tex *t, float x, float y, float w, float h, float r, Col tint);
void pic_fill(const Tex *t, float x, float y, float w, float h, float r, Col tint);   // cut to fill the place, its shape kept
void pic_part(const Tex *t, float x, float y, float w, float h, float u0, float v0, float u1, float v1, Col tint);
void moon(float cx, float cy, float r, float dx, float mr, float spread, Col rim);      // over a round picture of radius r: a black disc of radius mr standing dx to its right, and the light round that disc's edge
Tex tex_from(int w, int h, const void *rgba);           // made here, its colours already multiplied by its alpha
void quad4(const Tex *t, const float xy[8], const float uv[8], const Col c[4]);         // four corners anywhere, a colour each: upper left, upper right, lower left, lower right
bool gfx_bake(Tex *t, void (*draw)(void *), void *u);   // draws a whole screen into a picture once, to be laid down in one piece from then on
void icon(int which, float x, float y, float size, Col c);
float text(int font, float size, float x, float y, int align, Col c, const char *s);  // y: the line it stands on; returns its width
float text2(int font, float size, float x, float y, int align, Col top, Col bottom, const char *s);
void text_arc(int font, float size, float cx, float cy, float r, Col c, const char *s);     // under a circle, following it, its middle at the foot
float textw(int font, float size, const char *s);
extern float track;                                     // letters set apart by this much of their size
void text_fit(int font, float size, float x, float y, float w, int align, Col c, const char *s);     // cut short with ... where it would run past w
int text_wrap(int font, float size, float x, float y, float w, float lead, int align, Col c, const char *s);   // returns the lines it took
#endif
