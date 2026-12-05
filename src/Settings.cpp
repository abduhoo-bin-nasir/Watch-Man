// Settings.cpp - reads and writes settings.ini (key=value lines).
#include "Settings.h"
#include <fstream>
#include <sstream>

void Settings::clampAll() {
    master = std::clamp(master, 0.0f, 1.0f); mouseSens = std::clamp(mouseSens, 0.3f, 2.5f);
    brightness = std::clamp(brightness, 0.7f, 1.4f); textScale = std::clamp(textScale, 0.85f, 1.5f);
    if (fpsCap != 0 && fpsCap != 30 && fpsCap != 60 && fpsCap != 120 && fpsCap != 144) fpsCap = 60;
}

void Settings::load(const string& path) {
    std::ifstream f(path);
    string line;
    while (std::getline(f, line)) {
        size_t eq = line.find('=');
        if (eq == string::npos) continue;
        string k = line.substr(0, eq), v = line.substr(eq + 1);
        try {
            if (k == "master") master = std::stof(v);
            else if (k == "mouseSens") mouseSens = std::stof(v);
            else if (k == "brightness") brightness = std::stof(v);
            else if (k == "textScale") textScale = std::stof(v);
            else if (k == "fullscreen") fullscreen = std::stoi(v) != 0;
            else if (k == "vsync") vsync = std::stoi(v) != 0;
            else if (k == "fpsCap") fpsCap = std::stoi(v);
            else if (k == "smooth") smooth = std::stoi(v) != 0;
            else if (k == "scanlines") scanlines = std::stoi(v) != 0;
            else if (k == "hints") hints = std::stoi(v) != 0;
        } catch (...) {}                                  // a damaged line is ignored; the default stays
    }
    clampAll();
}

void Settings::save(const string& path) const {
    std::ofstream f(path);
    if (!f) return;
    f << "master=" << master << "\nmouseSens=" << mouseSens << "\nbrightness=" << brightness << "\ntextScale=" << textScale
      << "\nfullscreen=" << fullscreen << "\nvsync=" << vsync << "\nfpsCap=" << fpsCap << "\nsmooth=" << smooth
      << "\nscanlines=" << scanlines << "\nhints=" << hints << "\n";
}
