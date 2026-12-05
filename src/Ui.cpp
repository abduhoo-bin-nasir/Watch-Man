// Ui.cpp - the frame, the HUD, the dialogue box and the ending. Menus are in MenuUi.cpp, the journal and board in Journal.cpp.
// It only draws; all decisions are made in Game.cpp.
#include "Ui.h"
#include "Game.h"
#include "UiKit.h"

using namespace kit;

namespace {
string fmtTime(int m) { char b[16]; std::snprintf(b, sizeof b, "%02d:%02d", (m / 60) % 24, m % 60); return b; }
const Color PANEL{12, 13, 17, 236}, BRASS{198, 150, 70, 255}, TEXT_LIGHT{238, 230, 210, 255};
}  // namespace

// ---------------------------------------------------------------- setup
void Ui::init() {
    Image img = GenImageColor(RW, RH, BLACK);
    sceneTex = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureFilter(sceneTex, TEXTURE_FILTER_POINT);
    paperTex = kit::paperTex(256, 256, 11, Color{236, 222, 184, 255}, true);
    newsTex = kit::paperTex(256, 256, 31, Color{206, 202, 190, 255}, false);
    corkTex = kit::corkTex(512, 512, 23);
    woodTex = kit::woodTex(512, 128, 5, Color{92, 58, 34, 255});
    deskTex = kit::woodTex(512, 128, 17, Color{58, 38, 26, 255});
    fontsLoad();
}

void Ui::shutdown() {
    UnloadTexture(sceneTex); UnloadTexture(paperTex); UnloadTexture(corkTex); UnloadTexture(woodTex); UnloadTexture(deskTex); UnloadTexture(newsTex);
    fontsUnload();
}

void Ui::pointerInput(Game& g, Input& in) {
    Vector2 mp = GetMousePosition();
    in.mx = mp.x; in.my = mp.y; in.click = IsMouseButtonPressed(MOUSE_BUTTON_LEFT); in.mdown = IsMouseButtonDown(MOUSE_BUTTON_LEFT); in.wheel = GetMouseWheelMove();
    if (g.mode == M_TALK)
        for (size_t i = 0; i < menuRects.size(); i++)
            if (CheckCollisionPointRec(mp, menuRects[i])) { in.hover = (int)i; if (in.click) in.pick = (int)i; }
    if (g.mode == M_JOURNAL && in.click)
        for (int i = 0; i < 4; i++) if (CheckCollisionPointRec(mp, tabRects[i])) in.tabPick = i;
}

// ---------------------------------------------------------------- small pieces
// "[E] Knock on Apt 101   [P] Peephole": the bracketed letters become little key caps
void Ui::drawPrompt(const string& prompt, float cx, float y) {
    struct Seg { string t; bool key; };
    vector<Seg> segs; string cur;
    for (size_t i = 0; i < prompt.size(); i++) {
        if (prompt[i] == '[') { if (!cur.empty()) segs.push_back({cur, false}); cur.clear(); size_t e = prompt.find(']', i); if (e == string::npos) e = prompt.size(); segs.push_back({prompt.substr(i + 1, e - i - 1), true}); i = e; }
        else cur += prompt[i];
    }
    if (!cur.empty()) segs.push_back({cur, false});
    float size = fs(22), pad = 14 * U, total = 0;
    for (const Seg& s : segs) total += tx::width(s.key ? F_TYPE : F_HAND, s.t, size) + (s.key ? 16 * U : 0);
    Rectangle bg{cx - total / 2 - pad, y, total + 2 * pad, size * 1.55f};
    DrawRectangleRounded(bg, 0.35f, 8, Color{8, 9, 12, 215});
    DrawRectangleRoundedLinesEx(bg, 0.35f, 8, 1.5f, a(BRASS, 150));
    float x = bg.x + pad;
    for (const Seg& s : segs) {
        if (s.key) {
            float w = tx::width(F_TYPE, s.t, size) + 16 * U;
            Rectangle k{x, y + size * 0.14f, w, size * 1.27f};
            DrawRectangleRounded(Rectangle{k.x, k.y + 2, k.width, k.height}, 0.25f, 6, Color{90, 82, 66, 255});
            DrawRectangleRounded(k, 0.25f, 6, Color{232, 222, 196, 255});
            tx::draw(F_TYPE, s.t, x + 8 * U, y + size * 0.2f, size, Color{30, 26, 22, 255});
            x += w + 6 * U;
        } else { tx::draw(F_HAND, s.t, x, y + size * 0.2f, size, AMBER); x += tx::width(F_HAND, s.t, size); }
    }
}

