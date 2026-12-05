// UiKit.cpp - see UiKit.h.
#include "UiKit.h"
#include "rlgl.h"

namespace kit {

Texture2D noiseTex(int w, int h, Color base, int var, uint32_t seed, int specks, Color speck) {
    Image im = GenImageColor(w, h, base);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            int n = ((int)(hash32((uint32_t)x, (uint32_t)y, seed) & 255) - 128) * var / 128;
            ImageDrawPixel(&im, x, y, Color{(unsigned char)std::clamp(base.r + n, 0, 255), (unsigned char)std::clamp(base.g + n, 0, 255), (unsigned char)std::clamp(base.b + n, 0, 255), 255});
        }
    for (int i = 0; i < specks; i++) ImageDrawCircle(&im, (int)(hash32((uint32_t)i, 1, seed) % (uint32_t)w), (int)(hash32((uint32_t)i, 2, seed) % (uint32_t)h), 1 + (int)(hash32((uint32_t)i, 3, seed) % 2u), speck);
    Texture2D t = LoadTextureFromImage(im);
    UnloadImage(im);
    return t;
}

// smooth value noise in 0..1
static float vnoise(float x, float y, uint32_t seed) {
    int xi = (int)std::floor(x), yi = (int)std::floor(y); float fx = x - xi, fy = y - yi;
    fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    auto h = [&](int i, int j) { return rnd((uint32_t)(i + 1000), (uint32_t)(j + 1000), seed); };
    float a0 = h(xi, yi) + (h(xi + 1, yi) - h(xi, yi)) * fx, a1 = h(xi, yi + 1) + (h(xi + 1, yi + 1) - h(xi, yi + 1)) * fx;
    return a0 + (a1 - a0) * fy;
}

Texture2D corkTex(int w, int h, uint32_t seed) {
    Image im = GenImageColor(w, h, BLACK);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            float big = vnoise(x / 38.0f, y / 38.0f, seed), mid = vnoise(x / 9.0f, y / 9.0f, seed + 1), fine = rnd((uint32_t)x, (uint32_t)y, seed + 2);
            float v = 0.55f * big + 0.30f * mid + 0.15f * fine;            // 0..1
            float r = 150 + (v - 0.5f) * 120, g = 106 + (v - 0.5f) * 96, b = 66 + (v - 0.5f) * 70;
            if (fine > 0.93f) { r *= 0.72f; g *= 0.70f; b *= 0.66f; }       // dark fleck
            if (mid > 0.78f && fine < 0.3f) { r *= 1.12f; g *= 1.10f; b *= 1.06f; }
            ImageDrawPixel(&im, x, y, Color{(unsigned char)std::clamp(r, 0.f, 255.f), (unsigned char)std::clamp(g, 0.f, 255.f), (unsigned char)std::clamp(b, 0.f, 255.f), 255});
        }
    for (int i = 0; i < w * h / 2600; i++) {                                // old pinholes
        int x = (int)(hash32((uint32_t)i, 5, seed) % (uint32_t)w), y = (int)(hash32((uint32_t)i, 6, seed) % (uint32_t)h);
        ImageDrawCircle(&im, x, y, 1, Color{70, 46, 28, 255});
    }
    for (int i = 0; i < w * h / 900; i++) {                                 // pale grains
        int x = (int)(hash32((uint32_t)i, 7, seed) % (uint32_t)w), y = (int)(hash32((uint32_t)i, 8, seed) % (uint32_t)h);
        ImageDrawPixel(&im, x, y, Color{204, 160, 112, 255}); ImageDrawPixel(&im, x + 1, y, Color{190, 146, 100, 255});
    }
    Texture2D t = LoadTextureFromImage(im);
    UnloadImage(im);
    return t;
}

Texture2D woodTex(int w, int h, uint32_t seed, Color base) {
    Image im = GenImageColor(w, h, base);
    for (int y = 0; y < h; y++) {
        float row = vnoise(y / 3.0f, 0.5f, seed) * 0.6f + vnoise(y / 11.0f, 2.5f, seed + 3) * 0.4f;
        for (int x = 0; x < w; x++) {
            float wob = vnoise(x / 60.0f, y / 7.0f, seed + 9);
            float v = 0.75f + 0.5f * (0.65f * row + 0.35f * wob) + ((int)(hash32((uint32_t)x, (uint32_t)y, seed) & 15) - 7) * 0.006f;
            ImageDrawPixel(&im, x, y, Color{(unsigned char)std::clamp(base.r * v, 0.f, 255.f), (unsigned char)std::clamp(base.g * v, 0.f, 255.f), (unsigned char)std::clamp(base.b * v, 0.f, 255.f), 255});
        }
    }
    Texture2D t = LoadTextureFromImage(im);
    UnloadImage(im);
    return t;
}

