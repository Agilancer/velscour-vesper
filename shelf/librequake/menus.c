// LibreQuake's pages of settings on the console: only what means something with a pad in the hands. Laid into the engine's menu.c by build.sh, in place of its own two.
enum { OPT_KEYS, OPT_YAW, OPT_PITCH, OPT_INVERT, OPT_STICKS, OPT_AIM, OPT_RUN, OPT_LIGHT, OPT_SCALE, OPT_SOUND, OPT_MUSIC, OPT_RESET, OPTIONS_ITEMS };
int options_cursor;
extern cvar_t joy_sensitivity_yaw, joy_sensitivity_pitch, joy_invert, joy_swapmovelook, sv_aim, vv_size, vv_light;
#define SLIDER_RANGE 10
#define ROW(i) (38 + 12 * (i))

void M_Menu_Options_f(void) { IN_Deactivate(modestate == MS_WINDOWED); key_dest = key_menu; m_state = m_options; m_entersound = true; }

void M_DrawSlider(int x, int y, float range, float value, const char *format) {
  char t[8]; range = CLAMP(0, range, 1); M_DrawCharacter(x - 8, y, 128);
  for (int i = 0; i < SLIDER_RANGE; i++) M_DrawCharacter(x + i * 8, y, 129);
  M_DrawCharacter(x + SLIDER_RANGE * 8, y, 130); M_DrawCharacter(x + (SLIDER_RANGE - 1) * 8 * range, y, 131); q_snprintf(t, sizeof t, format, value); M_Print(x + (SLIDER_RANGE + 1) * 8, y, t);
}
void M_DrawCheckbox(int x, int y, int on) { M_Print(x, y, on ? "on" : "off"); }

static void vv_step(const char *name, float now, float by, float least, float most) { Cvar_SetValue(name, CLAMP(least, now + by, most)); }
static void vv_change(int d) {
  S_LocalSound("misc/menu3.wav");
  switch (options_cursor) {
    case OPT_YAW: vv_step("joy_sensitivity_yaw", joy_sensitivity_yaw.value, d * 20, 60, 480); break;
    case OPT_PITCH: vv_step("joy_sensitivity_pitch", joy_sensitivity_pitch.value, d * 10, 30, 300); break;
    case OPT_INVERT: Cvar_SetValue("joy_invert", !joy_invert.value); break;
    case OPT_STICKS: Cvar_SetValue("joy_swapmovelook", !joy_swapmovelook.value); break;
    case OPT_AIM: Cvar_SetValue("sv_aim", sv_aim.value < 1 ? 1 : .93f); break;
    case OPT_RUN: Cvar_SetValue("cl_alwaysrun", !cl_alwaysrun.value); break;
    case OPT_LIGHT: vv_step("vv_light", vv_light.value, -d * .07f, .3f, 1); break;
    case OPT_SCALE: vv_step("vv_size", vv_size.value, d * .05f, .4f, 1); break;
    case OPT_SOUND: vv_step("volume", sfxvolume.value, d * .1f, 0, 1); break;
    case OPT_MUSIC: vv_step("bgmvolume", bgmvolume.value, d * .1f, 0, 1); break;
  }
}

void M_Options_Draw(void) {
  static const char *n[] = { "Controls", "Turning speed", "Looking up and down", "Up is down", "Sticks swapped", "Help with aiming", "Always run", "Brightness", "Size of the writing", "Sounds", "Music", "All as it was" };
  qpic_t *p = Draw_CachePic("gfx/p_option.lmp"); M_DrawTransPic(16, 4, Draw_CachePic("gfx/qplaque.lmp")); M_DrawPic((320 - p->width) / 2, 4, p);
  for (int i = 0; i < OPTIONS_ITEMS; i++) M_Print(192 - 8 * (int)strlen(n[i]), ROW(i), n[i]);
  M_DrawSlider(220, ROW(OPT_YAW), (joy_sensitivity_yaw.value - 60) / 420, joy_sensitivity_yaw.value, ""); M_DrawSlider(220, ROW(OPT_PITCH), (joy_sensitivity_pitch.value - 30) / 270, 0, "");
  M_DrawCheckbox(212, ROW(OPT_INVERT), joy_invert.value); M_DrawCheckbox(212, ROW(OPT_STICKS), joy_swapmovelook.value); M_DrawCheckbox(212, ROW(OPT_AIM), sv_aim.value < 1); M_DrawCheckbox(212, ROW(OPT_RUN), cl_alwaysrun.value);
  M_DrawSlider(220, ROW(OPT_LIGHT), (1 - vv_light.value) / .7f, 0, ""); M_DrawSlider(220, ROW(OPT_SCALE), (vv_size.value - .4f) / .6f, 0, "");
  M_DrawSlider(220, ROW(OPT_SOUND), sfxvolume.value, 0, ""); M_DrawSlider(220, ROW(OPT_MUSIC), bgmvolume.value, 0, ""); M_DrawCharacter(200, ROW(options_cursor), 12 + ((int)(realtime * 4) & 1));
}