void Ui::bottomPanel(const Game& g, int ww, int wh, float top) {
    DrawRectangle(0, (int)top, ww, wh - (int)top, Color{11, 13, 16, 255});
    DrawRectangle(0, (int)top, ww, 2, a(BRASS, 120));
    float x = 16 * U, y = top + 8 * U;
    if (g.settings.hints) {
        string hint = g.mode == M_PEEP ? "A / D  look around      E / P / Esc  step back"
                                       : "WASD  move     Left / Right  turn     E  knock / talk     P  peephole     J  journal     Esc  pause";
        tx::draw(F_HAND, hint, x, y, fs(17), Color{128, 136, 144, 255});
        y += fs(17) * 1.45f;
    }
    float lh = fs(21) * 1.18f; vector<std::pair<string, Color>> rows;
    int first = std::max(0, (int)g.log.size() - 4);
    for (int i = first; i < (int)g.log.size(); i++)
        for (const string& ln : tx::wrap(F_HAND, g.log[(size_t)i].text, fs(21), (float)ww - 2 * x)) rows.push_back({ln, g.log[(size_t)i].col});
    int fit = std::max(1, (int)((wh - y - 6 * U) / lh));
    int rf = std::max(0, (int)rows.size() - fit);
    for (int i = rf; i < (int)rows.size(); i++) tx::draw(F_HAND, rows[(size_t)i].first, x, y + (float)(i - rf) * lh, fs(21), rows[(size_t)i].second);
}

void Ui::drawHud(const Game& g, Rectangle dst, int ww) {
    // letterbox bars while someone is at the door
    float bar = g.bars * dst.height * 0.075f;
    if (bar > 0.5f) { DrawRectangle((int)dst.x, 0, (int)dst.width, (int)bar, BLACK); DrawRectangle((int)dst.x, (int)(dst.y + dst.height - bar), (int)dst.width, (int)bar + 1, BLACK); }
    // caption while knocking
    if (g.capT > 0 && !g.caption.empty()) {
        float al = std::min(1.0f, g.capT / 0.8f), size = fs(54);
        float tw = tx::width(F_PEN, g.caption, size), x = ww / 2.0f - tw / 2, y = dst.y + dst.height * 0.28f;
        tx::draw(F_PEN, g.caption, x + 3, y + 3, size, Color{0, 0, 0, (unsigned char)(210 * al)});
        tx::draw(F_PEN, g.caption, x, y, size, Color{240, 232, 208, (unsigned char)(255 * al)});
    }
    if (g.mode == M_WALK || g.mode == M_TALK) {
        // where you are + the clock, top corners of the picture
        float size = fs(19), pad = 10 * U, y = dst.y + bar + 10 * U;
        string where = "";
        if (g.mode == M_WALK) { const Level& L = g.building.current(); const Cell& here = L.cellAt((int)std::floor(g.player.x), (int)std::floor(g.player.y)); where = here.stair ? "Stairs" : L.inCar(g.player.x, g.player.y) ? "Lift" : L.name; }
        if (!where.empty()) {
            float w = tx::width(F_TYPE, where, size) + 2 * pad;
            DrawRectangleRounded(Rectangle{dst.x + 12 * U, y, w, size * 1.6f}, 0.3f, 6, Color{8, 9, 12, 190});
            tx::draw(F_TYPE, where, dst.x + 12 * U + pad, y + size * 0.25f, size, Color{214, 222, 230, 255});
        }
        string clk = fmtTime(g.minutes()); float cw = tx::width(F_TYPE, clk, size) + 2 * pad;
        float nbx = dst.x + dst.width - 12 * U - 40 * U - 10 * U;                  // leave room for the notebook icon
        DrawRectangleRounded(Rectangle{nbx - cw, y, cw, size * 1.6f}, 0.3f, 6, Color{8, 9, 12, 190});
        tx::draw(F_TYPE, clk, nbx - cw + pad, y + size * 0.25f, size, Color{214, 222, 230, 255});
        // the notebook in your pocket
        float nw = 40 * U, nh = 52 * U, nx = dst.x + dst.width - 12 * U - nw, ny = y - 2 * U;
        DrawRectangle((int)(nx + 3), (int)(ny + 3), (int)nw, (int)nh, Color{0, 0, 0, 120});
        DrawRectangle((int)nx, (int)ny, (int)nw, (int)nh, LEATHER); DrawRectangleLines((int)nx, (int)ny, (int)nw, (int)nh, Color{120, 88, 60, 255});
        DrawRectangle((int)(nx + nw * 0.72f), (int)ny, std::max(3, (int)(5 * U)), (int)(nh - 4 * U), Color{150, 34, 30, 255});
        tx::drawC(F_TYPE, "J", nx + nw * 0.4f, ny + nh * 0.28f, fs(22), Color{232, 202, 142, 255});
        bool fresh = false; for (const string& id : g.book.found) if (g.book.clue(id).fresh) fresh = true;
        if (fresh && std::fmod(g.time, 1.0f) < 0.6f) DrawCircle((int)(nx + nw), (int)ny, 7 * U, Color{222, 50, 40, 255});
    }
    if (g.toastT > 0) {                                                        // "Journal updated": a yellow sticky note
        float al = std::min(1.0f, g.toastT / 1.0f), size = fs(26);
        float tw = tx::width(F_PEN, g.toast, size), w = tw + 52 * U, h = size * 1.9f;
        float x = ww / 2.0f - w / 2, y = dst.y + bar + 56 * U;
        Xf t(x + w / 2, y + h / 2, -1.6f);
        Rectangle r{-w / 2, -h / 2, w, h};
        DrawRectangleRec(Rectangle{r.x + 4, r.y + 6, r.width, r.height}, Color{0, 0, 0, (unsigned char)(90 * al)});
        DrawRectangleRec(r, Color{248, 224, 96, (unsigned char)(250 * al)});
        DrawRectangleGradientV((int)r.x, (int)(r.y + r.height * 0.7f), (int)r.width, (int)(r.height * 0.3f), Color{248, 224, 96, 0}, Color{214, 188, 60, (unsigned char)(120 * al)});
        tx::draw(F_PEN, g.toast, -tw / 2, -size * 0.55f, size, Color{40, 34, 60, (unsigned char)(255 * al)});
    }
}

