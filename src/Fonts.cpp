// Fonts.cpp - loads the typefaces and draws text with them. See Fonts.h.
#include "Fonts.h"

namespace {
Font gFonts[F_COUNT];
bool gFromFile[F_COUNT] = {};
bool gLoaded = false;
const char* FILES[F_COUNT] = {"SpecialElite-Regular.ttf", "PatrickHand-Regular.ttf", "Caveat.ttf", "ReenieBeanie.ttf"};
const int BASE = 64;                                      // size the glyphs are rendered at; text is scaled from this

Font fnt(FontId f) { return gLoaded ? gFonts[f] : GetFontDefault(); }
float spacingFor(FontId f, float size) { return f == F_TYPE ? size * 0.02f : size * 0.03f; }
}  // namespace

string assetPath(const string& rel) {
    string app = GetApplicationDirectory();
    const string cands[] = {"assets/" + rel, app + "assets/" + rel, app + "../assets/" + rel, app + "../../assets/" + rel};
    for (const string& c : cands) if (FileExists(c.c_str()) || DirectoryExists(c.c_str())) return c;
    return "";
}

void fontsLoad() {
    int cps[95]; for (int i = 0; i < 95; i++) cps[i] = 32 + i;                     // printable ASCII
    for (int i = 0; i < F_COUNT; i++) {
        string p = assetPath(string("fonts/") + FILES[i]);
        Font f{};
        if (!p.empty()) f = LoadFontEx(p.c_str(), BASE, cps, 95);
        if (f.texture.id != 0 && f.glyphCount > 0) {
            GenTextureMipmaps(&f.texture);
            SetTextureFilter(f.texture, TEXTURE_FILTER_TRILINEAR);
            gFonts[i] = f; gFromFile[i] = true;
        } else { gFonts[i] = GetFontDefault(); gFromFile[i] = false; }
    }
    gLoaded = true;
}
void fontsUnload() {
    if (!gLoaded) return;
    for (int i = 0; i < F_COUNT; i++) if (gFromFile[i]) UnloadFont(gFonts[i]);
    gLoaded = false;
}
bool fontsLoadedFromFiles() { for (int i = 0; i < F_COUNT; i++) if (!gFromFile[i]) return false; return gLoaded; }

namespace tx {
float width(FontId f, const string& s, float size) { return MeasureTextEx(fnt(f), s.c_str(), size, spacingFor(f, size)).x; }
void draw(FontId f, const string& s, float x, float y, float size, Color c, float rotDeg) {
    DrawTextPro(fnt(f), s.c_str(), Vector2{x, y}, Vector2{0, 0}, rotDeg, size, spacingFor(f, size), c);
}
void drawC(FontId f, const string& s, float cx, float y, float size, Color c) { draw(f, s, cx - width(f, s, size) / 2, y, size, c); }
void drawR(FontId f, const string& s, float rx, float y, float size, Color c) { draw(f, s, rx - width(f, s, size), y, size, c); }
vector<string> wrap(FontId f, const string& s, float size, float maxW) {
    vector<string> out; string line, word;
    auto push = [&]() {
        if (word.empty()) return;
        string t = line.empty() ? word : line + " " + word;
        if (!line.empty() && width(f, t, size) > maxW) { out.push_back(line); line = word; } else line = t;
        word.clear();
    };
    for (char ch : s) { if (ch == ' ') push(); else word += ch; }
    push();
    if (!line.empty()) out.push_back(line);
    if (out.empty()) out.push_back("");
    return out;
}
}  // namespace tx
