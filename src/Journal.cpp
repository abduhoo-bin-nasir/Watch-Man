// Journal.cpp - the detective's journal: a leather notebook (CASE, NOTES, PEOPLE) and the pin board (BOARD), lying on a desk.
// It only draws. Page turning and tab changes are decided in Game::journalInput.
#include "Game.h"
#include "Ui.h"
#include "UiKit.h"

using namespace kit;

namespace {
string fmtTime(int m) { char b[16]; std::snprintf(b, sizeof b, "%02d:%02d", (m / 60) % 24, m % 60); return b; }
string flatLabel(int floor, int door) { return std::to_string((floor + 1) * 100 + door); }

// a pencil sketch of a person, taken from their sprite (x, y = top-left of the area, h = height of the area; centred horizontally in w)
void sketch(const Character& n, float x, float y, float w, float h) {
    const SpriteArt& a0 = spriteSet(n.art).front;
    float sc = std::max(1.0f, std::floor(std::min(w / (float)a0.w, h / (float)a0.h) * 2.0f) / 2.0f);
    sc = std::min(sc, std::min(w / (float)a0.w, h / (float)a0.h));
    float ox = x + (w - a0.w * sc) / 2, oy = y + h - a0.h * sc;
    for (int py = 0; py < a0.h; py++)
        for (int px = 0; px < a0.w; px++) {
            size_t i = (size_t)py * a0.w + px; char ch = a0.c[i]; RGB col;
            if (ch == ' ' || !spriteColor(ch, n.main, n.acc, col)) continue;
            float lum = ch == 'O' ? 0.05f : (0.3f * col.r + 0.59f * col.g + 0.11f * col.b) / 255.0f;
            if (a0.s[i] < 0) lum *= 0.7f;
            int al = (int)std::clamp(30.0f + 200.0f * (1.0f - lum), 30.0f, 255.0f);
            DrawRectangleV(Vector2{ox + px * sc, oy + py * sc}, Vector2{std::ceil(sc), std::ceil(sc)}, Color{44, 34, 28, (unsigned char)al});
        }
}

struct Block { int rows; std::function<void(float x, float y, float w)> draw; };
// lay blocks out page after page (left, right, left, right...) and draw the ones that sit on the current spread
int flowBlocks(const vector<Block>& bl, int spread, Rectangle L, Rectangle R, float topOff, float lh, float mx, float mw) {
    int rowsPer = std::max(3, (int)((L.height - topOff - lh * 1.3f) / lh)), slot = 0, row = 0, maxSlot = 0;
    for (const Block& b : bl) {
        int rr = std::min(b.rows, rowsPer);
        if (row > 0 && row + rr > rowsPer) { slot++; row = 0; }
        if (slot / 2 == spread) { const Rectangle& pg = (slot % 2 == 0) ? L : R; b.draw(pg.x + mx, pg.y + topOff + row * lh, mw); }
        row += rr; maxSlot = std::max(maxSlot, slot);
    }
    return maxSlot / 2 + 1;
}

vector<const Character*> metPeople(const Game& g) {
    vector<const Character*> v;
    for (const auto& cp : g.cast) if (cp->met) v.push_back(cp.get());
    return v;
}
}  // namespace

// ---------------------------------------------------------------- tabs (shared by notebook and board)
void Ui::drawTabs(Game& g, float x, float y, float h) {
    const char* TN[4] = {"CASE", "NOTES", "PEOPLE", "BOARD"};
    const Color TC[4] = {Color{104, 90, 66, 255}, Color{132, 72, 48, 255}, Color{66, 92, 100, 255}, Color{116, 44, 42, 255}};
    float size = fs(18);
    for (int i = 0; i < 4; i++) {
        bool on = i == g.journal.tab;
        float tw = tx::width(F_TYPE, TN[i], size) + 30 * U, th = on ? h : h * 0.82f;
        tabRects[i] = Rectangle{x, y - th + 3, tw, th};
        Color c = on ? TC[i] : shade(TC[i], 0.62f);
        DrawRectangleRounded(Rectangle{x, y - th + 3, tw, th + 12}, 0.3f, 4, c);
        DrawRectangleRoundedLinesEx(Rectangle{x, y - th + 3, tw, th + 12}, 0.3f, 4, 1.2f, a(BLACK, 90));
        tx::draw(F_TYPE, TN[i], x + 15 * U, y - th + (th - size) / 2 + 2, size, on ? Color{244, 232, 198, 255} : Color{184, 170, 138, 255});
        x += tw + 6 * U;
    }
}

// ---------------------------------------------------------------- the desk under the notebook
void Ui::drawDesk(int ww, int wh, float time) {
    tile(deskTex, Rectangle{0, 0, (float)ww, (float)wh}, 2.4f * U, WHITE);
    for (int i = 0; i < 7; i++) {                                              // plank seams
        float y = wh * (i + 1) / 8.0f + (rnd((uint32_t)i, 4) - 0.5f) * 6;
        DrawLineEx(Vector2{0, y}, Vector2{(float)ww, y + (rnd((uint32_t)i, 5) - 0.5f) * 5}, 2.0f, Color{18, 10, 6, 150});
    }
    BeginBlendMode(BLEND_ADDITIVE);                                           // the lamp's pool of light
    glow(ww / 2, (int)(wh * 0.46f), std::max(ww, wh) * 0.62f, Color{120, 84, 40, 110}, Color{0, 0, 0, 0});
    EndBlendMode();
    // a mug, a pencil and a loose sheet at the edges of the desk
    float mx = ww * 0.075f, my = wh * 0.80f;
    ring(mx + 20 * U, my + 22 * U, 46 * U, Color{70, 40, 18, 150});
    DrawEllipse((int)(mx + 3 * U), (int)(my + 8 * U), 46 * U, 40 * U, Color{0, 0, 0, 90});
    DrawEllipse((int)mx, (int)my, 44 * U, 40 * U, Color{214, 208, 194, 255});
    DrawEllipse((int)mx, (int)my, 35 * U, 31 * U, Color{40, 22, 12, 255});
    DrawEllipse((int)(mx - 6 * U), (int)(my - 6 * U), 10 * U, 6 * U, Color{120, 80, 48, 160});
    DrawRing(Vector2{mx + 50 * U, my + 4 * U}, 11 * U, 17 * U, -90, 90, 20, Color{200, 194, 180, 255});
    for (int i = 0; i < 3; i++) {                                              // steam
        float t = std::fmod(time * 0.35f + i * 0.33f, 1.0f);
        DrawCircle((int)(mx - 12 * U + i * 12 * U + std::sin(time + i * 2) * 5 * U), (int)(my - 30 * U - t * 70 * U), (4 + t * 9) * U, Color{220, 220, 230, (unsigned char)(60 * (1 - t))});
    }
    Xf p(ww * 0.92f, wh * 0.86f, -18);
    DrawRectangle((int)(-80 * U + 3), (int)(-5 * U + 3), (int)(160 * U), (int)(11 * U), Color{0, 0, 0, 90});
    DrawRectangle((int)(-80 * U), (int)(-5 * U), (int)(160 * U), (int)(11 * U), Color{222, 170, 42, 255});
    DrawRectangle((int)(-80 * U), (int)(-5 * U), (int)(160 * U), (int)(3 * U), Color{244, 204, 90, 255});
    DrawTriangle(Vector2{80 * U, -5 * U}, Vector2{80 * U, 6 * U}, Vector2{104 * U, 0.5f * U}, Color{226, 190, 140, 255});
    DrawTriangle(Vector2{97 * U, -1.5f * U}, Vector2{97 * U, 2.5f * U}, Vector2{104 * U, 0.5f * U}, Color{40, 40, 44, 255});
    DrawRectangle((int)(-80 * U), (int)(-5 * U), (int)(18 * U), (int)(11 * U), Color{196, 90, 80, 255});
}