// ---------------------------------------------------------------- dialogue box
void Ui::drawDialogue(const Game& g, int ww, int wh) {
    float size = fs(25), mSize = fs(23), lh = size * 1.28f, mlh = mSize * 1.25f;
    float bw = std::min((float)ww - 28 * U, 1120 * U), bx = (ww - bw) / 2, padX = 26 * U;
    vector<string> lines = tx::wrap(F_HAND, g.talk.text, size, bw - 2 * padX);
    float menuH = 0; vector<vector<string>> labs;
    for (const MenuItem& m : g.talk.menu) { labs.push_back(tx::wrap(F_HAND, m.label, mSize, bw - 2 * padX - 44 * U)); menuH += mlh * (float)labs.back().size() + 4 * U; }
    float hintH = g.settings.hints ? fs(17) * 1.6f : 8 * U;
    float boxH = 26 * U + lh * (float)lines.size() + 18 * U + menuH + hintH;
    float by = (float)wh - boxH - 14 * U;
    DrawRectangle((int)bx, (int)by, (int)bw, (int)boxH, PANEL);
    DrawRectangleLinesEx(Rectangle{bx, by, bw, boxH}, 2, a(BRASS, 230));
    DrawRectangleLinesEx(Rectangle{bx + 5, by + 5, bw - 10, boxH - 10}, 1, a(BRASS, 70));
    // name plate
    string nm = g.talk.speaker; for (char& c : nm) c = (char)std::toupper((unsigned char)c);
    float ns = fs(19), npw = tx::width(F_TYPE, nm, ns) + 34 * U, nph = ns * 1.7f;
    DrawRectangle((int)bx + (int)(20 * U), (int)(by - nph * 0.62f), (int)npw, (int)nph, BRASS);
    tx::draw(F_TYPE, nm, bx + 37 * U, by - nph * 0.62f + (nph - ns) / 2 - 2, ns, Color{18, 14, 10, 255});
    // the answer, typed out
    int left = (int)g.talk.reveal; float y = by + 22 * U;
    for (const string& ln : lines) {
        if (left <= 0) break;
        tx::draw(F_HAND, ln.substr(0, (size_t)std::min<int>(left, (int)ln.size())), bx + padX, y, size, TEXT_LIGHT);
        left -= (int)ln.size() + 1; y += lh;
    }
    y = by + 22 * U + lh * (float)lines.size() + 8 * U;
    DrawLine((int)bx + (int)padX, (int)y, (int)(bx + bw - padX), (int)y, a(BRASS, 110));
    y += 10 * U;
    for (size_t i = 0; i < g.talk.menu.size(); i++) {
        float h = mlh * (float)labs[i].size();
        Rectangle r{bx + 14 * U, y - 3 * U, bw - 28 * U, h + 6 * U};
        bool sel = (int)i == g.talk.sel;
        if (sel) { DrawRectangleRec(r, a(AMBER, 40)); DrawRectangle((int)r.x, (int)r.y, (int)(4 * U), (int)r.height, AMBER); }
        Color c = g.talk.menu[i].dim ? Color{128, 126, 118, 255} : sel ? AMBER : Color{222, 214, 196, 255};
        tx::draw(F_TYPE, std::to_string(i + 1) + ".", bx + padX, y + (mlh - fs(19)) * 0.4f, fs(19), a(c, 200));
        for (size_t j = 0; j < labs[i].size(); j++) tx::draw(F_HAND, labs[i][j], bx + padX + 38 * U, y + mlh * (float)j, mSize, c);
        y += h + 4 * U;
        menuRectsTmp.push_back(r);
    }
    if (g.settings.hints) tx::draw(F_HAND, "Up / Down  choose      Enter or E  ask      J  journal      Esc  leave", bx + padX, by + boxH - hintH + 2 * U, fs(17), Color{128, 126, 116, 255});
}

