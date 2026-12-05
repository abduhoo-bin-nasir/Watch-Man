// Fonts.h - the game's typefaces (files in assets/fonts) and text drawing/measuring with them.
//   F_TYPE   typewriter (Special Elite)  case files, stamps, menus' titles
//   F_HAND   handwriting (Patrick Hand)  the detective's notes - easy to read at small sizes
//   F_PEN    handwriting (Caveat)        headings, names, underlined words
//   F_SCRAWL scribble (Reenie Beanie)    margin notes, sticky notes
// If a font file is missing the raylib default font is used, so the game still runs.
#pragma once
#include "Common.h"

enum FontId { F_TYPE, F_HAND, F_PEN, F_SCRAWL, F_COUNT };

string assetPath(const string& relative);       // finds "assets/<relative>": current folder, then next to the executable (and up to two folders above)
void fontsLoad();                               // needs an open window
void fontsUnload();
bool fontsLoadedFromFiles();                    // false: the default font is in use

namespace tx {
float width(FontId f, const string& s, float size);
void draw(FontId f, const string& s, float x, float y, float size, Color c, float rotDeg = 0);       // (x, y) = top-left corner of the text
void drawC(FontId f, const string& s, float cx, float y, float size, Color c);                       // centred on cx
void drawR(FontId f, const string& s, float rx, float y, float size, Color c);                       // right edge at rx
vector<string> wrap(FontId f, const string& s, float size, float maxW);                              // word wrap
}
