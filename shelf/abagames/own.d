// What this console adds to the games of Kenta Cho that are written in D: where a game keeps what it is to remember, and the pads (aba.c)
module own;
private import std.process : environment;
private import std.file : mkdirRecurse, thisExePath;
private import std.path : baseName;

string atHome(const char[] name) {                                            // ~/.local/share/<game>/<name>; the folder is made
  static string at; if (!at) { at = environment.get("HOME", "/tmp") ~ "/.local/share/" ~ baseName(thisExePath()); mkdirRecurse(at); } return at ~ "/" ~ name.idup; }
extern (C) int aba_axis(int pad, int axis);
extern (C) int aba_held(int pad, int button);