Texture2D paperTex(int w, int h, uint32_t seed, Color base, bool lined) {
    Image im = GenImageColor(w, h, base);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            float f = (vnoise(x / 24.0f, y / 24.0f, seed) - 0.5f) * 14.0f + ((int)(hash32((uint32_t)x, (uint32_t)y, seed + 4) & 15) - 7) * 0.9f;
            ImageDrawPixel(&im, x, y, Color{(unsigned char)std::clamp(base.r + f, 0.f, 255.f), (unsigned char)std::clamp(base.g + f, 0.f, 255.f), (unsigned char)std::clamp(base.b + f * 1.1f, 0.f, 255.f), 255});
        }
    for (int i = 0; i < w * h / 700; i++)                                   // paper fibres
        ImageDrawPixel(&im, (int)(hash32((uint32_t)i, 1, seed) % (uint32_t)w), (int)(hash32((uint32_t)i, 2, seed) % (uint32_t)h), Color{(unsigned char)(base.r - 26), (unsigned char)(base.g - 28), (unsigned char)(base.b - 34), 255});
    (void)lined;
    Texture2D t = LoadTextureFromImage(im);
    UnloadImage(im);
    return t;
}

void tile(Texture2D t, Rectangle r, float scale, Color tint) {
    BeginScissorMode((int)r.x, (int)r.y, (int)r.width, (int)r.height);
    float tw = t.width * scale, th = t.height * scale;
    for (float y = r.y; y < r.y + r.height; y += th)
        for (float x = r.x; x < r.x + r.width; x += tw) DrawTextureEx(t, Vector2{x, y}, 0, scale, tint);
    EndScissorMode();
}

void glow(float cx, float cy, float r, Color inner, Color outer) {
    rlSetTexture(0);
    rlBegin(RL_TRIANGLES);
    for (int i = 0; i < 360; i += 10) {
        float a0 = (float)i * 0.0174533f, a1 = (float)(i + 10) * 0.0174533f;
        rlColor4ub(inner.r, inner.g, inner.b, inner.a); rlVertex2f(cx, cy);
        rlColor4ub(outer.r, outer.g, outer.b, outer.a); rlVertex2f(cx + std::cos(a1) * r, cy + std::sin(a1) * r);
        rlColor4ub(outer.r, outer.g, outer.b, outer.a); rlVertex2f(cx + std::cos(a0) * r, cy + std::sin(a0) * r);
    }
    rlEnd();
}

void vignette(int w, int h, int alpha) {
    int bw = (int)(std::min(w, h) * 0.42f);
    Color d{0, 0, 0, (unsigned char)alpha}, z{0, 0, 0, 0};
    DrawRectangleGradientV(0, 0, w, bw, d, z); DrawRectangleGradientV(0, h - bw, w, bw, z, d);
    DrawRectangleGradientH(0, 0, bw, h, d, z); DrawRectangleGradientH(w - bw, 0, bw, h, z, d);
}

Xf::Xf(float cx, float cy, float deg) { rlPushMatrix(); rlTranslatef(cx, cy, 0); rlRotatef(deg, 0, 0, 1); }
Xf::~Xf() { rlPopMatrix(); }

void shadowRect(Rectangle r, float off, int alpha) {
    for (int i = 3; i >= 0; i--) {                                          // a few widening layers = soft edge
        float g = (float)i * 1.4f;
        DrawRectangleRec(Rectangle{r.x + off - g, r.y + off * 1.3f - g, r.width + 2 * g, r.height + 2 * g}, Color{0, 0, 0, (unsigned char)(alpha / 5)});
    }
}

void pin(float x, float y, float r, Color c) {
    DrawEllipse((int)(x + r * 0.9f), (int)(y + r * 1.1f), r * 1.05f, r * 0.62f, Color{0, 0, 0, 90});              // shadow on the cork
    DrawCircle((int)x, (int)y, r * 1.05f, shade(c, 0.45f));                                                          // rim
    DrawCircle((int)x, (int)y, r * 0.86f, c);
    glow(x - r * 0.25f, y - r * 0.3f, r * 0.55f, Color{255, 255, 255, 150}, Color{255, 255, 255, 0});   // gloss
    DrawCircle((int)(x - r * 0.3f), (int)(y - r * 0.35f), std::max(1.0f, r * 0.18f), Color{255, 255, 255, 230});
}

void tape(float cx, float cy, float w, float h, float deg) {
    Xf t(cx, cy, deg);
    DrawRectangleRec(Rectangle{-w / 2 + 1.5f, -h / 2 + 2, w, h}, Color{0, 0, 0, 35});
    DrawRectangleRec(Rectangle{-w / 2, -h / 2, w, h}, Color{226, 214, 150, 150});
    for (float y = -h / 2; y < h / 2; y += 2) { DrawLineV(Vector2{-w / 2, y}, Vector2{-w / 2 + 2 + (float)((int)(y * 7) & 3), y}, Color{226, 214, 150, 150}); DrawLineV(Vector2{w / 2 - 2 - (float)((int)(y * 5) & 3), y}, Vector2{w / 2, y}, Color{226, 214, 150, 150}); }
    DrawRectangleRec(Rectangle{-w / 2, -h / 2, w, 1.5f}, Color{255, 250, 210, 80});
}

