/* vv.h: what a console needs of LBreakoutHD (vv.cpp) */
#ifndef VV_H
#define VV_H
#define PACKAGE "lbreakouthd"
#define PACKAGE_NAME "LBreakoutHD"
#define PACKAGE_VERSION "1.1.6"
#define ENABLE_NLS 0
#define DATADIR "."
#define SRC_DIR "."
#define CONFIGDIR ".lbreakouthd"
#define CONFIG_DIR_NAME CONFIGDIR
#define HISCOREDIR "/nowhere"
#ifdef __cplusplus
extern "C" unsigned vv_chance(void);
#include <SDL2/SDL.h>
#include <functional>
#include <string>
enum { VV_START = SDL_SCANCODE_PAUSE, VV_BACK = SDL_SCANCODE_AC_BACK };
struct VvPlay { double steer = 0; int left = 0, right = 0, turbo = 0, lfire = 0, rfire = 0, fast = 0, recall = 0, warp = 0; };
int vv_poll(SDL_Event *e);                      // the next event of this picture: a button of any pad comes as a key (A Return, B Escape, X Backspace, START and BACK as above, LB and RB a page up and down, the cross and the stick as arrows, again and again while they are held)
void vv_let_go();                               // what is held now counts only once it has been let go
VvPlay vv_play(int player, int players);        // how the paddle is played: by this player's own pad if there are enough, else by any
bool vv_gone();                                 // has a pad gone away since this was asked last?
void vv_kept(const std::string &file);          // file + ".new" is whole: it takes the other's place
std::string vv_name(const std::string &set);    // a level set's name as it is shown
extern std::function<void()> vv_scene;          // draws what is on the screen
extern std::function<void()> vv_last;           // called before a level that is over is cleared away
#else
extern unsigned vv_chance(void);
#endif
#endif
