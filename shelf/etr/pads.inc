// pads.inc: how one goes about a page with a pad, in the place of gui.cpp's own KeyGUI. Up and down go from line to line, left and right change what can be changed and otherwise go along the line; a name is written with the same four
#include "states.h"
#include "racing.h"
#include "paused.h"
#include "race_select.h"
int pads_place() { State *s = State::manager.CurrentState(); return s == &Racing ? 1 : s == &Paused ? 2 : s == &RaceSelect ? 3 : 0; }
static bool pads_writing;
bool pads_write(TWidget* w) { TTextField *f = dynamic_cast<TTextField*>(w); if (!f || !f->focussed()) return false; pads_writing = !pads_writing; f->Written(pads_writing); return true; }      // (A on a name: letters now, and A again: done)
static void step(int way, bool lines) {      // the next thing that way: along the line, or the nearest one of the line above or below
	auto y = [](TWidget* w) { return w->mouseRect.top; }; auto x = [](TWidget* w) { return w->mouseRect.left + w->mouseRect.width / 2; }; TWidget *at = focussed >= 0 ? Widgets[focussed] : nullptr, *best = nullptr; const int near = (int)(20 * Winsys.scale); double most = 1e18;
	const bool held = dynamic_cast<TUpDown*>(at) != nullptr;      // (left and right are its own: so what stands beside it is reached as if it stood below)
	for (int round = 0; round < 2 && !best; round++) for (TWidget* w : Widgets) {      // (none that way: round to the other end)
		if (w == at || !w->GetActive() || !w->GetVisible() || !w->GetInteractive()) continue; int dy = at ? y(w) - y(at) : 0, dx = at ? x(w) - x(at) : 0; bool same = std::abs(dy) <= near; double far;
		if (!lines) { if (!same || dx * way <= 0) continue; far = std::abs(dx); }
		else if (held && same) { if (round || dx * way <= 0) continue; far = std::abs(dx) / 1e4; }
		else { if (same || (!round && dy * way <= 0)) continue; if (round) far = 1e6 + dy * way + (held && way < 0 ? -dx : std::abs(dx)) / 1e4; else far = std::abs(dy) / near * 10.0 + (held || dynamic_cast<TUpDown*>(w) ? -way * -x(w) : std::abs(dx)) / 1e4; }
		if (far < most) { most = far; best = w; } }
	if (best) { if (at) { at->focus = false; at->Focussed(); } SetFocus(best); lock_focussed = focussed; } }
TWidget* KeyGUI(sf::Keyboard::Key key, bool released) {
	typedef sf::Keyboard K; TWidget* w = focussed >= 0 && focussed < (int)Widgets.size() ? Widgets[focussed] : nullptr; if (released) return w; const int side = key == K::Left ? -1 : key == K::Right ? 1 : 0, line = key == K::Up ? -1 : key == K::Down ? 1 : 0;
	if (TTextField* f = pads_writing ? dynamic_cast<TTextField*>(w) : nullptr) { if (line) f->Turn(line); else if (side) f->Along(side); else w->Key(key, released); return w; } pads_writing = false;
	if (line) step(line, true);
	else if (side) { if (TUpDown* u = dynamic_cast<TUpDown*>(w)) { int v = u->value + side; u->SetValue(u->swapArrows ? v : v > u->maximum ? u->minimum : v < u->minimum ? u->maximum : v); }      // (lists go round; how loud and how fine do not)
		else if (dynamic_cast<TCheckbox*>(w)) w->Key(K::Space, false); else step(side, false); }
	else if (w && !dynamic_cast<TIconButton*>(w)) w->Key(key, released);
	return focussed >= 0 ? Widgets[focussed] : nullptr; }
static sf::String before;                                // (what stood there: it comes back if nothing is written)
void TTextField::Written(bool begins) { sf::String s = text.getString(); if (begins) { before = s; s = "A"; } else if (s.isEmpty()) s = before; text.setString(s); SetCursorPos(s.getSize()); }
void TTextField::Turn(int way) {      // the last letter: the next of them
	static const std::string all = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 "; sf::String s = text.getString(); if (s.isEmpty()) s = "A"; else { std::size_t i = all.find((char)s.s.back()); s.s.back() = all[(i == std::string::npos ? 0 : i + all.size() + way) % all.size()]; } text.setString(s); SetCursorPos(s.getSize()); }
void TTextField::Along(int way) { sf::String s = text.getString(); std::size_t n = s.getSize(); if (way < 0) { if (n) s.erase(n - 1); } else if (n < 16) s += n && s.s[n - 1] != ' ' ? 'a' : 'A'; text.setString(s); SetCursorPos(s.getSize()); }
void pads_say(const char* what) { FT.SetColor(colWhite); FT.DrawString(CENTER, AutoYPosN(94), what, "bold", FT.AutoSizeN(2)); }
bool pads_letters() { return pads_writing; }
