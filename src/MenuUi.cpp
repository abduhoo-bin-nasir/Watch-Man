// MenuUi.cpp - draws the title screen, pause menu, settings, controls and the confirm box. Logic is in Menu.cpp.
#include "Ui.h"
#include "Game.h"
#include "UiKit.h"

using namespace kit;

namespace {
const Color PANEL{14, 15, 20, 242}, BRASS{198, 150, 70, 255}, TEXT_LIGHT{238, 230, 210, 255}, DIMTXT{150, 146, 136, 255};
}

void Ui::drawMenu(Game& g, int ww, int wh) {
    Menu& m = g.menu;
    bool title = g.mode == M_TITLE;
    vector<MenuRow> rows = m.rows(g.settings);
    m.rects.assign(rows.size(), Rectangle{0, 0, 0, 0}); m.tracks.assign(rows.size(), Rectangle{0, 0, 0, 0});
    m.rectsPage = m.page; m.rectsValid = true;
    int cur = m.sel;

    // backdrop: the world, darkened (left side darker on the title so the text is easy to read)
    if (title && m.page == MP_TITLE) {
        DrawRectangleGradientH(0, 0, (int)(ww * 0.62f), wh, Color{3, 4, 7, 236}, Color{3, 4, 7, 150});
        DrawRectangle((int)(ww * 0.62f), 0, ww - (int)(ww * 0.62f), wh, Color{3, 4, 7, 150});
    } else DrawRectangle(0, 0, ww, wh, Color{3, 4, 7, (unsigned char)(m.page == MP_PAUSE ? 170 : 205)});
    vignette(ww, wh, 150);

    if (m.page == MP_TITLE || m.page == MP_PAUSE) {
        float x0 = title ? std::max(40 * U, ww * 0.08f) : ww / 2.0f, y = wh * (title ? 0.20f : 0.24f);
        if (title) {
            tx::draw(F_TYPE, "WATCH-MAN", x0, y, fs(104), TEXT_LIGHT);
            tx::draw(F_TYPE, "WATCH-MAN", x0 + 3, y + 3, fs(104), a(RED_INK, 90));          // misregistered print
            handText(F_PEN, "Block 7.  Tuesday, 12 November 2030.  It has not stopped raining.", x0 + 6 * U, y + fs(112), fs(32), a(AMBER, 235), 7);
            underline(x0 + 6 * U, x0 + 6 * U + tx::width(F_PEN, "Block 7.  Tuesday, 12 November 2030.", fs(32)), y + fs(112) + fs(36), 3, a(RED_INK, 220), 2.0f);
            y += fs(112) + fs(86);
        } else {
            tx::drawC(F_TYPE, "PAUSED", x0, y, fs(70), TEXT_LIGHT);
            handText(F_PEN, "The case can wait. The rain won't.", x0 - tx::width(F_PEN, "The case can wait. The rain won't.", fs(28)) / 2, y + fs(78), fs(28), a(AMBER, 230), 4);
            y += fs(78) + fs(66);
        }
        float rh = fs(34) * 1.55f;
        for (size_t i = 0; i < rows.size(); i++) {
            float tw = tx::width(F_HAND, rows[i].label, fs(34));
            Rectangle r = title ? Rectangle{x0 - 14 * U, y, std::max(tw + 80 * U, 360 * U), rh} : Rectangle{x0 - std::max(tw, 180 * U) / 2 - 40 * U, y, std::max(tw, 180 * U) + 80 * U, rh};
            m.rects[i] = r;
            bool sel = (int)i == cur;
            if (sel) {
                DrawRectangleRec(r, a(AMBER, 34));
                DrawRectangle((int)r.x, (int)r.y, (int)(4 * U), (int)r.height, AMBER);
            }
            Color c = sel ? AMBER : Color{220, 212, 194, 255};
            if (title) tx::draw(F_HAND, rows[i].label, r.x + 24 * U, y + rh * 0.12f, fs(34), c);
            else tx::drawC(F_HAND, rows[i].label, x0, y + rh * 0.12f, fs(34), c);
            if (sel) underline(r.x + 24 * U, r.x + 24 * U + (title ? tw : r.width - 48 * U), y + rh * 0.92f, (uint32_t)i, a(RED_INK, 210), 2.0f);
            y += rh + 6 * U;
        }
        if (g.settings.hints) tx::draw(F_HAND, "Up / Down  choose     Enter  select     Mouse works too", title ? x0 : ww / 2.0f - tx::width(F_HAND, "Up / Down  choose     Enter  select     Mouse works too", fs(18)) / 2, wh - fs(18) * 2.2f, fs(18), DIMTXT);
        return;
    }

    // ---- panel pages
    float pw = std::min(m.page == MP_SETTINGS ? 1020.0f * U : (m.page == MP_CONTROLS ? 860.0f * U : 640.0f * U), (float)ww - 32 * U);
    float pad = 30 * U;
    if (m.page == MP_SETTINGS) {
        float rowH = fs(24) * 1.95f, headH = fs(19) * 2.0f;
        float colY[2] = {0, 0};
        for (const MenuRow& r : rows) { if (r.kind == RK_BUTTON) continue; colY[r.col] += r.kind == RK_HEADING ? headH : rowH; }
        float bodyH = std::max(colY[0], colY[1]), backH = fs(30) * 1.7f;
        float ph = pad * 2 + fs(44) + bodyH + backH + 12 * U, px = ((float)ww - pw) / 2, py = std::max(10.0f * U, ((float)wh - ph) / 2);
        DrawRectangle((int)px, (int)py, (int)pw, (int)ph, PANEL);
        DrawRectangleLinesEx(Rectangle{px, py, pw, ph}, 2, a(BRASS, 230));
        DrawRectangleLinesEx(Rectangle{px + 5, py + 5, pw - 10, ph - 10}, 1, a(BRASS, 70));
        tx::draw(F_TYPE, "SETTINGS", px + pad, py + pad * 0.7f, fs(34), TEXT_LIGHT);
        float cw = (pw - pad * 3) / 2, y0 = py + pad * 0.7f + fs(44);
        float cy[2] = {y0, y0};
        for (size_t i = 0; i < rows.size(); i++) {
            const MenuRow& r = rows[i];
            if (r.kind == RK_BUTTON) {                                           // Back
                float bw = std::max(tx::width(F_HAND, r.label, fs(30)) + 80 * U, 220 * U), bx = px + pw / 2 - bw / 2, by = py + ph - pad * 0.6f - backH;
                Rectangle br{bx, by, bw, backH}; m.rects[i] = br;
                bool sel = (int)i == cur;
                DrawRectangleLinesEx(br, 2, sel ? AMBER : a(BRASS, 120));
                if (sel) DrawRectangleRec(br, a(AMBER, 36));
                tx::drawC(F_HAND, r.label, bx + bw / 2, by + backH * 0.14f, fs(30), sel ? AMBER : Color{220, 212, 194, 255});
                continue;
            }
            float x = px + pad + r.col * (cw + pad);
            if (r.kind == RK_HEADING) {
                tx::draw(F_TYPE, r.label, x, cy[r.col] + headH * 0.3f, fs(19), a(BRASS, 255));
                DrawLine((int)x, (int)(cy[r.col] + headH * 0.3f + fs(19) * 1.25f), (int)(x + cw), (int)(cy[r.col] + headH * 0.3f + fs(19) * 1.25f), a(BRASS, 90));
                cy[r.col] += headH; continue;
            }
            Rectangle rr{x - 8 * U, cy[r.col], cw + 16 * U, rowH}; m.rects[i] = rr;
            bool sel = (int)i == cur;
            if (sel) { DrawRectangleRec(rr, a(AMBER, 30)); DrawRectangle((int)rr.x, (int)rr.y, (int)(3 * U), (int)rr.height, AMBER); }
            Color c = sel ? AMBER : Color{222, 214, 196, 255};
            float ty = cy[r.col] + rowH * 0.2f;
            tx::draw(F_HAND, r.label, x + 4 * U, ty, fs(24), c);
            float vx = x + cw;                                                   // right edge
            if (r.kind == RK_SLIDER) {
                float tw0 = cw * 0.36f, tx0 = vx - 62 * U - tw0 - 10 * U;
                Rectangle track{tx0, cy[r.col] + rowH * 0.5f - 4 * U, tw0, 8 * U}; m.tracks[i] = Rectangle{track.x, rr.y, track.width, rr.height};
                DrawRectangleRounded(track, 0.5f, 4, Color{50, 46, 40, 255});
                DrawRectangleRounded(Rectangle{track.x, track.y, std::max(8.0f * U, track.width * r.t), track.height}, 0.5f, 4, sel ? AMBER : a(BRASS, 200));
                DrawCircle((int)(track.x + track.width * r.t), (int)(track.y + track.height / 2), 10 * U, sel ? AMBER : Color{226, 214, 186, 255});
                tx::drawR(F_TYPE, r.value, vx, ty + 2, fs(19), c);
            } else if (r.kind == RK_TOGGLE) {
                bool on = r.value == "ON"; float tw0 = 64 * U, th0 = 28 * U;
                Rectangle pill{vx - tw0, cy[r.col] + rowH * 0.5f - th0 / 2, tw0, th0};
                DrawRectangleRounded(pill, 0.5f, 6, on ? Color{62, 120, 70, 255} : Color{70, 64, 58, 255});
                DrawCircle((int)(on ? pill.x + pill.width - th0 / 2 : pill.x + th0 / 2), (int)(pill.y + th0 / 2), th0 * 0.38f, Color{236, 228, 208, 255});
            } else {                                                              // choice
                string v = "<  " + r.value + "  >";
                tx::drawR(F_TYPE, v, vx, ty + 2, fs(19), c);
            }
            cy[r.col] += rowH;
        }
        if (g.settings.hints) tx::draw(F_HAND, "Left / Right  change      Esc  back", px + pad, py + ph + 8 * U, fs(17), DIMTXT);
        return;
    }
    if (m.page == MP_CONTROLS) {
        struct K { const char* k; const char* d; };
        static const K L1[] = {{"W  S  /  Up  Down", "walk forward / back"}, {"A  D", "step sideways"}, {"Left  Right", "turn"}, {"Tab", "mouse look on / off"},
                               {"PgUp  PgDn  Home", "look up / down / level"}, {"E", "knock, talk, use the lift, examine"}, {"P", "look through a peephole"}};
        static const K L2[] = {{"J", "open / close the journal"}, {"Left  Right  1-4", "journal tabs"}, {"Up  Down", "turn journal pages"}, {"Mouse", "point at board cards for details"},
                               {"Enter  /  E", "choose a question"}, {"M", "mute / unmute"}, {"Esc", "pause menu"}};
        float lh = fs(24) * 2.2f, ph = pad * 2 + fs(44) + lh * 7 + fs(30) * 1.7f + 14 * U, px = ((float)ww - pw) / 2, py = std::max(10.0f * U, ((float)wh - ph) / 2);
        shadowRect(Rectangle{px, py, pw, ph}, 8, 170);
        tile(paperTex, Rectangle{px, py, pw, ph}, 2.0f, WHITE);
        tx::draw(F_TYPE, "FIELD MANUAL", px + pad, py + pad * 0.7f, fs(34), TYPED);
        underline(px + pad, px + pad + tx::width(F_TYPE, "FIELD MANUAL", fs(34)), py + pad * 0.7f + fs(40), 2, RED_INK, 2.0f);
        float colW = (pw - pad * 3) / 2;
        for (int c = 0; c < 2; c++) {
            const K* L = c == 0 ? L1 : L2;
            for (int i = 0; i < 7; i++) {
                float x = px + pad + c * (colW + pad), y = py + pad * 0.7f + fs(52) + lh * i;
                tx::draw(F_TYPE, L[i].k, x, y, fs(19), RED_INK);
                vector<string> w = tx::wrap(F_HAND, L[i].d, fs(22), colW);
                tx::draw(F_HAND, w[0], x, y + fs(19) * 1.25f, fs(22), INK);
            }
        }
        float bw = 240 * U, bh = fs(30) * 1.7f, bx = px + pw / 2 - bw / 2, by = py + ph - pad * 0.5f - bh;
        m.rects[0] = Rectangle{bx, by, bw, bh};
        bool sel = cur == 0;
        DrawRectangleLinesEx(m.rects[0], 2, sel ? RED_INK : a(TYPED, 150));
        tx::drawC(F_HAND, "Back", bx + bw / 2, by + bh * 0.14f, fs(30), sel ? RED_INK : TYPED);
        return;
    }
    // confirm
    {
        string q = m.confirmFor == MA_NEWCASE ? "Throw away this case and start again?" : m.confirmFor == MA_TITLE ? "Go back to the main menu?" : "Leave the game?";
        string sub = m.confirmFor == MA_QUIT ? "Nothing is saved yet. Your progress will be lost." : "Your progress in this case will be lost.";
        float rh = fs(30) * 1.6f, ph = pad * 2 + fs(40) + fs(26) * 1.6f + rh * 2 + 16 * U, px = ((float)ww - pw) / 2, py = ((float)wh - ph) / 2;
        DrawRectangle((int)px, (int)py, (int)pw, (int)ph, PANEL);
        DrawRectangleLinesEx(Rectangle{px, py, pw, ph}, 2, a(BRASS, 230));
        tx::drawC(F_TYPE, q, px + pw / 2, py + pad * 0.8f, fs(26), TEXT_LIGHT);
        tx::drawC(F_HAND, sub, px + pw / 2, py + pad * 0.8f + fs(26) * 1.6f, fs(23), DIMTXT);
        float y = py + pad * 0.8f + fs(26) * 1.6f + fs(23) * 1.8f;
        for (size_t i = 0; i < rows.size(); i++) {
            Rectangle r{px + pw / 2 - 170 * U, y, 340 * U, rh}; m.rects[i] = r;
            bool sel = (int)i == cur;
            DrawRectangleLinesEx(r, 2, sel ? AMBER : a(BRASS, 110));
            if (sel) DrawRectangleRec(r, a(AMBER, 36));
            tx::drawC(F_HAND, rows[i].label, px + pw / 2, y + rh * 0.12f, fs(30), sel ? AMBER : Color{220, 212, 194, 255});
            y += rh + 8 * U;
        }
    }
}
