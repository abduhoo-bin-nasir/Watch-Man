// Menu.h - the title screen, the pause menu, Settings, Controls and the "are you sure?" box.
// Menu holds the logic (which row is selected, what a key or a click does). Ui draws it (MenuUi.cpp) and tells Menu where each row is on screen.
#pragma once
#include "Common.h"
#include "Settings.h"

enum MenuPage { MP_TITLE, MP_PAUSE, MP_SETTINGS, MP_CONTROLS, MP_CONFIRM };
enum MenuAction { MA_NONE, MA_START, MA_RESUME, MA_NEWCASE, MA_TITLE, MA_QUIT, MA_CHANGED, MA_SAVE };
//  MA_START: begin / continue the case   MA_RESUME: close the pause menu   MA_NEWCASE: restart the case   MA_TITLE: go to the title screen
//  MA_QUIT: leave the game   MA_CHANGED: a setting changed (apply it now)   MA_SAVE: settings were closed (write settings.ini)

enum RowKind { RK_BUTTON, RK_SLIDER, RK_TOGGLE, RK_CHOICE, RK_HEADING };
enum RowId { R_NONE, R_START, R_NEWCASE, R_RESUME, R_SETTINGS, R_CONTROLS, R_TITLE, R_QUIT, R_BACK, R_YES, R_NO,
             R_VOLUME, R_MOUSE, R_FULLSCREEN, R_VSYNC, R_FPS, R_BRIGHT, R_SMOOTH, R_SCAN, R_TEXT, R_HINTS };

struct MenuRow {
    RowKind kind = RK_BUTTON; RowId id = R_NONE; int col = 0;
    string label, value;             // value: the text shown for a slider / toggle / choice
    float t = 0;                     // slider position 0..1
};

class Menu {
public:
    MenuPage page = MP_TITLE, back = MP_TITLE;
    int sel = 0;
    bool started = false;            // a case is in progress (the title says "Continue")
    MenuAction confirmFor = MA_NONE;

    void open(MenuPage p, bool caseStarted);
    vector<MenuRow> rows(const Settings& s) const;
    MenuAction update(const Input& in, Settings& s);

    // filled by Ui while drawing (screen rectangles of the rows, and of slider tracks); used for mouse input next frame
    vector<Rectangle> rects, tracks;
    MenuPage rectsPage = MP_TITLE; bool rectsValid = false;   // rects belong to this page

private:
    void normalize(const Settings& s);
    MenuAction activate(RowId id, Settings& s);
    MenuAction adjust(RowId id, int dir, Settings& s);
    MenuAction setSlider(RowId id, float t, Settings& s);
    int dragging = -1; float lastMx = -1, lastMy = -1;
};

string fpsText(int cap);