void M_Options_Key(int k) {
  if (k == K_ESCAPE || k == K_BBUTTON) { M_Menu_Main_f(); return; }
  if (k == K_ENTER || k == K_KP_ENTER || k == K_ABUTTON) {
    m_entersound = true;
    if (options_cursor == OPT_KEYS) M_Menu_Keys_f();
    else if (options_cursor == OPT_RESET) { if (SCR_ModalMessage("All settings and buttons\nas they were at first?\n\nA yes     B no\n", 15.0f)) Cbuf_AddText("resetcfg\nexec default.cfg\n"); }
    else vv_change(1);
  }
  if (k == K_UPARROW || k == K_DOWNARROW) { S_LocalSound("misc/menu1.wav"); options_cursor = (options_cursor + (k == K_UPARROW ? OPTIONS_ITEMS - 1 : 1)) % OPTIONS_ITEMS; }
  if ((k == K_LEFTARROW || k == K_RIGHTARROW) && options_cursor != OPT_KEYS && options_cursor != OPT_RESET) vv_change(k == K_LEFTARROW ? -1 : 1);
}

// the buttons: A, then the button that is to do it
static const char *vv_does[][2] = { { "+attack", "Fire" }, { "+jump", "Jump, swim up" }, { "+speed", "Walk while held" }, { "+melee", "Strike with the axe" }, { "alt_nextweapn", "Next weapon" }, { "alt_prevweapn", "Weapon before" }, { "alt_shotgun", "Shotguns" },
  { "alt_nailgun", "Nail guns" }, { "alt_explgun", "Grenades, rockets" }, { "alt_lightgun", "Lightning" }, { "menu_save", "Save" }, { "menu_load", "Load" }, { "+showscores", "What is left to find" } };
static const struct { int k; const char *n; } vv_button[] = { { K_ABUTTON, "A" }, { K_BBUTTON, "B" }, { K_XBUTTON, "X" }, { K_YBUTTON, "Y" }, { K_LSHOULDER, "LB" }, { K_RSHOULDER, "RB" }, { K_LTRIGGER, "LT" }, { K_RTRIGGER, "RT" }, { K_LTHUMB, "Left stick" },
  { K_RTHUMB, "Right stick" }, { K_UPARROW, "Up" }, { K_DOWNARROW, "Down" }, { K_LEFTARROW, "Left" }, { K_RIGHTARROW, "Right" }, { K_TAB, "View" } };
#define VV_DOES ((int)Q_COUNTOF(vv_does))
#define VV_BUTTONS ((int)Q_COUNTOF(vv_button))
static int keys_cursor; static qboolean bind_grab;
void M_Menu_Keys_f(void) { IN_Deactivate(modestate == MS_WINDOWED); key_dest = key_menu; m_state = m_keys; m_entersound = true; }
void M_Keys_Draw(void) {
  qpic_t *p = Draw_CachePic("gfx/ttl_cstm.lmp"); M_DrawPic((320 - p->width) / 2, 4, p);
  if (bind_grab) M_PrintWhite(48, 34, "Now press the button for it"); else M_Print(36, 34, "A change     X clear     B back");
  for (int i = 0; i < VV_DOES; i++) {
    int x = 190; M_Print(16, 10 + ROW(i), vv_does[i][1]);
    for (int j = 0; j < VV_BUTTONS; j++) if (keybindings[vv_button[j].k] && !strcmp(keybindings[vv_button[j].k], vv_does[i][0])) { if (x > 190) M_Print(x, 10 + ROW(i), ","), x += 16; M_PrintWhite(x, 10 + ROW(i), vv_button[j].n); x += 8 * (int)strlen(vv_button[j].n); }
  }
  M_DrawCharacter(176, 10 + ROW(keys_cursor), bind_grab ? '=' : 12 + ((int)(realtime * 4) & 1));
}
void M_Keys_Key(int k) {
  if (bind_grab) {
    S_LocalSound("misc/menu1.wav"); for (int j = 0; j < VV_BUTTONS; j++) if (vv_button[j].k == k) Key_SetBinding(k, vv_does[keys_cursor][0]);
    bind_grab = false; IN_Deactivate(modestate == MS_WINDOWED); return;
  }
  if (k == K_ESCAPE || k == K_BBUTTON) M_Menu_Options_f();
  if (k == K_UPARROW || k == K_DOWNARROW) { S_LocalSound("misc/menu1.wav"); keys_cursor = (keys_cursor + (k == K_UPARROW ? VV_DOES - 1 : 1)) % VV_DOES; }
  if (k == K_ABUTTON || k == K_ENTER) { S_LocalSound("misc/menu2.wav"); bind_grab = true; IN_Activate(); }
  if (k == K_XBUTTON) { S_LocalSound("misc/menu2.wav"); for (int j = 0; j < VV_BUTTONS; j++) if (keybindings[vv_button[j].k] && !strcmp(keybindings[vv_button[j].k], vv_does[keys_cursor][0])) Key_SetBinding(vv_button[j].k, NULL); }
}
