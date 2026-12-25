// sfml.h: as much of SFML as Extreme Tux Racer asks for, on SDL and old OpenGL (sfml.cpp). Written for this console; nothing of SFML's own is in it. The build lets every <SFML/...> lead here
#pragma once
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <vector>
struct FT_FaceRec_; struct Mix_Chunk; struct Mix_Music;
namespace sf {
typedef uint8_t Uint8; typedef uint32_t Uint32;
struct Color { Uint8 r, g, b, a; constexpr Color(int R = 0, int G = 0, int B = 0, int A = 255) : r(R), g(G), b(B), a(A) {} static const Color White, Black, Red, Blue, Yellow, Transparent; };
template <class T> struct Vector2 { T x{}, y{}; Vector2() = default; Vector2(T X, T Y) : x(X), y(Y) {} }; typedef Vector2<float> Vector2f; typedef Vector2<unsigned> Vector2u;
template <class T> struct Rect { T left{}, top{}, width{}, height{}; Rect() = default; Rect(T l, T t, T w, T h) : left(l), top(t), width(w), height(h) {} }; typedef Rect<int> IntRect; typedef Rect<float> FloatRect;
struct String {      // letters as they are counted; UTF-8 outside
  std::u32string s; String() = default; String(const char *c) { from(c); } String(const std::string &c) { from(c); } String(char c) : s(1, static_cast<unsigned char>(c)) {} String(const std::wstring &w) { for (wchar_t c : w) if (c) s += static_cast<char32_t>(c); }
  void from(const std::string &c) { for (std::size_t i = 0; i < c.size();) { unsigned char a = c[i++]; int n = a >= 0xF0 ? 3 : a >= 0xE0 ? 2 : a >= 0xC0 ? 1 : 0; char32_t u = n ? a & (0x3F >> n) : a; while (n-- && i < c.size()) u = u << 6 | (c[i++] & 0x3F); s += u; } }
  operator std::string() const { std::string o; for (char32_t u : s) { if (u < 0x80) o += static_cast<char>(u); else if (u < 0x800) { o += static_cast<char>(0xC0 | u >> 6); o += static_cast<char>(0x80 | (u & 63)); } else { o += static_cast<char>(0xE0 | u >> 12); o += static_cast<char>(0x80 | (u >> 6 & 63)); o += static_cast<char>(0x80 | (u & 63)); } } return o; }
  std::size_t getSize() const { return s.size(); } bool isEmpty() const { return s.empty(); } void insert(std::size_t at, const String &o) { s.insert(at, o.s); } void erase(std::size_t at, std::size_t n = 1) { s.erase(at, n); } String &operator+=(const String &o) { s += o.s; return *this; } };
inline String operator+(String a, const String &b) { a += b; return a; } inline String operator+(String a, const char *b) { a += b; return a; } inline String operator+(String a, char b) { a += String(b); return a; } inline String operator+(const char *a, const String &b) { return String(a) + b; } inline String operator+(char a, const String &b) { return String(a) + b; }
struct Time { double s{0}; float asSeconds() const { return static_cast<float>(s); } static const Time Zero; }; inline Time &operator+=(Time &a, Time b) { a.s += b.s; return a; } inline Time &operator-=(Time &a, Time b) { a.s -= b.s; return a; } inline bool operator>(Time a, Time b) { return a.s > b.s; }
struct Clock { double at; Clock(); Time getElapsedTime() const; Time restart(); };
struct FileInputStream { std::string all; std::size_t at{0}; bool open(const std::string &path); long getSize() const { return static_cast<long>(all.size()); } long read(void *to, long n); };
// ---- pictures
struct Image { unsigned w{0}, h{0}; std::vector<Uint8> p; bool loadFromFile(const std::string &path); void flipVertically(); Vector2u getSize() const { return {w, h}; } const Uint8 *getPixelsPtr() const { return p.data(); } };
struct Texture { unsigned id{0}, w{0}, h{0}; bool smooth{false}, repeated{false}; Texture() = default; Texture(const Texture &) = delete; Texture &operator=(const Texture &) = delete; ~Texture(); void setSmooth(bool v) { smooth = v; } void setRepeated(bool v) { repeated = v; } bool loadFromFile(const std::string &path); Vector2u getSize() const { return {w, h}; } static void bind(const Texture *t); };
struct Glyph { float left, top, w, h, step; int x, y; };
struct Font { FT_FaceRec_ *face{nullptr}; struct Page { unsigned id; int x, y, row; std::map<char32_t, Glyph> all; }; mutable std::map<unsigned, Page> pages; Font() = default; Font(const Font &) = delete; ~Font(); bool loadFromFile(const std::string &path); const Glyph &glyph(char32_t c, unsigned size) const; float kern(char32_t a, char32_t b, unsigned size) const; float line(unsigned size) const; };
struct RenderStates { static const RenderStates Default; RenderStates() = default; explicit RenderStates(int) {} }; enum { BlendAlpha };
struct Drawable { virtual ~Drawable() = default; virtual void draw() const = 0; };
struct Placed : Drawable { Vector2f at, k{1, 1}; void setPosition(float x, float y) { at = {x, y}; } const Vector2f &getPosition() const { return at; } void setScale(float x, float y) { k = {x, y}; } };
struct Sprite : Placed { const Texture *t{nullptr}; IntRect r; Color c{255, 255, 255}; Sprite() = default; explicit Sprite(const Texture &x) { setTexture(x); } void setTexture(const Texture &x) { t = &x; r = IntRect(0, 0, x.w, x.h); } const Texture *getTexture() const { return t; } void setTextureRect(const IntRect &x) { r = x; } const IntRect &getTextureRect() const { return r; } void setColor(const Color &x) { c = x; } void draw() const override; };
struct RectangleShape : Placed { Vector2f size; Color fill{255, 255, 255}, edge{255, 255, 255}; float thick{0}; explicit RectangleShape(Vector2f s = {}) : size(s) {} void setFillColor(const Color &x) { fill = x; } void setOutlineColor(const Color &x) { edge = x; } void setOutlineThickness(float x) { thick = x; } void draw() const override; };
struct Text : Placed { String s; const Font *f{nullptr}; unsigned size{30}; Color c{255, 255, 255}; Text() = default; Text(const String &x, const Font &y, unsigned z = 30) : s(x), f(&y), size(z) {} void setString(const String &x) { s = x; } const String &getString() const { return s; } void setFont(const Font &x) { f = &x; } void setCharacterSize(unsigned x) { size = x; } void setFillColor(const Color &x) { c = x; } void setOutlineColor(const Color &) {}
  FloatRect getLocalBounds() const; FloatRect getGlobalBounds() const { FloatRect b = getLocalBounds(); b.left += at.x; b.top += at.y; return b; } Vector2f findCharacterPos(std::size_t i) const; void draw() const override; void walk(const std::function<void(std::size_t, const Glyph *, float, float)> &each) const; };
struct Vertex { Vector2f position; Color color; Vertex() = default; Vertex(Vector2f p, Color c) : position(p), color(c) {} }; enum PrimitiveType { TriangleStrip };
struct VertexArray : Drawable { std::vector<Vertex> v; VertexArray(PrimitiveType, std::size_t n) : v(n) {} Vertex &operator[](std::size_t i) { return v[i]; } void draw() const override; };
// ---- the window, and what is pressed
struct Keyboard { enum Key { Unknown = -1, A, B, C, D, E, F, G, H, I, J, K, L, M, N, O, P, Q, R, S, T, U, V, W, X, Y, Z, Num0, Num1, Num2, Num3, Num4, Num5, Num6, Num7, Num8, Num9, Escape, LControl, LShift, LAlt, RControl, RShift, RAlt, Dash, Equal, Space, Return, Enter = Return, BackSpace, Tab, PageUp, PageDown, End, Home, Insert, Delete, Add, Left, Right, Up, Down, F1, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12 }; static bool isKeyPressed(Key) { return false; } };
struct Mouse { struct P { int x, y; }; static P getPosition() { return {0, 0}; } };
struct Joystick { enum { Count = 8 }; enum Axis { X, Y, Z, R, U, V }; static bool isConnected(unsigned) { return false; } static int getButtonCount(unsigned) { return 0; } static bool hasAxis(unsigned, Axis) { return false; } };
struct Sensor { enum Type { Accelerometer }; static bool isAvailable(Type) { return false; } static void setEnabled(Type, bool) {} };
struct Event { enum Type { Closed, Resized, LostFocus, GainedFocus, TextEntered, KeyPressed, KeyReleased, MouseButtonPressed, MouseButtonReleased, MouseMoved, MouseLeft, JoystickButtonPressed, JoystickButtonReleased, JoystickMoved } type; struct { unsigned width, height; } size; struct { Keyboard::Key code; } key; struct { Uint32 unicode; } text; struct { int x, y; } mouseMove; struct { int button, x, y; } mouseButton; struct { Joystick::Axis axis; float position; } joystickMove; struct { unsigned button; } joystickButton; };
struct Context { static void *getFunction(const char *) { return nullptr; } }; struct ContextSettings { ContextSettings(int = 0, int = 0, int = 0, int = 0, int = 0) {} };
struct VideoMode { unsigned width, height, bitsPerPixel; VideoMode(unsigned w, unsigned h, unsigned b = 32) : width(w), height(h), bitsPerPixel(b) {} static VideoMode getDesktopMode() { return {1920, 1080, 32}; } }; namespace Style { enum { Default = 7, Titlebar = 1, Close = 4, Fullscreen = 8 }; }
struct Window { Vector2u getSize() const; void create(VideoMode, const std::string &title, Uint32 style, const ContextSettings &); void close(); bool pollEvent(Event &); void display(); bool setActive(bool = true) const { return true; } void setMouseCursorVisible(bool) {} void setKeyRepeatEnabled(bool) {} void setFramerateLimit(unsigned) {} };
struct RenderWindow : Window { void clear(const Color &); void draw(const Drawable &d, const RenderStates & = RenderStates::Default); void pushGLStates(); void popGLStates(); };
// ---- sound
struct SoundBuffer { Mix_Chunk *c{nullptr}; ~SoundBuffer(); bool loadFromFile(const std::string &path); };
struct Sound { enum Status { Stopped, Paused, Playing }; const SoundBuffer *b{nullptr}; int own{-1}; bool loop{false}; float volume{100}; void setBuffer(const SoundBuffer &x) { b = &x; } void setVolume(float v); void setLoop(bool v) { loop = v; } bool getLoop() const { return loop; } void play(); void stop(); Status getStatus() const; };
struct Music { std::string path; Mix_Music *m{nullptr}; bool loop{false}; float volume{100}; ~Music(); bool openFromFile(const std::string &p); void setVolume(float v); void setLoop(bool v) { loop = v; } void play(); void stop(); Time getDuration() const { return {}; } void setPlayingOffset(Time) {} };
}
