// shelf/pekka/map.inc: from level to level with the stick or the cross. One stands on the level that comes next; down past the last one is the way back to the menu, which is a word of its own
static bool map_is(u32 i) { return Episode->levels_list[i].nimi[0] && Episode->levels_list[i].order > 0; }
static void map_steps() {
	static bool was[4]; int go = -1; u32 n = Episode->level_count; static const int K[4] = {PInput::JOY_LEFT, PInput::JOY_RIGHT, PInput::JOY_UP, PInput::JOY_DOWN}, L[4] = {PInput::LEFT, PInput::RIGHT, PInput::UP, PInput::DOWN};
	for (int i = 0; i < 4; i++) { bool on = PInput::Keydown(K[i]) || PInput::Keydown(L[i]); if (on && !was[i]) go = i; was[i] = on; }
	if (map_at >= (int)n || (map_at >= 0 && !map_is(map_at))) map_at = -1;
	if (map_at == -1) { for (u32 i = 0; i < n; i++) if (map_is(i) && (map_at < 0 || Episode->levels_list[i].order == (s32)Episode->next_level)) map_at = i; }
	if (go >= 0 && n && !going_to_game) {
		int x = 150, y = 440, best = -1, far = 1 << 30; if (map_at >= 0) { x = Episode->levels_list[map_at].x; y = Episode->levels_list[map_at].y; }
		for (u32 i = 0; i <= n; i++) {                                         // (n: the words that lead back to the menu)
			if (i < n && !map_is(i)) continue; int px = i < n ? (int)Episode->levels_list[i].x : 150, py = i < n ? (int)Episode->levels_list[i].y : 440, dx = px - x, dy = py - y, along = go == 0 ? -dx : go == 1 ? dx : go == 2 ? -dy : dy, aside = go < 2 ? abs(dy) : abs(dx);
			if (along < 6 || aside > along * 3) continue; int d = along + aside * 2; if (d < far) { far = d; best = i < n ? (int)i : -2; } }
		if (best != -1) { map_at = best; Play_MenuSFX(menu_sound, 40); }
	}
	if (map_at >= 0) { PInput::mouse_x = Episode->levels_list[map_at].x + 6; PInput::mouse_y = Episode->levels_list[map_at].y; menu_valittu_id = 0; } else { PInput::mouse_x = PInput::mouse_y = 0; menu_valittu_id = 1; }
	menu_valinta_id = 1;
}
