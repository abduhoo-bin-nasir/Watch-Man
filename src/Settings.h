// Settings.h - the player's options. Saved to settings.ini next to where the game is started; edited in the Settings menu.
#pragma once
#include "Common.h"

struct Settings {
    float master = 0.8f;          // sound volume 0..1
    float mouseSens = 1.0f;       // 0.3 .. 2.5
    float brightness = 1.0f;      // 0.7 .. 1.4
    float textScale = 1.0f;       // 0.85 .. 1.5  (all interface text)
    bool fullscreen = false;
    bool vsync = true;
    int fpsCap = 60;              // 0 = unlimited, else 30 / 60 / 120 / 144
    bool smooth = false;          // false: crisp pixels, true: smoothed when scaled up
    bool scanlines = false;
    bool hints = true;            // key hints on screen

    void load(const string& path = "settings.ini");
    void save(const string& path = "settings.ini") const;
    void clampAll();
};
