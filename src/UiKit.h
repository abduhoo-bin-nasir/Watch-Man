// UiKit.h - small drawing helpers for the "things on a desk" look: paper, tape, pins, string, stamps, hand-written text.
// All of them only call raylib drawing functions. Textures are generated in code (no image files).
#pragma once
#include "Fonts.h"

namespace kit {
const Color INK{26, 38, 92, 255}, RED_INK{176, 36, 32, 255}, TYPED{38, 34, 30, 255}, PAPER_DIM{112, 98, 74, 255};
const Color LEATHER{64, 40, 28, 255}, AMBER{238, 182, 78, 255}, CREAM{240, 228, 194, 255};

inline Color a(Color c, int alpha) { c.a = (unsigned char)std::clamp(alpha, 0, 255); return c; }
inline Color shade(Color c, float k) { return Color{(unsigned char)std::clamp(c.r * k, 0.f, 255.f), (unsigned char)std::clamp(c.g * k, 0.f, 255.f), (unsigned char)std::clamp(c.b * k, 0.f, 255.f), c.a}; }
inline float rnd(uint32_t a, uint32_t b = 0, uint32_t c = 0) { return (hash32(a, b, c) & 0xFFFF) / 65535.0f; }     // 0..1, the same every frame

// ---- textures (call after the window is open)
Texture2D noiseTex(int w, int h, Color base, int var, uint32_t seed, int specks, Color speck);
Texture2D corkTex(int w, int h, uint32_t seed);          // cork board: tan, blotchy, flecked, with a few old pinholes
Texture2D woodTex(int w, int h, uint32_t seed, Color base);   // wooden frame / desk: grain running along x
Texture2D paperTex(int w, int h, uint32_t seed, Color base, bool lined);

void tile(Texture2D t, Rectangle r, float scale, Color tint);                // fill a rectangle with a repeated texture
void vignette(int w, int h, int alpha);
void glow(float cx, float cy, float r, Color inner, Color outer);          // radial gradient disc (same on every raylib 5.x)                                    // darken the screen edges

// ---- a transform for drawing something turned around its centre: Xf t(cx, cy, deg);  then draw with (0,0) as the centre
struct Xf { Xf(float cx, float cy, float deg); ~Xf(); };

// ---- paper things
void shadowRect(Rectangle r, float off, int alpha);                         // soft drop shadow under a rectangle
void pin(float x, float y, float radius, Color c);                          // push-pin seen from above
void tape(float cx, float cy, float w, float h, float deg);                 // a strip of translucent sticky tape
void clip(float x, float y, float w, float h);                              // a metal paper clip hooked over a card's top edge
void ring(float cx, float cy, float r, Color c);                            // a coffee-cup ring
void redString(Vector2 p0, Vector2 p1, float sag, Color c, float thick);       // taut-ish string with a shadow and a highlight
void stamp(const string& t, float cx, float cy, float size, Color c, float deg);   // rubber stamp: a ragged frame round typewriter capitals
void underline(float x0, float x1, float y, uint32_t seed, Color c, float th = 1.6f);   // hand-drawn wobbly underline
void check(float x, float y, float size, Color c);                          // a hand-drawn tick
void cross(float x, float y, float size, Color c);                          // a hand-drawn cross
void strike(float x0, float x1, float y, uint32_t seed, Color c);           // a line struck through text
void handText(FontId f, const string& s, float x, float y, float size, Color c, int seed);   // hand-written: each line a little crooked
}  // namespace kit
