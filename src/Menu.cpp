// Menu.cpp - menu logic. See Menu.h.
#include "Menu.h"

string fpsText(int cap) { return cap == 0 ? "Unlimited" : std::to_string(cap) + " fps"; }

void Menu::open(MenuPage p, bool caseStarted) { page = p; back = p; sel = 0; started = caseStarted; dragging = -1; }

vector<MenuRow> Menu::rows(const Settings& s) const {
    vector<MenuRow> r;
    auto btn = [&](RowId id, const string& l) { MenuRow m; m.kind = RK_BUTTON; m.id = id; m.label = l; r.push_back(m); };
    auto head = [&](const string& l, int col) { MenuRow m; m.kind = RK_HEADING; m.label = l; m.col = col; r.push_back(m); };
    auto slider = [&](RowId id, const string& l, float t, const string& v, int col) { MenuRow m; m.kind = RK_SLIDER; m.id = id; m.label = l; m.t = t; m.value = v; m.col = col; r.push_back(m); };
    auto toggle = [&](RowId id, const string& l, bool on, int col) { MenuRow m; m.kind = RK_TOGGLE; m.id = id; m.label = l; m.value = on ? "ON" : "OFF"; m.col = col; r.push_back(m); };
    auto choice = [&](RowId id, const string& l, const string& v, int col) { MenuRow m; m.kind = RK_CHOICE; m.id = id; m.label = l; m.value = v; m.col = col; r.push_back(m); };
    auto pct = [](float v) { return std::to_string((int)std::lround(v * 100)) + "%"; };
    switch (page) {
        case MP_TITLE:
            btn(R_START, started ? "Continue the case" : "Open the case");
            if (started) btn(R_NEWCASE, "Start a new case");
            btn(R_SETTINGS, "Settings"); btn(R_CONTROLS, "Controls"); btn(R_QUIT, "Quit");
            break;
        case MP_PAUSE:
            btn(R_RESUME, "Resume"); btn(R_SETTINGS, "Settings"); btn(R_CONTROLS, "Controls");
            btn(R_NEWCASE, "Restart the case"); btn(R_TITLE, "Main menu"); btn(R_QUIT, "Quit the game");
            break;
        case MP_SETTINGS:
            head("SOUND", 0);
            slider(R_VOLUME, "Volume", s.master, pct(s.master), 0);
            head("CONTROLS", 0);
            slider(R_MOUSE, "Mouse look speed", (s.mouseSens - 0.3f) / 2.2f, pct(s.mouseSens), 0);
            head("INTERFACE", 0);
            slider(R_TEXT, "Text size", (s.textScale - 0.85f) / 0.65f, pct(s.textScale), 0);
            toggle(R_HINTS, "Key hints on screen", s.hints, 0);
            head("GRAPHICS", 1);
            toggle(R_FULLSCREEN, "Fullscreen", s.fullscreen, 1);
            toggle(R_VSYNC, "V-sync", s.vsync, 1);
            choice(R_FPS, "Frame limit", fpsText(s.fpsCap), 1);
            slider(R_BRIGHT, "Brightness", (s.brightness - 0.7f) / 0.7f, pct(s.brightness), 1);
            choice(R_SMOOTH, "Picture", s.smooth ? "Smooth" : "Crisp pixels", 1);
            toggle(R_SCAN, "Scanlines", s.scanlines, 1);
            btn(R_BACK, "Back");
            break;
        case MP_CONTROLS: btn(R_BACK, "Back"); break;
        case MP_CONFIRM: btn(R_YES, "Yes"); btn(R_NO, "No, go back"); break;
    }
    return r;
}

MenuAction Menu::setSlider(RowId id, float t, Settings& s) {
    t = std::clamp(t, 0.0f, 1.0f);
    switch (id) {
        case R_VOLUME: s.master = std::round(t * 20.0f) / 20.0f; break;
        case R_MOUSE: s.mouseSens = 0.3f + std::round(t * 22.0f) / 10.0f; break;
        case R_BRIGHT: s.brightness = 0.7f + std::round(t * 14.0f) / 20.0f; break;
        case R_TEXT: s.textScale = 0.85f + std::round(t * 13.0f) / 20.0f; break;
        default: return MA_NONE;
    }
    s.clampAll();
    return MA_CHANGED;
}

MenuAction Menu::adjust(RowId id, int dir, Settings& s) {
    switch (id) {
        case R_VOLUME: return setSlider(id, s.master + dir * 0.05f, s);
        case R_MOUSE: return setSlider(id, (s.mouseSens - 0.3f) / 2.2f + dir * 0.1f, s);
        case R_BRIGHT: return setSlider(id, (s.brightness - 0.7f) / 0.7f + dir * 0.05f / 0.7f, s);
        case R_TEXT: return setSlider(id, (s.textScale - 0.85f) / 0.65f + dir * 0.05f / 0.65f, s);
        case R_FULLSCREEN: s.fullscreen = !s.fullscreen; return MA_CHANGED;
        case R_VSYNC: s.vsync = !s.vsync; return MA_CHANGED;
        case R_SMOOTH: s.smooth = !s.smooth; return MA_CHANGED;
        case R_SCAN: s.scanlines = !s.scanlines; return MA_CHANGED;
        case R_HINTS: s.hints = !s.hints; return MA_CHANGED;
        case R_FPS: {
            static const int caps[] = {30, 60, 120, 144, 0};
            int i = 0; for (int k = 0; k < 5; k++) if (caps[k] == s.fpsCap) i = k;
            s.fpsCap = caps[(i + 5 + (dir >= 0 ? 1 : -1)) % 5];
            return MA_CHANGED;
        }
        default: return MA_NONE;
    }
}