void clip(float x, float y, float w, float h) {
    Color m{150, 156, 168, 255}, d{80, 84, 96, 255};
    DrawRectangleLinesEx(Rectangle{x, y, w, h}, 1.6f, m);
    DrawRectangleLinesEx(Rectangle{x + w * 0.22f, y + h * 0.18f, w * 0.56f, h * 0.9f}, 1.4f, m);
    DrawLineEx(Vector2{x + 1, y + h}, Vector2{x + w, y + h}, 1.0f, d);
}

void ring(float cx, float cy, float r, Color c) {
    for (int i = 0; i < 40; i++) {
        float a0 = i * 0.157f, a1 = a0 + 0.12f;
        if (hash32((uint32_t)i, 3, 9) % 7 == 0) continue;                  // a broken ring
        DrawLineEx(Vector2{cx + std::cos(a0) * r, cy + std::sin(a0) * r * 0.9f}, Vector2{cx + std::cos(a1) * r, cy + std::sin(a1) * r * 0.9f}, 2.0f, c);
    }
}

void redString(Vector2 p0, Vector2 p1, float sag, Color c, float th) {
    const int N = 22;
    Vector2 prev = p0, prevS = Vector2{p0.x + 3, p0.y + 5};
    for (int i = 1; i <= N; i++) {
        float t = (float)i / N, s = std::sin(t * 3.14159f) * sag;
        Vector2 q{p0.x + (p1.x - p0.x) * t, p0.y + (p1.y - p0.y) * t + s};
        Vector2 qs{q.x + 3, q.y + 5};
        DrawLineEx(prevS, qs, th + 0.4f, Color{0, 0, 0, 70});
        DrawLineEx(prev, q, th, c);
        DrawLineEx(Vector2{prev.x, prev.y - th * 0.3f}, Vector2{q.x, q.y - th * 0.3f}, std::max(0.7f, th * 0.35f), Color{255, 140, 120, 120});
        prev = q; prevS = qs;
    }
}

void stamp(const string& t, float cx, float cy, float size, Color c, float deg) {
    float tw = tx::width(F_TYPE, t, size), pw = size * 0.55f, ph = size * 0.32f;
    Xf x(cx, cy, deg);
    Rectangle r{-tw / 2 - pw, -size * 0.5f - ph, tw + 2 * pw, size + 2 * ph};
    DrawRectangleLinesEx(r, std::max(2.0f, size * 0.12f), c);
    DrawRectangleLinesEx(Rectangle{r.x + 3, r.y + 3, r.width - 6, r.height - 6}, 1.0f, a(c, c.a / 2));
    tx::draw(F_TYPE, t, -tw / 2, -size * 0.5f, size, c);
}

void underline(float x0, float x1, float y, uint32_t seed, Color c, float th) {
    Vector2 prev{x0, y};
    for (float x = x0 + 7; x < x1 + 7; x += 7) {
        float xx = std::min(x, x1), yy = y + (rnd((uint32_t)(x * 3), seed, 5) - 0.5f) * 2.6f;
        DrawLineEx(prev, Vector2{xx, yy}, th, c); prev = Vector2{xx, yy};
    }
}

void check(float x, float y, float s, Color c) {
    DrawLineEx(Vector2{x, y + s * 0.55f}, Vector2{x + s * 0.32f, y + s * 0.95f}, std::max(1.6f, s * 0.12f), c);
    DrawLineEx(Vector2{x + s * 0.32f, y + s * 0.95f}, Vector2{x + s * 1.05f, y - s * 0.05f}, std::max(1.6f, s * 0.12f), c);
}
void cross(float x, float y, float s, Color c) {
    DrawLineEx(Vector2{x, y}, Vector2{x + s, y + s}, std::max(1.6f, s * 0.12f), c);
    DrawLineEx(Vector2{x + s, y}, Vector2{x, y + s}, std::max(1.6f, s * 0.12f), c);
}
void strike(float x0, float x1, float y, uint32_t seed, Color c) {
    DrawLineEx(Vector2{x0 - 2, y + (rnd(seed, 1) - 0.5f) * 3}, Vector2{x1 + 3, y + (rnd(seed, 2) - 0.5f) * 3}, 1.8f, c);
}

void handText(FontId f, const string& s, float x, float y, float size, Color c, int seed) {
    uint32_t h = hash32((uint32_t)seed, (uint32_t)s.size(), 77);
    float rot = ((int)(h & 255) / 255.0f - 0.5f) * 0.9f, dy = ((int)((h >> 8) & 255) / 255.0f - 0.5f) * 1.6f;
    tx::draw(f, s, x, y + dy, size, c, rot);
}
}  // namespace kit
