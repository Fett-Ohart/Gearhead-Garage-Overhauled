// Command-line options for the game.
#pragma once
#include <string>
#include <vector>

namespace gh {

struct Options {
    int width = 1280;         // window size in pixels (ignored when fullscreen uses the desktop size)
    int height = 960;
    bool fullscreen = false;
    int frames = 0;           // stop after this many frames (0 = run until closed); used by tests
    std::string assets;       // asset pack folder (default: found next to the program, see settings.h)
    std::string userdir;      // settings/saves folder override (default: see settings.h)
    bool size_set = false, fullscreen_set = false, scale_set = false;  // given on the command line
    std::string text_audit;   // tool helper: every line of text in the last frame written here (tools/check_text_fit.py)
    std::string screenshot;   // save the last frame here (PNG/BMP), for checks without a screen
    std::string car = "Mustang";      // car shown in the workshop until the game loop picks one (folder in cars/)
    std::string screen;               // start on this screen instead of sign-in (test helper)
    std::string type;                 // test helper: text typed into the next box that asks for it, then Enter
    std::string clicks;               // test helper: "x,y;x,y" clicks in 640x480 coordinates, one per frame
    int cam_dx = 0, cam_dy = 0, cam_wheel = 0;  // test helper: starting camera drag/zoom (--camera)
    std::string parts;                           // test helper: --parts -1002,+1070 takes parts off / fits them (free workshop)
    bool look_set = false;                       // test helper: --look x,y,z,dist points the camera at a car-space spot
    float look[4] = {0, 0, 0, 0};
    int paint = -1;                              // test helper: paint color number for the car (--paint), -1 = random
    float pointer_x = -1, pointer_y = -1;  // test helper: fixed pointer position in 640x480 coordinates
    std::string record;               // tool helper: save frames to this folder as 000.png, 001.png... (--record DIR:FROM_MS:EVERY_MS:COUNT, ms after start)
    int record_from = 0, record_every = 1, record_count = 0;
    std::string part_sheets;          // tool helper: write a turning picture strip of every Parts Glossary part to this folder, then quit (tools/manual_parts.py)
    std::string scale = "sharp";      // sharp | smooth | pixel
    std::string error;        // set when parsing failed
};

// Parses argv-style arguments (without the program name). Unknown options set `error`.
Options parse_options(const std::vector<std::string>& args);

// Help text shown for --help or a bad option.
const char* usage();

}  // namespace gh