// ---------------------------------------------------------------- the notebook
void Ui::drawNotebook(Game& g, int ww, int wh) {
    drawDesk(ww, wh, g.time);
    float bh = std::min((float)wh - 130 * U, ((float)ww - 70 * U) / 1.5f), bw = bh * 1.5f;
    float bx = (ww - bw) / 2, by = ((float)wh - bh) / 2 + 22 * U;
    float pad = 16 * U, mx = 58 * U, mw = bw / 2 - pad - mx - 30 * U;
    float fsB = fs(21), lh = std::floor(fsB * 1.34f), topOff = lh * 1.9f;
    Rectangle L{bx + pad, by + pad, bw / 2 - pad, bh - 2 * pad}, R{bx + bw / 2, by + pad, bw / 2 - pad, bh - 2 * pad};
    auto rowY = [&](float y) { return y + (lh - fsB) * 0.08f - 2; };         // text sits on the ruled line

    // cover, shadow, stitching
    DrawRectangleRounded(Rectangle{bx + 10, by + 14, bw, bh}, 0.02f, 6, Color{0, 0, 0, 120});
    DrawRectangleRounded(Rectangle{bx, by, bw, bh}, 0.025f, 8, LEATHER);
    DrawRectangleRoundedLinesEx(Rectangle{bx + 3, by + 3, bw - 6, bh - 6}, 0.025f, 8, 2, Color{40, 24, 16, 255});
    for (float x = bx + 8; x < bx + bw - 8; x += 12) { DrawRectangle((int)x, (int)(by + 6), 6, 2, Color{120, 88, 60, 200}); DrawRectangle((int)x, (int)(by + bh - 8), 6, 2, Color{120, 88, 60, 200}); }
    drawTabs(g, bx + 28 * U, by, 34 * U);

    for (const Rectangle& pg : {L, R}) {
        tile(paperTex, pg, 2.0f, WHITE);
        for (float y = pg.y + topOff + lh - 3; y < pg.y + pg.height - lh * 0.6f; y += lh) DrawLine((int)pg.x + 6, (int)y, (int)(pg.x + pg.width - 8), (int)y, Color{110, 130, 170, 70});
        DrawLine((int)(pg.x + 46 * U), (int)pg.y, (int)(pg.x + 46 * U), (int)(pg.y + pg.height), Color{196, 84, 74, 130});
    }
    float sg = 46 * U + 10;                                                    // shadow where the pages curve into the spine
    DrawRectangleGradientH((int)(L.x + L.width - sg), (int)L.y, (int)sg, (int)L.height, Color{60, 40, 20, 0}, Color{50, 30, 14, 150});
    DrawRectangleGradientH((int)R.x, (int)R.y, (int)sg, (int)R.height, Color{50, 30, 14, 150}, Color{60, 40, 20, 0});
    for (int i = 0; i < 4; i++) DrawLine((int)(R.x + R.width + i * 2), (int)(R.y + 4 + i), (int)(R.x + R.width + i * 2), (int)(R.y + R.height - 4 - i), Color{200, 186, 150, 200});
    DrawRectangle((int)(bx + bw / 2 - 1), (int)by + 4, 2, (int)bh - 8, Color{30, 18, 10, 255});
    DrawRectangle((int)(bx + bw / 2 + 24 * U), (int)(by + bh - pad), (int)(8 * U + 2), (int)(36 * U + 10), Color{150, 34, 30, 255});   // ribbon marker

    int total = 1;
    // ------------------------------------------------------------ CASE
    if (g.journal.tab == 0) {
        float x0 = L.x + mx, y = L.y + lh * 0.35f;
        tx::draw(F_TYPE, "PRECINCT 7 - HOMICIDE", x0, y, fs(22), TYPED);
        tx::draw(F_TYPE, "CASE FILE 30-1112", x0, y + lh, fs(17), PAPER_DIM);
        y += lh * 2.2f;
        const char* F[8][2] = {{"VICTIM", "Anton Reznikov, 41"}, {"LOCATION", "Block 7, apt 106"}, {"REPORTED", "Tue 12 Nov 2030, 07:15"}, {"T.O.D.", "approx. 02:00 - 02:30"},
                               {"CAUSE", "blunt force trauma"}, {"SCENE", "SEALED. Forensics en route."}, {"ASSIGNED", "Det. (you)"}, {"STATUS", g.solved ? "CLOSED" : "OPEN"}};
        float col = tx::width(F_TYPE, "REPORTED", fs(16)) + 14 * U, statusY = y;
        for (auto& f : F) {
            if (string(f[0]) == "STATUS") statusY = y;
            tx::draw(F_TYPE, f[0], x0, y + lh * 0.12f, fs(16), PAPER_DIM);
            for (const string& ln : tx::wrap(F_TYPE, f[1], fs(17), mw - col)) { tx::draw(F_TYPE, ln, x0 + col, y + lh * 0.08f, fs(17), TYPED); y += lh; }
        }
        stamp(g.solved ? "CLOSED" : "OPEN", x0 + mw - 64 * U, statusY + lh * 0.45f, fs(22), g.solved ? Color{40, 110, 60, 225} : Color{176, 36, 32, 215}, -9);
        y += lh * 0.6f;
        const char* note = "Dept. gave me a talking watch. It stopped talking to me on the stairs. Swears like a docker. Fix takes a week. Pen and paper do not sulk.";
        int i = 0;
        for (const string& ln : tx::wrap(F_HAND, note, fsB, mw)) { handText(F_HAND, ln, x0, rowY(y + i * lh), fsB, INK, 10 + i); i++; }
        clip(L.x + L.width - 70 * U, L.y - 6, 22 * U, 46 * U);

        float rx = R.x + mx, ry = R.y + lh * 0.1f;
        handText(F_PEN, "OPEN LEADS", rx, ry, fs(34), RED_INK, 1); underline(rx, rx + tx::width(F_PEN, "OPEN LEADS", fs(34)), ry + fs(34) * 1.05f, 3, RED_INK);
        float cy = R.y + topOff; int hidden = 0;
        for (const string& id : g.book.topo) {
            const Clue& c = g.book.clue(id);
            if (cy > R.y + R.height - lh * 4.6f) break;
            float bs = fsB * 0.72f;
            if (c.found) {
                DrawRectangleLinesEx(Rectangle{rx, cy + lh * 0.2f, bs, bs}, 1.5f, a(INK, 150));
                check(rx + 2, cy + lh * 0.12f, bs, a(INK, 170));
                handText(F_HAND, c.title, rx + bs + 10 * U, rowY(cy), fsB, a(INK, 150), 20);
                strike(rx + bs + 8 * U, rx + bs + 12 * U + tx::width(F_HAND, c.title, fsB), cy + lh * 0.5f, 5, a(INK, 150));
                cy += lh;
            } else if (g.book.available(c)) {
                DrawRectangleLinesEx(Rectangle{rx, cy + lh * 0.2f, bs, bs}, 1.5f, INK);
                int j = 0; for (const string& ln : tx::wrap(F_HAND, c.hint, fsB, mw - bs - 12 * U)) { handText(F_HAND, ln, rx + bs + 10 * U, rowY(cy + j * lh), fsB, INK, 30 + j); j++; }
                cy += lh * j;
            } else hidden++;
        }
        if (hidden > 0) { handText(F_HAND, "...and things I haven't thought to ask yet.", rx, rowY(cy + lh * 0.2f), fsB, a(INK, 170), 55); }
        handText(F_PEN, "Clues so far: " + std::to_string(g.book.found.size()) + " / " + std::to_string(g.book.ids.size()), rx, rowY(R.y + R.height - lh * 3.5f), fs(25), INK, 60);
        if (g.book.canConfront() && !g.solved) handText(F_PEN, "Enough to lean on the man in the scarf.", rx, rowY(R.y + R.height - lh * 2.4f), fs(25), RED_INK, 61);
        else if (!g.solved) handText(F_PEN, "Not enough to accuse anyone. Not yet.", rx, rowY(R.y + R.height - lh * 2.4f), fs(25), a(INK, 190), 62);
    }
    // ------------------------------------------------------------ NOTES (one diary entry per clue, in the order they were written)
    else if (g.journal.tab == 1) {
        vector<Block> bl;
        handText(F_PEN, "NOTES", L.x + mx, L.y + lh * 0.1f, fs(34), RED_INK, 2); underline(L.x + mx, L.x + mx + tx::width(F_PEN, "NOTES", fs(34)), L.y + lh * 0.1f + fs(34) * 1.05f, 4, RED_INK);
        if (g.book.found.empty()) bl.push_back({3, [=](float x, float y, float) { handText(F_HAND, "Nothing yet.", x, rowY(y), fsB, INK, 70); handText(F_HAND, "Knock on doors. Look closer.", x, rowY(y + lh), fsB, INK, 71); }});
        for (const string& id : g.book.found) {
            const Clue& c = g.book.clue(id);
            vector<string> body = tx::wrap(F_HAND, c.text, fsB, mw);
            string head = fmtTime(c.minute) + "  " + c.title, src = "- " + c.source;
            bool fresh = c.fresh; int seed = (int)std::hash<string>()(id) & 255;
            bl.push_back({(int)body.size() + 3, [=](float x, float y, float w) {
                handText(F_PEN, head, x, rowY(y) - 4, fs(27), RED_INK, seed); underline(x, x + std::min(w, tx::width(F_PEN, head, fs(27))), y + lh * 0.92f, (uint32_t)seed, RED_INK, 1.3f);
                for (size_t i = 0; i < body.size(); i++) handText(F_HAND, body[i], x, rowY(y + lh * (float)(i + 1)), fsB, INK, seed + 3 + (int)i);
                handText(F_HAND, src, x + 16 * U, rowY(y + lh * (float)(body.size() + 1)), fsB * 0.88f, a(INK, 160), seed + 9);
                if (fresh && tx::width(F_PEN, head, fs(27)) < w - 80 * U) stamp("NEW", x + w - 34 * U, y + lh * 0.4f, fs(14), Color{176, 36, 32, 220}, -8);
            }});
            if (std::find(g.journal.seen.begin(), g.journal.seen.end(), id) == g.journal.seen.end()) g.journal.seen.push_back(id);
        }
        g.journal.spread = std::max(0, g.journal.spread);
        int maxSp = flowBlocks(bl, 0, L, R, topOff, lh, mx, mw);
        g.journal.spread = std::min(g.journal.spread, maxSp - 1);
        flowBlocks(bl, g.journal.spread, L, R, topOff, lh, mx, mw);
        total = maxSp;
        ring(R.x + R.width - 84 * U, R.y + R.height - 80 * U, 40 * U, Color{110, 70, 36, 90});   // a coffee ring
    }
    // ------------------------------------------------------------ PEOPLE: one "person of interest" form per spread
    else {
        vector<const Character*> met = metPeople(g);
        total = std::max<int>(1, (int)met.size());
        g.journal.spread = std::clamp(g.journal.spread, 0, total - 1);
        if (met.empty()) {
            handText(F_PEN, "PEOPLE", L.x + mx, L.y + lh * 0.1f, fs(34), RED_INK, 2);
            handText(F_HAND, "Nobody yet.", L.x + mx, rowY(L.y + topOff), fsB, INK, 72);
            handText(F_HAND, "Knock. Somebody always answers.", L.x + mx, rowY(L.y + topOff + lh), fsB, INK, 73);
        } else {
            const Character& n = *met[(size_t)g.journal.spread];
            float x0 = L.x + mx, y = L.y + lh * 0.25f;
            tx::draw(F_TYPE, "PERSON OF INTEREST", x0, y, fs(21), TYPED);
            DrawLineEx(Vector2{x0, y + fs(21) * 1.3f}, Vector2{x0 + mw, y + fs(21) * 1.3f}, 1.5f, a(TYPED, 150));
            y += lh * 1.55f;
            auto field = [&](const char* label, const string& value, FontId f, float size, Color c) {
                tx::draw(F_TYPE, label, x0, y + lh * 0.1f, fs(15), PAPER_DIM);
                float vx = x0 + tx::width(F_TYPE, "NAME", fs(15)) + 22 * U;
                vector<string> w = tx::wrap(f, value, size, mw - (vx - x0));
                handText(f, w[0], vx, y - (f == F_PEN ? 6.0f : 1.0f), size, c, 100 + (int)value.size());
                y += lh;
            };
            field("NAME", n.name, F_PEN, fs(30), INK);
            field("ROLE", n.role, F_HAND, fsB, INK);
            y += lh * 0.25f;
            // photo: a pencil sketch clipped to the page, a paper clip on the corner
            float phw = std::min(150 * U, mw * 0.40f), phh = lh * 6.4f;
            Rectangle ph{x0, y, phw, phh};
            DrawRectangleRec(Rectangle{ph.x + 3, ph.y + 4, ph.width, ph.height}, Color{0, 0, 0, 70});
            DrawRectangleRec(ph, Color{226, 220, 204, 255});
            DrawRectangleLinesEx(ph, 1.5f, a(TYPED, 130));
            sketch(n, ph.x + 8 * U, ph.y + 10 * U, ph.width - 16 * U, ph.height - 20 * U);
            clip(ph.x + phw - 34 * U, ph.y - 12 * U, 20 * U, 40 * U);
            tx::draw(F_TYPE, "DESCRIPTION", x0 + phw + 16 * U, y + lh * 0.05f, fs(15), PAPER_DIM);
            float tx0 = x0 + phw + 16 * U, tw = mw - phw - 16 * U; float ty = y + lh * 0.9f;
            for (const string& ln : tx::wrap(F_HAND, n.script.impression, fsB, tw)) { handText(F_HAND, ln, tx0, rowY(ty), fsB, INK, 120 + (int)ty); ty += lh; }
            y += phh + lh * 0.6f;
            tx::draw(F_TYPE, "NOTES", x0, y + lh * 0.1f, fs(15), PAPER_DIM); y += lh * 0.95f;
            if (n.notes.empty()) { handText(F_HAND, "Nothing worth writing down. Yet.", x0, rowY(y), fsB, a(INK, 150), 130); }
            for (const string& s : n.notes) {
                for (const string& ln : tx::wrap(F_HAND, "- " + s, fsB, mw)) { if (y > L.y + L.height - lh * 1.6f) break; handText(F_HAND, ln, x0, rowY(y), fsB, INK, 140 + (int)y); y += lh; }
            }
            handText(F_HAND, std::to_string(g.journal.spread + 1) + " of " + std::to_string(total) + " people met", L.x + L.width / 2 - 70 * U, rowY(L.y + L.height - lh * 0.95f), fsB * 0.85f, a(INK, 130), 8);

            // right page: the questions, ticked off as you ask them
            float rx = R.x + mx, ry = R.y + lh * 0.25f;
            tx::draw(F_TYPE, "QUESTIONS", rx, ry, fs(21), TYPED);
            DrawLineEx(Vector2{rx, ry + fs(21) * 1.3f}, Vector2{rx + mw, ry + fs(21) * 1.3f}, 1.5f, a(TYPED, 150));
            float cy = R.y + topOff; int locked = 0; float bs = fsB * 0.72f;
            for (const Topic& t : n.script.topics) {
                if (t.confront && !t.done) continue;
                bool ok = true; for (const string& rq : t.req) if (!g.book.has(rq)) ok = false;
                if (!t.done && !ok) { locked++; continue; }
                vector<string> w = tx::wrap(F_HAND, t.ask, fsB, mw - bs - 14 * U);
                if (cy + lh * (float)w.size() > R.y + R.height - lh * 2.2f) break;
                DrawRectangleLinesEx(Rectangle{rx, cy + lh * 0.2f, bs, bs}, 1.5f, a(INK, t.done ? 140 : 230));
                if (t.done) check(rx + 2, cy + lh * 0.12f, bs, a(INK, 190));
                for (size_t j = 0; j < w.size(); j++) {
                    handText(F_HAND, w[j], rx + bs + 10 * U, rowY(cy + lh * (float)j), fsB, a(INK, t.done ? 140 : 255), 150 + (int)j);
                    if (t.done) strike(rx + bs + 8 * U, rx + bs + 12 * U + tx::width(F_HAND, w[j], fsB), cy + lh * ((float)j + 0.52f), 7 + (uint32_t)j, a(INK, 140));
                }
                cy += lh * (float)w.size();
            }
            if (locked > 0) handText(F_HAND, locked == 1 ? "...and one thing I can't ask yet." : "...and " + std::to_string(locked) + " things I can't ask yet.", rx, rowY(cy + lh * 0.3f), fsB, a(INK, 170), 160);
        }
    }

    // page numbers (notes) and key hints
    if (g.journal.tab == 1) {
        handText(F_HAND, std::to_string(g.journal.spread * 2 + 1), L.x + L.width / 2, rowY(L.y + L.height - lh * 0.95f), fsB * 0.85f, a(INK, 130), 8);
        handText(F_HAND, std::to_string(g.journal.spread * 2 + 2), R.x + R.width / 2, rowY(R.y + R.height - lh * 0.95f), fsB * 0.85f, a(INK, 130), 9);
    }
    if (g.settings.hints) {
        string hint = "Left / Right  tab      1-4  tab" + string(total > 1 ? "      Up / Down  turn page" : "") + "      J / Esc  close the journal";
        tx::drawC(F_HAND, hint, ww / 2.0f, by + bh + 18 * U, fs(18), Color{176, 162, 132, 255});
    }
}