// ---------------------------------------------------------------- ending
void Ui::drawEnding(const Game& g, int ww, int wh) {
    float al = std::min(1.0f, g.endT / 1.6f);
    DrawRectangle(0, 0, ww, wh, Color{4, 3, 3, (unsigned char)(al * 238)});
    if (g.endT < 1.2f) return;
    float size = fs(21), lh = size * 1.35f;
    vector<string> ev; for (const string& id : g.book.found) ev.push_back(g.book.clue(id).title);
    size_t shown = std::min<size_t>(ev.size(), 8);
    float pw = std::min(760 * U, (float)ww - 40 * U), ph = lh * (6.5f + (float)shown + 3.0f) + 40 * U, px = (ww - pw) / 2, py = (wh - ph) / 2;
    float t = g.endT - 1.2f, k = std::min(1.0f, t / 0.8f);
    auto A = [&](Color c) { c.a = (unsigned char)(c.a * k); return c; };
    shadowRect(Rectangle{px, py, pw, ph}, 8, (int)(160 * k));
    tile(paperTex, Rectangle{px, py, pw, ph}, 2.0f, A(WHITE));
    float x = px + 34 * U, y = py + 26 * U;
    tx::draw(F_TYPE, "PRECINCT 7 - CASE FILE 30-1112", x, y, size, A(TYPED)); y += lh * 1.2f;
    DrawLine((int)x, (int)y, (int)(px + pw - 34 * U), (int)y, A(a(TYPED, 150))); y += lh * 0.4f;
    tx::draw(F_TYPE, "SUSPECT   Igor Sidorov, apt 203. In custody.", x, y, size * 0.92f, A(TYPED)); y += lh;
    tx::draw(F_TYPE, "MOTIVE    Unpaid debt. Humiliation.", x, y, size * 0.92f, A(TYPED)); y += lh;
    tx::draw(F_TYPE, "EVIDENCE  from the detective's journal:", x, y, size * 0.92f, A(TYPED)); y += lh * 1.1f;
    for (size_t i = 0; i < shown; i++) { handText(F_HAND, "- " + ev[i], x + 28 * U, y, fs(23), A(INK), 300 + (int)i); y += lh * 0.95f; }
    y += lh * 0.5f;
    handText(F_PEN, "The watch said nothing the whole time.", x, y, fs(29), A(INK), 330); y += lh * 1.0f;
    handText(F_PEN, "For once I was grateful.", x, y, fs(29), A(INK), 331);
    if (t > 0.6f) stamp("CASE CLOSED", px + pw - 150 * U, py + ph - 66 * U, fs(30), Color{40, 110, 60, (unsigned char)(225 * std::min(1.0f, (t - 0.6f) / 0.4f))}, -9);
    if (g.endT > 4.0f) tx::drawC(F_HAND, "Enter  keep exploring        Esc  menu", ww / 2.0f, py + ph + 16 * U, fs(21), Color{176, 166, 138, 255});
}

