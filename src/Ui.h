// Ui.h - draws everything on top of the 3D view: HUD, dialogue, menus, the detective's journal and board. It reads the Game's
// state and never changes game rules (the one exception is mouse hover/click, reported back through Input).
//   Ui.cpp       frame, HUD, dialogue box, ending
//   MenuUi.cpp   title screen, pause, settings, controls, confirm box
//   Journal.cpp  the notebook (case, notes, people) and the pin board
#pragma once
#include "Common.h"
#include "Fonts.h"

class Game;

class Ui {
public:
    void init();                              // creates the GPU textures and loads the fonts (needs an open window)
    void shutdown();
    void pointerInput(Game& g, Input& in);    // mouse over/click on the dialogue menu and the journal tabs
    void draw(Game& g, int ww, int wh);       // the whole screen for this frame

private:
    void drawHud(const Game& g, Rectangle dst, int ww);
    void drawPrompt(const string& prompt, float cx, float y);
    void drawDialogue(const Game& g, int ww, int wh);
    void drawEnding(const Game& g, int ww, int wh);
    void drawMenu(Game& g, int ww, int wh);
    void drawJournal(Game& g, int ww, int wh);
    void drawNotebook(Game& g, int ww, int wh);
    void drawBoard(Game& g, int ww, int wh);
    void drawTabs(Game& g, float x, float y, float h);
    void drawDesk(int ww, int wh, float time);
    void bottomPanel(const Game& g, int ww, int wh, float top);

    // layout scale (window size) and text scale (layout scale x the player's text-size setting); fs(14) = a 14 px font at 720p
    float U = 1, T = 1;
    float fs(float base) const { return std::round(base * T); }

    Texture2D sceneTex{}, paperTex{}, corkTex{}, woodTex{}, deskTex{}, newsTex{};
    bool smoothNow = false;
    vector<Rectangle> menuRects, menuRectsTmp;   // clickable dialogue lines (filled while drawing)
    Rectangle tabRects[4] = {};               // clickable journal tabs
    struct Hit { Rectangle r; int kind, id; };   // things on the board you can point at (kind 0 clue, 1 person)
    vector<Hit> boardHits;
    float logTop = 0;
};