// ---------------------------------------------------------------- the pin board
void Ui::drawBoard(Game& g, int ww, int wh) {
    boardHits.clear();
    float savedT = T; T = std::min(T, U * 1.15f);                                // the board is crowded: text is not scaled up as far as elsewhere
    struct Restore { float& t; float v; ~Restore() { t = v; } } restoreT{T, savedT};
    // wall behind
    DrawRectangleGradientV(0, 0, ww, wh, Color{20, 26, 38, 255}, Color{10, 13, 20, 255});
    for (float x = 0; x < ww; x += 54 * U) DrawRectangle((int)x, 0, std::max(1, (int)(2 * U)), wh, Color{255, 255, 255, 5});   // wallpaper stripes
    float tabH = 34 * U, fy = std::max(60.0f * U, wh * 0.095f);
    float fh = wh * 0.70f, fw = ww * 0.93f, fx = (ww - fw) / 2, ft = 20 * U;
    Rectangle FR{fx, fy, fw, fh}, B{fx + ft, fy + ft, fw - 2 * ft, fh - 2 * ft};

    // desk below the board
    float dy = FR.y + FR.height - 2;
    tile(deskTex, Rectangle{0, dy, (float)ww, wh - dy}, 2.4f * U, WHITE);
    DrawRectangleGradientV(0, (int)dy, ww, (int)(26 * U), Color{0, 0, 0, 170}, Color{0, 0, 0, 0});
    DrawRectangle(0, (int)dy, ww, (int)(3 * U), Color{20, 12, 8, 255});

    // frame: wood with bevels, then the cork inside it
    tile(woodTex, FR, 1.4f * U, WHITE);
    DrawRectangleLinesEx(FR, 2, Color{16, 9, 5, 255});
    DrawRectangleLinesEx(Rectangle{FR.x + 2, FR.y + 2, FR.width - 4, FR.height - 4}, 2, Color{190, 140, 92, 90});
    tile(corkTex, B, 1.5f * U, WHITE);
    DrawRectangleGradientV((int)B.x, (int)B.y, (int)B.width, (int)(18 * U), Color{0, 0, 0, 130}, Color{0, 0, 0, 0});    // inner shadow
    DrawRectangleGradientH((int)B.x, (int)B.y, (int)(14 * U), (int)B.height, Color{0, 0, 0, 100}, Color{0, 0, 0, 0});
    DrawRectangleGradientH((int)(B.x + B.width - 10 * U), (int)B.y, (int)(10 * U), (int)B.height, Color{0, 0, 0, 0}, Color{0, 0, 0, 70});
    DrawRectangleGradientV((int)B.x, (int)(B.y + B.height - 10 * U), (int)B.width, (int)(10 * U), Color{0, 0, 0, 0}, Color{0, 0, 0, 90});
    for (int i = 0; i < 4; i++) {                                                // brass screws in the corners
        float sx = (i & 1) ? FR.x + FR.width - ft / 2 : FR.x + ft / 2, sy = (i & 2) ? FR.y + FR.height - ft / 2 : FR.y + ft / 2;
        DrawCircle((int)sx, (int)sy, ft * 0.3f, Color{176, 148, 82, 255}); DrawLineEx(Vector2{sx - ft * 0.2f, sy - ft * 0.1f}, Vector2{sx + ft * 0.2f, sy + ft * 0.1f}, 1.5f, Color{60, 44, 20, 255});
    }

    // ---- layout inside the board
    vector<const Character*> met = metPeople(g);
    float peopleW = met.empty() ? 0.0f : std::clamp(B.width * 0.26f, 190 * U, 330 * U);
    Rectangle P{B.x + 12 * U, B.y + 12 * U, std::max(0.0f, peopleW - 12 * U), B.height - 24 * U};
    Rectangle C{B.x + peopleW + 8 * U, B.y + 12 * U, B.width - peopleW - 20 * U, B.height - 24 * U};
    float bandH = C.height * 0.25f;
    Rectangle D{C.x, C.y + bandH + 6 * U, C.width, C.height - bandH - 6 * U};
    Vector2 mouse = GetMousePosition();
    int hoverClue = -1, hoverPerson = -1;

    // ---- the headline clipping and the photo of the scene (top of the clue area)
    float nw = std::min(C.width * 0.46f, 430 * U), nh = bandH * 0.94f;
    float vw = std::min(C.width * 0.30f, 250 * U);
    Rectangle vicR{C.x + 6 * U, C.y + 2 * U, vw, bandH * 0.98f};
    Rectangle newsR{C.x + C.width - nw - 10 * U, C.y + 4 * U, nw, nh};
    {
        Xf t(newsR.x + nw / 2, newsR.y + nh / 2, -1.3f);
        Rectangle r{-nw / 2, -nh / 2, nw, nh};
        shadowRect(r, 4, 150);
        DrawRectangleRec(r, Color{214, 210, 196, 255});
        for (int i = 0; i < 40; i++) DrawRectangle((int)(r.x + rnd((uint32_t)i, 1) * r.width), (int)(r.y + rnd((uint32_t)i, 2) * r.height), 2, 2, Color{190, 184, 168, 255});
        tx::draw(F_TYPE, "THE BLOCK 7 GAZETTE", r.x + 10 * U, r.y + 6 * U, fs(14), Color{70, 66, 58, 255});
        DrawLineEx(Vector2{r.x + 8 * U, r.y + 8 * U + fs(14)}, Vector2{r.x + r.width - 8 * U, r.y + 8 * U + fs(14)}, 1.5f, Color{60, 56, 50, 255});
        vector<string> hl = tx::wrap(F_TYPE, "RESIDENT FOUND DEAD IN APARTMENT 106", fs(27), r.width - 20 * U);
        float hy = r.y + 14 * U + fs(14);
        for (const string& s : hl) { tx::draw(F_TYPE, s, r.x + 10 * U, hy, fs(27), Color{32, 30, 26, 255}); hy += fs(27) * 1.08f; }
        for (float yy = hy + 4 * U; yy < r.y + r.height - 8 * U; yy += 7 * U) DrawRectangle((int)(r.x + 10 * U), (int)yy, (int)(r.width * (0.5f + 0.4f * rnd((uint32_t)yy, 9))), 2, Color{120, 116, 104, 255});
        tape(-nw * 0.32f, -nh / 2 + 2, 52 * U, 16 * U, -8); tape(nw * 0.34f, -nh / 2 + 2, 52 * U, 16 * U, 6);
    }
    {
        Xf t(vicR.x + vicR.width / 2, vicR.y + vicR.height / 2, 2.4f);
        float w = vicR.width, h = vicR.height; Rectangle r{-w / 2, -h / 2, w, h};
        shadowRect(r, 4, 150);
        DrawRectangleRec(r, Color{238, 234, 224, 255});
        Rectangle in{r.x + 8 * U, r.y + 8 * U, r.width - 16 * U, r.height - 8 * U - fs(26)};
        DrawRectangleRec(in, Color{58, 56, 54, 255});
        float dw = in.width * 0.34f, dh = in.height * 0.82f, dx = in.x + in.width / 2 - dw / 2, dyy = in.y + in.height - dh;   // the door of 106
        DrawRectangle((int)dx, (int)dyy, (int)dw, (int)dh, Color{38, 30, 26, 255}); DrawRectangleLines((int)dx, (int)dyy, (int)dw, (int)dh, Color{110, 100, 88, 255});
        DrawCircle((int)(dx + dw / 2), (int)(dyy + dh * 0.28f), 3 * U, Color{150, 150, 140, 255});
        DrawCircle((int)(dx + dw * 0.82f), (int)(dyy + dh * 0.58f), 2.5f * U, Color{150, 140, 100, 255});
        tx::drawC(F_TYPE, "106", dx + dw / 2, dyy + dh * 0.4f, fs(16), Color{160, 150, 130, 255});
        for (int i = 0; i < 2; i++) {                                              // crime scene tape
            Xf t2(in.x + in.width / 2, in.y + in.height * (0.35f + 0.28f * i), i ? 14.0f : -12.0f);
            DrawRectangle((int)(-in.width * 0.62f), (int)(-5 * U), (int)(in.width * 1.24f), (int)(10 * U), Color{226, 190, 40, 255});
            for (float s = -in.width * 0.6f; s < in.width * 0.6f; s += 12 * U) DrawRectangle((int)s, (int)(-5 * U), (int)(5 * U), (int)(10 * U), Color{30, 28, 24, 255});
        }
        tx::drawC(F_PEN, "Anton R. - apt 106", 0, r.y + r.height - fs(26) - 1, fs(24), Color{40, 36, 56, 255});
        tape(0, -h / 2 + 2, 50 * U, 16 * U, 3);
    }
    Vector2 vicPin{vicR.x + vicR.width * 0.82f, vicR.y + vicR.height - 5 * U};

    // ---- clue cards laid out in columns by depth (left = where the case starts)
    int maxD = 0; for (const string& id : g.book.ids) maxD = std::max(maxD, g.book.clue(id).depth);
    vector<vector<string>> cols((size_t)maxD + 1);
    for (const string& id : g.book.ids) cols[(size_t)g.book.clue(id).depth].push_back(id);
    size_t maxN = 1; for (auto& c : cols) maxN = std::max(maxN, c.size());
    float cw = std::min(D.width / (float)cols.size() * 0.80f, 230 * U), ch = std::min(D.height / (float)maxN * 0.84f, 156 * U);
    struct Card { Rectangle r; float rot; Vector2 pinAt; };
    std::unordered_map<string, Card> card;
    for (size_t d = 0; d < cols.size(); d++)
        for (size_t j = 0; j < cols[d].size(); j++) {
            float cx = D.x + D.width * ((float)d + 0.5f) / (float)cols.size(), cy = D.y + D.height * ((float)j + 0.5f) / (float)cols[d].size();
            float jx = (rnd((uint32_t)d, (uint32_t)j, 3) - 0.5f) * 0.12f * cw, jy = (rnd((uint32_t)d, (uint32_t)j, 4) - 0.5f) * 0.10f * ch;
            Card c; c.r = Rectangle{cx - cw / 2 + jx, cy - ch / 2 + jy, cw, ch}; c.rot = (rnd((uint32_t)d, (uint32_t)j, 5) - 0.5f) * 5.0f;
            c.pinAt = Vector2{cx + jx, c.r.y + 9 * U};
            card[cols[d][j]] = c;
        }
    // strings go under the cards (and under the pins)
    for (const string& id : g.book.ids) {
        const Clue& c = g.book.clue(id);
        if (c.depth == 0) redString(vicPin, card[id].pinAt, 10 * U, Color{150, 34, 30, 170}, 1.7f);
        for (const string& r : c.req) {
            bool lit = g.book.has(r) && c.found;
            redString(card[r].pinAt, card[id].pinAt, (lit ? 12.0f : 18.0f) * U, lit ? Color{200, 34, 30, 255} : Color{150, 34, 30, 175}, lit ? 2.6f : 1.8f);
        }
    }
    pin(vicPin.x, vicPin.y, 6 * U, Color{196, 36, 32, 255});
    int idx = 0;
    for (const string& id : g.book.ids) {
        const Clue& c = g.book.clue(id); const Card& cd = card[id];
        float cx = cd.r.x + cd.r.width / 2, cy = cd.r.y + cd.r.height / 2;
        Xf t(cx, cy, cd.rot);
        Rectangle r{-cd.r.width / 2, -cd.r.height / 2, cd.r.width, cd.r.height};
        uint32_t style = hash32((uint32_t)std::hash<string>()(id), 3, 3) % 4;
        float pad = 10 * U;
        if (c.found) {
            Color paper = c.autoFound ? Color{206, 222, 236, 255} : style == 0 ? Color{244, 238, 220, 255} : style == 1 ? Color{250, 230, 110, 255} : style == 2 ? Color{248, 190, 200, 255} : Color{176, 224, 232, 255};
            bool index = !c.autoFound && style == 0;
            shadowRect(r, 4, 170);
            DrawRectangleRec(r, paper);
            if (index) { DrawRectangle((int)r.x, (int)(r.y + 24 * U), (int)r.width, 2, Color{196, 70, 60, 200}); for (float yy = r.y + 24 * U + 16 * U; yy < r.y + r.height - 4; yy += 16 * U) DrawLine((int)r.x + 3, (int)yy, (int)(r.x + r.width - 3), (int)yy, Color{110, 140, 190, 90}); }
            else DrawRectangleGradientV((int)r.x, (int)(r.y + r.height * 0.75f), (int)r.width, (int)(r.height * 0.25f), a(paper, 0), a(shade(paper, 0.85f), 200));
            vector<string> tl = tx::wrap(F_PEN, c.title, fs(25), r.width - 2 * pad);
            float ty = r.y + 18 * U;
            for (size_t i = 0; i < tl.size() && i < 2; i++) { tx::draw(F_PEN, tl[i], r.x + pad, ty, fs(25), RED_INK); ty += fs(25) * 0.92f; }
            tx::draw(F_HAND, fmtTime(c.minute), r.x + pad, ty + 2 * U, fs(17), a(INK, 210)); ty += fs(17) * 1.15f;
            int j = 0; for (const string& ln : tx::wrap(F_HAND, c.source, fs(16), r.width - 2 * pad)) { if (j++ < 2 && ty + fs(16) < r.y + r.height) { tx::draw(F_HAND, ln, r.x + pad, ty, fs(16), a(TYPED, 190)); ty += fs(16) * 1.05f; } }
            if (c.autoFound) stamp("DEDUCTION", r.x + r.width - 62 * U, r.y + r.height - 18 * U, fs(13), Color{36, 84, 130, 215}, -6);
            if (c.fresh && std::fmod(g.time, 1.2f) < 0.8f) stamp("NEW", r.x + r.width - 30 * U, r.y + 20 * U, fs(14), Color{176, 36, 32, 230}, 8);
            if (style == 1 && !c.autoFound) tape(0, -r.height / 2 + 1, 46 * U, 14 * U, 4);
        } else if (g.book.available(c)) {
            shadowRect(r, 4, 150);
            DrawRectangleRec(r, Color{250, 232, 120, 255});
            DrawRectangleGradientV((int)r.x, (int)(r.y + r.height * 0.7f), (int)r.width, (int)(r.height * 0.3f), Color{250, 232, 120, 0}, Color{216, 190, 70, 200});
            tx::draw(F_PEN, "?", r.x + pad, r.y + 10 * U, fs(36), RED_INK);
            float ty = r.y + 12 * U; int j = 0;
            vector<string> hl = tx::wrap(F_SCRAWL, c.hint, fs(21), r.width - 2 * pad - 24 * U);
            int maxL = std::max(1, (int)((r.height - 22 * U) / (fs(21) * 0.92f)));
            for (const string& ln : hl) {
                if (j >= maxL) break;
                string s = ln; if (j == maxL - 1 && (int)hl.size() > maxL) s += " ...";
                tx::draw(F_SCRAWL, s, r.x + pad + 24 * U, ty, fs(21), a(INK, 230)); ty += fs(21) * 0.92f; j++;
            }
        } else {
            DrawRectangleRec(Rectangle{r.x + 3, r.y + 4, r.width, r.height}, Color{0, 0, 0, 70});
            DrawRectangleRec(r, Color{150, 132, 106, 190});
            for (float yy = r.y + 6 * U; yy < r.y + r.height - 4; yy += 9 * U) DrawLine((int)r.x + 4, (int)yy, (int)(r.x + r.width - 4), (int)yy, Color{110, 92, 70, 60});
            tx::drawC(F_TYPE, "???", 0, -fs(26) / 2, fs(26), Color{70, 54, 40, 200});
        }
        pin(0, -r.height / 2 + 9 * U, 7 * U, idx % 3 == 0 ? Color{196, 36, 32, 255} : idx % 3 == 1 ? Color{40, 100, 170, 255} : Color{40, 150, 70, 255});
        if (c.found && std::find(g.journal.seen.begin(), g.journal.seen.end(), id) == g.journal.seen.end()) g.journal.seen.push_back(id);
        if (c.found) boardHits.push_back({cd.r, 0, idx});
        if (c.found && CheckCollisionPointRec(mouse, cd.r)) hoverClue = idx;
        idx++;
    }

    // ---- the people you have met: polaroids on the left
    if (!met.empty()) {
        float tapeH = fs(20) * 1.5f;
        Rectangle PL{P.x, P.y + tapeH + 4 * U, P.width, P.height - tapeH - 4 * U};
        int bestCols = 1; float bestS = 0;
        for (int cl = 1; cl <= 4; cl++) {
            int rows = ((int)met.size() + cl - 1) / cl;
            float s = std::min(PL.width / cl / 112.0f, PL.height / rows / 140.0f);
            if (s > bestS) { bestS = s; bestCols = cl; }
        }
        float s = std::min(bestS, 1.35f * U / 1.0f);
        float cellW = PL.width / bestCols, cellH = PL.height / (((int)met.size() + bestCols - 1) / bestCols);
        // label strip
        {
            Xf t(P.x + P.width / 2, P.y + tapeH / 2, -1.2f);
            float w = tx::width(F_TYPE, "WHO'S WHO", fs(20)) + 36 * U;
            DrawRectangleRec(Rectangle{-w / 2 + 2, -tapeH / 2 + 3, w, tapeH}, Color{0, 0, 0, 70});
            DrawRectangleRec(Rectangle{-w / 2, -tapeH / 2, w, tapeH}, Color{232, 226, 204, 255});
            tx::drawC(F_TYPE, "WHO'S WHO", 0, -fs(20) / 2, fs(20), Color{40, 34, 28, 255});
        }
        for (size_t i = 0; i < met.size(); i++) {
            const Character& n = *met[i];
            int cl = (int)i % bestCols, rw = (int)i / bestCols;
            float pw = 100 * s, ph = 124 * s;
            float cx = PL.x + cellW * (cl + 0.5f) + (rnd((uint32_t)i, 1, 8) - 0.5f) * 6 * U, cy = PL.y + cellH * (rw + 0.5f) + (rnd((uint32_t)i, 2, 8) - 0.5f) * 6 * U;
            Xf t(cx, cy, (rnd((uint32_t)i, 3, 8) - 0.5f) * 8.0f);
            Rectangle r{-pw / 2, -ph / 2, pw, ph};
            shadowRect(r, 3, 160);
            DrawRectangleRec(r, Color{240, 236, 226, 255});
            Rectangle in{r.x + 6 * s, r.y + 6 * s, r.width - 12 * s, r.height - 12 * s - 24 * s};
            DrawRectangleRec(in, Color{214, 208, 194, 255});
            DrawRectangleGradientV((int)in.x, (int)in.y, (int)in.width, (int)in.height, Color{0, 0, 0, 0}, Color{0, 0, 0, 40});
            sketch(n, in.x + 3 * s, in.y + 3 * s, in.width - 6 * s, in.height - 6 * s);
            string nm = n.name; float nsz = fs(21) * std::min(1.0f, s * 1.1f);
            while (nsz > fs(14) && tx::width(F_PEN, nm, nsz) > r.width - 6 * s) nsz -= 1;
            tx::drawC(F_PEN, nm, 0, r.y + r.height - 24 * s + (24 * s - nsz) * 0.2f - 2, nsz, Color{40, 36, 58, 255});
            pin(0, r.y + 4 * s, 6 * U, i % 3 == 0 ? Color{40, 100, 170, 255} : i % 3 == 1 ? Color{196, 36, 32, 255} : Color{226, 190, 50, 255});
            Rectangle hit{cx - pw / 2, cy - ph / 2, pw, ph};
            boardHits.push_back({hit, 1, (int)i});
            if (CheckCollisionPointRec(mouse, hit)) hoverPerson = (int)i;
        }
    }

    // ---- things on the desk: a magnifying glass and a notepad
    {
        float mx = ww * 0.60f, my = dy + (wh - dy) * 0.52f;
        Xf t(mx, my, -35);
        DrawRectangleRounded(Rectangle{-6 * U + 3, 30 * U + 4, 12 * U, 74 * U}, 0.5f, 6, Color{0, 0, 0, 80});
        DrawRectangleRounded(Rectangle{-6 * U, 30 * U, 12 * U, 74 * U}, 0.5f, 6, Color{40, 28, 22, 255});
        DrawRing(Vector2{0, 0}, 34 * U, 42 * U, 0, 360, 36, Color{150, 120, 60, 255});
        DrawCircle(0, 0, 34 * U, Color{200, 220, 230, 60});
        glow((int)(-10 * U), (int)(-12 * U), 14 * U, Color{255, 255, 255, 110}, Color{255, 255, 255, 0});
    }
    {
        Xf t(ww * 0.78f, dy + (wh - dy) * 0.50f, 7);
        float w = 150 * U, h = 90 * U;
        DrawRectangle((int)(-w / 2 + 4), (int)(-h / 2 + 5), (int)w, (int)h, Color{0, 0, 0, 90});
        DrawRectangle((int)(-w / 2), (int)(-h / 2), (int)w, (int)h, Color{238, 228, 196, 255});
        for (float yy = -h / 2 + 18 * U; yy < h / 2 - 4; yy += 14 * U) DrawLine((int)(-w / 2 + 4), (int)yy, (int)(w / 2 - 4), (int)yy, Color{110, 140, 190, 110});
        tx::draw(F_SCRAWL, "who had a key?", -w / 2 + 12 * U, -h / 2 + 2 * U, fs(20), a(INK, 220));
        tx::draw(F_SCRAWL, "the scarf again", -w / 2 + 12 * U, -h / 2 + 2 * U + 14 * U, fs(20), a(INK, 220));
    }
    // mug on the left
    {
        float mx = ww * 0.12f, my = dy + (wh - dy) * 0.50f;
        ring(mx + 28 * U, my + 40 * U, 38 * U, Color{70, 40, 18, 140});
        DrawEllipse((int)(mx + 5 * U), (int)(my + 50 * U), 36 * U, 12 * U, Color{0, 0, 0, 90});
        DrawRectangleRounded(Rectangle{mx - 30 * U, my - 24 * U, 60 * U, 70 * U}, 0.2f, 8, Color{222, 216, 202, 255});
        DrawRectangleRounded(Rectangle{mx - 30 * U, my - 24 * U, 18 * U, 70 * U}, 0.2f, 8, Color{244, 240, 228, 255});
        DrawEllipse((int)mx, (int)(my - 24 * U), 30 * U, 8 * U, Color{40, 22, 12, 255});
        DrawRing(Vector2{mx + 32 * U, my + 8 * U}, 11 * U, 17 * U, -90, 90, 20, Color{208, 202, 188, 255});
        for (int i = 0; i < 3; i++) {
            float k = std::fmod(g.time * 0.35f + i * 0.33f, 1.0f);
            DrawCircle((int)(mx - 10 * U + i * 10 * U + std::sin(g.time + i * 2) * 4 * U), (int)(my - 36 * U - k * 50 * U), (3 + k * 7) * U, Color{220, 220, 230, (unsigned char)(55 * (1 - k))});
        }
    }

    // ---- the lamp's light and the dark room
    BeginBlendMode(BLEND_ADDITIVE);
    glow((int)(ww * 0.72f), (int)(FR.y + 10 * U), std::max(ww, wh) * 0.75f, Color{110, 80, 36, 100}, Color{0, 0, 0, 0});
    EndBlendMode();
    {
        float lx = ww * 0.86f;                                                 // the lamp head, hanging in from the top
        DrawLineEx(Vector2{lx + 80 * U, -10}, Vector2{lx + 40 * U, FR.y * 0.35f}, 6 * U, Color{18, 18, 22, 255});
        DrawTriangle(Vector2{lx - 60 * U, FR.y * 0.62f}, Vector2{lx + 70 * U, FR.y * 0.62f}, Vector2{lx + 30 * U, 0}, Color{24, 24, 30, 255});
        DrawTriangle(Vector2{lx - 60 * U, FR.y * 0.62f}, Vector2{lx + 30 * U, 0}, Vector2{lx - 18 * U, 0}, Color{24, 24, 30, 255});
        DrawEllipse((int)(lx + 5 * U), (int)(FR.y * 0.62f), 65 * U, 5 * U, Color{255, 236, 170, 255});
    }
    vignette(ww, wh, 190);
    drawTabs(g, FR.x + 20 * U, FR.y, tabH);

    // ---- pop-up: read the card you are pointing at
    if (hoverClue >= 0 || hoverPerson >= 0) {
        string head, sub, body; FontId bf = F_HAND;
        if (hoverClue >= 0) { const Clue& c = g.book.clue(g.book.ids[(size_t)hoverClue]); head = c.title; sub = fmtTime(c.minute) + "  -  " + c.source; body = c.text; }
        else { const Character& n = *met[(size_t)hoverPerson]; head = n.name; sub = n.role; body = n.script.impression; for (const string& s : n.notes) body += "  - " + s; }
        float pw = std::min(380 * U, ww * 0.36f), size = fs(22);
        vector<string> lines = tx::wrap(bf, body, size, pw - 28 * U);
        float ph = 20 * U + fs(30) * 1.0f + fs(17) * 1.5f + lines.size() * size * 1.22f + 18 * U;
        float px = mouse.x + 22 * U, py = mouse.y + 16 * U;
        if (px + pw > ww - 8) px = mouse.x - pw - 22 * U;
        py = std::clamp(py, 8.0f, (float)wh - ph - 8);
        shadowRect(Rectangle{px, py, pw, ph}, 6, 200);
        DrawRectangle((int)px, (int)py, (int)pw, (int)ph, Color{244, 236, 208, 255});
        DrawRectangleLinesEx(Rectangle{px, py, pw, ph}, 1.5f, a(TYPED, 120));
        float y = py + 12 * U;
        tx::draw(F_PEN, head, px + 14 * U, y, fs(30), RED_INK); y += fs(30) * 1.0f;
        tx::draw(F_TYPE, sub, px + 14 * U, y, fs(14), PAPER_DIM); y += fs(17) * 1.5f;
        for (const string& ln : lines) { tx::draw(bf, ln, px + 14 * U, y, size, INK); y += size * 1.22f; }
    }
    if (g.settings.hints) tx::drawC(F_HAND, "Point at a card or a photo to read it      Left / Right  tab      J / Esc  close", ww / 2.0f, wh - fs(19) * 1.7f, fs(19), Color{176, 162, 132, 255});
}

void Ui::drawJournal(Game& g, int ww, int wh) {
    if (g.journal.tab == 3) drawBoard(g, ww, wh);
    else drawNotebook(g, ww, wh);
}