MenuAction Menu::activate(RowId id, Settings& s) {
    switch (id) {
        case R_START: return MA_START;
        case R_RESUME: return MA_RESUME;
        case R_NEWCASE: if (started || page == MP_PAUSE) { back = page; confirmFor = MA_NEWCASE; page = MP_CONFIRM; sel = 1; return MA_NONE; } return MA_NEWCASE;
        case R_TITLE: back = page; confirmFor = MA_TITLE; page = MP_CONFIRM; sel = 1; return MA_NONE;
        case R_QUIT: back = page; confirmFor = MA_QUIT; page = MP_CONFIRM; sel = 1; return MA_NONE;
        case R_SETTINGS: back = page; page = MP_SETTINGS; sel = 0; return MA_NONE;
        case R_CONTROLS: back = page; page = MP_CONTROLS; sel = 0; return MA_NONE;
        case R_BACK: { MenuAction a = page == MP_SETTINGS ? MA_SAVE : MA_NONE; page = back; sel = 0; return a; }
        case R_NO: page = back; sel = 0; return MA_NONE;
        case R_YES: { MenuAction a = confirmFor; page = back; sel = 0; return a; }
        default: return adjust(id, 1, s);
    }
    (void)s;
}

void Menu::normalize(const Settings& s) {                  // the cursor never rests on a heading
    vector<MenuRow> rw = rows(s);
    if (rw.empty()) { sel = 0; return; }
    sel = std::clamp(sel, 0, (int)rw.size() - 1);
    for (size_t k = 0; k < rw.size(); k++) { size_t i = ((size_t)sel + k) % rw.size(); if (rw[i].kind != RK_HEADING) { sel = (int)i; return; } }
}

MenuAction Menu::update(const Input& in, Settings& s) {
    vector<MenuRow> rw = rows(s);
    // interactive rows only (headings are skipped by the cursor)
    vector<int> idx; for (size_t i = 0; i < rw.size(); i++) if (rw[i].kind != RK_HEADING) idx.push_back((int)i);
    if (idx.empty()) return MA_NONE;
    sel = std::clamp(sel, 0, (int)rw.size() - 1);
    if (rw[(size_t)sel].kind == RK_HEADING) sel = idx[0];
    auto pos = [&]() { for (size_t k = 0; k < idx.size(); k++) if (idx[k] == sel) return (int)k; return 0; };
    MenuAction act = MA_NONE;
    MenuPage before = page;

    // mouse
    if (rectsValid && rectsPage == page && rects.size() == rw.size()) {
        for (size_t i = 0; i < rw.size(); i++) {
            if (rw[i].kind == RK_HEADING) continue;
            Rectangle r = rects[i];
            bool over = in.mx >= r.x && in.mx <= r.x + r.width && in.my >= r.y && in.my <= r.y + r.height;
            if (over && (in.mx != lastMx || in.my != lastMy || in.click)) sel = (int)i;
            if (over && in.click) {
                if (rw[i].kind == RK_SLIDER && tracks.size() == rw.size()) { dragging = (int)i; }
                else act = activate(rw[i].id, s);
            }
        }
        if (dragging >= 0 && dragging < (int)rw.size()) {
            if (in.mdown && tracks.size() == rw.size()) { const Rectangle& t = tracks[(size_t)dragging]; MenuAction a = setSlider(rw[(size_t)dragging].id, (in.mx - t.x) / std::max(1.0f, t.width), s); if (a != MA_NONE) act = a; }
            else dragging = -1;
        }
    }
    lastMx = in.mx; lastMy = in.my;
    if (act != MA_NONE || page != before) { normalize(s); return act; }

    // keyboard
    if (in.up) sel = idx[(size_t)((pos() + (int)idx.size() - 1) % (int)idx.size())];
    if (in.down) sel = idx[(size_t)((pos() + 1) % (int)idx.size())];
    const MenuRow& cur = rw[(size_t)sel];
    if (in.left && cur.kind != RK_BUTTON) act = adjust(cur.id, -1, s);
    else if (in.right && cur.kind != RK_BUTTON) act = adjust(cur.id, 1, s);
    else if (in.enter || in.interact) act = activate(cur.id, s);
    if (in.esc) {
        if (page == MP_SETTINGS) act = activate(R_BACK, s);
        else if (page == MP_CONTROLS || page == MP_CONFIRM) { page = back; sel = 0; }
        else if (page == MP_PAUSE) act = MA_RESUME;
    }
    normalize(s);
    return act;
}
