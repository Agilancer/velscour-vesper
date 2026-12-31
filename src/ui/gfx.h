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
bool gfx_init(void); bool gfx_lame(void);                                    // with a GL context made current
void gfx_begin(int pw, int ph, bool see_through);       // a frame of pw x ph real pixels
void gfx_over(int pw, int ph);                          // the same, over what somebody else has drawn there with the chip in their own way
void gfx_end(void);
void gfx_sky(float t, const float tint[3], float a);    // the violet of the case's deck, a little mist over it, an ember at its foot (drawn small, then spread)

void push(void); void pop(void);                        // the drawing's place, slant and strength
void move(float x, float y); void zoom(float s, float cx, float cy); void turn(float angle, float cx, float cy); void slant(float k, float cx); void lean(float k, float cy); void fade(float a); void squash(float sx, float sy, float cx, float cy);
void clip(float x, float y, float w, float h); void unclip(void);

Col mix(Col a, Col b, float t); Col alpha(Col c, float a);
void box(float x, float y, float w, float h, float r, Col c);
void box2(float x, float y, float w, float h, float r, Col top, Col bottom);
void rule(float x, float y, float w, float h, float r, float thick, Col c);    // its outline
void rule2(float x, float y, float w, float h, float r, float thick, Col top, Col bottom);
void soft(float x, float y, float w, float h, float r, float spread, Col c);   // a shadow or a glow round it; a glow's alpha may be 0 (it then only adds light)
void soft2(float x, float y, float w, float h, float r, float spread, Col top, Col bottom);
Col glow(Col c, float a);
Tex tex_load(const char *path); void tex_free(Tex *t);  // PNG or JPEG; halved until it is no more than 1024 on a side
Tex tex_load_full(const char *path);                    // as it is (2048 is the most an old Pi's chip takes)
Tex tex_dots(const char *path);                         // the same, its pixels left square however large it is drawn
unsigned char *pic_dots(const char *path, int *w, int *h);                             // a picture's own dots, to be read (then freed)
void tex_ahead(const char *path, int most); bool tex_waiting(const char *path);        // read and unpacked meanwhile, on another core; the tex_load that follows then takes no time

// ---- the background, and what is made of light ----
float back_begin(int h, float tall, bool dots); void back_end(void);                   // what is drawn between the two is the background, `tall` units high, h pixels
void back_keep(void); void back_old(float a);                                          // the one there was, for a cross-fade
void back_lay(float blur, float head, float foot, float from, Col under);              // over the screen: 0 sharp to 1 frosted; how bright at its head and its foot, from where down it darkens, into what
void glass(float x, float y, float w, float h, float r, Col tint);                     // a pane over the background
void sun(float cx, float cy, float r, float t, float fire, float dusk);                // a black sun and its corona, over the whole canvas
void effect(int i, const char *program, const float u[12]);                             // a program of somebody else's (skies.c), the i-th of them, over the whole canvas; u: its A, B and D
void forged(const Tex *t, float x, float y, float w, float h, float ax, float ay, float line, float tail, float heat, float gold, Col c);   // a picture as metal: hot up to `line` along (ax, ay) from its middle
void iris(float cx, float cy, float r, float r0, float spread, Col rim);               // the canvas that was kept, its middle r0 wide grown to r, and there a hole
void light_dart(float x0, float y0, float x1, float y1, float w, Col c); void whirl(float cy, float r, float t, float wide, float k);    // a point of light on its way; a whirlpool of fire round a hole
typedef struct { float ring, force, width, bulge, part, light, flash, reach, t; } Film; void film_lay(float cx, float cy, Film f);      // the canvas with a wave going through it, and the light it throws
extern float back_zoom; void gfx_read(unsigned char *rgba, int w, int h);
void light_line(float cx, float cy, float w, float h, Col c);                              // a glow drawn out sideways
void pic(const Tex *t, float x, float y, float w, float h, float r, Col tint);
extern float fill_zoom, fill_x, fill_y;                 // pic_fill shows so much less of the picture, and that part of it: -1 to 1
void pic_fill(const Tex *t, float x, float y, float w, float h, float r, Col tint);   // cut to fill the place, its shape kept
void pic_part(const Tex *t, float x, float y, float w, float h, float u0, float v0, float u1, float v1, Col tint);
void pic_under(const Tex *t, float x, float y, float w, float h, float r, float part, Col top, Col bottom);      // as a floor shows it: the foot of the picture pic_fill cut for (w, h), upside down at (x, y), `part` of its height
void wash_of(const Tex *t); void wash(float x, float y, float w, float h, float r, float spread, float a);       // a picture's colours, kept small and blurred (made before the next frame); laid as light over a box and `spread` beyond it
void frost(float a);                                    // all that is on the screen so far goes out of focus by so much, and glass shows that from here on instead of the background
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