// ---------------------------------------------------------------- frame
void Ui::draw(Game& g, int ww, int wh) {
    U = std::clamp(std::min(ww / 1280.0f, wh / 720.0f), 0.7f, 2.2f);
    T = U * g.settings.textScale;
    if (g.settings.smooth != smoothNow) { SetTextureFilter(sceneTex, g.settings.smooth ? TEXTURE_FILTER_BILINEAR : TEXTURE_FILTER_POINT); smoothNow = g.settings.smooth; }
    bool frozen = g.mode == M_JOURNAL || g.mode == M_PAUSE;
    if (!frozen) UpdateTexture(sceneTex, g.renderer.pixels());
    ClearBackground(Color{7, 9, 12, 255});
    bool full = g.mode == M_TITLE || g.mode == M_PAUSE;                    // the picture fills the window behind a menu
    bool showLog = g.mode == M_WALK || g.mode == M_KNOCK || g.mode == M_FADE || g.mode == M_RIDE || g.mode == M_PEEP;
    float logH = full ? 0.0f : std::round(fs(21) * 1.18f * 4.0f + (g.settings.hints ? fs(17) * 1.45f : 0.0f) + 22 * U);
    float sc = full ? std::max((float)ww / RW, (float)wh / RH) : std::min((float)ww / RW, ((float)wh - logH) / RH);
    Rectangle dst{((float)ww - RW * sc) / 2, full ? ((float)wh - RH * sc) / 2 : 0.0f, RW * sc, RH * sc};
    Rectangle shaken = dst;
    if (g.shake > 0.01f) {                                                // knocking / the lift rumbling
        uint32_t f = (uint32_t)(g.time * 60.0f);
        shaken.x += ((int)(hash32(f, 1, 2) & 15) - 7.5f) * g.shake * 0.9f;
        shaken.y += ((int)(hash32(f, 3, 4) & 15) - 7.5f) * g.shake * 0.9f;
    }
    DrawTexturePro(sceneTex, Rectangle{0, 0, (float)RW, (float)RH}, shaken, Vector2{0, 0}, 0, WHITE);
    // brightness and scanlines are drawn over the picture only
    {
        BeginScissorMode(0, 0, ww, wh);
        float b = g.settings.brightness;
        if (b < 0.995f) DrawRectangle((int)dst.x, (int)dst.y, (int)dst.width, (int)dst.height, Color{0, 0, 0, (unsigned char)((1.0f - b) / 0.3f * 120)});
        else if (b > 1.005f) { BeginBlendMode(BLEND_ADDITIVE); DrawRectangle((int)dst.x, (int)dst.y, (int)dst.width, (int)dst.height, Color{255, 244, 220, (unsigned char)((b - 1.0f) / 0.4f * 70)}); EndBlendMode(); }
        if (g.settings.scanlines) { int step = std::max(2, (int)std::round(sc)); for (float y = dst.y; y < dst.y + dst.height; y += (float)step) DrawRectangle((int)dst.x, (int)y, (int)dst.width, std::max(1, step / 3), Color{0, 0, 0, 46}); }
        EndScissorMode();
    }
    if (!full) drawHud(g, dst, ww);

    if (g.mode == M_WALK) {
        string prompt = g.prompt();
        if (!prompt.empty()) drawPrompt(prompt, ww / 2.0f, dst.y + dst.height - fs(22) * 2.4f);
    }
    if (showLog) bottomPanel(g, ww, wh, std::max(dst.y + dst.height, (float)wh - logH));
    menuRectsTmp.clear();
    if (g.mode == M_TALK) { drawDialogue(g, ww, wh); menuRects = menuRectsTmp; }
    if (g.mode == M_END) drawEnding(g, ww, wh);
    if (g.fade > 0.002f) DrawRectangle(0, 0, ww, wh, Color{0, 0, 0, (unsigned char)(255.0f * std::min(1.0f, g.fade))});   // floor change / lift ride
    if (g.mode == M_JOURNAL) drawJournal(g, ww, wh);
    if (g.mode == M_TITLE || g.mode == M_PAUSE) drawMenu(g, ww, wh);
}
