// A desktop's own windows (a question, a file to choose), which there are none of here: a message goes to the journal, and a question is a yes
#include <allegro5/allegro.h>
#include <allegro5/allegro_native_dialog.h>
#include <stdio.h>
bool al_init_native_dialog_addon(void) { return true; }
bool al_is_native_dialog_addon_initialized(void) { return true; }
int al_show_native_message_box(ALLEGRO_DISPLAY *d, const char *title, const char *heading, const char *text, const char *buttons, int flags) { (void)d; (void)heading; (void)buttons; (void)flags; fprintf(stderr, "%s: %s\n", title, text); return 1; }
void al_append_native_text_log(ALLEGRO_TEXTLOG *l, const char *format, ...) { (void)l; (void)format; }
ALLEGRO_TEXTLOG *al_open_native_text_log(const char *title, int flags) { (void)title; (void)flags; return NULL; }
void al_close_native_text_log(ALLEGRO_TEXTLOG *l) { (void)l; }
ALLEGRO_EVENT_SOURCE *al_get_native_text_log_event_source(ALLEGRO_TEXTLOG *l) { (void)l; return NULL; }
ALLEGRO_FILECHOOSER *al_create_native_file_dialog(const char *path, const char *title, const char *patterns, int mode) { (void)path; (void)title; (void)patterns; (void)mode; return NULL; }
bool al_show_native_file_dialog(ALLEGRO_DISPLAY *d, ALLEGRO_FILECHOOSER *c) { (void)d; (void)c; return false; }
int al_get_native_file_dialog_count(const ALLEGRO_FILECHOOSER *c) { (void)c; return 0; }
const char *al_get_native_file_dialog_path(const ALLEGRO_FILECHOOSER *c, size_t i) { (void)c; (void)i; return NULL; }
void al_destroy_native_file_dialog(ALLEGRO_FILECHOOSER *c) { (void)c; }
