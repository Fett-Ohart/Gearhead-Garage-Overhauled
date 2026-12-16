// Gearhead Garage native rebuild: program entry.
// Phase 1: a native window at any resolution on SDL3 GPU (Vulkan on Linux) showing the original screens
// from the asset pack, fitted 4:3, with working buttons laid out from the game code (data/ui/screens.json).
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <algorithm>
#include <ctime>
#include <array>
#include <cstdlib>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <memory>
#include <map>
#include <set>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "changes.h"
#include "assets.h"
#include "audio.h"
#include "draw2d.h"
#include "wideplans.h"
#include "model.h"
#include "options.h"
#include "auction.h"
#include "buyers.h"
#include "outdoor.h"
#include "holidaydeco.h"
#include "people.h"
#include "storyfaces.h"
#include "lotlist.h"
#include "hitch.h"
#include "haul.h"
#include "haulmap.h"
#include "stocksheet.h"
#include "storeroom.h"
#include "storescene.h"
#include "storeshed.h"
#include "wishlist.h"
#include "lotpeople.h"
#include "autocar.h"
#include "jobgen.h"
#include "naughty.h"
#include "shopbays.h"
#include "calendar.h"
#include "bills.h"
#include "economy.h"
#include "crew.h"
#include "shopplans.h"
#include "ranks.h"
#include "sellpile.h"
#include "talk.h"
#include "trades.h"
#include "recap.h"
#include "service.h"
#include "jobs.h"
#include "junkyard.h"
#include "yardstock.h"
#include "yardscene.h"
#include "truckyard.h"
#include "sellpile.h"
#include "career.h"
#include "standard.h"
#include "catalog.h"
#include "decals.h"
#include "diagnose.h"
#include "egghunt.h"
#include "dialog.h"
#include "editor.h"
#include "kit.h"
#include "upgrades.h"
#include "import.h"
#include "modeler.h"
#include "kinds.h"
#include "partlib.h"

#include <fstream>
#include <nlohmann/json.hpp>
#include "mechanic.h"
#include "signin.h"
#include "font.h"
#include "gamemenu.h"
#include "keys.h"
#include "keypicture.h"
#include "saves.h"
#include "records.h"
#include "gifwrite.h"
#include "manual.h"
#include "tooltips.h"
#include "achievements.h"
#include "dyno.h"
#include "engine_sound.h"
#include "place_sound.h"
#include "paint.h"
#include "paintlayers.h"
#include "paintlayers.h"
#include "painttaste.h"
#include "paintunlock.h"
#include "painttex.h"
#include "pick.h"
#include "stance.h"
#include "workshop.h"
#include "render3d.h"
#include "material.h"
#include "scene.h"
#include "logfile.h"
#include "bay.h"
#include "bikestand.h"
#include "carshow.h"
#include "settings.h"
#include "styleunlock.h"
#include "u8path.h"
#include "logbook.h"
#include "ui.h"

namespace {

void log_error(const char* what) { SDL_Log("%s failed: %s", what, SDL_GetError()); }

bool ends_with(const std::string& s, const std::string& end) {
    return s.size() >= end.size() && s.compare(s.size() - end.size(), end.size(), end) == 0;
}

// Raw SDL drawing in 640x480 units, placed through the wide-screen layout like Draw2D's own calls.
// Enhanced Parts Bin picture (D3): the part's own angle from the Car Editor ("bin_turn"), else flat parts (a hood, a
// roof: thin from top to bottom) tip their top toward the camera instead of showing as a sliver.
void gh_bin_view(const gh::PartDef& d, gh::Vec3 lo, gh::Vec3 hi, float& turn, float& tilt) {
    if (d.has_bin_turn) { turn = d.bin_turn[0]; tilt = d.bin_turn[1]; return; }
    const float h = hi.y - lo.y, wide = std::max(hi.x - lo.x, hi.z - lo.z);
    if (wide > 0 && h < wide * 0.18f) tilt = -1.15f;
}
bool fill_at(SDL_Renderer* r, const gh::Draw2D& d, SDL_FRect x) { x = d.place(x); return SDL_RenderFillRect(r, &x); }
// Enhanced performance stars (upgrades.h perf_stars): `stars` 0.5-5 in half steps, drawn as filled five-point stars
// `size` canvas pixels tall, gold where earned and dark gray for the rest. Returns the width drawn.
float draw_stars(SDL_Renderer* r, const gh::Draw2D& d, float x, float y, float size, float stars) {
    const SDL_FRect p = d.place(SDL_FRect{x, y, size * 5.0f + 4.0f * 2.0f, size});
    const float k = p.h / size, step = (size + 2.0f) * k, R = p.h * 0.5f;
    for (int s = 0; s < 5; ++s) {
        const float cx = p.x + R + float(s) * step, cy = p.y + R * 1.05f;
        SDL_FPoint v[11];
        for (int i = 0; i <= 10; ++i) {
            const float a = (-90.0f + 36.0f * float(i)) * 3.14159265f / 180.0f, rr = (i % 2) ? R * 0.45f : R;
            v[i] = SDL_FPoint{cx + rr * std::cos(a), cy + rr * std::sin(a)};
        }
        auto fan = [&](int from, int to, SDL_FColor c) {
            std::vector<SDL_Vertex> t;
            for (int i = from; i < to; ++i)
                for (SDL_FPoint q : {SDL_FPoint{cx, cy}, v[i], v[i + 1]}) t.push_back(SDL_Vertex{q, c, SDL_FPoint{0, 0}});
            SDL_RenderGeometry(r, nullptr, t.data(), int(t.size()), nullptr, 0);
        };
        const SDL_FColor off{0.24f, 0.24f, 0.24f, 1}, on{0.95f, 0.72f, 0.02f, 1};
        const float left = stars - float(s);
        fan(0, 10, left >= 1.0f ? on : off);
        if (left > 0.25f && left < 1.0f) fan(5, 10, on);  // half a star: the left half
    }
    return (size + 2.0f) * 5.0f - 2.0f;
}
bool rect_at(SDL_Renderer* r, const gh::Draw2D& d, SDL_FRect x) { x = d.place(x); return SDL_RenderRect(r, &x); }
bool tex_at(SDL_Renderer* r, const gh::Draw2D& d, SDL_Texture* t, const SDL_FRect* src, SDL_FRect x) {
    x = d.place(x);
    return SDL_RenderTexture(r, t, src, &x);
}

bool save_screenshot(SDL_Renderer* r, const std::string& path) {
    SDL_Surface* s = SDL_RenderReadPixels(r, nullptr);
    if (!s) { log_error("SDL_RenderReadPixels"); return false; }
    bool ok = ends_with(path, ".bmp") ? SDL_SaveBMP(s, path.c_str()) : SDL_SavePNG(s, path.c_str());
    if (!ok) log_error("saving screenshot");
    else SDL_Log("saved %s (%dx%d)", path.c_str(), s->w, s->h);
    SDL_DestroySurface(s);
    return ok;
}

// Plays short sounds (button clicks) on the default output. Silent if there is no audio device.

// Scripted mouse presses: "x,y" clicks, "x,y>x2,y2" drags (press at the first point, let go at the second),
// "key:Name" a key press (SDL key names: Escape, Return, Up, Down, Left, Right, F4...), "wait:ms" a pause,
// "wheel:x,y,dy" a mouse wheel turn at x,y (window pixels), "move:x,y" the pointer moved there (window pixels),
// "hold:x,y>x2,y2" pressed at the first point and still held, the pointer at the second (a drag in progress).
struct ScriptedClick { SDL_FPoint down, up; SDL_Keycode key = SDLK_UNKNOWN; int wait_ms = 0; float wheel = 0; bool move = false, hold = false; };
std::vector<ScriptedClick> parse_clicks(const std::string& s) {
    std::vector<ScriptedClick> out;
    std::stringstream ss(s);
    std::string item;
    while (std::getline(ss, item, ';')) {
        float x = 0, y = 0, x2 = 0, y2 = 0;
        if (item.rfind("key:", 0) == 0) {
            SDL_Keycode k = SDL_GetKeyFromName(item.c_str() + 4);
            if (k != SDLK_UNKNOWN) out.push_back({{}, {}, k});
        } else if (item.rfind("wheel:", 0) == 0 && std::sscanf(item.c_str() + 6, "%f,%f,%f", &x, &y, &x2) == 3) {
            ScriptedClick c{{x, y}, {x, y}};
            c.wheel = x2;
            out.push_back(c);
        } else if (item.rfind("move:", 0) == 0 && std::sscanf(item.c_str() + 5, "%f,%f", &x, &y) == 2) {
            ScriptedClick c{{x, y}, {x, y}};
            c.move = true;
            out.push_back(c);
        } else if (item.rfind("hold:", 0) == 0 && std::sscanf(item.c_str() + 5, "%f,%f>%f,%f", &x, &y, &x2, &y2) == 4) {
            ScriptedClick c{{x, y}, {x2, y2}};
            c.hold = true;
            out.push_back(c);
        } else if (item.rfind("wait:", 0) == 0) {
            out.push_back({{}, {}, SDLK_UNKNOWN, std::max(0, std::atoi(item.c_str() + 5))});
        } else if (std::sscanf(item.c_str(), "%f,%f>%f,%f", &x, &y, &x2, &y2) == 4) out.push_back({{x, y}, {x2, y2}});
        else if (std::sscanf(item.c_str(), "%f,%f", &x, &y) == 2) out.push_back({{x, y}, {x, y}});
    }
    return out;
}

}  // namespace

int main(int argc, char** argv) {
    std::vector<std::string> args(argv + 1, argv + argc);
    gh::Options opt = gh::parse_options(args);
    if (!opt.error.empty()) {
        if (opt.error != "help") std::fprintf(stderr, "%s\n", opt.error.c_str());
        std::fputs(gh::usage(), stderr);
        return opt.error == "help" ? 0 : 2;
    }

    SDL_SetAppMetadata("Gearhead Garage", "0.1", "local.gearhead.rebuild");

    // Settings: settings.ini in the player folder, then command-line options on top.
    std::string userdir = gh::find_userdir(opt.userdir);
    std::string settings_path = userdir.empty() ? "" : userdir + "/settings.ini";
    if (!userdir.empty()) gh::start_log_file(userdir + "/gearhead.log");
    SDL_Log("Gearhead Garage rebuild (%s, SDL %d.%d.%d)", SDL_GetPlatform(), SDL_VERSIONNUM_MAJOR(SDL_GetVersion()),
            SDL_VERSIONNUM_MINOR(SDL_GetVersion()), SDL_VERSIONNUM_MICRO(SDL_GetVersion()));
    gh::Settings settings;
    std::vector<std::string> problems;
    bool had_file = !settings_path.empty() && settings.load(settings_path, &problems);
    for (auto& p : problems) SDL_Log("settings.ini %s (ignored)", p.c_str());
    if (!had_file && !settings_path.empty()) settings.save(settings_path);
    settings.apply(opt);
    auto save_settings = [&] {
        if (!settings_path.empty() && !settings.save(settings_path)) SDL_Log("could not save %s", settings_path.c_str());
    };

    gh::AssetPack pack;
    gh::Ui ui;
    std::string problem;
    if (!pack.open(gh::find_assets(opt.assets))) problem = pack.error();
    else if (!ui.load(pack)) problem = ui.error();
    if (!problem.empty()) {
        std::fprintf(stderr, "%s\n", problem.c_str());
        gh::show_problem(problem + "\n\nThe assets folder should be next to the game program.");
        return 1;
    }
    SDL_Log("asset pack %s: %zu files; player folder %s", pack.root().c_str(), pack.manifest_size(),
            userdir.empty() ? "(none)" : userdir.c_str());
    // --screen setup: the sign-in screen with the first-launch Enhanced / Original box (test helper).
    if (!opt.screen.empty() && opt.screen != "setup" && !ui.show(opt.screen)) SDL_Log("no screen called '%s'", opt.screen.c_str());

    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO)) {
        log_error("SDL_Init");
        gh::show_problem(std::string("The game could not start its window or sound: ") + SDL_GetError());
        return 1;
    }

    SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (settings.fullscreen) flags |= SDL_WINDOW_FULLSCREEN;
    SDL_Window* win = SDL_CreateWindow("Gearhead Garage", settings.width, settings.height, flags);
    if (!win) {
        log_error("SDL_CreateWindow");
        gh::show_problem(std::string("The game could not open its window: ") + SDL_GetError());
        return 1;
    }

    // The renderer runs on an SDL GPU device; the 3D view reuses that device. Vulkan first everywhere (it's what
    // the Linux build is checked on); on Windows Direct3D 12 next, with the HLSL copy of the 3D shaders.
    // SDL_GPU_DRIVER=vulkan|direct3d12 in the environment says which to try first (for testing); if that one
    // can't start, the others are still tried before the plain 2D renderer.
    std::vector<std::string> drivers = {"vulkan"};
#ifdef _WIN32
    drivers.push_back("direct3d12");
#endif
    if (const char* forced = SDL_GetHint(SDL_HINT_GPU_DRIVER); forced && *forced) {
        std::erase(drivers, std::string(forced));
        drivers.insert(drivers.begin(), forced);
    }
    SDL_Renderer* ren = nullptr;
    for (const auto& d : drivers) {
        SDL_SetHintWithPriority(SDL_HINT_GPU_DRIVER, d.c_str(), SDL_HINT_OVERRIDE);  // beats the environment's
        ren = SDL_CreateGPURenderer(nullptr, win);
        if (ren) break;
        log_error(("SDL_CreateGPURenderer (" + d + ")").c_str());
    }
    if (!ren) {
        // No usable Vulkan driver: fall back to SDL's other renderers (OpenGL, then software).
        log_error("SDL_CreateGPURenderer");
        ren = SDL_CreateRenderer(win, nullptr);
        if (!ren) {
            log_error("SDL_CreateRenderer");
            gh::show_problem(std::string("The game could not start drawing: ") + SDL_GetError() +
                             "\n\nUpdating the graphics driver usually fixes this.");
            return 1;
        }
        SDL_Log("using fallback renderer %s", SDL_GetRendererName(ren));
    }
    SDL_SetRenderVSync(ren, settings.vsync ? 1 : 0);
    SDL_GPUDevice* dev = SDL_GetGPURendererDevice(ren);

    int pw = 0, ph = 0;
    SDL_GetWindowSizeInPixels(win, &pw, &ph);
    SDL_Log("video driver %s, renderer %s%s%s, window %dx%d pixels%s", SDL_GetCurrentVideoDriver(),
            SDL_GetRendererName(ren), dev ? " on " : "", dev ? SDL_GetGPUDeviceDriver(dev) : "", pw, ph,
            settings.fullscreen ? " (fullscreen)" : "");

    gh::Draw2D draw(ren, pack);
    gh::ScaleMode mode = gh::ScaleMode::Sharp;
    gh::parse_scale_mode(settings.scale, mode);
    draw.set_scale_mode(mode);
    draw.set_upscaled(settings.upscaled_art());
    gh::Audio sounds(pack);
    sounds.set_volumes(float(settings.sound_volume) / 100.0f, float(settings.music_volume) / 100.0f);
    sounds.set_improved(settings.updated());  // Enhanced: the AudioSR sounds (part 5.8)

    // 3D: the car shown in the 3D view windows.
    gh::Renderer3D r3d(ren);
    if (!r3d.ok()) {
        SDL_Log("3D off: %s", r3d.error().c_str());
        if (opt.frames == 0)  // not in scripted checks
            gh::show_problem("The cars can't be shown: " + r3d.error() +
                             "\n\nThe game needs Vulkan or Direct3D 12 graphics. Updating the graphics driver usually fixes this.");
    }
    std::shared_ptr<gh::GpuModel> car_gpu;
    gh::Model car;
    gh::Camera cam;
    // The 3D backdrop of the current screen, and where the car stands in it.
    gh::Scene scene;
    std::shared_ptr<gh::GpuModel> scene_gpu;
    std::string scene_name;
    gh::Mat4 car_place;
    int place_slot = 0;  // which parking slot the car on show stands in (the car lot: its place in the lot)
    bool show_bike = false;  // the vehicle on show is a motorcycle (car.json "kind": "bike", Enhanced only)
    bool show_kart = false;  // a go-kart (car.json "kind": "kart"): up on the kart stand in the Workshop (Enhanced)
    bool show_start = false;  // D2: the vehicle has its own Workshop start view (car.json "start_view", Enhanced)
    float show_start_view[3] = {0, 0, 0};
    bool show_small = false;  // its type's size class is small (data/kinds "size"): the camera comes in closer (A3)
    bool show_upright = false;  // ...and stands on three wheels (car.json "upright"): no kickstand lean
    float show_lean = 0;        // radians the vehicle on show leans when parked (its type's lean; 0 upright or level)
    float car_rest = 0;  // the height in the car's space that stands on the ground (place_car)
    std::function<float()> car_rest_fn;  // set once the car's state exists (below)
    auto aftermarket_meshes = [](const gh::CarDef& def) {  // parts a new car does not come with (upgrades, alternatives)
        gh::Auto stock(def);
        stock.fill_stock(3);
        std::vector<std::string> out;
        for (const auto& p : def.parts)
            if (!p.mesh.empty() && !stock.is_fitted(p.id)) out.push_back(p.mesh);
        out.insert(out.end(), def.hidden_meshes.begin(), def.hidden_meshes.end());
        return out;
    };
    // Enhanced auction stage (Auction: Updated): the car on a turntable, moved back so the turntable fits the stage
    bool stage_placed_updated = false;
    float stage_radius = 0, stage_turn = 0, stage_hold = 0;
    gh::Vec3 stage_centre;
    int stage_lot = 0;
    // Enhanced car lot (Car Lot: Updated): the camera glides from car to car, and zooming all the way out
    // rises to an overview of the whole lot where a click picks a car.
    bool lot_overview = false;
    gh::Camera lot_cam_saved, glide_from, glide_to;
    float glide_t = 1;
    auto start_glide = [&](const gh::Camera& to) {
        glide_from = cam;
        glide_to = to;
        glide_t = 0;
    };
    // The bigger lot (L9): second-row spaces on show (bought, Updated lot), after the scene's own slots
    int lot_row2_shown = 0;
    // H1 hitching: the lot car on show pulls a camper or trailer. Gives how far to move the tow vehicle (its model
    // x) so the pair sits in the space, and half the pair's length (set further down, where the lot models live).
    std::function<bool(float& shift, float& half)> lot_shown_pair;
    // Where lot space k puts a model whose center is c and which stands on rest (its own space): the scene's slots,
    // then the second row, turned round to face the first across the lane. false when there is no such space.
    auto lot_slot_place = [&](size_t k, gh::Vec3 c, float rest, gh::Mat4& out, bool& turned) {
        auto slots = scene_gpu ? scene.car_slots() : std::vector<const gh::SceneMarker*>{};
        turned = false;
        if (k < slots.size()) {
            const gh::SceneMarker& s = *slots[k];
            const float ground = scene.ground_height(s.center.x, s.center.z, s.max.y, s.min.y);
            out = gh::translate({s.center.x - c.x, ground - rest, s.center.z - c.z});
            return true;
        }
        const int j = int(k) - int(slots.size());
        if (slots.empty() || j >= lot_row2_shown) return false;
        const gh::Vec3 w = gh::lot_row2_centre(scene, j);
        const float ground = scene.ground_height(w.x, w.z, slots[0]->max.y, slots[0]->min.y);
        out = gh::translate({w.x, ground, w.z}) * gh::rotate({0, 1, 0}, 3.14159265f) * gh::translate({-c.x, -rest, -c.z});
        turned = true;
        return true;
    };
    auto lot_slot_centre = [&](size_t k, gh::Vec3& at) {
        gh::Mat4 m;
        bool turned = false;
        if (!lot_slot_place(k, {0, 0, 0}, 0, m, turned)) return false;
        at = m.point({0, 0, 0});
        return true;
    };
    // Puts the car in the current screen's scene (its parking slot) and points the camera at it.
    gh::Camera interior_saved_cam;  // Enhanced: the INTERIOR tab's close-up of a car's or semi's cab (put back on leaving it)
    bool interior_zoomed = false;
    auto place_car = [&]() {
        interior_zoomed = false;
        car_place = gh::Mat4{};
        // Updated lot and auction: stand on what shows (and the stock wheels), not on unfitted upgrades
        // (Enhanced, both looks: the Classic rows keep the old scenery, not the floating)
        const bool outdoor_rest = settings.updated() && (scene_name == "carlot" || scene_name == "auction");
        car_rest = outdoor_rest && car_rest_fn ? car_rest_fn() : car.min.y;
        auto slots = scene_gpu ? scene.car_slots() : std::vector<const gh::SceneMarker*>{};
        if (slots.empty() && scene_gpu)  // the auction stage has no parking slots: the car stands in its bounding box
            if (const gh::SceneMarker* bb = scene.marker("BoundBox")) slots.push_back(bb);
        gh::Vec3 c = car.center();
        // Enhanced: a go-kart is worked on up on its stand in the Workshop
        if (slots.empty() && show_kart && settings.updated() && scene_name.empty() && ui.current_name() == "workshop")
            car_place = gh::translate({0, gh::kKartStandLift, 0});
        bool turned = false;
        float pair_shift = 0, pair_half = 0;  // H1: a tow vehicle and what it pulls share the space
        const bool pair = scene_name == "carlot" && settings.updated() && lot_shown_pair && lot_shown_pair(pair_shift, pair_half);
        if (scene_name == "carlot" && place_slot >= int(slots.size()) && lot_slot_place(size_t(place_slot), c, car_rest, car_place, turned)) {
            if (pair) car_place = car_place * gh::translate({pair_shift, 0, 0});
            if (show_lean > 0)  // as below
                car_place = car_place * gh::translate({0, car_rest, c.z}) * gh::rotate({1, 0, 0}, show_lean) *
                            gh::translate({0, -car_rest, -c.z});
        } else if (!slots.empty()) {
            const gh::SceneMarker& s = *slots[size_t(std::clamp(place_slot, 0, int(slots.size()) - 1))];
            float ground = scene.ground_height(s.center.x, s.center.z, s.max.y, s.min.y);
            car_place = gh::translate({s.center.x - c.x, ground - car_rest, s.center.z - c.z});
            if (pair) car_place = car_place * gh::translate({pair_shift, 0, 0});
            // A parked bike leans over onto its kickstand (left side, +z), turning about the line where the tires
            // touch the ground. In the workshop it stands upright on its stand.
            if (show_lean > 0)
                car_place = car_place * gh::translate({0, car_rest, c.z}) * gh::rotate({1, 0, 0}, show_lean) *
                            gh::translate({0, -car_rest, -c.z});
        }
        stage_placed_updated = scene_name == "auction" && settings.auction_updated() && scene_gpu;
        if (stage_placed_updated) {
            stage_radius = std::max(car.max.x - car.min.x, car.max.z - car.min.z) * 0.53f + 6;
            gh::Vec3 w = car_place.point({c.x, car_rest, c.z});
            float dz = gh::stage_centre_z(w.z, stage_radius) - w.z;
            car_place = gh::translate({0, gh::kTurntableHeight, dz}) * car_place;
            stage_centre = {w.x, w.y, w.z + dz};
        }
        if (pair) cam.frame(car_place.point({c.x - pair_shift, c.y, c.z}), std::max(car.radius(), pair_half * 1.05f));
        else cam.frame(car_place.point(c), car.radius());
        if (turned) cam.yaw += 3.14159265f;  // the second row faces the other way: look at it from its own side
        // Bikes are narrow: start from the left side, a little toward the front, so both wheels and the engine show.
        // Closer than a car (a bike is narrow, so it would look small), which also keeps the eye inside the bay.
        if (show_bike && slots.empty()) { cam.yaw = 1.5708f - 0.45f; cam.pitch = 0.18f; cam.distance = car.radius() * 2.5f; }
        else if (show_small && slots.empty() && settings.updated()) cam.distance = car.radius() * 2.6f;  // A3: small types closer
        if (show_start && slots.empty() && settings.updated()) {  // D2: its own start view, set in the Car Editor
            cam.yaw = show_start_view[0];
            cam.pitch = std::clamp(show_start_view[1], gh::Camera::kMinPitch, gh::Camera::kMaxPitch);
            cam.distance = std::clamp(car.radius() * show_start_view[2], cam.min_distance, cam.max_distance);
        }
    };
    auto set_scene = [&](const std::string& name) {
        if (name == scene_name) return;
        scene_name = name;
        scene_gpu.reset();
        if (name.empty() || !r3d.ok()) return;
        std::string err;
        if (!gh::load_scene(pack, name, scene, err, draw.upscaled())) { SDL_Log("scene: %s", err.c_str()); return; }
        scene_gpu = r3d.upload(scene.model);
        SDL_Log("scene: %s (%zu triangles, %zu car slots)", name.c_str(), scene.model.vertices.size() / 3,
                scene.car_slots().size());
    };
    // The player's own cars (car editor, phase 7) live in <userdata>/custom, laid out like the asset pack; their
    // folder names never clash with the official ones, so a folder says which pack it's in.
    const std::string custom_root = gh::u8str(gh::u8path(userdir.empty() ? "." : userdir) / "custom");
    gh::AssetPack custom_pack;
    custom_pack.open(custom_root);  // fine if there are none yet
    // Remodeled official cars (Model Creator) are in <userdata>/custom/hd/cars and only show in Enhanced.
    gh::set_remodel_pack(settings.updated() ? &custom_pack : nullptr);
    gh::set_enhanced_3d(settings.updated());
    gh::PaintTex::set_size(settings.updated() ? 1024 : gh::PaintTex::kSize);  // Enhanced: sharper paint (F1)
    gh::load_kind_profiles(pack);  // vehicle types (pack kinds/; car and bike are built in)
    gh::load_vehicle_perf(pack);   // Enhanced performance starting figures (pack perf/vehicles.json)
    gh::set_parts_kit(settings.updated());  // Enhanced parts kit (pack parts/cars/<car>/), Original hides it
    // the naughty Sleigh parts stay out of the catalog until Santa's secret is open on this computer (naughty.h)
    auto refresh_secret_parts = [&] {
        gh::set_hidden_kit_parts("santa", gh::naughty::open(settings) ? std::vector<int>{} : gh::naughty::part_ids());
    };
    refresh_secret_parts();
    auto apply_holidays = [&] {  // Settings "Holiday Events"
        gh::talk::set_holiday_mode(settings.holidays == "off" ? gh::talk::HolidayMode::off
                                   : settings.holidays == "lines" ? gh::talk::HolidayMode::lines : gh::talk::HolidayMode::full);
    };
    apply_holidays();
    gh::set_overlay_pack(settings.updated() ? &custom_pack : nullptr);  // the player's own parts (custom/parts/cars/<car>/)
    auto pack_for = [&](const std::string& folder) -> const gh::AssetPack& {
        return !pack.exists("cars/" + folder + "/" + folder + ".gltf") &&
               custom_pack.exists("cars/" + folder + "/" + folder + ".gltf") ? custom_pack : pack;
    };
    // All cars (official, then the player's own), for paging through them in the car lot.
    std::vector<std::string> car_list;
    auto list_car_folders = [&]() {
        car_list.clear();
        for (const gh::AssetPack* p : {&pack, &custom_pack})
            for (const auto& d : p->list("cars"))
                if (p->exists("cars/" + d + "/" + d + ".gltf") &&
                    std::find(car_list.begin(), car_list.end(), d) == car_list.end()) car_list.push_back(d);
    };
    list_car_folders();
    size_t car_index = 0;
    // Paint: each car shown gets a random color from the game's paint chart (--paint N fixes it for checks).
    std::vector<gh::Rgb> paint_colors = gh::load_paint_colors(pack);
    // Enhanced My Colors (color mixer) sit at kMyColorBase.. after a gap; sync_my_colors fills them from the
    // signed-in mechanic.
    if (paint_colors.size() > gh::kChartColors && paint_colors.size() < gh::kMyColorBase)
        paint_colors.resize(gh::kMyColorBase + gh::kMyColors, gh::Rgb{0.5f, 0.5f, 0.5f});
    float car_paint[4] = {0, 0, 0, 0};
    int car_finish = 0;
    int preview_style = -1, preview_finish = 0;  // M5: the Car Editor's paint preview (-1: none; not saved)
    static const char* kPreviewFinish[14] = {"Gloss", "Metallic", "Pearl", "Matte", "Metalflake", "Candy", "Color-Shift",
                                             "Satin", "Chrome", "Brushed", "Frost", "Glow", "Prism", "Patina"};  // OwnedCar.finish  // the shown car's paint finish (OwnedCar.finish; drawn in Enhanced only)
    int car_frame = -1;  // a bike's frame color (OwnedCar.frame: paint chart index, -1 = as built)
    std::map<std::string, std::array<float, 4>> frame_tints;
    int car_worn = 0;    // the shown car's paint age (OwnedCar.worn): 0 fresh .. 3 rusty
    int car_paint_index = 0;
    // Enhanced: three paint colors. Slot 0 is the car's color (car_paint_index); 1 and 2 are the stripe and outline
    // colors (OwnedCar.paint2 / paint3, -1 = not set: white and black). The brushes and presets use the chosen slot.
    int paint_slot = 0;
    int slot_paint[3] = {0, -1, -1};
    std::string car_style;               // the last paint style put on the shown car (OwnedCar.style)
    gh::CarLook car_look;                // Enhanced: rims, strips, blackout, tint, engine bay, underglow (OwnedCar.look)
    std::vector<gh::PartLook> car_looks;  // car_look part by part, rebuilt each frame
    std::shared_ptr<gh::GpuModel> glow_gpu;  // the underglow pad (gh::underglow_model), made when first needed
    std::vector<int> recent_colors;  // the last five colors picked, newest first
    bool mirror_brush = false;       // Enhanced: spray the same spot on the car's other side too
    bool tape_mode = false;          // Enhanced masking tape: a click on a panel tapes or untapes it
    std::vector<std::string> taped;  // taped panels (nodes): sprays, presets, styles and resprays leave them alone
    bool style_menu = false;         // the paint styles list is open
    bool extras_menu = false;        // the Extras list (rims, strips, blackout, tint, engine bay, underglow) is open
    int extra_page = 0;              // which page of extra colors shows when they don't all fit
    bool mix_open = false;           // the color mixer (D1) is open
    float mix_hsv[3] = {0.0f, 0.8f, 0.8f};  // hue 0..1, strength, brightness
    int mix_drag = -1;               // the bar being dragged
    auto new_paint = [&]() {
        if (paint_colors.empty()) return;
        size_t i = opt.paint >= 0 ? size_t(opt.paint) % paint_colors.size()
                                  : gh::pick_paint(std::min(paint_colors.size(), gh::kChartColors), SDL_randf());
        car_paint[0] = paint_colors[i][0]; car_paint[1] = paint_colors[i][1]; car_paint[2] = paint_colors[i][2];
        car_paint[3] = 1;
        car_paint_index = int(i);
        slot_paint[1] = slot_paint[2] = -1;
        paint_slot = 0;
        taped.clear();
        car_look = {};
        car_style.clear();
    };
    auto slot_index = [&](int slot) {  // the chart index a color slot paints with
        if (slot <= 0) return car_paint_index;
        const int i = slot_paint[slot];
        if (i >= 0 && i < int(paint_colors.size())) return i;
        return slot == 1 ? int(gh::kChartColors) - 1 : 0;  // white stripes, black outline
    };
    auto set_paint2 = [&](float* out) {  // the stripe color, for color-shift's edge color; unset = none
        out[0] = out[1] = out[2] = -1;
        if (slot_paint[1] >= 0 && !paint_colors.empty()) {
            const auto& c = paint_colors[size_t(slot_paint[1]) % paint_colors.size()];
            out[0] = c[0]; out[1] = c[1]; out[2] = c[2];
        }
    };
    auto active_rgb = [&]() -> gh::Rgb {  // the color the brushes spray: the chosen slot's (Enhanced) or the car's
        if (!settings.updated() || paint_slot == 0 || paint_colors.empty()) return {car_paint[0], car_paint[1], car_paint[2]};
        return paint_colors[size_t(slot_index(paint_slot)) % paint_colors.size()];
    };
    // The car's paint texture (PaintOnTex): Body Paint sprays into it, the painted panels show it.
    gh::PaintTex paint_tex;
    std::shared_ptr<SDL_GPUTexture> paint_gpu;
    // Enhanced finish per panel (F3): which finish each spot has, when not the car's own.
    gh::FinishMap fin_map;
    std::shared_ptr<SDL_GPUTexture> fin_gpu;
    auto paint_refresh = [&]() {
        paint_gpu = r3d.ok() ? r3d.upload_texture(paint_tex.img) : nullptr;
        fin_gpu = r3d.ok() && settings.updated() && !fin_map.img.rgba.empty() ? r3d.upload_texture(fin_map.img) : nullptr;
    };
    // Enhanced paint layers with undo (F2): the steps since the shown car's base picture.
    gh::PaintLayers layers;
    bool stroke_fresh = false;  // the next spray starts a new step (a new press)
    bool stroke_paid = false;   // this press's finish brush cost is paid (F3)
    int layer_pick = -1;        // a step picked in the Layers list for a new color (the next chart color)
    bool layers_open = false;   // the Layers list is open
    auto paint_reset = [&]() {  // the whole car in one color (car_paint)
        paint_tex.fill({car_paint[0], car_paint[1], car_paint[2]});
        fin_map.clear();
        paint_refresh();
    };
    // Workshop: taking parts off and putting them back.
    gh::Workshop shop;
    // The car's part data and which parts are fitted (a full stock car for now).
    gh::CarDef car_def;
    std::unique_ptr<gh::Auto> car_state;
    // Enhanced wheels and stance (stance.h): the car on screen drawn lifted / lowered with its tire sizes; picking
    // and bolts follow. Worked out again when the car or its fitted parts change.
    gh::StanceDraw car_stance;
    std::string car_stance_key;
    auto refresh_car_stance = [&]() {
        std::string key;
        if (car_state && settings.updated()) {
            key = car_def.folder + "|" + std::to_string(car.parts.size());
            for (const auto& f : car_state->fitted())
                if (const gh::PartDef* d = car_def.part(f.id); d && (d->sizes || !d->stance_step.empty()))
                    key += "|" + std::to_string(f.id) + ":" + std::to_string(f.size) + (f.wide ? "w" : "");
        }
        if (key == car_stance_key) return;
        car_stance_key = key;
        car_stance = gh::StanceDraw{};
        if (!key.empty()) {
            std::vector<gh::OwnedPart> fitted;
            for (const auto& f : car_state->fitted()) {
                gh::OwnedPart o;
                o.id = f.id; o.size = f.size; o.wide = f.wide;
                fitted.push_back(o);
            }
            gh::stance_draw(car, car_def, gh::stance_of(car_def, fitted), car_stance);
        }
        gh::set_pick_pose(car_stance.any ? &car_stance.node_xf : nullptr);
    };
    car_rest_fn = [&]() {
        return car_state ? gh::rest_height(car, car_state->hidden_nodes(), aftermarket_meshes(car_def)) : car.min.y;
    };
    std::vector<std::string> car_hidden;
    // Workshop bay (Enhanced, Workshop setting "bay"): rebuilt when the car or its floor height changes.
    std::shared_ptr<gh::GpuModel> bay_gpu;
    std::shared_ptr<gh::GpuModel> stand_gpu;  // the Workshop bike stand (Enhanced), for this car and floor
    const void* stand_car = nullptr;
    float stand_floor_y = 0;
    bool stand_paddock = false;
    bool stand_kart = false;  // stand_gpu is the kart stand
    // Shop growth E1: the Workshop car lift (a Shop Plans step). The room drops by up to kLiftRaise while the car
    // stays put, so the camera can go underneath; the lift's arms move with the car.
    std::shared_ptr<gh::GpuModel> lift_gpu;
    const void* lift_car = nullptr;
    float lift_floor_y = 0;
    bool lift_allowed = false;  // owned, and this vehicle goes up on it (not bikes, karts or the dyno cell)
    bool lift_up = false;
    float lift_e = 0;           // 0 down .. 1 up
    Uint64 lift_tick = 0;
    std::map<std::string, gh::Mat4> lift_xf;
    gh::Model bay_model;
    // Enhanced car lot dressing (Car Lot: Updated), built for the mechanic signed in (their name on the sign)
    gh::Model lotdress_model;
    std::shared_ptr<gh::GpuModel> lotdress_gpu;
    std::shared_ptr<gh::GpuModel> lotfar_gpu;   // the fields round the lot
    std::shared_ptr<gh::GpuModel> lotshed_gpu;  // the StoreRoom's lean-to shed (L2/L4), per level and lamps
    std::string lotshed_for;
    int lot_carport_tall = 0;  // carports left out over a tall vehicle (gh::lot_carport_blocked)
    std::shared_ptr<gh::GpuModel> lotrow2_gpu;  // the bigger lot: second-row lines and numbers (ground)
    std::shared_ptr<gh::GpuModel> salesign_gpu;  // FOR SALE / SOLD board by the car on show in the lot
    std::shared_ptr<gh::GpuModel> windowcards_gpu;  // price cards behind a For Sale car's glass
    std::string windowcards_for;
    std::string salesign_for;
    std::string lotdress_for;  // mechanic name it was built for
    std::vector<std::string> lotdress_hide;
    gh::Model stage_model;
    std::shared_ptr<gh::GpuModel> stage_gpu, turntable_gpu;
    std::string stage_for;  // what the stage dressing was built for (car, size, lot number)
    std::shared_ptr<gh::GpuModel> bidders_gpu;  // the floor in front of the stage (people, src/people.h)
    // Enhanced hall people (src/people.h): the crowd in the seats (one cell each, drawn over the chairs) and the two
    // auctioneers on the stage, the podium (gavel) and the ring worker who spots bids
    struct CrowdSeat { int chair = 0; gh::PersonLook look; uint32_t seed = 0; float glance_t = 9, glance_dir = 0; };
    std::vector<CrowdSeat> crowd_seats;
    std::map<std::string, gh::Mat4> crowd_xf, staff_xf;
    std::shared_ptr<gh::GpuModel> staff_gpu;
    int staff_for = -1;          // which way round the staff model was built (staff_swap)
    bool staff_swap = false;     // the woman runs the podium (rolled each visit)
    gh::PersonLook staff_look[2];  // 0 at the podium, 1 the ring worker
    gh::AuctionStaff staff;
    int staff_call_seen = 0;
    std::vector<gh::PersonLook> named_people;  // people/people.json
    // Lot people (L4, Enhanced, Updated lot): the waiting buyer by their car and now and then a browser
    std::vector<gh::PersonLook> customer_people;  // people/customers.json: the customer pictures' recipes
    bool customer_people_read = false;
    std::shared_ptr<gh::GpuModel> lotpeople_gpu;
    std::string lotpeople_for;
    std::map<std::string, gh::Mat4> lotpeople_xf;
    bool lot_browser = false;      // one came by on this visit
    size_t lot_browser_car = 0;    // round which lot car
    uint32_t lot_browser_seed = 0;
    Uint64 lot_browser_since = 0;
    std::string lot_people_screen;  // the screen last frame, to roll the browser on each new visit
    std::shared_ptr<gh::GpuModel> hall_chairs_gpu;  // the hall 3D chairs over the painted ones
    SDL_Texture* hall_floor_tex = nullptr;
    std::vector<std::string> stage_hide, bidders_hide;
    float bid_raise[4] = {0, 0, 0, 0};  // seconds each floor bidder keeps the paddle up
    int stage_call = 0;                 // the call on the board (gh::kStageCalls, 0 none)
    Uint64 auction_hold_until = 0;      // after the hammer: the SOLD board stays up a moment before the next car
    gh::Camera auction_home_cam;        // the stage view a new car comes up in (the crowd is placed for it)
    std::vector<std::string> auction_queue;  // Updated auction: the next cars on the block (folders), shown as Coming Up
    Uint64 inspect_until = 0;           // Enhanced: the car on the block shows its condition colors until then
    bool inspect_used = false;          // once per car
    gh::SaleDay sale_day = gh::SaleDay::none;  // Enhanced: today's theme at the auction (rolled each visit)
    bool buyer_moment = false;  // a calm moment came (walked into the Workshop, a job paid): a buyer may come by
    // Enhanced outdoor light from the player's clock (GH_CLOCK=HH:MM and GH_MONTH=N override it, for tests)
    std::shared_ptr<SDL_GPUTexture> sky_tinted;
    int sky_w_tinted = 0, sky_h_tinted = 0;
    std::string sky_tinted_key;
    Uint64 clock_checked = 0;
    float clock_hour = 12;
    int clock_month = 6;
    bool weather_today = false;  // L7: an overcast, wet day on the Updated lot (GH_WEATHER=0/1 for tests)
    auto read_clock = [&]() {
        SDL_Time t;
        SDL_DateTime dt;
        if (SDL_GetCurrentTime(&t) && SDL_TimeToDateTime(t, &dt, true)) {
            clock_hour = float(dt.hour) + float(dt.minute) / 60.0f;
            clock_month = dt.month;
            weather_today = gh::weather_day(dt.year, dt.month, dt.day);
        }
        if (const char* w = getenv("GH_WEATHER")) weather_today = atoi(w) != 0;
        if (const char* c = getenv("GH_CLOCK")) { int hh = 0, mm = 0; if (sscanf(c, "%d:%d", &hh, &mm) >= 1) clock_hour = float(hh) + float(mm) / 60.0f; }
        if (const char* c = getenv("GH_MONTH")) clock_month = std::clamp(atoi(c), 1, 12);
    };
    std::map<std::string, std::shared_ptr<gh::GpuModel>> blocks_cache;  // cinder blocks per car and wheels off
    auto blocks_for = [&](const std::shared_ptr<gh::GpuModel>& gpu, const gh::Model& model, const std::vector<std::string>& hidden,
                          float ground, const std::vector<gh::WheelPoint>* wheels) {
        std::string key = std::to_string(reinterpret_cast<uintptr_t>(gpu.get())) + "@" + std::to_string(int(std::lround(ground * 10)));
        for (const auto& h : hidden) key += "|" + h;
        auto it = blocks_cache.find(key);
        if (it != blocks_cache.end()) return it->second;
        if (blocks_cache.size() > 64) blocks_cache.clear();
        gh::Model m = gh::make_cinder_blocks(model, hidden, ground, wheels);
        auto g = m.vertices.empty() ? nullptr : r3d.upload(m);
        blocks_cache[key] = g;
        return g;
    };
    const gh::GpuModel* bay_car = nullptr;
    gh::recap::Roll recap_roll;  // gap-check N11: the career recap and credits after the last chapter
    int phoenix_shot = -1;  // trades C5: a traded chassis just back to 100%, its photo is taken next workshop frame
    float bay_floor_y = 0;
    std::vector<std::string> bay_hide, bay_car_hidden;
    // Enhanced INTERIOR tab cutaway: the inside's top parts (a headliner, a sleeper's TV...) step aside while the
    // camera looks down from above them, so the dash and seats show; seen from the side or below they're there.
    float overhead_cut = 1e30f;   // car-space height of the cut (refresh_hidden)
    bool overhead_off = false;
    std::map<std::string, std::array<float, 4>> cond_tints;  // Show Condition colors by mesh node
    // Parts not drawn: those not fitted, and on the Engine / Body / Running Gear tabs, the other regions' parts.
    auto refresh_hidden = [&]() {
        car_hidden = car_state ? car_state->hidden_nodes() : std::vector<std::string>{};
        if (car_state && shop.tab != 0 && ui.current_name() == "workshop")
            for (const auto& f : car_state->fitted())
                if (const gh::PartDef* d = car_def.part(f.id); d && int(d->region) != shop.tab) car_hidden.push_back(d->mesh);
        // Enhanced campers and RVs: the INTERIOR tab is the Body tab with only the living area showing, and the
        // Body tab leaves the living area out (it sits behind the walls anyway)
        const bool inside_tab = car_state && shop.tab == 2 && shop.interior && !car_def.interior.empty();
        if (car_state && shop.tab == 2 && ui.current_name() == "workshop" && !car_def.interior.empty())
            for (const auto& f : car_state->fitted())
                if (const gh::PartDef* d = car_def.part(f.id); d && int(d->region) == 2 && car_def.is_interior(d->mesh) != inside_tab)
                    car_hidden.push_back(d->mesh);
        // ...and nothing else: bits of art that belong to no part (a siren, a loose hose) stay off the INTERIOR tab
        if (inside_tab && ui.current_name() == "workshop")
            for (const auto& dp : car.parts)
                if (!car_def.is_interior(dp.node)) car_hidden.push_back(dp.node);
        overhead_cut = 1e30f;
        if (inside_tab && ui.current_name() == "workshop" && settings.updated()) {
            std::map<std::string, std::pair<float, float>> ys;  // inside mesh -> (lowest, highest) y
            float lo = 1e30f, hi = -1e30f;
            for (const auto& dp : car.parts)
                if (car_def.is_interior(dp.node))
                    for (uint32_t i = dp.first; i < dp.first + dp.count && i < car.vertices.size(); ++i) {
                        const float y = car.vertices[i].pos[1];
                        auto it = ys.try_emplace(dp.node, y, y).first;
                        it->second.first = std::min(it->second.first, y);
                        it->second.second = std::max(it->second.second, y);
                        lo = std::min(lo, y);
                        hi = std::max(hi, y);
                    }
            if (hi > lo) {
                overhead_cut = lo + 0.72f * (hi - lo);
                if (overhead_off)
                    for (const auto& [node, r] : ys) {
                        std::string low = node;
                        for (auto& ch : low) ch = char(std::tolower((unsigned char)ch));
                        if (r.first >= overhead_cut || low.find("headliner") != std::string::npos ||  // the rest is clipped
                            low == "$int_suede")
                            car_hidden.push_back(node);
                    }
            }
        }
        // Non-part meshes ("#0..", "$0..", "^0..": frames and bare bones) show only in their own region's mode
        // (SpecEd's 3DSNotes.txt).
        if (car_state && shop.tab != 0 && ui.current_name() == "workshop") {
            static const char prefix[4] = {0, '#', '$', '^'};
            for (const auto& dp : car.parts)
                if (dp.node.size() >= 2 && dp.node[1] == '0' && (dp.node[0] == '#' || dp.node[0] == '$' || dp.node[0] == '^') &&
                    (dp.node[0] != prefix[std::clamp(shop.tab, 1, 3)] || inside_tab))
                    car_hidden.push_back(dp.node);
        }
    };
    // fresh: a new car (new paint, all stock parts, empty bin); false keeps them (art reload).
    auto load_car = [&](const std::string& folder, bool fresh = true) {
        std::string err;
        if (!gh::load_model(pack_for(folder), "cars/" + folder + "/" + folder + ".gltf", car, err, draw.upscaled())) {
            SDL_Log("car: %s", err.c_str());
            return false;
        }
        car_gpu = r3d.upload(car);
        car_frame = -1;  // an owned bike's frame color is set again by whoever loads it
        if (fresh || !car_state) {
            new_paint();
            paint_reset();
            layers.clear();
            if (settings.updated()) layers.rebase(paint_tex.img, fin_map.img);
            std::string derr;
            car_state.reset();
            shop.bin.clear();
            shop.bin_scroll = 0;
            shop.status.clear();
            if (gh::load_cardef(pack_for(folder), folder, car_def, derr)) {
                car_state = std::make_unique<gh::Auto>(car_def);
                car_state->fill_stock();
            } else {
                SDL_Log("car parts: %s", derr.c_str());
            }
        }
        show_bike = car_state && car_def.kind == gh::VehicleKind::bike;
        show_kart = car_state && gh::kind_profile(car_def).id == "kart";
        show_small = car_state && gh::kind_profile(car_def).size == gh::SizeClass::small;
        show_start = car_state && car_def.has_start_view;
        std::copy(std::begin(car_def.start_view), std::end(car_def.start_view), std::begin(show_start_view));
        show_upright = show_bike && car_def.upright;
        show_lean = car_state && settings.updated() && !car_def.upright ? gh::kind_profile(car_def).lean : 0.0f;
        refresh_hidden();
        auto it = std::find(car_list.begin(), car_list.end(), folder);
        if (it != car_list.end()) car_index = size_t(it - car_list.begin());
        place_car();
        SDL_Log("car: %s (%zu triangles)", car.name.c_str(), car.vertices.size() / 3);
        return true;
    };
    // Mechanics: the sign-in roster, the one signed in, and pop-up boxes.
    std::vector<gh::CarInfo> car_infos;
    auto list_car_infos = [&]() {
        car_infos = gh::list_cars(pack);
        for (auto& c : gh::list_cars(custom_pack))
            if (c.id >= 1000 && !gh::find_car(car_infos, c.id)) car_infos.push_back(std::move(c));
        std::vector<int> yard;  // semis and trailers park in the Truck Yard, not the car lot
        for (const auto& c : car_infos) if (gh::is_yard_vehicle(c)) yard.push_back(c.id);
        gh::set_yard_car_ids(yard);
    };
    list_car_infos();
    std::vector<gh::Job> jobs = gh::load_jobs(pack);
    {  // Chapter 2 (Enhanced only; career.h): numbers 100 and up, skipped in Original
        std::string err;
        if (!gh::load_story(pack, car_infos, jobs, err)) SDL_Log("chapter 2: %s", err.c_str());
    }
    SDL_Log("jobs: %zu", jobs.size());
    // Random customer jobs, once the scripted ones are done: the one running, and the one being offered.
    gh::CommentBook comment_book;
    if (!gh::load_comments(pack, comment_book)) SDL_Log("no random jobs (jobs/random/comments.txt)");
    std::optional<gh::Job> random_job, job_offer;
    gh::talk::Library talk_lib;  // Enhanced customer talk (talk.h): who says what, moods, events
    {
        std::string err;
        if (!gh::talk::load_library(pack, comment_book, talk_lib, err)) SDL_Log("customer talk: %s", err.empty() ? "none in the pack" : err.c_str());
        else SDL_Log("customer talk: %zu lines, %zu people", talk_lib.size(), talk_lib.cast.size());
    }
    std::optional<gh::talk::FindOffer> find_order;  // a find-me-a-car order being offered
    std::optional<gh::talk::PileAsk> pile_offer;     // someone asking to buy one part from the sell pile
    std::optional<gh::Job> call_job;                // the job as it would be after a phone call's wish
    auto job_by_id = [&](int id) -> const gh::Job* {
        if (id != gh::kRandomJobId) return gh::find_job(jobs, id);
        return random_job ? &*random_job : job_offer ? &*job_offer : nullptr;
    };
    gh::Roster roster(gh::u8path(userdir.empty() ? "." : userdir) / "mechanics");
    const std::string mech_dir = gh::u8str(gh::u8path(userdir.empty() ? "." : userdir) / "mechanics");
    roster.load();
    gh::SignIn signin(roster);
    signin.update_buttons(ui);
    gh::Dialog dlg;
    gh::GameMenu menu;  // Esc menu and settings panel (not in the original)
    gh::KeyPicture keypic;  // the keyboard and mouse picture (Settings > Keys > Picture, Esc menu Keys)
    bool keypic_save = false;  // Save Picture: written after the next frame is drawn
    // Window sizes offered: the ones that fit the screen the window is on.
    auto menu_sizes = [&] {
        SDL_Rect b{};
        SDL_DisplayID dpy = SDL_GetDisplayForWindow(win);
        if (!dpy || !SDL_GetDisplayBounds(dpy, &b)) b = {};
        menu.set_window_sizes(gh::window_sizes(b.w, b.h, settings.width, settings.height));
    };
    std::vector<std::pair<std::string, std::string>> style_goals;  // style id, unlock goal ("" = always open)
    std::map<std::string, SDL_Color> style_accent_rgb;              // style id, its accent color (Style Options)
    std::map<std::string, std::pair<SDL_Color, SDL_Color>> style_card;  // style id, its pop-up card edge and fill
    // The cards and plates the game draws itself (Lot List, Coming Up, For Sale, hover cards): the original's
    // button yellow on black, or the UI style's edge and fill (pack skins/index.json "card").
    SDL_Color card_edge{214, 165, 33, 255}, card_fill{0, 0, 0, 255};
    auto set_rgba = [&](SDL_Color c, int a) { SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, Uint8(a)); };
    {   // UI styles in the pack (made by tools/skins/make_skins.py)
        std::vector<std::pair<std::string, std::string>> styles;
        if (auto j = pack.load_json("skins/index.json"); j && j->is_array())
            for (const auto& e : *j)
                if (e.is_object() && e.value("id", std::string()).size() && e.value("name", std::string()).size())
                {
                    styles.emplace_back(e.value("id", std::string()), e.value("name", std::string()));
                    style_goals.emplace_back(e.value("id", std::string()), e.value("unlock", std::string()));
                    if (e.contains("accent") && e["accent"].is_array() && e["accent"].size() == 3) {
                        const auto& a = e["accent"];
                        style_accent_rgb[e.value("id", std::string())] =
                            SDL_Color{Uint8(a[0].get<int>()), Uint8(a[1].get<int>()), Uint8(a[2].get<int>()), 255};
                    }
                    if (e.contains("card") && e["card"].is_array() && e["card"].size() == 6) {
                        const auto& c = e["card"];
                        auto u = [&](size_t i) { return Uint8(std::clamp(c[i].is_number_integer() ? c[i].get<int>() : 0, 0, 255)); };
                        style_card[e.value("id", std::string())] = {SDL_Color{u(0), u(1), u(2), 255}, SDL_Color{u(3), u(4), u(5), 255}};
                    }
                }
        menu.set_styles(styles);
    }
    // Style unlocks (Settings "Style Unlocks"): the styles no mechanic on the list has opened yet.
    std::set<std::string> styles_locked, style_extras;
    auto refresh_style_locks = [&]() {
        std::vector<const gh::Mechanic*> ms;
        for (int k = 0; k < gh::Mechanic::kMaxSlots; ++k)
            if (roster.at(k)) ms.push_back(&*roster.at(k));
        styles_locked = gh::locked_styles(style_goals, ms);
        menu.set_locked_styles(styles_locked);
        // story extras for the Style Options page, opened by any mechanic (like the style unlocks)
        style_extras.clear();
        for (const gh::Mechanic* sm : ms) {
            if (sm->sandbox) continue;
            if (gh::badge_earned(*sm, "barn_red")) style_extras.insert("barn_red");          // Hank's Pick accent
            if (gh::badge_earned(*sm, "like_new")) style_extras.insert("gold");              // Master Restorer trim
            if (gh::badge_earned(*sm, "mud_season")) style_extras.insert("camo");            // Mud Season accent
            if (gh::badge_earned(*sm, "two_wheel_legend")) style_extras.insert("spark");     // spark-plug pointer
        }
        menu.set_style_extras(style_extras);
    };
    refresh_style_locks();
    // The style drawn: the setting's, if the pack has it (else the original art).
    std::map<std::string, bool> skin_have;  // looked up once per style
    auto skin_now = [&]() -> std::string {
        std::string id = settings.skin();
        if (id.empty()) return id;
        if (settings.style_unlocks && styles_locked.count(id)) id = "steel";  // locked: the default look meanwhile
        auto it = skin_have.find(id);
        if (it == skin_have.end()) it = skin_have.emplace(id, pack.exists("skins/" + id + "/gfx/Gfx24/workshop.png")).first;
        return it->second ? id : std::string();
    };
    // A style with its own layout (skins/<id>/layout.json): per screen, the 640 moves and the 16:9 design's.
    std::map<std::string, std::map<std::string, gh::SkinScreen>> skin_layouts;  // read once per style
    auto skin_layout = [&](const std::string& screen) -> const gh::SkinScreen* {
        const std::string id = skin_now();
        if (id.empty()) return nullptr;
        auto it = skin_layouts.find(id);
        if (it == skin_layouts.end()) {
            it = skin_layouts.emplace(id, std::map<std::string, gh::SkinScreen>{}).first;
            if (auto j = pack.load_json("skins/" + id + "/layout.json"); j && j->is_object()) {
                auto read = [](const nlohmann::json& a, std::vector<gh::SkinMove>& out) {
                    if (!a.is_array()) return;
                    for (const auto& m : a) {
                        if (!m.is_array() || m.size() != 8) continue;
                        float v[8];
                        bool ok = true;
                        for (int k = 0; k < 8; ++k) ok &= m[size_t(k)].is_number() && (v[k] = m[size_t(k)].get<float>(), true);
                        if (ok && v[2] > 0 && v[3] > 0 && v[6] > 0 && v[7] > 0)
                            out.push_back({{v[0], v[1], v[2], v[3]}, {v[4], v[5], v[6], v[7]}});
                    }
                };
                for (auto s = j->begin(); s != j->end(); ++s) {
                    if (!s->is_object()) continue;
                    gh::SkinScreen sc;
                    if (s->contains("moves")) read((*s)["moves"], sc.moves);
                    if (s->contains("wide")) read((*s)["wide"], sc.wide);
                    if (!sc.moves.empty()) it->second[s.key()] = sc;  // the 640 layout is a must
                }
            }
        }
        auto f = it->second.find(screen);
        return f == it->second.end() ? nullptr : &f->second;
    };
    int mech_slot = -1;
    bool car_is_workshop = false;  // the car loaded is the workshop car (not one in the lot or at the auction)
    // Sandbox (Enhanced, unlocked by the Legend badge): a free-build copy of the garage per sign-in row, kept apart in
    // mechanics/sandbox (its own save and paint), so the career is never touched.
    gh::Roster sandbox_roster(gh::u8path(userdir.empty() ? "." : userdir) / "mechanics" / "sandbox");
    sandbox_roster.load();
    bool in_sandbox = false;
    // The Car Editor's practice workshop (C1): one throwaway mechanic whose workshop holds the car being edited.
    gh::Roster practice_roster(gh::u8path(userdir.empty() ? "." : userdir) / "mechanics" / "practice");
    practice_roster.load();
    bool in_practice = false;
    auto active_roster = [&]() -> gh::Roster& { return in_practice ? practice_roster : in_sandbox ? sandbox_roster : roster; };
    auto mech = [&]() -> gh::Mechanic* {
        gh::Roster& r = active_roster();
        return mech_slot >= 0 && r.at(mech_slot) ? &*r.at(mech_slot) : nullptr;
    };
    // Enhanced diagnose job (diagnose.h) on the car in the workshop right now, or nullptr.
    auto diag_job = [&]() -> gh::Job* {
        gh::Mechanic* m = mech();
        if (!settings.updated() || !m || !random_job || m->job != gh::kRandomJobId || !gh::diag::is_diag(*random_job)) return nullptr;
        if (!car_state || !car_is_workshop || car_def.id != random_job->car_id) return nullptr;
        return &*random_job;
    };
    shop.on_take = [&](gh::FittedPart& taken) -> std::string {  // a hidden fault shows itself once it's off the car
        gh::Job* j = diag_job();
        if (!j) return "";
        std::string said = gh::diag::on_pull(*j, taken, car_def);
        if (gh::Mechanic* m = mech()) m->random_job = gh::job_to_json(*j);
        return said;
    };
    // D1/G4: a part with an "unlock" key shows once it is open: a secret on this computer, or the mechanic's unlock
    // or goal; "secret" parts open only when the game hands out "part:<folder>:<name>".
    gh::set_part_unlock_check([&](const std::string& key, const std::string& folder, const std::string& part) {
        const std::string own = "part:" + folder + ":" + part;
        auto has = [](const std::vector<std::string>& v, const std::string& k) { return std::find(v.begin(), v.end(), k) != v.end(); };
        if (has(settings.secrets, own) || (key != "secret" && has(settings.secrets, key))) return true;
        const gh::Mechanic* m = mech();
        if (!m) return false;
        if (has(m->unlocks, own)) return true;
        if (key == "secret") return false;
        return has(m->unlocks, key) || gh::style_goal_met(key, *m);
    });
    auto current_month = [] {  // G3: 1-12 by the computer's clock
        SDL_Time t = 0;
        SDL_DateTime dt{};
        return SDL_GetCurrentTime(&t) && SDL_TimeToDateTime(t, &dt, true) ? dt.month : 0;
    };
    if (settings.updated()) gh::set_pick_month(current_month());  // seasonal types (tractors) by the PC's month
    auto sync_my_colors = [&]() {
        if (paint_colors.size() < gh::kMyColorBase + gh::kMyColors) return;
        const gh::Mechanic* m = mech();
        for (size_t k = 0; k < gh::kMyColors; ++k)
            paint_colors[gh::kMyColorBase + k] = m && k < m->my_colors.size() ? gh::Rgb{m->my_colors[k][0], m->my_colors[k][1], m->my_colors[k][2]}
                                                                               : gh::Rgb{0.5f, 0.5f, 0.5f};
    };
    // Enhanced vehicle logbook (logbook.h, gap check C4): names for its lines, the past owners a vehicle comes
    // with, and writing it up as vehicles change (when they leave the Workshop, at each save for the lot).
    std::map<int, gh::CarDef> log_defs;
    gh::logbook::Namer log_names;
    log_names.part = [&](int car_id, int part_id) -> std::string {
        auto it = log_defs.find(car_id);
        if (it == log_defs.end()) {
            const gh::CarInfo* info = gh::find_car(car_infos, car_id);
            gh::CarDef d;
            std::string err;
            if (!info || !gh::load_cardef(pack_for(info->folder), info->folder, d, err)) return {};
            it = log_defs.emplace(car_id, std::move(d)).first;
        }
        const gh::PartDef* pd = it->second.part(part_id);
        return pd ? pd->name : std::string();
    };
    log_names.paint = [&](int i) { return i >= 0 ? gh::paint_name(size_t(i)) : std::string(); };
    auto log_start = [&](gh::Mechanic& m, gh::OwnedCar& c, const std::string& how) {
        if (!settings.updated() || c.job_car) return;
        const gh::CarInfo* info = gh::find_car(car_infos, c.car_id);
        const auto tag = gh::talk::vehicle_tag(talk_lib, info, info ? info->kind_id : std::string("car"));
        const uint32_t seed = uint32_t(m.slot) * 100003u + uint32_t(c.career_num) * 7919u + uint32_t(c.car_id);
        gh::logbook::start(c, gh::cal::day(m), gh::logbook::past_owners(tag.cls, tag.year, gh::cal::date().year, seed), how);
    };
    auto log_sync = [&](gh::Mechanic& m, gh::OwnedCar& c) {
        if (!settings.updated() || c.job_car) return;
        if (c.log.empty() && !c.log_snap.set) log_start(m, c, "");  // a vehicle that came some other way still gets its past
        else gh::logbook::sync(c, gh::cal::day(m), log_names);
    };
    auto log_price = [](float v) {  // "$1,200"
        std::string t = gh::format_cash(std::round(v));
        if (t.size() > 3 && t.compare(t.size() - 3, 3, ".00") == 0) t.resize(t.size() - 3);
        return t;
    };
    // Copies the workshop car and parts bin back into the mechanic and writes the save.
    std::function<void()> badge_hook;  // Enhanced achievements, checked after each save (set up further on)
    std::function<void(gh::Mechanic&, const std::vector<gh::bills::Event>&)> bill_events;  // shop growth: the bills' boxes (set up further on)
    auto save_mech = [&]() {
        gh::Mechanic* m = mech();
        if (!m) return;
        if (gh::OwnedCar* c = m->workshop_car(); c && car_is_workshop && car_state && car_def.id == c->car_id) {
            // Parts this car's part list doesn't know right now (the Enhanced parts kit while playing in
            // Original) stay in the save as they were.
            auto unknown = [&](const gh::OwnedPart& p) { return car_def.part(p.id) == nullptr; };
            std::vector<gh::OwnedPart> kept;
            std::copy_if(c->parts.begin(), c->parts.end(), std::back_inserter(kept), unknown);
            c->parts = kept;
            for (const auto& f : car_state->fitted())
                c->parts.push_back({f.id, c->car_id, f.condition, f.wiggle, f.bolted, f.bolts_out, f.size, f.wide, f.lib});
            c->paint = car_paint_index;
            c->finish = car_finish;
            c->worn = car_worn;
            c->frame = car_frame;
            c->paint2 = slot_paint[1];
            c->paint3 = slot_paint[2];
            c->look = car_look;
            c->style = car_style;
            auto& bank = m->bank(c->car_id);
            kept.clear();
            std::copy_if(bank.bin.begin(), bank.bin.end(), std::back_inserter(kept), unknown);
            bank.bin = kept;
            for (const auto& f : shop.bin) bank.bin.push_back({f.id, c->car_id, f.condition, f.wiggle, true, 0, f.size, f.wide, f.lib});
        }
        if (!active_roster().save(*m)) SDL_Log("save: %s", active_roster().error().c_str());
        if (badge_hook) badge_hook();
    };
    // Boxes waiting their turn behind the one showing.
    std::vector<gh::Dialog> later;
    auto show = [&](gh::Dialog d) {
        if (dlg.open()) later.push_back(std::move(d));
        else dlg = std::move(d);
    };
    // Save safety (gap check P4): tell the player when a damaged save was swapped for its newest good copy.
    auto show_rescued = [&](gh::Roster& r) {
        if (r.recovered().empty()) return;
        std::string text;
        for (const auto& line : r.recovered()) text += (text.empty() ? "" : " ") + line;
        show(gh::Dialog::message(gh::Dialog::Style::signin, "Save Rescued", text));
        r.clear_recovered();
    };
    show_rescued(roster);
    show_rescued(sandbox_roster);
    show_rescued(practice_roster);
    // Achievements (Enhanced): what the save can't tell is gathered at sign-in (photos on disk, the player's own
    // cars); each check adds the workshop car's state, then any badge newly earned gets a box (one box for many).
    gh::BadgeFacts badge_facts;
    constexpr float kSandboxCash = 1000000.0f;
    badge_hook = [&]() {
        gh::Mechanic* m = mech();
        if (!m || !settings.updated()) return;
        if (m->sandbox) {  // money never runs out; no badges here
            if (m->cash < kSandboxCash / 2) { m->cash = kSandboxCash; active_roster().save(*m); }
            return;
        }
        if (gh::OwnedCar* c = m->workshop_car(); c && car_is_workshop && car_state && car_def.id == c->car_id) {
            const double phoenix_before = m->stats.count("phoenix") ? m->stats["phoenix"] : 0;
            gh::note_workshop_car(*m, *c, *car_state);
            if (m->stats.count("phoenix") && m->stats["phoenix"] > phoenix_before) phoenix_shot = c->career_num;
            gh::best_stat(*m, "bin_most", double(shop.bin.size()));
        }
        {
            std::time_t t = std::time(nullptr);
            if (const std::tm* lt = std::localtime(&t); lt && lt->tm_hour >= 2 && lt->tm_hour < 5) m->stats["night_owl"] = 1;
        }
        badge_facts.jobs = &jobs;
        const std::vector<int> got = gh::award_badges(*m, badge_facts, gh::date_today());
        if (got.empty()) return;
        if (!active_roster().save(*m)) SDL_Log("save: %s", active_roster().error().c_str());
        const auto& list = gh::badges();
        for (int i : got) SDL_Log("achievement: %s", list[size_t(i)].name);
        sounds.play("sound/extra/achievement.wav");  // a torque wrench clicking: done right (achievements are Enhanced only)
        std::vector<int> plain;
        for (int i : got) {
            if (std::string(list[size_t(i)].id) == "legend") {
                show(gh::Dialog::message(gh::Dialog::Style::game, "* Legend *",
                     "You've earned the Legend badge. There's nothing left this garage can teach you.\nYour Sandbox garage is open on the sign-in screen: every car, color and sticker, and money that never runs out.\n" +
                     gh::secret_line(*m)));
            } else {
                plain.push_back(i);
            }
        }
        if (plain.size() <= 2) {
            for (int i : plain)
                show(gh::Dialog::message(gh::Dialog::Style::game, list[size_t(i)].secret ? "Secret Found!" : "Achievement!",
                     std::string(list[size_t(i)].name) + "\n" + list[size_t(i)].goal + "." +
                     (list[size_t(i)].secret ? "\n" + gh::secret_line(*m) : std::string())));
        } else {
            std::string names;
            for (size_t k = 0; k < plain.size() && k < 6; ++k) names += std::string(k ? ", " : "") + list[size_t(plain[k])].name;
            if (plain.size() > 6) names += " and " + std::to_string(plain.size() - 6) + " more";
            bool any_secret = false;
            for (int i : plain) any_secret = any_secret || list[size_t(i)].secret;
            show(gh::Dialog::message(gh::Dialog::Style::game, "Achievements!",
                 "You've earned " + std::to_string(plain.size()) + " achievements: " + names + "." +
                 (any_secret ? "\n" + gh::secret_line(*m) : std::string())));
        }
        sounds.play("sound/Sound16/misc/gamego.wav");
    };
    // Each owned car's paint texture: mechanics/paint/<row>-<car number>.png (the customer's car: <row>-job.png).
    auto paint_path = [&](const gh::OwnedCar& c) {
        gh::Mechanic* m = mech();
        auto dir = gh::u8path(userdir.empty() ? "." : userdir) / "mechanics" /
                   (in_practice ? "practice/paint" : in_sandbox ? "sandbox/paint" : "paint");
        return gh::u8str(dir / (std::to_string(m ? m->slot : 0) + "-" + (c.job_car ? (m ? gh::bays::job_paint_name(*m, c) : std::string("job")) : std::to_string(c.career_num)) + ".png"));
    };
    auto save_paint_for = [&](const gh::OwnedCar& c) {
        std::error_code ec;
        std::filesystem::create_directories(gh::u8path(paint_path(c)).parent_path(), ec);
        if (!paint_tex.save(paint_path(c))) SDL_Log("paint: can't save %s", paint_path(c).c_str());
        if (!layers.save(paint_path(c))) SDL_Log("paint: can't save the layers of %s", paint_path(c).c_str());
        if (settings.updated()) fin_map.save(paint_path(c) + ".finish.png");
    };
    auto save_mech_raw = [&]() {  // writes the save as it stands (no copying from the workshop)
        if (gh::Mechanic* m = mech(); m && settings.updated())  // logbooks of the vehicles out of the Workshop
            for (auto& c : m->cars)
                if (!c.in_workshop) log_sync(*m, c);
        if (gh::Mechanic* m = mech(); m && !active_roster().save(*m)) SDL_Log("save: %s", active_roster().error().c_str());
        if (badge_hook) badge_hook();
    };
    // Enhanced StoreRoom (storeroom.h): car models of stored parts, loaded once (the workshop car's own, with its kit,
    // comes from car_def). Parts of every model can sit on the shelves.
    std::map<int, gh::CarDef> store_defs;
    auto store_def = [&](int id) -> const gh::CarDef* {
        if (car_state && car_def.id == id) return &car_def;
        auto it = store_defs.find(id);
        if (it == store_defs.end()) {
            const gh::CarInfo* info = gh::find_car(car_infos, id);
            gh::CarDef d;
            std::string err;
            if (!info || !gh::load_cardef(pack_for(info->folder), info->folder, d, err)) return nullptr;
            it = store_defs.emplace(id, std::move(d)).first;
        }
        return &it->second;
    };
    const gh::storeroom::DefFor store_for = [&](int id) { return store_def(id); };
    // B5: when the last vehicle of a model leaves (sold, or the customer drove off), its Parts Bin moves onto the
    // shelves as far as there is room; nothing is ever thrown away.
    bool wish_check_store = false;  // leftovers moved onto the shelves: tell any starred part among them (wishlist.h)
    auto after_car_left = [&](int car_id) {
        gh::Mechanic* m = mech();
        if (!m || !settings.updated() || car_id < 0) return;
        if (const int n = gh::storeroom::move_leftovers(store_for, *m, car_id); n > 0)
        {
            SDL_Log("storeroom: %d leftover part(s) of car %d put on the shelves", n, car_id);
            wish_check_store = true;
        }
    };
    // A traded part for a model you don't have goes onto the StoreRoom shelves when there's room (true: it did).
    auto trade_to_shelf = [&](int car_id) {
        gh::Mechanic* m = mech();
        if (!m || !settings.updated()) return false;
        const int n = gh::storeroom::move_leftovers(store_for, *m, car_id);
        if (n > 0) wish_check_store = true;
        return n > 0;
    };
    // Shows the skill-up message when the mechanic has just moved up a level.
    auto check_skill = [&]() {
        gh::Mechanic* m = mech();
        if (!m) return;
        // Economy W2: the Mekada test asks for its fee once everything else is done; asked again every 5 jobs if not paid.
        if (settings.updated() && !m->sandbox && gh::mekada_test_ready(*m, jobs) && !gh::econ::mekada_fee_paid(*m)) {
            const int done = m->completed_job_count() + m->random_done;
            const auto asked = m->stats.find("mekada_asked");
            if (asked == m->stats.end() || done >= int(asked->second) + 5) {
                m->stats["mekada_asked"] = done;
                const std::string fee = gh::econ::dollars(gh::econ::tuning().mekada_fee);
                if (m->cash >= gh::econ::tuning().mekada_fee)
                    show(gh::Dialog::confirm(gh::Dialog::Style::game, "The Mekada Test",
                                             "Mekada will test you for their top rank. The test and certificate cost " + fee + ". Take it now?",
                                             "mekadafee"));
                else
                    show(gh::Dialog::message(gh::Dialog::Style::game, "The Mekada Test",
                                             "Mekada will test you for their top rank once you can pay " + fee + " for the test and certificate."));
            }
        }
        if (auto msg = settings.updated() ? gh::check_skill_enhanced(*m, jobs) : m->check_skill_advance()) {
            // Two boxes like the original (0x461536): Skill Advance, then Available Cars.
            const std::string more = "\nYou'll have access to more cars";
            size_t cut = msg->find(more);
            show(gh::Dialog::message(gh::Dialog::Style::game, "Skill Advance", msg->substr(0, cut)));
            gh::first_date(*m, "skill" + std::to_string(m->skill), gh::date_today());  // for Garage Records
            if (cut != std::string::npos)
                show(gh::Dialog::message(gh::Dialog::Style::game, "Available Cars", msg->substr(cut + 1)));
            save_mech();
        }
        if (settings.updated() && !m->sandbox) {  // R1/R2: a new step inside the rank, or Master and Grand Mekada
            const int tier_before = gh::ranks::tier(*m);
            if (auto line = gh::ranks::check(*m, jobs)) {
                if (gh::ranks::tier(*m) > tier_before) gh::first_date(*m, "rank" + std::to_string(gh::ranks::tier(*m)), gh::date_today());
                show(gh::Dialog::message(gh::Dialog::Style::game, "Rank", *line + " A new certificate is on the bay wall."));
                save_mech();
            }
        }
    };
    // Off-road vehicles a customer brings in (ATVs, karts, minibikes, buggies) come in muddy two times in three, farm
    // tractors one time in two.
    auto muddy_arrival = [&](const gh::Mechanic& mm, const gh::OwnedCar& oc) {
        const gh::CarInfo* info = gh::find_car(car_infos, oc.car_id);
        if (!info) return false;
        const uint32_t h = uint32_t(mm.job) * 2654435761u + uint32_t(oc.car_id) * 40503u;
        if (gh::tractor_vehicle(*info)) return h % 2u == 0;  // farm tractors: straight from the field one time in two
        if (!gh::offroad_vehicle(*info)) return false;
        return h % 3u != 0;
    };
    // Loads one of the mechanic's cars (or nothing): the workshop car with its parts bin, or a car in the lot.
    auto show_owned = [&](gh::OwnedCar* c, bool workshop) {
        gh::Mechanic* m = mech();
        car_is_workshop = false;
        const gh::CarInfo* info = c ? gh::find_car(car_infos, c->car_id) : nullptr;
        if (!m || !info || !r3d.ok() || !load_car(info->folder)) {
            car_gpu.reset();
            car_state.reset();
            car_hidden.clear();
            shop.bin.clear();
            return;
        }
        car_is_workshop = workshop;
        std::vector<gh::FittedPart> parts;
        for (const auto& p : c->parts) parts.push_back({p.id, p.condition, p.bolted, p.wiggle, p.bolts_out, p.size, p.wide, p.lib});
        car_state->set_fitted(parts);
        if (!workshop) place_car();  // the lot: stands on what is fitted
        shop.bin.clear();
        if (workshop)
            for (const auto& p : m->bank(c->car_id).bin)
                if (car_def.part(p.id)) shop.bin.push_back({p.id, p.condition, true, p.wiggle, 0, p.size, p.wide, p.lib});
        if (!paint_colors.empty()) {
            car_paint_index = c->paint % int(paint_colors.size());
            const auto& col = paint_colors[size_t(car_paint_index)];
            car_paint[0] = col[0]; car_paint[1] = col[1]; car_paint[2] = col[2]; car_paint[3] = 1;
        }
        if (const gh::Job* j = c->job_car ? job_by_id(m->job) : nullptr; j && j->has_color()) {
            car_paint[0] = j->color[0]; car_paint[1] = j->color[1]; car_paint[2] = j->color[2]; car_paint[3] = 1;
        }
        car_finish = c->finish;
        car_worn = c->worn;
        car_frame = c->frame;
        slot_paint[0] = car_paint_index;
        slot_paint[1] = c->paint2;
        slot_paint[2] = c->paint3;
        car_look = c->look;
        car_style = c->style;
        paint_slot = 0;
        layers.clear();
        layer_pick = -1;
        fin_map.clear();
        if (paint_tex.load(paint_path(*c))) {
            if (settings.updated()) fin_map.load(paint_path(*c) + ".finish.png");
            paint_refresh();
            // its layers, when they were kept and still match the picture's size; otherwise the picture is the base
            if (settings.updated() && !layers.load(paint_path(*c), paint_tex.img.width)) layers.rebase(paint_tex.img, fin_map.img);
        } else if (const bool muddy = settings.updated() && car_gpu && c->job_car && m && muddy_arrival(*m, *c);
                   settings.updated() && (c->worn > 0 || muddy) && car_gpu) {  // aged (or muddy) paint, first time shown: once
            static const float age[4] = {0, 0.35f, 0.6f, 0.9f};
            const uint32_t seed = uint32_t(c->career_num * 7919 + c->car_id);
            if (c->worn > 0) paint_tex.weather(car, {car_paint[0], car_paint[1], car_paint[2]}, age[std::clamp(c->worn, 0, 3)], seed);
            else paint_tex.fill({car_paint[0], car_paint[1], car_paint[2]});
            // Barn-find patina: a tractor that sat for years in a shed is dusty over its faded, rusty paint.
            if (const gh::CarInfo* ti = gh::find_car(car_infos, c->car_id); ti && gh::tractor_vehicle(*ti) && c->worn >= 2)
                paint_tex.dust(car, c->worn >= 3 ? 0.8f : 0.5f, seed + 17u);
            if (muddy) paint_tex.mud(car, 0.35f + 0.5f * float((seed ^ uint32_t(m->job * 2654435761u)) % 100) / 100.0f, seed + uint32_t(m->job));
            paint_refresh();
            layers.rebase(paint_tex.img, fin_map.img);
            save_paint_for(*c);
        } else {
            paint_reset();
            if (settings.updated()) layers.rebase(paint_tex.img, fin_map.img);
        }
        if (!workshop && settings.lot_updated() && car_gpu && gh::lot_dust(c->parked) > 0) {  // dust, on the lot only
            gh::PaintTex dusty = paint_tex;
            dusty.dust(car, gh::lot_dust(c->parked), uint32_t(c->career_num * 131 + c->car_id));
            paint_gpu = r3d.ok() ? r3d.upload_texture(dusty.img) : nullptr;
        }
        refresh_hidden();
    };
    auto show_mech_car = [&]() {
        taped.clear();
        gh::Mechanic* m = mech();
        show_owned(m ? m->workshop_car() : nullptr, true);
    };
    auto save_paint = [&]() {  // the workshop car's paint texture
        gh::Mechanic* m = mech();
        if (gh::OwnedCar* c = m ? m->workshop_car() : nullptr; c && car_is_workshop) save_paint_for(*c);
    };
    // Enhanced parts kit: the signed-in mechanic's cars from before the kit (or from Original play) get its
    // missing stock parts once.
    auto give_kit = [&]() {
        gh::Mechanic* m = mech();
        if (!m || !gh::parts_kit()) return;
        std::map<int, gh::CarDef> defs;
        const int n = gh::give_kit_parts(*m, [&](int id) -> const gh::CarDef* {
            auto it = defs.find(id);
            if (it == defs.end()) {
                const gh::CarInfo* info = gh::find_car(car_infos, id);
                gh::CarDef d;
                std::string err;
                if (!info || !gh::load_cardef(pack_for(info->folder), info->folder, d, err)) return nullptr;
                it = defs.emplace(id, std::move(d)).first;
            }
            return &it->second;
        });
        if (n > 0) {
            SDL_Log("parts kit: %d car(s) given the new stock parts", n);
            active_roster().save(*m);
        }
    };
    auto sign_in = [&](int slot) {
        mech_slot = slot;
        gh::Mechanic* m = mech();
        if (!m) { mech_slot = -1; return; }
        if (m->bills.over && !m->sandbox) {  // Owner mode went under for good (G24)
            mech_slot = -1;
            show(gh::Dialog::message(gh::Dialog::Style::signin, "Closed for Good",
                 m->name + "'s shop went under in Owner mode. The doors are shut for good."));
            return;
        }
        if (!m->sandbox && settings.updated() && settings.last_mechanic != slot) { settings.last_mechanic = slot; save_settings(); }
        gh::first_date(*m, "since", gh::date_today());  // Garage Records start counting today
        if (m->sandbox) {  // every car, color, finish and sticker; a million dollars that tops itself up
            m->skill = 4;
            m->cash = std::max(m->cash, kSandboxCash);
            for (const char* p : {"ranger_green", "candy_apple_red", "primer_grey", "barn_red", "harvest_gold", "pit_crew_orange"})
                if (std::find(m->paints.begin(), m->paints.end(), p) == m->paints.end()) m->paints.push_back(p);
            for (const auto& d : gh::load_decals(pack))
                if (!d.unlock.empty() && d.unlock != gh::naughty::kDecalUnlock &&
                    std::find(m->unlocks.begin(), m->unlocks.end(), d.unlock) == m->unlocks.end())
                    m->unlocks.push_back(d.unlock);
            if (std::find(m->unlocks.begin(), m->unlocks.end(), "finish:pearl") == m->unlocks.end()) m->unlocks.push_back("finish:pearl");
            active_roster().save(*m);
        }
        // Santa's secret: a mechanic who got the apology opens it on this computer too (a save brought from elsewhere);
        // once open, every mechanic here has the naughty stickers and paints.
        if (m->stats.count("naughty_sorry") && m->stats["naughty_sorry"] >= 1 && !gh::naughty::open(settings)) {
            gh::naughty::open_for_good(settings);
            save_settings();
            refresh_secret_parts();
        }
        if (gh::naughty::open(settings) && gh::naughty::grant(*m)) active_roster().save(*m);
        {   // achievements: what the save can't tell
            namespace fs = std::filesystem;
            badge_facts = {};
            badge_facts.photos = gh::list_photos(gh::photo_dir(userdir, m->name)).size();
            for (const auto& ci : car_infos)  // the official cars (bikes have badges of their own; not the 2000s cars)
                if (gh::original_vehicle(ci)) badge_facts.official_cars.push_back(ci.id);
            std::error_code ec;
            const fs::path cars_dir = gh::u8path(custom_root) / "cars";
            for (fs::directory_iterator it(cars_dir, ec), end; !ec && it != end; it.increment(ec))
                if (fs::exists(it->path() / "car.json", ec)) badge_facts.made_custom = true;
            const fs::path mdir = gh::u8path(userdir.empty() ? "." : userdir) / "models";
            for (fs::directory_iterator it(mdir, ec), end; !ec && it != end; it.increment(ec)) {
                if (it->path().extension() != ".json") continue;
                std::ifstream in(it->path());
                nlohmann::json j = nlohmann::json::parse(in, nullptr, false);
                if (j.is_object() && j.value("car", std::string()).size() && fs::exists(cars_dir / gh::u8path(j.value("car", std::string())) / "car.json", ec))
                    badge_facts.made_model = true;
            }
        }
        random_job = m->job == gh::kRandomJobId ? gh::job_from_json(m->random_job) : std::nullopt;
        job_offer.reset();
        SDL_Log("mechanic: %s signed in (%s, %s)", m->name.c_str(), gh::skill_level(m->skill).name,
                gh::format_cash(m->cash).c_str());
        give_kit();
        show_mech_car();
        ui.show("workshop");
        set_scene(ui.current().scene);
        if (car_gpu) place_car();
        check_skill();
        if (badge_hook) badge_hook();  // an old save earns what it already proves
    };
    auto sign_out = [&]() {
        save_mech();
        mech_slot = -1;
        in_sandbox = false;
        signin.update_buttons(ui);
    };

    if (r3d.ok()) set_scene(ui.current().scene);
    if (r3d.ok() && load_car(opt.car)) {
        cam.drag(float(opt.cam_dx), float(opt.cam_dy));
        cam.zoom(float(opt.cam_wheel));
        if (!opt.parts.empty() && car_state) {  // test helper: "-id" takes a part off, "+id" fits one (and drops what it swaps with)
            std::vector<gh::FittedPart> f = car_state->fitted();
            std::stringstream ss(opt.parts);
            std::string item;
            while (std::getline(ss, item, ',')) {
                if (item.size() < 2) continue;
                const int id = std::atoi(item.c_str() + 1);
                f.erase(std::remove_if(f.begin(), f.end(), [&](const gh::FittedPart& p) { return p.id == id; }), f.end());
                const gh::PartDef* d = car_def.part(id);
                if (item[0] != '+' || !d) continue;
                f.erase(std::remove_if(f.begin(), f.end(), [&](const gh::FittedPart& p) {
                    const gh::PartDef* o = car_def.part(p.id);
                    return d->mutex && o && (o->mutex & d->mutex);
                }), f.end());
                gh::FittedPart np;
                np.id = id;
                if (size_t c = item.find(':'); c != std::string::npos) {  // "+1105:2w": a Huge, Wide tire (stance.h)
                    for (size_t k = c + 1; k < item.size(); ++k)
                        if (item[k] >= '0' && item[k] <= '2') np.size = item[k] - '0';
                        else if (item[k] == 'w') np.wide = true;
                }
                f.push_back(np);
            }
            car_state->set_fitted(f);
            refresh_hidden();
        }
        if (opt.look_set) {  // test helper: look at a spot on the car from the given distance
            cam.target = car_place.point({opt.look[0], opt.look[1], opt.look[2]});
            cam.min_distance = std::min(cam.min_distance, opt.look[3]);
            cam.distance = opt.look[3];
        }
    }

    SDL_HideCursor();
    SDL_FPoint mouse{320, 240};
    bool fixed_pointer = opt.pointer_x >= 0;
    if (fixed_pointer) mouse = SDL_FPoint{opt.pointer_x, opt.pointer_y};
    SDL_FPoint mouse_c{320, 240};  // the pointer in canvas units (wide screens), for drawing it
    bool mouse_c_set = false;
    std::vector<ScriptedClick> clicks = parse_clicks(opt.clicks);
    if (const char* sd = getenv("GH_SEED")) SDL_srand(Uint64(std::strtoull(sd, nullptr, 10)));  // tests and screenshots: the same random rolls each run
    // Loading screens (0x4696a1): Splash\Loading1 while the game starts, with gamego.wav and music loop2 (a
    // click or key moves on; not in scripted runs); Splash\Loading2 while a mechanic's workshop loads.
    // Before it, the Mekada logo centered on black as the display starts (0x46b10c "MVM Logo").
    const bool startup = opt.screen.empty() && opt.clicks.empty();
    bool ask_game = !settings.game_chosen && ((startup && opt.frames == 0) || opt.screen == "setup");
    Uint64 logo_until = startup ? SDL_GetTicks() + 1200 : 0;
    Uint64 splash_until = startup ? SDL_GetTicks() + 1200 + 2500 : 0;
    bool splash_sounds = false;
    int pending_signin = -1;
    bool loading_shown = false;
    size_t next_click = 0;
    Uint64 click_hold_until = 0;  // a scripted wait:ms

    bool running = true;
    bool show_photo_model = false;  // "Model in Photo" in the workshop
    bool camera_mode = false;       // Camera tool: a click in the 3D view takes a photo (0x40d172)
    bool photo_pending = false;     // take the photo at this frame's 3D draw
    std::string owners_pic_pending;  // Car Editor (G3): save the 3D view here at this frame's 3D draw
    constexpr int kTurntableFrames = 48;  // Car Editor (G1): a full turn
    int turntable_left = 0;
    float turntable_yaw0 = 0;
    std::string turntable_name;
    std::vector<std::vector<uint8_t>> turntable_frames;
    bool modeler_photo_pending = false;  // the Model Creator's Photo tool: a clean picture of the model
    Uint64 flash_until = 0;         // white flash after a photo
    bool window_away = false;       // the window lost focus (Pause When Away)
    bool auto_yes = false;          // a confirm box the player ticked "Don't ask again" for: answer it at once
    bool photo_mode = false;        // P in the workshop: the car over the whole screen, no buttons; Space takes a photo
    Uint64 photo_mode_since = 0;
    auto photo_room = [&] {  // photo mode: the workshop, and the Updated car lot (L10)
        return ui.current_name() == "workshop" || (ui.current_name() == "carlot" && settings.lot_updated());
    };
    SDL_Texture* photo_view = nullptr;  // that full-screen view, drawn last
    int photo_view_w = 0, photo_view_h = 0;
    bool paint_picker = false;      // Body Paint: the color chart is open over the 3D view
    int brush = 1;                  // 0 small, 1 medium, 2 large, 3 a whole part, 4 the whole car
    // Enhanced finish for the Car brush: 0 Gloss (the original's), 1 Worn, 2 Weathered, 3 Rusty (painted into the
    // texture), 4 Metallic, 5 Pearl, 6 Matte (lighting, OwnedCar.finish 1..3).
    int paint_finish = 0;
    bool finish_menu = false;  // the finish list is open above the finish button
    const float worn_override = [] {  // tester override GH_WORN (0..1) for comparison sheets; -1 = none
        const char* e = SDL_getenv("GH_WORN");
        return e ? std::clamp(float(std::atof(e)), 0.0f, 1.0f) : -1.0f;
    }();
    auto worn_amount = [&](int finish) {
        static const float amounts[4] = {0, 0.35f, 0.6f, 0.9f};  // Fett's sheet: A light, B medium, C heavy
        if (finish == 16) finish = 2;  // Patina: weathered paint kept under clear
        if (finish < 1 || finish > 3) return 0.0f;
        return worn_override >= 0 ? worn_override : amounts[finish];
    };
    bool spraying = false;          // left button held on the car with Body Paint open
    bool turning = false;  // right mouse button held down in a 3D view
    // Mouse turning and zooming: an Enhanced change in the game; always in the editors.
    auto mouse_camera = [&] {
        return settings.updated() || ui.current_name() == "editor" || ui.current_name() == "modeler";
    };
    bool size_changed = false;
    bool cursor_shown = false;
    int rc = 0;
    // The 3D view's shape on screen (wide screens stretch it): what picking and projecting must use.
    auto view_aspect = [&](const SDL_Rect& v) {
        const SDL_FRect r = draw.place(SDL_FRect{float(v.x), float(v.y), float(v.w), float(v.h)});
        return r.h > 0 ? r.w / r.h : 1.0f;
    };
    // Enhanced hall people: where the two auctioneers stand (world; 0 behind the podium, 1 the ring worker on the
    // stage front) and which way a spot is from them (radians, + to their left; they face the crowd, +z)
    // The auctioneer stands right behind the podium as the stage view sees it (the podium between them and the
    // view), the ring worker on the carpet stage right, behind the LOT board; both face the view's home position.
    auto staff_spot = [&](int who) -> gh::Vec3 {
        const gh::Vec3 eye = auction_home_cam.eye();
        if (who == 0) {
            const gh::Vec3 pod{stage_centre.x - stage_radius - 80, stage_centre.y, stage_centre.z - stage_radius * 0.15f};
            gh::Vec3 away{pod.x - eye.x, 0, pod.z - eye.z};
            away = gh::normalize(away);
            return pod + away * 34.0f;
        }
        return {stage_centre.x + stage_radius + 30, stage_centre.y, stage_centre.z - stage_radius * 0.4f};
    };
    auto staff_facing = [&](int who) {  // the way they face, as a turn for gh::person_place
        const gh::Vec3 p = staff_spot(who), eye = auction_home_cam.eye();
        return std::atan2(-(eye.x - p.x), -(eye.z - p.z));
    };
    auto staff_dir = [&](int who, gh::Vec3 at) {  // + to their left
        const gh::Vec3 p = staff_spot(who);
        const float yaw = staff_facing(who);
        const float fx = -std::sin(yaw), fz = -std::cos(yaw);  // facing
        const float vx = at.x - p.x, vz = at.z - p.z;
        return std::atan2(vx * fz - vz * fx, vx * fx + vz * fz);
    };
    // A seat in the rows below the stage view (gh::kHallChairs), as a spot in the hall the staff can point at
    auto chair_world = [&](int chair) {
        const gh::Camera& c = auction_home_cam;
        const gh::Vec3 e = c.eye(), f = gh::normalize(c.target - e);
        const gh::Vec3 r = gh::normalize(gh::cross(f, {0, 1, 0}));
        const SDL_Rect& v = ui.current().view3d;
        const gh::CrowdChair& ch = gh::kHallChairs[size_t(std::clamp(chair, 0, int(gh::kHallChairs.size()) - 1))];
        const float nx = (ch.x + ch.width * 0.5f - (float(v.x) + float(v.w) * 0.5f)) / std::max(1.0f, float(v.w) * 0.5f);
        // taken at the stage's depth so the arm reads on screen as pointing that side (nearer, it foreshortens)
        const float d = gh::length(stage_centre - e) * 0.8f;
        const float half = d * std::tan(c.fov_y * 0.5f) * view_aspect(v);
        gh::Vec3 p = e + f * d + r * (nx * half);
        p.y = stage_centre.y;
        return p;
    };
    // On a wide screen, how far a hall chair (and the person in it) moves over: the chairs keep their size and go
    // where the stretched hall floor and 3D view put that spot (the classic painted chairs follow the art's seam)
    auto chair_dx = [&](const gh::CrowdChair& c) {
        const float cx = c.x + c.width * 0.5f;
        if (!draw.layout.wide()) return 0.0f;
        if (std::getenv("GH_STAGE_STYLE")) return draw.layout.map_x(cx, 400) - cx;
        const SDL_FRect fl = draw.layout.map_rect({gh::kHallFloorX0, gh::kHallFloorTop, gh::kHallFloorX1 - gh::kHallFloorX0, 470 - gh::kHallFloorTop});
        return fl.x + (cx - gh::kHallFloorX0) * fl.w / (gh::kHallFloorX1 - gh::kHallFloorX0) - cx;
    };
    // Enhanced StoreRoom walk-in (storescene.h): while it is on, the Workshop's 3D view shows the room, not the car.
    bool store_walk = false;
    auto in_view3d = [&](SDL_FPoint p) {
        const SDL_Rect& v = ui.current().view3d;
        return car_gpu && !store_walk && v.w > 0 && p.x >= v.x && p.y >= v.y && p.x < v.x + v.w && p.y < v.y + v.h;
    };
    gh::Fonts fonts;
    if (!fonts.load(pack)) SDL_Log("some fonts are missing");
    std::vector<gh::BitmapFont::Drawn> text_seen;  // --text-audit
    // The Shop Manual (Enhanced): pages from manual/manual.json in the pack.
    gh::Manual manual;
    if (auto mj = pack.load_json("manual/manual.json")) {
        std::string why;
        if (!manual.load(*mj, &why)) SDL_Log("manual: %s", why.c_str());
    }
    manual.set_fonts(&fonts);
    manual.set_pack_root(pack.root());
    manual.set_marks(settings.manual_marks);
    gh::Tooltips tooltips;  // Settings > Tooltips (Enhanced)
    if (auto tj = pack.load_json("manual/tooltips.json")) {
        std::string why;
        if (!tooltips.load(*tj, &why)) SDL_Log("tooltips: %s", why.c_str());
    }

    // Car editor (phase 7): its own screen, opened from the sign-in screen. The player's own cars live in
    // <userdata>/custom/, laid out like the asset pack.
    ui.set_text_font(&fonts.signin);
    {
        gh::Screen es;
        es.name = "editor";
        es.view3d = gh::CarEditor::kView;
        auto text_button = [](const char* id, const char* label, const char* action, SDL_Rect r) {
            gh::Button b;
            b.id = id; b.label = label; b.action = action; b.rect = r;
            b.hotspot = false; b.text = true;
            return b;
        };
        es.buttons.push_back(text_button("editor_tools", "TOOLS", "editor_tools", {100, 446, 84, 24}));
        es.buttons.push_back(text_button("editor_import", "IMPORT", "editor_import", {188, 446, 80, 24}));
        es.buttons.push_back(text_button("editor_open", "OPEN CAR", "editor_open", {272, 446, 104, 24}));
        es.buttons.push_back(text_button("editor_save_own", "SAVE", "editor_save_own", {380, 446, 64, 24}));
        es.buttons.push_back(text_button("editor_save", "SAVE COPY", "editor_save", {448, 446, 104, 24}));
        es.buttons.push_back(text_button("editor_back", "BACK", "goto:signin", {588, 446, 46, 24}));
        // G7: one Editors shell, a mode tab for each editor along the top (the current vehicle carries across)
        auto mode_tabs = [&](gh::Screen& sc) {
            gh::Button a = text_button("mode_editor", "CAR EDITOR", "mode:editor", {8, 10, 116, 26});
            gh::Button b = text_button("mode_modeler", "MODEL CREATOR", "mode:modeler", {128, 10, 140, 26});
            gh::Button c = text_button("mode_part", "MAKE A PART", "mode:part", {272, 10, 124, 26});
            for (gh::Button* t : {&a, &b, &c}) sc.buttons.push_back(*t);  // no group: the game sets which is down
        };
        mode_tabs(es);
        ui.add_screen(es);
        {  // Enhanced: campers and RVs. INTERIOR tab, made from the game's own tab art (tools/make_interior_tab.py)
            gh::Button it;
            it.id = "view_interior"; it.label = "Interior"; it.action = "view_interior"; it.group = "view";
            it.hotspot = false; it.rect = {515, 45, 120, 33}; it.hidden = true;
            it.images = {"gfx/Gfx24/interior_up.png", "gfx/Gfx24/interior_dn.png", "gfx/Gfx24/interior_bg.png"};
            it.sound = "sound/Sound16/button/button3.wav";
            if (pack.exists(it.images[0])) ui.add_button("workshop", it);
            // No engine (campers): Start Engine's place tests the lights; the key art stays, the label is redrawn
            gh::Button tl;
            tl.id = "test_lights"; tl.label = "Test Lights"; tl.action = "test_lights";
            tl.rect = {401, 290, 89, 64}; tl.hidden = true;
            ui.add_button("workshop", tl);
        }
        gh::Screen ms;  // the model creator, opened from the editor
        ms.name = "modeler";
        ms.view3d = gh::ModelCreator::kView;
        ms.buttons.push_back(text_button("model_new", "NEW", "model_new", {188, 446, 60, 24}));
        ms.buttons.push_back(text_button("model_open", "OPEN", "model_open", {252, 446, 64, 24}));
        ms.buttons.push_back(text_button("model_save", "SAVE", "model_save", {320, 446, 64, 24}));
        ms.buttons.push_back(text_button("model_car", "MAKE CAR", "model_car", {388, 446, 100, 24}));
        ms.buttons.push_back(text_button("model_blueprint", "BLUEPRINT", "model_blueprint", {492, 446, 92, 24}));
        ms.buttons.push_back(text_button("model_back", "BACK", "goto:editor", {588, 446, 46, 24}));
        // Part mode (Enhanced parts library): make a part, save it to your library, fit it to many vehicles (MAKE A PART tab).
        mode_tabs(ms);
        ui.add_screen(ms);
        if (ui.screen_names().size() > 1 && std::find(ui.screen_names().begin(), ui.screen_names().end(), "signin") != ui.screen_names().end())
            ui.add_button("signin", text_button("car_editor", "EDITORS", "goto:editor", {296, 428, 140, 26}));
        if (std::find(ui.screen_names().begin(), ui.screen_names().end(), "signin") != ui.screen_names().end())
            ui.add_button("signin", text_button("manual", "MANUAL", "manual", {176, 428, 110, 26}));  // the Shop Manual (Enhanced)
        if (std::find(ui.screen_names().begin(), ui.screen_names().end(), "signin") != ui.screen_names().end()) {
            gh::Button cb = text_button("continue", "CONTINUE", "continue", {18, 428, 140, 26});  // the last mechanic (Enhanced)
            cb.hidden = true;
            ui.add_button("signin", cb);
        }
        for (int r = 0; r < gh::Mechanic::kMaxSlots; ++r) {  // Sandbox, on the rows of mechanics with the Legend badge
            const std::string id = "sandbox_" + std::to_string(r), action = "sandbox:" + std::to_string(r);
            gh::Button b = text_button("", "SANDBOX", "", {226, int(gh::SignIn::kRowY0) + 24 * r, 74, 19});
            b.id = id;
            b.action = action;
            b.hidden = true;
            ui.add_button("signin", b);
        }
        // Enhanced Truck Yard (truckyard.h): the car lot's frame around its own 3D yard; the arrows walk your bays
        if (std::find(ui.screen_names().begin(), ui.screen_names().end(), "carlot") != ui.screen_names().end()) {
            gh::Screen ts;
            ts.name = "truckyard";
            ts.background = ts.up = "gfx/Gfx24/carlot.png";
            ts.dn = "gfx/Gfx24/carlotdn.png";
            ts.view3d = {83, 97, 465, 288};
            ts.sky = "scenes/clouds.jpg";
            for (const char* id : {"back", "next_car", "prev_car"})
                if (const gh::Button* lb = ui.find_in("carlot", id)) ts.buttons.push_back(*lb);
            ui.add_screen(ts);
        }
    }
    // Settings (not in the original): the game's unused SETTINGS button art goes in the sign-in OPTIONS box,
    // between Credits and Exit, which move up and down a little to make room.
    if (gh::Button* c = ui.find_in("signin", "credits")) {
        c->rect.y = 41;
        if (gh::Button* e = ui.find_in("signin", "exit")) e->rect.y = 93;
        gh::Button sb;
        sb.id = "settings"; sb.label = "Settings"; sb.action = "settings"; sb.hotspot = false;
        sb.images = {"gfx/Gfx24/overlays/signin/setup.png", "gfx/Gfx24/overlays/signin/setdn.png", "gfx/Gfx24/overlays/signin/setup.png"};
        sb.rect = {445, 67, 94, 20};
        ui.add_button("signin", sb);
    }
    gh::CarEditor editor;
    gh::ModelCreator modeler;
    modeler.reset(gh::starter_model());
    const std::string models_dir = gh::u8str(gh::u8path(userdir.empty() ? "." : userdir) / "models");
    std::map<std::string, std::array<float, 4>> modeler_tints;
    // Model Creator tools: flat view, only-this-part, and the size ghost (an official vehicle drawn beside the model).
    bool modeler_flat = false, modeler_solo = false;
    std::vector<std::string> modeler_solo_hidden;
    std::shared_ptr<gh::GpuModel> ghost_gpu;
    gh::Model ghost_model;
    std::string ghost_name;
    bool ghost_in_editor = false;  // C10: the ghost was picked in the Car Editor (side by side), not the Model Creator
    std::vector<std::string> ghost_folders;
    std::vector<std::string> backup_files;  // the Model Creator's earlier saves, newest first
    std::map<std::string, std::array<float, 4>> ghost_tints;
    unsigned modeler_built = ~0u;
    const std::string blueprints_dir = gh::u8str(gh::u8path(userdir.empty() ? "." : userdir) / "blueprints");
    const std::string parts_dir = gh::u8str(gh::u8path(userdir.empty() ? "." : userdir) / "parts");
    modeler.parts_dir = parts_dir;
    modeler.pictures_dir = gh::u8str(gh::u8path(models_dir) / "pictures");
    const std::string model_thumbs_dir = gh::u8str(gh::u8path(models_dir) / "thumbs");
    const std::string props_dir = gh::u8str(gh::u8path(userdir.empty() ? "." : userdir) / "props");  // B17
    const std::string people_dir = gh::u8str(gh::u8path(userdir.empty() ? "." : userdir) / "people");  // G6 person maker
    const std::string prop_thumbs_dir = gh::u8str(gh::u8path(props_dir) / "thumbs");
    unsigned props_version = 1, props_loaded = 0;  // props_version goes up when a prop is saved: reload them
    struct PropOnShow { std::string place; int spot = 0; float turn = 0; float ground = 0; std::shared_ptr<gh::GpuModel> gpu; };
    std::vector<PropOnShow> props_on_show;
    auto props_refresh = [&] {  // the player's props (Model Creator, B17) that stand somewhere, built for drawing
        static int props_slot = -2;  // D1: another mechanic may have other props open
        if ((props_loaded == props_version && props_slot == mech_slot) || !r3d.ok()) return;
        props_loaded = props_version;
        props_slot = mech_slot;
        props_on_show.clear();
        for (const auto& stem : gh::saved_models(props_dir)) {
            std::ifstream in(gh::u8path(props_dir) / gh::u8path(stem + ".json"));
            nlohmann::json j = nlohmann::json::parse(in, nullptr, false);
            gh::ModelDoc d;
            std::string err;
            if (j.is_discarded() || !gh::model_from_json(j, d, err) || !d.prop || d.place.empty() || d.pieces.empty()) continue;
            if (!gh::part_unlock_open(d.prop_unlock, "prop", stem)) continue;  // D1: a reward or secret prop not open yet
            PropOnShow ps{d.place, d.spot, d.turn, gh::kGroundY, r3d.upload(gh::build_model(d, false))};
            if (ps.gpu) props_on_show.push_back(std::move(ps));
        }
    };
    auto props_items = [&](std::vector<gh::Renderer3D::Item>& items, const std::string& place, gh::Vec3 center, float radius) {
        props_refresh();
        const bool hall = std::getenv("GH_STAGE_STYLE") == nullptr;  // the hall (not the old wood / tent stages)
        for (const auto& ps : props_on_show) {
            const bool here = ps.place == place || (place == "lot" && ps.place == "lot2" && lot_row2_shown > 0) ||
                              (place == "stage" && ps.place == "hall" && hall);
            if (!here) continue;
            float face = 0;
            gh::Vec3 at;
            if (ps.place == "lot") at = gh::lot_prop_spot(ps.spot, face, lot_row2_shown > 0);
            else if (ps.place == "lot2") { at = gh::lot_prop_spot(ps.spot, face, true); at.z += 500; }  // C2: the other side of the space
            else if (ps.place == "hall") at = gh::hall_prop_spot(ps.spot, center, radius, face);
            else at = gh::stage_prop_spot(ps.spot, center, radius, face);
            items.emplace_back();
            items.back().model = ps.gpu;
            items.back().transform = gh::translate(at) * gh::rotate({0, 1, 0}, face + ps.turn * 3.14159265f / 180) *
                                     gh::translate({0, -ps.ground, 0});
        }
    };
    std::string modeler_thumb_pending;  // a model just saved: its Open list picture is taken next frame (B15)
    std::string bp_side_name, bp_top_name;  // the blueprint pictures loaded now
    gh::Image bp_side, bp_top;
    std::map<std::string, std::array<float, 4>> editor_tints;
    std::vector<std::string> editor_hidden_stock, editor_hidden;  // the stock car's unfitted parts; minus the chosen one
    auto editor_refresh_hidden = [&]() {
        editor_hidden = editor_hidden_stock;
        if (editor.selected < 0) return;
        // Like the workshop's tabs: only the chosen part's region shows, so an engine part isn't under the hood.
        const gh::PartDef& sel = editor.def().parts[size_t(editor.selected)];
        for (const auto& d : editor.def().parts)
            if (d.region != sel.region && !d.mesh.empty()) editor_hidden.push_back(d.mesh);
        static const char prefix[4] = {0, '#', '$', '^'};
        for (const auto& dp : car.parts)
            if (dp.node.size() >= 2 && dp.node[1] == '0' && (dp.node[0] == '#' || dp.node[0] == '$' || dp.node[0] == '^') &&
                dp.node[0] != prefix[std::clamp(int(sel.region), 1, 3)])
                editor_hidden.push_back(dp.node);
        std::erase(editor_hidden, sel.mesh);
    };
    // The chosen part's bolts as points in the 3D view (like the Air Ratchet's), and the one under a point.
    auto editor_bolts = [&]() {
        std::vector<SDL_FPoint> out;
        const SDL_Rect v = gh::CarEditor::kView;
        if (editor.selected < 0 || !car_gpu) return out;
        for (const auto& b : editor.def().parts[size_t(editor.selected)].bolts) {
            float nx = 0, ny = 0;
            if (!gh::project_point(car_place, cam, view_aspect(v), {b[0], b[1], b[2]}, nx, ny)) {
                out.push_back({-100, -100});
                continue;
            }
            out.push_back({float(v.x) + (nx + 1) * 0.5f * float(v.w), float(v.y) + (1 - ny) * 0.5f * float(v.h)});
        }
        return out;
    };
    auto editor_bolt_at = [&](SDL_FPoint p) {
        int best = -1;
        float bd = 9 * 9;
        auto spots = editor_bolts();
        for (size_t i = 0; i < spots.size(); ++i) {
            float dx = spots[i].x - p.x, dy = spots[i].y - p.y;
            if (dx * dx + dy * dy <= bd) { bd = dx * dx + dy * dy; best = int(i); }
        }
        return best;
    };
    // Model creator point handles: where they show in the 3D view, and the one under a point.
    auto modeler_spot = [&](gh::Vec3 w, SDL_FPoint& out) {
        const SDL_Rect v = gh::ModelCreator::kView;
        float nx = 0, ny = 0;
        if (!gh::project_point(car_place, cam, view_aspect(v), w, nx, ny)) return false;
        out = {float(v.x) + (nx + 1) * 0.5f * float(v.w), float(v.y) + (1 - ny) * 0.5f * float(v.h)};
        return true;
    };
    auto modeler_handle_at = [&](SDL_FPoint p) {
        int best = -1;
        float bd = 7 * 7;
        const auto hs = modeler.handles();
        for (size_t i = 0; i < hs.size(); ++i) {
            SDL_FPoint s;
            if (!modeler_spot(hs[i].at, s)) continue;
            const float dx = s.x - p.x, dy = s.y - p.y;
            if (dx * dx + dy * dy <= bd) { bd = dx * dx + dy * dy; best = int(i); }
        }
        return best;
    };
    int modeler_drag = -1;          // the handle being dragged
    SDL_FPoint modeler_drag_last{};
    auto modeler_drag_step = [&](SDL_FPoint p) {  // a small mouse move: turned into a move in the handle's plane
        const auto hs = modeler.handles();
        if (modeler_drag < 0 || modeler_drag >= int(hs.size())) return;
        const auto& h = hs[size_t(modeler_drag)];
        SDL_FPoint o, a, b;
        if (!modeler_spot(h.at, o) || !modeler_spot(h.at + h.u * 10.0f, a) || !modeler_spot(h.at + h.v * 10.0f, b)) return;
        const float ux = (a.x - o.x) / 10, uy = (a.y - o.y) / 10, vx = (b.x - o.x) / 10, vy = (b.y - o.y) / 10;
        const float det = ux * vy - vx * uy;
        if (std::abs(det) < 1e-4f) return;  // the plane is edge-on to the camera
        const float dx = p.x - modeler_drag_last.x, dy = p.y - modeler_drag_last.y;
        const float du = (dx * vy - vx * dy) / det, dv = (ux * dy - dx * uy) / det;
        modeler_drag_last = p;
        modeler.drag_handle(modeler_drag, du, dv);
    };
    auto modeler_drag_to = [&](SDL_FPoint p) {  // big jumps in small steps, so the handle stays under the pointer
        const SDL_FPoint from = modeler_drag_last;
        const int steps = std::clamp(int(std::max(std::abs(p.x - from.x), std::abs(p.y - from.y)) / 3) + 1, 1, 200);
        for (int k = 1; k <= steps; ++k)
            modeler_drag_step({from.x + (p.x - from.x) * float(k) / float(steps), from.y + (p.y - from.y) * float(k) / float(steps)});
    };
    std::string editor_geo_key;  // add-on parts moved / copied: the shown model is rebuilt when this changes
    int editor_seen_selected = -2;  // the part the camera last turned to (-2: turn again)
    auto editor_stock_hidden = [&]() {  // the stock car as the game will have it; add-ons taken out stay hidden
        const gh::CarDef live = editor.live_def();
        gh::Auto stock(live);
        stock.fill_stock();
        editor_hidden_stock = stock.hidden_nodes();
        for (int i = 0; i < int(editor.def().parts.size()); ++i)
            if (editor.is_removed(i)) editor_hidden_stock.push_back(editor.def().parts[size_t(i)].mesh);
    };
    auto editor_load = [&](const gh::EditorCar& ec) {
        const gh::AssetPack& from = ec.custom ? custom_pack : pack;
        const std::string rel = "cars/" + ec.folder + "/" + ec.folder + ".gltf";
        std::string err;
        gh::Model m;
        bool ok = editor.open(from, ec, err);
        if (ok && editor.addons()) {  // the overlay with its taken-out parts' meshes kept, to show and restore
            const gh::AssetPack* ov = gh::overlay_pack();  // set: addons() needs the kit switch, so Enhanced
            gh::set_overlay_pack(nullptr);
            ok = gh::load_model(from, rel, m, err, draw.upscaled());
            gh::set_overlay_pack(ov);
            if (ok && ov) gh::add_overlay_meshes(from, *ov, rel, m, draw.upscaled(), true);
        } else if (ok) {
            ok = gh::load_model(from, rel, m, err, draw.upscaled());
        }
        if (!ok) {
            editor.status = "Can't open " + ec.name + ": " + err;
            SDL_Log("editor: %s", editor.status.c_str());
            return false;
        }
        editor.set_base_model(m);
        editor.build_model(car);
        editor_geo_key = editor.geometry_key();
        editor_seen_selected = -2;
        car_gpu = r3d.ok() ? r3d.upload(car) : nullptr;
        car_state.reset();
        car_hidden.clear();
        editor_stock_hidden();
        editor_refresh_hidden();
        place_car();
        if (preview_style >= 0 || preview_finish > 0) { preview_style = -1; preview_finish = 0; car_finish = 0; paint_reset(); }
        SDL_Log("editor: opened %s (%s, %zu parts)", ec.name.c_str(), ec.folder.c_str(), editor.def().parts.size());
        return true;
    };
    auto editor_import = [&](const std::string& file) {
        editor.commit_typing();
        std::string folder, err;
        editor.refresh(pack, custom_pack);
        if (editor.import_car(file, custom_root, folder, err)) {
            custom_pack.open(custom_root);
            editor.refresh(pack, custom_pack);
            for (const auto& c : editor.cars())
                if (c.custom && c.folder == folder) { gh::EditorCar pick = c; editor_load(pick); break; }
            editor.status = "Imported " + editor.def().name + " (car id " + std::to_string(editor.def().id) + ").";
            sounds.play("sound/Sound16/klunk/klunk13.wav");
        } else {
            editor.status = "Couldn't import: " + err;
        }
        SDL_Log("editor: %s", editor.status.c_str());
    };
    // Model creator: the pieces are rebuilt into the 3D model after every change.
    auto modeler_build = [&](bool frame) {
        modeler_built = modeler.version();
        auto load_bp = [&](const std::string& name, std::string& loaded, gh::Image& img) {
            if (name == loaded) return;
            loaded = name;
            img = name.empty() ? gh::Image{} : gh::read_image_file(gh::u8str(gh::u8path(blueprints_dir) / gh::u8path(name)));
        };
        load_bp(modeler.doc.blueprint_side, bp_side_name, bp_side);
        load_bp(modeler.doc.blueprint_top, bp_top_name, bp_top);
        car = modeler.person_mode ? gh::person_display_model(modeler.person)
                                  : gh::build_model(modeler.doc, !modeler.part_mode, &bp_side, &bp_top, modeler.selected);
        if (modeler.part_mode) {  // the spot's size box around the origin (its middle): build the part to fill it
            const gh::Vec3 h = modeler.spot_size() * 0.5f;
            const float w = std::max(0.15f, std::max({h.x, h.y, h.z}) * 0.012f);
            std::vector<gh::Vertex> lines;
            auto edge = [&](gh::Vec3 a, gh::Vec3 b) {  // a thin square rod from a to b
                const gh::Vec3 d = gh::normalize(b - a);
                const gh::Vec3 u = std::fabs(d.y) < 0.9f ? gh::normalize(gh::cross(d, {0, 1, 0})) : gh::Vec3{1, 0, 0};
                const gh::Vec3 v = gh::cross(d, u);
                const gh::Vec3 c[4] = {u * w + v * w, u * -w + v * w, u * -w + v * -w, u * w + v * -w};
                for (int k = 0; k < 4; ++k) {
                    const gh::Vec3 q[4] = {a + c[k], b + c[k], b + c[(k + 1) % 4], a + c[(k + 1) % 4]};
                    for (int t : {0, 1, 2, 0, 2, 3}) {
                        gh::Vertex vx{};
                        vx.pos[0] = q[t].x; vx.pos[1] = q[t].y; vx.pos[2] = q[t].z;
                        vx.normal[1] = 1;
                        lines.push_back(vx);
                    }
                }
            };
            for (int a = 0; a < 3; ++a)
                for (int i = 0; i < 4; ++i) {
                    gh::Vec3 p0 = {(i & 1) ? h.x : -h.x, (i & 2) ? h.y : -h.y, h.z};
                    gh::Vec3 p1 = p0;
                    if (a == 0) { p0 = {-h.x, p0.y, (i & 1) ? h.z : -h.z}; p1 = {h.x, p0.y, p0.z}; }
                    else if (a == 1) { p0 = {(i & 1) ? h.x : -h.x, -h.y, (i & 2) ? h.z : -h.z}; p1 = {p0.x, h.y, p0.z}; }
                    else { p0 = {(i & 1) ? h.x : -h.x, (i & 2) ? h.y : -h.y, -h.z}; p1 = {p0.x, p0.y, h.z}; }
                    edge(p0, p1);
                }
            gh::DrawPart dp;
            dp.node = "~spotbox";
            dp.first = uint32_t(car.vertices.size());
            dp.count = uint32_t(lines.size());
            dp.color[0] = 0.95f; dp.color[1] = 0.7f; dp.color[2] = 0.15f;
            car.vertices.insert(car.vertices.end(), lines.begin(), lines.end());
            car.parts.push_back(dp);
        }
        car_gpu = r3d.ok() ? r3d.upload(car) : nullptr;
        car_state.reset();
        car_hidden.clear();
        if (frame) {
            car_place = gh::Mat4{};
            if (modeler.person_mode) {  // G6: a person stands about 130 units tall: framed head to toe, a little from the side
                cam.frame({0, gh::kGroundY + 62, 0}, 85.0f);
                cam.yaw = 0.35f; cam.pitch = 0.1f;
            } else if (modeler.part_mode) {
                const gh::Vec3 sz = modeler.spot_size();
                cam.frame({0, 0, 0}, std::clamp(std::max({sz.x, sz.y, sz.z}) * 1.6f, 25.0f, 400.0f));
            } else {
                // framed by the type's typical length (a car 315 units: 190 away; bikes are about half a car: closer,
                // from the side; big rigs further)
                const gh::KindProfile& kp = gh::kind_profile(modeler.doc.kind);
                const bool bike = kp.base == gh::VehicleKind::bike;
                gh::Vec3 c{0, gh::kGroundY + (bike ? 36.0f : 40.0f) * std::max(1.0f, gh::size_class_scale(kp.size)), 0};
                cam.frame(c, kp.id == "car" ? 190.0f : bike && kp.length <= 160 ? 100.0f : 40.0f + kp.length * 0.476f);
                if (bike) { cam.yaw = 1.5708f - 0.5f; cam.pitch = 0.2f; }
            }
        }
    };
    // G7 mode tabs: what carries across when the Editors switch mode
    bool carry_from_editor = false, carry_to_editor = false, carry_part_mode = false;
    std::string carry_car;  // the vehicle on show when the mode changed (FIT CARS ticks it)
    // Part mode: the library picker's parts, the Fit picker's vehicles, and the buttons' labels.
    std::vector<gh::LibPart> lib_list;
    std::vector<std::string> fit_cars;
    auto modeler_part_labels = [&]() {
        if (gh::Button* b = ui.find_in("modeler", "mode_modeler")) b->selected = !modeler.part_mode;
        if (gh::Button* b = ui.find_in("modeler", "mode_part")) b->selected = modeler.part_mode;
        if (gh::Button* b = ui.find_in("editor", "mode_editor")) b->selected = true;
        if (gh::Button* b = ui.find_in("modeler", "model_car")) {
            b->label = modeler.part_mode ? "FIT CARS" : modeler.doc.prop ? "PLACE IT" : "MAKE CAR";
            b->hidden = modeler.person_mode;  // G6: a person is saved, not made into a car
        }
        if (gh::Button* b = ui.find_in("modeler", "model_blueprint")) b->hidden = modeler.person_mode;
    };
    auto fill_spot_sizes = [&]() {  // a size reference per spot: the Mustang's first, then the other cars'
        if (modeler.tire_templates.empty())  // the tire maker sets its tires up like the official whitewalls
            for (const auto& lp : gh::list_library(pack, nullptr))
                if (lp.official && lp.id.size() > 15 && lp.id.ends_with("_tyre_whitewall")) modeler.tire_templates.push_back(lp);
        if (modeler.class_names.empty())
            if (auto t = pack.load_json("parts/library/classes.json"); t && t->is_object()) {
                std::set<std::string> all;
                for (const char* sect : {"vehicles", "kinds"})
                    if (t->contains(sect) && (*t)[sect].is_object())
                        for (const auto& [k, v] : (*t)[sect].items()) {
                            const auto& list = v.is_object() ? v.value("classes", nlohmann::json::array()) : v;
                            if (list.is_array()) for (const auto& c : list) if (c.is_string()) all.insert(c.get<std::string>());
                        }
                modeler.class_names.assign(all.begin(), all.end());
            }
        if (!modeler.spot_sizes.empty()) return;
        std::vector<std::string> order{"Mustang"};
        for (const auto& c : car_list) if (c != "Mustang" && pack.exists("cars/" + c + "/car.json")) order.push_back(c);
        for (const auto& c : order) {
            gh::VehicleMounts m;
            if (!gh::load_mounts(pack, nullptr, c, m)) continue;
            for (const auto& sp : m.spots) modeler.spot_sizes.emplace(sp.name, sp.size);
        }
    };
    auto modeler_bolt_at = [&](SDL_FPoint p) {  // the part's bolt under the pointer (part mode)
        int best = -1;
        float bd = 6 * 6;
        for (size_t i = 0; i < modeler.part.bolts.size(); ++i) {
            SDL_FPoint s;
            const auto& b = modeler.part.bolts[i];
            if (!modeler_spot({b[0], b[1], b[2]}, s)) continue;
            const float dx = s.x - p.x, dy = s.y - p.y;
            if (dx * dx + dy * dy <= bd) { bd = dx * dx + dy * dy; best = int(i); }
        }
        return best;
    };
    auto modeler_fit_open = [&]() {  // the Fit picker: every vehicle, ticked ones get the part
        modeler.commit_typing();
        if (modeler.dirty() || modeler.part.folder.empty()) {  // the library part as saved is what gets fitted
            std::string err;
            if (!modeler.save_to_library(custom_root, err)) { modeler.status = "Couldn't save the part: " + err; return; }
            custom_pack.open(custom_root);
        }
        std::map<std::string, std::string> names;
        for (const auto& c : gh::list_cars(pack)) names[c.folder] = c.name;
        for (const auto& c : gh::list_cars(custom_pack)) names.emplace(c.folder, c.name);
        fit_cars.clear();
        modeler.picker_files.clear();
        modeler.picker_notes.clear();
        for (const auto& folder : car_list) {
            gh::VehicleMounts m;
            const bool spots = gh::load_mounts(pack_for(folder), &custom_pack, folder, m);
            std::string note;
            if (!spots) note = "no mount spots";
            else if (!gh::fits_kind(modeler.part.fits, m.kind)) note = m.kind == "bike" ? "a bike" : "not a bike";
            else if (!m.spot(modeler.part.spot)) note = "no " + modeler.part.spot + " spot";
            fit_cars.push_back(folder);
            modeler.picker_files.push_back(names.count(folder) ? names[folder] : folder);
            modeler.picker_notes.push_back(note);
        }
        modeler.picker_ticked.assign(fit_cars.size(), false);
        for (size_t i = 0; i < fit_cars.size(); ++i)  // G7: the vehicle the Editors had on show is ticked
            if (!carry_car.empty() && fit_cars[i] == carry_car && modeler.picker_notes[i].empty()) modeler.picker_ticked[i] = true;
        modeler.pick = gh::ModelCreator::Pick::vehicles;
        modeler.picker_scroll = 0;
        modeler.picker_open = true;
    };
    auto modeler_fit_go = [&]() {
        std::vector<std::string> cars;
        for (size_t i = 0; i < fit_cars.size() && i < modeler.picker_ticked.size(); ++i)
            if (modeler.picker_ticked[i]) cars.push_back(fit_cars[i]);
        if (cars.empty()) { modeler.status = "Check the vehicles to fit it to."; return; }
        modeler.picker_open = false;
        const gh::AssetPack& from = modeler.part.official ? pack : custom_pack;
        const auto reps = gh::fit_to_vehicles(modeler.part, from, pack, custom_pack, custom_root, cars);
        custom_pack.open(custom_root);
        std::string ok, bad;
        int fitted = 0;
        for (const auto& r : reps) {
            const auto it = std::find(fit_cars.begin(), fit_cars.end(), r.car);
            const std::string name = it == fit_cars.end() ? r.car : modeler.picker_files[size_t(it - fit_cars.begin())];
            if (r.ok) { ok += (ok.empty() ? "" : ", ") + name; ++fitted; }
            else bad += (bad.empty() ? "" : ", ") + name + " (" + r.why + ")";
            SDL_Log("modeler: fit %s to %s: %s", modeler.part.id.c_str(), r.car.c_str(), r.ok ? ("id " + std::to_string(r.id)).c_str() : r.why.c_str());
        }
        std::string text = fitted ? modeler.part.name + " now fits " + ok + "." : modeler.part.name + " wasn't fitted.";
        if (!bad.empty()) text += " Not fitted: " + bad + ".";
        modeler.status = fitted ? "Fitted to " + std::to_string(fitted) + " vehicles." : "Not fitted.";
        dlg = gh::Dialog::message(gh::Dialog::Style::game, "Part Fitted", text);
        sounds.play("sound/Sound16/ratchet/ratchet23.wav");
    };
    auto modeler_save = [&]() -> bool {
        modeler.commit_typing();
        std::error_code ec;
        const std::string& dir = modeler.doc.prop ? props_dir : models_dir;  // props are kept apart (B17)
        std::filesystem::create_directories(gh::u8path(dir), ec);
        if (modeler.file.empty()) {
            std::vector<std::string> taken = gh::saved_models(dir);
            modeler.file = gh::custom_folder_name(modeler.doc.name, taken);
        }
        const auto path = gh::u8path(dir) / gh::u8path(modeler.file + ".json");
        if (settings.updated()) gh::backup_model_file(dir, modeler.file);  // the last 5 saves stay (Tools)
        auto tmp = path;
        tmp += ".tmp";
        {
            std::ofstream o(tmp, std::ios::trunc);
            o << gh::model_to_json(modeler.doc).dump(1);
            if (!o) { modeler.status = "Couldn't save " + gh::u8str(path) + "."; return false; }
        }
        std::filesystem::rename(tmp, path, ec);
        if (ec) { modeler.status = "Couldn't save: " + ec.message(); return false; }
        modeler.mark_saved();
        modeler.status = "Saved " + modeler.doc.name + ".";
        if (settings.updated()) modeler_thumb_pending = (modeler.doc.prop ? "Prop: " : "") + modeler.file;
        if (modeler.doc.prop) ++props_version;
        return true;
    };
    int new_bike_type = 0;         // which bike starter NEW makes (gh::bike_starter_names)
    std::string new_kind;          // which other vehicle type NEW makes (gh::kind_profiles beyond car and bike)
    std::vector<std::string> new_kind_rows;  // the NEW list's rows after the bikes: those types' ids
    std::string modeler_made_car;  // folder of the car MAKE CAR just wrote, opened when the editor comes back
    std::string modeler_report;    // how the made car compares with the official ones
    std::optional<gh::OfficialStats> official_stats;  // read the first time a car is made
    auto modeler_make_car = [&]() -> bool {
        modeler.commit_typing();
        if (modeler.doc.pieces.empty()) { modeler.status = "Add some shapes first."; return false; }
        if (!modeler_save()) return false;  // the model is kept too, to change it later
        if (!modeler.doc.source_car.empty()) {  // a remodel: the official car's Enhanced model
            std::string err;
            size_t tris = 0;
            if (!gh::write_remodel(modeler.doc, pack, custom_root, err, &tris)) { modeler.status = "Couldn't make the car: " + err; return false; }
            custom_pack.open(custom_root);
            sounds.play("sound/Sound16/klunk/klunk13.wav");
            modeler.status = "Remodeled " + modeler.doc.source_car + " (" + std::to_string(tris) + " triangles).";
            SDL_Log("modeler: remodel %s, %zu triangles", modeler.doc.source_car.c_str(), tris);
            return true;
        }
        editor.refresh(pack, custom_pack);
        std::vector<std::string> taken;
        for (const auto& c : editor.cars()) taken.push_back(c.folder);
        std::error_code ec;
        for (const auto& e : std::filesystem::directory_iterator(gh::u8path(custom_root) / "cars", ec))
            taken.push_back(gh::u8str(e.path().filename()));
        if (!official_stats) official_stats = gh::official_stats(pack);
        // One car, or one per trim (each made again in place when it was made before).
        const int trims = int(modeler.doc.trims.size());
        bool remember = false;
        std::vector<gh::EditorCar> cars = editor.cars();
        std::string made_names;
        for (int t = trims ? 0 : -1; t < trims; ++t) {
            const gh::ModelDoc d = gh::doc_for_trim(modeler.doc, t);
            const int id = gh::free_custom_id(cars);
            // Made before (and still there): made again in place, keeping what the car editor set up.
            const std::string& was = d.car_folder;
            const bool again = !was.empty() && custom_pack.exists("cars/" + was + "/car.json");
            const std::string folder = again ? was : gh::custom_folder_name(d.name, taken);
            std::string err, report;
            if (!gh::write_model_car(d, custom_root, folder, id, err, &*official_stats, &report, &pack, modeler.remake_fresh && again)) {
                modeler.status = "Couldn't make the car: " + err;
                modeler.remake_fresh = false;
                return false;
            }
            SDL_Log("modeler: %s car %s: %s", again ? "remade" : "made", folder.c_str(), report.c_str());
            taken.push_back(folder);
            gh::EditorCar ec;
            ec.id = id;
            ec.folder = folder;
            ec.custom = true;
            cars.push_back(ec);  // its id is taken now
            if (!again) {  // remember the car with the model
                if (t < 0) modeler.doc.car_folder = folder;
                else modeler.doc.trim_cars[size_t(t)] = folder;
                remember = true;
            }
            if (t < 0 || t == std::max(modeler.doc.trim, 0)) { modeler_made_car = folder; modeler_report = report; }
            if (t >= 0) made_names += (made_names.empty() ? "" : ", ") + modeler.doc.trims[size_t(t)];
        }
        if (trims) modeler_report = std::to_string(trims) + " cars made (" + made_names + "). " + modeler_report;
        if (modeler.remake_fresh) modeler_report = "Made fresh: the Car Editor's bolts, prices and rules were dropped. " + modeler_report;
        if (const std::string miss = gh::standard_summary(gh::model_standard(modeler.doc)); !miss.empty())
            modeler_report += " " + miss + " (Check the model and TOOLS: Add the standard parts.)";
        modeler.remake_fresh = false;
        if (remember) modeler_save();
        custom_pack.open(custom_root);
        sounds.play("sound/Sound16/klunk/klunk13.wav");
        return true;
    };
    auto editor_enter = [&]() {
        editor.refresh(pack, custom_pack);
        editor.picker_open = false;
        if (editor.cars().empty()) { editor.status = "No cars found."; return; }
        const gh::EditorCar* first = &editor.cars().front();
        if (!modeler_made_car.empty())
            for (const auto& c : editor.cars())
                if (c.custom && c.folder == modeler_made_car) {
                    gh::EditorCar pick = c;
                    modeler_made_car.clear();
                    editor_load(pick);
                    editor.status = "Made " + editor.def().name + " (car id " + std::to_string(editor.def().id) + ").";
                    return;
                }
        modeler_made_car.clear();
        for (const auto& c : editor.cars())
            if (editor.has_car() ? (c.folder == editor.car().folder && c.custom == editor.car().custom) : c.id == 4) { first = &c; break; }
        gh::EditorCar pick = *first;  // the list is rebuilt by open, keep a copy
        editor_load(pick);
    };
    const gh::BitmapFont& font_std = fonts.standard;
    const gh::BitmapFont& font_tiny = fonts.tiny_white;
    // Small Text setting: our small white text (hints, status line, hover info) in the bigger standard font.
    auto small_font = [&]() -> const gh::BitmapFont& { return settings.large_text ? font_std : font_tiny; };
    // The black Parts Bin box of the workshop art; Enhanced junkyard: its whole Purchase Bin box (wideplans.h).
    SDL_FRect bin_rect = gh::kWorkshopBin;
    // Air Ratchet: the bolts of the part being worked on, where they show in the 3D view.
    struct BoltSpot { int part, bolt; SDL_FPoint at; bool in; bool todo; };
    auto bolt_spots = [&]() {
        std::vector<BoltSpot> out;
        const SDL_Rect& v = ui.current().view3d;
        if (!car_state || !shop.ratchet_on() || v.w <= 0) return out;
        float aspect = view_aspect(v);
        for (const auto& f : car_state->fitted()) {
            const gh::PartDef* d = car_def.part(f.id);
            if (!d || f.id != shop.ratchet.part) continue;
            for (size_t b = 0; b < d->bolts.size() && b < 32; ++b) {
                float nx = 0, ny = 0;
                const gh::Vec3 bp = gh::stance_point(car_stance, d->mesh, {d->bolts[b][0], d->bolts[b][1], d->bolts[b][2]});
                if (!gh::project_point(car_place, cam, aspect, bp, nx, ny)) continue;
                SDL_FPoint at{float(v.x) + (nx + 1) * 0.5f * float(v.w), float(v.y) + (1 - ny) * 0.5f * float(v.h)};
                if (at.x < v.x || at.y < v.y || at.x >= v.x + v.w || at.y >= v.y + v.h) continue;
                out.push_back({f.id, int(b), at, !((f.bolts_out >> b) & 1u), ((shop.ratchet.todo >> b) & 1u) != 0});
            }
        }
        return out;
    };
    auto bolt_under = [&](SDL_FPoint p) -> std::optional<BoltSpot> {
        std::optional<BoltSpot> best;
        float bd = 9 * 9;
        for (const auto& s : bolt_spots()) {
            if (!s.todo) continue;
            float dx = s.at.x - p.x, dy = s.at.y - p.y;
            if (dx * dx + dy * dy <= bd) { bd = dx * dx + dy * dy; best = s; }
        }
        return best;
    };
    // Workshop tab change (the view tab buttons and the wrench on the Complete tab).
    auto set_tab = [&](int t) {
        shop.tab = t;
        shop.interior = false;  // the INTERIOR tab sets it again after this
        if (interior_zoomed) { cam = interior_saved_cam; interior_zoomed = false; }
        shop.status.clear();
        refresh_hidden();
    };
    // The Air Ratchet's close-up (0x40fd2c, zoom1): the camera turns to the part and its bolts and comes back when
    // the job ends (0x40f2b1). Not on the Engine tab, as in the original.
    gh::Camera ratchet_saved_cam;
    bool ratchet_zoomed = false;
    auto ratchet_zoom = [&]() {
        const gh::PartDef* d = car_def.part(shop.ratchet.part);
        if (!d || shop.tab == 1) return;
        gh::Vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f};
        auto grow = [&](const float* v) {
            lo = {std::min(lo.x, v[0]), std::min(lo.y, v[1]), std::min(lo.z, v[2])};
            hi = {std::max(hi.x, v[0]), std::max(hi.y, v[1]), std::max(hi.z, v[2])};
        };
        for (const auto& dp : car.parts)
            if (dp.node == d->mesh)
                for (uint32_t i = dp.first; i < dp.first + dp.count && i < car.vertices.size(); ++i) grow(car.vertices[i].pos);
        for (const auto& b : d->bolts) { float v[3] = {b[0], b[1], b[2]}; grow(v); }
        if (lo.x > hi.x) return;
        gh::Vec3 c{(lo.x + hi.x) / 2, (lo.y + hi.y) / 2, (lo.z + hi.z) / 2};
        float r = std::max(0.5f * std::sqrt((hi.x - lo.x) * (hi.x - lo.x) + (hi.y - lo.y) * (hi.y - lo.y) +
                                            (hi.z - lo.z) * (hi.z - lo.z)), car.radius() * 0.12f);
        ratchet_saved_cam = cam;
        ratchet_zoomed = true;
        cam.target = car_place.point(c);
        cam.min_distance = std::min(cam.min_distance, r * 1.2f);
        cam.distance = std::clamp(r * 2.6f, cam.min_distance, cam.max_distance);
        sounds.play("sound/Sound16/misc/zoom1.wav");
    };
    // Enhanced INTERIOR tab: a car's or semi's inside is small next to the whole vehicle, so the camera closes in on
    // it (the inside parts' box); a camper's or RV's living area fills the vehicle and keeps the usual view.
    auto interior_zoom = [&]() {
        if (!car_state || car_def.interior.empty()) return;
        gh::Vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f};
        for (const auto& dp : car.parts)
            if (car_def.is_interior(dp.node) &&
                std::find(car_hidden.begin(), car_hidden.end(), dp.node) == car_hidden.end())
                for (uint32_t i = dp.first; i < dp.first + dp.count && i < car.vertices.size(); ++i) {
                    const float* v = car.vertices[i].pos;
                    lo = {std::min(lo.x, v[0]), std::min(lo.y, v[1]), std::min(lo.z, v[2])};
                    hi = {std::max(hi.x, v[0]), std::max(hi.y, v[1]), std::max(hi.z, v[2])};
                }
        if (lo.x > hi.x) return;
        const float r = 0.5f * std::sqrt((hi.x - lo.x) * (hi.x - lo.x) + (hi.y - lo.y) * (hi.y - lo.y) + (hi.z - lo.z) * (hi.z - lo.z));
        if (r > car.radius() * 0.7f) return;  // a living area: the whole-vehicle view already shows it
        interior_saved_cam = cam;
        interior_zoomed = true;
        cam.target = car_place.point({(lo.x + hi.x) / 2, (lo.y + hi.y) / 2, (lo.z + hi.z) / 2});
        cam.min_distance = std::min(cam.min_distance, r * 1.1f);
        cam.distance = std::clamp(r * 2.0f, cam.min_distance, cam.max_distance);
    };
    auto ratchet_done = [&]() {  // the job ended (finished or canceled): camera back, parts redrawn
        if (ratchet_zoomed) { cam = ratchet_saved_cam; ratchet_zoomed = false; }
        refresh_hidden();
    };
    std::vector<std::pair<Uint64, std::string>> later_sounds;  // Enhanced: sounds that follow another (a semi's air brake after its start)
    auto rig_take = [&](const char* stem) -> std::string {  // one take of hd/sound/rig/<stem>_a..h
        const auto t = gh::sound_takes(pack, "rig", stem);
        return t.empty() ? std::string() : t[size_t(SDL_rand(Sint32(t.size())))];
    };
    // Enhanced semis, campers and RVs: jacks crank and camper doors bang as they come off or go on
    auto rig_part_sound = [&](int part_id) {
        if (!settings.updated() || !car_state) return;
        const std::string& k = car_def.kind_id;
        if (k != "rig" && k != "camper" && k != "rv") return;
        const gh::PartDef* d = car_def.part(part_id);
        if (!d) return;
        std::string n;
        for (char c : d->name) n += char(std::tolower(static_cast<unsigned char>(c)));
        const char* stem = n.find("jack") != std::string::npos ? "jack_crank"
                         : k != "rig" && (n == "door" || n == "screen door" || n == "entry door") ? "screen_door" : nullptr;
        if (stem)
            if (auto t = rig_take(stem); !t.empty()) sounds.play(t);
    };
    // Easter egg hunt (J2): the painted eggs hidden on this job's car, made once per job and car.
    std::vector<gh::egghunt::Egg> eggs_on;
    int eggs_job = -1;
    const void* eggs_car = nullptr;
    auto egg_job = [&]() -> const gh::Job* {
        gh::Mechanic* m = mech();
        if (!settings.updated() || !m || m->job < 0 || !car_state || !car_gpu) return nullptr;
        const gh::Job* j = job_by_id(m->job);
        if (!j || j->eggs <= 0 || j->car_id != car_def.id) return nullptr;
        if (eggs_job != j->id || eggs_car != car_gpu.get()) {
            eggs_on = gh::egghunt::spots(car, car_def, *car_state, j->eggs, j->id);
            eggs_job = j->id;
            eggs_car = car_gpu.get();
        }
        return j;
    };
    auto click_3d = [&](SDL_FPoint p) {
        if (!car_state || ui.current_name() != "workshop" || !in_view3d(p)) return;
        if (camera_mode) {
            sounds.play("sound/Sound16/misc/camera.wav");
            photo_pending = true;
            return;
        }
        if (const gh::Job* ej = egg_job(); ej && !shop.ratchet_on()) {  // a painted egg under the pointer: found
            gh::Mechanic* m = mech();
            const SDL_Rect& v = ui.current().view3d;
            const unsigned got = gh::egghunt::found(*m, ej->id);
            for (size_t i = 0; i < eggs_on.size(); ++i) {
                if ((got >> i) & 1u) continue;
                if (std::find(car_hidden.begin(), car_hidden.end(), eggs_on[i].node) != car_hidden.end()) continue;
                float ex = 0, ey = 0;
                if (!gh::project_point(car_place, cam, view_aspect(v), eggs_on[i].pos, ex, ey)) continue;
                const float px = float(v.x) + (ex + 1) * 0.5f * float(v.w), py = float(v.y) + (1 - ey) * 0.5f * float(v.h);
                if (std::hypot(px - p.x, py - p.y) > std::max(12.0f, float(v.h) * 0.018f)) continue;
                gh::egghunt::set_found(*m, ej->id, int(i));
                const int n = gh::egghunt::count(gh::egghunt::found(*m, ej->id));
                shop.status = n >= int(eggs_on.size()) ? "Found every painted egg! (" + std::to_string(n) + " of " + std::to_string(eggs_on.size()) + ")"
                                                       : "Found a painted egg! (" + std::to_string(n) + " of " + std::to_string(eggs_on.size()) + ")";
                sounds.play("sound/Sound16/misc/cashreg.wav");
                save_mech();
                return;
            }
        }
        // The wrench (0x41f8dd). During an Air Ratchet job only that part's bolts count; air7 on a miss.
        if (shop.ratchet_on()) {
            auto b = bolt_under(p);
            const int mode = shop.ratchet.mode;
            const int rpart = shop.ratchet.part;
            int r = b ? shop.ratchet_bolt(*car_state, b->bolt) : -1;
            if (r < 0) { sounds.play("sound/Sound16/air/air7.wav"); return; }
            if (r == 0 && settings.updated() && mech() && gh::plans::air_tools(*mech()) && shop.ratchet.todo)  // Air Tools (E2): a second bolt with it
                for (int bi = 0; bi < 32; ++bi)
                    if ((shop.ratchet.todo >> bi) & 1u) { r = shop.ratchet_bolt(*car_state, bi); break; }
            if (gh::Mechanic* m = mech()) gh::add_stat(*m, "bolts");
            sounds.play(mode == 1 ? "sound/Sound16/ratchet/ratchet24.wav" : "sound/Sound16/ratchet/ratchet23.wav");
            if (r == 1) {
                if (mode == 1) sounds.play("sound/Sound16/rattle/rattle12.wav");  // off it comes (0x4602c2)
                rig_part_sound(rpart);
                if (gh::Mechanic* m = mech()) gh::add_stat(*m, mode == 1 ? "parts_off" : "parts_on");
                ratchet_done();
            }
            save_mech();
            SDL_Log("workshop: %s", shop.status.c_str());
            return;
        }
        if (!shop.wrench) return;
        const SDL_Rect& v = ui.current().view3d;
        float nx = (p.x - float(v.x)) / float(v.w) * 2 - 1, ny = 1 - (p.y - float(v.y)) / float(v.h) * 2;
        // Nearest drawn part under the pointer.
        int hit = gh::pick_part(car, car_place, cam, view_aspect(v), nx, ny, [&](const gh::DrawPart& dp) {
            if (dp.photo_model && !show_photo_model) return false;
            return std::find(car_hidden.begin(), car_hidden.end(), dp.node) == car_hidden.end();
        });
        if (hit < 0) { sounds.play("sound/Sound16/air/air7.wav"); return; }
        const std::string& node = car.parts[size_t(hit)].node;
        for (const auto& pd : car_def.parts)
            if (pd.mesh == node && car_state->is_fitted(pd.id)) {
                if (shop.tab == 0) {  // Complete: the wrench on a part goes to that part's tab (0x41f883)
                    static const char* tabs[4] = {"view_complete", "view_engine", "view_body", "view_running_gear"};
                    int t = std::clamp(int(pd.region), 1, 3);
                    gh::Button* tb = ui.find(tabs[t]);
                    if (tb && !tb->disabled) {
                        for (const char* id : tabs) if (gh::Button* o = ui.find(id)) o->selected = false;
                        const bool inside = t == 2 && car_def.is_interior(pd.mesh) && settings.updated();
                        tb->selected = !inside;
                        sounds.play(tb->sound.empty() ? ui.click_sound() : tb->sound);
                        set_tab(t);
                        if (inside) { shop.interior = true; refresh_hidden(); interior_zoom(); }
                    }
                    return;
                }
                auto r = shop.start_remove(*car_state, pd.id);
                if (r == gh::Workshop::Start::done) {
                    sounds.play("sound/Sound16/rattle/rattle12.wav");  // the part comes off (0x4602c2)
                    rig_part_sound(pd.id);
                    save_mech();
                } else if (r == gh::Workshop::Start::ratchet) {
                    sounds.play("sound/Sound16/misc/magnet3.wav");
                    ratchet_zoom();
                    SDL_Log("air ratchet: %s, %zu bolts", shop.status.c_str(), car_def.part(pd.id)->bolts.size());
                } else if (!shop.error.empty()) {
                    { show(gh::Dialog::message(gh::Dialog::Style::game, "Assembly Error!", shop.error)); if (mech()) gh::add_stat(*mech(), "assembly_errors"); }
                }
                refresh_hidden();
                SDL_Log("workshop: %s", shop.status.c_str());
                return;
            }
    };
    const SDL_FRect repair_rect{412, 370, 93, 50}, scrap_rect{412, 425, 93, 50};  // the Repair and Scrap squares
    auto in_rect = [](const SDL_FRect& r, SDL_FPoint p) { return p.x >= r.x && p.y >= r.y && p.x < r.x + r.w && p.y < r.y + r.h; };
    // The bin's slots (0x41b43e: the box split 4 x 2 with 2-pixel gaps).
    auto bin_slot_rect = [&](int k) {
        const int cols = shop.bin_cols;
        const float gap = 2 * bin_rect.w / draw.place(bin_rect).w;  // 2 screen units, also on a stretched bin
        const float w = (bin_rect.w - gap * float(cols + 1)) / float(cols), h = (bin_rect.h - 2 * 3) / 2;
        return SDL_FRect{bin_rect.x + gap + float(k % cols) * (w + gap), bin_rect.y + 2 + float(k / cols) * (h + 2), w, h};
    };
    auto bin_slot_at = [&](SDL_FPoint p) {
        for (int k = 0; k < shop.shown(); ++k)
            if (in_rect(bin_slot_rect(k), p)) return k;
        return -1;
    };
    // Enhanced Parts Bin "Fold Away" (Settings): a button folds the bin down to its tab and the 3D view grows
    // into its room; the tab opens it again.
    bool bin_open = true;
    bool bin_fold_click = false;  // the press folded or opened the bin: its release does nothing else
    const SDL_FRect bin_fold_rect{126, 358, 62, 11};       // "Fold Away" beside the Parts Bin tab, bin open
    const SDL_FRect bin_unfold_rect{5, 460, 190, 15};      // the tab along the bottom, bin folded
    auto bin_foldable = [&]() {
        return ui.current_name() == "workshop" && settings.updated() && settings.bin_tall() && !skin_layout("workshop");
    };
    auto bin_folded = [&]() { return bin_foldable() && !bin_open; };
    auto bin_row_at = [&](SDL_FPoint p) {
        if (!car_state || ui.current_name() != "workshop" || bin_folded() || !in_rect(bin_rect, p)) return -1;
        int row = bin_slot_at(p);
        return shop.bin_part(row) ? row : -1;
    };
    auto money = [](float v) { char b[32]; std::snprintf(b, sizeof b, "%4.2f", double(v)); return std::string(b); };
    // A bin part dropped on the Repair or Scrap square: say what it costs or pays, and ask.
    // Enhanced Parts Bin: Ctrl+click picks several parts (bin indexes), dragging one of them onto Repair or Scrap
    // does them all; the Sort label above the bin cycles name / condition / tab.
    std::vector<int> bin_sel;
    size_t bin_sel_size = 0;  // the bin's size when the picks were made (any change clears them)
    int bin_sort = 0;
    const SDL_FRect sort_rect{bin_rect.x + 200, bin_rect.y - 12, 100, 11};
    auto drop_many = [&](bool repair) {
        float total = 0;
        int n = 0;
        for (int i : bin_sel) {
            if (i < 0 || i >= int(shop.bin.size())) continue;
            const gh::FittedPart& f = shop.bin[size_t(i)];
            const gh::PartDef* d = car_def.part(f.id);
            if (!d) continue;
            if (repair && (f.condition >= 3 || f.condition <= 0)) continue;
            total += repair ? float(int(gh::repair_cost(*d, f.condition, f.wiggle))) : gh::junk_value(*d, f.condition, f.wiggle);
            ++n;
        }
        if (n == 0) {
            dlg = gh::Dialog::message(gh::Dialog::Style::game, "Repair Parts", "None of those parts can be repaired.");
            return;
        }
        if (repair)
            dlg = gh::Dialog::confirm(gh::Dialog::Style::game, "Repair Parts", "It will cost $" + money(total) + " to fix up these " +
                                      std::to_string(n) + " parts. Do you want to repair them?", "repairmany");
        else
            dlg = gh::Dialog::confirm(gh::Dialog::Style::game, "Scrap Parts", "The JunkYard will pay $" + money(total) + " for these " +
                                      std::to_string(n) + " parts. Do you want to scrap them?", "scrapmany");
    };
    auto drop_on_square = [&](int row, bool repair) {
        gh::FittedPart* f = shop.bin_part(row);
        const gh::PartDef* d = f ? car_def.part(f->id) : nullptr;
        if (!d) return;
        std::string key = std::to_string(row);
        auto skippable = [&](const char* kind) {  // Enhanced: tick box, or answered at once when ticked before
            if (!settings.updated()) return;
            if (std::find(settings.no_ask.begin(), settings.no_ask.end(), kind) != settings.no_ask.end()) auto_yes = true;
            else dlg.allow_skip();
        };
        if (!repair) {
            dlg = gh::Dialog::confirm(gh::Dialog::Style::game, "Scrap Part", "The JunkYard will pay $" +
                money(gh::junk_value(*d, f->condition, f->wiggle)) + " for this " + d->name + ". Do you want to scrap it?",
                "scrap:" + key);
            skippable("scrap");
        } else if (f->condition >= 3) {
            dlg = gh::Dialog::message(gh::Dialog::Style::game, "Repair Part", "That part's in perfect condition!");
        } else if (f->condition <= 0) {
            dlg = gh::Dialog::message(gh::Dialog::Style::game, "Repair Part",
                "That part's too messed up to repair. The best you can do is scrap it and get a few bucks from the Junkyard.");
        } else {
            dlg = gh::Dialog::confirm(gh::Dialog::Style::game, "Repair Part", "It will cost $" +
                money(gh::repair_cost(*d, f->condition, f->wiggle)) + " to fix up this " + d->name + ". Do you want to repair it?",
                "repair:" + key);
            skippable("repair");
        }
    };
    // Spends money if the mechanic has it (0x46011d: whole dollars, added to the car's repair cost).
    auto spend = [&](float amount) {
        gh::Mechanic* m = mech();
        if (!m) return true;  // no mechanic signed in (test start): free
        int price = int(amount);
        if (m->cash < float(price)) {
            dlg = gh::Dialog::message(gh::Dialog::Style::game, "* Bummer *", "You don't have the cash!");
            return false;
        }
        m->cash -= float(price);
        gh::add_stat(*m, "spent", price);
        gh::econ::book(*m, gh::econ::line::parts, -float(price));
        if (gh::OwnedCar* c = m->workshop_car()) c->repair_cost += float(price);
        return true;
    };
    // The answer to a Repair or Scrap box.
    auto workshop_answer = [&](const std::string& purpose, const std::string& button) {
        if ((purpose == "repairmany" || purpose == "scrapmany") && button == "yes" && car_state) {
            const bool fix = purpose == "repairmany";
            std::vector<int> idx = bin_sel;
            std::sort(idx.begin(), idx.end(), std::greater<int>());  // from the back, so earlier indexes stay put
            idx.erase(std::unique(idx.begin(), idx.end()), idx.end());
            int done = 0;
            for (int i : idx) {
                if (i < 0 || i >= int(shop.bin.size())) continue;
                gh::FittedPart& f = shop.bin[size_t(i)];
                const gh::PartDef* d = car_def.part(f.id);
                if (!d) continue;
                if (fix) {
                    if (f.condition >= 3 || f.condition <= 0) continue;
                    if (!spend(gh::repair_cost(*d, f.condition, f.wiggle))) break;
                    f.condition = 3;
                    if (gh::Mechanic* m = mech()) { gh::add_stat(*m, "parts_repaired"); gh::econ::note_repair(*m, f.id); }
                } else {
                    if (gh::Mechanic* m = mech()) {
                        m->cash += gh::junk_value(*d, f.condition, f.wiggle);
                        gh::add_stat(*m, "earned", gh::junk_value(*d, f.condition, f.wiggle));
                        gh::econ::book(*m, gh::econ::line::sales, gh::junk_value(*d, f.condition, f.wiggle));
                        gh::add_stat(*m, "parts_scrapped");
                    }
                    shop.bin.erase(shop.bin.begin() + i);
                }
                ++done;
            }
            shop.scroll(0);
            bin_sel.clear();
            if (done) sounds.play(fix ? "sound/Sound16/misc/repair.wav" : "sound/Sound16/misc/toilet2.wav");
            shop.status = (fix ? "Repaired " : "Scrapped ") + std::to_string(done) + " parts";
            save_mech();
            check_skill();
            return;
        }
        bool repair = purpose.rfind("repair:", 0) == 0, scrap = purpose.rfind("scrap:", 0) == 0;
        if ((!repair && !scrap) || button != "yes" || !car_state) return;
        int row = std::atoi(purpose.c_str() + (repair ? 7 : 6));
        gh::FittedPart* f = shop.bin_part(row);
        const gh::PartDef* d = f ? car_def.part(f->id) : nullptr;
        if (!d) return;
        if (repair) {
            if (!spend(gh::repair_cost(*d, f->condition, f->wiggle))) return;
            f->condition = 3;
            if (gh::Mechanic* m = mech()) { gh::add_stat(*m, "parts_repaired"); gh::econ::note_repair(*m, f->id); }
            sounds.play("sound/Sound16/misc/repair.wav");
            shop.status = "Repaired " + d->name;
        } else {
            if (gh::Mechanic* m = mech()) {
                m->cash += gh::junk_value(*d, f->condition, f->wiggle);
                gh::add_stat(*m, "earned", gh::junk_value(*d, f->condition, f->wiggle));
                gh::econ::book(*m, gh::econ::line::sales, gh::junk_value(*d, f->condition, f->wiggle));
                gh::add_stat(*m, "parts_scrapped");
            }
            shop.take_from_bin(row);
            sounds.play("sound/Sound16/misc/toilet2.wav");  // the original flushes it (0x46020e)
            shop.status = "Scrapped " + d->name;
        }
        save_mech();
        check_skill();
    };
    // Enhanced StoreRoom stock sheet (stocksheet.h): the clipboard listing the shelves, opened from the clipboard on
    // the Workshop wall, the STORE square or its key (also at the JunkYard, Catalog and Auction).
    bool stock_open = false;
    int stock_tab = 0, stock_scroll = 0, stock_pick = -1, stock_project = -1;  // stock_pick: Mechanic::store index
    int wish_pick = -1;  // the Wishlist tab: Mechanic::wishlist index
    std::vector<gh::StockRow> stock_rows;
    std::vector<gh::storeroom::Project> stock_projects;
    std::string stock_msg;  // a line on the sheet's footer after an action
    std::function<void(int)> store_walk_enter;  // the walk-in room (storescene.h), on show from the stock sheet
    std::function<void()> store_plan_open;      // the floor plan (S2), from the stock sheet
    const SDL_FRect store_rect{337, 372, 46, 101};  // the STORE square at the Parts Bin's right end (B1b)
    const SDL_FRect clipboard_rect{356, 132, 28, 36};  // the clipboard on the Workshop wall (K1), right side of the view, under the dyno badge
    auto store_shown = [&]() {  // the STORE square and the clipboard: Enhanced, signed in, room bought or for sale
        const gh::Mechanic* m = mech();
        return settings.updated() && m && (gh::storeroom::open(*m) || gh::storeroom::for_sale(*m));
    };
    auto stock_build = [&]() {
        stock_rows.clear();
        gh::Mechanic* m = mech();
        if (!m) return;
        stock_projects = gh::storeroom::projects(*m);
        if (int(stock_projects.size()) > gh::kStockProjects) stock_projects.resize(gh::kStockProjects);
        const int floor_id = car_state && car_is_workshop ? car_def.id : -1;
        if (stock_tab == int(gh::StockTab::wish)) {  // the parts wishlist (wishlist.h): starred parts and where they turned up
            std::vector<gh::wishlist::Find> found = gh::wishlist::in_store(*m);
            for (const auto& f : gh::wishlist::in_yard(*m)) found.push_back(f);
            for (size_t i = 0; i < m->wishlist.size(); ++i) {
                const gh::WishPart& w = m->wishlist[i];
                const gh::CarDef* cd = store_def(w.car_id);
                const gh::PartDef* d = cd ? cd->part(w.part_id) : nullptr;
                gh::StockRow r;
                r.index = i;
                r.car_id = w.car_id;
                r.name = d ? d->name : "Part " + std::to_string(w.part_id);
                if (const gh::CarInfo* info = gh::find_car(car_infos, w.car_id)) r.model = info->name;
                r.tab = d ? int(d->region) : 0;
                for (const auto& f : found)
                    if (f.wish == i) { r.note = gh::wishlist::place_text(f); r.condition = f.condition * 100 / 3; break; }
                if (stock_project >= 0 && r.car_id != stock_project) continue;
                stock_rows.push_back(r);
            }
            stock_scroll = std::clamp(stock_scroll, 0, gh::stock_max_scroll(int(stock_rows.size())));
            if (wish_pick >= int(m->wishlist.size())) wish_pick = -1;
            return;
        }
        for (size_t i = 0; i < m->store.size(); ++i) {
            const gh::StoredPart& sp = m->store[i];
            const gh::CarDef* cd = store_def(sp.part.car_id);
            const gh::PartDef* d = cd ? cd->part(sp.part.id) : nullptr;
            gh::StockRow r;
            r.index = i;
            r.car_id = sp.part.car_id;
            r.name = d ? d->name : "Part " + std::to_string(sp.part.id);
            if (const gh::CarInfo* info = gh::find_car(car_infos, sp.part.car_id)) r.model = info->name;
            r.condition = std::clamp(sp.part.condition, 0, 3) * 100 / 3;
            r.worth = d ? int(gh::part_value(*d, sp.part.condition, sp.part.wiggle)) : 0;
            r.tab = d ? int(d->region) : 0;
            r.mine = gh::storeroom::fits_mine(*m, sp.part);
            r.here = sp.part.car_id == floor_id;
            r.keep = gh::storeroom::kept(store_for, *m, i);
            r.big = d && gh::storeroom::big(*d);
            const bool show = stock_tab == 0 || (stock_tab >= 1 && stock_tab <= 3 && r.tab == stock_tab) || (stock_tab == 4 && (r.mine || r.here));
            if (!show || (stock_project >= 0 && r.car_id != stock_project)) continue;
            stock_rows.push_back(r);
        }
        std::stable_sort(stock_rows.begin(), stock_rows.end(), [](const gh::StockRow& a, const gh::StockRow& b) {
            if (a.here != b.here) return a.here;
            if (a.model != b.model) return a.model < b.model;
            return a.name < b.name;
        });
        stock_scroll = std::clamp(stock_scroll, 0, gh::stock_max_scroll(int(stock_rows.size())));
        if (stock_pick >= int(m->store.size())) stock_pick = -1;
    };
    // Wishlist paper tags (wishlist.h): a starred part turned up somewhere. Up to three hang at the top right for a
    // while; each find is told once (WishPart::told).
    struct WishTag { std::string part, place; Uint64 at = 0; };
    std::vector<WishTag> wish_tags;
    auto wish_tell = [&](const std::vector<gh::wishlist::Find>& all) {
        gh::Mechanic* m = mech();
        if (!m || !settings.updated()) return;
        bool told = false;
        for (const auto& f : gh::wishlist::fresh(*m, all)) {
            const gh::WishPart& w = m->wishlist[f.wish];
            const gh::CarDef* cd = store_def(w.car_id);
            const gh::PartDef* d = cd ? cd->part(w.part_id) : nullptr;
            const gh::CarInfo* info = gh::find_car(car_infos, w.car_id);
            std::string place = gh::wishlist::place_text(f);
            if (f.place == "yard" && info) place += ", off a " + info->name;
            wish_tags.push_back({(d ? d->name : std::string("A part")) + (info && f.place != "yard" ? ", " + info->name : ""), place, SDL_GetTicks()});
            gh::wishlist::mark_told(*m, f);
            told = true;
        }
        while (wish_tags.size() > 3) wish_tags.erase(wish_tags.begin());
        if (told) {
            sounds.play("sound/Sound16/dialog/dialog8.wav");
            save_mech_raw();
        }
    };
    auto stock_open_sheet = [&]() {
        if (!store_shown() || dlg.open()) return false;
        stock_open = true;
        stock_tab = 0;
        stock_project = -1;
        stock_pick = -1;
        stock_msg.clear();
        stock_build();
        sounds.play("sound/Sound16/dialog/dialog8.wav");
        return true;
    };
    // A shelf part back into the Parts Bin: the live bin when its model is on the workshop floor, else the model's
    // own bin (it shows there when that model comes in).
    auto stock_take = [&](size_t i) {
        gh::Mechanic* m = mech();
        if (!m || i >= m->store.size()) return;
        const int id = m->store[i].part.car_id;
        const bool live = car_state && car_is_workshop && car_def.id == id && ui.current_name() == "workshop";
        const gh::OwnedPart p = gh::storeroom::take(*m, i, !live);
        if (live) shop.bin.push_back({p.id, p.condition, true, p.wiggle, 0, p.size, p.wide, p.lib});
        stock_pick = -1;
        stock_msg = live ? "Back in the Parts Bin." : "Put in the Parts Bin for that model.";
        sounds.play("sound/Sound16/rattle/rattle12.wav");
        save_mech();
    };
    // Bin parts (rows of the Workshop's Parts Bin) onto the shelves; refusals say why.
    auto store_from_bin = [&](std::vector<int> rows) {
        gh::Mechanic* m = mech();
        if (!m || !car_state) return;
        if (!gh::storeroom::open(*m)) {
            if (const gh::storeroom::Step* st = gh::storeroom::next_step(*m); st && gh::storeroom::for_sale(*m))
                dlg = gh::Dialog::confirm(gh::Dialog::Style::game, "StoreRoom", "A corner rack in the back room holds " +
                      std::to_string(st->spots) + " spare parts of any car. Buy it for $" + money(float(st->cost)) + "?", "storebuy");
            return;
        }
        std::sort(rows.begin(), rows.end(), std::greater<int>());
        rows.erase(std::unique(rows.begin(), rows.end()), rows.end());
        int done = 0;
        std::string why;
        for (int row : rows) {
            if (row < 0 || row >= int(shop.bin.size())) continue;
            const gh::FittedPart& f = shop.bin[size_t(row)];
            gh::OwnedPart p{f.id, car_def.id, f.condition, f.wiggle, true, 0, f.size, f.wide, f.lib};
            if (std::string w = gh::storeroom::put(store_for, *m, p, "bin"); !w.empty()) { why = w; continue; }
            shop.bin.erase(shop.bin.begin() + row);
            ++done;
        }
        shop.scroll(0);
        bin_sel.clear();
        if (done) {
            sounds.play("sound/Sound16/rattle/rattle12.wav");
            shop.status = done == 1 ? "Put on the StoreRoom shelves (" : "Put " + std::to_string(done) + " parts on the StoreRoom shelves (";
            shop.status += std::to_string(gh::storeroom::used_spots(store_for, *m)) + " of " + std::to_string(gh::storeroom::spots(*m)) + " spots).";
            save_mech();
        }
        if (!why.empty()) show(gh::Dialog::message(gh::Dialog::Style::game, "StoreRoom", why));
    };
    auto stock_buy = [&]() {  // the next shelving step (or the room itself): asks first
        gh::Mechanic* m = mech();
        const gh::storeroom::Step* st = m ? gh::storeroom::next_step(*m) : nullptr;
        if (!st) return;
        if (!gh::storeroom::for_sale(*m)) {
            stock_msg = "The StoreRoom opens after " + std::to_string(gh::storeroom::kUnlockJobs) + " paid jobs.";
            return;
        }
        const bool first = !gh::storeroom::open(*m);
        show(gh::Dialog::confirm(gh::Dialog::Style::game, "StoreRoom", first
                ? "A corner rack in the back room holds " + std::to_string(st->spots) + " spare parts of any car. Buy it for $" + money(float(st->cost)) + "?"
                : std::string(st->name) + ": room for " + std::to_string(st->spots) + " parts. Build it for $" + money(float(st->cost)) + "?", "storebuy"));
    };
    // The sheet's buttons on the picked part.
    auto stock_button = [&](gh::StockBtn b) {
        gh::Mechanic* m = mech();
        if (!m) return;
        namespace st = gh::storeroom;
        if (stock_tab == int(gh::StockTab::wish) && b >= gh::StockBtn::take && b <= gh::StockBtn::keep) {  // the Wishlist card
            if (b == gh::StockBtn::take && wish_pick >= 0 && wish_pick < int(m->wishlist.size())) {
                m->wishlist.erase(m->wishlist.begin() + wish_pick);
                wish_pick = -1;
                stock_msg = "Taken off the wishlist.";
                sounds.play(ui.click_sound());
                save_mech();
                stock_build();
            }
            return;
        }
        const bool picked = stock_pick >= 0 && stock_pick < int(m->store.size());
        const size_t i = size_t(std::max(0, stock_pick));
        switch (b) {
            case gh::StockBtn::close: stock_open = false; sounds.play(ui.click_sound()); return;
            case gh::StockBtn::plan:
                if (st::open(*m) && store_plan_open) store_plan_open();
                return;
            case gh::StockBtn::walk:
                if (st::open(*m) && store_walk_enter) store_walk_enter(picked ? stock_pick : -1);
                return;
            case gh::StockBtn::buy: stock_buy(); return;
            case gh::StockBtn::low_minus: case gh::StockBtn::low_plus: {
                const int want = std::clamp(m->store_low + (b == gh::StockBtn::low_plus ? 1 : -1), 0, 4);
                const int was = m->store_low;
                m->store_low = want;
                if (st::open(*m) && st::used_low_q(store_for, *m) > st::low_q(*m)) {
                    m->store_low = was;
                    stock_msg = "Big parts are using those low shelves.";
                    return;
                }
                stock_msg.clear();
                sounds.play(ui.click_sound());
                save_mech();
                return;
            }
            case gh::StockBtn::clean: {
                float paid = 0;
                const int n = st::clean_up(store_for, *m, 1, &paid);
                stock_msg = n ? "Scrapped " + std::to_string(n) + " worn-out spares for $" + money(paid) + "." : "Nothing to clean up.";
                if (n) { sounds.play("sound/Sound16/misc/toilet2.wav"); stock_pick = -1; save_mech(); }
                return;
            }
            default: break;
        }
        if (!picked) { stock_msg = "Pick a part on the sheet first."; return; }
        switch (b) {
            case gh::StockBtn::take: stock_take(i); break;
            case gh::StockBtn::repair: {
                const std::string why = st::repair(store_for, *m, i);
                stock_msg = why.empty() ? "Repaired." : why;
                if (why.empty()) { sounds.play("sound/Sound16/misc/repair.wav"); save_mech(); }
                break;
            }
            case gh::StockBtn::scrap: {
                if (st::kept(store_for, *m, i)) { stock_msg = "That one's marked keep-safe. Unpin it first."; break; }
                const float paid = st::scrap(store_for, *m, i);
                stock_msg = "The JunkYard paid $" + money(paid) + ".";
                stock_pick = -1;
                sounds.play("sound/Sound16/misc/toilet2.wav");
                save_mech();
                break;
            }
            case gh::StockBtn::pile:
                if (st::to_sell_pile(*m, i)) { stock_msg = "Added to the Sell Pile."; stock_pick = -1; sounds.play(ui.click_sound()); save_mech(); }
                else stock_msg = "The Sell Pile is full.";
                break;
            case gh::StockBtn::keep:
                m->store[i].keep = !m->store[i].keep;
                stock_msg = m->store[i].keep ? "Pinned keep-safe: clean-ups and sales leave it alone." : "Unpinned.";
                sounds.play(ui.click_sound());
                save_mech();
                break;
            default: break;
        }
        stock_build();
    };
    // Enhanced StoreRoom floor plan (round 2 S2/S3): the room on grid paper, drag a rack to move it (it snaps to the
    // grid), R or a right-click turns it; the walk-in room shows them where they stand. Low shelves -/+ set how much
    // of the space is kept for big parts. Saved in Mechanic::store_racks.
    bool plan_open = false;
    std::vector<std::array<int, 3>> plan_racks;
    int plan_drag = -1;
    std::array<int, 3> plan_drag_from{0, 0, 0};
    SDL_FPoint plan_grab{0, 0};  // the pointer's offset from the rack's middle, in room units
    std::string plan_msg;
    const SDL_FRect plan_area{84, 72, 472, 318};
    const SDL_FRect plan_reset_rect{84, 426, 90, 20}, plan_done_rect{488, 426, 60, 20};
    const SDL_FRect plan_minus_rect{300, 426, 18, 20}, plan_plus_rect{380, 426, 18, 20};
    auto plan_layout = [&]() {
        const gh::Mechanic* m = mech();
        return gh::store_layout(m ? std::max(1, gh::storeroom::level(*m)) : 1, plan_racks);
    };
    struct PlanView { float k = 1, x0 = 0, ymid = 0; };
    auto plan_view = [&](const gh::StoreLayout& lay) {  // the room drawn with the door on the left: plan x = room z, plan y = room x
        PlanView v;
        v.k = std::min((plan_area.w - 20) / lay.depth, (plan_area.h - 20) / lay.width);
        v.x0 = plan_area.x + (plan_area.w - lay.depth * v.k) / 2;
        v.ymid = plan_area.y + plan_area.h / 2;
        return v;
    };
    auto plan_rack_rect = [&](const PlanView& v, const std::array<int, 3>& r) {
        const float cx = float(r[0]) * gh::kPlanCell, cz = float(r[1]) * gh::kPlanCell;
        const bool across = (r[2] & 1) == 0;
        const float hx = (across ? gh::kRackBay : gh::kRackDepth) / 2, hz = (across ? gh::kRackDepth : gh::kRackBay) / 2;
        return SDL_FRect{v.x0 + (cz - hz) * v.k, v.ymid + (cx - hx) * v.k, 2 * hz * v.k, 2 * hx * v.k};
    };
    auto plan_open_now = [&]() {
        gh::Mechanic* m = mech();
        if (!m || !gh::storeroom::open(*m)) return;
        plan_racks = gh::store_layout(std::max(1, gh::storeroom::level(*m)), m->store_racks).racks;
        plan_open = true;
        plan_drag = -1;
        plan_msg.clear();
        stock_open = false;
        sounds.play("sound/Sound16/dialog/dialog8.wav");
    };
    auto plan_save = [&]() {
        if (gh::Mechanic* m = mech()) { m->store_racks = plan_racks; save_mech(); }
    };
    auto plan_rack_at = [&](SDL_FPoint p) {
        const gh::StoreLayout lay = plan_layout();
        const PlanView v = plan_view(lay);
        for (size_t i = 0; i < plan_racks.size(); ++i)
            if (in_rect(plan_rack_rect(v, plan_racks[i]), p)) return int(i);
        return -1;
    };
    auto plan_turn = [&](int i) {
        if (i < 0 || i >= int(plan_racks.size())) return;
        const auto was = plan_racks[size_t(i)];
        plan_racks[size_t(i)][2] = (was[2] + 1) & 3;
        if (!gh::store_rack_ok(plan_layout(), plan_racks, size_t(i))) {
            plan_racks[size_t(i)] = was;
            plan_msg = "No room to turn it there.";
            return;
        }
        plan_msg.clear();
        sounds.play("sound/Sound16/rattle/rattle12.wav");
        if (plan_drag < 0) plan_save();
    };
    auto plan_follow = [&](SDL_FPoint p) {  // the dragged rack under the pointer, snapped to the grid
        if (plan_drag < 0 || plan_drag >= int(plan_racks.size())) return;
        const PlanView v = plan_view(plan_layout());
        const float rz = (p.x - v.x0) / v.k - plan_grab.x, rx = (p.y - v.ymid) / v.k - plan_grab.y;
        plan_racks[size_t(plan_drag)][0] = int(std::lround(rx / gh::kPlanCell));
        plan_racks[size_t(plan_drag)][1] = int(std::lround(rz / gh::kPlanCell));
    };
    auto plan_press = [&](SDL_FPoint p) {
        gh::Mechanic* m = mech();
        if (!m) { plan_open = false; return; }
        if (in_rect(plan_done_rect, p)) { plan_open = false; sounds.play(ui.click_sound()); return; }
        if (in_rect(plan_reset_rect, p)) {
            plan_racks = gh::store_default_racks(gh::store_layout(std::max(1, gh::storeroom::level(*m))));
            plan_msg = "Racks back in their usual places.";
            sounds.play(ui.click_sound());
            plan_save();
            return;
        }
        if (in_rect(plan_minus_rect, p) || in_rect(plan_plus_rect, p)) {
            const int was = m->store_low;
            m->store_low = std::clamp(was + (in_rect(plan_plus_rect, p) ? 1 : -1), 0, 4);
            if (gh::storeroom::used_low_q(store_for, *m) > gh::storeroom::low_q(*m)) { m->store_low = was; plan_msg = "Big parts are using those low shelves."; return; }
            plan_msg.clear();
            sounds.play(ui.click_sound());
            save_mech();
            return;
        }
        const int i = plan_rack_at(p);
        if (i >= 0) {
            const PlanView v = plan_view(plan_layout());
            plan_drag = i;
            plan_drag_from = plan_racks[size_t(i)];
            plan_grab = {(p.x - v.x0) / v.k - float(plan_drag_from[1]) * gh::kPlanCell, (p.y - v.ymid) / v.k - float(plan_drag_from[0]) * gh::kPlanCell};
            sounds.play(ui.click_sound());
            return;
        }
        if (!in_rect(gh::stock_board(), p)) plan_open = false;  // a click outside puts the plan away
    };
    auto plan_release = [&](SDL_FPoint p) {
        if (plan_drag < 0) return;
        plan_follow(p);
        const size_t i = size_t(plan_drag);
        plan_drag = -1;
        if (!gh::store_rack_ok(plan_layout(), plan_racks, i)) {
            plan_racks[i] = plan_drag_from;
            plan_msg = "It doesn't fit there: keep racks inside the walls, off the doorway and the tire stacks.";
            sounds.play("sound/Sound16/air/air7.wav");
            return;
        }
        plan_msg.clear();
        sounds.play("sound/Sound16/rattle/rattle12.wav");
        plan_save();
    };
    store_plan_open = plan_open_now;
    gh::Catalog catalog;
    // The answer to a Buy Part box: pay, then the new part goes into the parts bin.
    // Decals: the packs on sale, and buying one (adds its copies to the mechanic's stickers).
    const std::vector<gh::DecalDef> decal_defs = gh::load_decals(pack);
    std::vector<gh::DecalDef> decal_sale;  // what the catalog sells this mechanic (refreshed by sale_refresh)
    std::vector<std::string> seen_unlocks;  // NEW-tagged stickers shown on the open catalog pages
    auto sale_refresh = [&]() {
        gh::Mechanic* m = mech();
        decal_sale = gh::decals_on_sale(decal_defs, m ? m->unlocks : std::vector<std::string>{}, settings.updated());
    };
    auto decal_spreads = [&]() { sale_refresh(); return std::max(1, int((decal_sale.size() + 2 * gh::Catalog::kRowsPerPage - 1) / (2 * gh::Catalog::kRowsPerPage))); };
    // Enhanced: section bookmarks hanging from the bottom of the decal pages.
    auto bookmark_rect = [&](int i) {  // the decal sections' bookmarks share the width under the book
        const float step = 558.0f / float(gh::decal_sections().size());
        return SDL_FRect{41 + float(i) * step, 451, step - 2, 20};
    };
    auto decal_at = [&](float x, float y) -> const gh::DecalDef* {
        sale_refresh();
        for (int sl = 0; sl < 2 * gh::Catalog::kRowsPerPage; ++sl) {
            size_t i = size_t(catalog.spread * 2 * gh::Catalog::kRowsPerPage + sl);
            SDL_FRect r = gh::Catalog::row_rect(sl);
            if (i < decal_sale.size() && x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h)
                return gh::find_decal(decal_defs, decal_sale[i].id);
        }
        return nullptr;
    };
    auto decal_answer = [&](const std::string& purpose, const std::string& button) {
        gh::Mechanic* m = mech();
        if (purpose.rfind("buydecal:", 0) != 0 || button != "yes" || !m) return;
        const gh::DecalDef* d = gh::find_decal(decal_defs, std::atoi(purpose.c_str() + 9));
        if (!d) return;
        if (m->cash < float(int(d->price))) {
            dlg = gh::Dialog::message(gh::Dialog::Style::game, "* Bummer *", "You don't have the cash!");
            return;
        }
        m->cash -= float(int(d->price));
        gh::add_stat(*m, "spent", int(d->price));
        gh::econ::book(*m, gh::econ::line::parts, -float(int(d->price)));
        gh::add_decals(m->decals, d->id, d->copies);
        sounds.play("sound/Sound16/misc/cashreg.wav");
        save_mech();
    };
    // Enhanced tire sizes (R1, D5): the size the catalog sells sized tires in, picked on the strip left of Find.
    static constexpr int kTyreChoices = 5;
    static const int choice_size[kTyreChoices] = {0, 1, 2, 0, 1};
    static const bool choice_wide[kTyreChoices] = {false, false, false, true, true};
    int tyre_choice = 0;
    const SDL_FRect tyre_rect{58, 452, 140, 18};
    auto tyre_choice_on = [&]() {
        if (!settings.updated() || !car_state || !(catalog.tab == 3 || !catalog.find.empty())) return false;
        return std::any_of(car_def.parts.begin(), car_def.parts.end(), [](const gh::PartDef& p) { return p.sizes; });
    };
    auto catalog_price = [&](const gh::PartDef& d) {
        float f = gh::Catalog::price(d);
        if (d.sizes && settings.updated()) f = float(int(f * gh::tyre_price_factor(choice_size[tyre_choice], choice_wide[tyre_choice])));
        if (const gh::Mechanic* rm = mech(); rm && settings.updated() && !rm->sandbox)  // R5: a small discount for each rank step
            f = std::round(f * (1.0f - gh::ranks::catalog_discount(*rm)));
        return f;
    };
    // Enhanced StoreRoom (B3/B4): the Catalog and JunkYard can send what you buy straight onto the shelves.
    bool buy_to_store = false;
    auto buy_to_store_on = [&]() { return buy_to_store && settings.updated() && mech() && gh::storeroom::open(*mech()); };
    const SDL_FRect store_to_rect{500, 452, 120, 18};  // under the Catalog book, right of Order Missing
    auto catalog_answer = [&](const std::string& purpose, const std::string& button) {
        if (purpose.rfind("buy:", 0) != 0 || button != "yes" || !car_state) return;
        const gh::PartDef* d = car_def.part(std::atoi(purpose.c_str() + 4));
        if (!d) return;
        const float cost = catalog_price(*d);
        if (buy_to_store_on()) {  // refuse before paying when the shelves can't take it
            const std::string why = gh::storeroom::room_for(store_for, *mech(), *d);
            if (!why.empty()) { show(gh::Dialog::message(gh::Dialog::Style::game, "StoreRoom", why)); return; }
        }
        if (!spend(cost)) return;
        gh::FittedPart bought{d->id, 3, true, SDL_randf() * 0.2f - 0.1f, 0};
        if (d->sizes && settings.updated()) { bought.size = choice_size[tyre_choice]; bought.wide = choice_wide[tyre_choice]; }
        if (buy_to_store_on()) {
            gh::OwnedPart op;
            op.id = bought.id; op.car_id = car_def.id; op.condition = 3; op.wiggle = bought.wiggle; op.size = bought.size; op.wide = bought.wide;
            gh::storeroom::put(store_for, *mech(), op, "catalog");
            gh::add_stat(*mech(), "parts_bought");
            gh::add_stat(*mech(), "spent_parts", int(cost));
            sounds.play("sound/Sound16/misc/cashreg.wav");
            shop.status = "Bought " + d->name + ", on the StoreRoom shelf";
            save_mech();
            return;
        }
        shop.bin.push_back(bought);
        if (gh::Mechanic* m = mech()) {
            gh::add_stat(*m, "parts_bought");
            gh::add_stat(*m, "spent_parts", int(cost));
        }
        shop.scroll(int(shop.bin.size()));
        sounds.play("sound/Sound16/misc/cashreg.wav");
        const std::string sz = d->sizes && settings.updated() ? gh::tyre_label(bought.size, bought.wide) : "";
        shop.status = "Bought " + (sz.empty() ? d->name : sz + " " + d->name);
        save_mech();
    };
    // The "Buy to" plate (B3/B4): where a bought part goes, the Parts Bin or the StoreRoom shelf. Lit gold for the StoreRoom.
    auto draw_store_to = [&](SDL_FRect r) {
        if (!settings.updated() || !mech() || !gh::storeroom::open(*mech())) return;
        const bool on = buy_to_store_on();
        set_rgba(card_edge, 255);
        rect_at(ren, draw, r);
        if (on) SDL_SetRenderDrawColor(ren, 150, 104, 20, 240); else set_rgba(card_fill, 220);
        SDL_FRect in{r.x + 1, r.y + 1, r.w - 2, r.h - 2};
        fill_at(ren, draw, in);
        const std::string t = small_font().fit(on ? "Buy to: StoreRoom" : "Buy to: Parts Bin", int(r.w) - 6);
        small_font().draw(draw, t, r.x + (r.w - float(small_font().width(t))) / 2, r.y + (settings.large_text ? 2.0f : 5.0f));
    };
    // Enhanced parts wishlist (wishlist.h): a star on each Catalog row, left of the price, stars the part.
    auto catalog_star_rect = [&](int slot, const gh::PartDef& d) {
        const SDL_FRect r = gh::Catalog::row_rect(slot);
        const float pw = float(fonts.dialog.width("$" + money(catalog_price(d))));
        return SDL_FRect{r.x + r.w - pw - 18, r.y + 20, 13, 13};
    };
    auto draw_star = [&](SDL_FRect r, bool on) {  // a five-point star, filled gold when on, a pencil outline when off
        const float cx = r.x + r.w / 2, cy = r.y + r.h / 2 + 0.5f, ro = r.w / 2, ri = ro * 0.42f;
        SDL_FPoint pt[11];
        for (int k = 0; k < 10; ++k) {
            const float a = -1.5707963f + float(k) * 0.6283185f, rad = k % 2 ? ri : ro;
            pt[k] = draw.place_pt(cx + std::cos(a) * rad, cy + std::sin(a) * rad);
        }
        pt[10] = pt[0];
        if (on) {
            const SDL_FPoint c = draw.place_pt(cx, cy);
            std::vector<SDL_Vertex> v;
            for (int k = 0; k < 10; ++k) {
                for (const SDL_FPoint& q : {c, pt[k], pt[k + 1]}) v.push_back({q, {0.93f, 0.72f, 0.12f, 1}, {0, 0}});
            }
            SDL_RenderGeometry(ren, nullptr, v.data(), int(v.size()), nullptr, 0);
        }
        SDL_SetRenderDrawColor(ren, 60, 45, 20, 255);
        SDL_RenderLines(ren, pt, 11);
    };
    // Enhanced Catalog helpers: a Find box under the book (type to list matching parts from every tab) and
    // Order Missing, which buys every part the current job still needs that isn't on the car or in the bin.
    bool find_typing = false;
    const SDL_FRect find_rect{210, 452, 150, 18}, order_rect{372, 452, 120, 18};
    const SDL_FRect inspect_rect{516, 442, 117, 24};  // Enhanced auction: under Skip Car
    const SDL_FRect forsale_rect{240, 452, 160, 20};  // Enhanced car lot: under the four boxes
    const SDL_FRect lotlist_rect{420, 452, 110, 20};  // Updated car lot: the Lot List (L3), right of For Sale
    const SDL_FRect lotphoto_rect{110, 452, 110, 20};  // and Photo (L10), left of it
    const SDL_FRect hitch_rect{540, 452, 90, 20};      // H1: Hitch Up / Unhitch, right of the Lot List (Enhanced)
    const SDL_FRect ty_toggle_rect{6, 452, 98, 20};  // Enhanced: Truck Yard (on the car lot) / Car Lot (in the yard), bottom left
    size_t hitch_next = 0;                              // H1: the next lot car Hitch Up tries first (cycles)
    bool lot_list_open = false;
    bool haul_map_open = false;          // G2 hauling road map card (haulmap.h)
    SDL_Texture* haul_map_tex = nullptr;  // its paper, made once
    bool lot_photo_wanted = false;
    int lot_list_scroll = 0;
    std::vector<gh::LotListRow> lot_rows;
    std::map<int, gh::CarDef> lot_list_defs;  // by car id, for the list's condition and worth
    std::vector<int> order_list;
    auto order_missing_list = [&]() -> std::vector<int> {
        gh::Mechanic* m = mech();
        const gh::Job* j = m ? job_by_id(m->job) : nullptr;
        if (!j || !car_state || !car_is_workshop) return {};
        return gh::parts_to_order(*j, *car_state, shop.bin);
    };
    auto ask_order_missing = [&]() {
        order_list = order_missing_list();
        if (order_list.empty()) {
            dlg = gh::Dialog::message(gh::Dialog::Style::game, "Order Missing", "You have every part this job needs.");
            return;
        }
        float total = 0;
        for (int id : order_list) if (const gh::PartDef* d = car_def.part(id)) total += float(int(gh::Catalog::price(*d)));
        dlg = gh::Dialog::confirm(gh::Dialog::Style::game, "Order Missing", "The " + std::to_string(order_list.size()) +
                                  " parts this job still needs cost $" + money(total) + ". Do you want to buy them?", "ordermissing");
    };
    auto order_answer = [&](const std::string& purpose, const std::string& button) {
        if (purpose != "ordermissing" || button != "yes" || !car_state) return;
        float total = 0;
        for (int id : order_list) if (const gh::PartDef* d = car_def.part(id)) total += float(int(gh::Catalog::price(*d)));
        if (!spend(total)) return;
        for (int id : order_list) shop.bin.push_back({id, 3, true, SDL_randf() * 0.2f - 0.1f, 0});
        if (gh::Mechanic* m = mech()) {
            gh::add_stat(*m, "parts_bought", double(order_list.size()));
            gh::add_stat(*m, "spent_parts", int(total));
        }
        shop.scroll(int(shop.bin.size()));
        sounds.play("sound/Sound16/misc/cashreg.wav");
        shop.status = "Bought " + std::to_string(order_list.size()) + " parts";
        order_list.clear();
        save_mech();
    };
    // Jobs.
    int job_hint = 0;  // next hint the Job Help tab shows
    auto job_image = [&](const gh::Job& j, int phase_image) {
        std::string im = phase_image >= 0 && phase_image < int(j.images.size()) ? j.images[size_t(phase_image)] : std::string();
        if (settings.updated() && !im.empty()) {  // Enhanced: the painted portrait of that old customer (storyfaces.h)
            std::string p = gh::painted_for_person(j.person, im, [&](const std::string& f) { return pack.exists(f); }, j.person_mood);
            if (p.empty()) p = gh::painted_for_old(im, [&](const std::string& f) { return pack.exists(f); });
            if (!p.empty()) im = std::move(p);
        }
        return im;
    };
    auto request_image = [&](const gh::Job& j) {
        for (const auto& p : j.phases) if (p.type == 0) return job_image(j, p.image);
        return std::string();
    };
    auto job_fee = [&](const gh::Job& j) { return gh::story_fee(j, settings.updated(), settings.updated() && mech() && mech()->owner); };
    auto talk_on = [&] { return settings.updated() && !talk_lib.cats.empty(); };
    auto job_caption = [&](const gh::Job& j) {  // Enhanced: the customer's name under their face
        if (!talk_on()) return std::string();
        if (j.talk.is_object() && j.talk.contains("caption")) return j.talk.value("caption", std::string());  // a party regular back (N11)
        std::string id = j.talk.is_object() ? j.talk.value("person", std::string()) : std::string();
        if (id.empty() && !j.person.empty() && pack.exists("faces/people/" + j.person + "/neutral.jpg")) id = j.person;
        if (id.empty()) {  // a story job: the person its old picture shows (storyfaces.h)
            for (const auto& im : j.images)
                if (const gh::OldFace f = gh::old_face(im); !f.id.empty()) { id = f.id; break; }
            if (!id.empty() && !pack.exists("faces/people/" + id + "/neutral.jpg")) id.clear();
        }
        const gh::talk::Person* p = talk_lib.person(id);
        return p ? (!p->name.empty() ? p->name : p->call) : std::string();
    };
    auto talk_rnd = [] { return SDL_randf(); };
    // What the talk needs to know about the shop and the vehicle (Enhanced).
    auto talk_input = [&](const gh::CarInfo* ci, const gh::CarDef* def) {
        gh::talk::DressInput in;
        gh::Mechanic* m = mech();
        in.car = ci;
        if (ci) in.kind_id = gh::kind_key(*ci);
        in.noun = def ? gh::kind_profile(*def).noun : gh::kind_profile(in.kind_id).noun;
        in.skill = m ? m->skill : 0;
        if (m) {
            in.player = m->name;
            for (const gh::OwnedCar* oc : m->lot_cars())
                if (const gh::CarInfo* li = gh::find_car(car_infos, oc->car_id)) in.lot.push_back(gh::talk::short_car_name(li->name, li->id));
        }
        in.when = gh::talk::When::now();
        in.def = def;
        in.pack = &pack;
        in.value_of = [&](int id) {
            const gh::CarInfo* vi = gh::find_car(car_infos, id);
            gh::CarDef vd;
            std::string err;
            if (!vi || !gh::load_cardef(pack_for(vi->folder), vi->folder, vd, err) || vd.parts.empty()) return 1500.0f;
            gh::Auto a(vd);
            a.fill_stock(2);
            return gh::car_value(a);
        };
        return in;
    };
    // Enhanced: the job's extra rules (paint, budget, tabs) on a line under the request.
    auto with_rules = [&](const gh::Job& j, const std::string& raw) {
        if (!settings.updated()) return raw;
        const std::string text = gh::american_spelling(raw);
        std::string r = gh::job_rules(j);
        if (!j.extras.empty()) {
            const gh::CarInfo* info = gh::find_car(car_infos, j.car_id);
            gh::CarDef def;
            std::string err;
            if (info && gh::load_cardef(pack_for(info->folder), info->folder, def, err))
                r += (r.empty() ? "" : " ") + gh::extras_list(j, def, decal_defs);
        }
        if (const gh::CarInfo* info = gh::find_car(car_infos, j.car_id); info && settings.updated())
            r = gh::with_noun(r, gh::kind_profile(gh::kind_key(*info)));
        return r.empty() ? text : text + "\n\n" + r;
    };
    bool budget_warned = false;
    // Reward cars (Enhanced): a car for the lot, in random condition and always stock. Returns its name, or ""
    // when the lot is full or the car can't be read.
    auto give_reward_car = [&](int car_id, const std::function<void(gh::Auto&, gh::OwnedCar&)>& shape = {}) -> std::string {
        gh::Mechanic* m = mech();
        const gh::CarInfo* info = gh::find_car(car_infos, car_id);
        if (!m || !info || m->own_car_count() >= m->lot_size(settings.updated())) return {};
        gh::CarDef def;
        std::string err;
        if (!gh::load_cardef(pack_for(info->folder), info->folder, def, err) || def.parts.empty()) return {};
        gh::Auto a(def);
        gh::reward_condition(a, [] { return SDL_randf(); });
        gh::OwnedCar c;
        c.car_id = car_id;
        c.paint = paint_colors.empty() ? 0 : int(gh::pick_arrival_paint(settings.updated() && (gh::offroad_vehicle(*info) || gh::tractor_vehicle(*info)) ? def.factory_colors : std::vector<int>{}, std::min(paint_colors.size(), gh::kChartColors), SDL_randf(), SDL_randf()));
        c.career_num = ++m->last_car_num;
        ++m->career_cars;
        if (shape) shape(a, c);
        for (const auto& f : a.fitted()) c.parts.push_back({f.id, car_id, f.condition, f.wiggle, true, 0});
        c.kit = gh::has_kit(def);
        c.worn = gh::worn_for_condition(a);  // the paint looks as tired as the car
        m->cars.push_back(c);
        log_start(*m, m->cars.back(), "Came to you as a reward.");
        m->jobs_since_car = 0;
        ++m->reward_cars;
        return def.name.empty() ? info->name : def.name;
    };
    float pending_fee = 0;  // a random customer's fee while they offer a car instead
    std::optional<gh::trades::Offer> trade_offer;  // Enhanced trades: a random customer's part instead of some of the fee
    gh::talk::TradeLines trade_said;
    std::map<int, gh::CarDef> trade_defs;  // car models a trade's part may be for, loaded as needed
    auto trade_def = [&](int car_id) -> const gh::CarDef* {
        if (auto it = trade_defs.find(car_id); it != trade_defs.end()) return &it->second;
        const gh::CarInfo* ci = gh::find_car(car_infos, car_id);
        if (!ci) return nullptr;
        gh::CarDef d;
        std::string err;
        if (!gh::load_cardef(pack_for(ci->folder), ci->folder, d, err)) return nullptr;
        return &trade_defs.emplace(car_id, std::move(d)).first->second;
    };
    // What a customer might bring to trade (T2, K1-K5): parts for the player's vehicles and a handful of any others,
    // trade-only colors not had yet, the catalog's decal packs.
    auto trade_goods = [&](const gh::Mechanic& m) {
        gh::trades::Goods goods;
        std::set<int> owned;
        for (const auto& oc : m.cars) if (!oc.job_car) owned.insert(oc.car_id);
        std::vector<const gh::CarInfo*> others;
        for (const auto& ci : car_infos)
            if (ci.id != gh::kSantaCarId && !owned.count(ci.id)) others.push_back(&ci);
        for (int id : owned)
            if (const gh::CarDef* d = trade_def(id)) goods.cars.push_back({id, d, true});
        for (int k = 0; k < 6 && !others.empty(); ++k) {
            const size_t at = std::min(others.size() - 1, size_t(SDL_randf() * float(others.size())));
            if (const gh::CarDef* d = trade_def(others[at]->id)) goods.cars.push_back({others[at]->id, d, false});
            others.erase(others.begin() + long(at));
        }
        goods.skill = m.skill;
        if (const char* t = std::getenv("GH_TRADE")) goods.only = t;
        for (const auto& e : gh::extra_paints())  // K5: trade-only colors not had yet, never twice
            if (std::string(e.source) == "trade" && std::find(m.paints.begin(), m.paints.end(), std::string(e.key)) == m.paints.end())
                goods.paints.push_back({e.key, e.name});
        for (const auto& d : gh::decals_on_sale(decal_defs, m.unlocks, true))  // K4: packs the catalog sells
            goods.decals.push_back({d.id, d.name, d.price, d.copies});
        return goods;
    };
    auto trade_fits_room = [&](const gh::Mechanic& m, const gh::trades::Offer& o) {  // T5
        return o.bin_parts() == 0 || gh::trades::bin_has_room(m, o.car_id, o.bin_parts());
    };
    std::optional<gh::trades::Offer> haggle_trade;  // X2: a haggler's part on top of the lower price
    std::optional<gh::trades::Chassis> chassis_offer;  // C1: a regular's junked rolling chassis instead of the fee
    std::string chassis_took;
    // Puts the customer's car on the floor as they bring it in (own car, if any, goes to the lot).
    auto start_job = [&](const gh::Job& j, bool restart) {
        gh::Mechanic* m = mech();
        if (!m) return;
        if (restart) {
            m->cash = m->job_start_cash;
        } else {
            m->job_start_cash = m->cash;
        }
        m->cars.erase(std::remove_if(m->cars.begin(), m->cars.end(), [](const gh::OwnedCar& c) { return c.job_car && c.parked_bay < 0; }),
                      m->cars.end());
        for (auto& c : m->cars) c.in_workshop = false;
        const gh::CarInfo* info = gh::find_car(car_infos, j.car_id);
        gh::CarDef def;
        std::string err;
        if (!info || !gh::load_cardef(pack_for(info->folder), info->folder, def, err)) return;
        gh::Auto a(def);
        gh::setup_job_car(j, a);
        if (settings.updated()) gh::extras_setup(j, a);  // parts the customer wants taken off
        gh::OwnedCar c;
        c.car_id = j.car_id;
        c.in_workshop = true;
        c.job_car = true;
        c.paint = paint_colors.empty() ? 0 : int(gh::pick_arrival_paint(settings.updated() && (gh::offroad_vehicle(*info) || gh::tractor_vehicle(*info)) ? def.factory_colors : std::vector<int>{}, std::min(paint_colors.size(), gh::kChartColors), SDL_randf(), SDL_randf()));
        if (settings.updated()) c.worn = j.arrive_worn;  // barn finds come in weathered or rusty
        for (const auto& f : a.fitted()) c.parts.push_back({f.id, j.car_id, f.condition, f.wiggle, true, 0});
        c.kit = gh::has_kit(def);
        m->cars.push_back(c);
        auto& bank = m->bank(j.car_id);
        if (restart) bank.bin = m->job_start_bin;
        else m->job_start_bin = bank.bin;
        if (j.id == gh::kRandomJobId) {
            gh::Job copy = j;  // j may be the offer itself
            if (restart) gh::diag::reset(copy);  // a diagnose job's hunt starts over too
            if (copy.talk.is_object()) copy.talk["paint_in"] = c.paint;  // what the customer notices at pickup
            m->random_job = gh::job_to_json(copy);
            random_job = std::move(copy);
            job_offer.reset();
        }
        { std::error_code ec; std::filesystem::remove(gh::u8path(paint_path(c)), ec); std::filesystem::remove(gh::u8path(paint_path(c) + ".finish.png"), ec); }  // the customer's own paint, not the last one's
        m->job = j.id;
        m->job_paint = -1;
        m->job_worn = -1;
        m->job_finish = m->job_style = -1;
        m->job_decals.clear();
        m->job_start_time = m->work_time;
        budget_warned = false;
        job_hint = 0;
        save_mech_raw();
        show_mech_car();
        if (car_gpu) place_car();
    };
    // Done when every requirement is met and nothing on the car is left loose.
    // Music (0x45c9a5): loop1 on the sign-in screen, loop4 in the credits, loop2 while loading; quiet in the
    // workshop and everywhere reached from it. Victory jingles take turns (0x45c933).
    int victory_count = 0;
    auto victory_jingle = [&]() -> std::string {
        return (victory_count++ & 1) ? "sound/Sound16/music/victory3.wav" : "sound/Sound16/music/victory2.wav";
    };
    // Job done (0x44f141): the Complete tab, the victory jingle, then the finished car turns on its own for three
    // seconds (0x44f2fa: 1.2566 rad/s, input ignored) before the Job Complete box; the car leaves when that's closed.
    Uint64 job_showcase_until = 0, job_showcase_last = 0;
    bool view_was_on = false;           // remember-the-view: the workshop car was showing last frame
    const gh::OwnedCar* view_car = nullptr;
    bool job_car_leaving = false;
    // Enhanced (N10): once the Job Complete boxes are closed the bay door rolls up, the finished car starts and
    // drives out into the daylight. A click or a key skips it.
    // Three send-offs, one picked at random each time (variety): 0 honk-honk hop (a bounce on the springs, the
    // lights flash, two beeps, then it zips out), 1 peel-out (a rev, it squats back, a chirp and away fast),
    // 2 proud roll (a slow roll out while the camera circles from the side round to behind).
    constexpr Uint64 kDoorMs = 1100;
    struct DriveStyle { Uint64 roll_from, total; float yaw0, yaw1, pitch, closer; };
    static constexpr DriveStyle kDriveStyles[3] = {{2300, 4700, 0.62f, 0.50f, 0.44f, 1.0f},
                                                   {1700, 3500, 0.10f, 0.10f, 0.13f, 1.0f},
                                                   {1300, 5600, 1.20f, 0.45f, 0.34f, 1.0f}};
    int drive_style = 0;
    Uint64 drive_out_at = 0;
    bool drive_out_skip = false;
    std::map<std::string, gh::Mat4> bay_xf;  // the rolling door
    float drive_cam_from[4] = {0, 0, 0, 0};  // yaw, pitch, distance, field of view
    float drive_dist_now = 0;
    gh::Vec3 drive_target_from;  // the view before the drive-out (yaw, pitch, distance), given back after
    std::map<std::string, gh::Mat4> drive_xf;
    std::map<std::string, std::array<float, 4>> drive_tints;  // lights flashing  // the wheels turning as it rolls out
    // Each running-gear part of a wheel (tire, rim, hubcap, lugs) and the center of the tire it belongs to.
    auto drive_wheels = [&](float& radius) {
        std::vector<std::pair<std::string, gh::Vec3>> out;
        struct Tire { gh::Vec3 c; float r; };
        std::vector<Tire> tires;
        auto lower = [](std::string n) { for (auto& ch : n) ch = char(std::tolower((unsigned char)ch)); return n; };
        auto bounds = [&](const gh::DrawPart& p, gh::Vec3& lo, gh::Vec3& hi) {
            lo = {1e30f, 1e30f, 1e30f}; hi = {-1e30f, -1e30f, -1e30f};
            for (uint32_t i = p.first; i < p.first + p.count && i < car.vertices.size(); ++i) {
                const float* v = car.vertices[i].pos;
                lo = {std::min(lo.x, v[0]), std::min(lo.y, v[1]), std::min(lo.z, v[2])};
                hi = {std::max(hi.x, v[0]), std::max(hi.y, v[1]), std::max(hi.z, v[2])};
            }
            return lo.x <= hi.x;
        };
        for (const auto& p : car.parts) {
            const std::string n = lower(p.node);
            gh::Vec3 lo, hi;
            if (!n.empty() && n[0] == '^' && (n.find("tyre") != std::string::npos || n.find("tire") != std::string::npos) && bounds(p, lo, hi))
                tires.push_back({(lo + hi) * 0.5f, (hi.y - lo.y) * 0.5f});
        }
        radius = 0;
        for (const auto& t : tires) radius = std::max(radius, t.r);
        if (tires.empty()) return out;
        for (const auto& p : car.parts) {
            const std::string n = lower(p.node);
            if (n.empty() || n[0] != '^') continue;
            if (n.find("tyre") == std::string::npos && n.find("tire") == std::string::npos && n.find("rim") == std::string::npos &&
                n.find("wheel") == std::string::npos && n.find("hubcap") == std::string::npos && n.find("lug") == std::string::npos &&
                n.find("spinner") == std::string::npos && n.find("whitewall") == std::string::npos)
                continue;
            gh::Vec3 lo, hi;
            if (!bounds(p, lo, hi)) continue;
            const gh::Vec3 c = (lo + hi) * 0.5f;
            const Tire* best = nullptr;
            float bd = 1e30f;
            for (const auto& t : tires) {
                const float d = (t.c.x - c.x) * (t.c.x - c.x) + (t.c.z - c.z) * (t.c.z - c.z) + (t.c.y - c.y) * (t.c.y - c.y);
                if (d < bd) { bd = d; best = &t; }
            }
            if (best && bd < best->r * best->r * 1.5f) out.push_back({p.node, best->c});
        }
        return out;
    };
    std::vector<std::pair<std::string, gh::Vec3>> drive_wheel_parts;
    float drive_wheel_r = 0;
    const char* drive_out_test = std::getenv("GH_TEST_DRIVE_OUT");  // test switch: hold the drive-out at this many ms
    auto drive_elapsed = [&]() -> Uint64 {
        return drive_out_test ? Uint64(std::max(0, std::atoi(drive_out_test))) : SDL_GetTicks() - drive_out_at;
    };
    // How far the car has rolled toward the door (units) and its body's bounce or squat, for the send-off now.
    auto drive_pose = [&](float far, gh::Mat4& body) {
        const DriveStyle& ds = kDriveStyles[drive_style];
        const float ms = float(drive_elapsed());
        const float t = std::clamp((ms - float(ds.roll_from)) / float(ds.total - ds.roll_from), 0.0f, 1.0f);
        body = gh::Mat4{};
        const float len = car.max.x - car.min.x, h = car.max.y - car.min.y;
        if (drive_style == 0) {  // two hops on the springs while it beeps, then it zips out
            const float k = (ms - 1150.0f) / 900.0f;
            if (k > 0 && k < 1) body = gh::translate({0, std::abs(std::sin(k * 6.2831853f)) * h * 0.05f * (1 - k), 0});
            return far * t * t;
        }
        if (drive_style == 1) {  // revs: squats back on its rear wheels, then launches
            const float k = (ms - (float(ds.roll_from) - 500.0f)) / 900.0f;
            if (k > 0 && k < 1) {
                const float a = -0.035f * std::sin(k * 3.14159f);  // nose up (front is -x)
                const gh::Vec3 pivot{car.max.x - len * 0.2f, car.min.y, 0};
                body = gh::translate(pivot) * gh::rotate({0, 0, 1}, a) * gh::translate(pivot * -1.0f);
            }
            return far * std::pow(t, 1.6f);
        }
        return far * t * t * (3 - 2 * t);  // a slow, proud roll
    };
    auto check_job = [&]() {
        gh::Mechanic* m = mech();
        const gh::Job* j = m ? job_by_id(m->job) : nullptr;
        if (job_showcase_until || job_car_leaving) return;
        if (!j || !car_state || car_def.id != j->car_id || !gh::job_done(*j, *car_state)) return;
        for (const auto& f : car_state->fitted())
            if (!gh::Workshop::bolted_in(*car_state, f) && !car_def.part(f.id)->bolts.empty()) return;
        if (settings.updated() && j->paint >= 0 && m->job_paint != j->paint) return;  // paint job: not yet
        if (settings.updated() && !gh::extras_done(*j, *car_state, *m)) return;      // extras still to do
        if (settings.updated() && gh::over_budget(*j, m->job_start_cash - m->cash)) {
            if (!budget_warned) {
                budget_warned = true;
                show(gh::Dialog::message(gh::Dialog::Style::game, "Over Budget",
                     "The car looks great, but I said $" + money(j->budget) + " and you've gone over. I'm not paying for that. "
                     "You'll have to RESTART the job from the Job Help box."));
            }
            return;
        }
        set_tab(0);
        sounds.music(victory_jingle(), false);
        job_showcase_until = SDL_GetTicks() + 3000;
        job_showcase_last = SDL_GetTicks();
    };
    auto finish_job = [&]() {
        gh::Mechanic* m = mech();
        const gh::Job* j = m ? job_by_id(m->job) : nullptr;
        if (!j) return;
        float fee = job_fee(*j);
        float job_supplies = 0;  // economy X2, taken from the fee below
        const bool random = j->id == gh::kRandomJobId;
        if (j->id != gh::kRandomJobId) m->set_job_done(j->id);
        gh::count_job(*m, random, SDL_randf(), j->special);
        if (settings.updated()) {  // achievements: extras, deadline, the car it was
            const gh::CarInfo* ji = gh::find_car(car_infos, j->car_id);
            gh::note_job_paid(*m, *j, car_is_workshop && car_state ? car_state.get() : nullptr, m->work_time - m->job_start_time,
                              ji ? ji->folder : std::string());
            if (gh::ranks::is_test(*j))  // R3: the rank test's verdict, before the rank-up box
                show(gh::Dialog::message(gh::Dialog::Style::game, "Rank Test",
                     gh::ranks::test_result(*m, *j, m->work_time - m->job_start_time, gh::job_timers() != gh::JobTimers::off)));
        }
        // Enhanced customer talk: what they say and the face they make as the car leaves, a tip or a short payment.
        std::string talk_thanks, talk_image, talk_note, reward_note, talk_mood;
        if (talk_on() && random && j->talk.is_object() && !gh::econ::is_comeback(*j) && !gh::ranks::is_test(*j)) {
            auto st = gh::talk::State::from_json(m->talk);
            const gh::CarInfo* ji = gh::find_car(car_infos, j->car_id);
            const bool here = car_state && car_def.id == j->car_id;
            auto in = talk_input(ji, here ? &car_def : nullptr);
            gh::talk::Pickup p;
            p.seconds = m->work_time - m->job_start_time;
            p.paint_in = j->talk.value("paint_in", -1);
            p.paint_out = m->job_paint >= 0 ? m->job_paint : p.paint_in;
            p.worn_in = j->arrive_worn;
            p.worn_out = m->job_worn >= 0 ? m->job_worn : p.worn_in;
            if (here) {  // custom parts nobody asked for (D6)
                std::vector<int> asked = j->has;
                for (const auto& e : j->extras) {
                    if (e.kind == gh::Job::Extra::upgrade) asked.push_back(e.a);
                    asked.insert(asked.end(), e.parts.begin(), e.parts.end());
                }
                for (const auto& f : car_state->fitted())
                    if (const gh::PartDef* d = car_def.part(f.id); d && d->custom && std::find(asked.begin(), asked.end(), f.id) == asked.end()) {
                        if (!gh::talk::holiday_part_theme(d->name).empty()) p.holiday_part = d->name;  // T2: they spot it
                        else ++p.upgrades;
                    }
            }
            int decal_asks = 0;
            for (const auto& e : j->extras) decal_asks += e.kind == gh::Job::Extra::decal;
            p.decals = std::max(0, int(m->job_decals.size()) - decal_asks);
            if (p.decals > 0)
                for (const auto& jd : m->job_decals)
                    for (const auto& dd : decal_defs)
                        if (dd.id == jd[0] && dd.section == "holiday") p.holiday_decal = dd.name;
            const auto res = gh::talk::pickup(talk_lib, st, *j, p, in, talk_rnd);
            fee = std::round(fee * res.fee_factor);
            talk_thanks = res.text;
            std::string face = res.mood;
            std::string diag_note;
            if (gh::diag::is_diag(*j)) {  // a diagnose job: how the hunt went, and the diagnosis pay it cost
                const auto dr = gh::diag::result(*j);
                if (const std::string dl = gh::diag::pickup_line(*j, talk_lib, st, in, talk_rnd); !dl.empty()) talk_thanks = dl;
                if (dr.grade == "fumble") face = "unimpressed";
                else if (dr.grade == "spot_on" && !gh::talk::positive_mood(face)) face = "happy";
                if (dr.cut > 0) {
                    fee = std::max(0.0f, fee - dr.cut);
                    diag_note = "$" + money(dr.cut) + " less for the " + std::to_string(dr.wrong) + " parts pulled that weren't it.";
                }
                gh::add_stat(*m, "diag_jobs");
                if (dr.grade == "spot_on") gh::add_stat(*m, "diag_spot_on");
                if (j->diag.contains("chain") && !j->diag.value("comeback", false)) {  // a chain reaction: the cause found, or they'll be back
                    if (here && gh::diag::root_fixed(*j, *car_state)) {
                        const float rb = j->diag.value("root_bonus", 0.0f);
                        fee += rb;
                        diag_note += std::string(diag_note.empty() ? "" : "\n") + "$" + money(rb) + " more for finding what caused it.";
                        if (const std::string rl = gh::talk::say(talk_lib, st, "diag_root", gh::talk::job_ctx(talk_lib, *j, in), talk_rnd); !rl.empty())
                            talk_thanks += " " + rl;
                        gh::add_stat(*m, "diag_root");
                    } else if (auto back = gh::diag::comeback(*j, talk_lib, st, in, talk_rnd)) {
                        m->diag_comeback = {{"wait", 2 + int(SDL_randf() * 3.0f)}, {"job", gh::job_to_json(*back)}};
                    }
                }
                if (j->diag.value("comeback", false) && here && gh::diag::root_fixed(*j, *car_state)) gh::add_stat(*m, "diag_comebacks_fixed");
                // badges: not fooled by a misleading symptom, jobs in a row with nobody coming back
                if (j->diag.contains("mis") && dr.cut == 0) gh::add_stat(*m, "diag_not_fooled");
                if (m->diag_comeback.is_object() || j->diag.value("comeback", false)) m->stats["diag_streak"] = 0;
                else { gh::add_stat(*m, "diag_streak"); gh::best_stat(*m, "diag_best_streak", gh::stat(*m, "diag_streak")); }
                const gh::Auto* dcar = here ? car_state.get() : nullptr;
                if (gh::diag::sherlock(*j, p.seconds, dcar)) m->stats["diag_sherlock"] = 1;
                if (gh::diag::hard_solve(*j, p.seconds, dcar)) {  // a hard one cracked: a rare chance at something special
                    gh::add_stat(*m, "diag_hard");
                    const auto rw = gh::diag::hard_reward(*j, m->unlocks, m->paints, m->titles, SDL_randf(), SDL_randf());
                    auto add_line = [&](const std::string& l) { reward_note += std::string(reward_note.empty() ? "" : "\n") + l; };
                    if (rw.kind == "tip") { fee += rw.cash; add_line("They were so impressed they added $" + money(rw.cash) + "."); }
                    else if (rw.kind == "title") {  // titles are never taken away: say whether it's the one on show now
                        gh::earn_title(*m, rw.key, "A rare reward for cracking a hard diagnose job", gh::date_today());
                        add_line("You've earned the rare title \"" + rw.key + "\"." +
                                 (gh::title_on_show(*m) == rw.key ? " It's on your sign-in now; pick any title in Garage Records."
                                                                  : " Pick it in Garage Records to wear it."));
                    }
                    else if (rw.kind == "paint") {
                        m->paints.push_back(rw.key);
                        add_line("New color on the paint chart: " + gh::paint_name(size_t(gh::extra_paint_index(rw.key))) + ".");
                    } else if (rw.kind == "decal") {
                        m->unlocks.push_back(rw.key);
                        m->new_unlocks.push_back(rw.key);
                        for (const auto& dd : decal_defs) if (dd.unlock == rw.key) gh::add_decals(m->decals, dd.id, dd.copies);
                        add_line("They left you a pack of Shop Doctor stickers. They're in the decal catalog.");
                    } else if (rw.kind == "car" && m->own_car_count() < m->lot_size(true)) {
                        const int id = gh::pick_reward_car(car_infos, *m, SDL_randf(), SDL_randf());
                        if (const std::string car = id >= 0 ? give_reward_car(id) : std::string(); !car.empty())
                            add_line("They insisted you take their old " + car + ". It's parked in your Car Lot.");
                    }
                }
            }
            talk_mood = face;
            if (const gh::talk::Person* who = talk_lib.person(gh::talk::job_person(*j))) talk_image = gh::talk::portrait(*who, face, pack);
            talk_note = res.note;
            if (!diag_note.empty()) talk_note += std::string(talk_note.empty() ? "" : "\n") + diag_note;
            if (gh::earn_title(*m, res.title, "", gh::date_today()))
                reward_note = "You've earned the title \"" + res.title + "\".";
            // achievements (D15)
            if (res.turned_around) gh::add_stat(*m, "turned_around");
            if (gh::talk::job_flag(*j, "rush") && gh::extras_tip(*j, p.seconds) > 0 && gh::job_timers() == gh::JobTimers::normal) gh::add_stat(*m, "rush_on_time");
            if (j->talk.value("referred", false)) gh::add_stat(*m, "referrals");
            if (!j->talk.value("visitor", std::string()).empty() && j->talk.value("visitor", std::string()) != "legend") gh::add_stat(*m, "holiday_jobs");
            // holidays (holiday picks K1, K2): a job on each holiday counts for Every Holiday; a holiday's visitor, or the
            // first December Sleigh job, puts that holiday's colors on the paint chart
            if (const std::string today = in.when.holiday(); !today.empty()) gh::add_stat(*m, "holiday:" + today);
            std::string paint_for = j->talk.value("visitor", std::string());
            if (j->car_id == gh::kSantaCarId && in.when.month == 12) paint_for = "christmas";
            for (const auto& key : gh::holiday_paints(paint_for)) {
                if (std::find(m->paints.begin(), m->paints.end(), key) != m->paints.end()) continue;
                m->paints.push_back(key);
                const int idx = gh::extra_paint_index(key);
                reward_note += std::string(reward_note.empty() ? "" : "\n") + "New color on the paint chart: " + gh::paint_name(size_t(idx)) + ".";
            }
            int met = 0, everyone = 0, most = 0;
            for (const auto& [id, l] : st.people) { met += l.jobs > 0; most = std::max(most, l.jobs); }
            for (const auto& pp : talk_lib.cast) everyone += pp.walks_in();
            gh::best_stat(*m, "people_met", met);
            gh::best_stat(*m, "best_regular", most);
            if (everyone > 0 && met >= everyone) m->stats["met_everyone"] = 1;
            m->talk = st.to_json();
        }
        // Enhanced secret (naughty.h): very rarely, Santa comes for the Sleigh in the small hours and doesn't pay.
        std::string santa_caption;
        bool santa_took_it = false;
        if (settings.updated() && random) {
            const std::time_t now = std::time(nullptr);
            const std::tm lt = *std::localtime(&now);
            if (gh::naughty::takes_it(*m, j->car_id, lt.tm_mon + 1, lt.tm_hour, SDL_randf())) {
                santa_took_it = true;
                fee = 0;
                talk_thanks = gh::naughty::tab_note(SDL_randf());
                talk_note = "No payment. Just sleigh tracks in the snow.";
                if (const gh::talk::Person* who = talk_lib.person("santa")) {
                    talk_image = gh::talk::portrait(*who, "smug", pack);
                    santa_caption = who->name;
                }
                gh::naughty::mark_taken(*m);
            }
        }
        // Enhanced rewards: a story payoff's title and bonus (or a car instead of the bonus), or a random
        // customer short on cash offering a car instead of the fee.
        int offer_car = -1;
        if (settings.updated() && !random) {
            if (!j->reward_title.empty()) {
                gh::earn_title(*m, j->reward_title, gh::story_title_how(j->id), gh::date_today());
                reward_note = "You've earned the title \"" + j->reward_title + "\".";
            }
            std::string car;
            if (!j->reward_vehicle.empty()) {  // Chapter 3: this bike, always (when the lot has room)
                for (const auto& ci : car_infos)
                    if (ci.folder == j->reward_vehicle) car = give_reward_car(ci.id);
            } else if (gh::story_car_due(*m, *j, SDL_randf())) {
                int id = gh::pick_reward_car(car_infos, *m, SDL_randf(), SDL_randf());
                car = id >= 0 ? give_reward_car(id) : std::string();
                if (!car.empty()) ++m->story_cars;
            }
            bool gained = false;  // the note goes with the first time something is unlocked
            if (!j->reward_unlock.empty() &&
                std::find(m->unlocks.begin(), m->unlocks.end(), j->reward_unlock) == m->unlocks.end()) {
                m->unlocks.push_back(j->reward_unlock);
                if (j->reward_unlock.rfind("decal:", 0) == 0) m->new_unlocks.push_back(j->reward_unlock);
                for (const auto& d : decal_defs)  // an unlocked decal comes with one free pack
                    if (d.unlock == j->reward_unlock) gh::add_decals(m->decals, d.id, d.copies);
                gained = true;
            }
            if (!j->reward_paint.empty() &&
                std::find(m->paints.begin(), m->paints.end(), j->reward_paint) == m->paints.end()) {
                m->paints.push_back(j->reward_paint);
                gained = true;
            }
            if (gained && !j->reward_note.empty()) reward_note += std::string(reward_note.empty() ? "" : "\n") + j->reward_note;
            if (!car.empty() && !j->reward_vehicle.empty())  // Chapter 3: the bike comes on top of the bonus
                reward_note += std::string(reward_note.empty() ? "" : "\n") + "They've also left you a " + car + ". It's parked in your Car Lot.";
            else if (!car.empty()) reward_note += std::string(reward_note.empty() ? "" : "\n") + "Instead of a bonus, they've left you a " + car + ". It's parked in your Car Lot.";
            if ((car.empty() || !j->reward_vehicle.empty()) && j->reward_bonus > 0) {
                m->cash += j->reward_bonus;
                gh::add_stat(*m, "earned", j->reward_bonus);
                gh::econ::book(*m, gh::econ::line::tips, j->reward_bonus);
                reward_note += std::string(reward_note.empty() ? "" : "\n") + "Bonus: $" + money(j->reward_bonus) + ".";
            }
        }
        if (settings.updated() && random && !santa_took_it && m->own_car_count() < m->lot_size(true) && gh::random_car_due(*m, SDL_randf()))
            offer_car = gh::pick_reward_car(car_infos, *m, SDL_randf(), SDL_randf());
        // Enhanced trades (T1): now and then, cash or a used part (and some cash). Random jobs only (R1), Enhanced (R2).
        trade_offer.reset();
        chassis_offer.reset();
        if (talk_on() && random && !santa_took_it && offer_car < 0 && j->talk.is_object() && !gh::econ::is_comeback(*j) &&
            m->own_car_count() < m->lot_size(true)) {  // C1/C2: a regular's rare chassis, earned, needs a lot space
            auto st = gh::talk::State::from_json(m->talk);
            const bool force = std::getenv("GH_CHASSIS") != nullptr;  // tests and screenshots
            if (force || (gh::trades::chassis_earned(m->skill, gh::talk::regular_jobs(st, *j), st.counter, st.last_chassis) &&
                          SDL_randf() < gh::trades::kChassisChance)) {
                std::vector<gh::trades::Chassis> options;  // C3: the pricier vehicles among a handful (the rare list later)
                std::vector<const gh::CarInfo*> pool;
                const float kr = SDL_randf();  // mostly cars; now and then a bike, a rig or a motorhome (no trailers or campers)
                const std::string want = kr < 0.6f ? "car" : kr < 0.75f ? "bike" : kr < 0.9f ? "rig" : "rv";
                for (int pass = 0; pass < 2 && pool.empty(); ++pass)
                    for (const auto& ci : car_infos) {
                        const std::string k = gh::kind_key(ci);
                        if (ci.id != gh::kSantaCarId && !gh::offroad_vehicle(ci) && (k == want || (pass == 1 && k == "car")))
                            pool.push_back(&ci);
                    }
                for (int k = 0; k < 24 && !pool.empty(); ++k) {
                    const size_t at = std::min(pool.size() - 1, size_t(SDL_randf() * float(pool.size())));
                    if (const gh::CarDef* d = trade_def(pool[at]->id); d && !d->parts.empty()) {
                        std::vector<int> stock;
                        gh::Auto full(*d);
                        full.fill_stock(3);
                        for (const auto& f : full.fitted()) stock.push_back(f.id);
                        options.push_back(gh::trades::chassis_estimate(*d, stock, fee));
                        options.back().car = pool[at]->name.empty() ? d->name : pool[at]->name;
                    }
                    pool.erase(pool.begin() + long(at));
                }
                if (auto c = gh::trades::pick_chassis(options, talk_rnd)) {
                    const gh::CarInfo* ji = gh::find_car(car_infos, j->car_id);
                    const auto said = gh::talk::chassis_lines(talk_lib, st, *j, talk_input(ji, nullptr),
                                                              gh::talk::short_car_name(c->car, c->car_id), talk_rnd);
                    if (!said.ask.empty()) {
                        chassis_offer = c;
                        chassis_took = said.took;
                        trade_said.ask = said.ask;
                        st.last_chassis = st.counter;
                    }
                }
                m->talk = st.to_json();
            }
        }
        if (!chassis_offer && talk_on() && random && !santa_took_it && offer_car < 0 && j->talk.is_object() && !gh::econ::is_comeback(*j) &&
            (std::getenv("GH_TRADE") || gh::trades::due(SDL_randf()))) {
            const gh::trades::Goods goods = trade_goods(*m);
            auto st = gh::talk::State::from_json(m->talk);
            const int regard = gh::talk::trade_regard(st, *j);
            const auto offer = gh::trades::make(goods, fee, regard > 0 ? gh::trades::Regard::better : regard < 0 ? gh::trades::Regard::worse
                                                : gh::trades::Regard::normal, gh::talk::job_mood(*j) == "shifty", talk_rnd);
            if (offer && trade_fits_room(*m, *offer)) {
                const gh::CarInfo* ji = gh::find_car(car_infos, j->car_id);
                trade_said = gh::talk::trade_lines(talk_lib, st, *j, talk_input(ji, nullptr), offer->part,
                                                   offer->car.empty() ? std::string() : gh::talk::short_car_name(offer->car, offer->car_id),
                                                   talk_mood, talk_rnd);
                if (!trade_said.ask.empty()) trade_offer = offer;
                m->talk = st.to_json();
            }
        }
        if (settings.updated()) {  // a deadline extra met: the tip
            const float tip = santa_took_it ? 0.0f : gh::extras_tip(*j, m->work_time - m->job_start_time);
            if (tip > 0) {
                m->cash += tip;
                gh::add_stat(*m, "earned", tip);
                gh::econ::book(*m, gh::econ::line::tips, tip);
                reward_note += std::string(reward_note.empty() ? "" : "\n") + "Tip: $" + money(tip) + " for getting it done so fast.";
            }
        }
        if (settings.updated() && j->eggs > 0 && !santa_took_it) {  // J2: the painted eggs found on the car
            const int n = gh::egghunt::count(gh::egghunt::found(*m, j->id));
            const float tip = float(n) * j->egg_pay;
            if (tip > 0) {
                m->cash += tip;
                gh::add_stat(*m, "earned", tip);
                reward_note += std::string(reward_note.empty() ? "" : "\n") + "Tip: $" + money(tip) + " for finding " +
                               (n == j->eggs ? "every painted egg." : std::to_string(n) + " of the " + std::to_string(j->eggs) + " painted eggs.");
            }
        }
        if (settings.updated() && !santa_took_it && car_state) {  // a horsepower ask the dyno sheet proves: a tip on top
            for (const auto& oc : m->cars)
                if (oc.job_car && oc.car_id == car_def.id) {
                    const float tip = gh::dyno_tip(*j, oc.dyno, gh::perf_scores(*car_state, {car_worn, car_finish}));
                    if (tip > 0) {
                        m->cash += tip;
                        gh::add_stat(*m, "earned", tip);
                        gh::econ::book(*m, gh::econ::line::tips, tip);
                        reward_note += std::string(reward_note.empty() ? "" : "\n") + "Tip: $" + money(tip) + " for the dyno sheet.";
                    }
                }
        }
        m->job_decals.clear();
        if (settings.updated() && !m->sandbox && random && !santa_took_it && !gh::econ::is_comeback(*j) && car_def.id == j->car_id &&
            gh::econ::after_job(*m, *j, car_def, SDL_randf(), SDL_randf()))  // economy R1: a rebuilt part may come back
            SDL_Log("comeback set up");
        if (settings.updated() && !m->sandbox && gh::econ::is_comeback(*j)) gh::add_stat(*m, "comebacks");
        if (settings.updated() && !m->sandbox && !santa_took_it) {  // economy X2: the job used a little of the shop's supplies
            const float sup = gh::econ::supplies(fee);
            fee -= sup;
            gh::add_stat(*m, "supplies", sup);
            job_supplies = sup;
        }
        if (settings.updated() && !m->sandbox)  // shop growth: a share of each fee pays back the bank's last-chance loan (G29)
            if (const float cut = gh::bills::on_fee(*m, fee); cut > 0)
                reward_note += std::string(reward_note.empty() ? "" : "\n") + "Loan payment: $" + money(cut) +
                               (m->bills.loan > 0 ? " ($" + money(m->bills.loan) + " to go)." : ". The bank loan is paid off.");
        if (offer_car >= 0 || trade_offer || chassis_offer) pending_fee = fee;
        else {
            m->cash += fee;
            gh::add_stat(*m, "earned", fee);
            gh::best_stat(*m, "best_job", fee);
            gh::econ::book(*m, gh::econ::line::jobs, fee);  // the cash that came in (starts a new week's sheet right)
            if (job_supplies > 0) {  // shown as the full fee less supplies
                gh::econ::book(*m, gh::econ::line::jobs, job_supplies);
                gh::econ::book(*m, gh::econ::line::supplies, -job_supplies);
            }
        }
        m->job = -1;
        gh::crew::clear_work(*m, m->bay);  // a hire's job you finished yourself: the whole fee is yours
        ++m->jobs_since_buyer;
        if (random && m->diag_comeback.is_object() && !(j->diag.is_object() && j->diag.value("comeback", false)))
            m->diag_comeback["wait"] = std::max(0, m->diag_comeback.value("wait", 0) - 1);
        buyer_moment = true;
        for (auto& oc : m->cars)  // the cars waiting in the lot gather dust (Updated lot)
            if (!oc.in_workshop && !oc.job_car && oc.parked_bay < 0) oc.parked = std::min(99, oc.parked + 1);
        if (m->sandbox) m->yard_jobs = std::min(99, m->yard_jobs + 1);  // Sandbox has no calendar: the yard restocks every few jobs
        m->cars.erase(std::remove_if(m->cars.begin(), m->cars.end(), [](const gh::OwnedCar& c) { return c.job_car && c.parked_bay < 0; }),
                      m->cars.end());
        m->job_start_bin.clear();
        after_car_left(j->car_id);
        if (settings.updated()) gh::storeroom::fade_notes(*m);
        const gh::JobPhase* thanks = j->thanks();
        sounds.play("sound/Sound16/misc/cashreg.wav");
        show(gh::Dialog::job("Job Complete!", !talk_thanks.empty() ? talk_thanks : thanks ? thanks->text : "",
                             !talk_image.empty() ? talk_image : thanks ? job_image(*j, thanks->image) : "",
                             j->difficulty(), "$" + money(fee), "", {"ok"}, !santa_caption.empty() ? santa_caption : job_caption(*j)));
        if (!talk_note.empty()) show(gh::Dialog::message(gh::Dialog::Style::game, "Payment", talk_note));
        if (!reward_note.empty()) show(gh::Dialog::message(gh::Dialog::Style::game, "Reward", reward_note));
        if (chassis_offer)
            show(gh::Dialog::job("Cash or Trade?", trade_said.ask + "\n\n" + gh::trades::chassis_text(*chassis_offer) + "\n\nTake the trade?",
                                 talk_image, j->difficulty(), "$0", "chassis", {"yes", "no"}, job_caption(*j)));
        if (trade_offer)
            show(gh::Dialog::job("Cash or Trade?", trade_said.ask + "\n\n" + gh::trades::value_text(*trade_offer) + "\n\nTake the trade?",
                                 talk_image, j->difficulty(), "$" + money(trade_offer->cash), "trade", {"yes", "no"}, job_caption(*j)));
        if (offer_car >= 0) {
            const gh::CarInfo* ci = gh::find_car(car_infos, offer_car);
            show(gh::Dialog::confirm(gh::Dialog::Style::game, "A Car Instead?", gh::car_offer_text(ci ? ci->name : "car", fee, SDL_randf()),
                                     "carreward:" + std::to_string(offer_car)));
        }
        if (settings.updated() && (gh::recap::finale_due(*m, jobs) || (std::getenv("GH_FINALE") && !m->stats.count("finale")))) {  // N11: every chapter done: the regulars say goodbye
            gh::recap::mark_seen(*m);
            // the send-off party: the regulars you worked for, then up to two of your own best repeat customers
            const auto st = gh::talk::State::from_json(m->talk);
            auto jobs_with = [&](const std::string& face) { auto it = st.people.find(face); return it == st.people.end() ? 0 : it->second.jobs; };
            struct Toast { std::string name, face, text; bool gift; std::string img; };
            std::vector<Toast> toasts;
            auto came = gh::recap::party(*m, jobs_with);
            if (came.empty() && std::getenv("GH_FINALE"))  // tests/pictures on a short career: everyone comes
                for (const auto& f : gh::recap::farewells()) came.push_back(&f);
            for (const gh::recap::Farewell* f : came) toasts.push_back({f->name, f->face, f->text, true, ""});
            if (talk_on()) {
                auto met = gh::talk::met_people(talk_lib, st);
                std::sort(met.begin(), met.end(), [](const auto& a, const auto& b) { return a.log.jobs > b.log.jobs; });
                int guests = 0;
                for (const auto& g : met) {
                    if (guests >= 2 || g.log.jobs < 3) break;
                    if (gh::recap::regular(g.person->id) || g.person->kind == "story") continue;
                    const std::string name = !g.person->name.empty() ? g.person->name : g.person->call;
                    toasts.push_back({name, g.person->id, gh::recap::guest_toast(name, SDL_randf()), false, gh::talk::portrait(*g.person, "happy", pack)});
                    ++guests;
                }
            }
            for (size_t i = 0; i < toasts.size(); ++i) {
                const Toast& t = toasts[i];
                const std::string old = "jobs/random/" + t.face + "-h.jpg";
                std::string img = !t.img.empty() ? t.img : gh::painted_for_old(old, [&](const std::string& r) { return pack.exists(r); });
                if (img.empty() && pack.exists(old)) img = old;
                if (t.gift) gh::recap::give_keepsake(*m, t.face);  // it goes up on the bay wall
                show(gh::Dialog::job("Raise a Glass", t.text, img, "", "", i + 1 == toasts.size() ? "finale" : "", {"ok"}, t.name));
            }
            bay_gpu.reset();  // the keepsakes go up on the wall
        }
        if (m->completed_job_count() == 1) {
            show(gh::Dialog::message(gh::Dialog::Style::game, "Congratulations",
                                     "Way to go. You've just completed your first job as a Virtual Mechanic."));
            show(gh::Dialog::message(gh::Dialog::Style::game, "The Future",
                                     "With any luck, more jobs will roll in until you can afford to buy your own cars."));
        }
        // ...and a few jobs later he makes up for it: the Krampus Sleigh in the lot, the naughty parts, stickers and
        // paints open for good on this computer.
        if (settings.updated() && gh::naughty::sorry_due(*m) && m->own_car_count() < m->lot_size(true)) {
            const bool was_open = gh::naughty::open(settings);
            gh::naughty::open_for_good(settings);
            refresh_secret_parts();
            const std::string car = give_reward_car(gh::kSantaCarId, [&](gh::Auto& a, gh::OwnedCar& c) {
                gh::naughty::make_krampus(a);
                if (const int pi = gh::extra_paint_index(gh::naughty::krampus_paint()); pi >= 0) c.paint = pi;
            });
            if (car.empty()) {
                if (!was_open) { settings.secrets.erase(std::remove(settings.secrets.begin(), settings.secrets.end(), std::string(gh::naughty::kSecret)), settings.secrets.end()); refresh_secret_parts(); }
            } else {
                save_settings();
                gh::naughty::mark_sorry(*m);
                gh::naughty::grant(*m);
                for (const auto& d : decal_defs)  // the stickers come with one free pack each
                    if (d.unlock == gh::naughty::kDecalUnlock) gh::add_decals(m->decals, d.id, d.copies);
                std::string img, cap;
                if (const gh::talk::Person* who = talk_lib.person("santa")) { img = gh::talk::portrait(*who, "embarrassed", pack); cap = who->name; }
                show(gh::Dialog::job("A Note on the Lot", gh::naughty::sorry_note(SDL_randf()), img, "", "", "", {"ok"}, cap));
                show(gh::Dialog::message(gh::Dialog::Style::game, "Reward",
                                         "The Krampus Sleigh is parked in your Car Lot. Naughty parts, stickers and paints are in the catalog."));
            }
        }
        shop.bin.clear();
        m->random_job = nullptr;
        random_job.reset();  // j is no longer used from here
        if (settings.updated() && bill_events) bill_events(*m, gh::bills::settle(*m));  // money in: anything owed gets paid
        save_mech_raw();
        if (settings.updated() && !m->sandbox && !gh::autosave(mech_dir, m->slot, gh::save_time_now())) SDL_Log("autosave failed");
        job_car_leaving = true;  // the car stays in view until the boxes are closed
        check_skill();
    };
    // Leaving the workshop mid-job (0x44f141 with no reward): the customer takes the car back; the job is offered
    // again from the start later. Parts taken off it leave the bin with it.
    auto drop_job = [&]() {
        gh::Mechanic* m = mech();
        const gh::Job* j = m ? job_by_id(m->job) : nullptr;
        if (!j) return;
        m->bank(j->car_id).bin = m->job_start_bin;
        m->job = -1;
        gh::crew::clear_work(*m, m->bay);
        m->cars.erase(std::remove_if(m->cars.begin(), m->cars.end(), [](const gh::OwnedCar& c) { return c.job_car && c.parked_bay < 0; }),
                      m->cars.end());
        m->job_start_bin.clear();
        shop.bin.clear();
        m->random_job = nullptr;
        random_job.reset();
        save_mech_raw();
        show_mech_car();
    };
    // Enhanced shop growth (B1): step into another bay. The car and job here wait on this bay's floor.
    auto switch_bay = [&](int bay) {
        gh::Mechanic* m = mech();
        if (!m || !settings.updated() || in_practice || job_car_leaving || job_showcase_until || shop.ratchet_on()) return false;
        if (bay < 0 || bay >= gh::bays::count(*m, true) || bay == m->bay) return false;
        save_mech();
        if (m->job >= 0 && random_job) m->random_job = gh::job_to_json(*random_job);
        if (!gh::bays::select(*m, bay, true)) return false;
        random_job = m->job == gh::kRandomJobId && m->random_job.is_object() ? gh::job_from_json(m->random_job) : std::nullopt;
        budget_warned = false;
        job_hint = 0;
        save_mech_raw();
        show_mech_car();
        if (car_gpu) place_car();
        sounds.play(ui.click_sound());
        return true;
    };
    // Shop growth Phase 2: the CREW plate. Who works for you, then each Help Wanted reply to hire or pass on, then
    // the trade magazine ad. (The office computer's Help Wanted program takes this over later.)
    auto crew_office = [&](gh::Mechanic& m) {
        const int day = gh::cal::day(m);
        const auto hires = gh::crew::crew(m);
        const auto ads = gh::crew::ads(m);
        std::string roster;
        for (const gh::Staff* s : hires) {
            const int days = std::max(0, day - s->hired_day);
            roster += (roster.empty() ? "" : "\n") + s->name + ", " + gh::crew::rank_label(*s) + ", " + gh::bays::info(m, s->bay).label +
                      ": " + std::to_string(s->jobs) + (s->jobs == 1 ? " job, " : " jobs, ") +
                      std::to_string(int(std::lround(s->share * 100))) + "% of each fee. " + gh::staff::skill_hint(*s, days);
        }
        if (roster.empty())
            roster = m.bays < 2 ? "A one-bay shop is just you. Build a second bay to take on a hire."
                                : "Nobody works for you yet. Your Help Wanted ad runs in the local paper and replies come in once a week.";
        else if (ads.empty())
            roster += "\nNo new replies to your Help Wanted ad this week.";
        roster += "\nRight-click a hire's bay plate to let them go.";
        show(gh::Dialog::message(gh::Dialog::Style::game, "Crew", roster));
        if (m.bays < 2) return;
        const bool full = int(hires.size()) >= gh::crew::max_crew(m);
        for (const auto& a : ads) {
            const int ask = int(std::lround(a.ask * 100)), fair = int(std::lround(gh::crew::fair_share(a.who.rank) * 100));
            std::string t = a.who.name + ", " + gh::crew::rank_name(a.who.rank) + (a.source == "magazine" ? ", from the trade magazine" : a.source == "word" ? ", heard about the shop from a customer" : "") +
                            ".\nAsks " + std::to_string(ask) + "% of each fee" + (ask > fair + 10 ? " (far more than the usual " + std::to_string(fair) + "%)" : "") + ".";
            if (!a.who.traits.empty()) {
                t += " Says they're ";
                for (size_t i = 0; i < a.who.traits.size(); ++i) t += (i ? " and " : "") + a.who.traits[i];
                t += ".";
            }
            if (full) { t += "\nEvery bay has someone in it."; show(gh::Dialog::message(gh::Dialog::Style::game, "Help Wanted", t)); }
            else if (const gh::talk::Person* face = talk_lib.person(a.who.person); face && !face->portraits.empty())  // a painted face
                show(gh::Dialog::job("Help Wanted", t + "\nHire them?", gh::talk::portrait(*face, a.ask > float(fair + 10) / 100.0f ? "smug" : "happy", pack),
                                     "", std::to_string(ask) + "%", "crewhire:" + a.who.id, {"yes", "no"}, a.who.name));
            else show(gh::Dialog::confirm(gh::Dialog::Style::game, "Help Wanted", t + "\nHire them?", "crewhire:" + a.who.id));
        }
        const bool mag = m.crew.is_object() && m.crew.value("magazine", false);
        show(gh::Dialog::confirm(gh::Dialog::Style::game, "Help Wanted",
             mag ? "Your ad is also in the trade magazine ($" + money(gh::crew::kMagazineCost) + " a week). Keep it running?"
                 : "Run your ad in the trade magazine too? $" + money(gh::crew::kMagazineCost) + " a week; people with more years behind them read it.",
             mag ? "crewmag:keep" : "crewmag:start"));
    };
    // Shop Plans sheet (G3): every step the shop can take, its price, the rank it needs, and a click to build it.
    bool plans_open = false;
    std::string plans_group = "shop";
    struct PlanRow { SDL_FRect r; std::string id; };
    auto plans_layout = [&](SDL_FRect& panel) {
        std::vector<PlanRow> rows;
        gh::Mechanic* m = mech();
        if (!plans_open || !m || ui.current_name() != "workshop") return rows;
        const SDL_Rect& v = ui.current().view3d;
        std::vector<gh::plans::Step> all;
        for (auto& st : gh::plans::steps(*m)) if (st.group == plans_group) all.push_back(st);
        const float head = 24 + 20, w = std::min(float(v.w) - 16, 420.0f);
        const float rh = std::clamp((float(v.h) - 52 - head - 6) / float(all.size() + 1), 2.0f * float(font_tiny.height()) + 5, 30.0f);
        const float h = head + rh * float(all.size() + 1) + 6;
        panel = SDL_FRect{float(v.x) + (float(v.w) - w) / 2, float(v.y) + std::max(46.0f, (float(v.h) - h) / 2), w, h};
        rows.push_back({SDL_FRect{panel.x + 4, panel.y + 22, (w - 12) / 2, 18}, "tab:shop"});  // SHOP | LOOKS tabs
        rows.push_back({SDL_FRect{panel.x + 8 + (w - 12) / 2, panel.y + 22, (w - 12) / 2, 18}, "tab:looks"});
        float y = panel.y + head;
        for (const auto& st : all) { rows.push_back({SDL_FRect{panel.x + 4, y, w - 8, rh - 2}, st.id}); y += rh; }
        rows.push_back({SDL_FRect{panel.x + 4, y, w - 8, rh - 2}, "close"});
        return rows;
    };
    auto plans_click = [&](float x, float y) {
        SDL_FRect panel{};
        const auto rows = plans_layout(panel);
        if (rows.empty()) return false;
        gh::Mechanic* m = mech();
        sounds.play(ui.click_sound());
        if (x < panel.x || x >= panel.x + panel.w || y < panel.y || y >= panel.y + panel.h) { plans_open = false; return true; }
        for (const auto& row : rows) {
            if (x < row.r.x || x >= row.r.x + row.r.w || y < row.r.y || y >= row.r.y + row.r.h) continue;
            if (row.id == "close") { plans_open = false; return true; }
            if (row.id.rfind("tab:", 0) == 0) { plans_group = row.id.substr(4); return true; }
            const auto all = gh::plans::steps(*m);
            const gh::plans::Step* st = gh::plans::find(all, row.id);
            if (!st) return true;
            switch (gh::plans::can_buy(*m, row.id)) {
                case gh::plans::Can::rank:
                    show(gh::Dialog::message(gh::Dialog::Style::game, "Shop Plans", st->name + " needs a " + std::string(gh::skill_level(st->rank).name) + " mechanic. Keep at it."));
                    break;
                case gh::plans::Can::cash:
                    show(gh::Dialog::message(gh::Dialog::Style::game, "Shop Plans", st->name + " costs $" + money(float(st->cost)) + ". You don't have enough cash."));
                    break;
                case gh::plans::Can::yes:
                    show(gh::Dialog::confirm(gh::Dialog::Style::game, "Shop Plans", (row.id == "bay" ? "Build " : "Get the ") + st->name + " for $" + money(float(st->cost)) + "?\n" + st->what,
                                             row.id == "bay" ? std::string("buildbay") : "plan:" + row.id));
                    break;
                default: break;
            }
            return true;
        }
        return true;
    };
    // The bay plates along the top of the Workshop view (Enhanced): one per bay, then "+ Bay" while the shop can
    // grow. bay -1 is the build plate. Empty when the shop has one bay and can't grow (Original, Sandbox).
    struct BayPlate { SDL_FRect r; int bay; };
    auto bay_plates = [&]() {
        std::vector<BayPlate> out;
        gh::Mechanic* m = mech();
        if (!m || !settings.updated() || m->sandbox || in_practice || ui.current_name() != "workshop") return out;
        const int n = gh::bays::count(*m, true);
        const SDL_Rect& v = ui.current().view3d;
        constexpr float w = 58, h = 18, gap = 4;
        float x = float(v.x) + 4;  // under the "Use arrow keys" strip, clear of ASSEMBLED and the dyno badge on the right
        float y = float(v.y) + 24;
        if (n > 1) {
            for (int b = 0; b < n; ++b, x += w + gap) out.push_back({SDL_FRect{x, y, w, h}, b});
            x = float(v.x) + 4;  // PLANS and CREW on a row of their own, clear of ASSEMBLED and the dyno badge
            y += h + gap;
        }
        out.push_back({SDL_FRect{x, y, w, h}, -1});  // PLANS: the Shop Plans sheet (G3)
        x += w + gap;
        if (n > 1 || !gh::crew::crew(*m).empty()) { out.push_back({SDL_FRect{x, y, w, h}, -2}); x += w + gap; }  // CREW: hires and Help Wanted
        if (lift_allowed) out.push_back({SDL_FRect{x, y, w, h}, -3});  // LIFT: the car lift up or down (E1)
        return out;
    };
    auto bay_plate_click = [&](float x, float y) {
        gh::Mechanic* m = mech();
        if (!m) return false;
        for (const auto& p : bay_plates()) {
            if (x < p.r.x || x >= p.r.x + p.r.w || y < p.r.y || y >= p.r.y + p.r.h) continue;
            if (p.bay >= 0) { switch_bay(p.bay); return true; }
            if (p.bay == -3) { lift_up = !lift_up; sounds.play("sound/Sound16/air/air7.wav"); return true; }
            sounds.play(ui.click_sound());
            if (p.bay == -2) { crew_office(*m); return true; }
            plans_open = true;
            return true;
        }
        return false;
    };
    // Right-click a hire's bay plate: let them go (their job in that bay stays for you).
    auto bay_plate_right = [&](SDL_FPoint p) {
        gh::Mechanic* m = mech();
        if (!m) return false;
        for (const auto& pl : bay_plates()) {
            if (p.x < pl.r.x || p.x >= pl.r.x + pl.r.w || p.y < pl.r.y || p.y >= pl.r.y + pl.r.h || pl.bay < 0) continue;
            const gh::Staff* s = gh::crew::in_bay(*m, pl.bay);
            if (!s) return false;
            show(gh::Dialog::confirm(gh::Dialog::Style::game, "Crew", s->name + ", " + gh::crew::rank_label(*s) + ", " + std::to_string(s->jobs) +
                                     (s->jobs == 1 ? " job" : " jobs") + " in the " + gh::bays::info(*m, pl.bay).label + ".\nLet them go?", "crewletgo:" + s->id));
            return true;
        }
        return false;
    };
    auto get_job = [&]() {
        gh::Mechanic* m = mech();
        if (!m) return;
        if (const gh::Job* j = job_by_id(m->job)) {  // already on one: the Job Help box
            sounds.play("sound/Sound16/job/com.wav");  // 0x44eff4
            auto hints = j->hints();
            std::string text = hints.empty() ? j->request() : hints[size_t(job_hint++) % hints.size()]->text;
            if (settings.updated() && gh::diag::is_diag(*j)) {  // what they've told you so far, clearer the longer it takes
                text = j->request();
                for (const auto& h : gh::diag::hints_now(*j, m->work_time - m->job_start_time)) text += "\n\n" + h;
            }
            if (settings.updated() && !j->extras.empty() && car_state && car_def.id == j->car_id)
                text += "\n\n" + gh::extras_status(*j, &*car_state, *m, car_def, decal_defs);
            show(gh::Dialog::job("Job Update", with_rules(*j, text) + "\n\nHit OK to continue or RESTART to restart this job.",
                                 request_image(*j), j->difficulty(), "$" + money(job_fee(*j)), "jobupdate:" + std::to_string(j->id),
                                 {"ok", "restart"}, job_caption(*j)));
            return;
        }
        if (talk_on()) {  // Enhanced: a check paid back, a find-me-a-car order (D9, D8)
            auto st = gh::talk::State::from_json(m->talk);
            auto in = talk_input(nullptr, nullptr);
            if (auto a = gh::talk::before_next(talk_lib, st, in, talk_rnd)) {
                m->cash += a->cash;
                gh::add_stat(*m, "earned", a->cash);
                gh::econ::book(*m, gh::econ::line::tips, a->cash);
                show(gh::Dialog::message(gh::Dialog::Style::game, a->title, a->text + (a->cash > 0 ? "\n\n$" + money(a->cash) : std::string())));
            }
            if (st.wanted.active() && st.counter > st.wanted.until) {
                show(gh::Dialog::message(gh::Dialog::Style::game, "Find Me a Car", gh::talk::find_expired_text(talk_lib, st, in, talk_rnd)));
            } else if (st.wanted.active()) {
                for (const gh::OwnedCar* oc : m->lot_cars())
                    if (oc->car_id == st.wanted.car_id) {
                        show(gh::Dialog::confirm(gh::Dialog::Style::game, "Find Me a Car", gh::talk::find_handover_text(talk_lib, st, in, talk_rnd) +
                                                 "\n\nHand over your " + st.wanted.car + " for $" + money(st.wanted.max_price + st.wanted.fee) + "?", "findgive"));
                        break;
                    }
            } else {
                std::vector<const gh::CarInfo*> wish;
                for (const auto& ci : car_infos)
                    if (ci.min_skill <= m->skill && ci.id < 1000 && ci.id != gh::kSantaCarId && ci.kind != gh::VehicleKind::bike) wish.push_back(&ci);
                if (auto f = gh::talk::find_offer(talk_lib, st, wish, in, talk_rnd)) {
                    find_order = *f;
                    show(gh::Dialog::confirm(gh::Dialog::Style::game, "Find Me a Car", f->text + "\n\nTake the order?", "findorder"));
                }
            }
            m->talk = st.to_json();
        }
        const bool december = [] {
            SDL_Time t = 0;
            SDL_DateTime dt{};
            return SDL_GetCurrentTime(&t) && SDL_TimeToDateTime(t, &dt, true) && dt.month == 12;
        }();
        int gate_act = -1;
        const gh::Job* j = gh::story_next(jobs, *m, car_infos, settings.updated(), december, &gate_act);
        if (settings.updated())  // a holiday arc's next job comes first on its holiday (Holiday Events: Full)
            if (const gh::Job* hj = gh::holiday_next(jobs, *m, car_infos, gh::holidaydeco::today())) j = hj;
        if (j && settings.updated() && !gh::story_ready(*m, *j)) j = nullptr;  // Enhanced: random jobs in between
        // shop growth G9: the bike side bay only takes bikes, ATVs and karts
        const bool bike_bay_here = settings.updated() && gh::bays::is_bike_bay(*m, m->bay);
        auto bay_fits = [&](const gh::Job* x) {
            if (!bike_bay_here || !x) return true;
            const gh::CarInfo* ci = gh::find_car(car_infos, x->car_id);
            return ci && gh::bays::fits_bike_bay(gh::kind_key(*ci));
        };
        auto held = [&](const gh::Job* x) {  // shop growth: that customer's car already sits in another bay
            const auto h = gh::bays::held_jobs(*m);
            return x && (std::find(h.begin(), h.end(), x->id) != h.end() || !bay_fits(x));
        };
        if (held(j)) j = nullptr;
        const char* force_car = std::getenv("GH_JOB_CAR");  // tests/manual pictures: a random customer with this vehicle
        if (force_car) j = nullptr;
        std::string rumor;  // Enhanced: the first random customer after an act's gate closes says who's hiring
        if (gate_act >= 0 && m->rumour_act != gate_act) {
            rumor = gh::gate_rumour(gate_act);
            m->rumour_act = gate_act;
        }
        if (j && j->id >= gh::kChapter2First && !gh::is_december_job(j->id) && !gh::holiday_job(j->id) && !gh::chapter3_job(j->id) && !gh::chapter4_job(j->id) &&
            !gh::chapter5_job(j->id) && !m->chapter2_opened) {
            m->chapter2_opened = true;
            show(gh::Dialog::message(gh::Dialog::Style::game, gh::kChapter2Title, gh::kChapter2Note));
        }
        if (j && gh::chapter3_job(j->id) && !m->chapter3_opened) {
            m->chapter3_opened = true;
            show(gh::Dialog::message(gh::Dialog::Style::game, gh::kChapter3Title, gh::kChapter3Note));
        }
        if (j && gh::chapter4_job(j->id) && !m->chapter4_opened) {
            m->chapter4_opened = true;
            show(gh::Dialog::message(gh::Dialog::Style::game, gh::kChapter4Title, gh::kChapter4Note));
        }
        if (j && gh::chapter5_job(j->id) && !m->chapter5_opened) {  // Big Rigs: the semis start coming in by themselves too
            m->chapter5_opened = true;
            if (std::find(m->unlocks.begin(), m->unlocks.end(), "rigs") == m->unlocks.end()) m->unlocks.push_back("rigs");
            show(gh::Dialog::message(gh::Dialog::Style::game, gh::kChapter5Title, gh::kChapter5Note));
        }
        if (const int test = settings.updated() && !force_car && !bike_bay_here ? gh::rank_test_due(*m, jobs) : -1; test >= 2) {
            // R3: the trade school's test car before Handy, Expert and Mekada, in place of the next customer
            std::vector<const gh::CarInfo*> tpool = gh::random_job_pool(car_infos, m->skill, true, december);
            tpool.erase(std::remove_if(tpool.begin(), tpool.end(), [&](const gh::CarInfo* ci) {
                return gh::kind_key(*ci) != "car" || !gh::vehicle_open(*ci, *m) || ci->id == gh::kSantaCarId; }), tpool.end());
            for (int tries = 0; tries < 6 && !tpool.empty(); ++tries) {
                const gh::CarInfo* ci = tpool[std::min(tpool.size() - 1, size_t(SDL_randf() * float(tpool.size())))];
                gh::CarDef def;
                std::string err;
                if (!gh::load_cardef(pack_for(ci->folder), ci->folder, def, err) || def.parts.empty()) continue;
                gh::JobTuning tune{m->skill, true, true, true, true};
                job_offer = gh::make_random_job(comment_book, def, [] { return SDL_randf(); }, tune);
                if (!job_offer) continue;
                gh::ranks::make_test(*job_offer, test);
                j = &*job_offer;
                break;
            }
        }
        if (!j && !force_car && settings.updated() && rumor.empty() && gh::special_due(*m, SDL_randf()))  // Enhanced: now and then a special customer
            j = gh::pick_special(jobs, *m, car_infos, SDL_randf());
        if (held(j)) j = nullptr;
        if (!j) {  // the scripted jobs are all done: a random customer (0x44f98d), on a car the skill allows
            // own cars, bikes, the 2000s cars: Enhanced only; Santa's Sleigh: December only
            std::vector<const gh::CarInfo*> pool = gh::random_job_pool(car_infos, m->skill, settings.updated(), december);
            if (settings.updated())  // M6: vehicles still locked behind a goal don't come up by themselves
                pool.erase(std::remove_if(pool.begin(), pool.end(), [&](const gh::CarInfo* ci) {
                    return !gh::vehicle_open(*ci, *m) || !gh::vehicle_in_season(*ci, current_month()); }), pool.end());
            if (force_car) pool.erase(std::remove_if(pool.begin(), pool.end(), [&](const gh::CarInfo* ci) { return ci->folder != force_car; }), pool.end());
            if (bike_bay_here)
                pool.erase(std::remove_if(pool.begin(), pool.end(), [&](const gh::CarInfo* ci) { return !gh::bays::fits_bike_bay(gh::kind_key(*ci)); }), pool.end());
            if (settings.updated() && rumor.empty() && !force_car && !m->sandbox && !bike_bay_here)  // economy R1: a rebuilt part gave out
                if (auto cb = gh::econ::take_due(*m))
                    if (const gh::CarInfo* ci = gh::find_car(car_infos, cb->car_id)) {
                        gh::CarDef def;
                        std::string err;
                        if (gh::vehicle_open(*ci, *m) && gh::load_cardef(pack_for(ci->folder), ci->folder, def, err) && def.part(cb->part)) {
                            job_offer = gh::econ::comeback_job(*cb, def, SDL_randf());
                            j = &*job_offer;
                        }
                    }
            if (talk_on() && rumor.empty() && !force_car && !bike_bay_here) {  // Groundhog Day: the job just done comes in again, word for word
                auto st = gh::talk::State::from_json(m->talk);
                if (auto again = gh::talk::groundhog_again(st)) {
                    m->talk = st.to_json();
                    job_offer = std::move(again);
                    j = &*job_offer;
                }
            }
            if (talk_on() && rumor.empty() && !force_car && !j && !bike_bay_here && m->diag_comeback.is_object() && m->diag_comeback.value("wait", 0) <= 0) {
                // Enhanced diagnose job: the customer whose chain reaction was half fixed is back
                if (auto back = gh::job_from_json(m->diag_comeback.value("job", nlohmann::json())); back && gh::find_car(car_infos, back->car_id)) {
                    job_offer = std::move(back);
                    j = &*job_offer;
                }
                m->diag_comeback = nullptr;
            }
            std::string visitor;  // Enhanced: a holiday visitor or the racing legend (D11, D12)
            if (talk_on() && rumor.empty() && !force_car && !j) visitor = gh::talk::visitor_due(gh::talk::State::from_json(m->talk), gh::talk::When::now(), m->skill, talk_rnd);
            std::vector<const gh::CarInfo*> liked;
            for (int id : gh::talk::visitor_cars(visitor))
                for (const auto* ci : pool) if (ci->id == id) liked.push_back(ci);
            if (visitor == "legend" && liked.empty()) visitor.clear();  // no race car to bring
            // J10 harvest rush: in September and October one tractor job brings the neighbors (gh::note_job_paid)
            if (settings.updated() && liked.empty() && visitor.empty() && gh::stat(*m, "harvest_rush") > 0 &&
                (current_month() == 9 || current_month() == 10) && SDL_randf() < 0.6f) {
                for (const auto* ci : pool) if (gh::tractor_vehicle(*ci)) liked.push_back(ci);
                if (!liked.empty()) m->stats["harvest_rush"] -= 1;
            }
            for (int tries = 0; tries < 10 && !pool.empty() && !j; ++tries) {
                const gh::CarInfo* ci = settings.updated() ? gh::pick_vehicle(pool, SDL_randf(), SDL_randf())
                                                           : pool[std::min(pool.size() - 1, size_t(SDL_randf() * float(pool.size())))];
                if (!liked.empty() && tries < 5) ci = liked[std::min(liked.size() - 1, size_t(SDL_randf() * float(liked.size())))];
                gh::CarDef def;
                std::string err;
                if (!gh::load_cardef(pack_for(ci->folder), ci->folder, def, err) || def.parts.empty()) continue;
                gh::JobTuning tune;
                if (settings.updated()) tune = {m->skill, true, true, true, true, m->owner};
                job_offer.reset();
                if (talk_on() && visitor.empty() && rumor.empty()) {  // N4: now and then just an oil change or new brake pads
                    const char* sv = std::getenv("GH_SERVICE");  // tests/pictures: always a service ("1" any, or a key)
                    const float winter = gh::season_snow(clock_month);  // B4: winter brings people in for a battery, wipers, antifreeze
                    if (sv || SDL_randf() < gh::service::chance(m->skill) * (1.0f + winter)) {
                        static const char* winter_prep[3] = {"battery", "wipers", "coolant"};
                        const std::string want = sv && std::string(sv) != "1" ? std::string(sv)
                                               : winter > 0 && SDL_randf() < 0.6f ? winter_prep[std::min(2, int(SDL_randf() * 3))] : std::string();
                        job_offer = gh::service::make(comment_book, def, [] { return SDL_randf(); }, tune, want);
                        if (!job_offer && !want.empty() && !sv)
                            job_offer = gh::service::make(comment_book, def, [] { return SDL_randf(); }, tune);
                    }
                }
                if (!job_offer) job_offer = gh::make_random_job(comment_book, def, [] { return SDL_randf(); }, tune);
                if (job_offer && settings.updated()) {
                    if (ci->id >= 1000) gh::add_stat(*m, "road_test");
                    if (!talk_on()) for (const auto& who : comment_book.customers) {  // one of our added customers (the teen)
                        std::string sad = who.sad;
                        for (char& ch : sad) ch = char(std::tolower(static_cast<unsigned char>(ch)));
                        if (who.added && !job_offer->images.empty() && job_offer->images[0] == "jobs/random/" + sad) gh::add_stat(*m, "new_kid");
                    }
                }
                std::string back_face;  // N11 regulars stay regulars: a party guest back with a job after the story
                if (job_offer && settings.updated() && visitor.empty() && rumor.empty() && m->stats.count("finale") &&
                    gh::service::job_services(*job_offer).empty()) {
                    const auto came = gh::recap::keepsakes(*m);
                    if (!came.empty() && (std::getenv("GH_REGULAR") || SDL_randf() < gh::recap::kRegularBack))
                        back_face = came[std::min(came.size() - 1, size_t(SDL_randf() * float(came.size())))];
                }
                if (job_offer && settings.updated()) {
                    sale_refresh();  // customers only ask for stickers the catalog sells
                    bool talked = false;
                    if (const gh::recap::Farewell* who = gh::recap::regular(back_face); who && !who->back.empty()) {
                        std::string damage;
                        for (const auto& ph : job_offer->phases) if (ph.type == 1) { damage = ph.text; break; }
                        const std::string line = who->back[std::min(who->back.size() - 1, size_t(SDL_randf() * float(who->back.size())))];
                        for (auto& ph : job_offer->phases) if (ph.type == 0) { ph.text = line + (damage.empty() ? "" : " " + damage); ph.image = 0; break; }
                        auto exists = [&](const std::string& r) { return pack.exists(r); };
                        for (const char* end : {"-s.jpg", "-h.jpg"}) {
                            const std::string old = "jobs/random/" + back_face + end;
                            std::string img = gh::painted_for_old(old, exists);
                            if (img.empty()) img = old;
                            if (job_offer->images.size() < 2) job_offer->images.resize(2);
                            job_offer->images[end[1] == 's' ? 0 : 1] = img;
                        }
                        job_offer->talk = nlohmann::json{{"caption", who->name}, {"regular", back_face}};
                        talked = true;  // their own words: no talk dressing, the usual wishes below
                        gh::add_extras(*job_offer, def, decal_sale, m->skill, [] { return SDL_randf(); });
                    } else if (talk_on()) {  // Enhanced customer talk: who, the mood, events, the wishes in their words
                        auto st = gh::talk::State::from_json(m->talk);
                        auto in = talk_input(ci, &def);
                        // Enhanced diagnose job (gap check N5): now and then only a symptom, and a fault to hunt down
                        const bool diag = visitor.empty() && rumor.empty() && gh::service::job_services(*job_offer).empty() &&
                                          SDL_getenv("GH_NO_DIAG") == nullptr &&
                                          (SDL_getenv("GH_DIAG") != nullptr || (m->skill >= 1 && m->jobs_since_diag >= 3 &&
                                                                                SDL_randf() < gh::diag::chance(m->skill))) &&
                                          gh::diag::make(*job_offer, def, m->skill, talk_lib, st, in, talk_rnd);
                        if (diag) m->jobs_since_diag = 0;
                        else ++m->jobs_since_diag;
                        talked = visitor.empty() ? gh::talk::dress_job(talk_lib, st, *job_offer, in, talk_rnd)
                                                 : gh::talk::dress_visitor(talk_lib, st, *job_offer, visitor, in, talk_rnd);
                        if (talked && diag) {
                            gh::diag::dress(*job_offer, def, talk_lib, st, in, talk_rnd);
                            gh::talk::mood_deal(talk_lib, st, *job_offer, in, talk_rnd);
                        } else if (talked && gh::service::job_services(*job_offer).empty()) {  // a service has no extra wishes
                            gh::Job& offer = *job_offer;
                            gh::add_extras(offer, def, decal_sale, m->skill, talk_rnd,
                                           [&](const std::string& k, const std::map<std::string, std::string>& sl, const std::string& line) {
                                               return gh::talk::extra_line(talk_lib, st, offer, k, sl, line, talk_rnd); });
                            gh::talk::mood_deal(talk_lib, st, offer, in, talk_rnd);
                            if (gh::talk::job_person(offer) == "teen") gh::add_stat(*m, "new_kid");
                        }
                        m->talk = st.to_json();
                        save_mech_raw();  // the lines on screen count as heard, even if the job is turned down
                    }
                    if (!talked && gh::service::job_services(*job_offer).empty()) gh::add_extras(*job_offer, def, decal_sale, m->skill, [] { return SDL_randf(); });
                    job_offer->arrive_worn = gh::random_arrival_worn(SDL_randf(), gh::season_snow(clock_month));  // B4: road salt in winter
                }
                if (job_offer && !rumor.empty())
                    for (auto& ph : job_offer->phases)
                        if (ph.type == 0) { ph.text += " " + rumor; break; }
                if (job_offer) j = &*job_offer;
            }
        }
        if (!j && bike_bay_here) {
            show(gh::Dialog::message(gh::Dialog::Style::game, "Bike Bay", "No bike, ATV or kart work is waiting just now. Try one of the big bays."));
            return;
        }
        if (!j) {
            show(gh::Dialog::message(gh::Dialog::Style::game, "No More Jobs.",
                 "There are no more jobs to complete right now. Try buying, fixing, and re-selling cars from the auction to make money."));
            return;
        }
        sounds.play("sound/Sound16/job/bepbeep.wav");  // a new customer (0x44ee7c)
        show(gh::Dialog::job("Job Request", with_rules(*j, j->request()) + "\n\nHit OK to begin the job.", request_image(*j), j->difficulty(),
                             "$" + money(job_fee(*j)), "job:" + std::to_string(j->id), {"ok", "cancel"}, job_caption(*j)));
    };
    auto job_answer = [&](const std::string& purpose, const std::string& button) {
        if (purpose == "trade" && trade_offer) {  // Enhanced trades: the part (and some cash), or all cash
            gh::Mechanic* m = mech();
            if (!m) return;
            const gh::trades::Offer o = *trade_offer;
            trade_offer.reset();
            std::string note;
            if (button == "yes" && gh::trades::take(*m, o)) {
                gh::add_stat(*m, "trades");
                gh::add_stat(*m, "earned", o.cash);
                gh::econ::book(*m, gh::econ::line::jobs, o.cash);
                note = trade_said.took;
                if (o.cond < o.told_cond)  // X4: a closer look in the shop
                    note += std::string(note.empty() ? "" : "\n\n") + "Back in the shop you take a closer look: the " + o.part + " is " +
                            gh::trades::cond_word(o.cond) + ", not " + gh::trades::cond_word(o.told_cond) + ".";
                if (!o.owned && o.bin_parts() > 0)
                    note += std::string(note.empty() ? "" : "\n\n") + (trade_to_shelf(o.car_id) ? std::string("It's on your StoreRoom shelf, waiting for the day you work on a ")
                                                                                                    : std::string("It's in the Parts Bin, waiting for the day you work on a ")) +
                            gh::talk::short_car_name(o.car, o.car_id) + ".";
            } else {
                m->cash += pending_fee;
                gh::add_stat(*m, "earned", pending_fee);
                gh::econ::book(*m, gh::econ::line::jobs, pending_fee);
                gh::best_stat(*m, "best_job", pending_fee);
                gh::add_stat(*m, "trades_declined");
                note = trade_said.cash;
            }
            pending_fee = 0;
            sounds.play("sound/Sound16/misc/cashreg.wav");
            save_mech_raw();
            check_skill();
            if (!note.empty()) show(gh::Dialog::message(gh::Dialog::Style::game, "Trade", note));
            return;
        }
        if (purpose == "chassis" && chassis_offer) {  // C1: the junked chassis instead of the fee, or the cash
            gh::Mechanic* m = mech();
            if (!m) return;
            const gh::trades::Chassis c = *chassis_offer;
            chassis_offer.reset();
            std::string car;
            if (button == "yes") {
                car = give_reward_car(c.car_id, [](gh::Auto& a, gh::OwnedCar&) {
                    std::vector<gh::FittedPart> keep;  // the body shell and the wheels, rough; the rest is gone
                    for (auto f : a.fitted())
                        if (const gh::PartDef* d = a.def().part(f.id); d && gh::trades::chassis_keeps(*d)) {
                            f.condition = SDL_randf() < 0.5f ? 0 : 1;
                            keep.push_back(f);
                        }
                    a.set_fitted(std::move(keep));
                });
            }
            std::string note;
            if (!car.empty()) {
                const gh::OwnedCar& oc = m->cars.back();
                m->stats["chassis:" + std::to_string(oc.career_num)] = 1;  // C5: Phoenix when it's back to 100%
                --m->reward_cars;  // a trade, not a reward car
                gh::add_stat(*m, "trades");
                note = chassis_took;
                note += std::string(note.empty() ? "" : "\n\n") + "The " + car + " is waiting in your Car Lot.";
            } else {
                m->cash += pending_fee;
                gh::add_stat(*m, "earned", pending_fee);
                gh::econ::book(*m, gh::econ::line::jobs, pending_fee);
                gh::best_stat(*m, "best_job", pending_fee);
                if (button != "yes") gh::add_stat(*m, "trades_declined");
                note = button == "yes" ? "There's no room in your Car Lot. Cash it is." : "";
            }
            pending_fee = 0;
            sounds.play("sound/Sound16/misc/cashreg.wav");
            save_mech_raw();
            check_skill();
            if (!note.empty()) show(gh::Dialog::message(gh::Dialog::Style::game, "Trade", note));
            return;
        }
        if (purpose.rfind("carreward:", 0) == 0) {  // a random customer's car instead of the fee
            gh::Mechanic* m = mech();
            if (!m) return;
            std::string car = button == "yes" ? give_reward_car(std::atoi(purpose.c_str() + 10)) : std::string();
            if (car.empty()) {
                m->cash += pending_fee;
                gh::add_stat(*m, "earned", pending_fee);
                gh::econ::book(*m, gh::econ::line::jobs, pending_fee);
                gh::best_stat(*m, "best_job", pending_fee);
            }
            else show(gh::Dialog::message(gh::Dialog::Style::game, "Reward", "The " + car + " is yours. It's parked in your Car Lot."));
            pending_fee = 0;
            sounds.play("sound/Sound16/misc/cashreg.wav");
            save_mech_raw();
            check_skill();
            return;
        }
        if (purpose == "findorder" || purpose == "findgive" || purpose == "phonecall" || purpose == "haggle") {
            gh::Mechanic* m = mech();
            if (!m) return;
            auto st = gh::talk::State::from_json(m->talk);
            if (purpose == "findorder" && button == "yes" && find_order) gh::talk::accept_find(st, *find_order);
            if (purpose == "findorder") find_order.reset();
            if (purpose == "findgive" && button == "yes" && st.wanted.active()) {  // the customer pays and drives it away
                for (size_t i = 0; i < m->cars.size(); ++i) {
                    gh::OwnedCar& oc = m->cars[i];
                    if (oc.car_id != st.wanted.car_id || oc.in_workshop || oc.job_car || oc.parked_bay >= 0) continue;
                    const float price = st.wanted.max_price + st.wanted.fee;
                    m->cash += price;
                    gh::add_stat(*m, "earned", price);
                    gh::econ::book(*m, gh::econ::line::sales, price);
                    gh::note_car_sold(*m, oc, price);
                    gh::add_stat(*m, "found_cars");
                    const int gone_id = m->cars[i].car_id;
                    m->cars.erase(m->cars.begin() + long(i));
                    after_car_left(gone_id);
                    sounds.play("sound/Sound16/misc/cashreg.wav");
                    st.wanted = gh::talk::Wanted{};
                    break;
                }
            }
            if (purpose == "phonecall" && random_job) {  // asked either way; a yes takes the wish on
                if (button == "yes" && call_job) random_job = *call_job;
                random_job->talk["called"] = true;
                m->random_job = gh::job_to_json(*random_job);
                call_job.reset();
            }
            if (purpose == "haggle" && job_offer) {  // D4: the lower price, or stand firm (and maybe lose them)
                auto in = talk_input(gh::find_car(car_infos, job_offer->car_id), nullptr);
                job_offer->talk["haggle"] = false;
                if (button == "yes") {
                    std::string said = gh::talk::haggle_answer(talk_lib, st, *job_offer, true, in, talk_rnd).text;
                    job_offer->fee = gh::talk::haggle_price(*job_offer);
                    if (haggle_trade && gh::trades::take(*m, *haggle_trade)) {  // X2: the part now, the cash at pickup
                        job_offer->fee = haggle_trade->fee;
                        gh::add_stat(*m, "trades");
                        if (haggle_trade->bin_parts() > 0 && !haggle_trade->owned)
                            said += std::string(said.empty() ? "" : "\n\n") + "The " + haggle_trade->part +
                                    (trade_to_shelf(haggle_trade->car_id) ? " goes on your StoreRoom shelf" : " goes in the Parts Bin") + ", waiting for the day you work on a " +
                                    gh::talk::short_car_name(haggle_trade->car, haggle_trade->car_id) + ".";
                    }
                    haggle_trade.reset();
                    if (!said.empty()) show(gh::Dialog::message(gh::Dialog::Style::game, "Deal", said));
                    m->talk = st.to_json();
                    start_job(*job_offer, false);
                } else {
                    haggle_trade.reset();
                    auto a = gh::talk::haggle_answer(talk_lib, st, *job_offer, false, in, talk_rnd);
                    if (!a.text.empty()) show(gh::Dialog::message(gh::Dialog::Style::game, a.walk ? "No Deal" : "Deal", a.text));
                    m->talk = st.to_json();
                    if (!a.walk) { gh::add_stat(*m, "firm_kept"); start_job(*job_offer, false); }
                    else job_offer.reset();
                }
                save_mech_raw();
                return;
            }
            m->talk = st.to_json();
            save_mech_raw();
            return;
        }
        if (purpose.rfind("job:", 0) == 0 && button == "ok") {
            const gh::Job* j = job_by_id(std::atoi(purpose.c_str() + 4));
            if (j && talk_on() && j == (job_offer ? &*job_offer : nullptr) && gh::talk::job_flag(*j, "haggle")) {
                haggle_trade.reset();
                gh::Mechanic* m = mech();
                const float cut = job_fee(*j) - gh::talk::haggle_price(*j);
                if (m && cut >= 40 && (std::getenv("GH_TRADE") || SDL_randf() < 0.35f)) {  // X2: a part on top of a smaller cut
                    auto o = gh::trades::make(trade_goods(*m), cut, gh::trades::Regard::normal, gh::talk::job_mood(*j) == "shifty", talk_rnd);
                    if (o && trade_fits_room(*m, *o)) {
                        auto st = gh::talk::State::from_json(m->talk);
                        const float pays = gh::talk::haggle_price(*j) + o->cash;
                        const std::string fits = o->car.empty() ? std::string() : gh::talk::short_car_name(o->car, o->car_id);
                        const std::string said = gh::talk::haggle_trade_line(talk_lib, st, *j, talk_input(gh::find_car(car_infos, j->car_id), nullptr),
                                                                             o->part, fits, pays, talk_rnd);
                        m->talk = st.to_json();
                        if (!said.empty()) {
                            o->fee = pays;  // what they pay in cash; the part makes up the rest
                            o->cash = 0;
                            haggle_trade = o;
                            std::string v = gh::trades::value_text(*o);
                            v = v.substr(0, v.find("\nCash:"));
                            show(gh::Dialog::confirm(gh::Dialog::Style::game, "Haggle", said + "\n\n" + v + "\n\nTake $" + money(pays) +
                                                     " and the trade instead of $" + money(job_fee(*j)) + "?", "haggle"));
                            return;
                        }
                    }
                }
                show(gh::Dialog::confirm(gh::Dialog::Style::game, "Haggle", "Take $" + money(gh::talk::haggle_price(*j)) + " instead of $" +
                                         money(job_fee(*j)) + "?", "haggle"));
                return;
            }
            if (j) start_job(*j, false);
        } else if (purpose.rfind("jobupdate:", 0) == 0 && button == "restart") {
            if (const gh::Job* j = job_by_id(std::atoi(purpose.c_str() + 10))) start_job(*j, true);
        }
    };
    // Junkyard: used parts for the workshop car's model, one area (region) at a time.
    int yard_area = 1;
    size_t yard_pos = 0;
    gh::Camera yard_cam;
    // Enhanced Truck Yard (truckyard.h): its dressing, the rigs standing in it, and its camera.
    struct TyDraw { std::shared_ptr<gh::GpuModel> gpu; gh::Mat4 place; std::vector<std::string> hidden; float paint[4] = {0, 0, 0, 0};
                    gh::Vec3 mn, mx; int bay = -1; int car_num = 0; int sale_stall = -1; int sale_car = 0; float grime = 0; };
    std::vector<TyDraw> ty_draws;
    std::shared_ptr<gh::GpuModel> ty_dress_gpu;
    std::map<int, std::shared_ptr<gh::GpuModel>> ty_vans;  // code-built trailers by stripe color (until trailer models ship)
    gh::Camera ty_cam = gh::truckyard::overview(gh::truckyard::kStartBays), ty_from, ty_want;
    float ty_glide = 1;  // 0..1 along a camera move
    Uint64 ty_glide_at = 0;  // the ticks it was last moved on
    int ty_bay = -1;     // the bay the camera is on, -1 = the overview
    bool ty_walk = false;  // Walk Around: the side view along the rig in that bay
    std::vector<std::string> yard_hidden;  // every node except the part on show
    auto yard_scene = [&]() { static const char* n[3] = {"jyengine", "jybody", "jyrgear"}; return std::string(n[std::clamp(yard_area, 1, 3) - 1]); };
    // Enhanced (yardstock.h): the yard is rows of wrecks of any model; what's on offer for the workshop car is the
    // parts left on its model's wrecks, gathered here (enh_src: which wreck and part each came from).
    gh::PartsBank enh_yard;
    std::vector<std::pair<size_t, size_t>> enh_src;
    auto yard_bank = [&]() -> gh::PartsBank& { return settings.updated() ? enh_yard : mech()->bank(car_def.id); };
    auto gather_yard = [&]() {
        enh_yard = {};
        enh_yard.car_id = car_def.id;
        enh_src.clear();
        gh::Mechanic* m = mech();
        if (!m || !car_state) return;
        for (size_t w : gh::yardstock::wrecks_of(*m, car_def.id))
            for (size_t i = 0; i < m->wrecks[w].parts.size(); ++i) {
                enh_yard.yard.push_back(m->wrecks[w].parts[i]);
                enh_src.push_back({w, i});
            }
    };
    auto yard_list = [&]() -> std::vector<size_t> {
        gh::Mechanic* m = mech();
        if (!m || !car_state) return {};
        return gh::yard_parts(car_def, yard_bank(), yard_area);
    };
    // The junkyard (Scenes JYEngine / JYBody / JYRGear): the area's used parts lie in a row on the ground from the
    // CamFocus marker, along the camera's track (play_01 to play_02); the camera looks at the current one from
    // where the scene's own camera does.
    std::vector<std::vector<std::string>> shelf_hidden;  // per part on the shelf: every other node
    std::vector<gh::Mat4> shelf_place;
    auto part_box = [&](const std::string& node, gh::Vec3& lo, gh::Vec3& hi) {
        lo = {1e30f, 1e30f, 1e30f};
        hi = {-1e30f, -1e30f, -1e30f};
        for (const auto& dp : car.parts) {
            if (dp.node != node) continue;
            for (uint32_t i = dp.first; i < dp.first + dp.count && i < car.vertices.size(); ++i) {
                const float* v = car.vertices[i].pos;
                lo = {std::min(lo.x, v[0]), std::min(lo.y, v[1]), std::min(lo.z, v[2])};
                hi = {std::max(hi.x, v[0]), std::max(hi.y, v[1]), std::max(hi.z, v[2])};
            }
        }
        return lo.x <= hi.x;
    };
    // Camera presets (F5 front, F6 side, F7 top, F8 low, Home back to the start view) and the middle button on a part
    // to zoom to it.
    auto cam_preset = [&](int which) {
        if (!car_gpu || shop.ratchet_on() || job_showcase_until) return;
        place_car();
        switch (which) {
            case 1: cam.yaw = 3.14159f; cam.pitch = 0.12f; break;                   // front
            case 2: cam.yaw = 1.5708f; cam.pitch = 0.12f; break;                   // side
            case 3: cam.yaw = 1.5708f; cam.pitch = gh::Camera::kMaxPitch; break;    // top, the car lying across the view
            case 4: cam.yaw = 0.6f; cam.pitch = gh::Camera::kMinPitch;             // low, from below the sills
                cam.distance = std::clamp(cam.distance * 0.8f, cam.min_distance, cam.max_distance); break;
            default: break;                                                         // the start view
        }
    };
    auto zoom_to_part = [&](SDL_FPoint p) {
        if (!car_gpu || !in_view3d(p) || shop.ratchet_on() || job_showcase_until) return;
        const SDL_Rect& v = ui.current().view3d;
        float nx = (p.x - float(v.x)) / float(v.w) * 2 - 1, ny = 1 - (p.y - float(v.y)) / float(v.h) * 2;
        int hit = gh::pick_part(car, car_place, cam, view_aspect(v), nx, ny, [&](const gh::DrawPart& dp) {
            if (dp.photo_model && !show_photo_model) return false;
            return std::find(car_hidden.begin(), car_hidden.end(), dp.node) == car_hidden.end();
        });
        gh::Vec3 lo, hi;
        if (hit < 0 || !part_box(car.parts[size_t(hit)].node, lo, hi)) return;
        float r = std::max(car.radius() * 0.25f, gh::length(hi - lo) * 0.5f);
        cam.target = car_place.point((lo + hi) * 0.5f);
        cam.min_distance = std::min(cam.min_distance, r * 1.2f);
        cam.distance = std::clamp(r * 3.0f, cam.min_distance, cam.max_distance);
        sounds.play("sound/Sound16/misc/zoom1.wav");
    };
    std::function<void()> yard_rows_show;
    auto yard_wreck_rect = [&]() {  // J8: Buy Whole Wreck, bottom left in the junkyard view
        const SDL_Rect& v = ui.current().view3d;
        return SDL_FRect{float(v.x) + 6, float(v.y + v.h) - 26, 160, 20};
    };
    int yard_pick = -1;  // J8: the wreck picked in the yard (index into Mechanic.wrecks), -1 none
    auto yard_pile_rect = [&]() {  // J5: Sell Pile, bottom right in the junkyard view
        const SDL_Rect& v = ui.current().view3d;
        return SDL_FRect{float(v.x + v.w) - 124, float(v.y + v.h) - 26, 118, 20};
    };  // Enhanced: the wreck rows (set up with the lot's models below)
    float yard_part_r = 0;          // the part on show's half size (camera close-up for O1)
    gh::yardstock::Pull yard_pull;  // O1: the part being pulled off its wreck by the player, bolt by bolt
    auto yard_store_to_rect = [&]() {  // B4: Buy to Parts Bin / StoreRoom, above Sell Pile in the junkyard view
        const SDL_Rect& v = ui.current().view3d;
        return SDL_FRect{float(v.x + v.w) - 124, float(v.y + v.h) - 50, 118, 20};
    };
    auto yard_pull_rect = [&]() {   // O1: Pull It Yourself / Stop Pulling, right of Buy Whole Wreck
        const SDL_Rect& v = ui.current().view3d;
        return SDL_FRect{float(v.x) + 172, float(v.y + v.h) - 26, 116, 20};
    };
    auto yard_show = [&]() {  // lays out the shelf and points the junkyard camera at the current part
        yard_hidden.clear();
        shelf_hidden.clear();
        shelf_place.clear();
        if (settings.updated() && yard_rows_show) { yard_rows_show(); return; }
        auto list = yard_list();
        if (list.empty()) return;
        yard_pos = std::min(yard_pos, list.size() - 1);
        const auto& yard = yard_bank().yard;
        const gh::SceneMarker* p1 = scene_gpu ? scene.marker("play_01") : nullptr;
        const gh::SceneMarker* p2 = scene_gpu ? scene.marker("play_02") : nullptr;
        if (!p1 || !p2) {  // no shelf: the part on its own on black
            const gh::PartDef* d = car_def.part(yard[list[yard_pos]].id);
            gh::Vec3 lo, hi;
            for (const auto& dp : car.parts) if (!d || dp.node != d->mesh) yard_hidden.push_back(dp.node);
            if (d && part_box(d->mesh, lo, hi)) yard_cam.frame((lo + hi) * 0.5f, std::max(1.0f, gh::length(hi - lo) * 0.5f));
            return;
        }
        gh::Vec3 dir = p2->center - p1->center;
        float shelf_len = gh::length(dir);
        dir = shelf_len > 0 ? dir * (1.0f / shelf_len) : gh::Vec3{1, 0, 0};
        float along = 0;
        const gh::SceneMarker* start = scene.marker("CamFocus");
        if (!start) start = p1;
        gh::Vec3 focus = start->center;
        float focus_r = 1;
        for (size_t k = 0; k < list.size(); ++k) {
            const gh::PartDef* d = car_def.part(yard[list[k]].id);
            gh::Vec3 lo, hi;
            if (!d || !part_box(d->mesh, lo, hi)) { lo = hi = {0, 0, 0}; }
            float width = std::max(10.0f, std::fabs(dot(hi - lo, dir)));
            // Enhanced: the first part starts clear of the shelf's end post (the original put its middle on CamFocus)
            along += (k ? width * 0.55f : settings.updated() ? width * 0.55f + 8.0f : 0);
            gh::Vec3 at = start->center + dir * along;
            along += width * 0.55f;
            // CamFocus sits on the shelf's front edge: the part goes just behind it, on the shelf.
            at.z -= std::fabs(hi.z - lo.z) * 0.5f + 4.0f;
            float ground = scene.ground_height(at.x, at.z, start->max.y, start->min.y - 200.0f);
            gh::Vec3 c = (lo + hi) * 0.5f;
            shelf_place.push_back(gh::translate({at.x - c.x, ground - lo.y, at.z - c.z}));
            std::vector<std::string> hide;
            for (const auto& dp : car.parts) if (!d || dp.node != d->mesh) hide.push_back(dp.node);
            shelf_hidden.push_back(std::move(hide));
            if (k == yard_pos) { focus = {at.x, ground + (hi.y - lo.y) * 0.5f, at.z}; focus_r = std::max(1.0f, gh::length(hi - lo) * 0.5f); }
        }
        // The scene camera's angle (Camera01 relative to its target), distance enough to show the part.
        gh::Vec3 off{-1, 1, 1};
        if (!scene.cameras.empty()) off = scene.cameras[0].position - scene.cameras[0].target;
        float dist = gh::length(off);
        yard_cam.frame(focus, focus_r);
        if (dist > 0) {
            yard_cam.pitch = std::asin(std::clamp(off.y / dist, -1.0f, 1.0f));
            yard_cam.yaw = std::atan2(off.z, off.x);
            yard_cam.distance = std::max(dist, focus_r * 2.6f);
            if (settings.updated()) {
                // Enhanced: the scene camera's angle sits inside the shelf's end post and looks along the row, so
                // the neighbors cover the part on show. Look at it face on from in front of the shelf instead,
                // a little from above, far enough back to show it whole with its neighbors at the sides.
                yard_cam.yaw = std::atan2(dir.x, -dir.z);  // across the row, toward the camera track's side
                if (std::sin(yard_cam.yaw) * (p1->center.z - focus.z) < 0) yard_cam.yaw += 3.14159265f;
                yard_cam.pitch = 0.5f;
                yard_cam.distance = std::max(80.0f, focus_r * 4.0f);
            }
        }
    };
    // What the yard asks for a part: its used price, less today's JunkYard day (J6, Enhanced).
    auto yard_cost = [&](const gh::PartDef& d, const gh::OwnedPart& op) {
        const float base = gh::yard_price(d, op);
        if (!settings.updated() || !mech()) return base;
        return std::max(1.0f, std::round(base * gh::yardstock::day_rate(gh::yardstock::YardDay(mech()->yard_day), int(d.region)) * 100.0f) / 100.0f);
    };
    auto yard_answer = [&](const std::string& purpose, const std::string& button) {
        if (purpose.rfind("yard:", 0) != 0 || button != "yes" || !car_state || !mech()) return;
        auto list = yard_list();
        size_t k = size_t(std::atoi(purpose.c_str() + 5));
        auto& yard = yard_bank().yard;
        if (k >= list.size() || list[k] >= yard.size()) return;
        gh::OwnedPart op = yard[list[k]];
        const gh::PartDef* d = car_def.part(op.id);
        if (!d) return;
        const bool to_store = buy_to_store_on();
        if (to_store) {
            const std::string why = gh::storeroom::room_for(store_for, *mech(), *d);
            if (!why.empty()) { show(gh::Dialog::message(gh::Dialog::Style::game, "StoreRoom", why)); return; }
        }
        if (!spend(yard_cost(*d, op))) return;
        if (settings.updated() && list[k] < enh_src.size()) {
            if (enh_src[list[k]].first < mech()->wrecks.size() && mech()->wrecks[enh_src[list[k]].first].rare && d->custom)
                gh::add_stat(*mech(), "yard_rares");  // J7: a rare find bought
            gh::yardstock::take(*mech(), enh_src[list[k]].first, enh_src[list[k]].second);
            gather_yard();
        } else {
            yard.erase(yard.begin() + long(list[k]));
        }
        if (to_store) {
            op.car_id = car_def.id;
            gh::storeroom::put(store_for, *mech(), op, "junkyard");
        } else {
            shop.bin.push_back({op.id, op.condition, true, op.wiggle, 0});
        }
        gh::add_stat(*mech(), "parts_bought");
        gh::add_stat(*mech(), "yard_parts");
        gh::add_stat(*mech(), "spent_parts", int(yard_cost(*d, op)));
        sounds.play("sound/Sound16/misc/cashreg.wav");
        save_mech();
        yard_show();
    };
    // Car lot: the mechanic's cars waiting outside (the workshop holds one at a time).
    size_t lot_pos = 0;
    auto lot_full = [&]() {
        gh::Mechanic* m = mech();
        return m && int(m->lot_cars().size()) >= m->lot_size(settings.updated()) && m->workshop_car();
    };
    auto lot_full_msg = [&]() {
        show(gh::Dialog::message(gh::Dialog::Style::game, "* Car Lot Full *",
                                 settings.lot_updated() && mech() && gh::lot_space_price(mech()->lot_spaces) > 0
                                     ? "Your Car Lot is full. Auction some of your cars or buy more spaces." : "Your Car Lot is full. Auction some of your cars to make room."));
    };
    // The other lot cars, each in its own slot like the original's lot (0x42acc9 walks the camera along them).
    struct LotCar {
        std::shared_ptr<gh::GpuModel> gpu;
        std::vector<std::string> hidden;
        gh::Mat4 place;
        float paint[4] = {0, 0, 0, 0};
        std::shared_ptr<SDL_GPUTexture> tex;
        std::shared_ptr<SDL_GPUTexture> fin;  // the finish per panel (F3), when it has one
        int finish = 0;
        float paint2[3] = {-1, -1, -1};  // the second paint color (color-shift), r < 0 = none
        std::map<std::string, std::array<float, 4>> tints;  // a bike's painted frame
        std::vector<gh::PartLook> looks;                    // OwnedCar.look part by part
        int glow = -1;                                      // underglow color (chart index)
        gh::Vec3 mn, mx;  // the model's bounds, for its shadow
        float rest = 0;   // what stands on the ground (gh::rest_height)
        size_t k = 0;     // its place in the lot
        bool towed = false;  // H1: hitched behind the car in lot space k (hitch.h)
        float grime = 0;     // P1 look 3: road grime from hauling (haul::grime)
        std::shared_ptr<gh::StanceDraw> stance;  // Enhanced wheels and stance (stance.h), when it has any
    };
    std::vector<LotCar> lot_extra;
    struct LotModel { gh::Model model; std::shared_ptr<gh::GpuModel> gpu; gh::CarDef def; bool def_ok = false; };
    std::map<std::string, std::unique_ptr<LotModel>> lot_models;  // by folder; cleared when the art changes
    auto lot_load = [&](const std::string& folder) -> LotModel* {
        auto& lm = lot_models[folder];
        if (!lm) {
            lm = std::make_unique<LotModel>();
            std::string err;
            if (!gh::load_model(pack_for(folder), "cars/" + folder + "/" + folder + ".gltf", lm->model, err, draw.upscaled())) {
                SDL_Log("lot car: %s", err.c_str());
                return nullptr;
            }
            lm->def_ok = gh::load_cardef(pack_for(folder), folder, lm->def, err);
            if (lm->def_ok && settings.updated()) gh::light_dash(lm->model, lm->def);  // L5: dash lights at night
            lm->gpu = r3d.upload(lm->model);
        }
        return lm->gpu ? lm.get() : nullptr;
    };
    // Everything a parked lot car needs to draw, but where it stands.
    auto lot_make = [&](const gh::OwnedCar& c, LotModel* lm, LotCar& lc) {
        lc.gpu = lm->gpu;
        lc.grime = mech() ? gh::haul::grime(*mech(), c.career_num) : 0.0f;
        if (lm->def_ok) {
            gh::Auto a(lm->def);
            std::vector<gh::FittedPart> parts;
            for (const auto& p : c.parts) parts.push_back({p.id, p.condition, p.bolted, p.wiggle, p.bolts_out, p.size, p.wide, p.lib});
            a.set_fitted(parts);
            lc.hidden = a.hidden_nodes();
        }
        lc.rest = lm->def_ok && settings.updated() ? gh::rest_height(lm->model, lc.hidden, aftermarket_meshes(lm->def)) : lm->model.min.y;
        lc.mn = lm->model.min;
        lc.mx = lm->model.max;
        if (lm->def_ok && settings.updated()) {  // lifted, lowered, big tires (stance.h)
            auto sd = std::make_shared<gh::StanceDraw>();
            gh::stance_draw(lm->model, lm->def, gh::stance_of(lm->def, c.parts), *sd);
            if (sd->any) { lc.mx.y += sd->top_rise; lc.stance = sd; }
        }
        if (!paint_colors.empty()) {
            const auto& col = paint_colors[size_t(c.paint % int(paint_colors.size()))];
            lc.paint[0] = col[0]; lc.paint[1] = col[1]; lc.paint[2] = col[2]; lc.paint[3] = 1;
        }
        lc.finish = c.finish;
        if (c.paint2 >= 0 && !paint_colors.empty()) {
            const auto& c2 = paint_colors[size_t(c.paint2 % int(paint_colors.size()))];
            lc.paint2[0] = c2[0]; lc.paint2[1] = c2[1]; lc.paint2[2] = c2[2];
        }
        if (settings.updated() && (c.look.any() || (lm->def_ok && lm->def.interior_color >= 0)))
            lc.looks = gh::build_part_looks(lm->model, lm->def_ok ? &lm->def : nullptr, c.look, {lc.paint[0], lc.paint[1], lc.paint[2]}, paint_colors);
        lc.glow = settings.updated() ? c.look.glow : -1;
        gh::PaintTex pt;
        if (!pt.load(paint_path(c))) pt.fill({lc.paint[0], lc.paint[1], lc.paint[2]});
        if (settings.lot_updated() && gh::lot_dust(c.parked) > 0) pt.dust(lm->model, gh::lot_dust(c.parked), uint32_t(c.career_num * 131 + c.car_id));
        lc.tex = r3d.upload_texture(pt.img);
        if (settings.updated()) {  // its finish per panel (F3)
            gh::FinishMap fm;
            if (fm.load(paint_path(c) + ".finish.png") && !fm.img.rgba.empty()) lc.fin = r3d.upload_texture(fm.img);
        }
    };
    // H1: what `tow` pulls in the lot, with the tow vehicle's move along its length (shift) so the pair's back stays in
    // the space, where the trailer's front sits (dx, the tow's model x minus the trailer's) and half the pair's length.
    struct LotPair { const gh::OwnedCar* t = nullptr; LotModel* tm = nullptr; float shift = 0, dx = 0, half = 0; };
    auto lot_pair = [&](const gh::OwnedCar& tow, const gh::CarDef* td, const gh::Vec3& tmn, const gh::Vec3& tmx, LotPair& out) {
        gh::Mechanic* m = mech();
        if (!m || !settings.updated()) return false;
        const gh::OwnedCar* t = gh::towed_behind(*m, tow);
        const gh::CarInfo* info = t ? gh::find_car(car_infos, t->car_id) : nullptr;
        LotModel* tm = info ? lot_load(info->folder) : nullptr;
        if (!tm) return false;
        // the models' front is -x: the hitch is at the tow vehicle's max x, the trailer's coupler at its min x
        const float len = tmx.x - tmn.x;
        const bool fifth = tm->def_ok && tm->def.kind_id == "semi_trailer";
        const float front = fifth ? tmx.x - len * gh::kFifthWheelBack : tmx.x + gh::kHitchGap;
        out.t = t;
        out.tm = tm;
        out.dx = front - tm->model.min.x;
        if (td && td->has_hitch && tm->def_ok && tm->def.has_hitch)  // both marked (ball and coupler, fifth wheel and kingpin)
            out.dx = td->hitch[0] - tm->def.hitch[0];
        const float end = std::max(tmx.x, out.dx + tm->model.max.x);
        out.half = (end - tmn.x) / 2;
        out.shift = tmx.x - end;  // the pair's back where the tow vehicle's was: the nose reaches into the lane, not over the curb
        return true;
    };
    // The trailer, placed off its tow vehicle (which stands at `place` on `rest`, center z `cz`).
    auto lot_add_towed = [&](const LotPair& lp, const gh::Mat4& place, float rest, float cz, size_t k) {
        LotCar tc;
        lot_make(*lp.t, lp.tm, tc);
        tc.place = place * gh::translate({lp.dx, rest - tc.rest, cz - lp.tm->model.center().z});
        tc.k = k;
        tc.towed = true;
        lot_extra.push_back(std::move(tc));
    };
    lot_shown_pair = [&](float& shift, float& half) {
        gh::Mechanic* m = mech();
        if (!m || !car_gpu) return false;
        auto lot = m->lot_cars();
        if (lot_pos >= lot.size()) return false;
        LotPair lp;
        if (!lot_pair(*lot[lot_pos], &car_def, car.min, car.max, lp)) return false;
        shift = lp.shift;
        half = lp.half;
        return true;
    };
    auto lot_build_extra = [&](const std::vector<gh::OwnedCar*>& lot) {
        lot_extra.clear();
        auto slots = scene_gpu ? scene.car_slots() : std::vector<const gh::SceneMarker*>{};
        for (size_t k = 0; k < lot.size() && k < slots.size() + size_t(lot_row2_shown); ++k) {
            const gh::OwnedCar& c = *lot[k];
            if (k == lot_pos) {  // the car on show draws itself; only what it pulls goes here
                LotPair lp;
                if (car_gpu && lot_pair(c, &car_def, car.min, car.max, lp)) lot_add_towed(lp, car_place, car_rest, car.center().z, k);
                continue;
            }
            const gh::CarInfo* info = gh::find_car(car_infos, c.car_id);
            LotModel* lm = info ? lot_load(info->folder) : nullptr;
            if (!lm) continue;
            LotCar lc;
            lot_make(c, lm, lc);
            gh::Vec3 mc = lm->model.center();
            bool turned = false;
            if (!lot_slot_place(k, mc, lc.rest, lc.place, turned)) continue;
            lc.k = k;
            if (const float lean = lm->def_ok && !lm->def.upright ? gh::kind_profile(lm->def).lean : 0.0f; lean > 0)  // parked bikes lean on the kickstand, as in place_car
                lc.place = lc.place * gh::translate({0, lc.rest, mc.z}) * gh::rotate({1, 0, 0}, lean) *
                           gh::translate({0, -lc.rest, -mc.z});
            if (lm->def_ok && lm->def.kind == gh::VehicleKind::bike) {
                if (c.frame >= 0 && !paint_colors.empty()) {
                    const auto& fc = paint_colors[size_t(c.frame % int(paint_colors.size()))];
                    lc.tints[gh::kFrameNode] = {fc[0], fc[1], fc[2], 1};
                }
            }
            LotPair lp;
            const bool pair = lot_pair(c, lm->def_ok ? &lm->def : nullptr, lm->model.min, lm->model.max, lp);
            if (pair) lc.place = lc.place * gh::translate({lp.shift, 0, 0});
            const gh::Mat4 tow_place = lc.place;
            const float tow_rest = lc.rest;
            lot_extra.push_back(std::move(lc));
            if (pair) lot_add_towed(lp, tow_place, tow_rest, mc.z, k);
        }
    };
    auto lot_show = [&]() {  // loads the lot car on show (or empties the view)
        gh::Mechanic* m = mech();
        auto lot = m ? m->lot_cars() : std::vector<gh::OwnedCar*>{};
        lot_extra.clear();
        lot_row2_shown = m && settings.lot_updated() ? std::clamp(m->lot_spaces, 0, gh::kLotRow2Spaces) : 0;
        if (lot.empty()) { place_slot = 0; show_owned(nullptr, false); return; }
        lot_pos = std::min(lot_pos, lot.size() - 1);
        place_slot = int(lot_pos);
        show_owned(lot[lot_pos], false);
        lot_build_extra(lot);
    };
    // H1: the next lot car the car on show can hitch to (either way round), starting from hitch_next.
    auto hitch_find = [&](gh::OwnedCar*& tow, gh::OwnedCar*& t, size_t& at) {
        gh::Mechanic* m = mech();
        if (!m || !settings.updated() || !car_gpu) return false;
        auto lot = m->lot_cars();
        if (lot_pos >= lot.size()) return false;
        gh::OwnedCar* c = lot[lot_pos];
        if (!gh::can_pull(car_def, &pack) && !gh::is_towable(car_def)) return false;
        for (size_t i = 0; i < lot.size(); ++i) {
            const size_t k = (hitch_next + i) % lot.size();
            if (k == lot_pos) continue;
            gh::OwnedCar* o = lot[k];
            if (gh::towed_behind(*m, *o)) continue;
            const gh::CarInfo* info = gh::find_car(car_infos, o->car_id);
            LotModel* om = info ? lot_load(info->folder) : nullptr;
            if (!om || !om->def_ok) continue;
            if (gh::can_tow(car_def, om->def, &pack).ok) { tow = c; t = o; at = k; return true; }
            if (gh::can_tow(om->def, car_def, &pack).ok) { tow = o; t = c; at = k; return true; }
        }
        return false;
    };
    // H1: Hitch Up shows on a car that has something in the lot to hitch to; Unhitch on a pair.
    auto hitch_shown = [&]() {
        gh::Mechanic* m = mech();
        if (!m || !settings.updated() || lot_overview || !car_gpu) return false;
        auto lot = m->lot_cars();
        if (lot_pos >= lot.size()) return false;
        if (gh::towed_behind(*m, *lot[lot_pos])) return true;
        gh::OwnedCar *tow = nullptr, *t = nullptr;
        size_t at = 0;
        return hitch_find(tow, t, at);
    };
    auto hitch_click = [&]() {
        gh::Mechanic* m = mech();
        if (!m) return;
        auto lot = m->lot_cars();
        if (lot_pos >= lot.size()) return;
        gh::OwnedCar* c = lot[lot_pos];
        if (gh::towed_behind(*m, *c)) {  // Unhitch: the trailer needs a space of its own
            if (int(lot.size()) >= m->lot_size(settings.updated())) {
                show(gh::Dialog::message(gh::Dialog::Style::game, "Car Lot", "There's no free space to park it. Sell a car or buy more spaces first."));
                return;
            }
            gh::unhitch(*m, *c);
            save_mech_raw();
            lot_show();
            return;
        }
        gh::OwnedCar *tow = nullptr, *t = nullptr;
        size_t at = 0;
        if (!hitch_find(tow, t, at) || !gh::hitch(*m, *tow, *t)) return;
        hitch_next = at + 1;
        save_mech_raw();
        auto now = m->lot_cars();
        for (size_t j = 0; j < now.size(); ++j)
            if (now[j] == tow) lot_pos = j;
        lot_show();
    };
    // G3 hauling (haul.h): own semis run loads with hired drivers. Defs by car id for the day hook (sleeper, trailers).
    std::map<int, gh::CarDef> haul_defs;
    auto haul_def = [&](int car_id) -> const gh::CarDef* {
        auto it = haul_defs.find(car_id);
        if (it != haul_defs.end()) return &it->second;
        const gh::CarInfo* ci = gh::find_car(car_infos, car_id);
        gh::CarDef d;
        std::string err;
        if (!ci || !gh::load_cardef(pack_for(ci->folder), ci->folder, d, err)) return nullptr;
        return &(haul_defs[car_id] = std::move(d));
    };
    auto haul_is_rig = [&](const gh::OwnedCar& c) {
        const gh::CarInfo* ci = gh::find_car(car_infos, c.car_id);
        return ci && ci->kind_id == "rig" && !c.job_car;
    };
    // The trailer hitched behind a rig and its type; "any" = none of yours (the shipper's own trailer).
    auto haul_trailer = [&](gh::Mechanic& m, const gh::OwnedCar& rig, int& cn) -> std::string {
        cn = 0;
        for (const auto& c : m.cars)
            if (c.towed_by == rig.career_num && !c.job_car)
                if (const gh::CarInfo* ci = gh::find_car(car_infos, c.car_id); ci && ci->kind_id == "semi_trailer") {
                    cn = c.career_num;
                    return gh::haul::trailer_type(ci->folder);
                }
        return "any";
    };
    auto haul_sleeper = [&](const gh::OwnedCar& rig) {
        const gh::CarDef* d = haul_def(rig.car_id);
        if (!d) return false;
        for (const auto& p : d->parts)
            if (p.name.find("Sleeper") != std::string::npos &&
                std::any_of(rig.parts.begin(), rig.parts.end(), [&](const gh::OwnedPart& o) { return o.id == p.id; })) return true;
        return false;
    };
    auto haul_part_names = [&](const gh::OwnedCar& c) {
        std::vector<std::string> out;
        if (const gh::CarDef* d = haul_def(c.car_id))
            for (const auto& o : c.parts)
                if (o.bolted)
                    for (const auto& p : d->parts) if (p.id == o.id) out.push_back(p.name);
        return out;
    };
    gh::haul::Load haul_first;  // A3: the first load, between its two boxes
    // 0..1: how well kept the rig is (its parts' condition), and whether it is road ready (every part on).
    auto haul_condition = [&](const gh::OwnedCar& rig) {
        if (rig.parts.empty()) return 0.0f;
        float sum = 0;
        for (const auto& p : rig.parts) sum += float(p.condition) / 3.0f;
        return sum / float(rig.parts.size());
    };
    auto haul_ready = [&](const gh::OwnedCar& rig) {
        const gh::CarDef* d = haul_def(rig.car_id);
        if (!d) return false;
        size_t stock = 0;
        for (const auto& p : d->parts) stock += !p.custom;
        size_t on = 0;
        for (const auto& p : rig.parts) on += p.bolted;
        return on >= stock && haul_condition(rig) >= 0.3f;
    };
    gh::OwnedCar* haul_car_of = nullptr;  // the rig whose Haul Board is open (set by the Truck Yard button)
    // The Haul Board box chain for the semi on show: who drives it and what's on the road, then driver replies to
    // hire, a driver for this rig, loads to pick (when you pick them yourself), and the pick switch.
    auto haul_office = [&](gh::Mechanic& m, gh::OwnedCar* rigp) {  // rigp: the rig on show, nullptr = the yard office
        const int day = gh::cal::day(m);
        const std::string drv = rigp ? gh::haul::driver_of(m, rigp->career_num) : std::string();
        std::string t;
        for (const auto& tr : gh::haul::trips(m)) {
            std::string who = tr.driver;
            for (const auto& s : m.staff) if (s.id == tr.driver) who = s.name;
            t += (t.empty() ? "" : "\n") + who + " is hauling " + tr.load.cargo + " to " + tr.load.to + ", back on day " + std::to_string(tr.due + tr.late) + ".";
        }
        if (t.empty()) t = "No rigs on the road.";
        const gh::Staff* me = nullptr;
        for (const auto& s : m.staff) if (s.id == drv) me = &s;
        if (rigp) t += "\n" + std::string(me ? me->name + " drives this rig. " + gh::staff::skill_hint(*me, std::max(0, day - me->hired_day)) : "Nobody drives this rig yet.");
        int tcn = 0;
        const std::string tt = rigp ? haul_trailer(m, *rigp, tcn) : std::string("any");
        if (rigp) t += tt == "any" ? " No trailer of yours is hitched, so it hauls in the shipper's trailer (they keep a cut)." : " It pulls a " + gh::haul::type_label(tt) + ".";
        if (rigp && !haul_ready(*rigp)) t += "\nIt isn't road ready: every stock part has to be on, and in fair shape.";
        const size_t nb = gh::haul::board(m).size(), nd = gh::haul::drivers(m).size();
        t += "\n" + std::to_string(nb) + (nb == 1 ? " load" : " loads") + " on the board. " + std::to_string(nd) + (nd == 1 ? " driver" : " drivers") + " on the payroll.";
        if (const gh::Staff* dsp = gh::haul::dispatcher(m)) t += " " + dsp->name + " runs dispatch.";
        show(gh::Dialog::confirm(gh::Dialog::Style::game, "Haul Board", t + "\nOpen the road map?", "haulmap"));
        for (const auto* s : gh::haul::drivers(m))  // E2/D3: check-ins waiting on you (yes = the first answer)
            for (const auto& q : s->waiting) {
                const std::string purpose = "haulask:" + s->id + ":" + q.id;
                if (const gh::talk::Person* face = talk_lib.person(s->person); face && !face->portraits.empty())
                    show(gh::Dialog::job("Check-in", q.question, gh::talk::portrait(*face, q.id.rfind("brk_", 0) == 0 ? "worried" : "neutral", pack), "", "",
                                         purpose, {"yes", "no"}, s->name));
                else show(gh::Dialog::confirm(gh::Dialog::Style::game, "Check-in", q.question, purpose));
            }
        if (gh::haul::first_load_due(m) && gh::haul::drivers(m).empty() && (rigp && haul_ready(*rigp)) && !gh::haul::on_road(m, rigp->career_num)) {
            haul_first = gh::haul::first_load(m, day, tt, [] { return SDL_randf(); });
            show(gh::Dialog::confirm(gh::Dialog::Style::game, "Your first load", "A shipper in Millbrook needs " + (haul_first.cargo.empty() ? std::string() : char(std::tolower(haul_first.cargo[0])) + haul_first.cargo.substr(1)) + " taken to " + haul_first.to +
                                     " today, and no driver is on the payroll yet. It pays $" + money(haul_first.pay) + ".\nDrive it yourself?",
                                     "haulfirst:" + std::to_string(rigp->career_num)));
        }
        if (const auto da = gh::haul::dispatcher_ads(m); !da.empty() && !gh::haul::dispatcher(m)) {  // F3
            const auto& a = da.front();
            const std::string q = a.who.name + " answered your dispatcher ad.\nAsks $" + money(a.who.base_pay) +
                                  " a week to pick every load, take the drivers' calls and keep the books.\nHire them?";
            if (const gh::talk::Person* face = talk_lib.person(a.who.person); face && !face->portraits.empty())
                show(gh::Dialog::job("Help Wanted", q, gh::talk::portrait(*face, "happy", pack), "", "$" + money(a.who.base_pay), "hauldsp:0", {"yes", "no"}, a.who.name));
            else show(gh::Dialog::confirm(gh::Dialog::Style::game, "Help Wanted", q, "hauldsp:0"));
        }
        for (const auto& a : gh::haul::driver_ads(m)) {
            const bool greedy = a.who.base_pay > gh::haul::kFairBase * 1.5f;
            const std::string q = a.who.name + " answered your driver ad.\nAsks $" + money(a.who.base_pay) + " a load and " +
                                  std::to_string(int(std::lround(a.who.share * 100))) + "% of the pay" + (greedy ? " (far more than usual)" : "") + ".\nHire them?";
            if (const gh::talk::Person* face = talk_lib.person(a.who.person); face && !face->portraits.empty())
                show(gh::Dialog::job("Help Wanted", q, gh::talk::portrait(*face, greedy ? "smug" : "happy", pack), "", "$" + money(a.who.base_pay),
                                     "haulhire:" + a.who.id, {"yes", "no"}, a.who.name));
            else show(gh::Dialog::confirm(gh::Dialog::Style::game, "Help Wanted", q, "haulhire:" + a.who.id));
        }
        if (!me && rigp)
            for (const auto* s : gh::haul::drivers(m))
                if (std::none_of(m.cars.begin(), m.cars.end(), [&](const gh::OwnedCar& c) { return gh::haul::driver_of(m, c.career_num) == s->id; })) {
                    show(gh::Dialog::confirm(gh::Dialog::Style::game, "Haul Board", "Put " + s->name + " in this rig?", "haulassign:" + s->id + ":" + std::to_string(rigp->career_num)));
                    break;
                }
        if (me && rigp && gh::haul::player_picks(m) && !gh::haul::dispatcher(m) && !gh::haul::on_road(m, rigp->career_num) && haul_ready(*rigp)) {
            auto b = gh::haul::board(m);
            const bool sleeper = haul_sleeper(*rigp);
            for (int k = 0; k < 3; ++k) {
                const int i = gh::haul::best_load(b, tt, sleeper);
                if (i < 0) break;
                const auto& l = b[size_t(i)];
                show(gh::Dialog::confirm(gh::Dialog::Style::game, "Haul Board", std::string(gh::haul::run_label(l.run)) + " run, " + std::to_string(l.days) +
                     (l.days == 1 ? " day: " : " days: ") + l.cargo + " from " + l.from + " to " + l.to + (l.kind.empty() ? "" : " (" + l.kind + ")") +
                     ". Pays $" + money(l.pay) + ".\nSend " + me->name + "?", "haulload:" + std::to_string(rigp->career_num) + ":" + std::to_string(l.id)));
                b.erase(b.begin() + i);
            }
        }
        if (!gh::haul::dispatcher(m))
        show(gh::Dialog::confirm(gh::Dialog::Style::game, "Haul Board", gh::haul::player_picks(m) ? "You pick every load. Let the drivers pick their own again?"
                                                                                                : "Drivers pick the best load for their rig on their own. Pick every load yourself instead?",
                                 "haulpick"));
    };
    // Enhanced JunkYard rows (V4 pick and pull, yardscene.h): every wreck drawn in its slot with only the parts it
    // still has, on cinder blocks; the camera walks the lane to the part on show, lit up gold.
    struct YardDraw {
        LotModel* lm = nullptr;
        std::vector<std::string> hidden;
        gh::Mat4 place;
        std::shared_ptr<SDL_GPUTexture> tex;
        std::shared_ptr<gh::GpuModel> blocks;
        size_t wreck = 0;
        float rest = 0;
    };
    std::vector<YardDraw> yard_draws;
    std::shared_ptr<gh::GpuModel> yard_dress_gpu;
    std::map<std::string, std::shared_ptr<SDL_GPUTexture>> yard_tex;  // weathered paint per wreck (slot, model, restock)
    std::map<std::string, std::array<float, 4>> yard_lit;              // the part on show, lit up
    int yard_draw_on = -1;                                              // its wreck's draw
    auto lot_model = [&](const gh::CarInfo& info) -> LotModel* {
        auto& lm = lot_models[info.folder];
        if (!lm) {
            lm = std::make_unique<LotModel>();
            std::string err;
            if (!gh::load_model(pack_for(info.folder), "cars/" + info.folder + "/" + info.folder + ".gltf", lm->model, err, draw.upscaled())) {
                SDL_Log("yard wreck: %s", err.c_str());
                return nullptr;
            }
            lm->def_ok = gh::load_cardef(pack_for(info.folder), info.folder, lm->def, err);
            lm->gpu = r3d.upload(lm->model);
        }
        return lm->gpu && lm->def_ok ? lm.get() : nullptr;
    };
    // Enhanced Truck Yard: the dressing, other haulers' rigs and trailers in their stalls, your rigs in your bays.
    auto ty_van = [&](int stripe) {
        auto& v = ty_vans[stripe];
        if (!v) v = r3d.upload(gh::truckyard::make_van(stripe));
        return v;
    };
    // Your rigs and loose trailers in bay order (bay k = index k). A trailer rides behind its rig when that rig is in
    // the yard too; one whose rig is in the Workshop stands in a bay of its own. Out hauling = not in the yard.
    auto ty_sold_now = [&](gh::Mechanic& m) {  // stalls whose used rig you bought, until another hauler parks there
        std::vector<int> out;
        const int today = gh::cal::day(m);
        for (const auto& [stall, day] : m.ty_sold)
            if (today - day < gh::truckyard::kRestockDays) out.push_back(stall);
        return out;
    };
    auto ty_bay_cars = [&]() {
        gh::Mechanic* m = mech();
        return m ? gh::truckyard::bay_cars(*m) : std::vector<gh::OwnedCar*>{};
    };
    auto ty_build = [&]() {
        namespace ty = gh::truckyard;
        gh::Mechanic* m = mech();
        ty_draws.clear();
        if (!m || !r3d.ok()) return;
        const std::vector<int> sold = ty_sold_now(*m);
        ty_dress_gpu = r3d.upload(ty::make_dressing(m->truck_bays, sold));
        static const float paints[8][3] = {{0.62f, 0.1f, 0.1f}, {0.12f, 0.25f, 0.55f}, {0.9f, 0.9f, 0.92f}, {0.08f, 0.08f, 0.09f},
                                           {0.15f, 0.4f, 0.22f}, {0.85f, 0.55f, 0.1f}, {0.45f, 0.47f, 0.5f}, {0.55f, 0.1f, 0.35f}};
        std::vector<const gh::CarInfo*> rigs;
        for (const auto& ci : car_infos) if (ci.kind_id == "rig") rigs.push_back(&ci);
        auto stock_hidden = [&](const LotModel& lm) {
            gh::Auto a(lm.def);
            std::vector<gh::FittedPart> parts;
            for (const auto& d : lm.def.parts) if (!d.custom) parts.push_back({d.id, 3, true, 0, 0});
            a.set_fitted(parts);
            return a.hidden_nodes();
        };
        std::vector<const gh::CarInfo*> trailers;  // the semis thread's trailer models, when shipped
        for (const auto& ci : car_infos) if (ci.kind_id == "semi_trailer") trailers.push_back(&ci);
        auto add_van = [&](int row, int k, float behind, int stripe, bool towed) {
            if (!trailers.empty())  // a real trailer model, stock and in a plain hauler's color
                if (LotModel* tl = lot_model(*trailers[size_t(row * 17 + k * 5 + stripe) % trailers.size()])) {
                    TyDraw d;
                    d.gpu = tl->gpu;
                    d.mn = tl->model.min; d.mx = tl->model.max;
                    d.place = towed ? ty::behind_place(row, k, behind, d.mn, d.mx, tl->model.min.y, 20)
                                    : ty::stall_place(row, k, d.mn, d.mx, tl->model.min.y);
                    d.hidden = stock_hidden(*tl);
                    static const float looks[5][3] = {{0.92f, 0.92f, 0.93f}, {0.75f, 0.77f, 0.8f}, {0.62f, 0.1f, 0.1f}, {0.12f, 0.25f, 0.55f}, {0.9f, 0.9f, 0.88f}};
                    for (int c = 0; c < 3; ++c) d.paint[c] = looks[stripe % 5][c];
                    d.paint[3] = 1;
                    ty_draws.push_back(d);
                    return;
                }
            TyDraw d;
            d.gpu = ty_van(stripe);
            const gh::Vec3 mn{-500, 0, -78}, mx{500, 252, 78};
            d.place = towed ? ty::behind_place(row, k, behind, mn, mx, 0, 20) : ty::stall_place(row, k, mn, mx, 0);
            d.mn = mn; d.mx = mx;
            ty_draws.push_back(d);
        };
        auto add_rig = [&](const gh::CarInfo& info, int row, int k, const float* col, const gh::OwnedCar* own) -> float {
            LotModel* lm = lot_model(info);
            if (!lm) return 0;
            TyDraw d;
            d.gpu = lm->gpu;
            d.mn = lm->model.min; d.mx = lm->model.max;
            d.place = ty::stall_place(row, k, d.mn, d.mx, lm->model.min.y);
            if (own) {
                gh::Auto a(lm->def);
                std::vector<gh::FittedPart> parts;
                for (const auto& p : own->parts) parts.push_back({p.id, p.condition, true, p.wiggle, 0, p.size, p.wide, p.lib});
                a.set_fitted(parts);
                d.hidden = a.hidden_nodes();
                if (own->paint >= 0 && size_t(own->paint) < paint_colors.size())
                    for (int c = 0; c < 3; ++c) d.paint[c] = paint_colors[size_t(own->paint)][size_t(c)];
                d.paint[3] = 1;
                d.bay = k;
                d.car_num = own->career_num;
                d.grime = gh::haul::grime(*m, own->career_num);  // road grime from hauling (P1)
            } else {
                d.hidden = stock_hidden(*lm);
                for (int c = 0; c < 3; ++c) d.paint[c] = col[c];
                d.paint[3] = 1;
            }
            ty_draws.push_back(d);
            return d.mx.x - d.mn.x;
        };
        // your rigs and trailers, in bay order (a trailer hitched to a rig parks behind it)
        int bay = 0;
        for (gh::OwnedCar* cp : ty_bay_cars()) {
            gh::OwnedCar& c = *cp;
            const gh::CarInfo* info = gh::find_car(car_infos, c.car_id);
            if (!info) { ++bay; continue; }
            const float len = add_rig(*info, 0, bay, paints[0], &c);
            for (auto& t : m->cars)
                if (t.towed_by == c.career_num && !t.in_workshop && !t.job_car)
                    if (const gh::CarInfo* ti = gh::find_car(car_infos, t.car_id)) {
                        if (LotModel* tl = lot_model(*ti)) {
                            TyDraw d;
                            d.gpu = tl->gpu;
                            d.mn = tl->model.min; d.mx = tl->model.max;
                            d.place = ty::behind_place(0, bay, len, d.mn, d.mx, tl->model.min.y, 20);
                            d.car_num = t.career_num;
                            d.bay = bay;
                            d.grime = gh::haul::grime(*m, t.career_num);
                            ty_draws.push_back(d);
                        }
                    }
            ++bay;
        }
        // other haulers' rigs as scenery (the same every visit)
        for (int row = 0; row < 2; ++row)
            for (int k = 0; k < ty::kStalls; ++k) {
                const ty::Scenery sc = ty::scenery_at(row, k, m->truck_bays, sold);
                if (sc.kind == 0) continue;
                if (sc.kind == 3 || rigs.empty()) { add_van(row, k, 0, sc.van, false); continue; }
                const gh::CarInfo& ri = *rigs[size_t(row * 31 + k * 7) % rigs.size()];
                const size_t at = ty_draws.size();
                const float len = add_rig(ri, row, k, paints[sc.paint], nullptr);
                if (sc.for_sale && ty_draws.size() > at) { ty_draws[at].sale_stall = ty::stall_id(row, k); ty_draws[at].sale_car = ri.id; }
                if (sc.kind == 1 && len > 0) add_van(row, k, len, sc.van, true);
            }
        SDL_Log("truck yard: %d bays, %zu draws, %zu rig models", m->truck_bays, ty_draws.size(), rigs.size());
    };
    // Truck Yard actions on the bay the camera is on: the vehicle there, glides, hitching and moving it to the Workshop.
    auto ty_car = [&]() -> gh::OwnedCar* {
        auto cars = ty_bay_cars();
        return ty_bay >= 0 && size_t(ty_bay) < cars.size() ? cars[size_t(ty_bay)] : nullptr;
    };
    auto ty_go = [&](int bay) {
        ty_bay = bay;
        ty_walk = false;
        ty_from = ty_cam;
        ty_want = bay < 0 ? gh::truckyard::overview(mech() ? mech()->truck_bays : 4) : gh::truckyard::bay_view(bay);
        ty_glide = 0;
        ty_glide_at = SDL_GetTicks();
    };
    auto ty_def = [&](const gh::OwnedCar& c) -> const gh::CarDef* {
        const gh::CarInfo* info = gh::find_car(car_infos, c.car_id);
        LotModel* lm = info ? lot_load(info->folder) : nullptr;
        return lm && lm->def_ok ? &lm->def : nullptr;
    };
    // Room in the yard for one more of `def`: a free bay, or for a trailer, a rig in a bay with nothing behind it
    // that can pull it (*behind = that rig, so the trailer is hitched on arrival).
    auto ty_room_for = [&](const gh::CarDef& def, gh::OwnedCar** behind) {
        gh::Mechanic* m = mech();
        if (behind) *behind = nullptr;
        if (!m) return false;
        if (gh::truckyard::free_bays(*m) > 0) return true;
        if (def.kind_id != "semi_trailer") return false;
        for (gh::OwnedCar* r : ty_bay_cars()) {
            if (gh::towed_behind(*m, *r)) continue;
            const gh::CarDef* rd = ty_def(*r);
            if (rd && gh::can_tow(*rd, def, &pack).ok) { if (behind) *behind = r; return true; }
        }
        return false;
    };
    auto ty_full_msg = [&]() {
        show(gh::Dialog::message(gh::Dialog::Style::game, "* Truck Yard Full *", "Your Truck Yard is full. Sell a rig or trailer, or build more bays."));
    };
    // Hitch Up pairs the vehicle on show with the first one in another bay it can couple to (rig and trailer, either
    // way round); Unhitch needs a free bay for the trailer.
    auto ty_hitch_find = [&](gh::OwnedCar*& tow, gh::OwnedCar*& t) {
        gh::Mechanic* m = mech();
        gh::OwnedCar* c = ty_car();
        const gh::CarDef* cd = c ? ty_def(*c) : nullptr;
        if (!m || !cd || gh::towed_behind(*m, *c)) return false;
        for (gh::OwnedCar* o : ty_bay_cars()) {
            if (o == c || gh::towed_behind(*m, *o)) continue;
            const gh::CarDef* od = ty_def(*o);
            if (!od) continue;
            if (gh::can_tow(*cd, *od, &pack).ok) { tow = c; t = o; return true; }
            if (gh::can_tow(*od, *cd, &pack).ok) { tow = o; t = c; return true; }
        }
        return false;
    };
    auto ty_hitch_label = [&]() -> std::string {
        gh::Mechanic* m = mech();
        gh::OwnedCar* c = ty_car();
        if (!m || !c || !settings.updated()) return "";
        if (gh::towed_behind(*m, *c)) return "Unhitch";
        gh::OwnedCar *tow = nullptr, *t = nullptr;
        return ty_hitch_find(tow, t) ? "Hitch Up" : "";
    };
    auto ty_hitch_click = [&]() {
        gh::Mechanic* m = mech();
        gh::OwnedCar* c = ty_car();
        if (!m || !c) return;
        if (gh::towed_behind(*m, *c)) {
            if (gh::truckyard::free_bays(*m) <= 0) {
                show(gh::Dialog::message(gh::Dialog::Style::game, "Truck Yard", "There's no free bay to park the trailer in. Sell something or build more bays first."));
                return;
            }
            gh::unhitch(*m, *c);
        } else {
            gh::OwnedCar *tow = nullptr, *t = nullptr;
            if (!ty_hitch_find(tow, t) || !gh::hitch(*m, *tow, *t)) return;
            c = tow;
        }
        save_mech_raw();
        ty_build();
        auto now = ty_bay_cars();
        const int at = int(std::find(now.begin(), now.end(), c) - now.begin());
        ty_bay = at < int(now.size()) ? at : -1;
        ty_cam = ty_bay < 0 ? gh::truckyard::overview(m->truck_bays) : gh::truckyard::bay_view(ty_bay);
        sounds.play("sound/Sound16/misc/footstep1.wav");
    };
    // "tyws:<career number>": the vehicle drives into the Workshop (the car there comes out to the lot, as on the lot).
    auto ty_answer = [&](const std::string& purpose, const std::string& button) {
        gh::Mechanic* m = mech();
        if (purpose.rfind("tyws:", 0) != 0 || button != "yes" || !m) return;
        const int num = std::atoi(purpose.c_str() + 5);
        gh::OwnedCar* want = nullptr;
        for (gh::OwnedCar* c : ty_bay_cars()) if (c->career_num == num) want = c;
        if (!want) return;
        if (gh::OwnedCar* w = m->workshop_car()) {
            if (w->job_car) {
                show(gh::Dialog::message(gh::Dialog::Style::game, "Truck Yard", "Your customer's car is in the Workshop. Finish the job first."));
                return;
            }
            if (!gh::is_yard_car_id(w->car_id) && int(m->lot_cars().size()) >= m->lot_size(settings.updated())) { lot_full_msg(); return; }
            w->in_workshop = false;  // a car goes to the lot; a rig takes the bay this one leaves
        }
        want->in_workshop = true;
        want->parked = 0;
        gh::haul::wash(*m, want->career_num);  // the road grime comes off in the Workshop (P1)
        save_mech_raw();
        sounds.play("sound/Sound16/ambient/cardepart.wav");
        ty_build();
        ty_bay = -1;
        ty_cam = gh::truckyard::overview(m->truck_bays);
        ty_glide = 1;
    };
    // Used rigs other haulers are selling (the FOR SALE boards): click one in the overview for a price; "tybuy" buys it
    // into a free bay, in the condition the offer showed.
    struct TyOffer { int stall = -1; int car_id = 0; float price = 0; int paint = 0; int worn = 0; std::vector<gh::FittedPart> parts; };
    TyOffer ty_offer;
    auto ty_offer_for = [&](const TyDraw& d) {
        gh::Mechanic* m = mech();
        const gh::CarInfo* info = gh::find_car(car_infos, d.sale_car);
        LotModel* lm = info ? lot_load(info->folder) : nullptr;
        if (!m || !lm || !lm->def_ok) return;
        if (!ty_room_for(lm->def, nullptr)) { ty_full_msg(); return; }
        gh::Auto a(lm->def);
        gh::reward_condition(a, [] { return SDL_randf(); });
        ty_offer = {};
        ty_offer.stall = d.sale_stall;
        ty_offer.car_id = d.sale_car;
        ty_offer.price = gh::truckyard::used_price(gh::car_value(a));
        ty_offer.worn = gh::worn_for_condition(a);
        ty_offer.parts = a.fitted();
        float best = 1e9f;  // the paint chart color nearest the rig's look
        for (size_t i = 0; i < paint_colors.size() && i < gh::kChartColors; ++i) {
            float dd = 0;
            for (int c = 0; c < 3; ++c) dd += (paint_colors[i][size_t(c)] - d.paint[c]) * (paint_colors[i][size_t(c)] - d.paint[c]);
            if (dd < best) { best = dd; ty_offer.paint = int(i); }
        }
        int sum = 0;
        for (const auto& f : ty_offer.parts) sum += f.condition;
        const int pct = ty_offer.parts.empty() ? 0 : int(std::round(100.0f * float(sum) / (3.0f * float(ty_offer.parts.size()))));
        show(gh::Dialog::confirm(gh::Dialog::Style::game, "Used Rig For Sale",
                                 "Another hauler is selling this " + lm->def.name + ", about " + std::to_string(pct) +
                                     "% condition. Buy it for $" + money(ty_offer.price) + "?", "tybuy"));
    };
    auto ty_buy = [&]() {
        gh::Mechanic* m = mech();
        if (!m || ty_offer.stall < 0) return;
        const gh::CarInfo* info = gh::find_car(car_infos, ty_offer.car_id);
        LotModel* lm = info ? lot_load(info->folder) : nullptr;
        if (!lm || !lm->def_ok) return;
        if (!ty_room_for(lm->def, nullptr)) { ty_full_msg(); return; }
        if (!spend(ty_offer.price)) return;
        gh::OwnedCar c;
        c.car_id = ty_offer.car_id;
        c.purchase_cost = ty_offer.price;
        c.paint = ty_offer.paint;
        c.worn = ty_offer.worn;
        c.career_num = ++m->last_car_num;
        ++m->career_cars;
        for (const auto& f : ty_offer.parts) c.parts.push_back({f.id, c.car_id, f.condition, f.wiggle, true, 0});
        c.kit = gh::has_kit(lm->def);
        m->cars.push_back(c);
        log_start(*m, m->cars.back(), "Bought used at the Truck Yard for " + log_price(ty_offer.price) + ".");
        gh::note_car_bought(*m, m->cars.back(), ty_offer.price);
        m->ty_sold.push_back({ty_offer.stall, gh::cal::day(*m)});
        ty_offer = {};
        save_mech_raw();
        sounds.play("sound/Sound16/misc/cashreg.wav");
        ty_build();
        auto now = ty_bay_cars();
        ty_go(now.empty() ? -1 : int(now.size()) - 1);
    };
    auto yard_wreck_hidden = [&](const LotModel& lm, const gh::YardWreck& w) {
        gh::Auto a(lm.def);
        std::vector<gh::FittedPart> parts;
        for (const auto& p : w.parts) parts.push_back({p.id, p.condition, true, p.wiggle, 0, p.size, p.wide, p.lib});
        a.set_fitted(parts);
        return a.hidden_nodes();
    };
    auto yard_build = [&]() {  // every wreck's draw (on entering, after a restock)
        yard_draws.clear();
        gh::Mechanic* m = mech();
        if (!m) return;
        if (!yard_dress_gpu) {
            auto dirt = pack.load_image("scenes/jybody/dirt.png");
            std::vector<std::array<float, 3>> cols;
            for (const auto& c : paint_colors) cols.push_back({c[0], c[1], c[2]});
            yard_dress_gpu = r3d.upload(gh::make_yard_dressing(dirt ? &*dirt : nullptr, cols));
        }
        if (yard_tex.size() > 64) yard_tex.clear();
        for (size_t i = 0; i < m->wrecks.size(); ++i) {
            const gh::YardWreck& w = m->wrecks[i];
            const gh::CarInfo* info = gh::find_car(car_infos, w.car_id);
            LotModel* lm = info ? lot_model(*info) : nullptr;
            if (!lm) continue;
            YardDraw yd;
            yd.lm = lm;
            yd.wreck = i;
            yd.hidden = yard_wreck_hidden(*lm, w);
            yd.rest = gh::rest_height(lm->model, yd.hidden, aftermarket_meshes(lm->def));
            yd.place = gh::yard_slot_place(w.slot, lm->model.center(), yd.rest);
            const std::string key = std::to_string(w.slot) + ":" + std::to_string(w.car_id) + ":" + std::to_string(w.arrived);
            auto& t = yard_tex[key];
            if (!t) {
                static const gh::Rgb kOld[] = {{0.55f, 0.12f, 0.08f}, {0.15f, 0.30f, 0.20f}, {0.18f, 0.25f, 0.45f}, {0.70f, 0.62f, 0.40f},
                                               {0.35f, 0.33f, 0.30f}, {0.60f, 0.40f, 0.12f}, {0.80f, 0.78f, 0.70f}, {0.30f, 0.18f, 0.12f}};
                const uint32_t seed = uint32_t(w.slot * 131 + w.car_id * 7 + w.arrived * 977);
                gh::PaintTex pt;
                pt.weather(lm->model, kOld[seed % 8], 1.0f, seed);
                pt.dust(lm->model, 0.5f, seed + 1);
                t = r3d.upload_texture(pt.img);
            }
            yd.tex = t;
            yd.blocks = blocks_for(lm->gpu, lm->model, yd.hidden, yd.rest, &lm->def.wheels);
            yard_draws.push_back(std::move(yd));
        }
    };
    // The part on show as one record (the new UI's yard tag card reads it; today's screen draws the same fields).
    struct YardTag { bool ok = false; gh::OwnedPart part; std::string name; float price = 0, new_value = 0; int condition = 0, n = 0, count = 0, row = 0, car_id = -1; bool rare = false; };
    auto yard_tag = [&]() {
        YardTag t;
        gh::Mechanic* m = mech();
        auto list = yard_list();
        if (!m || list.empty() || yard_pos >= list.size()) return t;
        const gh::OwnedPart& op = yard_bank().yard[list[yard_pos]];
        const gh::PartDef* d = car_def.part(op.id);
        if (!d) return t;
        t.ok = true;
        t.part = op;
        t.name = d->name;
        t.price = yard_cost(*d, op);
        t.new_value = gh::part_value(*d, 3, 0);
        t.condition = op.condition;
        t.n = int(yard_pos) + 1;
        t.count = int(list.size());
        t.car_id = car_def.id;
        if (settings.updated() && list[yard_pos] < enh_src.size() && enh_src[list[yard_pos]].first < m->wrecks.size()) {
            const gh::YardWreck& w = m->wrecks[enh_src[list[yard_pos]].first];
            t.row = w.slot / gh::yardstock::kPerRow;
            t.rare = w.rare;
        }
        return t;
    };
    yard_rows_show = [&]() {  // points the camera at the part on show, or over the yard when there's none
        yard_lit.clear();
        yard_draw_on = -1;
        gh::Mechanic* m = mech();
        if (!m) return;
        for (auto& yd : yard_draws)  // a part may have been pulled since
            if (yd.wreck < m->wrecks.size()) {
                yd.hidden = yard_wreck_hidden(*yd.lm, m->wrecks[yd.wreck]);
                yd.blocks = blocks_for(yd.lm->gpu, yd.lm->model, yd.hidden, yd.rest, &yd.lm->def.wheels);
            }
        auto list = yard_list();
        yard_cam.fov_y = 0.75f;
        yard_cam.min_distance = 40;
        yard_cam.max_distance = 9000;
        if (list.empty()) {  // the whole yard from above the gate
            yard_pull = {};
            yard_cam.target = {-1100, gh::kYardGround, 0};
            yard_cam.yaw = 0.55f;
            yard_cam.pitch = 0.42f;
            yard_cam.distance = 3900;
            return;
        }
        yard_pos = std::min(yard_pos, list.size() - 1);
        if (list[yard_pos] >= enh_src.size()) return;
        const size_t w = enh_src[list[yard_pos]].first;
        if (yard_pull.on() && (yard_pull.wreck != w || yard_pull.part != enh_src[list[yard_pos]].second)) yard_pull = {};
        const gh::PartDef* d = car_def.part(enh_yard.yard[list[yard_pos]].id);
        for (size_t i = 0; i < yard_draws.size(); ++i) if (yard_draws[i].wreck == w) yard_draw_on = int(i);
        if (yard_draw_on < 0 || !d) return;
        const YardDraw& yd = yard_draws[size_t(yard_draw_on)];
        yard_lit[d->mesh] = {1.0f, 0.82f, 0.15f, 1};
        gh::Vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f};
        for (const auto& dp : yd.lm->model.parts) {
            if (dp.node != d->mesh) continue;
            for (uint32_t i = dp.first; i < dp.first + dp.count && i < yd.lm->model.vertices.size(); ++i) {
                const float* v = yd.lm->model.vertices[i].pos;
                lo = {std::min(lo.x, v[0]), std::min(lo.y, v[1]), std::min(lo.z, v[2])};
                hi = {std::max(hi.x, v[0]), std::max(hi.y, v[1]), std::max(hi.z, v[2])};
            }
        }
        if (lo.x > hi.x) { lo = yd.lm->model.min; hi = yd.lm->model.max; }
        const float r = std::max(30.0f, gh::length(hi - lo) * 0.5f), car_r = yd.lm->model.radius();
        yard_cam.target = yd.place.point((lo + hi) * 0.5f);
        yard_cam.yaw = 3.14159265f - 0.55f;  // from the lane on the far side of the row
        yard_cam.pitch = 0.34f;
        yard_cam.distance = std::clamp(r * 4.0f, car_r * 1.3f, car_r * 2.6f);
        yard_part_r = r;
        if (yard_pull.on()) yard_cam.distance = std::max(70.0f, r * 2.4f);  // O1: up close to turn the bolts
    };
    // Enhanced StoreRoom walk-in (round 2 V3/V5, storescene.h): the room drawn in the Workshop's 3D view, every
    // stored part on its shelf (drawn from its own car model), the part on show lit gold. Arrows step along the
    // shelves; the stock sheet's pick and the room's are the same part (K4: the sheet lights the shelf).
    gh::Camera store_cam;
    gh::StoreLayout store_lay;
    std::shared_ptr<gh::GpuModel> store_room_gpu;
    int store_room_level = -1;
    std::string store_room_racks;  // the floor plan the room was built for
    struct StoreDraw { LotModel* lm = nullptr; std::vector<std::string> hidden; gh::Mat4 place; size_t item = 0; int spot = -1; std::string mesh; gh::Vec3 mid; float r = 10; };
    std::vector<StoreDraw> store_draws;  // in shelf order (spot), the order the arrows walk
    std::string store_draw_key;
    int store_walk_pick = -1;            // Mechanic::store index on show, -1 none
    std::map<std::string, std::array<float, 4>> store_lit;
    SDL_Texture* store_walk_tex = nullptr;  // this frame's picture of the room (drawn again over the Workshop's view overlays)
    auto store_walk_on = [&]() {
        const gh::Mechanic* m = mech();
        return store_walk && settings.updated() && ui.current_name() == "workshop" && m && gh::storeroom::open(*m) && r3d.ok();
    };
    auto store_walk_build = [&]() {  // the room and every part's draw, again when the shelves changed
        gh::Mechanic* m = mech();
        if (!m) return;
        const int lvl = std::max(1, gh::storeroom::level(*m));
        std::string key = std::to_string(lvl) + "/" + std::to_string(int(draw.upscaled()));
        for (const auto& sp : m->store) key += "|" + std::to_string(sp.part.car_id) + ":" + std::to_string(sp.part.id);
        std::string rack_key = "#";
        for (const auto& r : m->store_racks) rack_key += std::to_string(r[0]) + "," + std::to_string(r[1]) + "," + std::to_string(r[2]) + ";";
        key += rack_key;
        if (key == store_draw_key && store_room_gpu) return;
        store_draw_key = key;
        if (lvl != store_room_level || !store_room_gpu || rack_key != store_room_racks) {
            store_room_racks = rack_key;
            store_lay = gh::store_layout(lvl, m->store_racks);
            store_room_gpu = r3d.upload(gh::make_store_room(store_lay));
            store_room_level = lvl;
        }
        std::vector<int> sq;
        std::vector<bool> tire;
        std::vector<const gh::PartDef*> defs;
        for (const auto& sp : m->store) {
            const gh::CarDef* cd = store_def(sp.part.car_id);
            const gh::PartDef* d = cd ? cd->part(sp.part.id) : nullptr;
            defs.push_back(d);
            const int q = d ? gh::storeroom::size_q(*d) : 4;
            sq.push_back(q);
            tire.push_back(q == 1);
        }
        std::vector<int> stack;
        const std::vector<int> spot = gh::store_assign(store_lay, sq, tire, &stack);
        store_draws.clear();
        for (size_t i = 0; i < m->store.size(); ++i) {
            if (spot[i] < 0 || !defs[i]) continue;
            const gh::CarInfo* info = gh::find_car(car_infos, m->store[i].part.car_id);
            LotModel* lm = info ? lot_model(*info) : nullptr;
            if (!lm) continue;
            gh::Vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f};
            StoreDraw sd;
            for (const auto& dp : lm->model.parts) {
                if (dp.node != defs[i]->mesh) { sd.hidden.push_back(dp.node); continue; }
                for (uint32_t v = dp.first; v < dp.first + dp.count && v < lm->model.vertices.size(); ++v) {
                    const float* q = lm->model.vertices[v].pos;
                    lo = {std::min(lo.x, q[0]), std::min(lo.y, q[1]), std::min(lo.z, q[2])};
                    hi = {std::max(hi.x, q[0]), std::max(hi.y, q[1]), std::max(hi.z, q[2])};
                }
            }
            if (lo.x > hi.x) continue;  // no mesh for it in this model (a library part): listed on the sheet only
            sd.lm = lm;
            sd.item = i;
            sd.spot = spot[i];
            sd.mesh = defs[i]->mesh;
            const gh::ShelfSpot& at = store_lay.spots[size_t(spot[i])];
            sd.place = gh::store_part_place(sq[i] > 4 && at.low ? gh::store_big_spot(store_lay, spot[i]) : at, lo, hi, stack[i]);
            sd.mid = sd.place.point((lo + hi) * 0.5f);
            sd.r = std::max(4.0f, gh::length(sd.place.point(hi) - sd.place.point(lo)) * 0.5f);
            store_draws.push_back(std::move(sd));
        }
        std::stable_sort(store_draws.begin(), store_draws.end(), [](const StoreDraw& a, const StoreDraw& b) { return a.spot < b.spot; });
    };
    auto store_walk_draw = [&]() -> const StoreDraw* {  // the draw of the part on show
        for (const auto& sd : store_draws) if (int(sd.item) == store_walk_pick) return &sd;
        return nullptr;
    };
    auto store_walk_show = [&]() {  // the camera to the part on show, or over the room from the door
        store_walk_build();
        store_lit.clear();
        store_cam.fov_y = 0.95f;
        store_cam.min_distance = 40;
        store_cam.max_distance = 420;
        const StoreDraw* on = store_walk_draw();
        if (!on) {
            store_walk_pick = -1;
            gh::store_overview(store_lay, store_cam.target, store_cam.yaw, store_cam.pitch, store_cam.distance);
            return;
        }
        store_lit[on->mesh] = {1.0f, 0.82f, 0.15f, 1};
        gh::store_view(store_lay, store_lay.spots[size_t(on->spot)], store_cam.target, store_cam.yaw, store_cam.pitch, store_cam.distance);
        store_cam.target = on->mid;  // the part itself, close enough to see it well
        store_cam.distance = std::clamp(on->r * 5.0f, 100.0f, store_cam.distance + 30.0f);
    };
    auto store_walk_step = [&](int dir) {  // to the next / previous part along the shelves
        if (store_draws.empty()) return;
        int at = -1;
        for (size_t k = 0; k < store_draws.size(); ++k) if (int(store_draws[k].item) == store_walk_pick) at = int(k);
        at = at < 0 ? (dir > 0 ? 0 : int(store_draws.size()) - 1) : (at + dir + int(store_draws.size())) % int(store_draws.size());
        store_walk_pick = int(store_draws[size_t(at)].item);
        store_walk_show();
        sounds.play(ui.click_sound());
    };
    store_walk_enter = [&](int pick) {
        if (!settings.updated() || !mech() || !gh::storeroom::open(*mech())) return;
        stock_open = false;
        store_walk = true;
        store_draw_key.clear();
        store_walk_build();
        store_walk_pick = pick;
        if (!store_walk_draw() && !store_draws.empty() && pick >= 0) store_walk_pick = int(store_draws.front().item);
        store_walk_show();
        sounds.play("sound/Sound16/dialog/dialog8.wav");
    };
    auto store_walk_leave = [&]() {
        store_walk = false;
        store_draws.clear();
        store_draw_key.clear();
        sounds.play(ui.click_sound());
    };
    // The plates along the bottom of the walk-in view: back, take, the sheet, leave, next.
    enum class WalkBtn { prev, take, sheet, leave, next, count };
    auto walk_btn_rect = [&](WalkBtn b) -> SDL_FRect {
        const SDL_Rect& v = ui.current().view3d;
        const float y = float(v.y + v.h) - 26, mid = float(v.x) + float(v.w) / 2;
        switch (b) {
            case WalkBtn::prev: return {float(v.x) + 8, y, 30, 20};
            case WalkBtn::next: return {float(v.x + v.w) - 38, y, 30, 20};
            case WalkBtn::take: return {mid - 156, y, 100, 20};
            case WalkBtn::sheet: return {mid - 50, y, 100, 20};
            case WalkBtn::leave: return {mid + 56, y, 100, 20};
            default: return {0, 0, 0, 0};
        }
    };
    auto walk_in_view = [&](SDL_FPoint p) {
        const SDL_Rect& v = ui.current().view3d;
        return store_walk_on() && v.w > 0 && p.x >= v.x && p.y >= v.y && p.x < v.x + v.w && p.y < v.y + v.h;
    };
    auto store_walk_click = [&](SDL_FPoint p) {  // true when the walk-in took the click
        if (!walk_in_view(p)) return false;
        auto hit = [&](WalkBtn b) { return in_rect(walk_btn_rect(b), p); };
        if (hit(WalkBtn::prev)) { store_walk_step(-1); return true; }
        if (hit(WalkBtn::next)) { store_walk_step(1); return true; }
        if (hit(WalkBtn::leave)) { store_walk_leave(); return true; }
        if (hit(WalkBtn::sheet)) {
            const int keep = store_walk_pick;
            if (stock_open_sheet()) stock_pick = keep;
            return true;
        }
        if (hit(WalkBtn::take)) {
            if (store_walk_pick >= 0 && mech() && store_walk_pick < int(mech()->store.size())) {
                stock_take(size_t(store_walk_pick));
                store_walk_pick = -1;
                shop.status = stock_msg;
                store_walk_show();
            } else {
                shop.status = "Pick a part on the shelves first.";
            }
            return true;
        }
        // a part on a shelf: the nearest under the pointer
        const SDL_Rect& v = ui.current().view3d;
        const float nx = (p.x - float(v.x)) / float(v.w) * 2 - 1, ny = 1 - (p.y - float(v.y)) / float(v.h) * 2;
        const gh::Vec3 eye = store_cam.eye();
        std::vector<const StoreDraw*> order;
        for (const auto& sd : store_draws) order.push_back(&sd);
        auto dist = [&](const StoreDraw* sd) { return gh::length(sd->place.point({0, 0, 0}) - eye); };
        std::sort(order.begin(), order.end(), [&](const StoreDraw* a, const StoreDraw* b) { return dist(a) < dist(b); });
        for (const StoreDraw* sd : order) {
            const int hitp = gh::pick_part(sd->lm->model, sd->place, store_cam, view_aspect(v), nx, ny,
                                           [&](const gh::DrawPart& dp) { return dp.node == sd->mesh; });
            if (hitp >= 0) {
                store_walk_pick = int(sd->item);
                store_walk_show();
                sounds.play(ui.click_sound());
                return true;
            }
        }
        return true;
    };
    // Moves the own workshop car out to the lot (Put Car In Lot).
    auto put_in_lot = [&]() {
        gh::Mechanic* m = mech();
        gh::OwnedCar* c = m ? m->workshop_car() : nullptr;
        if (!c) {
            show(gh::Dialog::message(gh::Dialog::Style::game, "Car Lot", "Your Workshop is empty."));
            return;
        }
        if (c->job_car) {
            show(gh::Dialog::message(gh::Dialog::Style::game, "Car Lot", "That's your customer's car. Finish the job first."));
            return;
        }
        gh::OwnedCar* behind = nullptr;
        if (gh::is_yard_car_id(c->car_id)) {  // a semi or trailer goes out to the Truck Yard
            const gh::CarDef* d = ty_def(*c);
            if (!d || !ty_room_for(*d, &behind)) { ty_full_msg(); return; }
        } else if (int(m->lot_cars().size()) >= m->lot_size(settings.updated())) { lot_full_msg(); return; }
        save_mech();
        c->in_workshop = false;
        if (behind) gh::hitch(*m, *behind, *c);
        save_mech_raw();
        show_mech_car();
        sounds.play("sound/Sound16/ambient/cardepart.wav");
    };
    auto lot_answer = [&](const std::string& purpose, const std::string& button) {
        gh::Mechanic* m = mech();
        if (purpose.rfind("lot:", 0) != 0 || button != "yes" || !m) return;
        auto lot = m->lot_cars();
        size_t k = size_t(std::atoi(purpose.c_str() + 4));
        if (k >= lot.size()) return;
        gh::OwnedCar* want = lot[k];
        if (const gh::CarInfo* ci = gh::find_car(car_infos, want->car_id);
            settings.updated() && ci && !gh::bays::fits(*m, m->bay, gh::kind_key(*ci))) {  // G9: the bike side bay is too small
            show(gh::Dialog::message(gh::Dialog::Style::game, "Car Lot", "That won't fit in the Bike Bay. Step into one of the big bays first."));
            return;
        }
        if (gh::OwnedCar* w = m->workshop_car()) {
            if (w->job_car) {
                show(gh::Dialog::message(gh::Dialog::Style::game, "Car Lot",
                                         "Your customer's car is in the Workshop. Finish the job first."));
                return;
            }
            if (gh::is_yard_car_id(w->car_id)) {  // a semi or trailer in the Workshop goes out to the Truck Yard
                gh::OwnedCar* behind = nullptr;
                const gh::CarDef* d = ty_def(*w);
                if (!d || !ty_room_for(*d, &behind)) { ty_full_msg(); return; }
                w->in_workshop = false;
                if (behind) gh::hitch(*m, *behind, *w);
            } else
                w->in_workshop = false;  // the two swap places
        }
        want->in_workshop = true;
        want->parked = 0;  // worked on again: the dust comes off
        gh::haul::wash(*m, want->career_num);  // and the road grime (P1)
        save_mech_raw();
        sounds.play("sound/Sound16/ambient/cardepart.wav");
        lot_show();
    };
    // Auction.
    gh::Auction auction;
    bool auction_selling = false;
    // Enhanced car shows (carshow.h): the show running in the Expo Hall (the auction hall dressed for it), in the order
    // the entrants roll onto the turntable. Set up on show day (show_go, further on).
    struct ShowRun {
        bool on = false;
        gh::carshow::Plan plan;
        std::vector<gh::carshow::Entrant> all;
        size_t at = 0;
        Uint64 shown_at = 0;
    } show_run;
    constexpr Uint64 kShowEntryMs = 6500, kShowRevealMs = 2000;  // each entrant's time on the turntable; the card shows after
    std::function<void()> show_present, show_finish;
    // Enhanced sell pile (sellpile.h): on a sale day the pile goes up as one Parts Lot, second on the block.
    bool parts_lot = false;          // the Parts Lot is on the block now
    bool parts_lot_today = false;    // it has had its turn this visit
    int auction_lots_today = 0;      // lots on the block since walking in
    std::shared_ptr<gh::GpuModel> crate_gpu;
    std::string crate_for;
    std::map<int, gh::CarDef> pile_defs;  // car models of the pile's parts, loaded as needed
    const gh::sellpile::DefFor pile_def = [&](int car_id) -> const gh::CarDef* {
        auto it = pile_defs.find(car_id);
        if (it != pile_defs.end()) return &it->second;
        const gh::CarInfo* info = gh::find_car(car_infos, car_id);
        gh::CarDef d;
        std::string err;
        if (!info || !gh::load_cardef(pack_for(info->folder), info->folder, d, err)) return nullptr;
        return &pile_defs.emplace(car_id, std::move(d)).first->second;
    };
    auto pile_count = [&](bool include_keep) {
        gh::Mechanic* m = mech();
        int n = 0;
        if (m)
            for (const auto& it : m->sell_pile) n += include_keep || it.keep_ok || !gh::sellpile::keep_flag(pile_def, it.part);
        return n;
    };
    // J5: the yard man's one offer for the whole Sell Pile at the JunkYard counter (Enhanced). The offer is
    // sellpile::offer at kYardPileRate (the auction's Parts Lot pays more); one haggle, which can go either way.
    // keep? parts stay out unless OK'd. yard_pile_action("take" | "haggle" | "not_now") is what the boxes call, so
    // the new UI's yard card can call it too.
    constexpr float kYardPileRate = 0.65f;
    struct YardPileOffer { float price = 0; int parts = 0; bool haggled = false; std::string said; };
    YardPileOffer yard_pile;
    std::string yard_pile_mood = "smug";  // the yard man's face on his offer (faces/people/yardman)
    auto yard_pile_box = [&]() {
        const std::string text = (yard_pile.said.empty() ? "" : yard_pile.said + "\n\n") + "$" + money(yard_pile.price) + " for the lot, " +
                                 std::to_string(yard_pile.parts) + (yard_pile.parts == 1 ? " part" : " parts") + ", cash today. Take it?";
        if (const gh::talk::Person* who = talk_lib.person("yardman"))
            show(gh::Dialog::job("The Yard Man", text, gh::talk::portrait(*who, yard_pile_mood, pack), "", "", "yardpile",
                                 {"yes", "no"}, who->name));
        else
            show(gh::Dialog::confirm(gh::Dialog::Style::game, "The Yard Man", text, "yardpile"));
    };
    auto yard_pile_start = [&]() {
        gh::Mechanic* m = mech();
        if (!m) return;
        yard_pile = {};
        yard_pile_mood = "smug";
        yard_pile.parts = pile_count(false);
        if (yard_pile.parts == 0) {
            show(gh::Dialog::message(gh::Dialog::Style::game, "The Yard Man", m->sell_pile.empty() ? "Your Sell Pile is empty." :
                                     "Everything in your Sell Pile is marked keep?. OK them in the Workshop first."));
            return;
        }
        yard_pile.price = std::max(1.0f, std::round(gh::sellpile::offer(pile_def, *m, kYardPileRate, false)));
        yard_pile_box();
    };
    auto yard_pile_action = [&](const std::string& what) {
        gh::Mechanic* m = mech();
        if (!m || yard_pile.parts <= 0) return;
        if (what == "take") {
            const int n = gh::sellpile::sell_all(*m, pile_def, yard_pile.price, false);
            gh::add_stat(*m, "earned", int(yard_pile.price));
            gh::econ::book(*m, gh::econ::line::sales, float(yard_pile.price));
            gh::add_stat(*m, "yard_pile_sales");
            sounds.play("sound/Sound16/misc/cashreg.wav");
            save_mech();
            show(gh::Dialog::message(gh::Dialog::Style::game, "Sold", "The JunkYard took " + std::to_string(n) + (n == 1 ? " part" : " parts") +
                                     " off your hands for $" + money(yard_pile.price) + "."));
            yard_pile = {};
        } else if (what == "haggle" && !yard_pile.haggled) {
            yard_pile.haggled = true;
            const float roll = SDL_randf();
            if (roll < 0.5f) {
                yard_pile.price = std::round(yard_pile.price * (1.10f + SDL_randf() * 0.05f));
                yard_pile.said = "Fine. But that's my last word.";
                yard_pile_mood = "unimpressed";
            } else if (roll < 0.8f) {
                yard_pile.said = "That's my price, take it or leave it.";
                yard_pile_mood = "happy";
            } else {
                yard_pile.price = std::max(1.0f, std::round(yard_pile.price * 0.9f));
                yard_pile.said = "Now you've gone and annoyed me.";
                yard_pile_mood = "angry";
            }
            yard_pile_box();
        } else {
            yard_pile = {};
        }
    };
    // J8: buy a whole wreck and tow it to the lot to strip (Enhanced). Half what its parts would fetch one by one,
    // plus $100 for the shell; needs a free lot space.
    auto wreck_price = [&](const gh::YardWreck& w) {
        float sum = 0;
        if (const gh::CarDef* d = pile_def(w.car_id))
            for (const auto& op : w.parts)
                if (const gh::PartDef* pd = d->part(op.id)) sum += gh::yard_price(*pd, op);
        return std::round((100.0f + sum * 0.5f) / 10.0f) * 10.0f;
    };
    auto yard_wreck_offer = [&](size_t wi) {
        gh::Mechanic* m = mech();
        if (!m || wi >= m->wrecks.size()) return;
        yard_pick = int(wi);
        const gh::YardWreck& w = m->wrecks[wi];
        const gh::CarInfo* info = gh::find_car(car_infos, w.car_id);
        const std::string name = info ? info->name : "old";
        show(gh::Dialog::confirm(gh::Dialog::Style::game, "Buy Whole Wreck",
                                 "Tow this " + name + " wreck home for $" + money(wreck_price(w)) + "? It still has " +
                                     std::to_string(w.parts.size()) + (w.parts.size() == 1 ? " part" : " parts") +
                                     ". It goes to your Car Lot, ready to strip.",
                                 "yardwreck"));
    };
    auto yard_wreck_buy = [&]() {
        gh::Mechanic* m = mech();
        if (!m || yard_pick < 0 || yard_pick >= int(m->wrecks.size())) return;
        if (lot_full()) { lot_full_msg(); return; }
        const gh::YardWreck w = m->wrecks[size_t(yard_pick)];
        const float price = wreck_price(w);
        if (!spend(price)) return;
        gh::OwnedCar c;
        c.car_id = w.car_id;
        c.purchase_cost = price;
        c.paint = paint_colors.empty() ? 0 : int(SDL_rand(int(paint_colors.size())));
        c.worn = 3;  // rusty
        c.career_num = ++m->last_car_num;
        ++m->career_cars;
        c.in_workshop = false;
        for (const auto& op : w.parts) c.parts.push_back({op.id, c.car_id, op.condition, op.wiggle, true, 0, op.size, op.wide, op.lib});
        if (const gh::CarDef* d = pile_def(w.car_id)) c.kit = gh::has_kit(*d);
        m->cars.push_back(c);
        gh::note_car_bought(*m, c, 1e9f);  // a yard wreck is not an auction win, so no Bargain Hunter
        gh::add_stat(*m, "yard_wrecks");
        m->wrecks.erase(m->wrecks.begin() + yard_pick);
        yard_pick = -1;
        gather_yard();
        yard_build();
        yard_pos = 0;
        yard_show();
        save_mech_raw();
        sounds.play("sound/Sound16/misc/cashreg.wav");
        show(gh::Dialog::message(gh::Dialog::Style::game, "Bought", "The yard's tow truck drops it in your Car Lot."));
    };
    auto yard_pick_wreck = [&](SDL_FPoint p) -> int {  // the wreck under the pointer, nearest first
        const SDL_Rect& v = ui.current().view3d;
        const float nx = (p.x - float(v.x)) / float(v.w) * 2 - 1, ny = 1 - (p.y - float(v.y)) / float(v.h) * 2;
        const gh::Vec3 eye = yard_cam.eye();
        std::vector<const YardDraw*> order;
        for (const auto& yd : yard_draws) order.push_back(&yd);
        auto dist = [&](const YardDraw* yd) { return gh::length(yd->place.point(yd->lm->model.center()) - eye); };
        std::sort(order.begin(), order.end(), [&](const YardDraw* a, const YardDraw* b) { return dist(a) < dist(b); });
        for (const YardDraw* yd : order) {
            const int hit = gh::pick_part(yd->lm->model, yd->place, yard_cam, view_aspect(v), nx, ny, [&](const gh::DrawPart& dp) {
                return std::find(yd->hidden.begin(), yd->hidden.end(), dp.node) == yd->hidden.end();
            });
            if (hit >= 0) return int(yd->wreck);
        }
        return -1;
    };
    // O1 pull it yourself: the bolts of the part on show, where they sit on its wreck in the view.
    struct YardBolt { int bolt; SDL_FPoint at; bool in; };
    auto yard_pull_spots = [&]() {
        std::vector<YardBolt> out;
        gh::Mechanic* m = mech();
        if (!m || !yard_pull.on() || yard_draw_on < 0) return out;
        const YardDraw& yd = yard_draws[size_t(yard_draw_on)];
        const gh::PartDef* d = car_def.part(yard_pull.id);
        const SDL_Rect& v = ui.current().view3d;
        if (!d || v.w <= 0) return out;
        for (int b = 0; b < yard_pull.bolts && b < int(d->bolts.size()); ++b) {
            float nx = 0, ny = 0;
            if (!gh::project_point(yd.place, yard_cam, view_aspect(v), {d->bolts[size_t(b)][0], d->bolts[size_t(b)][1], d->bolts[size_t(b)][2]}, nx, ny)) continue;
            SDL_FPoint at{float(v.x) + (nx + 1) * 0.5f * float(v.w), float(v.y) + (1 - ny) * 0.5f * float(v.h)};
            if (at.x < v.x || at.y < v.y || at.x >= v.x + v.w || at.y >= v.y + v.h) continue;
            out.push_back({b, at, !((yard_pull.out >> b) & 1u)});
        }
        return out;
    };
    auto yard_pull_under = [&](SDL_FPoint p) -> int {
        int best = -1;
        float bd = 9 * 9;
        for (const auto& s : yard_pull_spots()) {
            if (!s.in) continue;
            const float dx = s.at.x - p.x, dy = s.at.y - p.y;
            if (dx * dx + dy * dy <= bd) { bd = dx * dx + dy * dy; best = s.bolt; }
        }
        return best;
    };
    auto yard_pull_offer = [&]() -> float {  // what pulling the part on show costs, 0 when it can't be pulled
        gh::Mechanic* m = mech();
        auto list = yard_list();
        if (!m || !settings.updated() || yard_draw_on < 0 || list.empty() || yard_pos >= list.size() || list[yard_pos] >= enh_src.size()) return 0;
        const gh::OwnedPart& op = enh_yard.yard[list[yard_pos]];
        const gh::PartDef* d = car_def.part(op.id);
        if (!d || d->bolts.empty()) return 0;
        return gh::yardstock::pull_price(yard_cost(*d, op));
    };
    auto yard_pull_start = [&]() {
        gh::Mechanic* m = mech();
        auto list = yard_list();
        const float price = yard_pull_offer();
        if (!m || price <= 0) return;
        if (m->cash < price) { show(gh::Dialog::message(gh::Dialog::Style::game, "* Bummer *", "You don't have the cash!")); return; }
        const auto src = enh_src[list[yard_pos]];
        if (src.first >= m->wrecks.size()) return;
        const gh::PartDef* d = car_def.part(enh_yard.yard[list[yard_pos]].id);
        yard_pull = gh::yardstock::start_pull(m->wrecks[src.first], src.second, int(d->bolts.size()), price, [] { return SDL_randf(); });
        yard_pull.wreck = src.first;
        yard_cam.distance = std::max(70.0f, yard_part_r * 2.4f);
        sounds.play("sound/Sound16/ratchet/ratchet24.wav");
    };
    auto yard_pull_finish = [&]() {
        gh::Mechanic* m = mech();
        if (!m || !yard_pull.done()) return;
        const gh::yardstock::Pull pl = yard_pull;
        yard_pull = {};
        if (!spend(pl.price)) return;
        const bool rare_wreck = pl.wreck < m->wrecks.size() && m->wrecks[pl.wreck].rare;
        gh::OwnedPart op = gh::yardstock::take(*m, pl.wreck, pl.part);
        if (op.id < 0) return;
        if (const gh::PartDef* pd = car_def.part(op.id); rare_wreck && pd && pd->custom) gh::add_stat(*m, "yard_rares");
        if (pl.snapped) op.condition = std::max(0, op.condition - 1);
        shop.bin.push_back({op.id, op.condition, true, op.wiggle, 0});
        gh::add_stat(*m, "parts_bought");
        gh::add_stat(*m, "yard_parts");
        gh::add_stat(*m, "yard_pulls");
        gh::add_stat(*m, "spent_parts", int(pl.price));
        sounds.play("sound/Sound16/misc/cashreg.wav");
        gather_yard();
        save_mech();
        yard_show();
        if (pl.snapped)
            show(gh::Dialog::message(gh::Dialog::Style::game, "Snapped Bolt", "A rusted bolt snapped getting it off. It's yours for $" + money(pl.price) + ", a little rougher."));
    };
    auto yard_pull_turn = [&](int b) {
        using gh::yardstock::Turn;
        const Turn t = gh::yardstock::turn_bolt(yard_pull, b, [] { return SDL_randf(); });
        if (t == Turn::none) return;
        sounds.play(t == Turn::stuck ? "sound/Sound16/ratchet/ratchet24.wav" : "sound/Sound16/ratchet/ratchet23.wav");
        if (yard_pull.done()) yard_pull_finish();
    };
    std::string auction_note;  // what happened to the last car, along the top of the view
    int auction_last_price = 0;
    int auction_my_bid = 0;  // the player's last bid on this car
    auto rnd = [] { return SDL_randf(); };
    // From the seats, like the stage's own camera (Camera02 looks down -z), the stage edge near the bottom.
    constexpr float kStageEdgeAboveRail = -0.85f;  // the 3D view ends at the hall rail (ndc y -1): keep the edge a little above
    auto auction_cam = [&]() {
        stage_turn = 0;     // Enhanced turntable: side on like the original, then it starts to turn
        stage_hold = 2.5f;
        cam.yaw = 1.5708f;
        cam.pitch = 0.08f;
        cam.zoom(2);
        cam.target.y += car.radius() * 0.3f;
        if (show_bike && stage_placed_updated) {  // a bike is small: back off so the stage and its banner show round it
            cam.distance = car.radius() * 3.8f;
            cam.target.y += car.radius() * 0.4f;
        }
        if (stage_placed_updated) {
            // The 3D view ends at the hall's rail: aim lower until the turntable's front edge (where a turning car's
            // nose comes) shows above the rail, so long or tall vehicles never dip behind it.
            const gh::Vec3 edge{stage_centre.x, stage_centre.y + gh::kTurntableHeight, stage_centre.z + stage_radius};
            auto ndc_y = [&](const gh::Vec3& pt) {
                const gh::Vec3 eye = cam.eye(), f = gh::normalize(cam.target - eye);
                const gh::Vec3 right = gh::normalize(gh::cross(f, {0, 1, 0})), up = gh::cross(right, f);
                const gh::Vec3 d = pt - eye;
                const float z = gh::dot(d, f);
                return z > 1 ? gh::dot(d, up) / z / std::tan(cam.fov_y * 0.5f) : -1.0f;
            };
            auto edge_ndc_y = [&]() { return ndc_y(edge); };
            for (int k = 0; k < 30 && edge_ndc_y() < kStageEdgeAboveRail; ++k) cam.target.y -= car.radius() * 0.02f;
            // Tall vehicles (truck campers, fifth-wheels, RVs): back off until the roof shows under the hall's top
            // edge too, then aim again for the turntable edge.
            const float near_side = std::max(car.max.x - car.min.x, car.max.z - car.min.z) * 0.5f * 0.6f;
            const gh::Vec3 roof{stage_centre.x, stage_centre.y + gh::kTurntableHeight + (car.max.y - car.min.y),
                                stage_centre.z + near_side};
            for (int k = 0; k < 40 && ndc_y(roof) > 0.80f; ++k) {
                cam.distance *= 1.04f;
                for (int j = 0; j < 30 && edge_ndc_y() < kStageEdgeAboveRail; ++j) cam.target.y -= car.radius() * 0.02f;
            }
        }
        auction_home_cam = cam;
    };
    // Enhanced (a gameplay change, so the Original switch turns it off): Inspect under Skip Car while bidding
    auto inspect_shown = [&]() {
        return settings.updated() && ui.current_name() == "auction" && mech() && car_state &&
               auction.mode() == gh::Auction::Mode::buying && (auction.open() || inspect_used);
    };
    // What the floor thinks the car on the block is worth: its parts (Enhanced: fitted upgrades in good shape above their
    // cost) and, Enhanced, a little more when it beats the factory's horsepower, handling and looks (upgrades.h).
    auto auction_worth = [&]() -> float {
        if (!car_state) return 0;
        if (!settings.updated()) return gh::car_value(*car_state);
        // every part, cars and bikes alike (as car_value); an own vehicle's "value" setting (C5) scales it
        const float parts = gh::car_resale_value(*car_state, true) * car_state->def().value;
        const gh::Perf now = gh::perf_scores(*car_state, {car_worn, car_finish});
        float dyno = 1.0f;  // selling one of ours with a current dyno sheet: buyers trust it a little more (dyno.h)
        if (auction_selling)
            if (gh::Mechanic* m = mech(); m && m->workshop_car() && m->workshop_car()->car_id == car_def.id)
                dyno = gh::dyno_price_factor(m->workshop_car()->dyno, now) * gh::logbook::resale_factor(*m->workshop_car()) * gh::carshow::trophy_price_factor(m->workshop_car()->show_trophies);  // and a full logbook
        return parts * gh::perf_price_factor(now, gh::stock_perf(car_state->def())) * dyno;
    };
    auto auction_next = [&]() {  // a new car on the block for the mechanic to bid on
        auction_hold_until = 0;
        stage_call = 0;
        for (float& t : bid_raise) t = 0;
        gh::Mechanic* m = mech();
        if (!m || !r3d.ok()) return;
        inspect_until = 0;
        inspect_used = false;
        parts_lot = false;
        ++auction_lots_today;
        // Sale days: the sell pile goes up as one Parts Lot, as the second lot of the visit
        if (settings.auction_updated() && sale_day != gh::SaleDay::none && !parts_lot_today && auction_lots_today == 2 &&
            pile_count(false) > 0) {
            parts_lot = parts_lot_today = true;
            // the floor's limits land the hammer around 60-80% of what the parts are worth, plus the pile bonus
            auction.start(gh::Auction::Mode::selling, gh::sellpile::offer(pile_def, *m, 0.75f, false) / 0.9f, rnd, 4, true);
            stage_lot = stage_lot ? stage_lot + 1 : 1 + int(SDL_rand(40));
            auction_last_price = auction.price();
            auction_my_bid = 0;
            SDL_Log("auction: parts lot of %d, worth about $%.0f", pile_count(false), double(auction.value()));
            return;
        }
        std::vector<const gh::CarInfo*> pool;
        if (!settings.updated()) sale_day = gh::SaleDay::none;
        for (int pass = 0; pass < 2 && pool.empty(); ++pass) {
            if (pass == 1) sale_day = gh::SaleDay::none;  // nothing on offer fits the theme: an ordinary day
            for (const gh::CarInfo* ci : gh::auction_pool(car_infos, m->skill, settings.updated()))  // own cars, bikes, the 2000s cars: Enhanced only
                if ((sale_day == gh::SaleDay::farm ? gh::tractor_vehicle(*ci)
                                                   : gh::sale_day_fits_tagged(sale_day, ci->folder, ci->name, ci->tags, ci->kind == gh::VehicleKind::bike)) &&
                    (!settings.updated() || (gh::vehicle_open(*ci, *m) && gh::vehicle_in_season(*ci, current_month()))))
                    pool.push_back(ci);
        }
        auto random_pick = [&]() {  // Enhanced: ~1 in 4 a bike
            return settings.updated() ? gh::pick_vehicle(pool, SDL_randf(), SDL_randf())
                                      : pool[std::min(pool.size() - 1, size_t(SDL_randf() * float(pool.size())))];
        };
        auto fresh_pick = [&]() {  // for the Coming Up list: a car not already on it, when there are enough
            const gh::CarInfo* c = random_pick();
            for (int i = 0; i < 8 && std::find(auction_queue.begin(), auction_queue.end(), c->folder) != auction_queue.end(); ++i)
                c = random_pick();
            return c->folder;
        };
        // Updated auction: the cars come up in the order the Coming Up list shows (dropping any no longer offered)
        const bool queued = settings.auction_updated() && !pool.empty();
        if (queued) {
            auction_queue.erase(std::remove_if(auction_queue.begin(), auction_queue.end(), [&](const std::string& f) {
                return std::none_of(pool.begin(), pool.end(), [&](const gh::CarInfo* c) { return c->folder == f; });
            }), auction_queue.end());
            while (auction_queue.size() < 4) auction_queue.push_back(fresh_pick());
        } else auction_queue.clear();
        for (size_t tries = 0; tries < 8 && !pool.empty(); ++tries) {
            const gh::CarInfo* ci = random_pick();
            if (queued && !auction_queue.empty()) {
                const std::string f = auction_queue.front();
                auction_queue.erase(auction_queue.begin());
                auction_queue.push_back(fresh_pick());
                for (const auto* c : pool)
                    if (c->folder == f) ci = c;
            }
            if (const char* f = std::getenv("GH_AUCTION_CAR"))  // tests: always this car on the block
                for (const auto& c : car_infos)
                    if (c.folder == f) ci = &c;
            car_is_workshop = false;
            if (!load_car(ci->folder) || !car_state || car_def.parts.empty()) continue;
            if (settings.updated() && gh::tractor_vehicle(*ci) && !car_def.factory_colors.empty() && !paint_colors.empty()) {  // its own make's colors
                const size_t pi = gh::pick_arrival_paint(car_def.factory_colors, std::min(paint_colors.size(), gh::kChartColors), SDL_randf(), SDL_randf());
                car_paint_index = int(pi);
                car_paint[0] = paint_colors[pi][0]; car_paint[1] = paint_colors[pi][1]; car_paint[2] = paint_colors[pi][2]; car_paint[3] = 1;
                paint_reset();
            }
            const gh::SkillLevel& lvl = gh::skill_level(m->skill);
            // F4: an old tractor at the auction is often a barn find (1 in 3, half of them on Farm Auction day)
            const bool barn_tractor = settings.updated() && gh::tractor_vehicle(*ci) &&
                                      SDL_randf() < (sale_day == gh::SaleDay::farm ? 0.5f : 0.33f);
            if (sale_day == gh::SaleDay::barn || barn_tractor) {  // barn finds: a level harder than usual, and rusty
                const size_t i = std::min(size_t(&lvl - gh::kSkillLevels.data()) + 1, gh::kSkillLevels.size() - 1);
                car_state->random_fill(gh::kSkillLevels[i], rnd);
            } else car_state->random_fill(lvl, rnd);
            if (std::getenv("GH_AUCTION_FULL")) car_state->fill_stock(3);  // tests: every part on
            car_worn = settings.updated() ? gh::worn_for_condition(*car_state) : 0;  // Enhanced: tired cars look it
            if (sale_day == gh::SaleDay::barn || barn_tractor) car_worn = 3;
            if (car_worn > 0) {
                static const float age[4] = {0, 0.35f, 0.6f, 0.9f};
                paint_tex.weather(car, {car_paint[0], car_paint[1], car_paint[2]}, age[car_worn], uint32_t(SDL_rand(1 << 30)));
                paint_refresh();
            }
            refresh_hidden();
            place_car();  // stands on what is fitted now
            auction_cam();
            auction.start(gh::Auction::Mode::buying, auction_worth(), rnd, 4, settings.updated());
            stage_lot = stage_lot ? stage_lot + 1 : 1 + int(SDL_rand(40));
            if (settings.updated() && !m->wishlist.empty()) {  // a starred part on the car on the block (wishlist.h)
                std::vector<std::pair<int, int>> on;
                for (const auto& fp : car_state->fitted()) on.push_back({fp.id, fp.condition});
                wish_tell(gh::wishlist::on_car(*m, car_def.id, on, ci->folder + ":" + std::to_string(stage_lot) + ":" + std::to_string(SDL_GetTicks())));
            }
            auction_last_price = auction.price();
            auction_my_bid = 0;
            SDL_Log("auction: %s, worth about $%.0f", ci->folder.c_str(), double(auction.value()));
            if (ci->id >= 1000) gh::add_stat(*m, "road_test");  // the player's own car on the block
            return;
        }
    };
    auto auction_enter = [&]() {
        auction_note.clear();
        if (show_run.on) {  // show day: the hall shows the entrants instead of selling
            auction = gh::Auction{};
            auction_queue.clear();
            staff_swap = SDL_rand(2) == 0;
            show_run.at = 0;
            if (show_present) show_present();
            return;
        }
        if (auction_selling) {
            show_mech_car();
            if (!car_state) { auction_selling = false; return; }
            car_is_workshop = false;  // nothing is changed on it while it's on the block
            // Enhanced: buyers pay less for tired paint, so a fresh coat earns its keep
            const float paint_factor = settings.updated() ? gh::paint_value_factor(car_worn) : 1.0f;
            auction.start(gh::Auction::Mode::selling, auction_worth() * paint_factor, rnd, 4, settings.updated());
            stage_lot = stage_lot ? stage_lot + 1 : 1 + int(SDL_rand(40));
            auction_last_price = auction.price();
            auction_my_bid = 0;
        } else {
            const gh::SaleDay was = sale_day;
            sale_day = settings.updated() ? gh::roll_sale_day(SDL_randf(), SDL_randf()) : gh::SaleDay::none;
            if (settings.updated() && sale_day == gh::SaleDay::none) {  // L2: Farm Auction, about 1 visit in 12 at planting and harvest
                const int mo = current_month();
                if (gh::farm_season(mo) && SDL_randf() < 0.08f) sale_day = gh::SaleDay::farm;
            }
            if (const char* t = std::getenv("GH_SALE_DAY"); t && settings.updated())  // tests: 0 none, 1 trucks, 2 muscle, 3 barn, 4 bikes, 5 farm
                sale_day = gh::SaleDay(std::clamp(std::atoi(t), 0, 5));
            if (sale_day != was) auction_queue.clear();  // a new day, a new line-up
            parts_lot = parts_lot_today = false;
            auction_lots_today = 0;
            if (const char* n = std::getenv("GH_SELLPILE"); n && car_state && mech() && mech()->sell_pile.empty())  // tests: a pile of N parts
                for (const auto& f : car_state->fitted())
                    if (int(mech()->sell_pile.size()) < std::min(std::atoi(n), gh::sellpile::kCap))
                        mech()->sell_pile.push_back({gh::OwnedPart{f.id, car_def.id, 2, f.wiggle}, false});
            staff_swap = SDL_rand(2) == 0;  // who runs the podium today
            auction_next();
        }
    };
    auto auction_leave = [&]() {  // walking out ends the sale or bidding with nothing changing hands
        if (show_run.on && show_finish) show_finish();  // walking out of a show: the judges' results come all the same
        auction = gh::Auction{};
        auction_selling = false;
        show_mech_car();
    };
    auto profit_text = [&](float profit) {
        std::string amount = "$" + money(std::fabs(profit));
        if (profit > 5000) return "Man alive! You made " + amount + " on this one.";
        if (profit > 1000) return "Wow! You made " + amount + " on this one.";
        if (profit >= 0) return "You made " + amount + " on this one.";
        if (profit < -5000) return "You lost " + amount + " on this one. Pick another hobby.";
        if (profit < -1000) return "Ouch! You lost " + amount + " on this one.";
        return "You lost " + amount + " on this one.";
    };
    // Enhanced stage: the board shows SOLD (or NO SALE) a moment, then the next car comes up.
    auto auction_after_hammer = [&]() {
        if (settings.auction_updated() && scene_gpu && ui.current_name() == "auction") auction_hold_until = SDL_GetTicks() + 1600;
        else auction_next();
    };
    // The hammer fell: settle up.
    auto auction_closed = [&]() {
        gh::Mechanic* m = mech();
        if (!m) return;
        if (settings.auction_updated() && scene_gpu) {
            stage_call = auction.has_bids() ? 3 : 4;
            if (auction.has_bids()) {
                staff.sold();
                sounds.play(SDL_rand(2) ? "sound/extra/gavel_a.wav" : "sound/extra/gavel_b.wav");
                const auto bells = gh::sound_takes(pack, "extra", "sold_bell");  // and the SOLD bell
                if (!bells.empty()) sounds.play(bells[size_t(SDL_rand(int(bells.size())))]);
            }
        }
        if (parts_lot) {  // the sell pile's Parts Lot
            parts_lot = false;
            if (!auction.has_bids()) {
                auction_note = "Nobody bid on your parts lot.";
                auction_after_hammer();
                return;
            }
            const float price = float(auction.price());
            const int n = gh::sellpile::sell_all(*m, pile_def, price, false);
            gh::add_stat(*m, "earned", price);
            gh::econ::book(*m, gh::econ::line::sales, price);
            gh::best_stat(*m, "pile_best", n);  // gap check L3: Clean Sweep
            save_mech_raw();
            sounds.play("sound/Sound16/misc/cashreg.wav");
            show(gh::Dialog::message(gh::Dialog::Style::game, "Sold!", "Your parts lot of " + std::to_string(n) +
                                     (n == 1 ? " part" : " parts") + " went for $" + money(price) + "."));
            auction_note.clear();
            auction_after_hammer();
            return;
        }
        if (auction.mode() == gh::Auction::Mode::buying) {
            if (!auction.player_high() || !car_state) {
                auction_note = auction.has_bids() ? "The last car sold for $" + std::to_string(auction.price()) + "."
                                                  : "Nobody wanted the last car.";
                auction_after_hammer();
                return;
            }
            const int price = auction.price();
            m->cash -= float(price);
            gh::add_stat(*m, "spent", price);
            gh::econ::book(*m, gh::econ::line::cars, -float(price));
            gh::OwnedCar c;
            c.car_id = car_def.id;
            c.purchase_cost = float(price);
            c.paint = car_paint_index;
            c.worn = car_worn;
            c.career_num = ++m->last_car_num;
            ++m->career_cars;
            c.in_workshop = m->workshop_car() == nullptr;
            for (const auto& f : car_state->fitted()) c.parts.push_back({f.id, c.car_id, f.condition, f.wiggle, f.bolted, f.bolts_out, f.size, f.wide, f.lib});
            c.kit = gh::has_kit(car_def);
            const bool to_yard = !c.in_workshop && gh::is_yard_vehicle(car_def);
            gh::OwnedCar* behind = nullptr;
            if (to_yard) ty_room_for(car_def, &behind);  // no free bay: a trailer hitches behind a rig
            const int behind_num = behind ? behind->career_num : 0;
            m->cars.push_back(c);
            if (behind_num)
                for (auto& r : m->cars)
                    if (r.career_num == behind_num) { gh::hitch(*m, r, m->cars.back()); break; }
            log_start(*m, m->cars.back(), "Bought at auction for " + log_price(float(price)) + ".");
            gh::note_car_bought(*m, c, float(price));
            save_paint_for(c);
            save_mech_raw();
            sounds.play("sound/Sound16/misc/cashreg.wav");
            show(gh::Dialog::message(gh::Dialog::Style::game, "Winning Bid!",
                std::string("You've won the bid for this car! It's waiting for you in your ") +
                (c.in_workshop ? "Workshop." : to_yard ? "Truck Yard." : "Car Lot.")));
            check_skill();
            auction_note.clear();
            auction_after_hammer();
            return;
        }
        // Selling.
        gh::OwnedCar* c = m->workshop_car();
        if (!auction.has_bids() || !c) {
            if (c && settings.updated()) {
                gh::logbook::add(*c, gh::cal::day(*m), "auction", "Went to auction. Nobody bid.");
                save_mech_raw();
            }
            show(gh::Dialog::message(gh::Dialog::Style::game, "No Sale", "Nobody bid on your car."));
            auction_selling = false;
            show_mech_car();
            ui.show("workshop");
            set_scene(ui.current().scene);
            if (car_gpu) place_car();
            return;
        }
        const float price = float(auction.price());
        const float profit = price - c->repair_cost - c->purchase_cost;
        m->cash += price;
        gh::add_stat(*m, "earned", price);
        gh::econ::book(*m, gh::econ::line::sales, price);
        gh::note_car_sold(*m, *c, price);
        const int gone_id = c->car_id;
        m->cars.erase(m->cars.begin() + (c - m->cars.data()));
        after_car_left(gone_id);
        save_mech_raw();
        sounds.play("sound/Sound16/misc/cashreg.wav");
        show(gh::Dialog::message(gh::Dialog::Style::game, "Sold!", "Congratulations. Somebody just shelled out $" +
                                 money(price) + " for your car. " + profit_text(profit)));
        check_skill();
        auction_selling = false;
        auction_after_hammer();  // keep the floor going: the next car comes up for the mechanic to bid on
    };
    auto place_bid = [&]() {
        gh::Mechanic* m = mech();
        if (!m || !auction.open()) return;
        if (auction.mode() == gh::Auction::Mode::selling) {
            show(gh::Dialog::message(gh::Dialog::Style::game, "Auction", parts_lot ? "You can't bid on your own parts." : "You can't bid on your own car."));
            return;
        }
        if (auction.player_high()) return;
        if (m->cash < float(auction.asking())) {
            show(gh::Dialog::message(gh::Dialog::Style::game, "* Bummer *", "You don't have the cash!"));
            return;
        }
        if (gh::is_yard_vehicle(car_def)) {  // semis and trailers need a yard bay when the Workshop is taken
            if (m->workshop_car() && !ty_room_for(car_def, nullptr)) { ty_full_msg(); return; }
        } else if (lot_full()) { lot_full_msg(); return; }
        auction.player_bid();
        if (settings.auction_updated() && scene_gpu) {  // the staff spot the player's bid
            const gh::Vec3 eye = cam.eye();
            staff.bid(staff_dir(0, eye), staff_dir(1, eye));
        }
        auction_last_price = auction_my_bid = auction.price();
        sounds.play("sound/Sound16/auction/tone1.wav");
    };
    auto skip_car = [&]() {
        gh::Mechanic* m = mech();
        if (!m) return;
        if (auction.mode() == gh::Auction::Mode::buying || !auction.open()) {
            auction_note.clear();
            auction_next();
            return;
        }
        // Selling: pull the car off the block, for a fee once someone has bid.
        int fee = auction.has_bids() ? auction.override_fee() : 0;
        m->cash -= float(fee);
        gh::add_stat(*m, "spent", fee);
        gh::econ::book(*m, gh::econ::line::sales, -float(fee));
        save_mech_raw();
        if (fee > 0)
            show(gh::Dialog::message(gh::Dialog::Style::game, "Sale Canceled",
                 "You've overridden the auction. You were charged a service fee of $" + std::to_string(fee) + "."));
        auction = gh::Auction{};
        auction_selling = false;
        parts_lot = false;  // a pulled Parts Lot stays on the pile
        auction_next();
    };
    // Private buyers (Enhanced, buyers.h): cars marked For Sale in the lot draw a buyer now and then at a calm
    // moment. A buyer who wants a change first waits until it is done and the car is back in the lot.
    gh::BuyerOffer buyer_offer;  // the buyer whose box is up
    auto car_auto = [&](const gh::OwnedCar& c, const std::function<void(const gh::Auto&, const gh::CarDef&)>& fn) {
        const gh::CarInfo* info = gh::find_car(car_infos, c.car_id);
        if (!info) return false;
        gh::CarDef def;
        std::string err;
        if (!gh::load_cardef(pack_for(info->folder), info->folder, def, err)) return false;
        gh::Auto a(def);
        std::vector<gh::FittedPart> parts;
        for (const auto& p : c.parts) parts.push_back({p.id, p.condition, p.bolted, p.wiggle, p.bolts_out, p.size, p.wide, p.lib});
        a.set_fitted(parts);
        fn(a, def);
        return true;
    };
    auto owned_by_num = [&](int num) -> gh::OwnedCar* {
        gh::Mechanic* m = mech();
        if (!m || num <= 0) return nullptr;
        for (auto& c : m->cars)
            if (!c.job_car && c.career_num == num) return &c;
        return nullptr;
    };
    auto deal_for = [&](const gh::OwnedCar& c) {
        gh::Mechanic* m = mech();
        return m && m->buyer_deal.is_object() && gh::BuyerOffer::from_json(m->buyer_deal).car_num == c.career_num;
    };
    auto open_lot_list = [&]() {  // L3: every lot car with its condition and worth
        gh::Mechanic* m = mech();
        if (!m) return;
        lot_rows.clear();
        for (gh::OwnedCar* c : m->lot_cars()) {
            gh::LotListRow r;
            r.num = c->career_num;
            r.status = deal_for(*c) ? 2 : c->for_sale ? 1 : 0;
            const gh::CarInfo* info = gh::find_car(car_infos, c->car_id);
            auto it = lot_list_defs.find(c->car_id);
            if (it == lot_list_defs.end() && info) {
                gh::CarDef d;
                std::string err;
                if (gh::load_cardef(pack_for(info->folder), info->folder, d, err)) it = lot_list_defs.emplace(c->car_id, std::move(d)).first;
            }
            if (it != lot_list_defs.end()) {
                gh::Auto a(it->second);
                std::vector<gh::FittedPart> parts;
                for (const auto& p : c->parts) parts.push_back({p.id, p.condition, p.bolted, p.wiggle, p.bolts_out, p.size, p.wide, p.lib});
                a.set_fitted(parts);
                r.name = it->second.name;
                r.condition = gh::condition_percent(a);
                r.worth = int(std::lround(gh::car_value(a) * gh::paint_value_factor(c->worn) * gh::logbook::resale_factor(*c)));
            } else {
                r.name = info ? info->folder : "?";
            }
            lot_rows.push_back(std::move(r));
        }
        lot_list_scroll = std::clamp(int(lot_pos) - gh::kLotListRows / 2, 0, gh::lot_list_max_scroll(int(lot_rows.size())));
        lot_list_open = true;
    };
    auto sell_private = [&](int num, float price) {  // the buyer pays and drives off
        gh::Mechanic* m = mech();
        gh::OwnedCar* c = owned_by_num(num);
        if (!m || !c) return;
        const bool was_workshop = c->in_workshop;
        const float profit = price - c->repair_cost - c->purchase_cost;
        m->cash += price;
        gh::add_stat(*m, "earned", price);
        gh::econ::book(*m, gh::econ::line::sales, price);
        gh::note_car_sold(*m, *c, price);
        gh::add_stat(*m, "private_sales", 1);
        const int gone_id = c->car_id;
        m->cars.erase(m->cars.begin() + (c - m->cars.data()));
        after_car_left(gone_id);
        m->buyer_deal = nullptr;
        save_mech_raw();
        sounds.play("sound/Sound16/misc/cashreg.wav");
        show(gh::Dialog::message(gh::Dialog::Style::game, "Sold!", "Your buyer paid $" + money(price) + " for the car. " + profit_text(profit)));
        check_skill();
        if (ui.current_name() == "carlot") {
            auto lot = m->lot_cars();
            lot_pos = lot.empty() ? 0 : std::min(lot_pos, lot.size() - 1);
            lot_show();
        } else if (ui.current_name() == "truckyard") {
            ty_build();
            ty_bay = -1;
            ty_cam = gh::truckyard::overview(m->truck_bays);
            ty_glide = 1;
        } else if (was_workshop && ui.current_name() == "workshop") {
            show_mech_car();
            if (car_gpu) place_car();
            refresh_hidden();
        }
    };
    auto buyer_check = [&]() {  // at a calm moment: maybe a buyer comes by
        gh::Mechanic* m = mech();
        if (!m || !settings.updated() || m->sandbox || m->job >= 0 || !m->random_job.is_null() || m->buyer_deal.is_object()) return;
        std::vector<gh::OwnedCar*> listed;
        for (auto* c : m->lot_cars())
            if (c->for_sale) listed.push_back(c);
        for (auto* c : gh::truckyard::bay_cars(*m))  // rigs and trailers For Sale in the Truck Yard too
            if (c->for_sale) listed.push_back(c);
        const bool force = std::getenv("GH_BUYER") != nullptr;  // tests: a buyer at every calm moment
        if (listed.empty() || (!force && !gh::buyer_comes(m->jobs_since_buyer, SDL_randf()))) return;
        gh::OwnedCar* c = listed[std::min(listed.size() - 1, size_t(SDL_randf() * float(listed.size())))];
        std::string car_name, part_name;
        bool ok = car_auto(*c, [&](const gh::Auto& a, const gh::CarDef& def) {
            buyer_offer = gh::make_buyer_offer(a, *c, [] { return SDL_randf(); });
            if (const char* b = std::getenv("GH_BUYER"); b && std::string(b) == "change")  // tests: one who wants a change
                buyer_offer = gh::make_buyer_offer_with(a, *c, 0.995f, 1, 0, SDL_randf(), 0);
            car_name = def.name;
            if (const gh::PartDef* d = def.part(buyer_offer.part)) part_name = d->name;
            if (buyer_offer.change == gh::BuyerChange::none) {  // E2: someone who loves the look pays a bit more
                const gh::PaintTaste t = gh::roll_paint_taste(*c, def.factory_colors, SDL_randf());
                buyer_offer.taste = int(t);
                buyer_offer.amount = std::round(buyer_offer.amount * gh::paint_taste_factor(t));
                buyer_offer.as_is = std::round(buyer_offer.as_is * gh::paint_taste_factor(t));
            }
            if (settings.updated() && def.kind_id == "tractor") {  // F6: a farmer pays a bit more at planting and harvest
                const int mo = current_month();
                if (gh::farm_season(mo)) {
                    buyer_offer.amount = std::round(buyer_offer.amount * 1.1f);
                    buyer_offer.as_is = std::round(buyer_offer.as_is * 1.1f);
                }
            }
        });
        if (!ok) return;
        m->jobs_since_buyer = 0;
        save_mech_raw();
        std::string buyer_name;  // Enhanced: one of the painted people (people.json), named under the face
        if (talk_on()) {
            std::vector<const gh::talk::Person*> pool;
            for (const auto& p : talk_lib.cast)
                if (!p.portraits.empty() && p.walks_in()) pool.push_back(&p);
            if (!pool.empty()) {
                const gh::talk::Person* who = pool[std::min(pool.size() - 1, size_t(SDL_randf() * float(pool.size())))];
                const char* mood = buyer_offer.kind == gh::BuyerKind::lowball ? "smug"
                                 : buyer_offer.kind == gh::BuyerKind::generous ? "excited"
                                 : buyer_offer.kind == gh::BuyerKind::bonehead ? "starstruck" : "happy";
                buyer_offer.face = gh::talk::portrait(*who, mood, pack);
                buyer_name = who->name;
            }
        }
        if (buyer_offer.face.empty() && !comment_book.customers.empty()) {  // one of the customers (the generous ones look happy)
            const auto& who = comment_book.customers[std::min(comment_book.customers.size() - 1,
                                                              size_t(SDL_randf() * float(comment_book.customers.size())))];
            std::string f = buyer_offer.kind == gh::BuyerKind::lowball ? who.sad : who.happy;
            std::transform(f.begin(), f.end(), f.begin(), [](unsigned char ch) { return char(std::tolower(ch)); });
            buyer_offer.face = "jobs/random/" + f;
        }
        const bool change = buyer_offer.change != gh::BuyerChange::none;
        sounds.play("sound/Sound16/job/bepbeep.wav");
        show(gh::Dialog::job("Buyer", gh::buyer_text(buyer_offer, car_name, part_name) +
                                          (change ? "\n\nDo the work?" : "\n\nSell it?"),
                             buyer_offer.face, gh::buyer_work(buyer_offer), "$" + money(buyer_offer.amount), change ? "buyerchange" : "buyer", {"yes", "no"},
                             buyer_name));
    };
    auto buyer_answer = [&](const std::string& purpose, const std::string& button) {
        gh::Mechanic* m = mech();
        if (!m) return;
        if (purpose == "buyer") {
            if (button == "yes") sell_private(buyer_offer.car_num, buyer_offer.amount);
        } else if (purpose == "buyerchange") {
            if (button == "yes") {  // a deal: the change first, then they come for it
                m->buyer_deal = buyer_offer.to_json();
                save_mech_raw();
                show(gh::Dialog::message(gh::Dialog::Style::game, "Deal",
                     "It's a deal. Do the work and park the car back in your lot, and they'll come by for it."));
            } else {
                show(gh::Dialog::confirm(gh::Dialog::Style::game, "Buyer", "Sell it as it is for $" + money(buyer_offer.as_is) + " instead?",
                                         "buyerasis"));
            }
        } else if (purpose == "buyerasis") {
            if (button == "yes") sell_private(buyer_offer.car_num, buyer_offer.as_is);
        } else if (purpose == "buyercancel") {
            if (button == "yes") {
                m->buyer_deal = nullptr;
                save_mech_raw();
            }
        }
    };
    // Sell pile (Enhanced customer talk): at a calm moment someone may ask to buy one part from the pile.
    std::optional<gh::trades::Offer> pile_swap;  // X8: the pile buyer's swap offer
    std::string pile_swap_took;
    auto pile_check = [&]() {
        gh::Mechanic* m = mech();
        if (!m || !talk_on() || m->sandbox || m->job >= 0 || !m->random_job.is_null() || m->sell_pile.empty() || dlg.open()) return;
        const bool force = std::getenv("GH_PILE") != nullptr;  // tests: an ask at every calm moment
        if (!force && SDL_randf() >= 0.25f) return;
        std::vector<gh::talk::PileItem> items;
        const gh::sellpile::DefFor& def = pile_def;
        for (const auto& it : m->sell_pile) {
            gh::talk::PileItem pi;
            const gh::CarDef* d = pile_def(it.part.car_id);
            if (const gh::PartDef* pd = d ? d->part(it.part.id) : nullptr) pi.part = pd->name;
            for (const auto& ci : car_infos)
                if (ci.id == it.part.car_id) pi.vehicle = gh::talk::vehicle_group(gh::kind_key(ci));
            pi.worth = gh::sellpile::part_worth(def, it.part);
            pi.keep = gh::sellpile::keep_flag(def, it.part) && !it.keep_ok;
            items.push_back(pi);
        }
        auto st = gh::talk::State::from_json(m->talk);
        if (force) st.last_pile = -100;
        pile_offer = gh::talk::pile_ask(talk_lib, st, items, gh::talk::When::now(), talk_rnd);
        m->talk = st.to_json();
        save_mech_raw();
        if (!pile_offer) return;
        std::string face, name;
        if (const gh::talk::Person* who = talk_lib.person(pile_offer->person)) {
            face = gh::talk::portrait(*who, "excited", pack);
            name = who->name;
        }
        sounds.play("sound/Sound16/job/bepbeep.wav");
        pile_swap.reset();
        if (pile_offer->price >= 40 && (std::getenv("GH_TRADE") || SDL_randf() < 0.33f)) {  // X8: or a swap
            auto o = gh::trades::make(trade_goods(*m), pile_offer->price, gh::trades::Regard::normal, false, talk_rnd);
            if (o && trade_fits_room(*m, *o)) {
                std::string mine = items[size_t(pile_offer->index)].part;
                const std::string fits = o->car.empty() ? std::string() : gh::talk::short_car_name(o->car, o->car_id);
                const auto said = gh::talk::pile_swap_line(talk_lib, st, pile_offer->person, o->part, fits, mine, talk_rnd);
                m->talk = st.to_json();
                if (!said.ask.empty()) {
                    pile_swap = o;
                    pile_swap_took = said.took;
                    const bool wished = o->kind == gh::trades::Kind::part && gh::wishlist::has(*m, o->car_id, o->part_id);
                    show(gh::Dialog::job("Sell Pile", pile_offer->text + "\n\n" + said.ask + "\n\n" + gh::trades::value_text(*o) +
                                         (wished ? "\n(On your wishlist.)" : ""), face, "",
                                         "$" + money(pile_offer->price), "pileask", {"cash", "trade", "keep"}, name));
                    return;
                }
            }
        }
        const bool mine_wished = size_t(pile_offer->index) < m->sell_pile.size() &&
                                 gh::wishlist::has(*m, m->sell_pile[size_t(pile_offer->index)].part.car_id, m->sell_pile[size_t(pile_offer->index)].part.id);
        show(gh::Dialog::job("Sell Pile", pile_offer->text + (mine_wished ? "\n\n(It's on your wishlist.) Sell it?" : "\n\nSell it?"), face, "",
                             "$" + money(pile_offer->price), "pileask", {"yes", "no"}, name));
    };
    auto deal_check = [&]() {  // a waiting buyer: is their change done, with the car back in the lot?
        gh::Mechanic* m = mech();
        if (!m || !m->buyer_deal.is_object() || dlg.open()) return;
        if (!settings.updated()) return;  // waits while playing Original
        const gh::BuyerOffer o = gh::BuyerOffer::from_json(m->buyer_deal);
        gh::OwnedCar* c = owned_by_num(o.car_num);
        if (!c) {  // sold or scrapped some other way: the buyer goes elsewhere
            m->buyer_deal = nullptr;
            save_mech_raw();
            return;
        }
        static int checked = -1;  // the car was checked since it came back to the lot (it can't change there)
        if (c->in_workshop || c->parked_bay >= 0) { checked = -1; return; }
        if (checked == o.car_num) return;
        checked = o.car_num;
        bool done = false;
        car_auto(*c, [&](const gh::Auto& a, const gh::CarDef&) { done = gh::buyer_change_done(o, a, c->worn); });
        if (done) sell_private(o.car_num, o.amount);
    };
    // Sell the workshop car (Auction Car in the workshop).
    auto auction_own_car = [&]() {
        gh::Mechanic* m = mech();
        gh::OwnedCar* c = m ? m->workshop_car() : nullptr;
        if (!c) {
            show(gh::Dialog::message(gh::Dialog::Style::game, "Auction Car", "Your Workshop is empty."));
            return false;
        }
        if (c->job_car) {
            show(gh::Dialog::message(gh::Dialog::Style::game, "Auction Car", "You can't sell your customer's car!"));
            return false;
        }
        return true;
    };
    // A fixed-up car: every part on, perfect and bolted down.
    auto check_complete = [&]() {
        gh::Mechanic* m = mech();
        gh::OwnedCar* c = m ? m->workshop_car() : nullptr;
        if (!c || c->job_car || c->complete_shown || !car_is_workshop || !car_state || car_def.id != c->car_id) return;
        if (!gh::car_complete(*car_state, 0)) return;
        for (const auto& f : car_state->fitted())
            if (f.condition < 3 || (!gh::Workshop::bolted_in(*car_state, f) && !car_def.part(f.id)->bolts.empty())) return;
        c->complete_shown = true;
        sounds.music(victory_jingle(), false);  // 0x4609f3
        save_mech();
        show(gh::Dialog::message(gh::Dialog::Style::game, "Car Complete",
             "Congratulations! You've fixed this baby up to Top Condition. And it only took you " +
             gh::format_time_words(c->repair_time) + ". You spent a total of $" + money(c->repair_cost) + "."));
    };
    Uint64 engine_until = 0;  // the engine is running (shaking) until then
    std::string engine_sound_now;  // the Enhanced start take playing (each take is its own voice)
    // Enhanced dyno (dyno.h): a run in progress since dyno_start (0 = none), the sheet it will print, the sheet card
    Uint64 dyno_start = 0;
    gh::DynoSheet dyno_live;
    bool dyno_card = false;
    // Enhanced dyno bay (D4, with the Workshop bay on): the room turns into the dyno cell from DYNO until BACK TO SHOP;
    // dyno_bay_rev changes whenever the cell needs rebuilding (in or out, a new sheet on the monitor or the wall)
    bool dyno_bay_on = false;
    int dyno_bay_rev = 0, bay_dyno_rev = -1;
    int dyno_session_runs = 0;  // pulls since the car went into the dyno bay (the monitor's RUN n)
    constexpr float kDynoSecs = 7.5f, kDynoIdle = 0.9f, kDynoPull = 4.6f;  // as tools/sound/make_dyno_pulls.py
    auto dyno_shown = [&]() {
        // (car_is_workshop: the mechanic's workshop car; with nobody signed in, a --screen workshop preview)
        return settings.updated() && !store_walk && ui.current_name() == "workshop" && car_state && (car_is_workshop || !mech()) && shop.tab == 0 &&
               gh::kind_profile(car_def).engine && !paint_picker && !camera_mode;
    };
    auto dyno_rect = [&]() -> SDL_FRect {
        const SDL_Rect& av = ui.current().view3d;
        return SDL_FRect{float(av.x + av.w - 92), float(av.y + 24), 88, 14};
    };
    auto dyno_back_rect = [&]() -> SDL_FRect {  // BACK TO SHOP, under RUN AGAIN in the dyno bay
        SDL_FRect r = dyno_rect();
        r.y += r.h + 4;
        return r;
    };
    auto dyno_pin_rect = [&]() -> SDL_FRect {  // PIN TO WALL / UNPIN, under BACK TO SHOP
        SDL_FRect r = dyno_back_rect();
        r.y += r.h + 4;
        return r;
    };
    // The dyno's actions as hit-testable rects (Enhanced Screens: plates down the view's right edge; a new layout passes
    // its own): run = DYNO / RUN AGAIN, back and pin only in the dyno bay, pin only with a sheet for this car.
    struct DynoActions { SDL_FRect run{}, back{}, pin{}; bool bay = false, can_pin = false, pinned = false; };
    auto dyno_actions = [&]() {
        DynoActions a;
        a.run = dyno_rect();
        a.back = dyno_back_rect();
        a.pin = dyno_pin_rect();
        a.bay = dyno_bay_on;
        if (gh::Mechanic* m = mech())
            if (const gh::OwnedCar* c = m->workshop_car(); c && c->car_id == car_def.id && c->dyno.ran()) {
                a.can_pin = dyno_bay_on;
                a.pinned = gh::dyno_wall_pinned(m->dyno_wall, car_def.id);
            }
        return a;
    };
    auto toggle_dyno_pin = [&]() {
        gh::Mechanic* m = mech();
        gh::OwnedCar* c = m ? m->workshop_car() : nullptr;
        if (!c || c->car_id != car_def.id || !c->dyno.ran()) return;
        if (gh::dyno_wall_pinned(m->dyno_wall, car_def.id)) {
            gh::dyno_wall_unpin(m->dyno_wall, car_def.id);
            shop.status = "Unpinned: it stays up while it is one of the best.";
        } else if (gh::dyno_wall_pin(m->dyno_wall, {car_def.id, car_def.name, c->dyno})) {
            shop.status = "Pinned to the wall.";
        } else {
            shop.status = "The wall is full of pinned sheets.";
        }
        save_mech();
        ++dyno_bay_rev;
    };
    // The workshop car's best peak ever on the dyno (OwnedCar.dyno_best), 0 when it has never been on it.
    auto dyno_car_best = [&]() {
        if (gh::Mechanic* m = mech())
            if (const gh::OwnedCar* c = m->workshop_car(); c && c->car_id == car_def.id) return c->dyno_best;
        return 0;
    };
    auto leave_dyno_bay = [&]() {
        if (!dyno_bay_on) return;
        dyno_bay_on = false;
        ++dyno_bay_rev;
    };
    // "Dyno 315 hp (stock 225)" from a car's last sheet on a dark strip; "(old sheet)" once the car has changed since
    auto draw_dyno_note = [&](SDL_FRect r, const gh::DynoSheet& d) {  // drawn from r's top left
        if (!d.ran() || !car_state) return;
        const float x = r.x, y = r.y;
        gh::Perf now_perf = gh::perf_scores(*car_state, {car_worn, car_finish});
        if (gh::Job* dj = diag_job()) now_perf.hp = int(std::lround(float(now_perf.hp) * gh::diag::dyno_factor(*dj)));
        const bool current = gh::dyno_current(d, now_perf);
        const std::string t = gh::dyno_line(d) + (current ? "" : "  (old sheet)");
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 170);
        SDL_FRect back{x - 3, y - 2, float(small_font().width(t)) + 6, float(small_font().height()) + 4};
        fill_at(ren, draw, back);
        small_font().draw(draw, t, x, y);
    };
    auto start_dyno = [&]() {
        std::string diag_why;  // a diagnose job's car that won't start for real doesn't go on the dyno either
        if (gh::Job* dj = diag_job(); dj && gh::engine_start(*car_state) == gh::EngineStart::runs)
            if (const auto clue = gh::diag::start_clue(*dj, 0, false); clue.any && clue.r != gh::EngineStart::runs)
                diag_why = "It won't start, so it can't go on the dyno.";
        if (const std::string why = diag_why.empty() ? gh::dyno_refusal(*car_state) : diag_why; !why.empty()) {
            shop.status = why;
            sounds.play("sound/Sound16/engine/false2.wav");
            return;
        }
        gh::Mechanic* m = mech();
        dyno_live = gh::dyno_run(*car_state, {car_worn, car_finish}, unsigned(SDL_rand(1 << 30)), m ? m->work_time : 0);
        if (gh::Job* dj = diag_job()) dyno_live.hp = int(std::lround(float(dyno_live.hp) * gh::diag::dyno_factor(*dj)));  // down on power
        dyno_start = SDL_GetTicks();
        if (!engine_sound_now.empty()) sounds.stop(engine_sound_now);
        engine_sound_now = gh::engine_dyno_sound(pack, gh::engine_type(car_def), unsigned(SDL_rand(1 << 20)));
        sounds.play(engine_sound_now.empty() ? std::string("sound/Sound16/misc/carstart.wav") : engine_sound_now);
        engine_until = dyno_start + Uint64(kDynoSecs * 1000);
        if (settings.workshop_bay() && !dyno_bay_on) { dyno_bay_on = true; ++dyno_bay_rev; dyno_session_runs = 0; }
        ++dyno_session_runs;
        if (gh::Mechanic* dm = mech()) {  // gap check L3: Records and the dyno badges
            gh::add_stat(*dm, "dyno_runs");
            gh::best_stat(*dm, "dyno_best", dyno_live.hp);
        }
        shop.status = "Strapped down on the dyno...";
        SDL_Log("dyno run: %d hp (factory %d)", dyno_live.hp, dyno_live.factory);
    };
    auto dyno_graph = [&](const gh::DynoSheet& d, SDL_FRect g, SDL_Color ink, SDL_Color grid, SDL_Color line, SDL_Color ref, float upto,
                          SDL_Color torque = {0, 0, 0, 0}) {
        const float top = float(std::max(d.hp, d.factory)) * 1.15f + 1.0f;
        SDL_SetRenderDrawColor(ren, grid.r, grid.g, grid.b, grid.a);
        for (int i = 1; i < 4; ++i) {
            SDL_FRect h{g.x, g.y + g.h * float(i) / 4.0f, g.w, 1};
            fill_at(ren, draw, h);
        }
        SDL_SetRenderDrawColor(ren, ink.r, ink.g, ink.b, ink.a);
        SDL_FRect ax{g.x, g.y, 1, g.h}, ay{g.x, g.y + g.h, g.w, 1};
        fill_at(ren, draw, ax);
        fill_at(ren, draw, ay);
        if (d.factory > 0) {  // the factory figure as a dashed line to beat
            const float fy = g.y + g.h * (1.0f - float(d.factory) / top);
            SDL_SetRenderDrawColor(ren, ref.r, ref.g, ref.b, ref.a);
            for (float xx = g.x; xx < g.x + g.w; xx += 6) {
                SDL_FRect dash{xx, fy, 3, 1};
                fill_at(ren, draw, dash);
            }
        }
        if (torque.a) {  // torque on its own scale, under the power line
            const float tt = float(std::max(1, gh::dyno_peak_torque(d))) * 1.15f;
            SDL_SetRenderDrawColor(ren, torque.r, torque.g, torque.b, torque.a);
            const int n = int(g.w);
            for (int i = 0; i <= n; ++i) {
                const float x = float(i) / float(n);
                if (x > upto) break;
                SDL_FRect px{g.x + x * g.w, g.y + g.h * (1.0f - gh::dyno_torque_at(d, x) / tt) - 1, 1.5f, 1.5f};
                fill_at(ren, draw, px);
            }
        }
        SDL_SetRenderDrawColor(ren, line.r, line.g, line.b, line.a);
        const int steps = int(g.w);
        for (int i = 0; i <= steps; ++i) {
            const float x = float(i) / float(steps);
            if (x > upto) break;
            const float v = float(d.hp) * gh::dyno_curve_at(d, x);
            SDL_FRect px{g.x + x * g.w, g.y + g.h * (1.0f - v / top) - 1, 1.5f, 2};
            fill_at(ren, draw, px);
        }
    };
    // The dyno's monitor in rect mon (about 300 x 86): live power (yellow) and torque (orange), rpm, horsepower, the
    // factory figure and the car's best ever, secs into the run; run = pulls this visit to the dyno bay (0: not shown).
    auto draw_dyno_monitor = [&](SDL_FRect mon, const gh::DynoSheet& d, float secs, int best, int run) {
        const float x_now = std::clamp((secs - kDynoIdle) / kDynoPull, 0.0f, 1.0f);
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 215);
        fill_at(ren, draw, mon);
        SDL_SetRenderDrawColor(ren, 214, 165, 33, 255);
        rect_at(ren, draw, mon);
        dyno_graph(d, {mon.x + 8, mon.y + 8, mon.w - 110, mon.h - 22}, {200, 200, 200, 255}, {60, 60, 60, 255},
              {242, 183, 5, 255}, {150, 150, 150, 255}, x_now, {232, 112, 36, 255});
        const float rpm_lo = std::min(1000.0f, float(d.redline) * 0.3f);
        const float pull = secs < kDynoIdle ? 0.0f : secs < kDynoIdle + kDynoPull ? x_now
                         : std::exp(-(secs - kDynoIdle - kDynoPull - 0.4f) * 2.2f);
        const int rpm = int(std::lround((secs < kDynoIdle ? 800.0f : rpm_lo + (float(d.redline) - rpm_lo) * std::min(1.0f, pull)) / 50.0f)) * 50;
        const bool after = secs > kDynoIdle + kDynoPull;
        const int hp_now = secs < kDynoIdle ? 0 : after ? d.hp : int(std::lround(float(d.hp) * gh::dyno_curve_at(d, x_now)));
        const float tx = mon.x + mon.w - 96;
        const int tq_now = secs < kDynoIdle ? 0 : int(std::lround(gh::dyno_torque_at(d, after ? x_now : x_now)));
        small_font().draw(draw, std::string(after ? "PEAK HP" : "HP") + (run > 0 ? "  RUN " + std::to_string(run) : ""), tx, mon.y + 6);
        fonts.cash.draw(draw, std::to_string(hp_now), tx, mon.y + 16);
        small_font().draw(draw, "RPM " + std::to_string(rpm) + "  TQ " + std::to_string(after ? gh::dyno_peak_torque(d) : tq_now), tx, mon.y + 44);
        small_font().draw(draw, "Factory " + std::to_string(d.factory), tx, mon.y + 56);
        if (best > 0) small_font().draw(draw, "Best " + std::to_string(best), tx, mon.y + 68);
    };
    // The printed dyno sheet as a paper card in rect card (dyno_sheet_size gives the size it wants).
    auto dyno_sheet_size = [&](const gh::DynoSheet& d) {
        return SDL_FPoint{250, float(fonts.tiny_black.height()) * (d.comfort >= 0 ? 6.0f : 5.0f) + 120};
    };
    auto draw_dyno_sheet = [&](SDL_FRect card, const gh::DynoSheet& d, const std::string& name) {
        const float w = card.w, h = card.h;
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 120);
        SDL_FRect shade{card.x + 3, card.y + 3, w, h};
        fill_at(ren, draw, shade);
        SDL_SetRenderDrawColor(ren, 250, 246, 230, 255);
        fill_at(ren, draw, card);
        SDL_SetRenderDrawColor(ren, 120, 110, 80, 255);
        rect_at(ren, draw, card);
        const gh::BitmapFont& ink = fonts.tiny_black;
        ink.draw(draw, "DYNO SHEET  -  " + ink.fit(name, int(w) - 110), card.x + 8, card.y + 6);
        SDL_FRect rule{card.x + 8, card.y + 8 + float(ink.height()), w - 16, 1};
        fill_at(ren, draw, rule);
        dyno_graph(d, {card.x + 10, card.y + 22, w - 20, 62}, {60, 60, 60, 255}, {215, 208, 185, 255}, {196, 48, 43, 255},
              {120, 120, 120, 255}, 1.0f, {50, 90, 180, 255});
        float ty = card.y + 92;
        const int gain = d.hp - d.factory;
        ink.draw(draw, "Peak " + std::to_string(d.hp) + " hp at " + std::to_string(d.peak_rpm) + " rpm", card.x + 10, ty);
        ty += float(ink.height()) + 2;
        int tq_rpm = 0;
        const int tq = gh::dyno_peak_torque(d, &tq_rpm);
        ink.draw(draw, "Torque " + std::to_string(tq) + " lb-ft at " + std::to_string(tq_rpm) + " rpm", card.x + 10, ty);
        ty += float(ink.height()) + 2;
        ink.draw(draw, "Factory " + std::to_string(d.factory) + " hp   " + (gain >= 0 ? "Gain +" : "Down ") + std::to_string(std::abs(gain)),
                 card.x + 10, ty);
        ty += float(ink.height()) + 5;
        const float star_h = float(ink.height()) - 1;
        auto stars = [&](const char* label, int score) {
            ink.draw(draw, label, card.x + 10, ty);
            draw_stars(ren, draw, card.x + 70, ty + 1, star_h, gh::perf_stars(score));
            ty += float(ink.height()) + 2;
        };
        stars("Handling", d.handling);
        stars("Looks", d.looks);
        if (d.comfort >= 0) stars("Comfort", d.comfort);
    };
    // The car's performance in rect r (one line, small font): horsepower against the factory figure, then handling,
    // looks and (where it matters) comfort as stars. A new layout's condition plate can call it with its own rect.
    auto draw_perf_line = [&](SDL_FRect r, const gh::Perf& now, const gh::Perf& stock) {
        float lx = r.x;
        const float ly = r.y;
        auto text = [&](const std::string& t) { small_font().draw(draw, t, lx, ly); lx += float(small_font().width(t)); };
        if (now.hp >= 0) text("HP " + std::to_string(now.hp) + " (stock " + std::to_string(stock.hp) + ")   ");
        auto stars = [&](const char* label, int score) {
            text(label);
            lx += draw_stars(ren, draw, lx + 2, ly + 1, r.h - 2, gh::perf_stars(score)) + 10;
        };
        stars("Handling", now.handling);
        stars("Looks", now.looks);
        if (now.comfort >= 0) stars("Comfort", now.comfort);
    };
    const SDL_FRect job_tab{522, 147, 118, 118};  // Job Help (0x44eccf): over Put Car In Lot / Get A Job / Auction Car, grayed in a job
    int drag_row = -1;  // bin row being dragged
    bool drag_held = false, drag_drop = false;  // Drag Lock: a part picked up by a click; the next click drops it
    SDL_FPoint drag_from{};
    // A bin part going on the car (0x41fc1f): button2, then the Air Ratchet puts its bolts in.
    auto put_on = [&](int row) {
        if (!car_state || shop.ratchet_on()) return;
        auto r = shop.start_attach(*car_state, row);
        if (r == gh::Workshop::Start::refused) {
            if (!shop.error.empty()) { show(gh::Dialog::message(gh::Dialog::Style::game, "Assembly Error!", shop.error)); if (mech()) gh::add_stat(*mech(), "assembly_errors"); }
        } else {
            sounds.play("sound/Sound16/button/button2.wav");
            refresh_hidden();
            if (r == gh::Workshop::Start::ratchet) ratchet_zoom();
            save_mech();
        }
        SDL_Log("workshop: %s", shop.status.c_str());
    };
    auto click_bin = [&](SDL_FPoint p) {
        if (!car_state || ui.current_name() != "workshop" || bin_folded()) return;
        int row = bin_slot_at(p);
        if (row < 0) return;
        put_on(row);
    };
    // A button's click: its own sound (view tabs, Show Condition, catalog tabs...) or the default one.
    // Shop Manual spoiler guard: story and secret pages wait until the signed-in mechanic gets there.
    manual.set_unlocked([&](const std::string& u) {
        const gh::Mechanic* m = mech();
        if (!m) return false;
        if (u == "chapter2") return m->chapter2_opened;
        if (u == "chapter3") return m->chapter3_opened;
        if (u == "chapter4") return m->chapter4_opened;
        if (u == "chapter5") return m->chapter5_opened;
        if (u == "finale") return m->stats.count("finale") > 0;  // N11: after the last chapter
        if (u.rfind("skill:", 0) == 0) return m->skill >= std::atoi(u.c_str() + 6);
        if (u.rfind("badge:", 0) == 0) return gh::badge_earned(*m, u.substr(6));
        return false;
    });
    // Parts Glossary (E12): every part of the official vehicles, from the game data, made once when first read.
    manual.set_live("parts", [&, rows = std::make_shared<std::vector<gh::ManualEntry>>()]() {
        if (!rows->empty()) return *rows;
        struct Seen { int region = 1; float lo = 0, hi = 0; int vehicles = 0; std::string about; };
        std::map<std::string, Seen> by;
        for (const auto& folder : car_list) {
            if (!pack.exists("cars/" + folder + "/" + folder + ".gltf")) continue;  // the player's own stay out
            gh::CarDef d;
            std::string err;
            if (!gh::load_cardef(pack, folder, d, err)) continue;
            std::set<std::string> here;
            for (const auto& p : d.parts) {
                if (p.name.empty() || !here.insert(p.name).second) continue;
                auto [it, fresh] = by.try_emplace(p.name);
                Seen& s = it->second;
                if (fresh) { s.region = int(p.region); s.lo = s.hi = p.cost_max; }
                s.lo = std::min(s.lo, p.cost_max);
                s.hi = std::max(s.hi, p.cost_max);
                ++s.vehicles;
                if (s.about.empty()) s.about = p.about;
            }
        }
        static const char* tab[4] = {"", "Engine", "Body", "Running Gear"};
        for (const auto& [name, s] : by) {
            char line[96];
            const int lo = int(std::lround(s.lo)), hi = int(std::lround(s.hi));
            const char* t = tab[std::clamp(s.region, 1, 3)];
            const char* pl = s.vehicles == 1 ? "" : "s";
            if (lo == hi) std::snprintf(line, sizeof line, "%s, $%d, %d vehicle%s", t, lo, s.vehicles, pl);
            else std::snprintf(line, sizeof line, "%s, $%d to $%d, %d vehicle%s", t, lo, hi, s.vehicles, pl);
            gh::ManualEntry e{"", name, {line}};
            if (!s.about.empty()) e.lines.push_back(s.about);
            if (const std::string pic = "manual/parts/" + gh::glossary_slug(name) + ".png"; pack.exists(pic)) {
                e.face = pic;  // L2: the part turning (tools/manual_parts.py)
                e.face_frames = gh::kGlossaryFrames;
            }
            rows->push_back(std::move(e));
        }
        return *rows;
    });
    manual.set_live("customers", [&] {  // the Customer Book (D14): everyone met, newest first
        std::vector<gh::ManualEntry> rows;
        const gh::Mechanic* m = mech();
        if (!m || !talk_on()) return rows;
        const auto st = gh::talk::State::from_json(m->talk);
        for (const auto& met : gh::talk::met_people(talk_lib, st)) {
            gh::ManualEntry e;
            const std::string mood = met.log.moods.empty() ? std::string("happy") : met.log.moods.back();
            e.face = gh::talk::portrait(*met.person, mood, pack);
            e.name = !met.person->name.empty() ? met.person->name : met.person->call;
            e.lines.push_back(std::to_string(met.log.jobs) + (met.log.jobs == 1 ? " job" : " jobs") + ". Left " + gh::talk::mood_words(mood) + " last time.");
            if (!met.log.last_car.empty()) e.lines.push_back("Last car: " + met.log.last_car);
            rows.push_back(std::move(e));
        }
        return rows;
    });
    auto manual_on = [&]() { return settings.updated() && !manual.pages().empty(); };
    auto open_manual = [&]() {
        if (!manual_on()) return false;
        {   // G3: the owner's manual pages of the player's own vehicles (Your Vehicles), read fresh each time
            std::vector<gh::ManualPage> own;
            for (const auto& folder : car_list) {
                if (pack.exists("cars/" + folder + "/" + folder + ".gltf")) continue;
                const auto j = custom_pack.load_json("cars/" + folder + "/car.json");
                if (!j || !j->is_object() || !j->contains("owners") || !(*j)["owners"].is_string()) continue;
                gh::ManualPage p;
                p.id = "own:" + folder;
                p.tab = "maker";
                p.section = "Your Vehicles";
                p.title = j->value("name", folder);
                const std::string about = j->contains("about") && (*j)["about"].is_string() ? (*j)["about"].get<std::string>() : "";
                p.basics = {about.empty() ? std::string("One of your own, made in the Model Creator.") : about.substr(0, gh::CarEditor::kVehicleAboutMax)};
                p.depth = {(*j)["owners"].get<std::string>().substr(0, gh::CarEditor::kOwnersMax)};
                const std::string pic = gh::u8str(gh::u8path(custom_root) / "cars" / gh::u8path(folder) / "owners.png");
                std::error_code ec;
                if (std::filesystem::is_regular_file(gh::u8path(pic), ec)) p.pic = {pic, p.title, 0, 100, {}};
                p.words = {"your vehicles", "owner"};
                own.push_back(std::move(p));
            }
            // C4: a logbook page for each of the player's own vehicles, its entries newest first (live rows)
            if (gh::Mechanic* m = mech(); m && settings.updated()) {
                if (m->workshop_car() && car_is_workshop) save_mech();  // the Workshop car as it stands, for "In the shop now"
                std::map<int, int> models;
                for (const auto& c : m->cars) if (!c.job_car) ++models[c.car_id];
                for (auto& c : m->cars) {
                    if (c.job_car) continue;
                    if (!c.in_workshop) log_sync(*m, c);
                    else if (c.log.empty() && !c.log_snap.set) log_start(*m, c, "");
                    if (c.log.empty()) continue;
                    const gh::CarInfo* info = gh::find_car(car_infos, c.car_id);
                    gh::ManualPage p;
                    p.id = "log:" + std::to_string(c.career_num);
                    p.tab = "lot";
                    p.section = "Logbooks";
                    p.title = (info ? info->name : std::string("Vehicle")) + (models[c.car_id] > 1 ? " #" + std::to_string(c.career_num) : std::string());
                    p.basics = {gh::logbook::summary(c) + "."};
                    p.live = p.id;
                    p.live_empty = "Nothing yet.";
                    p.see = {"logbook"};
                    p.words = {"logbook", "history", "owners"};
                    const int num = c.career_num;
                    manual.set_live(p.id, [&, num] {
                        std::vector<gh::ManualEntry> rows;
                        const gh::Mechanic* mm = mech();
                        if (!mm) return rows;
                        for (const auto& c2 : mm->cars) {
                            if (c2.career_num != num || c2.job_car) continue;
                            auto list = gh::logbook::rows(c2);
                            const size_t now = c2.in_workshop ? gh::logbook::changes(c2, 0, log_names).size() : 0;
                            if (now > 0) {  // work on it in the Workshop now, written when it leaves
                                auto ch = gh::logbook::changes(c2, 0, log_names);
                                list.insert(list.begin(), ch.begin(), ch.end());
                            }
                            for (size_t i = 0; i < list.size(); ++i) {
                                const auto& e = list[i];
                                const auto wrapped = gh::Fonts::wrap(fonts.tiny_black, e.text, 226);
                                for (size_t k = 0; k < wrapped.size(); k += 2) {  // two lines a row; longer ones carry on below
                                    gh::ManualEntry r;
                                    r.name = k > 0 ? std::string() : i < now ? std::string("In the shop now") : gh::logbook::when(e);
                                    r.lines.assign(wrapped.begin() + long(k), wrapped.begin() + long(std::min(k + 2, wrapped.size())));
                                    rows.push_back(std::move(r));
                                }
                            }
                        }
                        return rows;
                    });
                    own.push_back(std::move(p));
                }
            }
            manual.set_extra_pages(std::move(own));
        }
        manual.open(ui.current_name());
        sounds.play("sound/Sound16/dialog/dialog8.wav");
        return true;
    };
    auto manual_result = [&](const std::string& r) {
        if (r.empty()) return;
        if (r == "close") { sounds.play("sound/Sound16/dialog/dialog9.wav"); return; }
        if (r == "mark") { settings.manual_marks = manual.marks(); save_settings(); }
        sounds.play(ui.click_sound());
    };
    auto click_sound_for = [&](const std::string& action) -> std::string {
        for (const auto& b : ui.current().buttons)
            if (b.action == action && !b.sound.empty()) {
                if (action == "show_condition" && shop.show_condition) return "sound/Sound16/misc/condition2.wav";  // turning it off
                return b.sound;
            }
        return ui.click_sound();
    };
    // G7 mode tabs: what carries across when the Editors switch mode
    auto modeler_open_stem = [&](const std::string& stem_in) {
        std::string stem = stem_in;
        const bool is_prop = stem.rfind("Prop: ", 0) == 0;
        if (is_prop) stem = stem.substr(6);
        std::ifstream in(gh::u8path(is_prop ? props_dir : models_dir) / gh::u8path(stem + ".json"));
        gh::ModelDoc d;
        std::string err;
        nlohmann::json j = nlohmann::json::parse(in, nullptr, false);
        if (j.is_discarded() || !gh::model_from_json(j, d, err)) { modeler.status = "Can't open " + stem + "."; return false; }
        if (!d.source_car.empty()) gh::load_model_images(pack, d, draw.upscaled());
        gh::resolve_piece_pictures(d, models_dir);
        modeler.reset(std::move(d), stem);
        modeler.status = "Opened " + modeler.doc.name + ".";
        modeler_build(true);
        return true;
    };
    auto act = [&](std::string action) {
        if (action.empty()) return;
        if (ui.current_name() == "truckyard" && (action == "next_car" || action == "prev_car")) {  // walk your bays, then the overview
            std::vector<int> bays{-1};
            for (const auto& d : ty_draws) if (d.bay >= 0 && std::find(bays.begin(), bays.end(), d.bay) == bays.end()) bays.push_back(d.bay);
            size_t at = size_t(std::find(bays.begin(), bays.end(), ty_bay) - bays.begin()) % bays.size();
            at = action == "next_car" ? (at + 1) % bays.size() : (at + bays.size() - 1) % bays.size();
            ty_go(bays[at]);
            return;
        }
        if (ui.current_name() == "catalog" && !seen_unlocks.empty()) {  // NEW tags go once their page was looked at
            if (gh::Mechanic* sm = mech())
                for (const auto& k : seen_unlocks) sm->new_unlocks.erase(std::remove(sm->new_unlocks.begin(), sm->new_unlocks.end(), k), sm->new_unlocks.end());
            seen_unlocks.clear();
        }
        if (!ends_with(action, "_go")) sounds.play(click_sound_for(action));  // "_go": a box's Yes, already clicked
        if (action == "auction_car") {  // 0x41453b: asks first
            if (auction_own_car())
                show(gh::Dialog::confirm(gh::Dialog::Style::game, "Auction Car",
                     "You are about to auction your car. Once it's on the block, the only way to get it back is to bid on it. "
                     "Do you want to continue?", "auctioncar"));
            return;
        }
        if (action == "auction_car_go") {
            auction_selling = true;
            action = "goto:auction";
        }
        if (action == "goto:signin" && ui.current_name() == "workshop" && mech() && job_by_id(mech()->job)) {  // 0x414d34
            show(gh::Dialog::confirm(gh::Dialog::Style::game, "Job Active",
                 "If you leave now, you'll have to restart this job when you return!", "jobexit"));
            return;
        }
        if (action.rfind("mode:", 0) == 0) {  // G7: the Editors' mode tabs
            const std::string to = action.substr(5);
            const std::string here = ui.current_name() == "editor" ? "editor" : modeler.part_mode ? "part" : "modeler";
            if (to == here) return;
            carry_from_editor = here == "editor";
            carry_to_editor = to == "editor";
            carry_part_mode = to == "part";
            carry_car = here == "editor" ? (editor.has_car() ? editor.car().folder : std::string()) : modeler.doc.car_folder;
            if (here == "editor") action = "goto:modeler";
            else if (to == "editor") action = "goto:editor";
            else action = "model_partmode";
        }
        if (in_practice && action.rfind("goto:", 0) == 0 && action != "goto:workshop" && action != "goto:catalog" &&
            action != "goto:junkyard") {  // C1: leaving the practice workshop goes back to the Car Editor
            sign_out();
            in_practice = false;
            action = "goto:editor";
        }
        if (action == "goto:signin" && ui.current_name() == "editor" && editor.dirty()) {
            dlg = gh::Dialog::confirm(gh::Dialog::Style::game, "Not Saved",
                                      "Your changes to " + editor.def().name + " aren't saved. Leave anyway?", "editorleave");
            return;
        }
        if (action == "editorleave_go") action = "goto:signin";
        if (action == "goto:modeler" && ui.current_name() == "editor" && editor.dirty()) {
            dlg = gh::Dialog::confirm(gh::Dialog::Style::game, "Not Saved",
                                      "Your changes to " + editor.def().name + " aren't saved. Leave anyway?", "editortomodeler");
            return;
        }
        if (action == "editortomodeler_go") action = "goto:modeler";
        if (action == "goto:editor" && ui.current_name() == "modeler" && modeler.dirty()) {
            dlg = gh::Dialog::confirm(gh::Dialog::Style::game, "Not Saved",
                                      "Your model " + modeler.doc.name + " isn't saved. Leave anyway?", "modelerleave");
            return;
        }
        if (action == "modelerleave_go") action = "goto:editor";
        if (action == "modelerpartmode_go") action = "model_partmode!";
        if (action == "model_partmode" || action == "model_partmode!") {
            if (action == "model_partmode" && modeler.dirty()) {
                dlg = gh::Dialog::confirm(gh::Dialog::Style::game, "Not Saved",
                                          (modeler.part_mode ? "Your part " : "Your model ") + modeler.doc.name + " isn't saved. Leave anyway?",
                                          "modelerpartmode");
                return;
            }
            if (modeler.part_mode) modeler.leave_part_mode();
            else { fill_spot_sizes(); modeler.new_part(); }
            modeler_part_labels();
            modeler_build(true);
            modeler.status = modeler.part_mode ? "Build the part inside the box: the middle of its spot." : "";
            SDL_Log("modeler: part mode %s", modeler.part_mode ? "on" : "off");
            return;
        }
        if (action == "model_car" && modeler.part_mode) { modeler_fit_open(); return; }
        if (action == "model_car" && modeler.doc.prop) { modeler.list_tools(); return; }  // a prop: where it stands (TOOLS)
        if (action == "model_car") {
            const bool remodel = !modeler.doc.source_car.empty();
            if (!modeler_make_car()) { SDL_Log("modeler: %s", modeler.status.c_str()); return; }
            if (remodel) return;  // the official car keeps its parts: nothing to set up in the car editor
            action = "goto:editor";
            if (!modeler_report.empty()) dlg = gh::Dialog::message(gh::Dialog::Style::game, "Car Made", modeler_report);
        }
        if (action == "model_new" && modeler.part_mode) {  // part mode: NEW starts a new part (no Car/Bike question)
            if (modeler.dirty()) {
                dlg = gh::Dialog::confirm(gh::Dialog::Style::game, "Not Saved",
                                          "Your part " + modeler.doc.name + " isn't saved. Start a new one anyway?", "modelernewpart");
                return;
            }
            action = "model_new:part";
        }
        if (action == "modelernewpart_go") action = "model_new:part";
        if (action == "model_new" && settings.updated()) {  // Enhanced: a car or a bike (bikes are Enhanced only)
            modeler.commit_typing();
            modeler.picker_files = {"Car"};  // then one starter per bike type
            for (const auto& t : gh::bike_starter_names()) modeler.picker_files.push_back("Bike: " + t);
            new_kind_rows.clear();  // then every other vehicle type (data/kinds)
            for (size_t n = 0; n < gh::kind_profile("bike").starters.size(); ++n) {  // bike starters from data (minibike)
                modeler.picker_files.push_back("Bike: " + gh::kind_profile("bike").starters[n].first);
                new_kind_rows.push_back("bike#" + std::to_string(n));
            }
            for (const auto& k : gh::kind_profiles()) {
                if (k.id == "car" || k.id == "bike") continue;
                if (k.starters.empty()) { modeler.picker_files.push_back(k.label); new_kind_rows.push_back(k.id); continue; }
                for (size_t n = 0; n < k.starters.size(); ++n) {  // one row per starter: "ATV: Side-by-side"
                    modeler.picker_files.push_back(k.label + ": " + k.starters[n].first);
                    new_kind_rows.push_back(k.id + "#" + std::to_string(n));
                }
            }
            modeler.picker_files.push_back("Prop (a sign or stand for the lot or the auction)");  // B17
            modeler.picker_files.push_back("Person (the auction crowd, crew ads)");                // G6
            modeler.pick = gh::ModelCreator::Pick::kinds;
            modeler.picker_scroll = 0;
            modeler.picker_open = true;
            return;
        }
        if (action == "model_new") action = "model_new:car";
        if (action.rfind("model_new:kind:", 0) == 0) {  // another vehicle type's starter
            new_kind = action.substr(15);
            action = "model_new:other";
        }
        if (action.rfind("model_new:bike:", 0) == 0) {  // a bike starter by type (gh::bike_starter_names)
            new_bike_type = std::max(0, atoi(action.c_str() + 15));
            action = "model_new:bike";
        }
        if ((action == "model_new:car" || action == "model_new:bike" || action == "model_new:other" || action == "model_new:prop" ||
             action == "model_new:person") && modeler.dirty()) {
            dlg = gh::Dialog::confirm(gh::Dialog::Style::game, "Not Saved",
                                      "Your model " + modeler.doc.name + " isn't saved. Start a new one anyway?",
                                      action == "model_new:bike" ? "modelernewbike" : action == "model_new:other" ? "modelernewother"
                                      : action == "model_new:prop" ? "modelernewprop" : action == "model_new:person" ? "modelernewperson" : "modelernew");
            return;
        }
        if (action == "modelernewprop_go") action = "model_new:prop";
        if (action == "modelernewperson_go") action = "model_new:person";
        if (action == "model_new:person") {  // G6: a person for the auction crowd or crew ads
            modeler.new_person(uint32_t(SDL_GetTicks()) * 2654435761u + 7u);
            modeler_part_labels();
            modeler_build(true);
            return;
        }
        if (action == "model_new:prop") {
            modeler.reset(gh::starter_prop());
            modeler_build(true);
            modeler.status = "A prop: TOOLS sets where it stands.";
            return;
        }
        if (action == "modelernew_go") action = "model_new:car";
        if (action == "modelernewbike_go") action = "model_new:bike";
        if (action == "modelernewother_go") action = "model_new:other";
        if (action.rfind("modelopen:", 0) == 0 && action.ends_with("_go")) {
            size_t i = size_t(std::atoi(action.c_str() + 10));
            if (i < modeler.picker_files.size()) action = "modelload:" + modeler.picker_files[i];
            else return;
        }
        if (action.rfind("modelload:Official: ", 0) == 0) {  // an official car's pieces, to remodel
            const std::string folder = action.substr(20);
            gh::ModelDoc d;
            std::string err;
            if (!gh::model_from_car(pack, folder, d, err, draw.upscaled())) modeler.status = "Can't open " + folder + ".";
            else {
                std::vector<std::string> taken = gh::saved_models(models_dir);
                d.name = folder + " Remodel";
                modeler.reset(std::move(d), gh::custom_folder_name(folder + " Remodel", taken));
                modeler.status = "Opened " + folder + ".";
            }
            SDL_Log("modeler: %s", modeler.status.c_str());
            return;
        }
        if (action.rfind("modelload:Person: ", 0) == 0) {  // G6: a saved person
            const std::string stem = action.substr(18);
            gh::PersonLook pl;
            std::string err;
            if (gh::load_own_person(people_dir, stem, pl, err)) {
                modeler.open_person(pl, stem);
                modeler.status = "Opened " + modeler.doc.name + ".";
                modeler_part_labels();
                modeler_build(true);
            } else modeler.status = "Can't open " + stem + ".";
            return;
        }
        if (action.rfind("modelload:Farm prop: ", 0) == 0) {  // M4: a ready-made farm implement from the pack, opened unsaved
            const std::string stem = action.substr(21);
            gh::ModelDoc d;
            std::string err;
            auto j = pack.load_json("props/" + stem + ".json");
            if (!j || !gh::model_from_json(*j, d, err) || !d.prop) { modeler.status = "Can't open " + stem + "."; return; }
            modeler.reset(std::move(d));
            modeler.status = "A ready-made prop: SAVE it to keep it, TOOLS sets where it stands.";
            modeler_build(true);
            return;
        }
        if (action.rfind("modelload:", 0) == 0) {
            modeler_open_stem(action.substr(10));
            SDL_Log("modeler: %s", modeler.status.c_str());
            return;
        }
        if (action == "model_new:part") {
            modeler.new_part();
            modeler_build(true);
            modeler.status.clear();
            return;
        }
        if (action == "model_open" && modeler.part_mode) {  // the parts library: official parts, then yours
            modeler.commit_typing();
            lib_list = gh::list_library(pack, &custom_pack);
            modeler.picker_files.clear();
            for (const auto& lp : lib_list) modeler.picker_files.push_back((lp.official ? "Official: " : "Yours: ") + lp.name);
            modeler.pick = gh::ModelCreator::Pick::library;
            modeler.picker_scroll = 0;
            modeler.picker_open = true;
            return;
        }
        if (action.rfind("partopen:", 0) == 0) {  // partopen:<row>[_go]
            const size_t i = size_t(std::atoi(action.c_str() + 9));
            if (i >= lib_list.size()) return;
            const gh::LibPart lp = lib_list[i];
            const gh::AssetPack& from = lp.official ? pack : custom_pack;
            gh::ModelDoc d;
            std::string err;
            bool ok = false;
            if (!lp.official && lp.model.is_object()) ok = gh::model_from_json(lp.model, d, err);
            if (!ok) {
                gh::Model m;
                if (gh::load_lib_mesh(from, lp, m, err, false)) { d = gh::doc_from_mesh(m, lp.name); ok = true; }
            }
            if (!ok) { modeler.status = "Can't open " + lp.name + "."; return; }
            d.name = lp.name;
            fill_spot_sizes();
            modeler.start_part(lp, std::move(d));
            modeler_build(true);
            modeler.status = "Opened " + lp.name + (lp.official ? " (official: SAVE keeps your own copy)." : ".");
            SDL_Log("modeler: %s", modeler.status.c_str());
            return;
        }
        if (action == "model_save" && modeler.part_mode) {
            std::string err;
            if (!modeler.save_to_library(custom_root, err)) modeler.status = "Couldn't save the part: " + err;
            custom_pack.open(custom_root);
            SDL_Log("modeler: %s", modeler.status.c_str());
            return;
        }
        if (action == "model_new:other") {
            modeler.reset(gh::starter_for_kind(pack, new_kind));
            modeler_build(true);
            modeler.status.clear();
            return;
        }
        if (action == "model_new:car" || action == "model_new:bike") {
            modeler.reset(action == "model_new:bike" ? gh::starter_bike(new_bike_type) : gh::starter_model());
            modeler_build(true);
            modeler.status.clear();
            return;
        }
        if (action.rfind("modeltool:", 0) == 0) {  // Model Creator tools the game carries out (views, ghost, check...)
            const std::string t = action.substr(10);
            const float kFlat = std::tan(0.75f / 2) / std::tan(0.05f / 2);  // the same framing through a long lens
            if (t == "view:flat") {
                modeler_flat = !modeler_flat;
                cam.fov_y = modeler_flat ? 0.05f : 0.75f;
                cam.distance = modeler_flat ? cam.distance * kFlat : cam.distance / kFlat;
                cam.max_distance = std::max(cam.max_distance, cam.distance * 4);
                modeler.status = modeler_flat ? "Flat view: lines up with blueprints." : "Normal view.";
            } else if (t == "view:solo") {
                modeler_solo = !modeler_solo;
                modeler.status = modeler_solo ? "Only this part." : "Every part.";
            } else if (t.rfind("view:", 0) == 0) {
                const std::string v = t.substr(5);
                if (v == "front") { cam.yaw = 0; cam.pitch = 0; }
                else if (v == "side") { cam.yaw = 1.5708f; cam.pitch = 0; }
                else if (v == "back") { cam.yaw = 3.14159f; cam.pitch = 0; }
                else if (v == "top") { cam.yaw = 1.5708f; cam.pitch = 1.5f; }
                modeler.status.clear();
                if (v == "light") {  // C12
                    modeler.light_preview = (modeler.light_preview + 1) % 4;
                    modeler.status = std::string("Light: ") + gh::ModelCreator::light_name(modeler.light_preview) + ".";
                }
            } else if (t == "ghost") {
                modeler.picker_files.clear();
                ghost_folders.clear();
                if (ghost_gpu) { modeler.picker_files.push_back("(No ghost)"); ghost_folders.push_back(""); }
                for (const auto& ci : gh::list_cars(pack)) {
                    if (!settings.updated() && gh::enhanced_only(ci)) continue;  // bikes, off-road, the 2000s cars: Enhanced only
                    modeler.picker_files.push_back(ci.name);
                    ghost_folders.push_back(ci.folder);
                }
                modeler.pick = gh::ModelCreator::Pick::ghosts;
                modeler.picker_scroll = 0;
                modeler.picker_open = true;
            }
            if (t == "engine") {  // A6: the engine sounds this type may have (data/kinds "engines"; empty = all)
                const gh::KindProfile& kp = gh::kind_profile(modeler.doc.kind);
                modeler.picker_files = {"The original sounds"};
                modeler.engine_rows = {""};
                for (const auto& e : gh::engine_list(&pack)) {
                    if (!kp.engines.empty() && std::find(kp.engines.begin(), kp.engines.end(), e.id) == kp.engines.end()) continue;
                    modeler.picker_files.push_back(e.label);
                    modeler.engine_rows.push_back(e.id);
                }
                modeler.pick = gh::ModelCreator::Pick::engines;
                modeler.picker_scroll = 0;
                modeler.picker_open = true;
                return;
            }
            if (t == "check" || t == "backups" || t == "photo") action = "model" + t;  // handled below
            else return;
        }
        if (action == "modelcheck") {
            modeler.commit_typing();
            const auto issues = gh::check_model(modeler.doc);
            modeler.picker_files.clear();
            modeler.check_pieces.clear();
            for (const auto& is : issues) { modeler.picker_files.push_back(is.text); modeler.check_pieces.push_back(is.piece); }
            if (issues.empty()) { modeler.status = "Checked: nothing wrong found."; return; }
            modeler.pick = gh::ModelCreator::Pick::check;
            modeler.picker_scroll = 0;
            modeler.picker_open = true;
            modeler.status = std::to_string(issues.size()) + (issues.size() == 1 ? " thing" : " things") + " to look at.";
            return;
        }
        if (action == "modelbackups") {
            if (modeler.file.empty()) { modeler.status = "Save it first: earlier saves are kept from then on."; return; }
            modeler.picker_files.clear();
            backup_files = gh::model_backups(models_dir, modeler.file);
            for (const auto& f : backup_files) modeler.picker_files.push_back(gh::backup_label(f));
            if (backup_files.empty()) { modeler.status = "No earlier saves of " + modeler.doc.name + " yet."; return; }
            modeler.pick = gh::ModelCreator::Pick::backups;
            modeler.picker_scroll = 0;
            modeler.picker_open = true;
            return;
        }
        if (action.rfind("modelbackup:", 0) == 0) {
            const bool go = action.ends_with("_go");
            const size_t i = size_t(std::max(0, std::atoi(action.c_str() + 12)));
            if (i >= backup_files.size()) return;
            if (!go && modeler.dirty()) {
                dlg = gh::Dialog::confirm(gh::Dialog::Style::game, "Not Saved", "Your changes to " + modeler.doc.name +
                                          " aren't saved. Go back to " + gh::backup_label(backup_files[i]) + " anyway?",
                                          "modelbackup:" + std::to_string(i));
                return;
            }
            std::ifstream in(gh::u8path(models_dir) / "backups" / gh::u8path(modeler.file) / gh::u8path(backup_files[i]));
            gh::ModelDoc d;
            std::string err;
            nlohmann::json j = nlohmann::json::parse(in, nullptr, false);
            if (j.is_discarded() || !gh::model_from_json(j, d, err)) { modeler.status = "Can't read that save."; return; }
            const std::string stem = modeler.file;
            modeler.reset(std::move(d), stem);
            modeler.mark_unsaved();
            modeler_build(true);
            modeler.status = "Back to " + gh::backup_label(backup_files[i]) + ". Save to keep it.";
            return;
        }
        if (action == "modelphoto") { modeler_photo_pending = true; return; }
        if (action.rfind("modelghost:", 0) == 0) {
            const size_t i = size_t(std::max(0, std::atoi(action.c_str() + 11)));
            if (i >= ghost_folders.size()) return;
            const std::string folder = ghost_folders[i];
            ghost_gpu.reset();
            ghost_tints.clear();
            ghost_name.clear();
            ghost_in_editor = false;
            if (folder.empty()) { modeler.status = "Ghost gone."; return; }
            std::string err;
            if (!gh::load_model(pack, "cars/" + folder + "/" + folder + ".gltf", ghost_model, err, draw.upscaled())) {
                modeler.status = "Can't show that one.";
                return;
            }
            for (const auto& dp : ghost_model.parts) ghost_tints[dp.node] = {0.55f, 0.7f, 0.95f, 1};
            ghost_gpu = r3d.ok() ? r3d.upload(ghost_model) : nullptr;
            ghost_name = folder;
            const float len = ghost_model.max.x - ghost_model.min.x;
            modeler.status = "Beside it: " + modeler.picker_files[i] + ", " + gh::feet_inches(len) + " long.";
            return;
        }
        if (action == "model_open") {
            modeler.commit_typing();
            modeler.picker_files = gh::saved_models(models_dir);
            if (settings.updated()) {
                for (const auto& d : gh::saved_models(props_dir)) modeler.picker_files.push_back("Prop: " + d);
                for (const auto& d : gh::own_people_files(people_dir)) modeler.picker_files.push_back("Person: " + d);  // G6
                for (const auto& d : pack.list("props"))  // M4: ready-made farm implements
                    if (d.ends_with(".json")) modeler.picker_files.push_back("Farm prop: " + d.substr(0, d.size() - 5));
            }
            for (const auto& d : pack.list("cars"))  // official cars, opened as pieces to remodel (Enhanced model)
                if (pack.exists("cars/" + d + "/" + d + ".gltf") && pack.exists("cars/" + d + "/car.json"))
                    modeler.picker_files.push_back("Official: " + d);
            modeler.pick = gh::ModelCreator::Pick::models;
            modeler.picker_scroll = 0;
            modeler.picker_open = true;
            return;
        }
        if (action == "model_blueprint") {  // pictures in <userdata>/blueprints
            modeler.commit_typing();
            std::error_code ec;
            std::filesystem::create_directories(gh::u8path(blueprints_dir), ec);
            modeler.picker_files = {""};
            for (const auto& e : std::filesystem::directory_iterator(gh::u8path(blueprints_dir), ec)) {
                std::string ext = gh::u8str(e.path().extension());
                for (auto& c : ext) c = char(std::tolower(static_cast<unsigned char>(c)));
                if (e.is_regular_file(ec) && (ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".bmp"))
                    modeler.picker_files.push_back(gh::u8str(e.path().filename()));
            }
            std::sort(modeler.picker_files.begin() + 1, modeler.picker_files.end());
            modeler.blueprint_dir = blueprints_dir;
            modeler.pick = gh::ModelCreator::Pick::blueprints;
            modeler.picker_scroll = 0;
            modeler.picker_open = true;
            return;
        }
        if (action == "model_save" && modeler.person_mode) {  // G6: <userdata>/people/<stem>.json
            if (modeler.person_file.empty()) {
                const std::string nm = gh::person_name(modeler.person).empty() ? std::string("Person") : gh::person_name(modeler.person);
                modeler.person_file = gh::custom_folder_name(nm, gh::own_people_files(people_dir));
            }
            std::string err;
            if (gh::save_own_person(people_dir, modeler.person_file, modeler.person, err)) {
                modeler.mark_saved();
                modeler.status = "Saved " + modeler.doc.name + ".";
            } else modeler.status = "Couldn't save: " + err;
            return;
        }
        if (action == "model_save") { modeler_save(); SDL_Log("modeler: %s", modeler.status.c_str()); return; }
        if (action.rfind("editorimport:", 0) == 0 && action.ends_with("_go")) {
            size_t i = size_t(std::atoi(action.c_str() + 13));
            if (i < editor.import_files.size()) editor_import(editor.import_files[i]);
            return;
        }
        if (action.rfind("editoropen:", 0) == 0 && action.size() > 14 && action.ends_with("_go")) {
            size_t i = size_t(std::atoi(action.c_str() + 11));
            if (i < editor.cars().size()) { gh::EditorCar pick = editor.cars()[i]; editor_load(pick); }
            return;
        }
        if (action == "jobexit_go") {
            drop_job();
            action = "goto:signin";
        }
        if (signin.act(action, dlg)) return;
        if (action.rfind("sandbox:", 0) == 0) {  // the Legend's free-build garage, made the first time
            const int r = std::atoi(action.c_str() + 8);
            const gh::Mechanic* real = r >= 0 && r < gh::Mechanic::kMaxSlots && roster.at(r) ? &*roster.at(r) : nullptr;
            if (!real || !settings.updated() || !gh::badge_earned(*real, "legend")) return;
            if (!sandbox_roster.at(r)) {
                gh::Mechanic* sm = sandbox_roster.create(r, gh::clean_mechanic_name(real->name.substr(0, 12) + " Sandbox"));
                if (!sm) { SDL_Log("sandbox: %s", sandbox_roster.error().c_str()); return; }
                sm->sandbox = true;
                sandbox_roster.save(*sm);
            }
            sounds.play(ui.click_sound());
            in_sandbox = true;
            pending_signin = r;
            return;
        }
        if (action == "continue") {  // CONTINUE: signs in the mechanic who played last
            const int r = settings.last_mechanic;
            if (!settings.updated() || r < 0 || r >= gh::Mechanic::kMaxSlots || !roster.at(r)) return;
            sounds.play(ui.click_sound());
            in_sandbox = false;
            in_practice = false;
            pending_signin = r;
            return;
        }
        if (action == "manual") { open_manual(); return; }
        if (action == "settings") {
            menu_sizes();
            menu.open_settings(gh::GameMenu::Look::signin);
            return;
        }
        if (action == "quit") {
            running = false;
        } else if (action == "goto:junkyard" && !car_state) {
            dlg = gh::Dialog::message(gh::Dialog::Style::game, "JunkYard",
                                      "Your Workshop is empty. Get a car from the Car Lot or buy one from the Auction.");
        } else if (action == "goto:catalog" && !car_state) {
            dlg = gh::Dialog::message(gh::Dialog::Style::game, "Catalog",
                                      "Your Workshop is empty. Get a car from the Car Lot or buy one from the Auction.");
        } else if (action == "goto:editor") {
            sign_out();
            ui.show("editor");
            set_scene("");
            const bool carried = carry_to_editor && !carry_car.empty() && modeler_made_car.empty();
            if (carried) modeler_made_car = carry_car;  // G7: the model's car opens in the Car Editor
            carry_to_editor = false;
            editor_enter();
            if (carried && editor.has_car() && editor.car().folder == carry_car) editor.status = "From the Model Creator: " + editor.def().name + ".";
            modeler_part_labels();
            SDL_Log("screen: editor");
        } else if (action == "goto:modeler") {
            editor.commit_typing();
            ui.show("modeler");
            set_scene("");
            if (!paint_colors.empty()) {  // the paint shown on painted pieces
                const gh::Rgb& c = paint_colors[std::min<size_t>(3, paint_colors.size() - 1)];
                car_paint[0] = c[0]; car_paint[1] = c[1]; car_paint[2] = c[2]; car_paint[3] = 1;
            }
            paint_reset();
            modeler_build(true);
            if (carry_from_editor && !carry_car.empty() && !modeler.dirty() && modeler.doc.car_folder != carry_car) {
                // G7: the car in the Car Editor was made here: its model opens (official cars keep the model shown)
                for (const auto& stem : gh::saved_models(models_dir)) {
                    std::ifstream in(gh::u8path(models_dir) / gh::u8path(stem + ".json"));
                    const nlohmann::json j = nlohmann::json::parse(in, nullptr, false);
                    if (j.is_discarded()) continue;
                    bool match = j.value("car", std::string()) == carry_car;
                    if (j.contains("trim_cars") && j["trim_cars"].is_array())
                        for (const auto& t : j["trim_cars"]) match |= t.is_string() && t.get<std::string>() == carry_car;
                    if (match && modeler_open_stem(stem)) break;
                }
            }
            carry_from_editor = false;
            if (carry_part_mode && !modeler.part_mode) {  // straight to MAKE A PART (a fresh part)
                fill_spot_sizes();
                modeler.new_part();
                modeler_build(true);
                modeler.status = "Build the part inside the box: the middle of its spot.";
            }
            carry_part_mode = false;
            modeler_part_labels();
            SDL_Log("screen: modeler");
        } else if (action == "editor_tools") {  // the Car Editor's TOOLS list (C1-C12)
            editor.commit_typing();
            std::vector<std::string> rows, ids;
            auto row = [&](const std::string& id, const std::string& text) { ids.push_back(id); rows.push_back(text); };
            if (editor.has_car()) {
                row("practice", "Try it in the workshop (practice: nothing is kept)");
                row("takeapart", "Take-apart check (can every part come off and go back on?)");
                row("settings", "Vehicle settings (year, how often it comes up, value, sale days, engine)...");
                row("light", std::string("Light: ") + gh::ModelCreator::light_name(modeler.light_preview) + " (click for the next)");
                {
                    const gh::StandardResult sr = gh::check_vehicle_standard(pack, editor.def(), editor.car().folder);
                    const size_t miss = sr.missing_stock.size() + sr.missing_upgrades.size();
                    row("standard", "Standard parts: " + (sr.ok() ? std::string("all there") : std::to_string(miss) + " missing, upgrades " +
                                                              std::to_string(sr.upgrades) + " of " + std::to_string(sr.min_upgrades)) + "...");
                }
                row("paintpreview", std::string("Paint preview: ") +
                                        (preview_style < 0 && preview_finish == 0 ? std::string("off") :
                                         std::string(preview_style < 0 ? "one color" : gh::PaintTex::style_name(gh::PaintTex::Style(preview_style))) +
                                             ", " + kPreviewFinish[preview_finish]) + "...");
                row("beside", ghost_gpu && ghost_in_editor ? "Side by side: take the other vehicle away" : "Side by side with an official vehicle...");
                if (editor.editable()) row("share", "Make a share file (give it to another player for their IMPORT)");
                row("turntable", "Turntable clip: a spinning GIF of this vehicle, saved in clips");
                if (editor.editable()) {  // G2, G3: its own words, shown on the Car Lot card and in the Shop Manual
                    row("vabout", "Describe " + editor.def().name + " (Car Lot card, Shop Manual)...");
                    row("owners", "Owner's manual page (Shop Manual, Your Vehicles; goes in share files)...");
                    row("owners_pic", "Owner's manual picture: use the view shown now");
                }
                if (editor.editable()) {
                    row("startview", "Workshop start view: use the view shown now");
                    if (editor.def().has_start_view) row("startview_clear", "Workshop start view: back to the usual one");
                }
                if (editor.selected >= 0 && editor.can_edit(editor.selected)) {
                    row("bolts", "Bolt tools for " + editor.def().parts[size_t(editor.selected)].name + "...");
                    row("about", "Describe " + editor.def().parts[size_t(editor.selected)].name + " (shown when the pointer rests on it)...");
                    row("binview", "Parts Bin picture of " + editor.def().parts[size_t(editor.selected)].name + "...");
                    {  // D1/G4: a reward or secret part, kept out of the game until it opens
                        const std::string& u = editor.def().parts[size_t(editor.selected)].unlock;
                        row("partunlock", "Unlock " + editor.def().parts[size_t(editor.selected)].name + ": " +
                                              (u.empty() ? std::string("always there") : u == "secret" ? std::string("secret (the game hands it out)")
                                                                                    : gh::vehicle_unlock_text(u)) + "...");
                    }
                    if (editor.def().parts[size_t(editor.selected)].custom)
                        row("perf", "Horsepower, handling and looks of " + editor.def().parts[size_t(editor.selected)].name + "...");
                }
                if (editor.addons() && !editor.unused_art().empty())
                    row("art", "Make a part from unused original art (" + std::to_string(editor.unused_art().size()) + ")...");
            }
            if (rows.empty()) row("none", "Open a car first.");
            editor.open_list("TOOLS", rows, ids);
        } else if (action.rfind("editortool:", 0) == 0) {
            const std::string t = action.substr(11);
            if (t.rfind("about:", 0) == 0) {  // C6: the description being typed
                if (t == "about:type") return;  // a text row: keep typing
                const int part = editor.about_part;
                const std::string text = t == "about:keep" ? editor.about_text : std::string();
                editor.close_picker();
                editor.set_part_about(part, text);
                sounds.play(ui.click_sound());
                return;
            }
            editor.close_picker();
            if (t == "practice") {
                if (editor.dirty()) { editor.status = "Save your changes first, then try it."; return; }
                int car_id = -1;
                for (const auto& ci : car_infos) if (ci.folder == editor.car().folder) { car_id = ci.id; break; }
                gh::CarDef def;
                std::string err;
                if (car_id < 0 || !gh::load_cardef(pack_for(editor.car().folder), editor.car().folder, def, err) || def.parts.empty()) {
                    editor.status = "Can't try this one in the workshop.";
                    return;
                }
                if (!practice_roster.at(0)) practice_roster.create(0, "Practice");
                gh::Mechanic* pm = practice_roster.at(0) ? &*practice_roster.at(0) : nullptr;
                if (!pm) { editor.status = "Can't set up the practice workshop."; return; }
                pm->sandbox = true;  // money never runs out; nothing counts toward records or badges
                pm->cars.clear();
                pm->job = -1;
                gh::Auto a(def);
                a.fill_stock();
                gh::OwnedCar c;
                c.car_id = car_id;
                c.in_workshop = true;
                c.career_num = 1;
                c.complete_shown = true;  // no "Car Complete" box: it's whole on purpose
                for (const auto& f : a.fitted()) c.parts.push_back({f.id, car_id, 3, 0, true, 0});
                c.kit = gh::has_kit(def);
                pm->cars.push_back(c);
                practice_roster.save(*pm);
                sounds.play(ui.click_sound());
                in_sandbox = false;
                in_practice = true;
                pending_signin = 0;
                return;
            }
            if (t == "takeapart") {  // C2
                const auto issues = gh::take_apart_check(editor.live_def());
                if (issues.empty()) { editor.status = "Take-apart check: every part comes off and goes back on."; return; }
                std::vector<std::string> rows, ids;
                for (const auto& is : issues) { rows.push_back(is.text); ids.push_back("select:" + std::to_string(is.part)); }
                editor.open_list("TAKE-APART CHECK: " + std::to_string(issues.size()) + " TO LOOK AT", rows, ids);
                return;
            }
            if (t.rfind("select:", 0) == 0) { editor.select(std::atoi(t.c_str() + 7)); return; }
            if (t == "startview" || t == "startview_clear") {  // D2
                if (t == "startview_clear") editor.set_vehicle_field("start_view", nullptr);
                else editor.set_vehicle_field("start_view", nlohmann::json::array({std::round(cam.yaw * 100) / 100, std::round(cam.pitch * 100) / 100,
                                                                                      std::round(cam.distance / std::max(1.0f, car.radius()) * 100) / 100}));
                editor.status = t == "startview" ? "The Workshop camera starts from this view (save to keep it)." : "The Workshop camera starts from the usual view.";
                sounds.play(ui.click_sound());
                return;
            }
            if (t == "binview" || t.rfind("binview:", 0) == 0) {  // D3: turn the part in its Parts Bin slot, with a preview
                const int part = editor.selected;
                if (part < 0 || !editor.can_edit(part)) return;
                if (t != "binview" && t != "binview:done") {
                    const gh::PartDef& pd = editor.def().parts[size_t(part)];
                    float turn = 0.7f, tilt = -0.35f;
                    gh::Vec3 lo, hi;
                    if (part_box(pd.mesh, lo, hi)) gh_bin_view(pd, lo, hi, turn, tilt);
                    const std::string op = t.substr(8);
                    if (op == "reset") editor.set_part_bin_turn(part, true);
                    else editor.set_part_bin_turn(part, false, turn + (op == "left" ? -0.4f : op == "right" ? 0.4f : 0.0f),
                                                  tilt + (op == "up" ? -0.3f : op == "down" ? 0.3f : 0.0f));
                    sounds.play(ui.click_sound());
                }
                if (t == "binview:done") return;
                editor.open_list("PARTS BIN PICTURE: " + editor.def().parts[size_t(part)].name,
                                 {"Turn left", "Turn right", "Tip the top toward you", "Tip the top away", "Back to the usual angle", "Done"},
                                 {"binview:left", "binview:right", "binview:up", "binview:down", "binview:reset", "binview:done"});
                return;
            }
            if (t == "about") { editor.open_about(editor.selected); return; }  // C6
            if (t == "art" || t.rfind("art:", 0) == 0) {  // one click: unused original art -> an upgrade part
                if (t == "art") {
                    std::vector<std::string> rows, ids;
                    for (const auto& n : editor.unused_art()) {
                        rows.push_back(n + (n[0] == '#' ? "  (engine)" : n[0] == '^' ? "  (running gear)" : "  (body)"));
                        ids.push_back("art:" + n);
                    }
                    editor.open_list("UNUSED ORIGINAL ART", rows, ids);
                    return;
                }
                if (editor.promote_art(t.substr(4)) >= 0) {
                    sounds.play(ui.click_sound());
                    editor_refresh_hidden();
                }
                return;
            }
            if (t == "perf" || t.rfind("perf:", 0) == 0) {  // an upgrade's own scores (upgrades.h)
                const int p = editor.selected;
                if (p < 0 || !editor.can_edit(p) || !editor.def().parts[size_t(p)].custom) { editor.status = "Pick an upgrade part you can change."; return; }
                const gh::PartDef& pd = editor.def().parts[size_t(p)];
                const gh::PerfGain g = gh::perf_gain(pd);
                const std::string what = t.size() > 5 ? t.substr(5) : std::string();
                const size_t c = what.find(':');
                const std::string key = what.substr(0, c);
                if (!what.empty() && c == std::string::npos && key != "clear") {  // the choices for one score
                    std::vector<std::string> rows, ids;
                    auto num = [](int v) { return (v > 0 ? "+" : "") + std::to_string(v); };
                    if (key == "hp") for (int v = 40; v >= -10; v -= 2) { rows.push_back(num(v) + "% horsepower"); ids.push_back("perf:hp:" + std::to_string(v)); }
                    else for (int v = 15; v >= -15; --v) { rows.push_back(num(v) + (key == "handling" ? " handling" : " looks")); ids.push_back("perf:" + key + ":" + std::to_string(v)); }
                    editor.open_list("CHOOSE", rows, ids);
                    return;
                }
                if (key == "clear") editor.set_part_perf(p, 0, 0, 0, true);
                else if (!key.empty()) {
                    const int v = std::atoi(what.c_str() + c + 1);
                    editor.set_part_perf(p, key == "hp" ? float(v) / 100.0f : g.hp, key == "handling" ? v : g.handling, key == "looks" ? v : g.looks);
                    sounds.play(ui.click_sound());
                }
                const gh::PartDef& now = editor.def().parts[size_t(p)];
                const gh::PerfGain n = gh::perf_gain(now);
                char b[3][64];
                std::snprintf(b[0], sizeof b[0], "Horsepower: %+d%% of the factory figure...", int(std::lround(n.hp * 100)));
                std::snprintf(b[1], sizeof b[1], "Handling: %+d...", n.handling);
                std::snprintf(b[2], sizeof b[2], "Looks: %+d...", n.looks);
                std::vector<std::string> rows{b[0], b[1], b[2]}, ids{"perf:hp", "perf:handling", "perf:looks"};
                if (now.has_perf) { rows.push_back("Back to the game's guess from its name"); ids.push_back("perf:clear"); }
                editor.open_list("SCORES: " + now.name + (now.has_perf ? "" : " (the game's guess)"), rows, ids);
                return;
            }
            if (t == "standard" || t.rfind("std:", 0) == 0) {  // Fett's rule: every sensible stock part and upgrade
                const std::string folder = editor.car().folder;
                if (t.rfind("std:skip:", 0) == 0) {  // a row this vehicle doesn't need (or needs again)
                    if (!editor.editable()) { editor.status = "Official vehicles: SAVE AS OWN makes a copy to change."; return; }
                    const std::string label = t.substr(9);
                    nlohmann::json ks = editor.doc().contains("kit_skip") && editor.doc()["kit_skip"].is_object() ? editor.doc()["kit_skip"] : nlohmann::json::object();
                    if (ks.contains(label)) ks.erase(label);
                    else ks[label] = "not needed";
                    editor.set_vehicle_field("kit_skip", ks.empty() ? nlohmann::json() : ks);
                    sounds.play(ui.click_sound());
                } else if (t.rfind("std:fit:", 0) == 0) {  // library parts onto this vehicle (its overlay)
                    if (editor.dirty()) { editor.status = "Save your changes first, then fit parts."; return; }
                    std::vector<std::string> want;
                    const gh::StandardResult sr = gh::check_vehicle_standard(pack, editor.def(), folder);
                    for (const auto& v : {sr.missing_stock, sr.missing_upgrades})
                        for (const auto* r : v)
                            if (!r->lib.empty() && (t == "std:fit:*" || t.substr(8) == r->lib)) want.push_back(r->lib);
                    const auto lib = gh::list_library(pack, &custom_pack);
                    int fitted = 0;
                    std::string why;
                    for (const auto& id : want)
                        for (const auto& lp : lib)
                            if (lp.id == id && lp.official) {
                                const auto reps = gh::fit_to_vehicles(lp, pack, pack, custom_pack, custom_root, {folder});
                                for (const auto& rp : reps) { if (rp.ok) ++fitted; else if (why.empty()) why = lp.name + ": " + rp.why; }
                                break;
                            }
                    custom_pack.open(custom_root);
                    gh::EditorCar again = editor.car();
                    editor_load(again);
                    editor.status = "Fitted " + std::to_string(fitted) + " standard part" + (fitted == 1 ? "" : "s") + (why.empty() ? "." : ". " + why);
                    sounds.play(ui.click_sound());
                }
                const gh::StandardResult sr = gh::check_vehicle_standard(pack, editor.def(), folder);
                const auto skips = gh::standard_skips(pack, editor.def(), folder);
                std::vector<std::string> rows, ids;
                auto row = [&](const std::string& id, const std::string& text) { ids.push_back(id); rows.push_back(text); };
                int libs = 0;
                for (const auto& v : {sr.missing_stock, sr.missing_upgrades}) for (const auto* r : v) libs += !r->lib.empty();
                if (libs > 1) row("std:fit:*", "Fit all " + std::to_string(libs) + " from the parts library");
                for (const auto* r : sr.missing_stock)
                    row(r->lib.empty() ? "std:skip:" + r->label : "std:fit:" + r->lib,
                        "Missing: " + r->label + (r->lib.empty() ? " (make it: MAKE A PART, or click if not needed)" : " (click to fit from the library)"));
                for (const auto* r : sr.missing_upgrades)
                    row(r->lib.empty() ? "std:skip:" + r->label : "std:fit:" + r->lib,
                        "Missing upgrade: " + r->label + (r->lib.empty() ? " (make it: MAKE A PART, or click if not needed)" : " (click to fit from the library)"));
                for (const auto& [label, why] : skips) row("std:skip:" + label, "Not needed: " + label + " (" + why + "; click to need it again)");
                if (sr.upgrades < sr.min_upgrades)
                    row("", "Upgrades: " + std::to_string(sr.upgrades) + " of " + std::to_string(sr.min_upgrades) + " (add more in MAKE A PART or the Model Creator)");
                if (rows.empty()) row("", "Every standard part and upgrade is there.");
                const int keep = editor.picker_scroll;
                editor.open_list("STANDARD PARTS", rows, ids);
                if (t != "standard") editor.picker_scroll = keep;
                return;
            }
            if (t == "paintpreview" || t.rfind("pp:", 0) == 0) {  // M5: a paint style and finish on the shown vehicle
                if (t != "paintpreview") {
                    const char what = t.size() > 3 ? t[3] : ' ';
                    const int n = std::atoi(t.c_str() + 5);
                    if (what == 's') preview_style = std::clamp(n, -1, int(gh::PaintTex::Style::count) - 1);
                    if (what == 'f') preview_finish = std::clamp(n, 0, 13);
                    paint_tex.fill({car_paint[0], car_paint[1], car_paint[2]});
                    if (preview_style >= 0) {
                        const gh::CarDef& d = editor.def();
                        gh::PaintTex::StyleGuide g;
                        g.zones = &d.paint_zones;
                        g.roof = &d.roof;
                        g.has_centre = d.has_stripe_centre; g.centre_z = d.stripe_centre_z;
                        g.has_line = d.has_body_line; g.line_y = d.body_line_y;
                        const float lum = car_paint[0] * 0.3f + car_paint[1] * 0.59f + car_paint[2] * 0.11f;
                        const gh::Rgb c1{car_paint[0], car_paint[1], car_paint[2]};
                        const gh::Rgb c2 = lum > 0.55f ? gh::Rgb{0.08f, 0.08f, 0.09f} : gh::Rgb{0.93f, 0.92f, 0.88f};
                        const gh::Rgb c3{0.72f, 0.12f, 0.10f};
                        paint_tex.style(car, gh::PaintTex::Style(preview_style), c1, c2, c3, g);
                    }
                    paint_refresh();
                    car_finish = preview_finish;
                    editor.status = preview_style < 0 && preview_finish == 0 ? std::string("Paint preview off.")
                                                                             : std::string("Preview only.");
                    sounds.play(ui.click_sound());
                }
                std::vector<std::string> rows, ids;
                auto row = [&](const std::string& id, const std::string& text, bool on) { ids.push_back(id); rows.push_back((on ? "[x] " : "[ ] ") + text); };
                row("pp:s:-1", "Style: one color", preview_style < 0);
                for (int s = 0; s < int(gh::PaintTex::Style::count); ++s)
                    row("pp:s:" + std::to_string(s), std::string("Style: ") + gh::PaintTex::style_name(gh::PaintTex::Style(s)), preview_style == s);
                for (int f = 0; f < 14; ++f) row("pp:f:" + std::to_string(f), std::string("Finish: ") + kPreviewFinish[f], preview_finish == f);
                const int keep = editor.picker_scroll;
                editor.open_list("PAINT PREVIEW (NOT SAVED)", rows, ids);
                if (t != "paintpreview") editor.picker_scroll = keep;
                return;
            }
            if (t == "light") {  // C12, shared with the Model Creator
                modeler.light_preview = (modeler.light_preview + 1) % 4;
                editor.status = std::string("Light: ") + gh::ModelCreator::light_name(modeler.light_preview) + ".";
                return;
            }
            if (t == "beside" || t.rfind("beside:", 0) == 0) {  // C10: an official vehicle next to this one
                if (t == "beside" && ghost_gpu && ghost_in_editor) {
                    ghost_gpu.reset();
                    ghost_in_editor = false;
                    editor.status = "Just this one again.";
                    return;
                }
                if (t == "beside") {
                    std::vector<std::string> rows, ids;
                    for (const auto& ci : gh::list_cars(pack)) {
                        if (!settings.updated() && gh::enhanced_only(ci)) continue;
                        rows.push_back(ci.name);
                        ids.push_back("beside:" + ci.folder);
                    }
                    editor.open_list("SIDE BY SIDE WITH", rows, ids);
                    return;
                }
                const std::string folder = t.substr(7);
                std::string err;
                ghost_gpu.reset();
                if (!gh::load_model(pack, "cars/" + folder + "/" + folder + ".gltf", ghost_model, err, draw.upscaled())) {
                    editor.status = "Can't show that one.";
                    return;
                }
                ghost_tints.clear();
                ghost_gpu = r3d.ok() ? r3d.upload(ghost_model) : nullptr;
                ghost_name = folder;
                ghost_in_editor = true;
                const float w = std::max(car.max.z - car.min.z, 40.0f), gw = ghost_model.max.z - ghost_model.min.z;
                cam.frame(car_place.point({car.center().x, car.center().y, car.center().z - (w + gw) * 0.25f - 15}),
                          std::max(car.radius(), ghost_model.radius()) * 1.15f);
                char b[96];
                std::snprintf(b, sizeof b, " (%s long; this one %s)", gh::feet_inches(ghost_model.max.x - ghost_model.min.x).c_str(),
                              gh::feet_inches(car.max.x - car.min.x).c_str());
                std::string nm = folder;
                for (const auto& ci : gh::list_cars(pack)) if (ci.folder == folder) nm = ci.name;
                editor.status = "Beside it: " + nm + b;
                return;
            }
            if (t == "vabout" || t == "owners") {  // G2, G3: typed like a part's description
                editor.open_about(t == "vabout" ? gh::CarEditor::kAboutVehicle : gh::CarEditor::kAboutOwners);
                return;
            }
            if (t == "owners_pic") {  // G3: the view as it is now, into the vehicle's folder (so share files carry it)
                owners_pic_pending = gh::u8str(gh::u8path(custom_root) / "cars" / gh::u8path(editor.car().folder) / "owners.png");
                return;
            }
            if (t == "turntable") {  // G1: a spinning clip, recorded over the next frames
                turntable_frames.clear();
                turntable_left = kTurntableFrames;
                turntable_yaw0 = cam.yaw;
                turntable_name = editor.car().folder;
                editor.status = "Recording the turntable clip...";
                return;
            }
            if (t == "share") {  // C7: <userdata>/share/<folder>.ghshare
                std::string file, err;
                const std::string dir = gh::u8str(gh::u8path(userdir.empty() ? "." : userdir) / "share");
                if (!editor.export_share(custom_root, dir, file, err)) { editor.status = err; return; }
                editor.status = "Share file saved: share/" + gh::u8str(gh::u8path(file).filename());
                sounds.play(ui.click_sound());
                return;
            }
            if (t == "partunlock" || t.rfind("pu:", 0) == 0) {  // D1/G4: when the chosen part shows in the game
                const int p = editor.selected;
                if (p < 0 || !editor.can_edit(p)) { editor.status = "Pick a part you can change first."; return; }
                if (t.rfind("pu:", 0) == 0) {
                    const std::string v = t.substr(3);
                    editor.set_part_unlock(p, v == "-" ? std::string() : v);
                    editor.status = editor.def().parts[size_t(p)].name + (v == "-" ? ": always there." : ": kept out until it opens.");
                    sounds.play(ui.click_sound());
                    return;
                }
                std::vector<std::string> rows{"Always there", "Secret: hidden until the game hands it out (a story, a reward, an event)"},
                    ids{"pu:-", "pu:secret"};
                for (const auto& g : gh::vehicle_unlock_goals()) { rows.push_back("After: " + gh::vehicle_unlock_text(g)); ids.push_back("pu:" + g); }
                editor.open_list("UNLOCK: " + editor.def().parts[size_t(p)].name, rows, ids);
                return;
            }
            if (t == "bolts") {  // C4: bolt tools for the chosen part
                const int p = editor.selected;
                if (p < 0 || !editor.can_edit(p)) { editor.status = "Pick a part you can change first."; return; }
                std::vector<std::string> rows, ids;
                auto row = [&](const std::string& id, const std::string& text) { ids.push_back(id); rows.push_back(text); };
                const auto& pd = editor.def().parts[size_t(p)];
                row("bolt:mirror", "Mirror: add the other side's copy of each bolt");
                if (const int o = editor.partner_part(p); o >= 0)
                    row("bolt:other", "Copy the bolts of " + editor.def().parts[size_t(o)].name + " across");
                for (int n : {4, 5, 6, 8}) row("bolt:ring:" + std::to_string(n), "Ring of " + std::to_string(n) + " (wheels, hubs, rotors)");
                for (int n : {2, 4, 6, 8}) row("bolt:suggest:" + std::to_string(n), "Spread " + std::to_string(n) + " over it");
                row("bolt:clear", "Take all " + std::to_string(pd.bolts.size()) + " bolts off");
                editor.open_list("BOLT TOOLS: " + pd.name, rows, ids);
                return;
            }
            if (t.rfind("bolt:", 0) == 0) {
                const std::string rest = t.substr(5);
                const size_t c = rest.find(':');
                const std::string tool = rest.substr(0, c);
                const int n = c == std::string::npos ? 0 : std::atoi(rest.c_str() + c + 1);
                if (editor.bolt_tool(editor.selected, tool, n)) sounds.play(ui.click_sound());
                return;
            }
            if (t == "settings" || t.rfind("set:", 0) == 0) {  // C5, C11: the vehicle's settings
                const nlohmann::json& d = editor.doc();
                const bool own = editor.editable();
                if (t.rfind("set:", 0) == 0) {
                    if (!own) { editor.status = "Official vehicles keep their settings: SAVE AS OWN makes a copy to change."; return; }
                    const std::string what = t.substr(4);
                    const size_t c = what.find(':');
                    const std::string key = what.substr(0, c), val = c == std::string::npos ? std::string() : what.substr(c + 1);
                    if (key == "type") { editor.status = "A vehicle's type is chosen when it's made (Model Creator, NEW)."; return; }
                    if (val.empty() && key != "engine" && key != "hp" && key != "fcol" && key != "unlock" && key != "stance" &&
                        key != "months" && key != "owners" && key != "surprise") {  // the choices for one setting
                        std::vector<std::string> rows, ids;
                        auto row = [&](const std::string& id, const std::string& text) { ids.push_back(id); rows.push_back(text); };
                        if (key == "class") {
                            row("set:class:-", "From its type");
                            for (const auto& k : gh::talk::vehicle_classes()) row("set:class:" + k, k);
                        } else if (key == "year") {
                            row("set:year:0", "Not set");
                            for (int y = 2030; y >= 1900; --y) row("set:year:" + std::to_string(y), std::to_string(y));
                        } else if (key == "arch") {  // M1: the biggest tire that fits under the arches without a lift
                            row("set:arch:-", "Measured from the model");
                            row("set:arch:0", "Stock tires only");
                            row("set:arch:1", "Big tires fit");
                            row("set:arch:2", "Huge tires fit");
                        } else if (key == "intcol") {  // interior M2: the color the stock carpet, headliner, door panels and seats come in
                            row("set:intcol:-1", "None (the parts' own look)");
                            for (int k = 0; k < int(gh::kChartColors); ++k) row("set:intcol:" + std::to_string(k), gh::paint_name(k));
                        } else if (key == "often") {
                            row("set:often:0", "Never (only when a job or story asks for it)");
                            row("set:often:1", "Rarely");
                            row("set:often:2", "As often as any other");
                            row("set:often:3", "Often");
                        } else if (key == "value") {
                            for (int v = 5; v <= 20; ++v) {
                                char b[48];
                                std::snprintf(b, sizeof b, "x%.1f%s", v / 10.0, v == 10 ? " (what its parts are worth)" : "");
                                row("set:value:" + std::to_string(v), b);
                            }
                        }
                        editor.open_list("CHOOSE", rows, ids);
                        return;
                    }
                    if (key == "arch") {
                        editor.set_vehicle_field("arch_room", val == "-" ? nlohmann::json() : nlohmann::json(std::clamp(std::atoi(val.c_str()), 0, 2)));
                    } else
                    if (key == "stance") {  // M1: which ride heights it may have (all or none: by its class)
                        static const char* kSteps[5] = {"slammed", "lowered", "stock", "lifted", "biglift"};
                        static const char* kStepNames[5] = {"Slammed", "Lowered", "Stock height", "Lifted", "Big lift"};
                        std::vector<std::string> on;
                        if (d.contains("stance") && d["stance"].is_array())
                            for (const auto& e : d["stance"]) if (e.is_string()) on.push_back(e.get<std::string>());
                        if (!val.empty()) {
                            if (on.empty()) on.assign(std::begin(kSteps), std::end(kSteps));  // by class = every height: untick one
                            if (auto it = std::find(on.begin(), on.end(), val); it != on.end()) on.erase(it);
                            else on.push_back(val);
                            std::vector<std::string> ordered;
                            for (const char* s : kSteps) if (std::find(on.begin(), on.end(), s) != on.end()) ordered.push_back(s);
                            on = ordered;
                            editor.set_vehicle_field("stance", on.empty() || on.size() == 5 ? nlohmann::json() : nlohmann::json(on));
                            sounds.play(ui.click_sound());
                        }
                        std::vector<std::string> rows, ids;
                        for (int k = 0; k < 5; ++k) {
                            const bool t = on.empty() || std::find(on.begin(), on.end(), kSteps[k]) != on.end();
                            rows.push_back(std::string(t ? "[x] " : "[ ] ") + kStepNames[k]);
                            ids.push_back(std::string("set:stance:") + kSteps[k]);
                        }
                        editor.open_list(on.empty() ? "STANCE (BY ITS CLASS)" : "STANCE", rows, ids);
                        return;
                    } else
                    if (key == "months") {  // G3: the months it comes up in by itself (none ticked: all year)
                        static const char* kMonth[12] = {"January", "February", "March", "April", "May", "June", "July",
                                                         "August", "September", "October", "November", "December"};
                        std::vector<int> on;
                        if (d.contains("months") && d["months"].is_array())
                            for (const auto& e : d["months"]) if (e.is_number_integer()) on.push_back(e.get<int>());
                        if (!val.empty()) {
                            const int k = std::atoi(val.c_str());
                            if (val == "-") on.clear();
                            else if (auto it = std::find(on.begin(), on.end(), k); it != on.end()) on.erase(it);
                            else if (k >= 1 && k <= 12) on.push_back(k);
                            std::sort(on.begin(), on.end());
                            editor.set_vehicle_field("months", on.empty() || on.size() == 12 ? nlohmann::json() : nlohmann::json(on));
                            if (on.size() == 12) on.clear();
                            sounds.play(ui.click_sound());
                        }
                        std::vector<std::string> rows{"All year (clear the ticks)"}, ids{"set:months:-"};
                        for (int k = 1; k <= 12; ++k) {
                            const bool t = std::find(on.begin(), on.end(), k) != on.end();
                            rows.push_back(std::string(t ? "[x] " : "[ ] ") + kMonth[k - 1]);
                            ids.push_back("set:months:" + std::to_string(k));
                        }
                        editor.open_list(on.empty() ? "MONTHS (ALL YEAR)" : "MONTHS", rows, ids);
                        return;
                    } else
                    if (key == "owners" || key == "surprise") {  // G5: who brings it in, and an odd owner now and then
                        static const char* kRoles[] = {"collector", "farmer", "rancher", "contractor", "trucker", "cowboy", "ranger",
                            "racer", "greaser", "rocker", "biker", "surfer", "hippie", "skater", "college_kid", "student", "soccer_mom",
                            "teacher", "office", "businessman", "lawyer", "professor", "rich", "musician", "cop", "sheriff", "fireman",
                            "paramedic", "mailman", "pizza_guy", "granny", "grandma", "pastor", "mayor", "daredevil", "outdoors", "hunter"};
                        std::vector<std::string> on;
                        if (key == "owners" && d.contains("owner_roles") && d["owner_roles"].is_array())
                            for (const auto& e : d["owner_roles"]) if (e.is_string()) on.push_back(e.get<std::string>());
                        std::string surprise = d.contains("surprise_owner") && d["surprise_owner"].is_string() ? d["surprise_owner"].get<std::string>() : "";
                        if (!val.empty() && key == "surprise") {
                            editor.set_vehicle_field("surprise_owner", val == "-" || val == surprise ? nlohmann::json() : nlohmann::json(val));
                            sounds.play(ui.click_sound());
                            return;
                        }
                        if (!val.empty()) {
                            if (val == "-") on.clear();
                            else if (auto it = std::find(on.begin(), on.end(), val); it != on.end()) on.erase(it);
                            else if (on.size() < 8) on.push_back(val);
                            editor.set_vehicle_field("owner_roles", on.empty() ? nlohmann::json() : nlohmann::json(on));
                            sounds.play(ui.click_sound());
                        }
                        std::vector<std::string> rows, ids;
                        if (key == "owners") { rows.push_back("By its class (clear the ticks)"); ids.push_back("set:owners:-"); }
                        else { rows.push_back("Nobody odd"); ids.push_back("set:surprise:-"); }
                        for (const char* r : kRoles) {
                            const bool t = key == "owners" ? std::find(on.begin(), on.end(), r) != on.end() : surprise == r;
                            std::string name = r;
                            for (auto& ch : name) if (ch == '_') ch = ' ';
                            rows.push_back(std::string(t ? "[x] " : "[ ] ") + name);
                            ids.push_back(std::string("set:") + key + ":" + r);
                        }
                        editor.open_list(key == "owners" ? "WHO BRINGS IT IN" : "SURPRISE OWNER", rows, ids);
                        return;
                    } else
                    if (key == "unlock") {  // M6: what opens it before it comes up by itself
                        if (val.empty()) {
                            std::vector<std::string> rows{"Always open", "Only from a story or reward (never by itself)"}, ids{"set:unlock:-", "set:unlock:secret"};
                            for (const auto& g : gh::vehicle_unlock_goals()) { rows.push_back("After: " + gh::vehicle_unlock_text(g)); ids.push_back("set:unlock:" + g); }
                            editor.open_list("UNLOCK", rows, ids);
                            return;
                        }
                        editor.set_vehicle_field("unlock", val == "-" ? nlohmann::json() : nlohmann::json(val));
                    } else
                    if (key == "fcol") {  // M3: the colors it came in from the factory (paint chart indexes, at most 16)
                        std::vector<int> cols;
                        if (d.contains("factory_colors") && d["factory_colors"].is_array())
                            for (const auto& e : d["factory_colors"]) if (e.is_number_integer()) cols.push_back(e.get<int>());
                        if (!val.empty()) {
                            const int k = std::atoi(val.c_str());
                            if (auto it = std::find(cols.begin(), cols.end(), k); it != cols.end()) cols.erase(it);
                            else if (cols.size() >= 16) { editor.status = "16 factory colors at most."; }
                            else if (k >= 0 && k < int(gh::kChartColors)) cols.push_back(k);
                            editor.set_vehicle_field("factory_colors", cols.empty() ? nlohmann::json() : nlohmann::json(cols));
                            sounds.play(ui.click_sound());
                        }
                        std::vector<std::string> rows, ids;
                        for (int k = 0; k < int(gh::kChartColors); ++k) {
                            const bool on = std::find(cols.begin(), cols.end(), k) != cols.end();
                            rows.push_back(std::string(on ? "[x] " : "[ ] ") + gh::paint_name(k));
                            ids.push_back("set:fcol:" + std::to_string(k));
                        }
                        const int keep = editor.picker_scroll;
                        editor.open_list("FACTORY COLORS (" + std::to_string(cols.size()) + " OF 16)", rows, ids);
                        editor.picker_scroll = keep;
                        return;
                    }
                    if (key == "hp" && val.empty()) {
                        std::vector<std::string> rows{"Worked out from its engine parts"}, ids{"set:hp:0"};
                        for (int h = 1000; h >= 20; h -= 10) { rows.push_back(std::to_string(h) + " hp"); ids.push_back("set:hp:" + std::to_string(h)); }
                        editor.open_list("FACTORY HORSEPOWER", rows, ids);
                        return;
                    }
                    if (key == "hp") { const int h = std::atoi(val.c_str()); editor.set_vehicle_field("hp", h > 0 ? nlohmann::json(h) : nlohmann::json()); }
                    else if (key == "year") { const int y = std::atoi(val.c_str()); editor.set_vehicle_field("year", y > 0 ? nlohmann::json(y) : nlohmann::json()); }
                    else if (key == "intcol") { const int k = std::clamp(std::atoi(val.c_str()), -1, 255); editor.set_vehicle_field("interior_color", k >= 0 ? nlohmann::json(k) : nlohmann::json()); }
                    else if (key == "class") editor.set_vehicle_field("class", val == "-" ? nlohmann::json() : nlohmann::json(val));
                    else if (key == "often") { const int o = gh::clamp_often(std::atoi(val.c_str())); editor.set_vehicle_field("often", o == 2 ? nlohmann::json() : nlohmann::json(o)); }
                    else if (key == "value") { const float v = gh::clamp_value(float(std::atoi(val.c_str())) / 10.0f); editor.set_vehicle_field("value", v == 1.0f ? nlohmann::json() : nlohmann::json(v)); }
                    else if (key == "tag") {
                        std::vector<std::string> tags;
                        if (d.contains("tags") && d["tags"].is_array())
                            for (const auto& e : d["tags"]) if (e.is_string()) tags.push_back(e.get<std::string>());
                        if (auto it = std::find(tags.begin(), tags.end(), val); it != tags.end()) tags.erase(it);
                        else tags.push_back(val);
                        editor.set_vehicle_field("tags", tags.empty() ? nlohmann::json() : nlohmann::json(tags));
                    } else if (key == "engine") {
                        if (c == std::string::npos) {  // the list of engines this type may have
                            const gh::KindProfile& kp = gh::kind_profile(editor.def().kind_id);
                            std::vector<std::string> rows{"The original sounds"}, ids{"set:engine:-"};
                            for (const auto& e : gh::engine_list(&pack)) {
                                if (!kp.engines.empty() && std::find(kp.engines.begin(), kp.engines.end(), e.id) == kp.engines.end()) continue;
                                rows.push_back(e.label);
                                ids.push_back("set:engine:" + e.id);
                            }
                            editor.open_list("ENGINE SOUND", rows, ids);
                            return;
                        }
                        editor.set_vehicle_field("engine", val == "-" ? nlohmann::json() : nlohmann::json(val));
                        if (val != "-") {
                            const std::string snd = gh::engine_start_sound(pack, val, gh::EngineStart::runs, 3.0f, unsigned(SDL_rand(1 << 30)));
                            if (!snd.empty()) sounds.play(snd);
                        }
                    }
                    sounds.play(ui.click_sound());
                }
                // The settings list (shown again after each change)
                const gh::CarDef& def = editor.def();
                std::vector<std::string> rows, ids;
                auto row = [&](const std::string& id, const std::string& text) { ids.push_back(id); rows.push_back(text); };
                static const char* kOften[4] = {"Never", "Rarely", "As any other", "Often"};
                char vb[16];
                std::snprintf(vb, sizeof vb, "x%.1f", double(def.value));
                const std::string eng = gh::engine_type(def);
                row("set:year", "Year: " + (def.year > 0 ? std::to_string(def.year) : std::string("not set")) + (own ? "..." : ""));
                row("set:class", "Class (who brings it in): " + (def.cls.empty() ? std::string("from its type") : def.cls) + (own ? "..." : ""));
                row("set:often", std::string("How often it comes up: ") + kOften[gh::clamp_often(def.often)] + (own ? "..." : ""));
                row("set:value", std::string("Auction value: ") + vb + (own ? "..." : ""));
                if (def.kind == gh::VehicleKind::car)
                    row("set:hp", "Factory horsepower: " + std::to_string(gh::stock_horsepower(def)) + (def.hp > 0 ? "" : " (worked out)") + (own ? "..." : ""));
                for (const auto& tg : gh::vehicle_tags()) {
                    const bool on = std::find(def.tags.begin(), def.tags.end(), tg) != def.tags.end();
                    row("set:tag:" + tg, std::string(on ? "[x] " : "[ ] ") + (tg == "truck" ? "Comes up on Truck Day" : "Comes up on Muscle Car Day") +
                                             (on ? "" : " (or by its name)"));
                }
                {
                    const size_t nf = d.contains("factory_colors") && d["factory_colors"].is_array() ? d["factory_colors"].size() : 0;
                    {
                        static const char* kArch[3] = {"stock tires", "big tires", "huge tires"};
                        const int ar = d.contains("arch_room") && d["arch_room"].is_number_integer() ? std::clamp(d["arch_room"].get<int>(), 0, 2) : -1;
                        row("set:arch", std::string("Arch room: ") + (ar < 0 ? "measured" : kArch[ar]) + (own ? "..." : ""));
                        const size_t ns = d.contains("stance") && d["stance"].is_array() ? d["stance"].size() : 0;
                        row("set:stance", "Stance: " + (ns ? std::to_string(ns) + " of 5 heights" : std::string("by its class")) + (own ? "..." : ""));
                    }
                    row("set:unlock", "Unlock: " + gh::vehicle_unlock_text(def.unlock) + (own ? "..." : ""));
                    {
                        static const char* kMon[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
                        std::string ms;
                        for (int k : def.months) ms += (ms.empty() ? "" : ", ") + std::string(kMon[std::clamp(k, 1, 12) - 1]);
                        row("set:months", "Comes up in: " + (ms.empty() ? std::string("all year") : ms) + (own ? "..." : ""));
                        std::string os;
                        for (const auto& r : def.owner_roles) os += (os.empty() ? "" : ", ") + r;
                        row("set:owners", "Who brings it in: " + (os.empty() ? std::string("by its class") : os) + (own ? "..." : ""));
                        row("set:surprise", "Surprise owner: " + (def.surprise_owner.empty() ? std::string("nobody") : def.surprise_owner) + (own ? "..." : ""));
                    }
                    if (gh::kind_profile(def.kind_id).interior)
                        row("set:intcol", "Interior color: " + (def.interior_color >= 0 && def.interior_color < int(gh::kChartColors) ? gh::paint_name(def.interior_color) : std::string("none")) + (own ? "..." : ""));
                    row("set:fcol", "Factory colors: " + (nf ? std::to_string(nf) + " picked" : std::string("any from the chart")) + (own ? "..." : ""));
                }
                row("set:engine", "Engine sound: " + (eng.empty() ? std::string("the original sounds") : gh::engine_type_name(eng)) + (own ? "..." : ""));
                row("set:type", "Type: " + gh::kind_profile(def.kind_id).label + " (set when it's made)");
                editor.open_list(own ? "VEHICLE SETTINGS" : "VEHICLE SETTINGS (OFFICIAL: READ ONLY)", rows, ids);
                return;
            }
            return;
        } else if (action == "editor_open") {
            editor.close_picker();
            editor.picker_import = false;
            editor.refresh(pack, custom_pack);
            editor.picker_open = true;
        } else if (action == "editor_import") {
            // Cars made elsewhere go in <userdata>/import; the list shows what's there now.
            editor.import_dir = gh::u8str(gh::u8path(userdir.empty() ? "." : userdir) / "import");
            std::error_code ec;
            std::filesystem::create_directories(gh::u8path(editor.import_dir), ec);
            editor.import_files = gh::importable_files(editor.import_dir);
            editor.close_picker();
            editor.picker_import = true;
            editor.picker_scroll = 0;
            editor.picker_open = true;
        } else if (action == "editor_save_own" && editor.addons()) {  // an official car: the add-on overlay
            std::string err;
            if (editor.save_addons(custom_root, car, err)) {
                custom_pack.open(custom_root);
                if (!official_stats) official_stats = gh::official_stats(pack);
                const std::string report = gh::job_length_report(editor.live_def(), *official_stats);
                const int sel = editor.selected;
                gh::EditorCar again = editor.car();
                editor_load(again);  // the saved overlay is the new starting point
                editor.select(sel);
                editor_refresh_hidden();
                editor.status = "Saved the add-on parts of " + editor.def().name + ".";
                dlg = gh::Dialog::message(gh::Dialog::Style::game, "Add-ons Saved", report);
                SDL_Log("editor: add-ons of %s saved: %s", editor.car().folder.c_str(), report.c_str());
            } else {
                editor.status = "Couldn't save: " + err;
            }
            SDL_Log("editor: %s", editor.status.c_str());
        } else if (action == "editorresetaddons_go") {
            std::string err;
            if (gh::reset_overlay(custom_root, editor.car().folder, err)) {
                custom_pack.open(custom_root);
                gh::EditorCar again = editor.car();
                editor_load(again);
                editor.status = "Add-on parts of " + editor.def().name + " are back as shipped.";
            } else {
                editor.status = "Couldn't reset: " + err;
            }
            SDL_Log("editor: %s", editor.status.c_str());
        } else if (action == "editor_save_own") {
            std::string err;
            if (editor.save(custom_root, err)) {
                custom_pack.open(custom_root);
                editor.status = "Saved " + editor.def().name + ".";
            } else {
                editor.status = "Couldn't save: " + err;
            }
            SDL_Log("editor: %s", editor.status.c_str());
        } else if (action == "editor_save") {
            editor.commit_typing();
            std::string folder, err;
            const gh::AssetPack& from = editor.car().custom ? custom_pack : pack;
            if (editor.save_copy(from, custom_root, folder, err)) {
                custom_pack.open(custom_root);
                editor.refresh(pack, custom_pack);
                for (const auto& c : editor.cars())
                    if (c.custom && c.folder == folder) { gh::EditorCar pick = c; editor_load(pick); break; }
                editor.status = "Saved as " + editor.def().name + " (car id " + std::to_string(editor.def().id) + ").";
            } else {
                editor.status = "Couldn't save: " + err;
            }
            SDL_Log("editor: %s", editor.status.c_str());
        } else if (action.rfind("goto:", 0) == 0) {
            const std::string from = ui.current_name();
            if (from == "editor") {  // the player's cars may have changed: the game's lists pick them up
                car_gpu.reset();
                car_state.reset();
                custom_pack.open(custom_root);
                list_car_folders();
                list_car_infos();
                lot_models.clear(); yard_draws.clear(); ty_draws.clear(); store_draws.clear(); store_draw_key.clear(); store_room_gpu.reset();
            }
            if (action == "goto:signin") sign_out();
            else save_mech();
            if (from == "auction") auction_leave();
            ui.show(action.substr(5));
            const std::string to = ui.current_name();
            lot_overview = false;
            glide_t = 1;
            if (to == "carlot") set_scene(ui.current().scene);  // the lot's slots are needed to park the cars
            else { place_slot = 0; lot_extra.clear(); }
            if (mech() && to == "carlot") { lot_pos = 0; lot_show(); }
            if (mech() && to == "auction") auction_enter();
            if (to == "workshop" && from != "workshop") buyer_moment = true;
            if (mech() && to != "carlot" && to != "auction" && !car_is_workshop) show_mech_car();
            SDL_Log("screen: %s", ui.current_name().c_str());
            set_scene(ui.current().scene);
            if (car_gpu) place_car();
            if (to == "auction") auction_cam();
            refresh_hidden();
            if (to == "truckyard" && mech()) {  // Enhanced Truck Yard: built fresh each visit, the overview first
                ty_build();
                ty_bay = -1;
                ty_cam = gh::truckyard::overview(mech()->truck_bays);
                ty_glide = 1;
            }
            if (ui.current_name() == "junkyard" && mech() && car_state) {
                set_scene(yard_scene());
                if (settings.updated()) {  // Enhanced: rows of wrecks of any model (yardstock.h)
                    gh::Mechanic* m = mech();
                    std::vector<const gh::CarInfo*> pool;
                    for (const gh::CarInfo* ci : gh::auction_pool(car_infos, m->skill, true))
                        if (gh::vehicle_open(*ci, *m) && gh::vehicle_in_season(*ci, current_month())) pool.push_back(ci);
                    std::vector<int> wanted;  // the models on the lot and in the workshop
                    for (const auto& oc : m->cars) if (!oc.job_car && std::find(wanted.begin(), wanted.end(), oc.car_id) == wanted.end()) wanted.push_back(oc.car_id);
                    if (std::find(wanted.begin(), wanted.end(), car_def.id) == wanted.end()) wanted.push_back(car_def.id);
                    for (int id : gh::wishlist::models(*m))  // and the models of starred parts (wishlist.h)
                        if (std::find(wanted.begin(), wanted.end(), id) == wanted.end()) wanted.push_back(id);
                    const int came = gh::yardstock::restock(*m, pool, pile_def, [] { return SDL_randf(); }, wanted);
                    const int fresh = gh::yardstock::new_count(*m);
                    m->yard_seen = m->yard_stamp;
                    gather_yard();
                    yard_build();
                    wish_tell(gh::wishlist::in_yard(*m));
                    SDL_Log("junkyard: %d wrecks (%d came in, %d new), %d parts for the %s", int(m->wrecks.size()), came, fresh,
                            int(enh_yard.yard.size()), car_def.name.c_str());
                } else {
                    gh::stock_yard(car_def, mech()->bank(car_def.id), [] { return SDL_randf(); });
                }
                save_mech();
                yard_pos = 0;
                yard_show();
            }
        } else if (action == "view_interior") {  // Enhanced: the Body tab with only the inside
            set_tab(2);
            shop.interior = true;
            refresh_hidden();
            interior_zoom();
        } else if (action == "view_complete" || action == "view_engine" || action == "view_body" ||
                   action == "view_running_gear") {
            set_tab(action == "view_engine" ? 1 : action == "view_body" ? 2 : action == "view_running_gear" ? 3 : 0);
        } else if (action == "bin_up" || action == "bin_down") {
            shop.scroll(action == "bin_up" ? -1 : 1);
        } else if (action == "tab_engine" || action == "tab_body" || action == "tab_running_gear" || action == "tab_decals") {
            catalog.set_tab(action == "tab_engine" ? 1 : action == "tab_body" ? 2 : action == "tab_running_gear" ? 3 : 4);
        } else if ((action == "page_next" || action == "page_back") && catalog.tab == 4) {
            catalog.spread = std::clamp(catalog.spread + (action == "page_next" ? 1 : -1), 0, decal_spreads() - 1);
        } else if ((action == "page_next" || action == "page_back") && car_state) {
            catalog.turn(car_def, action == "page_next" ? 1 : -1);
        } else if (action == "area_engine" || action == "area_body" || action == "area_running_gear") {
            yard_area = action == "area_engine" ? 1 : action == "area_body" ? 2 : 3;
            yard_pos = 0;
            set_scene(yard_scene());
            yard_show();
        } else if (action == "next_part" || action == "prev_part") {
            auto list = yard_list();
            if (!list.empty()) yard_pos = (yard_pos + (action == "next_part" ? 1 : list.size() - 1)) % list.size();
            yard_show();
        } else if (action == "put_car_in_lot") {
            put_in_lot();
        } else if (action == "place_bid") {
            if (!show_run.on) place_bid();
        } else if (action == "skip_car") {
            if (show_run.on) show_run.shown_at = 0;  // the next entrant now
            else skip_car();
        } else if ((action == "next_car" || action == "prev_car" || action.rfind("lot_car:", 0) == 0) && mech()) {
            auto lot = mech()->lot_cars();
            if (action.rfind("lot_car:", 0) == 0) {  // a row of the Lot List
                const size_t k = size_t(std::max(0, std::atoi(action.c_str() + 8)));
                if (k >= lot.size() || k == lot_pos) return;
                lot_pos = k;
            } else if (!lot.empty()) lot_pos = (lot_pos + (action == "next_car" ? 1 : lot.size() - 1)) % lot.size();
            if (lot.size() > 1) sounds.play("sound/Sound16/misc/footstep1.wav");  // walking to the next car (0x46d1dd)
            const gh::Camera before = cam;
            lot_overview = false;
            lot_show();
            if (car_gpu) place_car();
            if (settings.lot_updated() && lot.size() > 1) {  // glide along the row instead of cutting
                const gh::Camera after = cam;
                cam = before;
                start_glide(after);
            }
        } else if (action == "test_lights" && car_state && car_is_workshop) {
            // Enhanced, vehicles with no engine (campers): every lamp that is on and not worn out lights up
            sounds.play("sound/Sound16/button/button3.wav");
            std::vector<std::string> out;
            int lamps = 0;
            for (const auto& pd : car_def.parts) {
                std::string n;
                for (char c : pd.name) n += char(std::tolower(static_cast<unsigned char>(c)));
                if (n.find("light") == std::string::npos && n.find("lamp") == std::string::npos) continue;
                if (pd.custom && !car_state->is_fitted(pd.id)) continue;  // an upgrade not fitted
                ++lamps;
                const gh::FittedPart* f = nullptr;
                for (const auto& q : car_state->fitted()) if (q.id == pd.id) f = &q;
                if (!f || f->condition == 0) out.push_back(pd.name);
            }
            if (settings.updated()) {  // the furnace and stove light when the propane is hooked up
                bool tank = false, burner = false;
                for (const auto& pd : car_def.parts) {
                    const gh::FittedPart* f = nullptr;
                    for (const auto& q : car_state->fitted()) if (q.id == pd.id) f = &q;
                    if (!f || f->condition == 0) continue;
                    tank |= pd.name == "Propane Tank";
                    burner |= pd.name == "Furnace" || pd.name == "Stove";
                }
                if (tank && burner)
                    if (auto pp = rig_take("propane"); !pp.empty()) later_sounds = {{SDL_GetTicks() + 350, pp}};
            }
            shop.status = lamps == 0 ? "No lights to test." : out.empty() ? "Lights all work."
                        : "Lights out: " + out.front() + (out.size() > 1 ? " and " + std::to_string(out.size() - 1) + " more" : "") + ".";
        } else if (action == "start_engine" && car_state && car_is_workshop) {
            // 0x443f2b: a click with no starter, a crank that won't catch, or it fires up and the engine shakes.
            gh::EngineStart r = gh::engine_start(*car_state);
            gh::diag::StartClue clue;  // a diagnose job's hidden fault: how it really starts, and what you notice
            if (diag_job() && r == gh::EngineStart::runs) clue = gh::diag::start_clue(*diag_job(), unsigned(SDL_rand(1 << 20)));
            if (clue.any) {
                r = clue.r;
                if (gh::Mechanic* dm = mech()) dm->random_job = gh::job_to_json(*diag_job());  // a cold start is used up
            }
            // Enhanced: a start recorded from this car's kind of engine, rough if the engine is worn.
            std::string own = settings.updated()
                ? gh::engine_start_sound(pack, gh::engine_type(car_state->def()), r, gh::engine_condition(*car_state),
                                         unsigned(SDL_rand(1 << 20)))
                : std::string();
            if (!engine_sound_now.empty()) sounds.stop(engine_sound_now);  // a new try cuts the last one off, as before
            engine_sound_now = own;
            float secs = sounds.play(!own.empty() ? own
                                     : r == gh::EngineStart::runs ? "sound/Sound16/misc/carstart.wav"
                                     : r == gh::EngineStart::false_start ? "sound/Sound16/engine/false1.wav"
                                                                         : "sound/Sound16/engine/false2.wav",
                                     own.empty() ? 1.0f  // the original plays as it was
                                                 : gh::engine_start_pitch(gh::engine_condition(*car_state),
                                                                          unsigned(SDL_rand(1 << 20))) * clue.pitch);
            if (!clue.line.empty()) shop.status = clue.line;
            engine_until = r == gh::EngineStart::runs ? SDL_GetTicks() + Uint64(std::max(secs, 1.5f) * 1000) : 0;
            if (r == gh::EngineStart::runs && settings.updated() && car_state->def().kind_id == "rig") {
                // a semi lets its parking brake go once the diesel is running, and now and then the air dryer purges
                later_sounds.clear();
                const Uint64 t0 = SDL_GetTicks() + Uint64(std::max(secs - 0.6f, 1.0f) * 1000);
                if (auto b = rig_take("air_brake"); !b.empty()) later_sounds.push_back({t0, b});
                if (SDL_rand(3) == 0) if (auto d = rig_take("air_dryer"); !d.empty()) later_sounds.push_back({t0 + 2500, d});
                if (SDL_rand(8) == 0) if (auto h = rig_take("air_horn"); !h.empty()) later_sounds.push_back({t0 + 1400, h});
            }
            if (r == gh::EngineStart::runs && settings.updated() && car_state->def().kind == gh::VehicleKind::bike) {  // Kick Start badge
                bool starter = false;
                for (const auto& p : car_state->def().parts) starter |= p.name == "Starter Motor";
                if (gh::Mechanic* km = mech(); km && !starter) km->stats["kick_start"] = 1;
            }
            SDL_Log("start engine: %s%s%s", r == gh::EngineStart::runs ? "runs" : r == gh::EngineStart::false_start ? "won't catch" : "no starter",
                    own.empty() ? "" : ", ", own.c_str());
        } else if (action == "get_a_job") {
            get_job();
        } else if (action == "impact_wrench") {  // the wrench is the workshop's own tool: this puts the others down
            paint_picker = false;
            camera_mode = false;
        } else if (action == "show_condition") {
            shop.show_condition = !shop.show_condition;
            sounds.play(shop.show_condition ? "sound/Sound16/misc/condition1.wav" : "sound/Sound16/misc/condition2.wav");
        } else if (action == "body_paint") {
            paint_picker = !paint_picker && car_state != nullptr;
            camera_mode = false;
        } else if (action == "camera") {
            camera_mode = !camera_mode && car_state != nullptr;
            paint_picker = false;
        } else if (action == "model_in_photo") {
            show_photo_model = !show_photo_model;
        } else if ((action == "next_car" || action == "prev_car") && r3d.ok() && !car_list.empty()) {
            size_t n = car_list.size();
            for (size_t tries = 0; tries < n; ++tries) {  // skip any car that fails to load
                car_index = action == "next_car" ? (car_index + 1) % n : (car_index + n - 1) % n;
                if (load_car(car_list[car_index])) break;
            }
        } else if (action == "lot_overview_pick" || action == "ty_view" || action == "yardpile" || action == "yardwreck" || action == "yardpull") {  // handled where the click landed
        } else {
            SDL_Log("button '%s' (not built yet)", action.c_str());
        }
    };

    // Enhanced car shows (carshow.h). Show day: pick one of your own vehicles per class (yes/no boxes, best guess
    // first), pay the entry fees, then the hall: rivals and your entries roll onto the turntable one by one, each
    // judged on a card, and the results come at the end.
    struct ShowPick { gh::carshow::Cls cls; std::vector<std::pair<int, int>> cands; size_t next = 0; };  // car num, guessed score
    std::vector<ShowPick> show_picks;
    size_t show_pick_at = 0;
    gh::carshow::Plan show_plan_today;
    std::vector<gh::carshow::Entrant> show_entries;
    std::map<std::string, int> show_class_cache;  // folder -> class (-1: doesn't show)
    auto show_plan_for = [&](const gh::Mechanic& m, int n) {
        return gh::carshow::plan(n, gh::cal::date().month, {m.chapter3_opened, m.chapter4_opened, m.chapter5_opened});
    };
    auto show_car = [&](int num) -> gh::OwnedCar* {  // an own car by career number (0 allowed: very old saves)
        gh::Mechanic* m = mech();
        if (!m) return nullptr;
        for (auto& c : m->cars)
            if (!c.job_car && c.career_num == num) return &c;
        return nullptr;
    };
    auto owned_name = [&](int car_id) {
        const gh::CarInfo* ci = gh::find_car(car_infos, car_id);
        return ci ? ci->name : std::string("car");
    };
    auto show_go = [&]() {
        gh::Mechanic* m = mech();
        if (!m || show_entries.empty()) return;
        namespace cs = gh::carshow;
        const int fees = int(show_entries.size()) * cs::kEntryFee;
        m->cash -= float(fees);
        gh::add_stat(*m, "spent", fees);
        std::vector<cs::Entrant> all;
        std::vector<std::string> used;
        for (const auto& e : show_entries) used.push_back(e.folder);
        for (cs::Cls c : show_plan_today.classes) {
            bool mine = false;
            for (const auto& e : show_entries) mine = mine || e.cls == c;
            if (!mine) continue;  // only the classes you entered are shown
            std::vector<const gh::CarInfo*> pool;
            for (const gh::CarInfo* ci : gh::auction_pool(car_infos, std::max(m->skill, 2), true))
                if (gh::vehicle_open(*ci, *m)) pool.push_back(ci);
            for (size_t k = pool.size(); k > 1; --k) std::swap(pool[k - 1], pool[size_t(SDL_rand(int(k)))]);
            auto rv = cs::rivals(show_plan_today, c, rnd);
            size_t pi = 0;
            for (auto& r : rv) {
                for (; pi < pool.size() && r.folder.empty(); ++pi) {
                    const gh::CarInfo* ci = pool[pi];
                    if (std::find(used.begin(), used.end(), ci->folder) != used.end()) continue;
                    auto it = show_class_cache.find(ci->folder);
                    if (it == show_class_cache.end()) {
                        gh::CarDef def;
                        std::string err;
                        cs::Cls got{};
                        int v = -1;
                        if (gh::load_cardef(pack_for(ci->folder), ci->folder, def, err) && cs::class_of(gh::perf_class(def), def.kind_id, got)) v = int(got);
                        it = show_class_cache.emplace(ci->folder, v).first;
                    }
                    if (it->second != int(c)) continue;
                    r.folder = ci->folder;
                    r.vehicle = ci->name;
                    used.push_back(ci->folder);
                }
                if (r.folder.empty()) {  // nothing left in the class: they bring the same kind as yours
                    for (const auto& e : show_entries)
                        if (e.cls == c) { r.folder = e.folder; r.vehicle = e.vehicle; }
                }
                r.finish = SDL_rand(4) == 0 ? 1 + int(SDL_rand(2)) : 0;
                all.push_back(r);
            }
            for (const auto& e : show_entries)
                if (e.cls == c) all.push_back(e);  // yours roll on last in the class
        }
        cs::rank(all);
        show_run.on = true;
        show_run.plan = show_plan_today;
        show_run.all = std::move(all);
        show_run.at = 0;
        show_entries.clear();
        save_mech_raw();
        sounds.play("sound/Sound16/dialog/dialog8.wav");
        if (ui.current_name() == "auction") auction_enter();
        else act("goto:auction");
    };
    auto show_ask_next = [&]() {
        gh::Mechanic* m = mech();
        if (!m) return;
        while (show_pick_at < show_picks.size()) {
            ShowPick& p = show_picks[show_pick_at];
            if (p.next < p.cands.size()) {
                if (m->cash < float((show_entries.size() + 1) * gh::carshow::kEntryFee)) {
                    show(gh::Dialog::message(gh::Dialog::Style::game, "Show Day", "You don't have the cash for another entry fee."));
                    show_picks.clear();
                    break;
                }
                const auto [num, guess] = p.cands[p.next];
                const gh::OwnedCar* c = show_car(num);
                show(gh::Dialog::confirm(gh::Dialog::Style::game, std::string("Show Day: ") + gh::carshow::class_name(p.cls),
                     "Enter your " + owned_name(c ? c->car_id : -1) + " in " + gh::carshow::class_name(p.cls) +
                     "? The judges should give it about " + std::to_string(guess) + ".", "show:pick"));
                return;
            }
            ++show_pick_at;
        }
        show_go();
    };
    auto show_day_start = [&](gh::Mechanic& m, int n) {
        namespace cs = gh::carshow;
        show_plan_today = show_plan_for(m, n);
        show_picks.clear();
        show_entries.clear();
        show_pick_at = 0;
        for (cs::Cls c : show_plan_today.classes) show_picks.push_back({c, {}, 0});
        bool any = false;
        for (const auto& oc : m.cars) {
            if (oc.job_car) continue;
            car_auto(oc, [&](const gh::Auto& a, const gh::CarDef& def) {
                cs::Cls c{};
                if (!cs::class_of(gh::perf_class(def), def.kind_id, c)) return;
                for (auto& p : show_picks)
                    if (p.cls == c) { p.cands.push_back({oc.career_num, cs::judge(cs::inputs(a, oc), show_plan_today.theme).total}); any = true; }
            });
        }
        for (auto& p : show_picks)
            std::stable_sort(p.cands.begin(), p.cands.end(), [](const auto& x, const auto& y) { return x.second > y.second; });
        const std::string what = std::string("The ") + cs::theme_name(show_plan_today.theme) + " is on at the Expo Hall today";
        if (!any) {
            show(gh::Dialog::message(gh::Dialog::Style::game, "Show Day",
                 what + ", but nothing you own fits its classes. There is always next month."));
            return;
        }
        show(gh::Dialog::confirm(gh::Dialog::Style::game, "Show Day",
             what + ": " + cs::theme_about(show_plan_today.theme) + ". Take something to show? Entry $" +
             std::to_string(cs::kEntryFee) + " a vehicle.", "show:go"));
    };
    auto show_answer = [&](const std::string& purpose, const std::string& button) {
        gh::Mechanic* m = mech();
        if (!m || purpose.rfind("show:", 0) != 0) return;
        if (purpose == "show:go" && button == "yes") show_ask_next();
        else if (purpose == "show:pick" && show_pick_at < show_picks.size()) {
            ShowPick& p = show_picks[show_pick_at];
            if (button == "yes" && p.next < p.cands.size()) {
                if (gh::OwnedCar* c = show_car(p.cands[p.next].first)) {
                    gh::carshow::Entrant e;
                    e.who = "You";
                    e.car_num = c->career_num;
                    e.cls = p.cls;
                    if (const gh::CarInfo* ci = gh::find_car(car_infos, c->car_id)) { e.folder = ci->folder; e.vehicle = ci->name; }
                    car_auto(*c, [&](const gh::Auto& a, const gh::CarDef&) { e.score = gh::carshow::judge(gh::carshow::inputs(a, *c), show_plan_today.theme); });
                    show_entries.push_back(e);
                }
                ++show_pick_at;
            } else ++p.next;
            show_ask_next();
        } else if (purpose == "show:done" && ui.current_name() == "auction") act("goto:workshop");
    };
    show_present = [&]() {
        if (!mech() || show_run.at >= show_run.all.size()) return;
        const auto& e = show_run.all[show_run.at];
        if (e.player()) show_owned(show_car(e.car_num), false);
        else if (load_car(e.folder) && car_state) {
            car_state->fill_stock(3);
            car_worn = 0;
            car_finish = e.finish;
            refresh_hidden();
            place_car();
        }
        car_is_workshop = false;
        auction_cam();
        stage_lot = int(show_run.at) + 1;
        show_run.shown_at = SDL_GetTicks();
        staff.call(gh::AuctionStaff::Call::none);
    };
    show_finish = [&]() {
        gh::Mechanic* m = mech();
        if (!m || !show_run.on) return;
        show_run.on = false;
        const gh::carshow::Result r = gh::carshow::record(*m, show_run.plan, show_run.all);
        for (const auto& d : decal_defs)  // newly opened show stickers come with one free pack each
            if (std::find(r.unlocks.begin(), r.unlocks.end(), d.unlock) != r.unlocks.end()) gh::add_decals(m->decals, d.id, d.copies);
        std::string text = gh::carshow::results_text(show_run.plan, show_run.all, r);
        if (!r.unlocks.empty()) text += "\nNew show stickers are in the catalog.";
        save_mech_raw();
        if (r.prize > 0) sounds.play("sound/Sound16/misc/cashreg.wav");
        show(gh::Dialog::message(gh::Dialog::Style::game, std::string(gh::carshow::theme_name(show_run.plan.theme)) + " Results", text, "show:done"));
    };
    // A finished pop-up box: act on its answer.
    // N11: the career recap and credits (from the last goodbye box; GH_RECAP=<seconds in> for screenshots).
    auto start_recap = [&](unsigned seconds_in) {
        if (!mech()) return;
        gh::Mechanic& m = *mech();
        gh::recap::Facts f;
        f.rank = gh::skill_level(m.skill).name;
        for (const auto& [k, n] : m.stats) {
            if (k.rfind("job_car:", 0) != 0) continue;
            const std::string folder = k.substr(8);
            for (const auto& ci : car_infos) {
                std::string lower = ci.folder;
                for (char& ch : lower) ch = char(std::tolower(static_cast<unsigned char>(ch)));
                if (lower == folder) { f.fixed_by_kind[gh::kind_key(ci)] += int(n); break; }
            }
        }
        f.badges = gh::badges_earned(m);
        f.badges_total = int(gh::badges().size());
        const unsigned now = SDL_GetTicks();
        recap_roll.start(gh::recap::lines(m, f), now - seconds_in * 1000);  // unsigned wrap keeps the gap right
        save_mech_raw();
    };
    auto dialog_answer = [&](const std::string& button) {
        if (button.empty()) return;
        sounds.play(ui.click_sound());
        std::string purpose = dlg.purpose();
        if (dlg.skip() && button == "yes") {  // ticked "Don't ask again"
            const std::string kind = purpose.substr(0, purpose.find(':'));
            if ((kind == "buy" || kind == "repair" || kind == "scrap") &&
                std::find(settings.no_ask.begin(), settings.no_ask.end(), kind) == settings.no_ask.end()) {
                settings.no_ask.push_back(kind);
                save_settings();
            }
        }
        if (purpose == "finale") start_recap(0);  // N11: the career recap rolls, then free play goes on
        workshop_answer(purpose, button);
        catalog_answer(purpose, button);
        order_answer(purpose, button);
        decal_answer(purpose, button);
        job_answer(purpose, button);
        yard_answer(purpose, button);
        if (purpose == "yardpile") {  // J5: yes takes the offer; no asks once whether to haggle
            if (button == "yes") yard_pile_action("take");
            else if (!yard_pile.haggled) show(gh::Dialog::confirm(gh::Dialog::Style::game, "The Yard Man", "Ask him for more?", "yardhaggle"));
            else yard_pile_action("not_now");
        } else if (purpose == "yardhaggle") {
            yard_pile_action(button == "yes" ? "haggle" : "not_now");
        } else if (purpose == "yardwreck") {
            if (button == "yes") yard_wreck_buy();
            else yard_pick = -1;
        }
        lot_answer(purpose, button);
        ty_answer(purpose, button);
        if (purpose == "tybuy" && button == "yes") ty_buy();
        buyer_answer(purpose, button);
        show_answer(purpose, button);
        if (purpose == "storebuy" && button == "yes" && mech()) {  // the StoreRoom, or its next shelving step
            gh::Mechanic* m = mech();
            const bool first = !gh::storeroom::open(*m);
            const std::string why = gh::storeroom::buy_next(*m);
            if (!why.empty()) {
                show(gh::Dialog::message(gh::Dialog::Style::game, "StoreRoom", why));
            } else {
                save_mech();
                sounds.play("sound/Sound16/misc/cashreg.wav");
                stock_msg = first ? "The StoreRoom is yours: drag spare parts onto STORE." : "More shelving is up.";
                if (first) gh::first_date(*m, "storeroom", gh::date_today());
                stock_build();
            }
        }
        if (purpose == "mekadafee" && button == "yes" && mech()) {  // economy W2
            if (gh::econ::pay_mekada_fee(*mech())) {
                sounds.play("sound/Sound16/misc/cashreg.wav");
                check_skill();
            } else show(gh::Dialog::message(gh::Dialog::Style::game, "The Mekada Test", "You're short of the fee."));
        }
        if (purpose == "gameover") act("goto:signin");  // Owner mode went under (G24): back to the sign-in screen
        if (purpose.rfind("crew", 0) == 0 && mech()) {  // shop growth Phase 2: hiring, raises, letting go, the magazine ad
            gh::Mechanic* m = mech();
            const auto colon = purpose.find(':');
            const std::string kind = purpose.substr(0, colon), arg = colon == std::string::npos ? "" : purpose.substr(colon + 1);
            if (kind == "crewhire" && button == "yes") {
                const auto ads = gh::crew::ads(*m);
                for (size_t k = 0; k < ads.size(); ++k)
                    if (ads[k].who.id == arg) {
                        const std::string name = ads[k].who.name;
                        if (gh::crew::hire(*m, k, gh::cal::day(*m))) {
                            gh::add_stat(*m, "crew_hired");
                            const gh::Staff& s = m->staff.back();
                            show(gh::Dialog::message(gh::Dialog::Style::game, "Crew", name + " starts in Bay " + std::to_string(s.bay + 1) +
                                 ". When that bay is free they bring in a customer's car and work it while you're busy elsewhere. Story customers always wait for you."));
                        } else show(gh::Dialog::message(gh::Dialog::Style::game, "Crew", "Every bay has someone in it."));
                        break;
                    }
            }
            if (kind == "crewraise")
                for (auto& s : m->staff)
                    if (s.id == arg) {
                        if (button == "yes") { s.share = std::max(s.share, gh::crew::fair_share(s.rank)); s.loyalty = std::min(1.0f, s.loyalty + 0.1f); }
                        else s.loyalty = std::max(0.0f, s.loyalty - 0.15f);
                    }
            if (kind == "crewletgo" && button == "yes")  // a second box: Enter and Esc both keep them, only a click on Yes lets go
                for (const auto& s : m->staff)
                    if (s.id == arg) {
                        gh::Dialog d = gh::Dialog::confirm(gh::Dialog::Style::game, "Crew", "Sure? " + s.name + " won't come back. Whatever is in Bay " +
                                                           std::to_string(s.bay + 1) + " waits for you.", "crewfire:" + s.id);
                        d.careful();
                        show(std::move(d));
                        break;
                    }
            if (kind == "crewfire" && button == "yes") gh::crew::fire(*m, arg);
            if (kind == "crewmag") {
                if (!m->crew.is_object()) m->crew = nlohmann::json::object();
                m->crew["magazine"] = button == "yes";
            }
            save_mech_raw();
        }
        if (purpose.rfind("plan:", 0) == 0 && button == "yes" && mech()) {  // shop growth: a Shop Plans step (G3)
            gh::Mechanic* m = mech();
            const std::string id = purpose.substr(5);
            const auto all = gh::plans::steps(*m);
            const gh::plans::Step* st = gh::plans::find(all, id);
            const float price = st ? float(st->cost) : 0;
            const std::string name = st ? st->name : id;
            if (gh::plans::buy(*m, id)) {
                gh::add_stat(*m, "spent", price);
                gh::econ::book(*m, gh::econ::line::shop, -price);
                gh::first_date(*m, "plan_" + id, gh::date_today());
                save_mech();
                sounds.play("sound/Sound16/misc/cashreg.wav");
                ++dyno_bay_rev;  // the bay is built again with the new look
                std::string note = "Done: " + name + ".";
                if (id == "heavy_bay") note += " Word will get around to the truckers.";
                if (id == "bike_bay") note += " Bikes, ATVs and karts only. Use the BIKE plate over the view, or [ and ], to step in.";
                show(gh::Dialog::message(gh::Dialog::Style::game, "Shop Plans", note));
            }
        }
        if (purpose.rfind("haul", 0) == 0 && mech()) {  // G3 hauling: hire a driver, put them in a rig, send a load, who picks
            gh::Mechanic* m = mech();
            const auto colon = purpose.find(':');
            const std::string kind = purpose.substr(0, colon), arg = colon == std::string::npos ? "" : purpose.substr(colon + 1);
            const int day = gh::cal::day(*m);
            if (kind == "haulhire" && button == "yes") {
                const auto ads = gh::haul::driver_ads(*m);
                for (size_t k = 0; k < ads.size(); ++k)
                    if (ads[k].who.id == arg && gh::haul::hire_driver(*m, k, day)) {
                        gh::add_stat(*m, "drivers_hired");
                        if (haul_car_of && gh::haul::driver_of(*m, haul_car_of->career_num).empty()) gh::haul::assign(*m, arg, haul_car_of->career_num);
                        show(gh::Dialog::message(gh::Dialog::Style::game, "Haul Board", ads[k].who.name + " is on the payroll. They take loads with the rig they're given and report once a week."));
                        break;
                    }
            }
            if (kind == "haulassign" && button == "yes") {
                const auto c2 = arg.find(':');
                if (c2 != std::string::npos) gh::haul::assign(*m, arg.substr(0, c2), std::atoi(arg.c_str() + c2 + 1));
            }
            if (kind == "haulload" && button == "yes") {
                const auto c2 = arg.find(':');
                const int cn = std::atoi(arg.c_str()), id = c2 == std::string::npos ? 0 : std::atoi(arg.c_str() + c2 + 1);
                for (auto& c : m->cars)
                    if (c.career_num == cn) {
                        int tcn = 0;
                        haul_trailer(*m, c, tcn);
                        if (gh::haul::start(*m, gh::haul::driver_of(*m, cn), cn, tcn, id, day)) {
                            sounds.play("sound/Sound16/misc/cashreg.wav");
                            lot_show();
                            if (car_gpu) place_car();
                        }
                        break;
                    }
            }
            if (kind == "haulpick" && button == "yes") gh::haul::set_player_picks(*m, !gh::haul::player_picks(*m));
            if (kind == "haulmap" && button == "yes") haul_map_open = true;  // shows once the Haul Board boxes are done
            if (kind == "hauldsp" && button == "yes" && gh::haul::hire_dispatcher(*m, 0, day))
                show(gh::Dialog::message(gh::Dialog::Style::game, "Haul Board", gh::haul::dispatcher(*m)->name + " runs dispatch now: every load and every call from the road."));
            if (kind == "haulask") {  // a check-in answered: yes = the first choice
                const auto c2 = arg.find(':');
                if (c2 != std::string::npos) {
                    const std::string who = arg.substr(0, c2), id = arg.substr(c2 + 1);
                    for (auto& s : m->staff)
                        if (s.id == who) {
                            const auto eff = gh::staff::answer(s, id, button == "yes" ? 0 : 1);
                            if (eff.empty()) break;
                            const auto ev = gh::haul::settle(*m, who, eff, [] { return SDL_randf(); });
                            m->cash += ev.cash;
                            if (ev.cash < 0) gh::add_stat(*m, "spent", -ev.cash);
                            show(gh::Dialog::message(gh::Dialog::Style::game, "Check-in", "You told " + s.name + ": " + ev.text));
                            break;
                        }
                }
            }
            if (kind == "haulfirst" && button == "yes")
                show(gh::Dialog::confirm(gh::Dialog::Style::game, "Your first load", "Halfway to " + haul_first.to +
                                         ", a marker light on the rig goes out, and there's a scale house ahead.\nPull in at the truck stop and fix it ($60)?",
                                         "haulfirst2:" + arg));
            if (kind == "haulfirst2") {
                const auto ev = gh::haul::finish_first_load(*m, haul_first, button == "yes", [] { return SDL_randf(); });
                m->cash += ev.cash;
                if (ev.cash > 0) gh::add_stat(*m, "earned", ev.cash);
                const int cn = std::atoi(arg.c_str());
                for (auto& c : m->cars)
                    if (c.career_num == cn && !c.parts.empty()) {  // a day on the road: a little wear, a little grime
                        auto& p = c.parts[size_t(SDL_rand(int(c.parts.size())))];
                        p.condition = std::max(0, p.condition - 1);
                    }
                sounds.play("sound/Sound16/misc/cashreg.wav");
                show(gh::Dialog::message(gh::Dialog::Style::game, "Your first load", ev.text));
            }
            if (kind == "haulfire" && button == "yes") gh::haul::fire_driver(*m, arg);
            save_mech_raw();
        }
        if (purpose == "buildbay" && button == "yes" && mech()) {  // shop growth: another bay (G1)
            gh::Mechanic* m = mech();
            const int price = gh::bays::build_price(gh::bays::full(*m));
            if (gh::bays::build(*m)) {
                gh::add_stat(*m, "spent", float(price));
                gh::econ::book(*m, gh::econ::line::shop, -float(price));
                gh::first_date(*m, "bay" + std::to_string(m->bays), gh::date_today());
                save_mech();
                sounds.play("sound/Sound16/misc/cashreg.wav");
                show(gh::Dialog::message(gh::Dialog::Style::game, "Shop Plans",
                     "Bay " + std::to_string(m->bays) + " is ready. Use the bay plates over the view, or [ and ], to move between bays."));
            }
        }
        if (purpose == "pileask" && pile_offer && mech()) {  // the sell pile: one part to someone who asked
            const gh::talk::PileAsk a = *pile_offer;
            pile_offer.reset();
            const auto swap = pile_swap;
            pile_swap.reset();
            if (button == "trade" && swap && trade_fits_room(*mech(), *swap) && gh::sellpile::sell_one(*mech(), size_t(a.index), 0)) {
                gh::trades::take(*mech(), *swap);  // X8: their part (and maybe some cash) for yours
                gh::add_stat(*mech(), "trades");
                gh::add_stat(*mech(), "earned", swap->cash);
                gh::econ::book(*mech(), gh::econ::line::sales, swap->cash);
                sounds.play("sound/Sound16/misc/cashreg.wav");
                const bool shelved = swap->bin_parts() > 0 && !swap->owned && trade_to_shelf(swap->car_id);
                save_mech_raw();
                std::string note = pile_swap_took;
                if (swap->bin_parts() > 0 && !swap->owned)
                    note += std::string(note.empty() ? "" : "\n\n") + "The " + swap->part + (shelved ? " goes on your StoreRoom shelf" : " goes in the Parts Bin") +
                            ", waiting for the day you work on a " +
                            gh::talk::short_car_name(swap->car, swap->car_id) + ".";
                if (!note.empty()) show(gh::Dialog::message(gh::Dialog::Style::game, "Traded", note));
            } else if ((button == "yes" || button == "cash") && gh::sellpile::sell_one(*mech(), size_t(a.index), a.price)) {
                sounds.play("sound/Sound16/misc/cashreg.wav");
                save_mech_raw();
                if (!a.sold.empty()) show(gh::Dialog::message(gh::Dialog::Style::game, "Sold", a.sold));
            } else if ((button == "no" || button == "keep") && !a.kept.empty()) {
                show(gh::Dialog::message(gh::Dialog::Style::game, "Sell Pile", a.kept));
            }
        }
        if (purpose == "lotspaces" && button == "yes" && mech()) {  // the bigger lot (L9)
            gh::Mechanic* m = mech();
            const int price = gh::lot_space_price(m->lot_spaces);
            if (price > 0 && m->cash >= float(price)) {
                m->cash -= float(price);
                m->lot_spaces = std::min(gh::kLotRow2Spaces, m->lot_spaces + gh::kLotSpaceBlock);
                save_mech();
                sounds.play("sound/Sound16/misc/cashreg.wav");
                if (ui.current_name() == "carlot") { lot_show(); if (car_gpu) place_car(); }
            }
        }
        if (purpose == "auctioncar" && button == "yes") act("auction_car_go");
        if (purpose == "jobexit" && button == "yes") act("jobexit_go");
        if ((purpose == "editorleave" || purpose.rfind("editoropen:", 0) == 0 ||
             purpose.rfind("editorimport:", 0) == 0 || purpose == "editortomodeler" || purpose == "modelerleave" ||
             purpose == "modelernew" || purpose == "modelernewbike" || purpose == "modelernewother" || purpose == "modelernewprop" || purpose.rfind("modelbackup:", 0) == 0 || purpose == "modelernewpart" || purpose.rfind("modelopen:", 0) == 0 ||
             purpose == "modelerpartmode" || purpose.rfind("partopen:", 0) == 0 || purpose == "editorresetaddons") && button == "yes") act(purpose + "_go");
        const bool made_new = purpose.rfind("new:", 0) == 0;
        if (purpose.rfind("ownermode:", 0) == 0) {  // shop growth (G19): Standard or Owner, chosen once at the start
            const int r = std::atoi(purpose.c_str() + 10);
            if (r >= 0 && r < gh::Mechanic::kMaxSlots && roster.at(r)) {
                if (button == "yes") { roster.at(r)->owner = true; roster.save(*roster.at(r)); }
                in_sandbox = false; in_practice = false; pending_signin = r;
            }
        }
        int slot = signin.answer(dlg, button);
        signin.update_buttons(ui);
        if (slot >= 0 && made_new && settings.updated())
            show(gh::Dialog::confirm(gh::Dialog::Style::signin, "Owner Mode?",
                 "Standard: if your shop goes broke, you start over with your rank and story kept.\n"
                 "Owner: one last chance from the bank, then it's game over for good.\n\nPlay in Owner mode?",
                 "ownermode:" + std::to_string(slot)));
        else if (slot >= 0) { in_sandbox = false; in_practice = false; pending_signin = slot; }  // after one frame of the loading screen
        for (int r = 0; r < gh::Mechanic::kMaxSlots; ++r)  // a deleted mechanic takes its sandbox with it
            if (!roster.at(r) && sandbox_roster.at(r)) {
                sandbox_roster.remove(r);
                std::error_code ec;
                const auto pdir = gh::u8path(userdir.empty() ? "." : userdir) / "mechanics" / "sandbox" / "paint";
                for (std::filesystem::directory_iterator it(pdir, ec), end; !ec && it != end; it.increment(ec))
                    if (gh::u8str(it->path().filename()).rfind(std::to_string(r) + "-", 0) == 0) std::filesystem::remove(it->path(), ec);
            }
        if (!dlg.open() && !later.empty()) {
            dlg = std::move(later.front());
            later.erase(later.begin());
        }
    };
    // Colors on the chart: the 27 of the original, then (Enhanced) any extra colors this mechanic unlocked.
    auto chart_colors = [&]() {
        std::vector<int> out;
        for (int i = 0; i < int(paint_colors.size()) && i < int(gh::kChartColors); ++i) out.push_back(i);
        if (gh::Mechanic* m = mech(); m && settings.updated() && paint_colors.size() > gh::kChartColors) {
            for (const auto& key : m->paints) {  // story colors in the order they were earned
                const int i = gh::extra_paint_index(key);
                if (i >= 0 && i < int(paint_colors.size()) && std::find(out.begin(), out.end(), i) == out.end()) out.push_back(i);
            }
            for (size_t k = 0; k < gh::extra_paints().size(); ++k) {  // badge colors (and Sandbox's)
                const int i = int(gh::kChartColors + k);
                if (i < int(paint_colors.size()) && gh::extra_paint_open(*m, k) && std::find(out.begin(), out.end(), i) == out.end()) out.push_back(i);
            }
            if (paint_colors.size() >= gh::kMyColorBase + gh::kMyColors && gh::mixer_open(*m))
                for (size_t k = 0; k < m->my_colors.size() && k < gh::kMyColors; ++k) out.push_back(int(gh::kMyColorBase + k));
        }
        return out;
    };
    // The paint chart over the 3D view: 9 x 3 swatches; extra colors in more columns on the right, top down.
    auto paint_swatch = [&](int i) {
        const SDL_Rect& v = ui.current().view3d;
        float x0 = float(v.x) + (float(v.w) - 9 * 24) / 2, y0 = float(v.y + v.h) - 3 * 24 - 8;
        int pos = i;
        if (i >= int(gh::kChartColors)) {
            const auto shown = chart_colors();
            pos = 0;
            for (size_t k = gh::kChartColors; k < shown.size(); ++k) if (shown[k] == i) pos = int(k - gh::kChartColors);
            // Enhanced: as many columns as fit right of the chart; more than that page with the arrows
            const int fit = std::max(1, int((float(v.x + v.w) - (x0 + 9 * 24) - 2) / 24));
            const int cols = (int(shown.size() - gh::kChartColors) + 2) / 3;
            if (settings.updated() && cols > fit) {
                const int per = (fit - 1) * 3;  // the last column holds the arrows
                const int page = std::clamp(extra_page, 0, std::max(0, (int(shown.size() - gh::kChartColors) - 1) / std::max(1, per)));
                pos -= page * per;
                if (pos < 0 || pos >= per) return SDL_FRect{-1000, -1000, 0, 0};
            }
            return SDL_FRect{x0 + float(9 + pos / 3) * 24, y0 + float(pos % 3) * 24, 20, 20};
        }
        return SDL_FRect{x0 + float(pos % 9) * 24, y0 + float(pos / 9) * 24, 20, 20};
    };
    // The page arrows for extra colors (when they don't all fit): 0 up/back, 1 down/next; w = 0 when not needed.
    auto extra_arrow_rect = [&](int a) {
        const SDL_Rect& v = ui.current().view3d;
        float x0 = float(v.x) + (float(v.w) - 9 * 24) / 2, y0 = float(v.y + v.h) - 3 * 24 - 8;
        const int n = int(chart_colors().size()) - int(gh::kChartColors);
        const int fit = std::max(1, int((float(v.x + v.w) - (x0 + 9 * 24) - 2) / 24));
        if (!settings.updated() || (n + 2) / 3 <= fit) return SDL_FRect{0, 0, 0, 0};
        return SDL_FRect{x0 + float(9 + fit - 1) * 24, y0 + float(a) * 36, 20, 32};
    };
    // Brush buttons above the chart: Small, Medium, Large, Part, Car.
    auto brush_rect = [&](int i) {
        const SDL_Rect& v = ui.current().view3d;
        float x0 = float(v.x) + (float(v.w) - 9 * 24) / 2, y0 = float(v.y + v.h) - 3 * 24 - 8 - 22;
        return SDL_FRect{x0 + float(i) * 44, y0, 40, 18};
    };
    // Enhanced: the finish button left of the brushes cycles Gloss / Worn / Weathered / Rusty / Metallic / Pearl / Matte.
    auto finish_rect = [&]() {
        const SDL_Rect& v = ui.current().view3d;
        return SDL_FRect{float(v.x) + 6, brush_rect(0).y, 62, 18};
    };
    // Enhanced two-tone presets under the finish button: paint the chosen color on the roof or the lower body.
    // Bikes: Stripe, Scallops and Tank Top on the fuel tank, and Frame (powder-coats the frame the chosen color).
    auto is_bike = [&]() { return car_def.kind == gh::VehicleKind::bike; };
    auto tone_count = [&]() { return is_bike() ? 4 : 2; };
    auto tone_rect = [&](int i) {  // 0 Roof, 1 Lower (bikes: 0 Stripe, 1 Scallops, 2 Tank Top, 3 Frame)
        const SDL_Rect& v = ui.current().view3d;
        if (is_bike()) return SDL_FRect{float(v.x) + 6, paint_swatch(0).y - 4 + float(i) * 18, 62, 16};
        return SDL_FRect{float(v.x) + 6, paint_swatch(0).y + float(i) * 24, 62, 20};
    };
    // Enhanced color slots above the finish button (1 car color, 2 stripe, 3 outline), the Mirror toggle right of
    // the brushes, and the last colors picked after it.
    auto slot_rect = [&](int s) {
        const SDL_FRect f = finish_rect();
        return SDL_FRect{f.x + float(s) * 22, f.y - 24, 18, 18};
    };
    // Enhanced tool row over the brushes, on the same grid: Mirror, Styles, Tape, Extras, Mix. The last five colors
    // picked sit above the color slots.
    auto tool_rect = [&](int i) { const SDL_FRect b = brush_rect(i); return SDL_FRect{b.x, b.y - 22, b.w, b.h}; };
    auto mirror_rect = [&]() { return tool_rect(0); };
    auto recent_rect = [&](int k) { const SDL_FRect f = finish_rect(); return SDL_FRect{f.x + float(k) * 18, f.y - 44, 16, 16}; };
    auto style_btn_rect = [&]() { return tool_rect(1); };
    auto tape_rect = [&]() { return tool_rect(2); };
    auto style_item_rect = [&](int n) {
        const SDL_FRect b = style_btn_rect();
        const int count = int(gh::PaintTex::Style::count) + 1;  // + Donor Panels
        const int rows = (count + 1) / 2;  // two columns rising above the button
        return SDL_FRect{tool_rect(0).x + float(n / rows) * 98, b.y - 3 - float(rows - n % rows) * 17, 96, 16};
    };
    auto styles_shown = [&]() { return settings.updated(); };
    auto extras_rect = [&]() { return tool_rect(3); };
    // The color mixer (D1): Hue, Strength and Brightness bars, the mixed color, Keep (into My Colors) and Close.
    auto mix_shown = [&]() { const gh::Mechanic* pm = mech(); return settings.updated() && pm && gh::mixer_open(*pm); };
    auto mix_rect = [&]() { return tool_rect(4); };
    // Layers (F2): the paint steps, newest first, with Undo; a step's swatch takes a new color, its x peels it off.
    auto layers_shown = [&]() { return settings.updated() && layers.active(); };
    auto layers_rect = [&]() { return tool_rect(5); };
    constexpr int kLayerRows = 10;
    auto layers_panel = [&]() {
        const SDL_Rect& v = ui.current().view3d;
        const int rows = std::min(kLayerRows, int(layers.steps.size()));
        return SDL_FRect{float(v.x + v.w) - 178, float(v.y) + 30, 172, 26 + float(std::max(rows, 1)) * 17};
    };
    auto layers_undo_rect = [&]() { const SDL_FRect pn = layers_panel(); return SDL_FRect{pn.x + 4, pn.y + 4, 56, 16}; };
    auto layers_close_rect = [&]() { const SDL_FRect pn = layers_panel(); return SDL_FRect{pn.x + pn.w - 60, pn.y + 4, 56, 16}; };
    auto layer_row = [&](int r) { const SDL_FRect pn = layers_panel(); return SDL_FRect{pn.x + 4, pn.y + 24 + float(r) * 17, pn.w - 8, 16}; };
    auto layer_step = [&](int r) { return int(layers.steps.size()) - 1 - r; };  // newest at the top
    auto layers_changed = [&]() {
        paint_refresh();
        save_paint();
        sounds.play(ui.click_sound());
    };
    auto mix_panel = [&]() { const SDL_Rect& v = ui.current().view3d; return SDL_FRect{float(v.x) + 6, float(v.y) + 30, 216, 94}; };
    auto mix_bar = [&](int r) { const SDL_FRect pn = mix_panel(); return SDL_FRect{pn.x + 66, pn.y + 8 + float(r) * 20, 100, 12}; };
    auto mix_swatch = [&]() { const SDL_FRect pn = mix_panel(); return SDL_FRect{pn.x + 176, pn.y + 8, 32, 52}; };
    auto mix_keep_rect = [&]() { const SDL_FRect pn = mix_panel(); return SDL_FRect{pn.x + 66, pn.y + 72, 60, 16}; };
    auto mix_close_rect = [&]() { const SDL_FRect pn = mix_panel(); return SDL_FRect{pn.x + 136, pn.y + 72, 72, 16}; };
    auto hsv_rgb = [](float h, float sat, float val) -> gh::Rgb {
        h = (h - std::floor(h)) * 6.0f;
        const int i = int(h) % 6;
        const float f = h - std::floor(h), p0 = val * (1 - sat), q = val * (1 - sat * f), t = val * (1 - sat * (1 - f));
        switch (i) {
            case 0: return {val, t, p0};
            case 1: return {q, val, p0};
            case 2: return {p0, val, t};
            case 3: return {p0, q, val};
            case 4: return {t, p0, val};
            default: return {val, p0, q};
        }
    };
    auto mix_set = [&](SDL_FPoint p) {
        if (mix_drag < 0 || mix_drag > 2) return;
        const SDL_FRect b = mix_bar(mix_drag);
        mix_hsv[mix_drag] = std::clamp((p.x - b.x) / b.w, 0.0f, 1.0f);
    };
    // The Extras list: what each line does, and whether this mechanic has it open.
    struct ExtraItem { int id; std::string label; };
    auto extras_items = [&]() {
        std::vector<ExtraItem> v;
        const gh::Mechanic* pm = mech();
        auto open = [&](gh::LookOption o) { return !pm || gh::look_open(*pm, o); };
        static const char* kTint[4] = {"None", "Light", "Medium", "Dark"};
        v.push_back({0, "Rims: Color"});
        if (open(gh::LookOption::rim_gold)) v.push_back({1, "Rims: Gold"});
        v.push_back({2, "Rims: Black"});
        v.push_back({3, "Rims: Bronze"});
        v.push_back({4, "Rims: Chrome"});
        v.push_back({5, "Rims: Stock"});
        v.push_back({6, std::string("Body Strips: ") + (car_look.strips ? "On" : "Off")});
        if (open(gh::LookOption::blackout)) v.push_back({7, std::string("Blackout: ") + (car_look.blackout ? "On" : "Off")});
        v.push_back({8, std::string("Tint: ") + kTint[std::clamp(car_look.tint, 0, 3)]});
        if (open(gh::LookOption::bay)) {
            v.push_back({9, "Engine Bay: Color"});
            v.push_back({10, "Engine Bay: Chrome"});
            v.push_back({11, "Engine Bay: Stock"});
        }
        if (open(gh::LookOption::underglow)) {
            v.push_back({12, "Underglow: Color"});
            v.push_back({13, "Underglow: Off"});
        }
        if (car_state && std::any_of(car_state->fitted().begin(), car_state->fitted().end(), [&](const gh::FittedPart& f) {
                const gh::PartDef* d = car_def.part(f.id);
                return d && (d->stripe == "wide" || d->stripe == "thin" || d->stripe == "double" || d->stripe == "portawall");
            })) {  // W4: only with whitewalls on
            v.push_back({14, "Whitewalls: Color"});
            v.push_back({15, "Whitewalls: White"});
        }
        if (std::any_of(car_def.interior.begin(), car_def.interior.end(), [&](const std::string& n) { return gh::interior_dyed(n, &car_def); })) {
            v.push_back({16, "Interior: Color"});  // L3: carpet, door panels, headliner and seats in the chosen color
            v.push_back({17, "Interior: Stock"});
        }
        return v;
    };
    auto extras_item_rect = [&](int n, int count) {
        const SDL_FRect b = style_btn_rect();
        const int rows = (count + 1) / 2;
        return SDL_FRect{tool_rect(0).x + float(n / rows) * 112, b.y - 3 - float(rows - n % rows) * 17, 110, 16};
    };
    auto apply_extra = [&](int id) {
        const int ci = slot_index(paint_slot);
        gh::CarLook& l = car_look;
        switch (id) {
            case 0: l.rim = ci; l.rim_special = 0; break;
            case 1: case 2: case 3: case 4: l.rim_special = id; break;
            case 5: l.rim = -1; l.rim_special = 0; break;
            case 6: l.strips = !l.strips; break;
            case 7: l.blackout = !l.blackout; break;
            case 8: l.tint = (l.tint + 1) % 4; break;
            case 9: l.bay = ci; l.bay_chrome = false; break;
            case 10: l.bay_chrome = true; break;
            case 11: l.bay = -1; l.bay_chrome = false; break;
            case 12: l.glow = ci; break;
            case 13: l.glow = -1; break;
            case 14: l.stripe = ci; break;
            case 15: l.stripe = -1; break;
            case 16: l.inside = ci; break;
            case 17: l.inside = -1; break;
            default: break;
        }
        if (gh::Mechanic* pm = mech()) gh::add_stat(*pm, "extras:" + std::to_string(id));
        save_mech();
        sounds.play(id == 8 || id == 6 || id == 7 ? ui.click_sound() : "sound/Sound16/air/spray.wav");
    };
    static const char* kToneNames[2] = {"Roof", "Lower"};
    static const char* kBikeToneNames[4] = {"Stripe", "Scallops", "Tank Top", "Frame"};
    // The finish list: the aged looks (painted into the texture), then the lit finishes (OwnedCar.finish = index - 3).
    static constexpr int kFinishes = 4 + gh::kFinishCount - 1;
    static const char* kFinishNames[kFinishes] = {"Gloss", "Worn", "Weathered", "Rusty", "Metallic", "Pearl", "Matte", "Metalflake",
                                                  "Candy", "Color-Shift", "Satin", "Chrome", "Brushed", "Frost", "Glow", "Prism", "Patina"};
    auto finish_shown = [&](int k) {  // on the list: opened by this mechanic (no mechanic signed in: all)
        if (k < 4) return true;
        const gh::Mechanic* pm = mech();
        return !pm || gh::finish_open(*pm, k - 3);
    };
    auto finish_menu_items = [&]() {
        std::vector<int> v;
        for (int k = 0; k < kFinishes; ++k) if (finish_shown(k)) v.push_back(k);
        return v;
    };
    auto finish_item_rect = [&](int n, int count) {  // two columns rising above the color slots
        const SDL_FRect f = finish_rect();
        const int rows = (count + 1) / 2;
        return SDL_FRect{f.x + float(n / rows) * 82, f.y - 48 - float(rows - n % rows) * 17, 80, 16};
    };
    auto in_picker = [&](SDL_FPoint p) {
        if (settings.updated() && in_rect(finish_rect(), p)) return true;
        if (settings.updated() && finish_menu) {
            const auto items = finish_menu_items();
            for (int n = 0; n < int(items.size()); ++n) if (in_rect(finish_item_rect(n, int(items.size())), p)) return true;
        }
        if (settings.updated()) {
            for (int sl = 0; sl < 3; ++sl) if (in_rect(slot_rect(sl), p)) return true;
            if (in_rect(mirror_rect(), p)) return true;
            if (styles_shown() && (in_rect(style_btn_rect(), p) || in_rect(tape_rect(), p) || in_rect(extras_rect(), p))) return true;
            if (mix_shown() && (in_rect(mix_rect(), p) || (mix_open && in_rect(mix_panel(), p)))) return true;
            if (layers_shown() && (in_rect(layers_rect(), p) || (layers_open && in_rect(layers_panel(), p)))) return true;
            for (int a = 0; a < 2; ++a) if (in_rect(extra_arrow_rect(a), p)) return true;
            if (styles_shown() && extras_menu) {
                const auto items = extras_items();
                for (int n = 0; n < int(items.size()); ++n) if (in_rect(extras_item_rect(n, int(items.size())), p)) return true;
            }
            if (styles_shown() && style_menu)
                for (int n = 0; n <= int(gh::PaintTex::Style::count); ++n) if (in_rect(style_item_rect(n), p)) return true;
            for (int k = 0; k < int(recent_colors.size()); ++k) if (in_rect(recent_rect(k), p)) return true;
        }
        for (int t = 0; t < tone_count() && settings.updated(); ++t) if (in_rect(tone_rect(t), p)) return true;
        for (int i = 0; i < 5; ++i) if (in_rect(brush_rect(i), p)) return true;
        for (int i : chart_colors()) if (in_rect(paint_swatch(i), p)) return true;
        return false;
    };
    auto paint_replay = [&]() {
        gh::PaintReplay r;
        r.model = &car;
        r.def = &car_def;
        r.fin = &fin_map;
        r.decal = [&](int id) -> std::optional<gh::Image> {
            const gh::DecalDef* d = gh::find_decal(decal_defs, id);
            return d ? pack.load_image(d->image) : std::nullopt;
        };
        return r;
    };
    auto record = [&](gh::PaintStep st) {  // a step just painted: kept in the layers (Enhanced)
        if (!settings.updated() || !layers.active()) return;
        st.taped = taped;
        layers.push(st, paint_replay());
    };
    // F3: the finish a spray or part fill lays with the chosen finish (Enhanced): -2 none (worn looks, or the car's
    // own finish on a car with no finish map), -1 back to the car's own (Gloss or the car's finish), else the finish id.
    auto brush_finish = [&]() {
        if (!settings.updated() || (paint_finish >= 1 && paint_finish <= 3)) return -2;
        const int sel = paint_finish >= 4 ? paint_finish - 3 : 0;  // Gloss sprays put back the car's own finish
        if (sel == 0 || sel == car_finish) return fin_map.img.rgba.empty() ? -2 : -1;
        return sel;
    };
    // A puff of paint where the pointer is on a painted panel.
    auto spray_at = [&](SDL_FPoint p) {
        if (!car_state || !in_view3d(p)) return false;
        const SDL_Rect& v = ui.current().view3d;
        float nx = (p.x - float(v.x)) / float(v.w) * 2 - 1, ny = 1 - (p.y - float(v.y)) / float(v.h) * 2;
        float uv[2] = {0, 0};
        int hit = gh::pick_part(car, car_place, cam, view_aspect(v), nx, ny, [&](const gh::DrawPart& dp) {
            if (dp.photo_model && !show_photo_model) return false;
            return std::find(car_hidden.begin(), car_hidden.end(), dp.node) == car_hidden.end();
        }, uv);
        if (hit < 0 || !car.parts[size_t(hit)].paint) return false;  // only the painted panels take paint
        const gh::Rgb c = active_rgb();
        const int bf = brush_finish();  // F3: the finish this stroke lays (-2 none)
        if (bf > 0 && !stroke_paid) {   // a special finish on part of the car: a quarter of a respray, per stroke
            gh::Mechanic* pm = mech();
            const int cost = pm && !pm->sandbox ? (gh::finish_cost(bf, gh::paint_booth_in_game() && gh::has_paint_booth(*pm)) + 3) / 4 : 0;
            if (cost > 0 && pm->cash < float(cost)) {
                dlg = gh::Dialog::message(gh::Dialog::Style::game, "Body Paint",
                                          std::string(kFinishNames[bf + 3]) + " on a panel costs $" + std::to_string(cost) +
                                              ". You don't have enough cash.");
                return false;
            }
            if (cost > 0) pm->cash -= float(cost);
            if (pm) gh::add_stat(*pm, "finish:" + std::to_string(bf));
            stroke_paid = true;
        }
        const gh::Image before = taped.empty() ? gh::Image{} : paint_tex.img;
        const gh::Image fin_before = taped.empty() || bf < -1 ? gh::Image{} : fin_map.img;
        static const float radius[3] = {3, 6, 10};
        if (brush <= 2) paint_tex.spray(uv[0], uv[1], radius[brush], c);
        else paint_tex.fill_part(car, car.parts[size_t(hit)], c);
        if (bf > -2) {
            if (brush <= 2) fin_map.spray(uv[0], uv[1], radius[brush], bf);
            else fin_map.fill_part(car, car.parts[size_t(hit)], bf);
        }
        std::vector<std::array<float, 3>> dabs;
        std::vector<std::string> nodes;
        if (brush <= 2) dabs.push_back({uv[0], uv[1], radius[brush]});
        else nodes.push_back(car.parts[size_t(hit)].node);
        if (mirror_brush && settings.updated()) {  // the same spot on the other side (the car is mirrored across z)
            gh::Vec3 hp;
            gh::pick_part(car, car_place, cam, view_aspect(v), nx, ny, [&](const gh::DrawPart& dp) {
                if (dp.photo_model && !show_photo_model) return false;
                return std::find(car_hidden.begin(), car_hidden.end(), dp.node) == car_hidden.end();
            }, nullptr, &hp);
            float zc = 0, zlo = 1e30f, zhi = -1e30f;
            for (const auto& dp : car.parts)
                if (dp.paint)
                    for (uint32_t i = dp.first; i < dp.first + dp.count && i < car.vertices.size(); ++i) {
                        zlo = std::min(zlo, car.vertices[i].pos[2]);
                        zhi = std::max(zhi, car.vertices[i].pos[2]);
                    }
            if (zlo <= zhi) zc = (zlo + zhi) * 0.5f;
            if (std::fabs(hp.z - zc) > 2.0f) {  // not on the center line already
                float uv2[2] = {0, 0};
                const int h2 = gh::nearest_uv(car, {hp.x, hp.y, 2 * zc - hp.z}, [&](const gh::DrawPart& dp) {
                    return dp.paint && std::find(car_hidden.begin(), car_hidden.end(), dp.node) == car_hidden.end();
                }, uv2);
                if (h2 >= 0) {
                    if (brush <= 2) paint_tex.spray(uv2[0], uv2[1], radius[brush], c);
                    else paint_tex.fill_part(car, car.parts[size_t(h2)], c);
                    if (bf > -2 && brush <= 2) fin_map.spray(uv2[0], uv2[1], radius[brush], bf);
                    else if (bf > -2) fin_map.fill_part(car, car.parts[size_t(h2)], bf);
                    if (brush <= 2) dabs.push_back({uv2[0], uv2[1], radius[brush]});
                    else nodes.push_back(car.parts[size_t(h2)].node);
                }
            }
        }
        if (!taped.empty()) paint_tex.keep_taped(before, car, taped);
        if (!taped.empty() && bf > -2) fin_map.keep_taped(fin_before, car, taped);
        if (settings.updated() && layers.active()) {  // one held stroke is one step
            bool extended = false;
            if (!stroke_fresh && !layers.steps.empty() && layers.steps.back().c1 == c && layers.steps.back().taped == taped &&
                layers.steps.back().finish == bf) {
                gh::PaintStep& last = layers.steps.back();
                if (brush <= 2 && last.kind == gh::PaintStep::Kind::spray) { last.dabs.insert(last.dabs.end(), dabs.begin(), dabs.end()); extended = true; }
                if (brush > 2 && last.kind == gh::PaintStep::Kind::parts && last.node_colors.empty()) {
                    for (const auto& n : nodes)
                        if (std::find(last.nodes.begin(), last.nodes.end(), n) == last.nodes.end()) last.nodes.push_back(n);
                    extended = true;
                }
            }
            if (!extended) {
                gh::PaintStep st;
                st.kind = brush <= 2 ? gh::PaintStep::Kind::spray : gh::PaintStep::Kind::parts;
                st.c1 = c;
                st.dabs = dabs;
                st.nodes = nodes;
                st.finish = bf;
                record(st);
            }
            stroke_fresh = false;
        }
        paint_refresh();
        return true;
    };
    // Masking tape: a click on a painted panel tapes it (or takes the tape off).
    auto tape_at = [&](SDL_FPoint p) {
        if (!car_state || !in_view3d(p)) return false;
        const SDL_Rect& v = ui.current().view3d;
        float nx = (p.x - float(v.x)) / float(v.w) * 2 - 1, ny = 1 - (p.y - float(v.y)) / float(v.h) * 2;
        int hit = gh::pick_part(car, car_place, cam, view_aspect(v), nx, ny, [&](const gh::DrawPart& dp) {
            if (dp.photo_model && !show_photo_model) return false;
            return std::find(car_hidden.begin(), car_hidden.end(), dp.node) == car_hidden.end();
        }, nullptr);
        if (hit < 0 || !car.parts[size_t(hit)].paint) return false;
        const std::string& node = car.parts[size_t(hit)].node;
        auto it = std::find(taped.begin(), taped.end(), node);
        if (it != taped.end()) taped.erase(it);
        else taped.push_back(node);
        sounds.play(ui.click_sound());
        return true;
    };
    // A paint style over the whole car in the three slot colors, worked out from the car's zones and stripe guide.
    auto apply_style = [&](int s) {
        if (!car_state || paint_colors.empty()) return;
        gh::PaintTex::StyleGuide g;
        g.zones = &car_def.paint_zones;
        g.roof = &car_def.roof;
        g.has_centre = car_def.has_stripe_centre; g.centre_z = car_def.stripe_centre_z;
        g.has_line = car_def.has_body_line; g.line_y = car_def.body_line_y;
        auto col = [&](int sl) { return paint_colors[size_t(slot_index(sl)) % paint_colors.size()]; };
        const gh::Image before = taped.empty() ? gh::Image{} : paint_tex.img;
        if (paint_tex.img.rgba.empty()) paint_reset();
        if (s == int(gh::PaintTex::Style::count)) {  // Donor Panels: two or three panels off other cars, in primer or another color
            std::vector<size_t> panels;
            for (size_t k = 0; k < car.parts.size(); ++k)
                if (car.parts[k].paint && car.parts[k].count >= 24 &&
                    std::find(car_hidden.begin(), car_hidden.end(), car.parts[k].node) == car_hidden.end() &&
                    std::find(taped.begin(), taped.end(), car.parts[k].node) == taped.end())
                    panels.push_back(k);
            static const gh::Rgb kPrimers[3] = {{0.56f, 0.56f, 0.53f}, {0.52f, 0.24f, 0.18f}, {0.20f, 0.20f, 0.21f}};
            const int want = std::min(int(panels.size()), 2 + int(SDL_rand(2)));
            gh::PaintStep donor;
            donor.kind = gh::PaintStep::Kind::parts;
            for (int k = 0; k < want; ++k) {
                const size_t pick = size_t(SDL_rand(int(panels.size())));
                const size_t part = panels[pick];
                panels.erase(panels.begin() + long(pick));
                const int roll = int(SDL_rand(4));
                gh::Rgb c = roll < 3 ? kPrimers[roll] : paint_colors[size_t(SDL_rand(int(std::min(paint_colors.size(), gh::kChartColors))))];
                if (roll == 3) for (float& ch : c) ch *= 0.85f;  // a little faded
                const std::string node = car.parts[part].node;
                for (const auto& dp : car.parts) if (dp.node == node) paint_tex.fill_part(car, dp, c);
                donor.nodes.push_back(node);
                donor.node_colors.push_back(c);
            }
            if (!taped.empty()) paint_tex.keep_taped(before, car, taped);
            if (!donor.nodes.empty()) { donor.c1 = donor.node_colors[0]; record(donor); }
        } else {
            paint_tex.style(car, gh::PaintTex::Style(s), col(0), col(1), col(2), g);
            if (!taped.empty()) paint_tex.keep_taped(before, car, taped);
            gh::PaintStep st;
            st.kind = gh::PaintStep::Kind::style;
            st.i = s;
            st.c1 = col(0); st.c2 = col(1); st.c3 = col(2);
            st.has_centre = g.has_centre; st.centre_z = g.centre_z;
            st.has_line = g.has_line; st.line_y = g.line_y;
            record(st);
        }
        paint_refresh();
        save_paint();
        car_style = s == int(gh::PaintTex::Style::count) ? "Donor Panels" : gh::PaintTex::style_name(gh::PaintTex::Style(s));
        if (gh::Mechanic* pm = mech()) {
            if (s < int(gh::PaintTex::Style::count)) pm->job_style = s;
            gh::add_stat(*pm, "paint_styles");
            gh::add_stat(*pm, s == int(gh::PaintTex::Style::count) ? std::string("style:Donor Panels")
                                                                   : std::string("style:") + gh::PaintTex::style_name(gh::PaintTex::Style(s)));
        }
        save_mech();
        sounds.play("sound/Sound16/air/spray.wav");
    };
    // Decals in the workshop: the Decals button under Body Paint opens the browser (choose a sticker, then
    // turn / flip it), then a click on a painted panel sticks it on and uses up one copy.
    int decal_mode = 0;  // 0 off, 1 choosing, 2 turning and flipping, 3 placing on the car
    int decal_pick = -1, decal_turns = 0, decal_scroll = 0;
    bool decal_flip_h = false, decal_flip_v = false;
    const SDL_FPoint db{120, 90};  // the browser box (400x300) on screen
    auto decals_button = [&]() {
        const SDL_Rect& v = ui.current().view3d;
        return SDL_FRect{float(v.x) + 4, float(v.y + v.h) - 24, 80, 20};
    };
    auto db_rect = [&](float x, float y, float w, float h) { return SDL_FRect{db.x + x, db.y + y, w, h}; };
    const int kDecalRows = 5;
    auto decal_row_rect = [&](int r) { return db_rect(12, 52 + float(r) * 40, 352, 38); };
    // Answers a click while the browser is open or a decal is being placed; true when it was used.
    auto decal_click = [&](SDL_FPoint p) {
        gh::Mechanic* m = mech();
        if (decal_mode == 0 || !m) return false;
        if (decal_mode == 1) {
            int n = int(m->decals.size());
            for (int r = 0; r < kDecalRows; ++r)
                if (r + decal_scroll < n && in_rect(decal_row_rect(r), p)) {
                    decal_pick = m->decals[size_t(r + decal_scroll)].id;
                    decal_turns = 0; decal_flip_h = decal_flip_v = false;
                    decal_mode = 2;
                    sounds.play(ui.click_sound());
                    return true;
                }
            if (in_rect(db_rect(367, 50, 20, 30), p)) decal_scroll = std::max(0, decal_scroll - 1);
            else if (in_rect(db_rect(367, 215, 20, 32), p)) decal_scroll = std::clamp(decal_scroll + 1, 0, std::max(0, n - kDecalRows));
            else if (in_rect(db_rect(302, 262, 86, 32), p)) decal_mode = 0;
            return true;
        }
        if (decal_mode == 2) {
            if (in_rect(db_rect(62, 65, 46, 38), p)) decal_turns = (decal_turns + 3) % 4;       // TURN left
            else if (in_rect(db_rect(190, 65, 46, 38), p)) decal_turns = (decal_turns + 1) % 4;  // TURN right
            else if (in_rect(db_rect(60, 155, 24, 62), p)) decal_flip_v = !decal_flip_v;         // FLIP up/down
            else if (in_rect(db_rect(85, 220, 62, 24), p)) decal_flip_h = !decal_flip_h;         // FLIP left/right
            else if (in_rect(db_rect(196, 262, 86, 32), p)) decal_mode = 3;                      // DONE
            else if (in_rect(db_rect(302, 262, 86, 32), p)) decal_mode = 0;                      // CANCEL
            else return true;
            sounds.play(ui.click_sound());
            return true;
        }
        // Placing.
        if (!in_view3d(p)) { decal_mode = 0; return false; }
        const gh::DecalDef* d = gh::find_decal(decal_defs, decal_pick);
        auto img = d ? pack.load_image(d->image) : std::nullopt;
        if (!img || !car_state) { decal_mode = 0; return true; }
        const SDL_Rect& v = ui.current().view3d;
        float nx = (p.x - float(v.x)) / float(v.w) * 2 - 1, ny = 1 - (p.y - float(v.y)) / float(v.h) * 2;
        float uv[2] = {0, 0};
        int hit = gh::pick_part(car, car_place, cam, view_aspect(v), nx, ny, [&](const gh::DrawPart& dp) {
            if (dp.photo_model && !show_photo_model) return false;
            return std::find(car_hidden.begin(), car_hidden.end(), dp.node) == car_hidden.end();
        }, uv);
        if (hit < 0 || !car.parts[size_t(hit)].paint) return true;  // only painted panels take a sticker
        if (settings.updated() && !gh::decal_spot_ok(car_def, car.parts[size_t(hit)].node)) {  // A7: not a decal spot
            sounds.play("sound/Sound16/air/air7.wav");
            return true;
        }
        static const float scale[5] = {0.5f, 0.75f, 1.0f, 1.0f, 1.0f};
        gh::Rgb tint = active_rgb();
        // Bikes: smaller stickers (a tank is a third of a door) that stay on the panel they were put on.
        const bool bike = is_bike();
        const std::vector<uint8_t> mask = bike ? paint_tex.part_mask(car, car.parts[size_t(hit)].node) : std::vector<uint8_t>();
        paint_tex.stamp(uv[0], uv[1], *img, scale[std::clamp(brush, 0, 4)] * (bike ? 0.6f : 1.0f), decal_turns, decal_flip_h,
                        decal_flip_v, d->recolor ? &tint : nullptr, bike ? &mask : nullptr);
        {
            gh::PaintStep st;
            st.kind = gh::PaintStep::Kind::stamp;
            st.i = decal_pick;
            st.u = uv[0]; st.v = uv[1];
            st.scale = scale[std::clamp(brush, 0, 4)] * (bike ? 0.6f : 1.0f);
            st.turns = decal_turns; st.flip_h = decal_flip_h; st.flip_v = decal_flip_v;
            st.tinted = d->recolor;
            st.c1 = tint;
            if (bike) st.mask_node = car.parts[size_t(hit)].node;
            gh::PaintStep keep = st;
            if (settings.updated() && layers.active()) { keep.taped.clear(); layers.push(keep, paint_replay()); }  // tape doesn't stop a sticker
        }
        paint_refresh();
        gh::use_decal(m->decals, decal_pick);
        gh::add_stat(*m, "decal:" + std::to_string(decal_pick));
        if (m->job >= 0) {  // which part it went on, for decal extras
            int part = -1;
            for (const auto& pd : car_def.parts) if (pd.mesh == car.parts[size_t(hit)].node) { part = pd.id; break; }
            m->job_decals.push_back({decal_pick, part});
        }
        sounds.play("sound/Sound16/misc/zipper5.wav");
        save_paint();
        save_mech();
        decal_mode = 0;
        return true;
    };
    // Upscaled or original art (F4 and the settings panel).
    auto apply_art = [&] {
        draw.set_upscaled(settings.upscaled_art());
        gh::set_remodel_pack(settings.updated() ? &custom_pack : nullptr);
        gh::set_overlay_pack(settings.updated() ? &custom_pack : nullptr);
        gh::set_enhanced_3d(settings.updated());
        gh::PaintTex::set_size(settings.updated() ? 1024 : gh::PaintTex::kSize);
        paint_tex.fit();
        paint_refresh();
        const bool kit_changed = gh::parts_kit() != settings.updated();
        if (kit_changed && car_is_workshop && mech()) save_mech();  // with the part list it was shown with
        gh::set_parts_kit(settings.updated());
        apply_holidays();
        if (r3d.ok()) {
            std::string s = scene_name;
            scene_name = "-";
            set_scene(s);
            if (kit_changed && car_is_workshop && mech()) {  // the parts kit came or went: reload the car from the save
                give_kit();
                show_mech_car();
            } else if (!car_list.empty()) {
                load_car(car_list[car_index], false);
                if (kit_changed && car_state && !car_def.folder.empty()) {  // other screens: same parts, new list
                    std::vector<gh::FittedPart> keep = car_state->fitted();
                    std::string err;
                    if (gh::load_cardef(pack_for(car_def.folder), car_def.folder, car_def, err)) {
                        car_state = std::make_unique<gh::Auto>(car_def);
                        car_state->set_fitted(keep);
                        refresh_hidden();
                    }
                }
            }
            lot_models.clear(); yard_draws.clear(); ty_draws.clear(); store_draws.clear(); store_draw_key.clear(); store_room_gpu.reset();
            if (ui.current_name() == "carlot" && mech()) lot_build_extra(mech()->lot_cars());
        }
        SDL_Log("art: %s", settings.art.c_str());
    };
    auto menu_look = [&] {
        const std::string& sc = ui.current_name();
        return sc == "signin" || sc == "credits" ? gh::GameMenu::Look::signin : gh::GameMenu::Look::game;
    };
    // Garage Records for the Esc menu (Enhanced, a mechanic signed in): stats and the mechanic's photos.
    auto records_refresh = [&]() {
        gh::Mechanic* m = mech();
        if (!settings.updated() || !m) { menu.set_records({}, false); return; }
        gh::GameMenu::Records r;
        r.photos = gh::list_photos(gh::photo_dir(userdir, m->name));
        r.stats = gh::stat_lines(*m, r.photos.size());
        if (!settings.updated())  // Original: no ranks past the five skill levels, no shop rank
            r.stats.erase(std::remove_if(r.stats.begin(), r.stats.end(), [](const auto& l) { return l.first == "Rank" || l.first == "Shop" || l.first == "Specialties"; }), r.stats.end());
        for (const auto& b : gh::badges()) {
            gh::GameMenu::Records::BadgeRow row;
            row.earned = gh::badge_earned(*m, b.id);
            const bool hidden = b.secret && !row.earned;
            row.name = hidden ? "???" : b.name;
            row.goal = hidden ? std::string() : std::string(b.goal);
            row.date = gh::badge_date(*m, b.id);
            row.image = std::string("gfx/badges/") + (hidden ? "secret" : std::string(b.id) + (row.earned ? "" : "_off")) + ".png";
            r.badges.push_back(std::move(row));
        }
        const auto sheets = gh::econ::sheets(*m);  // economy B3: the weekly In and Out
        for (size_t i = 0; i < sheets.size(); ++i) {
            const auto& sh = sheets[i];
            gh::GameMenu::Records::MoneyWeek w;
            w.title = "Week " + std::to_string(sh.week) + (i == 0 ? " (this week)" : "");
            for (const auto& [k, v] : sh.in) w.in.push_back({k, gh::econ::dollars(v)});
            for (const auto& [k, v] : sh.out) w.out.push_back({k, gh::econ::dollars(-v)});
            w.net = (sh.net >= 0 ? "+" : "") + gh::econ::dollars(sh.net);
            r.money.push_back(std::move(w));
        }
        if (const auto sc = gh::secret_count(*m); sc.total > 0) r.secrets = std::to_string(sc.found) + " of " + std::to_string(sc.total) + " secrets";
        const std::string worn = gh::title_on_show(*m);
        for (auto it = m->titles.rbegin(); it != m->titles.rend(); ++it) {  // newest first
            const gh::TitleInfo ti = gh::title_info(*m, *it);
            gh::GameMenu::Records::TitleRow row;
            row.name = ti.name; row.how = ti.how; row.date = ti.date; row.note = ti.note;
            row.rare = ti.rare; row.secret = ti.secret; row.shown = *it == worn;
            r.titles.push_back(std::move(row));
        }
        menu.set_records(std::move(r), true);
    };
    // What the Esc menu or the settings panel did.
    auto menu_result = [&](const std::string& r) {
        if (r.empty()) return;
        if (r == "quit") { running = false; return; }
        if (r == "manual") { open_manual(); return; }
        if (r == "keypicture") {
            keypic.open(!settings.updated(), gh::keypic_tab_for_screen(ui.current_name(), photo_mode));
            sounds.play(ui.click_sound());
            return;
        }
        if (r == "game" && menu.take_manual_request()) open_manual();  // the first-launch tick (Enhanced was picked)
        if (r == "resume" || r == "back") { sounds.play(menu.open() ? ui.click_sound() : "sound/Sound16/dialog/dialog9.wav"); return; }
        if (r == "settings") { menu_sizes(); sounds.play(ui.click_sound()); return; }
        if (r == "changes" || r == "scroll") { sounds.play(ui.click_sound()); return; }
        if (r.rfind("title:", 0) == 0) {  // Garage Records Titles: wear this one ("" = the best earned again)
            if (gh::Mechanic* m = mech()) {
                m->shown_title = r.substr(6);
                if (!active_roster().save(*m)) SDL_Log("save: %s", active_roster().error().c_str());
                records_refresh();
            }
            sounds.play(ui.click_sound());
            return;
        }
        if (r == "folder") {  // Saves page: open this mechanic's save folder in the file manager (gap check P4)
            if (!mech()) return;
            std::error_code fec;
            auto dir = gh::u8path(mech_dir) / "saves" / std::to_string(mech()->slot);
            std::filesystem::create_directories(dir, fec);
            dir = std::filesystem::absolute(dir, fec);
            std::string p = gh::u8str(dir);
            for (char& ch : p) if (ch == '\\') ch = '/';
            if (!p.empty() && p[0] != '/') p = "/" + p;  // Windows: file:///C:/...
            if (!SDL_OpenURL(("file://" + p).c_str())) SDL_Log("open save folder: %s", SDL_GetError());
            return;
        }
        if ((r.rfind("save:", 0) == 0 || r.rfind("load:", 0) == 0) && mech()) {  // the Saves page
            const int row = mech()->slot;
            const std::string id = r.substr(5);
            if (r[0] == 's') {
                save_mech();
                if (!gh::save_copy(mech_dir, row, id, gh::save_time_now())) SDL_Log("save to %s failed", id.c_str());
                menu.set_saves(gh::list_saves(mech_dir, row));
                sounds.play("sound/Sound16/klunk/klunk13.wav");
                return;
            }
            if (shop.ratchet_on() && car_state) { shop.cancel_ratchet(*car_state); ratchet_done(); }
            if (!gh::load_copy(mech_dir, row, id)) { SDL_Log("load of %s failed", id.c_str()); return; }
            menu.close();
            photo_mode = false;
            roster.load();
            sign_in(row);
            sounds.play("sound/Sound16/dialog/dialog9.wav");
            SDL_Log("loaded %s", id.c_str());
            return;
        }
        if (r == "size") {
            if (!settings.fullscreen) {
                SDL_SetWindowSize(win, settings.width, settings.height);
                SDL_SetWindowPosition(win, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
            }
        } else if (r == "screen") {
            SDL_SetWindowFullscreen(win, settings.fullscreen);
        } else if (r == "scale") {
            gh::parse_scale_mode(settings.scale, mode);
            draw.set_scale_mode(mode);
        } else if (r == "vsync") {
            SDL_SetRenderVSync(ren, settings.vsync ? 1 : 0);
        } else if (r == "sound" || r == "music") {
            sounds.set_volumes(float(settings.sound_volume) / 100.0f, float(settings.music_volume) / 100.0f);
        } else if (r == "art" || r == "game") {
            apply_art();
            sounds.set_improved(settings.updated());
        } else if (r == "reset") {  // a settings tab back to its defaults: put every one of them into effect
            gh::parse_scale_mode(settings.scale, mode);
            draw.set_scale_mode(mode);
            SDL_SetRenderVSync(ren, settings.vsync ? 1 : 0);
            sounds.set_volumes(float(settings.sound_volume) / 100.0f, float(settings.music_volume) / 100.0f);
            apply_art();
        }
        sounds.play(ui.click_sound());  // after a volume change, at the new volume
        save_settings();
    };
    auto press = [&](SDL_FPoint p) {
        if (SDL_GetTicks() < splash_until) { splash_until = 0; return; }  // a click ends the loading screen
        if (job_showcase_until) return;  // the finished car is on show
        if (recap_roll.is_open()) { if (recap_roll.can_skip(SDL_GetTicks())) recap_roll.close(); return; }  // a click ends the recap
        if (keypic.is_open()) return;  // its clicks land on release
        if (manual.is_open()) { manual.mouse_down(p.x, p.y); return; }
        if (menu.open()) { menu.mouse_down(p.x, p.y); return; }
        if (dlg.open()) { dlg.mouse_down(p.x, p.y); return; }
        if (shop.ratchet_on()) return;  // the Air Ratchet holds the mouse until its bolts are done
        if (drag_held && drag_row >= 0) { drag_drop = true; return; }  // Drag Lock: this click puts the part down
        if (editor.picker_open && ui.current_name() == "editor") return;  // the Open Car list takes the click on release
        if (modeler.picker_open && ui.current_name() == "modeler") return;
        if (lot_list_open && ui.current_name() == "carlot") return;  // the Lot List takes the click on release
        if (haul_map_open) return;  // the road map closes on release
        if (plan_open) { plan_press(p); return; }  // the StoreRoom floor plan
        if (stock_open) return;  // the StoreRoom stock sheet takes the click on release
        if (store_walk_click(p)) return;  // the StoreRoom walk-in view
        if (ui.current_name() == "modeler" && in_view3d(p)) {  // grab a point handle of the chosen piece
            if (int h = modeler_handle_at(p); h >= 0) {
                modeler.commit_typing();
                modeler.active_handle = h;
                modeler.begin_drag();
                modeler_drag = h;
                modeler_drag_last = p;
                return;
            }
        }
        if (dyno_card) {  // a click anywhere puts the dyno sheet away
            dyno_card = false;
            sounds.play(ui.click_sound());
            return;
        }
        if (dyno_start && ui.current_name() == "workshop") return;  // strapped down until the run is over
        if (dyno_shown() && in_rect(dyno_rect(), p)) {
            start_dyno();
            return;
        }
        if (dyno_shown() && dyno_bay_on && in_rect(dyno_back_rect(), p)) {
            leave_dyno_bay();
            sounds.play(ui.click_sound());
            shop.status.clear();
            return;
        }
        if (dyno_shown() && dyno_actions().can_pin && in_rect(dyno_pin_rect(), p)) {
            toggle_dyno_pin();
            sounds.play(ui.click_sound());
            return;
        }
        if (bin_foldable() && in_rect(bin_open ? bin_fold_rect : bin_unfold_rect, p)) {
            bin_open = !bin_open;
            bin_fold_click = true;
            sounds.play(bin_open ? "sound/Sound16/dialog/dialog8.wav" : ui.click_sound());
            return;
        }
        if (ui.current_name() == "workshop" && car_state && in_rect(sort_rect, p) && !shop.bin.empty() && !bin_folded()) {
            const char* by = shop.sort_bin(*car_state, bin_sort);
            bin_sort = (bin_sort + 1) % gh::Workshop::kSortModes;
            bin_sel.clear();
            shop.status = std::string("Parts Bin sorted by ") + by;
            sounds.play(ui.click_sound());
            save_mech();
            return;
        }
        if ((SDL_GetModState() & SDL_KMOD_CTRL) && bin_row_at(p) >= 0) {  // pick or unpick one of several
            const int i = shop.bin_scroll + bin_row_at(p);
            if (shop.bin.size() != bin_sel_size) bin_sel.clear();
            bin_sel_size = shop.bin.size();
            auto it = std::find(bin_sel.begin(), bin_sel.end(), i);
            if (it != bin_sel.end()) bin_sel.erase(it);
            else bin_sel.push_back(i);
            sounds.play(ui.click_sound());
            return;
        }
        ui.mouse_down(p.x, p.y);
        drag_row = bin_row_at(p);
        drag_from = p;
        if (mix_open && mix_shown() && paint_picker && ui.current_name() == "workshop")
            for (int r = 0; r < 3; ++r)
                if (in_rect(mix_bar(r), p)) { mix_drag = r; mix_set(p); return; }
        if (decal_mode == 0 && paint_picker && tape_mode && settings.updated() && ui.current_name() == "workshop" && in_view3d(p) &&
            !in_picker(p) && !in_rect(decals_button(), p) && tape_at(p))
            return;
        stroke_fresh = true;
        stroke_paid = false;
        if (decal_mode == 0 && paint_picker && brush != 4 && !(tape_mode && settings.updated()) && ui.current_name() == "workshop" &&
            in_view3d(p) && !in_picker(p) && !in_rect(decals_button(), p) && spray_at(p)) {
            spraying = true;
            sounds.loop("sound/Sound16/air/spray.wav");  // hisses for as long as the button is held (0x416f10)
        }
    };
    auto release = [&](SDL_FPoint p) {
        if (job_showcase_until) return;
        if (plan_open) { plan_release(p); ui.mouse_up(-10000, -10000); return; }
        if (walk_in_view(p) && !stock_open) { ui.mouse_up(-10000, -10000); return; }
        if (mix_drag >= 0) { mix_set(p); mix_drag = -1; ui.mouse_up(-10000, -10000); return; }
        if (bin_fold_click) { bin_fold_click = false; ui.mouse_up(-10000, -10000); return; }
        if (modeler_drag >= 0) {  // a handle drag ends; the piece stays chosen
            modeler_drag_to(p);
            modeler.end_drag();
            modeler_drag = -1;
            return;
        }
        if (keypic.is_open()) {
            const std::string r = keypic.click(p.x, p.y, float(draw.layout.width()), settings);
            if (r == "save") keypic_save = true;
            if (r == "bound") save_settings();
            if (!r.empty()) sounds.play(ui.click_sound());
            return;
        }
        if (manual.is_open()) { manual_result(manual.mouse_up(p.x, p.y)); return; }
        if (menu.open()) { menu_result(menu.mouse_up(p.x, p.y, settings)); return; }
        if (dlg.open()) { dialog_answer(dlg.mouse_up(p.x, p.y)); return; }
        if (stock_open) {  // the StoreRoom stock sheet (pop-up coordinates: centered like the boxes)
            ui.mouse_up(-1, -1);
            const gh::StockHit h = gh::stock_at(int(stock_rows.size()), stock_scroll, p.x, p.y, int(stock_projects.size()));
            if (h.btn >= 0) { stock_button(gh::StockBtn(h.btn)); return; }
            if (h.tab >= 0) { stock_tab = h.tab; stock_scroll = 0; stock_pick = -1; wish_pick = -1; stock_build(); sounds.play(ui.click_sound()); return; }
            if (h.project >= 0) {
                const int id = stock_projects[size_t(h.project)].car_id;
                stock_project = stock_project == id ? -1 : id;
                stock_scroll = 0;
                stock_pick = -1;
                stock_build();
                sounds.play(ui.click_sound());
                return;
            }
            if (h.row >= 0) {
                (stock_tab == int(gh::StockTab::wish) ? wish_pick : stock_pick) = int(stock_rows[size_t(h.row)].index);
                stock_msg.clear();
                sounds.play(ui.click_sound());
                return;
            }
            if (h.row == gh::kStockOutside) stock_open = false;
            return;
        }
        if (haul_map_open) { haul_map_open = false; ui.mouse_up(-1, -1); sounds.play(ui.click_sound()); return; }
        if (plans_click(p.x, p.y)) { ui.mouse_up(-1, -1); return; }
        if (bay_plate_click(p.x, p.y)) { ui.mouse_up(-1, -1); return; }
        if (lot_list_open && ui.current_name() == "carlot") {
            const int k = gh::lot_list_at(int(lot_rows.size()), lot_list_scroll, p.x, p.y);
            if (k == -3) {  // the bigger lot: four more spaces in the second row
                gh::Mechanic* m = mech();
                const int price = m && settings.lot_updated() ? gh::lot_space_price(m->lot_spaces) : 0;
                if (price <= 0) return;
                lot_list_open = false;
                ui.mouse_up(-1, -1);
                sounds.play(ui.click_sound());
                if (m->cash < float(price))
                    show(gh::Dialog::message(gh::Dialog::Style::game, "Car Lot", "Four more spaces cost $" + money(float(price)) + ". You don't have enough cash."));
                else
                    show(gh::Dialog::confirm(gh::Dialog::Style::game, "Car Lot", "Buy four more parking spaces for $" + money(float(price)) + "?", "lotspaces"));
                return;
            }
            if (k == -1) return;
            lot_list_open = false;
            ui.mouse_up(-1, -1);
            if (k >= 0) act("lot_car:" + std::to_string(k));
            else sounds.play(ui.click_sound());
            return;
        }
        if (ui.current_name() == "modeler") {
            if (modeler.picker_open) {
                int i = modeler.picker_at(p.x, p.y);
                if (i == -2) { modeler.picker_open = false; sounds.play(ui.click_sound()); }
                else if (i == -3 && modeler.pick == gh::ModelCreator::Pick::vehicles) modeler_fit_go();
                else if (i >= 0 && modeler.pick == gh::ModelCreator::Pick::vehicles) {  // tick or untick
                    if (size_t(i) < modeler.picker_ticked.size()) modeler.picker_ticked[size_t(i)] = !modeler.picker_ticked[size_t(i)];
                    sounds.play(ui.click_sound());
                }
                else if (i >= 0 && modeler.pick_row(i)) sounds.play(ui.click_sound());  // pictures on pieces
                else if (i >= 0 && modeler.pick == gh::ModelCreator::Pick::tools) {
                    sounds.play(ui.click_sound());
                    modeler.picker_open = false;
                    if (size_t(i) < modeler.tool_ids.size()) {
                        const std::string a = modeler.run_tool(modeler.tool_ids[size_t(i)]);
                        if (a == "relist" || a == "relist_top") {  // a part setting changed: see it
                            modeler.list_tools(true);
                            if (a == "relist_top") modeler.picker_scroll = 0;
                        }
                        else if (a == "make_car") act("model_car");  // Remake fresh
                        else if (a == "paint_preview") {  // M5: made, then previewed in the Car Editor
                            act("model_car");
                            if (ui.current_name() == "editor" && editor.has_car()) act("editortool:paintpreview");
                        }
                        else if (!a.empty()) act("modeltool:" + a);
                    }
                }
                else if (i >= 0 && modeler.pick == gh::ModelCreator::Pick::check) {  // go to the piece
                    sounds.play(ui.click_sound());
                    if (size_t(i) < modeler.check_pieces.size() && modeler.check_pieces[size_t(i)] >= 0) {
                        modeler.picker_open = false;
                        modeler.select(modeler.check_pieces[size_t(i)]);
                    }
                }
                else if (i >= 0 && modeler.pick == gh::ModelCreator::Pick::backups) {
                    sounds.play(ui.click_sound());
                    modeler.picker_open = false;
                    act("modelbackup:" + std::to_string(i));
                }
                else if (i >= 0 && modeler.pick == gh::ModelCreator::Pick::engines) {
                    modeler.picker_open = false;
                    if (size_t(i) < modeler.engine_rows.size()) {
                        modeler.set_engine(modeler.engine_rows[size_t(i)]);
                        const std::string snd = modeler.doc.engine.empty() ? std::string()
                            : gh::engine_start_sound(pack, modeler.doc.engine, gh::EngineStart::runs, 3, unsigned(SDL_rand(1 << 20)));
                        sounds.play(!snd.empty() ? snd : "sound/Sound16/misc/carstart.wav");  // a taste of it
                    }
                }
                else if (i >= 0 && modeler.pick == gh::ModelCreator::Pick::ghosts) {
                    sounds.play(ui.click_sound());
                    modeler.picker_open = false;
                    act("modelghost:" + std::to_string(i));
                }
                else if (i >= 0 && modeler.pick == gh::ModelCreator::Pick::library) {
                    sounds.play(ui.click_sound());
                    modeler.picker_open = false;
                    if (modeler.dirty())
                        dlg = gh::Dialog::confirm(gh::Dialog::Style::game, "Not Saved", "Your part " + modeler.doc.name +
                                                  " isn't saved. Open " + modeler.picker_files[size_t(i)] + " anyway?",
                                                  "partopen:" + std::to_string(i));
                    else act("partopen:" + std::to_string(i));
                }
                else if (i >= 0) {
                    sounds.play(ui.click_sound());
                    modeler.picker_open = false;
                    if (modeler.pick == gh::ModelCreator::Pick::parts) {
                        const int built_in = int(modeler.ready_shown.size());
                        if (i < built_in) { modeler.add_ready(modeler.ready_shown[size_t(i)]); return; }
                        const auto own = modeler.own_parts();  // one of yours
                        if (size_t(i - built_in) < own.size()) {
                            std::ifstream f(gh::u8path(modeler.parts_dir) / gh::u8path(own[size_t(i - built_in)] + ".json"));
                            nlohmann::json j = nlohmann::json::parse(f, nullptr, false);
                            gh::ModelDoc d;
                            std::string err;
                            if (!j.is_discarded() && gh::model_from_json(j, d, err)) modeler.add_pieces(d.pieces);
                            else modeler.status = "Can't open that part.";
                        }
                        return;
                    }
                    if (modeler.pick == gh::ModelCreator::Pick::blueprints) { modeler.set_blueprint(modeler.picker_files[size_t(i)]); return; }
                    if (modeler.pick == gh::ModelCreator::Pick::kinds) {
                        const int bikes = int(gh::bike_starter_names().size());
                        if (i > bikes && size_t(i - bikes - 1) == new_kind_rows.size() + 1) act("model_new:person");
                        else if (i > bikes && size_t(i - bikes - 1) == new_kind_rows.size()) act("model_new:prop");
                        else if (i > bikes && size_t(i - bikes - 1) < new_kind_rows.size()) act("model_new:kind:" + new_kind_rows[size_t(i - bikes - 1)]);
                        else act(i >= 1 ? "model_new:bike:" + std::to_string(i - 1) : std::string("model_new:car"));
                        return;
                    }
                    if (modeler.dirty())
                        dlg = gh::Dialog::confirm(gh::Dialog::Style::game, "Not Saved", "Your model " + modeler.doc.name +
                                                  " isn't saved. Open " + modeler.picker_files[size_t(i)] + " anyway?",
                                                  "modelopen:" + std::to_string(i));
                    else act("modelload:" + modeler.picker_files[size_t(i)]);
                }
                return;
            }
            std::string a = ui.mouse_up(p.x, p.y);
            if (!a.empty()) { modeler.commit_typing(); act(a); return; }
            if (modeler.person_mode) {  // G6: only the person's rows change anything
                if (modeler.person_click(p.x, p.y)) sounds.play(ui.click_sound());
                return;
            }
            if (modeler.click(p.x, p.y)) { sounds.play(ui.click_sound()); return; }
            modeler.commit_typing();
            if (int r = modeler.row_at(p.x, p.y); r >= 0) {
                if (SDL_GetModState() & SDL_KMOD_CTRL) modeler.toggle_also(r);  // more than one piece (B1)
                else modeler.select(r == modeler.selected && modeler.also.empty() ? -1 : r);
                return;
            }
            if (in_view3d(p) && modeler.part_mode && modeler.bolt_mode) {  // a bolt on the part, or one taken off
                if (int b = modeler_bolt_at(p); b >= 0) {
                    modeler.remove_part_bolt(b);
                    sounds.play("sound/Sound16/ratchet/ratchet24.wav");
                    return;
                }
                const SDL_Rect& v = ui.current().view3d;
                float nx = (p.x - float(v.x)) / float(v.w) * 2 - 1, ny = 1 - (p.y - float(v.y)) / float(v.h) * 2;
                gh::Vec3 at;
                int hit = gh::pick_part(car, car_place, cam, view_aspect(v), nx, ny,
                                        [&](const gh::DrawPart& dp) { return dp.node.empty() || dp.node[0] != '~'; }, nullptr, &at);
                if (hit >= 0 && modeler.add_part_bolt(at)) sounds.play("sound/Sound16/ratchet/ratchet23.wav");
                else sounds.play("sound/Sound16/air/air7.wav");
                return;
            }
            if (in_view3d(p)) {  // pick a piece in the view
                const SDL_Rect& v = ui.current().view3d;
                float nx = (p.x - float(v.x)) / float(v.w) * 2 - 1, ny = 1 - (p.y - float(v.y)) / float(v.h) * 2;
                int hit = gh::pick_part(car, car_place, cam, view_aspect(v), nx, ny,
                                        [&](const gh::DrawPart& dp) { return dp.node.empty() || dp.node[0] != '~'; });
                const bool ctrl = (SDL_GetModState() & SDL_KMOD_CTRL) != 0;
                if (!ctrl) modeler.select(-1);
                if (hit >= 0)
                    for (int k = 0; k < int(modeler.doc.pieces.size()); ++k)
                        if (gh::piece_node(modeler.doc.pieces[size_t(k)]) == car.parts[size_t(hit)].node) {
                            if (ctrl) modeler.toggle_also(k);
                            else modeler.select(k);
                            break;
                        }
            }
            return;
        }
        if (ui.current_name() == "editor" && editor.picker_open) {
            int i = editor.picker_at(p.x, p.y);
            if (i == -2) { editor.close_picker(); sounds.play(ui.click_sound()); }
            else if (i >= 0 && !editor.list_rows.empty()) {  // TOOLS and its lists
                sounds.play(ui.click_sound());
                const std::string id = size_t(i) < editor.list_ids.size() ? editor.list_ids[size_t(i)] : std::string();
                act("editortool:" + id);
            }
            else if (i >= 0) {
                sounds.play(ui.click_sound());
                editor.picker_open = false;
                editor.picker_find.clear();
                if (editor.picker_import) {
                    const std::string file = editor.import_files[size_t(i)];
                    if (editor.dirty())
                        dlg = gh::Dialog::confirm(gh::Dialog::Style::game, "Not Saved", "Your changes to " + editor.def().name +
                                                  " aren't saved. Import " + gh::u8str(gh::u8path(file).filename()) + " anyway?",
                                                  "editorimport:" + std::to_string(i));
                    else editor_import(file);
                    return;
                }
                if (editor.dirty())
                    dlg = gh::Dialog::confirm(gh::Dialog::Style::game, "Not Saved", "Your changes to " + editor.def().name +
                                              " aren't saved. Open " + editor.cars()[size_t(i)].name + " anyway?",
                                              "editoropen:" + std::to_string(i));
                else { gh::EditorCar pick = editor.cars()[size_t(i)]; editor_load(pick); }
            }
            return;
        }
        if (ui.current_name() == "editor") {
            std::string a = ui.mouse_up(p.x, p.y);
            if (!a.empty()) { editor.commit_typing(); act(a); return; }
            if (editor.click(p.x, p.y)) {
                if (editor.pending == "reset_addons")
                    dlg = gh::Dialog::confirm(gh::Dialog::Style::game, "Reset Add-ons",
                                              "Put every add-on part of " + editor.def().name +
                                                  " back as shipped? Your changes to them are lost.", "editorresetaddons");
                editor.pending.clear();
                editor_refresh_hidden();  // a part may have been taken out, restored or copied
                return;
            }
            editor.commit_typing();
            using Rel = gh::CarEditor::Relation;
            if (int r = editor.row_at(p.x, p.y); r >= 0) {
                if (editor.rel_mode != Rel::none && r != editor.selected) editor.toggle(editor.selected, editor.rel_mode, r);
                else if (editor.rel_mode == Rel::none) editor.select(r == editor.selected ? -1 : r);
                editor_refresh_hidden();
                return;
            }
            if (in_view3d(p) && editor.bolt_mode && editor.selected >= 0) {  // add a bolt on the part, or take one off
                if (int b = editor_bolt_at(p); b >= 0) {  // pick a bolt up (to move it); the held one again takes it off
                    if (b == editor.held_bolt) {
                        editor.remove_bolt(editor.selected, b);
                        sounds.play("sound/Sound16/ratchet/ratchet24.wav");
                    } else {
                        editor.held_bolt = b;
                        editor.status = "Bolt picked up: click the part to put it there, click it again to take it off.";
                        sounds.play(ui.click_sound());
                    }
                    return;
                }
                const SDL_Rect& v = ui.current().view3d;
                float nx = (p.x - float(v.x)) / float(v.w) * 2 - 1, ny = 1 - (p.y - float(v.y)) / float(v.h) * 2;
                const std::string mesh = editor.def().parts[size_t(editor.selected)].mesh;
                gh::Vec3 at;
                int hit = gh::pick_part(car, car_place, cam, view_aspect(v), nx, ny,
                                        [&](const gh::DrawPart& dp) { return dp.node == mesh; }, nullptr, &at);
                if (hit >= 0 && editor.held_bolt >= 0) {
                    editor.move_bolt(editor.selected, editor.held_bolt, {at.x, at.y, at.z});
                    sounds.play("sound/Sound16/ratchet/ratchet23.wav");
                } else if (hit >= 0 && editor.add_bolt(editor.selected, {at.x, at.y, at.z}))
                    sounds.play("sound/Sound16/ratchet/ratchet23.wav");
                else
                    sounds.play("sound/Sound16/air/air7.wav");
                return;
            }
            if (in_view3d(p)) {
                const SDL_Rect& v = ui.current().view3d;
                float nx = (p.x - float(v.x)) / float(v.w) * 2 - 1, ny = 1 - (p.y - float(v.y)) / float(v.h) * 2;
                int hit = gh::pick_part(car, car_place, cam, view_aspect(v), nx, ny,
                                        [&](const gh::DrawPart& dp) {
                    return !dp.photo_model && std::find(editor_hidden.begin(), editor_hidden.end(), dp.node) == editor_hidden.end();
                });
                if (editor.rel_mode != Rel::none) {
                    if (hit >= 0)
                        for (int k = 0; k < int(editor.def().parts.size()); ++k)
                            if (editor.def().parts[size_t(k)].mesh == car.parts[size_t(hit)].node && k != editor.selected)
                                editor.toggle(editor.selected, editor.rel_mode, k);
                } else if (hit >= 0) editor.select_mesh(car.parts[size_t(hit)].node);
                else editor.select(-1);
                editor_refresh_hidden();
            }
            return;
        }
        if (shop.ratchet_on()) {
            if (ui.current_name() == "workshop" && in_view3d(p)) click_3d(p);
            return;
        }
        if (spraying) {
            spraying = false;
            sounds.stop("sound/Sound16/air/spray.wav");
            ui.mouse_up(p.x, p.y);
            save_paint();
            return;
        }
        if (decal_mode != 0 && ui.current_name() == "workshop") {
            bool keep = decal_mode != 3;
            if (decal_click(p) || keep) { ui.mouse_up(-1, -1); return; }
        }
        if (ui.current_name() == "carlot" && settings.lot_updated() && mech() && !mech()->lot_cars().empty() &&
            (in_rect(lotlist_rect, p) || (in_rect(lotphoto_rect, p) && !lot_overview))) {
            ui.mouse_up(-1, -1);
            sounds.play(ui.click_sound());
            if (in_rect(lotlist_rect, p)) open_lot_list();
            else lot_photo_wanted = true;  // run_shortcut comes later in the file
            return;
        }
        if (((ui.current_name() == "carlot" && settings.lot_updated() && !lot_overview) || ui.current_name() == "truckyard") && mech() &&
            in_rect(ty_toggle_rect, p)) {  // Enhanced: between the car lot and the Truck Yard
            ui.mouse_up(-1, -1);
            sounds.play(ui.click_sound());
            act(ui.current_name() == "truckyard" ? "goto:carlot" : "goto:truckyard");
            return;
        }
        if (ui.current_name() == "truckyard" && mech() && settings.updated()) {  // the bay's buttons, then the view
            gh::OwnedCar* c = ty_car();
            if (c && in_rect(forsale_rect, p)) {
                ui.mouse_up(-1, -1);
                sounds.play(ui.click_sound());
                if (deal_for(*c))
                    show(gh::Dialog::confirm(gh::Dialog::Style::game, "Truck Yard", "A buyer is waiting on this one. Back out of the deal?", "buyercancel"));
                else {
                    c->for_sale = !c->for_sale;
                    save_mech_raw();
                }
                return;
            }
            if (in_rect(lotphoto_rect, p) && gh::haul::open(*mech()) && (c ? haul_is_rig(*c) : ty_bay < 0)) {  // the rig's board, or
                ui.mouse_up(-1, -1);                                                                         // the yard office's
                sounds.play(ui.click_sound());
                haul_car_of = c;
                haul_office(*mech(), c);
                return;
            }
            if (c && in_rect(lotlist_rect, p)) {  // Walk Around / Bay View
                ui.mouse_up(-1, -1);
                sounds.play("sound/Sound16/misc/footstep1.wav");
                ty_walk = !ty_walk;
                float len = 0;
                for (const TyDraw& d : ty_draws) if (d.bay == ty_bay) len += d.mx.x - d.mn.x;
                ty_from = ty_cam;
                ty_want = ty_walk ? gh::truckyard::walk_view(ty_bay, len) : gh::truckyard::bay_view(ty_bay);
                ty_glide = 0;
                ty_glide_at = SDL_GetTicks();
                return;
            }
            if (c && in_rect(hitch_rect, p) && !ty_hitch_label().empty()) {
                ui.mouse_up(-1, -1);
                sounds.play(ui.click_sound());
                ty_hitch_click();
                return;
            }
        }
        if (ui.current_name() == "carlot" && in_rect(hitch_rect, p) && hitch_shown()) {
            ui.mouse_up(-1, -1);
            sounds.play(ui.click_sound());
            hitch_click();
            return;
        }
        if (ui.current_name() == "carlot" && settings.updated() && in_rect(forsale_rect, p) && mech() && !lot_overview) {
            ui.mouse_up(-1, -1);
            auto lot = mech()->lot_cars();
            if (lot_pos < lot.size()) {
                gh::OwnedCar* c = lot[lot_pos];
                sounds.play(ui.click_sound());
                if (deal_for(*c))
                    show(gh::Dialog::confirm(gh::Dialog::Style::game, "Car Lot", "A buyer is waiting on this car. Back out of the deal?", "buyercancel"));
                else {
                    c->for_sale = !c->for_sale;
                    save_mech_raw();
                }
            }
            return;
        }
        if (inspect_shown() && in_rect(inspect_rect, p)) {  // Enhanced: a quick look at the car's condition, once per car
            ui.mouse_up(-1, -1);
            if (!inspect_used && auction.open()) {
                inspect_used = true;
                inspect_until = SDL_GetTicks() + 10000;
                sounds.play("sound/Sound16/misc/condition1.wav");
            }
            return;
        }
        if (paint_picker && ui.current_name() == "workshop" && in_rect(decals_button(), p) && mech()) {
            ui.mouse_up(-1, -1);
            sounds.play(ui.click_sound());
            if (mech()->decals.empty())
                dlg = gh::Dialog::message(gh::Dialog::Style::game, "Decals",
                                          "You don't have any Decals! Go to the Decals section of the Catalog to purchase some.");
            else { decal_mode = 1; decal_scroll = 0; }
            return;
        }
        std::string a = ui.mouse_up(p.x, p.y);
        int dragged = drag_row;
        drag_row = -1;
        const bool moved = std::fabs(p.x - drag_from.x) > 4 || std::fabs(p.y - drag_from.y) > 4;
        const bool lock_drop = drag_drop;
        drag_drop = drag_held = false;
        if (a.empty() && dragged >= 0 && !moved && !lock_drop && settings.drag_lock && settings.updated() &&
            ui.current_name() == "workshop") {  // Drag Lock: the part stays on the pointer until the next click
            drag_row = dragged;
            drag_held = true;
            return;
        }
        if (a.empty() && dragged >= 0 && (moved || lock_drop)) {
            const bool many = bin_sel.size() > 1 && shop.bin.size() == bin_sel_size &&
                              std::find(bin_sel.begin(), bin_sel.end(), shop.bin_scroll + dragged) != bin_sel.end();
            if (ui.current_name() == "workshop" && store_shown() && in_rect(store_rect, p)) {  // StoreRoom (B1b)
                store_from_bin(many ? bin_sel : std::vector<int>{shop.bin_scroll + dragged});
                return;
            }
            if (many && (in_rect(repair_rect, p) || in_rect(scrap_rect, p))) drop_many(in_rect(repair_rect, p));
            else if (in_rect(repair_rect, p)) drop_on_square(dragged, true);
            else if (in_rect(scrap_rect, p)) drop_on_square(dragged, false);
            else if (in_view3d(p)) put_on(dragged);
            return;
        }
        if (a.empty() && paint_picker && ui.current_name() == "workshop") {
            for (int i = 0; i < 5; ++i)
                if (in_rect(brush_rect(i), p)) { brush = i; sounds.play(ui.click_sound()); return; }
            for (int t = 0; t < tone_count() && settings.updated(); ++t)
                if (in_rect(tone_rect(t), p) && car_state) {
                    const gh::Rgb c = active_rgb();
                    const gh::Image tone_before = taped.empty() ? gh::Image{} : paint_tex.img;
                    const int ci = settings.updated() ? slot_index(paint_slot) : car_paint_index;
                    if (gh::Mechanic* pm = mech()) { gh::add_stat(*pm, is_bike() && t == 3 ? "frame_paint" : "two_tone"); gh::add_stat(*pm, "color:" + std::to_string(ci)); }
                    gh::PaintStep tone_step;
                    tone_step.c1 = c;
                    if (is_bike() && t < 3) { tone_step.kind = gh::PaintStep::Kind::tank; tone_step.i = t; }
                    else if (t == 0 && !car_def.roof.empty()) {
                        tone_step.kind = gh::PaintStep::Kind::parts;
                        for (const auto& dp : car.parts)
                            if (dp.paint && std::find(car_def.roof.begin(), car_def.roof.end(), dp.node) != car_def.roof.end() &&
                                std::find(tone_step.nodes.begin(), tone_step.nodes.end(), dp.node) == tone_step.nodes.end())
                                tone_step.nodes.push_back(dp.node);
                    } else {
                        tone_step.kind = gh::PaintStep::Kind::band;
                        tone_step.a = t == 0 ? 0.62f : -0.01f;
                        tone_step.b = t == 0 ? 1.01f : 0.25f;
                    }
                    if (is_bike() && t == 3) car_frame = ci;
                    else if (is_bike()) paint_tex.fill_tank(car, c, t == 0 ? gh::PaintTex::TankStyle::stripe
                                                                  : t == 1 ? gh::PaintTex::TankStyle::scallops : gh::PaintTex::TankStyle::top);
                    else if (t == 0 && !car_def.roof.empty()) {  // a made car's marked roof pieces, exactly
                        for (const auto& dp : car.parts)
                            if (dp.paint && std::find(car_def.roof.begin(), car_def.roof.end(), dp.node) != car_def.roof.end())
                                paint_tex.fill_part(car, dp, c);
                    }
                    else if (t == 0) paint_tex.fill_band(car, c, 0.62f, 1.01f);   // above the waist line
                    else paint_tex.fill_band(car, c, -0.01f, 0.25f);        // the lower body
                    if (!taped.empty()) paint_tex.keep_taped(tone_before, car, taped);
                    if (!(is_bike() && t == 3)) record(tone_step);  // (a bike's frame color isn't paint on the picture)
                    paint_refresh();
                    save_paint();
                    save_mech();
                    sounds.play("sound/Sound16/air/spray.wav");
                    return;
                }
            if (styles_shown() && style_menu) {
                style_menu = false;
                for (int n = 0; n <= int(gh::PaintTex::Style::count); ++n)
                    if (in_rect(style_item_rect(n), p)) { apply_style(n); return; }
            }
            if (styles_shown() && extras_menu) {
                extras_menu = false;
                const auto items = extras_items();
                for (int n = 0; n < int(items.size()); ++n)
                    if (in_rect(extras_item_rect(n, int(items.size())), p)) {
                        apply_extra(items[size_t(n)].id);
                        if (items[size_t(n)].id >= 6 && items[size_t(n)].id <= 8) extras_menu = true;  // toggles stay open
                        return;
                    }
            }
            if (styles_shown() && in_rect(extras_rect(), p)) {
                extras_menu = true;
                finish_menu = false;
                sounds.play(ui.click_sound());
                return;
            }
            if (styles_shown() && in_rect(style_btn_rect(), p)) {
                style_menu = true;
                finish_menu = false;
                sounds.play(ui.click_sound());
                return;
            }
            if (styles_shown() && in_rect(tape_rect(), p)) {
                tape_mode = !tape_mode;
                sounds.play(ui.click_sound());
                return;
            }
            if (settings.updated() && finish_menu) {
                const auto items = finish_menu_items();
                for (int n = 0; n < int(items.size()); ++n)
                    if (in_rect(finish_item_rect(n, int(items.size())), p)) {
                        paint_finish = items[size_t(n)];
                        if (paint_finish != 0) brush = 4;  // a finish goes on the whole car
                        finish_menu = false;
                        sounds.play(ui.click_sound());
                        return;
                    }
            }
            if (settings.updated() && in_rect(finish_rect(), p)) {
                finish_menu = !finish_menu;
                sounds.play(ui.click_sound());
                return;
            }
            finish_menu = false;
            if (settings.updated()) {
                for (int sl = 0; sl < 3; ++sl)
                    if (in_rect(slot_rect(sl), p)) { paint_slot = sl; sounds.play(ui.click_sound()); return; }
                if (in_rect(mirror_rect(), p)) { mirror_brush = !mirror_brush; sounds.play(ui.click_sound()); return; }
                if (mix_shown() && in_rect(mix_rect(), p)) { mix_open = !mix_open; sounds.play(ui.click_sound()); return; }
                if (layers_shown() && in_rect(layers_rect(), p)) { layers_open = !layers_open; layer_pick = -1; sounds.play(ui.click_sound()); return; }
                if (layers_shown() && layers_open && in_rect(layers_panel(), p)) {
                    if (in_rect(layers_close_rect(), p)) { layers_open = false; layer_pick = -1; sounds.play(ui.click_sound()); return; }
                    if (in_rect(layers_undo_rect(), p)) {
                        if (layers.undo(paint_tex, paint_replay())) layers_changed();
                        layer_pick = -1;
                        return;
                    }
                    for (int r = 0; r < kLayerRows && r < int(layers.steps.size()); ++r) {
                        const SDL_FRect row = layer_row(r);
                        if (!in_rect(row, p)) continue;
                        const int k = layer_step(r);
                        if (p.x >= row.x + row.w - 16) {  // the x: peel this step off
                            if (layers.remove(size_t(k), paint_tex, paint_replay())) layers_changed();
                            layer_pick = -1;
                        } else if (layers.steps[size_t(k)].recolorable()) {  // pick it; the next chart color recolours it
                            layer_pick = layer_pick == k ? -1 : k;
                            sounds.play(ui.click_sound());
                        }
                        return;
                    }
                    return;
                }
                for (int a = 0; a < 2; ++a)
                    if (in_rect(extra_arrow_rect(a), p)) {
                        extra_page = std::max(0, extra_page + (a ? 1 : -1));
                        const auto shown = chart_colors();  // past the last page: back to it
                        int k = 0;
                        while (k < 64 && paint_swatch(shown.back()).x < 0) { extra_page = std::max(0, extra_page - 1); ++k; }
                        sounds.play(ui.click_sound());
                        return;
                    }
                if (mix_open && mix_shown() && in_rect(mix_close_rect(), p)) { mix_open = false; sounds.play(ui.click_sound()); return; }
            }
            int picked_color = -1;
            if (mix_open && mix_shown() && in_rect(mix_keep_rect(), p)) {  // the mixed color into My Colors, and chosen
                gh::Mechanic* pm = mech();
                if (pm->my_colors.size() >= gh::kMyColors) pm->my_colors.erase(pm->my_colors.begin());
                const gh::Rgb c = hsv_rgb(mix_hsv[0], mix_hsv[1], mix_hsv[2]);
                pm->my_colors.push_back({c[0], c[1], c[2]});
                sync_my_colors();
                picked_color = int(gh::kMyColorBase + pm->my_colors.size() - 1);
                gh::add_stat(*pm, "mixed_colours");
                for (int k = 0; k < 64 && paint_swatch(picked_color).x < 0; ++k) ++extra_page;
            } else if (mix_open && mix_shown() && in_rect(mix_panel(), p)) {
                return;
            }
            for (int k = 0; k < int(recent_colors.size()) && settings.updated(); ++k)
                if (in_rect(recent_rect(k), p)) picked_color = recent_colors[size_t(k)];
            for (int i : chart_colors())
                if (in_rect(paint_swatch(i), p)) picked_color = i;
            if (picked_color >= 0 && picked_color < int(paint_colors.size()) && layer_pick >= 0 && layers_open && layers_shown()) {
                if (layers.recolor(size_t(layer_pick), paint_colors[size_t(picked_color)], paint_tex, paint_replay())) layers_changed();
                layer_pick = -1;
                return;
            }
            if (picked_color >= 0 && picked_color < int(paint_colors.size())) {
                const int i = picked_color;
                if (settings.updated()) {
                    recent_colors.erase(std::remove(recent_colors.begin(), recent_colors.end(), i), recent_colors.end());
                    recent_colors.insert(recent_colors.begin(), i);
                    if (recent_colors.size() > 5) recent_colors.resize(5);
                }
                if (settings.updated() && paint_slot > 0) {  // the stripe or outline color: just chosen, nothing sprayed
                    slot_paint[paint_slot] = i;
                    if (gh::Mechanic* pm = mech()) gh::add_stat(*pm, "color:" + std::to_string(i));
                    sounds.play("sound/Sound16/misc/bead1.wav");
                    save_mech();
                    return;
                }
                {
                    car_paint_index = i;
                    slot_paint[0] = i;
                    car_paint[0] = paint_colors[size_t(i)][0]; car_paint[1] = paint_colors[size_t(i)][1];
                    car_paint[2] = paint_colors[size_t(i)][2]; car_paint[3] = 1;
                    if (gh::Mechanic* pm = mech()) gh::add_stat(*pm, "color:" + std::to_string(i));
                    const int lit = settings.updated() && paint_finish >= 4 ? paint_finish - 3 : 0;  // OwnedCar.finish
                    if (brush == 4 && lit > 0) {  // special finishes cost money (Enhanced), less with a paint booth
                        gh::Mechanic* pm = mech();
                        const int cost = pm && !pm->sandbox ? gh::finish_cost(lit, gh::paint_booth_in_game() && gh::has_paint_booth(*pm)) : 0;
                        if (cost > 0 && pm->cash < float(cost)) {
                            dlg = gh::Dialog::message(gh::Dialog::Style::game, "Body Paint",
                                                      std::string("A ") + kFinishNames[paint_finish] + " respray costs $" + std::to_string(cost) +
                                                          ". You don't have enough cash.");
                            return;
                        }
                        if (cost > 0) pm->cash -= float(cost);
                    }
                    if (brush == 4) {  // the whole car at once (the earlier simple Body Paint)
                        if (gh::Mechanic* pm = mech()) pm->job_paint = i;  // paint jobs check this color
                        car_style.clear();  // a whole-car respray covers any style
                        if (gh::Mechanic* pm = mech()) pm->job_style = -1;
                        if (gh::Mechanic* pm = mech(); pm && settings.updated()) {  // Graveyard Shift: after midnight on the PC clock
                            const std::time_t now = std::time(nullptr);
                            if (const std::tm* lt = std::localtime(&now); lt && lt->tm_hour >= 0 && lt->tm_hour < 4) pm->stats["graveyard_paint"] = 1;
                        }
                        const gh::Image car_before = taped.empty() ? gh::Image{} : paint_tex.img;
                        const gh::Image fin_car_before = taped.empty() ? gh::Image{} : fin_map.img;
                        gh::PaintStep car_step;
                        car_step.c1 = {car_paint[0], car_paint[1], car_paint[2]};
                        if (settings.updated() && worn_amount(paint_finish) > 0) {
                            car_step.kind = gh::PaintStep::Kind::weather;
                            car_step.a = worn_amount(paint_finish);
                            car_step.seed = uint32_t(SDL_rand(1 << 30));
                            paint_tex.weather(car, car_step.c1, car_step.a, car_step.seed);
                            fin_map.clear();  // a whole-car respray takes the finish per panel off too
                            paint_refresh();
                        } else {
                            car_step.kind = gh::PaintStep::Kind::fill;
                            paint_reset();
                        }
                        if (!taped.empty()) { paint_tex.keep_taped(car_before, car, taped); fin_map.keep_taped(fin_car_before, car, taped); paint_refresh(); }
                        record(car_step);
                        if (settings.updated()) {
                            car_finish = paint_finish >= 4 ? paint_finish - 3 : 0;
                            car_worn = paint_finish <= 3 ? paint_finish : paint_finish == 16 ? 2 : 0;  // Patina keeps its weathering
                            if (gh::Mechanic* pm = mech()) { pm->job_worn = car_worn; pm->job_finish = car_finish; }
                        }
                        if (gh::Mechanic* pm = mech()) {
                            gh::add_stat(*pm, "repaints");
                            if (car_finish > 0) gh::add_stat(*pm, "finish:" + std::to_string(car_finish));
                        }
                        sounds.play("sound/Sound16/air/spray.wav");
                        save_paint();
                    } else {
                        sounds.play("sound/Sound16/misc/bead1.wav");
                    }
                    save_mech();
                    return;
                }
            }
        }
        if (a.empty() && ui.current_name() == "workshop" && mech() && mech()->job >= 0 && in_rect(job_tab, p)) {
            get_job();
            return;
        }
        if (a.empty() && ui.current_name() == "workshop" && store_shown() && !paint_picker &&
            (in_rect(store_rect, p) || (in_rect(clipboard_rect, p) && in_view3d(p)))) {  // the STORE square, the wall clipboard
            stock_open_sheet();
            return;
        }
        if (a.empty() && ui.current_name() == "workshop") {
            if (in_rect(repair_rect, p))
                dlg = gh::Dialog::message(gh::Dialog::Style::game, "Repair Square",
                                          "Drag parts from the Parts Bin onto the Repair Square to repair them.");
            else if (in_rect(scrap_rect, p))
                dlg = gh::Dialog::message(gh::Dialog::Style::game, "Scrap Square",
                                          "Drag parts from the Parts Bin onto the Scrap Square to scrap them.");
        }
        if (a.empty() && ui.current_name() == "junkyard" && settings.updated() && mech() && yard_pull.on() && in_view3d(p)) {
            if (in_rect(yard_pull_rect(), p)) { yard_pull = {}; yard_show(); }  // O1: Stop Pulling
            else if (const int b = yard_pull_under(p); b >= 0) yard_pull_turn(b);
            a = "yardpull";
        }
        if (a.empty() && ui.current_name() == "junkyard" && settings.updated() && mech() && yard_pull_offer() > 0 &&
            in_rect(yard_pull_rect(), p)) {  // O1: Pull It Yourself
            yard_pull_start();
            a = "yardpull";
        }
        if (a.empty() && ui.current_name() == "junkyard" && settings.updated() && mech() && !yard_pull.on() &&
            gh::storeroom::open(*mech()) && in_rect(yard_store_to_rect(), p)) {  // B4: where bought parts go
            buy_to_store = !buy_to_store;
            sounds.play(ui.click_sound());
            a = "yardstoreto";
        }
        if (a.empty() && ui.current_name() == "junkyard" && settings.updated() && mech() && !mech()->sell_pile.empty() &&
            in_rect(yard_pile_rect(), p)) {  // J5: the Sell Pile button in the view's corner
            yard_pile_start();
            a = "yardpile";
        }
        if (a.empty() && ui.current_name() == "junkyard" && settings.updated() && mech() && yard_draw_on >= 0 &&
            in_rect(yard_wreck_rect(), p)) {  // J8: the wreck on show
            yard_wreck_offer(yard_draws[size_t(yard_draw_on)].wreck);
            a = "yardwreck";
        }
        if (a.empty() && ui.current_name() == "junkyard" && settings.updated() && mech() && yard_draw_on < 0 && in_view3d(p)) {
            if (const int wi = yard_pick_wreck(p); wi >= 0) yard_wreck_offer(size_t(wi));  // J8: any wreck, from the whole-yard view
            a = "yardwreck";
        }
        if (a.empty() && ui.current_name() == "junkyard" && car_state && mech() && in_view3d(p)) {
            auto list = yard_list();
            if (!list.empty()) {
                const gh::OwnedPart& op = yard_bank().yard[list[yard_pos]];
                if (const gh::PartDef* d = car_def.part(op.id))
                    dlg = gh::Dialog::confirm(gh::Dialog::Style::game, "Buy Part", "This " + d->name + " will cost you $" +
                                              money(yard_cost(*d, op)) + ". Do you want to buy it?",
                                              "yard:" + std::to_string(yard_pos));
            }
        }
        if (a.empty() && ui.current_name() == "carlot" && mech() && lot_overview && in_view3d(p)) {
            // overview: the car nearest the click comes up, the camera gliding down to it
            auto lot = mech()->lot_cars();
            auto slots = scene_gpu ? scene.car_slots() : std::vector<const gh::SceneMarker*>{};
            const SDL_Rect v = ui.current().view3d;
            int best = -1;
            float bd = 60 * 60;
            for (size_t k = 0; k < lot.size() && k < slots.size() + size_t(lot_row2_shown); ++k) {
                float nx = 0, ny = 0;
                gh::Vec3 at;
                if (!lot_slot_centre(k, at)) continue;
                at.y = slots.empty() ? at.y : slots[0]->center.y;
                if (!gh::project_point(gh::Mat4{}, cam, view_aspect(v), at, nx, ny)) continue;
                const float sx = float(v.x) + (nx + 1) * 0.5f * float(v.w), sy = float(v.y) + (1 - ny) * 0.5f * float(v.h);
                const float d = (sx - p.x) * (sx - p.x) + (sy - p.y) * (sy - p.y);
                if (d < bd) { bd = d; best = int(k); }
            }
            if (best >= 0) {
                const gh::Camera before = cam;
                lot_pos = size_t(best);
                lot_overview = false;
                lot_show();
                if (car_gpu) place_car();
                const gh::Camera after = cam;
                cam = before;
                start_glide(after);
                sounds.play("sound/Sound16/misc/footstep1.wav");
            }
            a = "lot_overview_pick";
        }
        if (a.empty() && ui.current_name() == "truckyard" && mech() && in_view3d(p)) {  // Truck Yard: pick a bay, or move it in
            if (gh::OwnedCar* c = ty_car()) {
                const gh::CarInfo* info = gh::find_car(car_infos, c->car_id);
                const gh::CarDef* d = ty_def(*c);
                dlg = gh::Dialog::confirm(gh::Dialog::Style::game, "Truck Yard", "Do you want to move this " +
                                          (d ? d->name : info ? info->name : std::string("rig")) + " into your Workshop?",
                                          "tyws:" + std::to_string(c->career_num));
            } else if (ty_bay < 0) {
                const SDL_Rect& v = ui.current().view3d;
                int best = -1;
                float bd = 70.0f * 70.0f;
                const TyDraw* sale = nullptr;
                for (const TyDraw& d : ty_draws) {
                    if (d.bay < 0 && d.sale_stall < 0) continue;
                    const gh::Vec3 mid{(d.mn.x + d.mx.x) / 2, (d.mn.y + d.mx.y) / 2, (d.mn.z + d.mx.z) / 2};
                    float nx = 0, ny = 0;
                    if (!gh::project_point(d.place, ty_cam, view_aspect(v), mid, nx, ny)) continue;
                    const float sx = float(v.x) + (nx + 1) * 0.5f * float(v.w), sy = float(v.y) + (1 - ny) * 0.5f * float(v.h);
                    const float dd = (sx - p.x) * (sx - p.x) + (sy - p.y) * (sy - p.y);
                    if (dd < bd) { bd = dd; best = d.bay; sale = d.sale_stall >= 0 ? &d : nullptr; }
                }
                if (sale) ty_offer_for(*sale);
                else if (best >= 0) {
                    ty_go(best);
                    sounds.play("sound/Sound16/misc/footstep1.wav");
                }
            }
            a = "ty_view";
        }
        if (a.empty() && ui.current_name() == "carlot" && mech() && car_state && in_view3d(p)) {
            dlg = gh::Dialog::confirm(gh::Dialog::Style::game, "Car Lot", "Do you want to move this " + car_def.name +
                                      " into your Workshop?", "lot:" + std::to_string(lot_pos));
        }
        if (a.empty() && ui.current_name() == "catalog" && catalog.tab == 4 && settings.updated()) {
            sale_refresh();
            const auto starts = gh::section_starts(decal_sale);
            for (int i = 0; i < int(starts.size()); ++i)
                if (in_rect(bookmark_rect(i), p) && starts[size_t(i)] >= 0) {
                    catalog.spread = starts[size_t(i)] / (2 * gh::Catalog::kRowsPerPage);
                    sounds.play("sound/Sound16/catalog/catalog19.wav");
                    return;
                }
        }
        if (a.empty() && ui.current_name() == "catalog" && catalog.tab == 4) {
            if (const gh::DecalDef* d = decal_at(p.x, p.y))
                dlg = gh::Dialog::confirm(gh::Dialog::Style::game, "Buy Decal", std::to_string(d->copies) + " \"" + d->name +
                                          "\" decals cost $" + money(d->price) + ". Do you want to buy them?",
                                          "buydecal:" + std::to_string(d->id));
        } else if (a.empty() && ui.current_name() == "catalog" && car_state) {
            const bool on_find = in_rect(find_rect, p);
            if (on_find != find_typing) sounds.play(ui.click_sound());
            find_typing = on_find;
            if (on_find) return;
            if (in_rect(order_rect, p) && !order_missing_list().empty()) { ask_order_missing(); return; }
            if (in_rect(store_to_rect, p) && settings.updated() && mech() && gh::storeroom::open(*mech())) {  // B3: where bought parts go
                buy_to_store = !buy_to_store;
                sounds.play(ui.click_sound());
                return;
            }
            if (in_rect(tyre_rect, p) && tyre_choice_on()) {
                sounds.play(ui.click_sound());
                tyre_choice = (tyre_choice + 1) % kTyreChoices;
                return;
            }
            if (settings.updated() && mech()) {  // the wishlist star on a row (wishlist.h)
                auto list = catalog.entries(car_def);
                for (int sl = 0; sl < 2 * gh::Catalog::kRowsPerPage; ++sl) {
                    const size_t i = size_t(catalog.spread * 2 * gh::Catalog::kRowsPerPage + sl);
                    if (i >= list.size()) break;
                    SDL_FRect r = catalog_star_rect(sl, *list[i]);
                    r.x -= 3; r.y -= 3; r.w += 6; r.h += 4;
                    if (!in_rect(r, p)) continue;
                    const int on = gh::wishlist::toggle(*mech(), car_def.id, list[i]->id);
                    shop.status = on == 1 ? list[i]->name + " is on your wishlist." : on == 0 ? list[i]->name + " is off your wishlist."
                                                                                      : "The wishlist is full.";
                    sounds.play(ui.click_sound());
                    save_mech();
                    return;
                }
            }
            if (const gh::PartDef* d = catalog.at(car_def, p.x, p.y))
            {
                const std::string sz = d->sizes && settings.updated() ? gh::tyre_label(choice_size[tyre_choice], choice_wide[tyre_choice]) : "";
                dlg = gh::Dialog::confirm(gh::Dialog::Style::game, "Buy Part", "This " + (sz.empty() ? d->name : sz + " " + d->name) + " will cost you $" +
                                          money(catalog_price(*d)) + ". Do you want to buy it?",
                                          "buy:" + std::to_string(d->id));
                if (settings.updated()) {
                    if (std::find(settings.no_ask.begin(), settings.no_ask.end(), "buy") != settings.no_ask.end()) auto_yes = true;
                    else dlg.allow_skip();
                }
            }
        }
        if (a.empty()) {
            click_3d(p);
            click_bin(p);
            if (ui.current_name() == "signin") {
                int r = signin.row_at(p.x, p.y);
                if (r >= 0) { sounds.play(ui.click_sound()); in_sandbox = false; in_practice = false; pending_signin = r; }
            }
        }
        act(a);
    };
    bool keys_sheet_on = false;  // the keys sheet shows while its key is held (Enhanced)
    bool text_on = false;
    std::string scripted_text = opt.type;
    std::string ambient_screen;
    std::string place_screen;
    gh::PlaceSounds place_now;        // N6: the place's beds and one-shots playing now (Enhanced)
    Uint64 place_shot_at = 0, place_checked = 0;
    Uint64 crow_at = 0, depart_at = 0, shop_life_at = 0;
    std::string modeler_seen_name = "\x01";
    size_t modeler_seen_pieces = 0;
    unsigned crow_count = 0;
    bool dialog_was_open = false;
    bool bead_down = false;
    float bead_y = 0;
    // The parts bin as the original draws it (0x43ec78): every slot a little 3D view of its part, worn parts in
    // their condition color (perfect ones in their own), the name along the bottom; the part under the pointer
    // turns (0x43eb1f).
    float bin_spin = 0;
    int bin_spin_slot = -1;
    Uint64 bin_spin_last = SDL_GetTicks();
    std::vector<std::vector<std::string>> bin_hidden(gh::Workshop::kBinMax);
    std::vector<std::map<std::string, std::array<float, 4>>> bin_tints(gh::Workshop::kBinMax);
    // Hover info: the part under the pointer (on the car or in the Parts Bin), its condition and what it is worth.
    // Shows once the pointer rests on the same part for a moment.
    struct HoverInfo { int key = -1; Uint64 since = 0; std::string name; int condition = 0; float value = 0; std::vector<std::string> about; };
    HoverInfo hover_info;
    int lot_card_key = -1;  // Updated car lot: the car card under the pointer
    Uint64 lot_card_since = 0;
    auto update_hover = [&]() {
        int key = -1;
        const gh::PartDef* hd = nullptr;
        const gh::FittedPart* hf = nullptr;
        if (ui.current_name() == "workshop" && car_state && !dlg.open() && !menu.open() && !turning && drag_row < 0 &&
            !shop.ratchet_on() && !paint_picker && !spraying && !job_showcase_until) {
            if (int row = bin_row_at(mouse); row >= 0) {
                hf = shop.bin_part(row);
                hd = hf ? car_def.part(hf->id) : nullptr;
                key = 100000 + shop.bin_scroll + row;
            } else if (in_view3d(mouse)) {
                const SDL_Rect& v = ui.current().view3d;
                float nx = (mouse.x - float(v.x)) / float(v.w) * 2 - 1, ny = 1 - (mouse.y - float(v.y)) / float(v.h) * 2;
                int hit = gh::pick_part(car, car_place, cam, view_aspect(v), nx, ny, [&](const gh::DrawPart& dp) {
                    if (dp.photo_model && !show_photo_model) return false;
                    return std::find(car_hidden.begin(), car_hidden.end(), dp.node) == car_hidden.end();
                });
                if (hit >= 0)
                    for (const auto& pd : car_def.parts)
                        if (pd.mesh == car.parts[size_t(hit)].node && car_state->is_fitted(pd.id)) {
                            hd = &pd;
                            hf = car_state->find(pd.id);
                            key = pd.id;
                            break;
                        }
            }
        }
        if (!hd || !hf) { hover_info.key = -1; return; }
        if (key != hover_info.key) { hover_info.key = key; hover_info.since = SDL_GetTicks(); }
        hover_info.name = hd->name;
        hover_info.about.clear();
        if (settings.updated() && !hd->about.empty()) {  // C6: the maker's description, wrapped to 220 px
            std::string line, word;
            auto flush = [&]() {
                if (!line.empty() && small_font().width(line + " " + word) > 220) { hover_info.about.push_back(line); line.clear(); }
                line += (line.empty() ? "" : " ") + word;
                word.clear();
            };
            for (char c : hd->about) { if (c == ' ') flush(); else word += c; }
            flush();
            if (!line.empty()) hover_info.about.push_back(line);
            if (hover_info.about.size() > 5) hover_info.about.resize(5);
        }
        hover_info.condition = std::clamp(hf->condition, 0, 3);
        hover_info.value = gh::resale_value(*hd, hf->condition, hf->wiggle, settings.updated());  // Enhanced: upgrades sell above cost
    };
    auto draw_hover = [&]() {
        if (hover_info.key < 0 || SDL_GetTicks() - hover_info.since < 350) return;
        static const char* words[4] = {"Worn Out", "Poor", "Good", "Excellent"};
        const std::string line2 = std::string(words[hover_info.condition]) + "   $" + std::to_string(int(std::lround(hover_info.value)));
        float w = float(std::max(small_font().width(hover_info.name), small_font().width(line2) + 10)) + 8;
        for (const auto& l : hover_info.about) w = std::max(w, float(small_font().width(l)) + 8);
        const float h = float(small_font().height()) * float(2 + hover_info.about.size()) + 8;
        float x = mouse.x + 20, y = mouse.y + 18;
        if (x + w > 638) x = mouse.x - w - 4;
        if (y + h > 478) y = mouse.y - h - 4;
        SDL_FRect edge{x, y, w, h}, box{x + 1, y + 1, w - 2, h - 2};
        set_rgba(card_edge, 255);  // the game's button yellow
        fill_at(ren, draw, edge);
        set_rgba(card_fill, 235);
        fill_at(ren, draw, box);
        small_font().draw(draw, hover_info.name, x + 4, y + 3);
        const float* c = gh::Workshop::condition_color(hover_info.condition);
        SDL_FRect sw{x + 4, y + 5 + float(small_font().height()), 7, 7};
        SDL_SetRenderDrawColor(ren, Uint8(c[0] * 255), Uint8(c[1] * 255), Uint8(c[2] * 255), 255);
        fill_at(ren, draw, sw);
        small_font().draw(draw, line2, x + 14, y + 4 + float(small_font().height()));
        for (size_t i = 0; i < hover_info.about.size(); ++i)
            small_font().draw(draw, hover_info.about[i], x + 4, y + 5 + float(small_font().height()) * float(2 + i));
    };
    // Show Condition is on: a small key to the colors along the bottom of the 3D view.
    auto draw_condition_key = [&](const SDL_Rect& v3, bool backed = false) {
        static const char* words[4] = {"Worn Out", "Poor", "Good", "Excellent"};
        float x = float(v3.x) + 4, y = float(v3.y + v3.h) - float(small_font().height()) - 4;
        if (backed) {  // over a busy scene (the auction): on a black strip
            float w = 4;
            for (int c = 3; c >= 0; --c) w += 20 + float(small_font().width(words[c]));
            SDL_SetRenderDrawColor(ren, 0, 0, 0, 200);
            SDL_FRect strip{float(v3.x), y - 3, w, float(small_font().height()) + 6};
            fill_at(ren, draw, strip);
        }
        for (int c = 3; c >= 0; --c) {
            const float* col = gh::Workshop::condition_color(c);
            SDL_FRect sw{x, y + 1, 7, 7};
            SDL_SetRenderDrawColor(ren, Uint8(col[0] * 255), Uint8(col[1] * 255), Uint8(col[2] * 255), 255);
            fill_at(ren, draw, sw);
            small_font().draw(draw, words[c], x + 10, y);
            x += 10 + float(small_font().width(words[c])) + 10;
        }
        // Enhanced: the car's performance (upgrades.h) on the line above: horsepower against the factory figure, then
        // handling, looks and (where it matters) comfort as stars
        if (settings.updated() && car_state) {
            const float lh = float(small_font().height());
            draw_perf_line({float(v3.x) + 4, y - lh - 2, float(v3.w) - 8, lh}, gh::perf_scores(*car_state, {car_worn, car_finish}),
                           gh::stock_perf(car_def));
        }
    };
    auto draw_bin = [&]() {
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
        fill_at(ren, draw, bin_rect);
        if (!car_state) return;
        int ow = 0, oh = 0;
        SDL_GetCurrentRenderOutputSize(ren, &ow, &oh);
        const float scale = std::min(ow / float(draw.layout.width()), oh / 480.0f);
        const int hover = drag_row < 0 && settings.updated() ? bin_slot_at(mouse) : -1;  // Enhanced: the pointed-at part turns
        const Uint64 now = SDL_GetTicks();
        if (hover != bin_spin_slot) { bin_spin_slot = hover; bin_spin = 0; }
        else bin_spin += 1.5f * float(now - bin_spin_last) / 1000.0f;
        bin_spin_last = now;
        gh::Camera bc;  // looks along -x at the origin; slots are laid out on the x = 0 plane
        bc.target = {0, 0, 0};
        bc.yaw = 0;
        bc.pitch = 0;
        bc.fov_y = 0.25f;
        bc.distance = 3000;
        const float units_per_px = 2 * bc.distance * std::tan(bc.fov_y / 2) / bin_rect.h;
        const SDL_FRect bp = draw.place(bin_rect);  // slots are placed in screen units (the bin may be stretched)
        std::vector<gh::Renderer3D::Item> items;
        if (car_gpu && r3d.ok())
            for (int k = 0; k < shop.shown(); ++k) {
                const gh::FittedPart* f = shop.bin_part(k);
                const gh::PartDef* d = f ? car_def.part(f->id) : nullptr;
                gh::Vec3 lo, hi;
                if (!d || !part_box(d->mesh, lo, hi)) continue;
                const SDL_FRect r = draw.place(bin_slot_rect(k));
                const float cx = r.x + r.w / 2 - (bp.x + bp.w / 2), cy = r.y + (r.h - 10) / 2 - (bp.y + bp.h / 2);
                const gh::Vec3 at{0, -cy * units_per_px, -cx * units_per_px};
                const float radius = std::max(0.5f, gh::length(hi - lo) / 2);
                const float fit = std::min(r.w, r.h - 10) * 0.5f * units_per_px / radius;
                gh::Mat4 sc;
                sc.at(0, 0) = sc.at(1, 1) = sc.at(2, 2) = fit;
                float base_turn = 0.7f, tilt = -0.35f;
                if (settings.updated()) gh_bin_view(*d, lo, hi, base_turn, tilt);  // D3: own angle, or flat parts face up
                const float turn = base_turn + (k == bin_spin_slot ? bin_spin : 0);
                gh::Renderer3D::Item it;
                it.model = car_gpu;
                it.transform = gh::translate(at) * gh::rotate({0, 1, 0}, turn) * gh::rotate({0, 0, 1}, tilt) * sc *
                               gh::translate((lo + hi) * -0.5f);
                std::copy(std::begin(car_paint), std::end(car_paint), std::begin(it.paint));
                it.paint_tex = paint_gpu.get();
                it.finish_map = fin_gpu.get();
                it.finish = settings.updated() ? car_finish : 0;
                set_paint2(it.paint2);
                if (!car_looks.empty()) it.looks = &car_looks;
                it.show_open = true;
                auto& hid = bin_hidden[size_t(k)];
                hid.clear();
                for (const auto& dp : car.parts) if (dp.node != d->mesh) hid.push_back(dp.node);
                it.hidden_nodes = &hid;
                auto& tint = bin_tints[size_t(k)];
                tint.clear();
                if (f->condition < 3) {
                    const float* c = gh::Workshop::condition_color(f->condition);
                    tint[d->mesh] = {c[0], c[1], c[2], c[3]};
                }
                it.tints = &tint;
                items.push_back(it);
            }
        if (!items.empty()) {
            const float black[4] = {0, 0, 0, 1};
            const SDL_FRect bc_px = draw.place(bin_rect);
            int tw = int(std::lround(bc_px.w * scale)), th = int(std::lround(bc_px.h * scale));
            if (SDL_Texture* t = r3d.draw(tw, th, bc, items, black, nullptr, 1, 1)) tex_at(ren, draw, t, nullptr, bin_rect);
        }
        gh::Draw2D::RawScope raw(draw);  // labels in screen units: centered under each (maybe stretched) slot
        for (int k = 0; k < shop.shown(); ++k) {
            const std::string label = shop.bin_label(*car_state, k);
            if (label.empty()) continue;
            const SDL_FRect r = draw.layout.map_rect(bin_slot_rect(k));
            const std::string t = font_tiny.fit(label, int(r.w) - 4);
            font_tiny.draw(draw, t, r.x + (r.w - float(font_tiny.width(t))) / 2, r.y + r.h - float(font_tiny.height()) - 1);
        }
    };
    Uint64 last_tick = SDL_GetTicks(), time_ms = 0;


    // Tool helper (tools/manual_parts.py, Shop Manual L2): a turning picture of every Parts Glossary part, each a strip
    // of gh::kGlossaryFrames square frames on the Workshop gray, drawn from the first official vehicle
    // that has the part (the glossary's own order), saved as <dir>/<slug>.png; then the game quits.
    if (!opt.part_sheets.empty() && r3d.ok()) {
        constexpr int S = 96, F = gh::kGlossaryFrames;
        std::map<std::string, std::vector<gh::PartDef>> by_folder;
        std::set<std::string> named;
        for (const auto& folder : car_list) {
            if (!pack.exists("cars/" + folder + "/" + folder + ".gltf")) continue;
            gh::CarDef d;
            std::string err;
            if (!gh::load_cardef(pack, folder, d, err)) continue;
            for (const auto& p : d.parts)
                if (!p.name.empty() && named.insert(p.name).second) by_folder[folder].push_back(p);
        }
        std::error_code ec;
        std::filesystem::create_directories(gh::u8path(opt.part_sheets), ec);
        int made = 0, missed = 0;
        for (const auto& [folder, parts] : by_folder) {
            gh::Model m;
            std::string err;
            if (!gh::load_model(pack_for(folder), "cars/" + folder + "/" + folder + ".gltf", m, err, draw.upscaled())) { missed += int(parts.size()); continue; }
            auto gpu = r3d.upload(m);
            for (const auto& pd : parts) {
                gh::Vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f};
                std::vector<std::string> hid;
                for (const auto& dp : m.parts) {
                    if (dp.node != pd.mesh) { hid.push_back(dp.node); continue; }
                    for (uint32_t i = dp.first; i < dp.first + dp.count && i < m.vertices.size(); ++i) {
                        const float* v = m.vertices[i].pos;
                        lo = {std::min(lo.x, v[0]), std::min(lo.y, v[1]), std::min(lo.z, v[2])};
                        hi = {std::max(hi.x, v[0]), std::max(hi.y, v[1]), std::max(hi.z, v[2])};
                    }
                }
                if (lo.x > hi.x) { ++missed; continue; }
                gh::Camera bc;
                bc.target = {0, 0, 0};
                bc.yaw = 0;
                bc.pitch = 0;
                bc.fov_y = 0.25f;
                bc.distance = 3000;
                const float units_per_px = 2 * bc.distance * std::tan(bc.fov_y / 2) / float(S);
                const float radius = std::max(0.5f, gh::length(hi - lo) / 2);
                gh::Mat4 sc;
                sc.at(0, 0) = sc.at(1, 1) = sc.at(2, 2) = float(S) * 0.46f * units_per_px / radius;
                float base_turn = 0.7f, tilt = -0.35f;
                gh_bin_view(pd, lo, hi, base_turn, tilt);
                SDL_Surface* strip = SDL_CreateSurface(S * F, S, SDL_PIXELFORMAT_RGBA32);
                bool ok = strip != nullptr;
                for (int f = 0; f < F && ok; ++f) {
                    gh::Renderer3D::Item it;
                    it.model = gpu;
                    it.transform = gh::rotate({0, 1, 0}, base_turn + 6.2831853f * float(f) / float(F)) * gh::rotate({0, 0, 1}, tilt) * sc *
                                   gh::translate((lo + hi) * -0.5f);
                    const float red[4] = {0.62f, 0.09f, 0.07f, 1};
                    std::copy(std::begin(red), std::end(red), std::begin(it.paint));
                    it.show_open = true;
                    it.hidden_nodes = &hid;
                    const float gray[4] = {0.30f, 0.29f, 0.30f, 1};  // the Workshop's own gray: dark parts still show
                    SDL_Texture* shot = r3d.draw(S, S, bc, {it}, gray, nullptr);
                    SDL_Texture* frame = shot ? SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, S, S) : nullptr;
                    ok = false;
                    if (frame) {
                        SDL_Texture* before = SDL_GetRenderTarget(ren);
                        SDL_SetRenderTarget(ren, frame);
                        SDL_RenderTexture(ren, shot, nullptr, nullptr);
                        if (SDL_Surface* pix = SDL_RenderReadPixels(ren, nullptr)) {
                            if (SDL_Surface* rgba = SDL_ConvertSurface(pix, SDL_PIXELFORMAT_RGBA32)) {
                                SDL_Rect at{f * S, 0, S, S};
                                ok = rgba->w == S && rgba->h == S && SDL_BlitSurface(rgba, nullptr, strip, &at);
                                SDL_DestroySurface(rgba);
                            }
                            SDL_DestroySurface(pix);
                        }
                        SDL_SetRenderTarget(ren, before);
                        SDL_DestroyTexture(frame);
                    }
                }
                const std::string file = gh::u8str(gh::u8path(opt.part_sheets) / gh::u8path(gh::glossary_slug(pd.name) + ".png"));
                if (ok && SDL_SavePNG(strip, file.c_str())) ++made; else ++missed;
                if (strip) SDL_DestroySurface(strip);
            }
        }
        std::printf("part sheets: %d made, %d missed\n", made, missed);
        draw.release();
        return missed == 0 ? 0 : 1;
    }
    Uint64 next_frame_ns = 0, loop_start_ns = SDL_GetTicksNS();  // frame cap timing
    int frames_drawn = 0;
    // Keyboard shortcuts (keys.h, changed on Settings > Keys): a shortcut for a button clicks that button, so it
    // only works where the button shows and is not grayed out, with its own sound.
    auto click_action = [&](const std::string& action) {
        for (const auto& b : ui.current().buttons)
            if (b.action == action && !b.hidden && !b.disabled) {
                SDL_FPoint c{float(b.rect.x) + float(b.rect.w) / 2, float(b.rect.y) + float(b.rect.h) / 2};
                press(c);
                release(c);
                return true;
            }
        return false;
    };
    // Shop growth (bills.h): what each bill event does and the box it shows. Runs on every new game day (calendar.h).
    bill_events = [&](gh::Mechanic& m, const std::vector<gh::bills::Event>& evs) {
        for (const auto& e : evs) {
            using K = gh::bills::Kind;
            switch (e.kind) {
                case K::paid: gh::add_stat(m, "spent", e.amount); break;
                case K::seize_car: {  // a lot car you bought (never a story, reward or rare one) goes to auction
                    gh::OwnedCar* pick = nullptr;
                    for (gh::OwnedCar* c : m.lot_cars())
                        if (c->purchase_cost > 0 && (!pick || c->purchase_cost < pick->purchase_cost)) pick = c;
                    if (!pick) break;
                    float value = 0;
                    car_auto(*pick, [&](const gh::Auto& a, const gh::CarDef&) { value = std::round(gh::car_value(a) * 0.6f); });
                    const gh::CarInfo* ci = gh::find_car(car_infos, pick->car_id);
                    const std::string name = ci ? ci->name : "car";
                    const int num = pick->career_num;
                    m.cars.erase(std::remove_if(m.cars.begin(), m.cars.end(), [&](const gh::OwnedCar& c) { return !c.job_car && c.career_num == num; }), m.cars.end());
                    gh::bills::seized(m, value);
                    show(gh::Dialog::message(gh::Dialog::Style::game, "The Bank",
                         "The bank has taken your " + name + " from the lot and sold it for $" + money(value) + " toward what you owe." +
                         (m.bills.owed > 0 ? " You still owe $" + money(m.bills.owed) + "." : " You're square with them now.")));
                    break;
                }
                case K::fresh_start: {
                    gh::bills::fresh_start(m);
                    random_job.reset();
                    job_offer.reset();
                    shop.bin.clear();
                    show(gh::Dialog::message(gh::Dialog::Style::game, "Closed Down",
                         "The bank has closed the shop. The bays, the lot and the cars are gone, but nobody can take what you know: "
                         "your rank, your badges and your story are still yours."));
                    show(gh::Dialog::message(gh::Dialog::Style::game, "Starting Over",
                         "Old Hank heard. He's cleared a corner of his barn for you, with a bench and a single bay. "
                         "\"Pay me when you can,\" he says. $1,000 to get going."));
                    show_mech_car();
                    if (car_gpu) place_car();
                    break;
                }
                case K::last_chance: {
                    if (m.bays > 1 && m.bay == m.bays - 1) switch_bay(0);
                    const int bays_before = m.bays;
                    gh::bills::last_chance(m);
                    show(gh::Dialog::message(gh::Dialog::Style::game, "One Last Chance",
                         std::string("The bank will give you one last chance, and only one. They've paid off what you owed and left you a little for parts. ") +
                         (bays_before > m.bays ? "Your newest bay was sold to help cover it. " : "") +
                         "A quarter of every fee goes to the loan until it's paid. Go under again and the bank sells what you own; if that won't cover it, it's over."));
                    show_mech_car();
                    break;
                }
                case K::sell_off: {  // Owner, after the last chance: sell what it takes, or it's over when even that won't cover it
                    struct Sale { int num; int car_id; bool bought; float value; };  // by career number: selling bays changes m.cars
                    std::vector<Sale> cars;
                    float can = 0;
                    for (int b = m.bays - 1; b >= 1; --b) can += gh::bays::sell_value(m, b);
                    for (auto& c : m.cars) {
                        if (c.job_car) continue;
                        float v = 0;
                        car_auto(c, [&](const gh::Auto& a, const gh::CarDef&) { v = std::round(gh::car_value(a) * 0.6f); });
                        cars.push_back({c.career_num, c.car_id, c.purchase_cost > 0, v});
                        can += v;
                    }
                    if (m.cash + can < m.bills.owed) {
                        bill_events(m, {{K::game_over, "", ""}});
                        break;
                    }
                    std::vector<std::string> sold;
                    if (m.bays > 1 && m.bay != 0 && m.cash < m.bills.owed) switch_bay(0);
                    while (m.cash < m.bills.owed && m.bays > 1) {
                        const std::string name = gh::bays::info(m, m.bays - 1).label;
                        if (gh::bills::sell_newest_bay(m) <= 0) break;
                        sold.push_back(name);
                    }
                    // bought cars first, cheapest first; reward and story cars only when nothing else is left
                    std::sort(cars.begin(), cars.end(), [](const Sale& x, const Sale& y) {
                        return x.bought != y.bought ? x.bought : x.value < y.value;
                    });
                    std::vector<int> gone;
                    for (const auto& sl : cars) {
                        if (m.cash >= m.bills.owed) break;
                        const gh::CarInfo* ci = gh::find_car(car_infos, sl.car_id);
                        sold.push_back(std::string("your ") + (ci ? ci->name : "car"));
                        m.cash += sl.value;
                        gone.push_back(sl.num);
                    }
                    m.cars.erase(std::remove_if(m.cars.begin(), m.cars.end(), [&](const gh::OwnedCar& c) {
                        return !c.job_car && std::find(gone.begin(), gone.end(), c.career_num) != gone.end();
                    }), m.cars.end());
                    gh::bills::cover_debt(m);
                    std::string list;
                    for (size_t k = 0; k < sold.size(); ++k) list += (k ? (k + 1 == sold.size() ? " and " : ", ") : "") + sold[k];
                    show(gh::Dialog::message(gh::Dialog::Style::game, "The Bank",
                         "Broke again. The bank sold " + (list.empty() ? std::string("nothing") : list) +
                         " to cover what you owed. The doors stay open, as long as there's something left to sell."));
                    show_mech_car();
                    if (car_gpu) place_car();
                    break;
                }
                case K::game_over:
                    m.bills.over = true;
                    show(gh::Dialog::message(gh::Dialog::Style::game, "Game Over",
                         "The bank has closed your shop for good. There was nothing left to sell to cover what you owed.", "gameover"));
                    break;
                default:
                    if (!e.text.empty()) show(gh::Dialog::message(gh::Dialog::Style::game, e.title, e.text));
            }
        }
        if (!evs.empty()) save_mech_raw();
    };
    gh::cal::on_new_day([&](gh::Mechanic& m, int d) {
        if (&m != mech() || !settings.updated()) return;
        if (gh::yardstock::restock_day(d)) m.yard_jobs = gh::yardstock::kRestockJobs;  // J3: new wrecks Mondays and Thursdays
        bill_events(m, gh::bills::day(m, d, m.chapter2_opened, m.job >= 0));
    });
    gh::cal::on_new_day([&](gh::Mechanic& m, int d) {  // car shows: the flyer a week ahead, then show day
        if (&m != mech() || !settings.updated() || m.sandbox || d != gh::cal::day(m)) return;  // not for days caught up at once
        const int n = gh::carshow::next_show(d);
        if (d == gh::carshow::flyer_day(n))
            show(gh::Dialog::message(gh::Dialog::Style::game, "Car Show Flyer", gh::carshow::flyer_text(show_plan_for(m, n))));
        else if (d == gh::carshow::show_day(n)) show_day_start(m, n);
    });
    // Shop growth Phase 2 (crew.h): hired mechanics. Their news waits and comes as one "Shop Floor" box at a calm
    // moment, so a hire finishing a job never pops up in the middle of your own work.
    std::vector<std::string> crew_news;
    Uint64 crew_news_at = 0;
    int crew_secs = 0;             // work-time seconds not yet given to the hires
    std::map<int, int> crew_idle;  // bay -> seconds a hire has stood there without a job
    auto crew_winter = [&] { const int mo = current_month(); return mo == 12 || mo == 1 || mo == 2; };
    // A plain random customer job for a hire (no story, special or one-off customer: those wait for you), its car
    // parked on the hire's bay floor.
    auto crew_job_for = [&](gh::Mechanic& m, int bay, const gh::Staff& who) {
        if (bay < 0 || bay >= m.bays || bay == m.bay) return false;
        std::vector<const gh::CarInfo*> pool = gh::random_job_pool(car_infos, std::min(who.rank, m.skill), true, current_month() == 12);
        pool.erase(std::remove_if(pool.begin(), pool.end(), [&](const gh::CarInfo* ci) {
            return !gh::vehicle_open(*ci, m) || !gh::vehicle_in_season(*ci, current_month()) || ci->id == gh::kSantaCarId ||
                   !gh::bays::fits(m, bay, gh::kind_key(*ci)); }), pool.end());
        for (int tries = 0; tries < 6 && !pool.empty(); ++tries) {
            const gh::CarInfo* ci = gh::pick_vehicle(pool, SDL_randf(), SDL_randf());
            gh::CarDef def;
            std::string err;
            if (!ci || !gh::load_cardef(pack_for(ci->folder), ci->folder, def, err) || def.parts.empty()) continue;
            gh::JobTuning tune{std::min(who.rank, 4), true, true, true, false, m.owner};
            auto job = gh::make_random_job(comment_book, def, [] { return SDL_randf(); }, tune);
            if (!job) continue;
            gh::Auto a(def);
            gh::setup_job_car(*job, a);
            gh::OwnedCar c;
            c.car_id = job->car_id;
            c.job_car = true;
            c.parked_bay = bay;
            c.paint = paint_colors.empty() ? 0 : int(gh::pick_arrival_paint({}, std::min(paint_colors.size(), gh::kChartColors), SDL_randf(), SDL_randf()));
            for (const auto& f : a.fitted()) c.parts.push_back({f.id, job->car_id, f.condition, f.wiggle, true, 0});
            c.kit = gh::has_kit(def);
            m.cars.push_back(c);
            { std::error_code ec; std::filesystem::remove(gh::u8path(paint_path(c)), ec); std::filesystem::remove(gh::u8path(paint_path(c) + ".finish.png"), ec); }
            if (int(m.bay_jobs.size()) < m.bays) m.bay_jobs.resize(size_t(m.bays));
            gh::BayJob bj;
            bj.job = gh::kRandomJobId;
            bj.random_job = gh::job_to_json(*job);
            bj.start_time = m.work_time;
            bj.start_bin = m.bank(job->car_id).bin;
            m.bay_jobs[size_t(bay)] = std::move(bj);
            const gh::crew::JobSize size = gh::crew::job_size(*job, def);  // the parts the job needs are bought now, as on yours
            gh::crew::start_work(m, bay, job->fee, size);
            if (size.cost > 0) { gh::add_stat(m, "spent", size.cost); gh::econ::book(m, gh::econ::line::crew_parts, -size.cost); }
            return true;
        }
        return false;
    };
    // The hire's job is done: their share, the rest yours, the car goes home.
    auto crew_job_done = [&](gh::Mechanic& m, int bay) {
        if (bay < 0 || bay >= int(m.bay_jobs.size())) return;
        gh::BayJob& bj = m.bay_jobs[size_t(bay)];
        const auto job = bj.job == gh::kRandomJobId && bj.random_job.is_object() ? gh::job_from_json(bj.random_job) : std::nullopt;
        float fee = job ? job->fee : gh::crew::work(m, bay).fee;
        const gh::crew::Paid p = gh::crew::job_paid(m, bay, fee);
        float yours = p.yours;
        const float sup = std::min(yours, gh::econ::supplies(fee));  // economy X2: their job used the shop's supplies too
        yours -= sup;
        gh::add_stat(m, "supplies", sup);
        gh::bills::on_fee(m, yours);
        m.cash += yours;
        gh::add_stat(m, "earned", yours);
        gh::econ::book(m, gh::econ::line::crew, yours);
        if (sup > 0) { gh::econ::book(m, gh::econ::line::crew, sup); gh::econ::book(m, gh::econ::line::supplies, -sup); }
        gh::add_stat(m, "crew_jobs");
        if (job) m.bank(job->car_id).bin = bj.start_bin;
        m.cars.erase(std::remove_if(m.cars.begin(), m.cars.end(), [&](const gh::OwnedCar& c) { return c.job_car && c.parked_bay == bay; }), m.cars.end());
        bj = {};
        const gh::CarInfo* ci = job ? gh::find_car(car_infos, job->car_id) : nullptr;
        crew_news.push_back(p.name + " finished the " + std::string(ci ? ci->name : "job") + " in Bay " + std::to_string(bay + 1) +
                            ": $" + money(fee) + ", $" + money(p.theirs) + " to them, $" + money(yours) + " to you" +
                            (sup > 0 ? " after $" + money(sup) + " of supplies." : "."));
        if (p.ranked_up)
            if (const gh::Staff* s = gh::crew::in_bay(m, bay))
                crew_news.push_back(s->name + " is " + std::string(std::string(gh::crew::rank_name(s->rank)).front() == 'E' ? "an " : "a ") +
                                    gh::crew::rank_name(s->rank) + " now.");
        if (p.asks_raise)
            if (const gh::Staff* s = gh::crew::in_bay(m, bay)) {
                const int fair = int(std::lround(gh::crew::fair_share(s->rank) * 100));
                show(gh::Dialog::confirm(gh::Dialog::Style::game, "A Word",
                     s->name + " asks for a raise to " + std::to_string(fair) + "% of each fee, what a " + gh::crew::rank_name(s->rank) +
                     " gets elsewhere. Say yes?", "crewraise:" + s->id));
            }
        if (!m.sandbox && bill_events) bill_events(m, gh::bills::settle(m));
    };
    // One second on the shop floor (Enhanced, not Sandbox or practice).
    auto crew_second = [&](gh::Mechanic& m) {
        gh::crew::fit_bays(m);
        if (gh::crew::crew(m).empty()) return;
        for (gh::Staff* s : gh::crew::crew(m)) {
            const int b = s->bay;
            if (b < 0 || b >= m.bays || b == m.bay) continue;
            if (gh::crew::work(m, b).bay >= 0) continue;
            const gh::bays::Info bi = gh::bays::info(m, b);
            if (bi.car_id >= 0 || bi.job_id >= 0) { crew_idle[b] = 0; continue; }  // something of yours is parked there
            if (++crew_idle[b] >= 45) { crew_idle[b] = 0; crew_job_for(m, b, *s); }
        }
        for (const auto& st : gh::crew::tick(m, m.bay, [] { return SDL_randf(); })) {
            const gh::Staff* s = gh::crew::in_bay(m, st.bay);
            if (st.botched) {
                m.cash -= st.botch_cost;
                gh::add_stat(m, "spent", st.botch_cost);
                gh::econ::book(m, gh::econ::line::crew_parts, -st.botch_cost);
                crew_news.push_back((s ? s->name : std::string("Your hire")) + " slipped up in Bay " + std::to_string(st.bay + 1) +
                                    " and had to redo part of the job. A new part cost $" + money(st.botch_cost) + ".");
            } else {
                crew_job_done(m, st.bay);
            }
        }
        if (!crew_news.empty() && !dlg.open() && !menu.open() && !shop.ratchet_on() && !job_showcase_until &&
            SDL_GetTicks() >= crew_news_at) {
            std::string t;
            for (const auto& n : crew_news) t += (t.empty() ? "" : "\n") + n;
            crew_news.clear();
            crew_news_at = SDL_GetTicks() + 60000;
            show(gh::Dialog::message(gh::Dialog::Style::game, "Shop Floor", t));
            save_mech_raw();
        }
    };
    // G3 hauling (haul.h): each game day new loads go up, drivers with an idle road-ready rig take the best one for
    // it (unless you pick them yourself), and rigs on the road come home, run late or break down. News goes in the
    // Shop Floor box with the crew's. A rig comes back with wear on a few parts (D2).
    gh::cal::on_new_day([&](gh::Mechanic& m, int d) {
        if (&m != mech() || !settings.updated() || !gh::haul::open(m)) return;
        auto rnd = [] { return SDL_randf(); };
        gh::haul::daily_board(m, d, current_month(), rnd);
        auto by_cn = [&](int cn) -> gh::OwnedCar* {
            for (auto& c : m.cars) if (c.career_num == cn) return &c;
            return nullptr;
        };
        if (!gh::haul::player_picks(m) || gh::haul::dispatcher(m)) {  // drivers pick, or the dispatcher does (F3)
            int out = int(gh::haul::trips(m).size());
            for (auto& c : m.cars) {
                if (out >= gh::haul::max_out(m, 0)) break;
                if (!haul_is_rig(c) || c.in_workshop || c.parked_bay >= 0 || gh::haul::on_road(m, c.career_num) || !haul_ready(c)) continue;
                const std::string drv = gh::haul::driver_of(m, c.career_num);
                if (drv.empty()) continue;
                int tcn = 0;
                const std::string tt = haul_trailer(m, c, tcn);
                const auto b = gh::haul::board(m);
                const int i = gh::haul::best_load(b, tt, haul_sleeper(c));
                if (i >= 0 && gh::haul::start(m, drv, c.career_num, tcn, b[size_t(i)].id, d)) {
                    ++out;
                    for (const auto& s : m.staff)
                        if (s.id == drv) crew_news.push_back(s.name + " took a load of " + b[size_t(i)].cargo + " to " + b[size_t(i)].to + ".");
                }
            }
        }
        const auto evs = gh::haul::day(m, d, rnd,
            [&](int cn) { const gh::OwnedCar* c = by_cn(cn); return c ? haul_condition(*c) : 1.0f; },
            [&](int cn) { const gh::OwnedCar* c = by_cn(cn); return !c || haul_condition(*c) >= 0.4f; },
            [&](int cn) {  // D4: aero parts on the rig and its trailer
                const gh::OwnedCar* c = by_cn(cn);
                if (!c) return 0.0f;
                int tcn = 0;
                haul_trailer(m, *c, tcn);
                return gh::haul::fuel_cut_for(haul_part_names(*c), tcn ? haul_part_names(*by_cn(tcn)) : std::vector<std::string>{});
            });
        for (const auto& e : evs) {
            m.cash += e.cash;
            if (e.cash > 0) gh::add_stat(m, "earned", e.cash); else if (e.cash < 0) gh::add_stat(m, "spent", -e.cash);
            if (e.kind == gh::haul::Event::Kind::back)
                if (gh::OwnedCar* c = by_cn(e.rig); c && !c->parts.empty()) {  // D2: worn brakes, tires, lights...
                    const int n = int(std::lround(e.wear * 6.0f));
                    for (int k = 0; k < n; ++k) {
                        auto& p = c->parts[size_t(SDL_rand(int(c->parts.size())))];
                        p.condition = std::max(0, p.condition - 1);
                    }
                }
            crew_news.push_back(e.text + (e.kind == gh::haul::Event::Kind::back ? " The shop made $" + money(e.cash) + "." : ""));
        }
        if (!evs.empty()) save_mech_raw();
    });
    gh::cal::on_new_week([&](gh::Mechanic& m, int d) {  // G3: driver ads and the weekly haul report
        if (&m != mech() || !settings.updated() || !gh::haul::open(m)) return;
        std::vector<std::pair<std::string, std::string>> faces;
        for (const auto& p : talk_lib.cast)
            if (p.has_role("driver") && !p.portraits.empty()) faces.push_back({p.id, p.name});
        const bool any_rig = std::any_of(m.cars.begin(), m.cars.end(), [&](const gh::OwnedCar& c) { return haul_is_rig(c); });
        if (any_rig) gh::haul::weekly_driver_ads(m, d, [] { return SDL_randf(); }, faces);
        int fresh = 0;
        for (const auto& a : gh::haul::driver_ads(m)) fresh += a.until == d + 10;
        if (fresh > 0) crew_news.push_back("Driver wanted: " + std::to_string(fresh) + (fresh == 1 ? " reply" : " replies") + ". Click Haul Board on a semi in the Truck Yard.");
        // B5 ranks, moving on, retiring; F3 the dispatcher's wage and replies (3+ rigs)
        if (gh::haul::dispatcher(m)) { m.cash -= gh::haul::kDispatcherWeek; gh::add_stat(m, "spent", gh::haul::kDispatcherWeek); }
        for (const auto& line : gh::haul::weekly_people(m, d, [] { return SDL_randf(); })) crew_news.push_back(line);
        {
            std::vector<std::pair<std::string, std::string>> dsp;
            for (const auto& p : talk_lib.cast)
                if (p.has_role("dispatcher") && !p.portraits.empty()) dsp.push_back({p.id, p.name});
            const int rigs = int(std::count_if(m.cars.begin(), m.cars.end(), [&](const gh::OwnedCar& c) { return haul_is_rig(c); }));
            const bool had = !gh::haul::dispatcher_ads(m).empty();
            gh::haul::weekly_dispatcher_ads(m, d, rigs, [] { return SDL_randf(); }, dsp);
            if (!had && !gh::haul::dispatcher_ads(m).empty()) crew_news.push_back("A dispatcher answered your ad. See the Haul Board.");
        }
        const auto r = gh::haul::weekly(m, d);
        if (r.loads > 0 || r.breakdowns > 0) {
            std::string t = "Haul report: " + std::to_string(r.loads) + (r.loads == 1 ? " load" : " loads") + (r.late ? ", " + std::to_string(r.late) + " late" : "") +
                            ". In $" + money(r.gross) + ", fuel $" + money(r.fuel) + ", drivers $" + money(r.wages) + (r.repairs > 0 ? ", road calls and fines $" + money(r.repairs) : "") +
                            ". The shop's share: $" + money(r.net) + ".";
            for (const auto& l : r.lines) t += "\n" + l;
            crew_news.push_back(t);
        }
        save_mech_raw();
    });
    gh::cal::on_new_week([&](gh::Mechanic& m, int d) {
        if (&m != mech() || !settings.updated()) return;
        const bool magazine = m.crew.is_object() && m.crew.value("magazine", false);
        if (magazine) { m.cash -= gh::crew::kMagazineCost; gh::add_stat(m, "spent", gh::crew::kMagazineCost); }
        // Word of mouth (P5) grows with the jobs you've done.
        const float rating = std::min(1.0f, float(m.completed_job_count()) / 60.0f);
        std::vector<gh::crew::OwnPerson> own;
        for (const auto& stem : gh::own_people_files(people_dir)) {
            gh::PersonLook pl;
            std::string err;
            if (gh::load_own_person(people_dir, stem, pl, err) && gh::person_in_crew(pl)) own.push_back({stem, gh::person_name(pl)});
        }
        const size_t before = gh::crew::ads(m).size();
        std::vector<gh::crew::Face> faces;  // the painted crew roster (rare hires come their own way)
        for (const auto& p : talk_lib.cast)
            if (p.kind == "crew" && p.has_role("crew") && !p.has_role("rare") && !p.portraits.empty())
                faces.push_back({p.id, p.name, p.has_role("seasoned")});
        if (m.bays > 1) gh::crew::weekly_ads(m, d, magazine, rating, crew_winter(), [] { return SDL_randf(); }, own, faces);
        const size_t now_ads = gh::crew::ads(m).size();
        int fresh = 0;
        for (const auto& a : gh::crew::ads(m)) fresh += a.until == d + 10;
        (void)before; (void)now_ads;
        if (fresh > 0) crew_news.push_back("Help Wanted: " + std::to_string(fresh) + (fresh == 1 ? " reply" : " replies") + " to your ad. Click CREW over the view.");
        for (const auto& id : gh::crew::weekly(m, d, [] { return SDL_randf(); }))
            for (const auto& s : m.staff)
                if (s.id == id) {
                    crew_news.push_back(s.name + " has handed in their notice. They're moving on to open a place of their own.");
                    gh::crew::leave(m, id, "moved on", d);
                    break;
                }
        for (const auto& id : gh::crew::retiring(m, d))
            for (const auto& s : m.staff)
                if (s.id == id) {
                    crew_news.push_back(s.name + " is retiring after " + std::to_string(s.jobs) + " jobs. Their picture goes up on the bay wall.");
                    gh::add_stat(m, "crew_retired");
                    gh::crew::leave(m, id, "retired", d);
                    break;
                }
    });
    auto run_shortcut = [&](const std::string& id) {
        const bool ws = ui.current_name() == "workshop";
        if (id == "stock_sheet") {  // Enhanced StoreRoom: the stock sheet from the Workshop, JunkYard, Catalog or Auction (K6)
            const std::string sc = ui.current_name();
            if (photo_mode || shop.ratchet_on() || job_showcase_until || (sc != "workshop" && sc != "junkyard" && sc != "catalog" && sc != "auction"))
                return false;
            return stock_open_sheet();
        }
        if (id == "manual") {
            if (photo_mode || shop.ratchet_on() || job_showcase_until) return false;
            return open_manual();
        }
        if (id == "logbook") {  // C4: the logbook of the vehicle in the Workshop, or the one shown in the lot
            gh::Mechanic* m = mech();
            if (!settings.updated() || !m || photo_mode || shop.ratchet_on() || job_showcase_until) return false;
            const gh::OwnedCar* c = nullptr;
            if (ws) c = m->workshop_car();
            else if (ui.current_name() == "carlot" && !lot_list_open) {
                const auto lot = m->lot_cars();
                if (lot_pos < lot.size()) c = lot[lot_pos];
            }
            if (!c || c->job_car) return false;
            const int num = c->career_num;
            if (!open_manual()) return false;
            manual.open_page("log:" + std::to_string(num));
            return true;
        }
        if (id == "records") {
            if (!settings.updated() || !mech() || photo_mode || shop.ratchet_on() || job_showcase_until) return false;
            records_refresh();
            menu.set_saves(in_sandbox ? std::vector<gh::SaveInfo>{} : gh::list_saves(mech_dir, mech()->slot));
            menu.open_records(menu_look());
            sounds.play("sound/Sound16/dialog/dialog8.wav");
            return true;
        }
        if (id == "photo") {
            if (photo_mode) { photo_mode = false; return true; }
            const bool lot_photo = ui.current_name() == "carlot" && settings.lot_updated() && !lot_overview && !lot_list_open;
            if (!(ws || lot_photo) || !car_state || shop.ratchet_on() || job_showcase_until) return false;
            photo_mode = true;
            photo_mode_since = SDL_GetTicks();
            if (lot_photo) return true;  // the lot camera already looks at the car
            photo_mode_since = SDL_GetTicks();
            // turn about the middle of what is drawn (the car's bounds also hold hidden pieces)
            gh::Vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f};
            for (const auto& dp : car.parts) {
                if ((dp.photo_model && !show_photo_model) ||
                    std::find(car_hidden.begin(), car_hidden.end(), dp.node) != car_hidden.end()) continue;
                gh::Vec3 plo, phi;
                if (!part_box(dp.node, plo, phi)) continue;
                lo = {std::min(lo.x, plo.x), std::min(lo.y, plo.y), std::min(lo.z, plo.z)};
                hi = {std::max(hi.x, phi.x), std::max(hi.y, phi.y), std::max(hi.z, phi.z)};
            }
            if (lo.x <= hi.x) cam.target = car_place.point((lo + hi) * 0.5f);
            return true;
        }
        if (id == "bay_prev" || id == "bay_next") {
            gh::Mechanic* m = mech();
            if (!ws || !m || photo_mode || dlg.open()) return false;
            const int n = gh::bays::count(*m, settings.updated());
            if (n < 2) return false;
            return switch_bay((m->bay + (id == "bay_next" ? 1 : n - 1)) % n);
        }
        if (id == "photo_take") {
            if (!photo_mode) return false;
            sounds.play("sound/Sound16/misc/camera.wav");
            photo_pending = true;
            return true;
        }
        static const char* views[] = {"view_reset", "view_front", "view_side", "view_top", "view_low"};
        for (int v = 0; v < 5; ++v)
            if (id == views[v]) {
                if (ui.current().view3d.w <= 0 || ui.current_name() == "junkyard" || ui.current_name() == "editor" ||
                    ui.current_name() == "modeler") return false;
                cam_preset(v);
                return true;
            }
        if (photo_mode) return false;  // no buttons in photo mode
        if (id == "condition") return ws && car_state && click_action("show_condition");
        if (id == "tab_complete") return ws && click_action("view_complete");
        if (id == "tab_engine") return ws && click_action("view_engine");
        if (id == "tab_body") return ws && click_action("view_body");
        if (id == "tab_gear") return ws && click_action("view_running_gear");
        if (id == "tab_interior") return ws && car_state && settings.updated() && !car_def.interior.empty() && click_action("view_interior");
        if (id == "jobhelp") return ws && click_action("get_a_job");
        if (id == "workshop" || id == "catalog" || id == "carlot" || id == "junkyard" || id == "auction")
            return click_action("goto:" + id);
        return false;
    };
    // Window pixels -> 640x480 units. While a pop-up box or the menu is up, everything sits in the middle.
    auto to_view = [&](float wx, float wy) {
        const SDL_FPoint c = draw.window_to_canvas(wx, wy);
        if (keypic.is_open()) return c;  // the keyboard picture is laid out on the whole canvas
        const bool list_up = (ui.current_name() == "editor" && editor.picker_open) || (ui.current_name() == "modeler" && modeler.picker_open && !modeler.picker_beside()) ||
                             (ui.current_name() == "carlot" && lot_list_open) || stock_open || haul_map_open;
        if (dlg.open() || menu.open() || manual.is_open() || list_up) return SDL_FPoint{c.x - draw.layout.centre_dx(), c.y};
        return draw.layout.to_classic(c);
    };
    for (int n = 0; running; ++n) {
        sounds.update();
        if (lot_photo_wanted) { lot_photo_wanted = false; run_shortcut("photo"); }
        if (ui.current_name() == "signin")  // Sandbox buttons follow the badge (and the game mode)
            for (int r = 0; r < gh::Mechanic::kMaxSlots; ++r)
                if (gh::Button* b = ui.find_in("signin", "sandbox_" + std::to_string(r)))
                    b->hidden = !(settings.updated() && roster.at(r) && gh::badge_earned(*roster.at(r), "legend"));
        // First launch: Enhanced or Original, asked once over the sign-in screen (not in scripted test runs).
        if (ask_game && SDL_GetTicks() >= splash_until && pending_signin < 0 && ui.current_name() == "signin" &&
            !menu.open() && !dlg.open()) {
            ask_game = false;
            menu.open_setup(gh::GameMenu::Look::signin, settings);
        }
        if (pending_signin >= 0 && loading_shown) {
            sign_in(pending_signin);
            pending_signin = -1;
            loading_shown = false;
        }
        {   // Screen sounds: the car lot's field with crows and passing cars (0x42880b / 0x428b94), the
            // auction crowd (0x423b6d); a pop-up box opening and closing (dialog8 / dialog9, 0x45a04a).
            static const char* kField = "sound/Sound16/ambient/field1.wav";
            static const char* kChatter = "sound/Sound16/misc/chatter.wav";
            const std::string& now_screen = ui.current_name();
            if (now_screen != ambient_screen && SDL_GetTicks() >= splash_until) {
                if (now_screen == "signin") sounds.music("sound/Sound16/music/loop1.wav", true);
                else if (now_screen == "credits") sounds.music("sound/Sound16/music/loop4.wav", true);
                else if (now_screen == "workshop") sounds.stop_music();
                sounds.stop(kField);
                sounds.stop(kChatter);
                if (now_screen == "carlot") {
                    sounds.loop(kField);
                    crow_at = SDL_GetTicks() + Uint64(SDL_randf() * 30000.0f);
                    depart_at = SDL_GetTicks() + Uint64(SDL_randf() * 40000.0f);
                } else if (now_screen == "auction") {
                    sounds.loop(kChatter);
                } else if (now_screen == "workshop") {
                    shop_life_at = SDL_GetTicks() + 120000 + Uint64(SDL_randf() * 120000.0f);  // sparse: the original workshop is silent
                }
                ambient_screen = now_screen;
            }
            for (size_t i = 0; i < later_sounds.size();) {  // the sounds that follow another, when their time comes
                if (now_screen != "workshop") { later_sounds.clear(); break; }
                if (SDL_GetTicks() >= later_sounds[i].first) {
                    sounds.play(later_sounds[i].second);
                    later_sounds.erase(later_sounds.begin() + long(i));
                } else ++i;
            }
            if (now_screen == "workshop" && settings.updated() && SDL_GetTicks() >= shop_life_at) {
                // Enhanced: once in a while a short far-off sound from outside the garage (a dog, birds, a horn).
                static const std::vector<std::string> life = gh::sound_takes(pack, "ambient", "workshop");
                if (!life.empty()) sounds.play(life[size_t(SDL_rand(Sint32(life.size())))]);
                shop_life_at = SDL_GetTicks() + 180000 + Uint64(SDL_randf() * 180000.0f);
            }
            if (now_screen == "modeler" && settings.updated()) {
                // Enhanced: a piece clunks into place when one is added, and comes off with a clink.
                const size_t n = modeler.doc.pieces.size();
                if (modeler.doc.name == modeler_seen_name && n != modeler_seen_pieces)
                    sounds.play(n > modeler_seen_pieces ? "sound/extra/modeler_add.wav" : "sound/extra/modeler_remove.wav");
                modeler_seen_name = modeler.doc.name;
                modeler_seen_pieces = n;
            } else {
                modeler_seen_name = "\x01";  // re-synced on the next modeler frame
            }
            if (SDL_GetTicks() >= splash_until && (now_screen != place_screen || SDL_GetTicks() >= place_checked)) {
                // N6 (Enhanced): each place's quiet beds (rain on a wet day, crickets at night...) and now and then a
                // short far-off sound. Looked at again every 30 s so the rain or the night comes in while you stay.
                if (SDL_GetTicks() >= clock_checked) { read_clock(); clock_checked = SDL_GetTicks() + 5000; }
                const bool wet = weather_today && gh::season_snow(clock_month) < 0.5f;
                const bool night = gh::outdoor_light(clock_hour).lamps > 0.3f;
                const std::string holiday = gh::talk::holiday_mode() == gh::talk::HolidayMode::off ? std::string() : gh::talk::When::now().holiday();
                gh::PlaceSounds want = gh::place_sounds(pack, now_screen, settings.updated(), wet, night, holiday);
                if (!(want == place_now) || now_screen != place_screen) {
                    for (const auto& b : place_now.beds)
                        if (std::find(want.beds.begin(), want.beds.end(), b) == want.beds.end()) sounds.stop(b);
                    for (const auto& b : want.beds) sounds.loop(b);
                    if (!want.shots.empty())
                        place_shot_at = SDL_GetTicks() + Uint64((want.gap_min + SDL_randf() * (want.gap_max - want.gap_min)) * 1000.0f);
                    place_now = want;
                }
                place_screen = now_screen;
                place_checked = SDL_GetTicks() + 30000;
            }
            if (!place_now.shots.empty() && SDL_GetTicks() >= place_shot_at) {
                sounds.play(place_now.shots[size_t(SDL_rand(Sint32(place_now.shots.size())))]);
                place_shot_at = SDL_GetTicks() + Uint64((place_now.gap_min + SDL_randf() * (place_now.gap_max - place_now.gap_min)) * 1000.0f);
            }
            if (now_screen == "carlot") {
                Uint64 t = SDL_GetTicks();
                if (place_now.quiet_crows) crow_at = t + 30000;  // crows sleep at night; owls take over (N6)
                if (t >= crow_at) {
                    sounds.play((++crow_count & 1) ? "sound/Sound16/ambient/crow1.wav" : "sound/Sound16/ambient/crow2.wav");
                    crow_at = t + Uint64(SDL_randf() * 30000.0f);
                }
                if (t >= depart_at) {
                    sounds.play("sound/Sound16/ambient/cardepart.wav");
                    depart_at = t + Uint64(SDL_randf() * 40000.0f);
                }
            }
            if (dlg.open() != dialog_was_open) {
                sounds.play(dlg.open() ? "sound/Sound16/dialog/dialog8.wav" : "sound/Sound16/dialog/dialog9.wav");
                dialog_was_open = dlg.open();
            }
        }
        if (static bool finish_once = false; !finish_once && std::getenv("GH_FINISH") && !dlg.open() && mech() && mech()->job >= 0 &&
                                              ui.current_name() == "workshop") {
            finish_once = true;  // tests and Manual pictures: the job on hand is paid now, as if it were done
            finish_job();
        }
        if (drive_out_at) {  // N10: the camera swings round behind the car, inside the bay, facing the door
            const gh::BayDoor door = gh::bay_door(car.min, car.max, bay_floor_y);
            const float cx = (car.min.x + car.max.x) * 0.5f;
            const float back_wall = cx + (cx - door.x);           // the room is as long behind the car as in front
            const DriveStyle& ds = kDriveStyles[drive_style];
            const float ms = float(drive_elapsed());
            const float orbit = std::clamp((ms - 1000.0f) / float(ds.total - 1000), 0.0f, 1.0f);
            const float oe = orbit * orbit * (3 - 2 * orbit);
            // the camera stands inside the bay (walls stay up, the outside only shows through the door): a high back
            // corner (hop), low at the back wall (peel-out), or walking along the side wall from the door end to the
            // back corner while it follows the car (proud roll)
            const float half_z = std::max(3.0f * 64.0f, (car.max.z - car.min.z) * 0.5f + 1.8f * 64.0f);
            const float ceiling = bay_floor_y + std::max(3.6f * 64.0f, (car.max.y - bay_floor_y) + 1.2f * 64.0f);
            const float cz = (car.min.z + car.max.z) * 0.5f, mid_y = bay_floor_y + (car.max.y - bay_floor_y) * 0.45f;
            gh::Vec3 eye, aim{door.x + (cx - door.x) * 0.45f, mid_y, cz};
            if (drive_style == 0) {
                eye = {back_wall - 45.0f, ceiling - 45.0f, cz + half_z - 45.0f};
            } else if (drive_style == 1) {
                // from the door-end corner, watching the back wheels smoke, then it blasts past toward the door
                eye = {door.x + 55.0f, bay_floor_y + (car.max.y - bay_floor_y) * 1.2f, cz + half_z - 40.0f};
                aim = {std::max(door.x + 120.0f, car.max.x - (car.max.x - car.min.x) * 0.3f - drive_dist_now),
                       bay_floor_y + (car.max.y - bay_floor_y) * 0.35f, cz};
            } else {
                const gh::Vec3 a{door.x + 70.0f, bay_floor_y + (car.max.y - bay_floor_y) * 1.5f, cz + half_z - 40.0f};
                const gh::Vec3 b{back_wall - 45.0f, ceiling - 60.0f, cz + half_z - 50.0f};
                eye = a + (b - a) * oe;
                aim = {std::max(door.x - 40.0f, cx - drive_dist_now), mid_y, cz};
            }
            const gh::Vec3 dv = eye - aim;
            const float dist = std::max(40.0f, gh::length(dv));
            const float yaw = std::atan2(dv.z, dv.x), pitch = std::asin(std::clamp(dv.y / dist, -1.0f, 1.0f));
            const float room = dist;
            const float k = std::clamp(ms / 1000.0f, 0.0f, 1.0f);
            const float e = k * k * (3 - 2 * k);
            const float dy = std::remainder(yaw - drive_cam_from[0], 6.2831853f);
            cam.yaw = drive_cam_from[0] + dy * e;
            cam.pitch = drive_cam_from[1] + (pitch - drive_cam_from[1]) * e;
            cam.distance = drive_cam_from[2] + (dist - drive_cam_from[2]) * e;
            cam.target = drive_target_from + (aim - drive_target_from) * e;
            cam.fov_y = drive_cam_from[3] + (0.98f - drive_cam_from[3]) * e;  // a wider lens inside the small bay
        }
        if (job_showcase_until) {  // the finished car turns on its own
            const Uint64 now = SDL_GetTicks();
            cam.yaw += 1.2566f * float(now - job_showcase_last) / 1000.0f;
            job_showcase_last = now;
            if (now >= job_showcase_until || ui.current_name() != "workshop") { job_showcase_until = 0; finish_job(); }
        }
        {   // Enhanced: each car keeps its last workshop view and tab, and gets them back when it returns to the floor
            gh::Mechanic* vm = settings.updated() && ui.current_name() == "workshop" && car_is_workshop && car_gpu ? mech() : nullptr;
            gh::OwnedCar* wc = vm ? vm->workshop_car() : nullptr;
            if (wc && (!view_was_on || wc != view_car)) {
                if (wc->view_dist > 0 && !job_showcase_until && !ratchet_zoomed) {
                    cam.yaw = wc->view_yaw;
                    cam.pitch = std::clamp(wc->view_pitch, gh::Camera::kMinPitch, gh::Camera::kMaxPitch);
                    cam.distance = std::clamp(wc->view_dist, cam.min_distance, cam.max_distance);
                    const gh::Job* vj = job_by_id(vm->job);
                    if (wc->view_tab != shop.tab && (!vj || vj->legal[size_t(wc->view_tab)])) set_tab(wc->view_tab);
                }
            } else if (wc && !job_showcase_until && !ratchet_zoomed) {
                wc->view_yaw = cam.yaw;
                wc->view_pitch = cam.pitch;
                wc->view_dist = cam.distance;
                wc->view_tab = shop.tab;
            }
            view_was_on = wc != nullptr;
            view_car = wc;
        }
        if (drive_out_test && !drive_out_at && !job_car_leaving && ui.current_name() == "workshop" && car_gpu)
            job_car_leaving = true;
        if (job_car_leaving && !dlg.open() && later.empty()) {
            const Uint64 now = SDL_GetTicks();
            if (!drive_out_at && settings.updated() && settings.workshop_bay() && ui.current_name() == "workshop" &&
                car_gpu && ((car_state && car_is_workshop) || drive_out_test) && !dyno_bay_on && !in_practice && r3d.ok()) {
                drive_out_at = now;
                drive_out_skip = false;
                drive_style = int(SDL_rand(3));
                if (const char* ds = std::getenv("GH_TEST_DRIVE_STYLE")) drive_style = std::clamp(std::atoi(ds), 0, 2);
                drive_wheel_parts = drive_wheels(drive_wheel_r);
                drive_cam_from[0] = cam.yaw; drive_cam_from[1] = cam.pitch; drive_cam_from[2] = cam.distance; drive_cam_from[3] = cam.fov_y;
                drive_target_from = cam.target;
                if (car_state && gh::kind_profile(car_def).engine) {  // it starts up first (campers and trailers are towed out quietly)
                    const std::string own = gh::engine_start_sound(pack, gh::engine_type(car_state->def()), gh::EngineStart::runs,
                                                                   gh::engine_condition(*car_state), unsigned(SDL_rand(1 << 20)));
                    if (!engine_sound_now.empty()) sounds.stop(engine_sound_now);
                    engine_sound_now = own;
                    sounds.play(!own.empty() ? own : "sound/Sound16/misc/carstart.wav");
                    engine_until = now + kDriveStyles[drive_style].roll_from;
                }
                const Uint64 roll = kDriveStyles[drive_style].roll_from;
                if (drive_style == 0) {  // beep beep
                    later_sounds.push_back({now + 1250, "sound/Sound16/job/bepbeep.wav"});
                    later_sounds.push_back({now + roll - 150, "sound/Sound16/ambient/cardepart.wav"});
                } else if (drive_style == 1) {
                    later_sounds.push_back({now + roll - 250, "sound/Sound16/misc/zoom2.wav"});
                    later_sounds.push_back({now + roll - 100, "sound/Sound16/ambient/cardepart.wav"});
                } else {
                    later_sounds.push_back({now + roll - 200, "sound/Sound16/ambient/cardepart.wav"});
                }
            } else if (!drive_out_at || drive_out_skip || (!drive_out_test && drive_elapsed() >= kDriveStyles[drive_style].total) || ui.current_name() != "workshop") {
                if (drive_out_at && !engine_sound_now.empty()) { sounds.stop(engine_sound_now); engine_sound_now.clear(); }
                if (drive_out_at) { cam.yaw = drive_cam_from[0]; cam.pitch = drive_cam_from[1]; cam.distance = drive_cam_from[2]; cam.target = drive_target_from; cam.fov_y = drive_cam_from[3]; }
                drive_out_at = 0;
                bay_xf.clear();
                job_car_leaving = false;
                show_mech_car();
            }
        }
        if (!dlg.open() && !menu.open() && ui.current_name() == "workshop" && !job_car_leaving) { check_job(); check_complete(); }
        {   // While on a job, only the customer's allowed tabs work; Get A Job opens Job Help.
            const gh::Mechanic* m = mech();
            const gh::Job* j = m ? job_by_id(m->job) : nullptr;
            const char* tabs[4] = {"view_complete", "view_engine", "view_body", "view_running_gear"};
            for (int t = 0; t < 4; ++t)
                if (gh::Button* b = ui.find(tabs[t])) b->disabled = j && !j->legal[size_t(t)];
        }
        if (ui.current_name() == "workshop") {
            // Tool buttons per tab (0x41cd57): Complete has the wrench, Camera, Model in Photo (only for cars with
            // a model) and Start Engine; Engine the wrench and Start Engine; Body the wrench and Body Paint;
            // Running Gear the wrench. No car, no tools.
            bool has_car = car_state != nullptr;
            bool has_model = std::any_of(car.parts.begin(), car.parts.end(), [](const gh::DrawPart& d) { return d.photo_model; });
            int t = shop.tab;
            auto show_tool = [&](const char* id, bool on) { if (gh::Button* b = ui.find(id)) b->hidden = !(has_car && on); };
            // On a job only the wrench and Start Engine (Complete / Engine tabs).
            const gh::Mechanic* tm = mech();
            bool job_on = tm && job_by_id(tm->job);
            show_tool("impact_wrench", true);
            show_tool("camera", t == 0 && !job_on);
            show_tool("model_in_photo", t == 0 && has_model && !job_on);
            const bool no_engine = has_car && settings.updated() && !gh::kind_profile(car_def).engine;
            show_tool("start_engine", (t == 0 || t == 1) && !no_engine);
            show_tool("test_lights", (t == 0 || t == 2) && no_engine);  // campers: no engine, the lights get tested instead
            if (gh::Button* b = ui.find("view_interior")) b->hidden = !(has_car && settings.updated() && !car_def.interior.empty());
            show_tool("body_paint", t == 2 && !job_on && !shop.interior);  // not on the INTERIOR tab
            if (gh::Button* b = ui.find("model_in_photo")) b->selected = show_photo_model;
            if (gh::Button* b = ui.find("impact_wrench")) b->selected = shop.wrench;
            if (gh::Button* b = ui.find("body_paint")) b->selected = paint_picker;
            if (gh::Button* b = ui.find("camera")) b->selected = camera_mode;
            // Side and travel buttons (0x4141a0, 0x414c41): no car grays Show Condition, Put Car In Lot, Catalog,
            // Auction Car and Go To JunkYard; a job grays Put Car In Lot, Auction Car, Get A Job (Job Help is the
            // tab on the view), Go To Car Lot and Go To Auction.
            const gh::Mechanic* wm = mech();
            bool on_job = wm && job_by_id(wm->job);
            auto gray = [&](const char* id, bool off) { if (gh::Button* b = ui.find(id)) b->disabled = off; };
            gray("show_condition", !has_car);
            gray("catalog", !has_car);
            gray("go_junkyard", !has_car);
            gray("put_car_in_lot", !has_car || on_job);
            gray("auction_car", !has_car || on_job);
            gray("get_a_job", on_job);
            gray("go_carlot", on_job);
            gray("go_auction", on_job);
            // A tool whose button went away is put down.
            if (!has_car || t != 0 || job_on) camera_mode = false;
            if (!has_car || t != 2 || job_on) paint_picker = false;
            // The wrench is in hand whenever no other tool is (0x41cd57 picks it on every tab).
            shop.wrench = has_car && !camera_mode && !paint_picker && decal_mode == 0;
            if (shop.ratchet_on() && (!has_car || !shop.wrench)) { shop.cancel_ratchet(*car_state); ratchet_done(); }
        }
        if (shop.ratchet_on() && (ui.current_name() != "workshop" || !car_state)) {
            if (car_state) shop.cancel_ratchet(*car_state); else shop.ratchet = {};
            ratchet_done();
        }
        // Typing only while a box asks for it.
        bool want_text = (dlg.open() && dlg.purpose().rfind("new:", 0) == 0) || (ui.current_name() == "editor" && (editor.typing() || editor.picker_open)) ||
                         (ui.current_name() == "modeler" && modeler.picker_open && settings.updated()) ||
                         (ui.current_name() == "modeler" && modeler.typing()) || (ui.current_name() == "catalog" && find_typing) ||
                         manual.typing();
        menu.set_manual(manual_on());  // the Esc menu's Manual button and the sign-in MANUAL plate: Enhanced only
        if (gh::Button* mb = ui.find_in("signin", "manual")) mb->hidden = !manual_on();
        if (gh::Button* pb = ui.find_in("auction", "place_bid")) pb->hidden = show_run.on;  // car show: no bidding
        if (drag_held && (ui.current_name() != "workshop" || !car_state)) { drag_row = -1; drag_held = false; }
        if (gh::Button* cb = ui.find_in("signin", "continue")) {
            const int r = settings.last_mechanic;
            cb->hidden = !settings.updated() || r < 0 || r >= gh::Mechanic::kMaxSlots || !roster.at(r);
        }
        if (manual.is_open() && !manual_on()) manual.close();
        if (ui.current_name() != "catalog" && (find_typing || !catalog.find.empty())) { find_typing = false; catalog.find.clear(); }
        if (ui.current_name() == "modeler" && modeler_built != modeler.version()) modeler_build(false);
        if (ui.current_name() == "editor") {  // the editor's SAVE button, and the 3D view after a change
            if (gh::Button* b = ui.find("editor_save_own")) b->disabled = !((editor.editable() || editor.addons()) && editor.dirty());
            if (editor.selected != editor_seen_selected) {  // turn toward the chosen part, or back to the whole car
                editor_seen_selected = editor.selected;
                gh::Vec3 lo, hi;
                if (editor.selected >= 0 && part_box(editor.def().parts[size_t(editor.selected)].mesh, lo, hi)) {
                    float r = std::max(car.radius() * 0.25f, gh::length(hi - lo) * 0.5f);
                    cam.target = car_place.point((lo + hi) * 0.5f);
                    cam.min_distance = std::min(cam.min_distance, r * 1.2f);
                    cam.distance = std::clamp(r * 3.0f, cam.min_distance, cam.max_distance);
                } else if (editor.selected < 0 && car_gpu) {
                    float yaw = cam.yaw, pitch = cam.pitch;
                    place_car();
                    cam.yaw = yaw; cam.pitch = pitch;
                }
            }
            static unsigned seen_version = 0;
            if (editor.version() != seen_version) {
                seen_version = editor.version();
                if (editor.geometry_key() != editor_geo_key) {  // an add-on part moved, turned, sized or copied
                    editor_geo_key = editor.geometry_key();
                    editor.build_model(car);
                    car_gpu = r3d.ok() ? r3d.upload(car) : nullptr;
                }
                editor_stock_hidden();
                editor_refresh_hidden();
            }
        }
        if (want_text != text_on) {
            text_on = want_text;
            text_on ? SDL_StartTextInput(win) : SDL_StopTextInput(win);
        }
        // Time on the job: the mechanic's total and the workshop car's repair time, in whole seconds.
        Uint64 now = SDL_GetTicks();
        const bool away = settings.pause_unfocused && window_away;  // Pause When Away
        gh::Workshop::colorblind = settings.colorblind;
        gh::set_job_timers(gh::job_timers_from(settings.timers_for(mech() && mech()->owner)));  // A2 Job Timers (Owner mode: Normal)
        auction.set_pace(gh::auction_pace());
        if (auto_yes && dlg.open()) { auto_yes = false; dialog_answer(dlg.key(SDLK_RETURN)); }
        auto_yes = false;
        if (gh::Mechanic* m = mech(); m && !menu.open() && !manual.is_open() && !away) {  // the Esc menu (or the window in the background) pauses the clock
            time_ms += now - last_tick;
            while (time_ms >= 1000) {
                time_ms -= 1000;
                ++m->work_time;
                ++crew_secs;
                if (gh::OwnedCar* c = m->workshop_car(); c && ui.current_name() == "workshop") ++c->repair_time;
            }
            if (settings.updated() && !m->sandbox && !in_practice) gh::cal::tick(*m);  // shop growth: bills and holidays run on game days
            for (; crew_secs > 0; --crew_secs)  // hires at work, one step per second of work time
                if (settings.updated() && !m->sandbox && !in_practice) crew_second(*m);
        }
        // Enhanced: the customer phones mid-job with one more wish (D3), once per job.
        if (talk_on() && !dlg.open() && !menu.open() && random_job && car_state && car_def.id == random_job->car_id &&
            ui.current_name() == "workshop" && !job_showcase_until && !job_car_leaving) {
            gh::Mechanic* m = mech();
            if (m && m->job == gh::kRandomJobId && gh::talk::call_due(*random_job, m->work_time - m->job_start_time)) {
                random_job->talk["called"] = true;  // whatever comes of it, they only call once
                m->random_job = gh::job_to_json(*random_job);
                auto st = gh::talk::State::from_json(m->talk);
                sale_refresh();
                std::optional<gh::Job> wish;
                for (int tries = 0; tries < 6 && !wish; ++tries) {
                    gh::Job c = *random_job;
                    const size_t n = c.extras.size();
                    const std::string before = c.request();
                    gh::add_extras(c, car_def, decal_sale, std::max(m->skill, 2), talk_rnd,
                                   [&](const std::string& k, const std::map<std::string, std::string>& sl, const std::string& line) {
                                       return gh::talk::extra_line(talk_lib, st, c, k, sl, line, talk_rnd); }, 1);
                    if (c.extras.size() == n) continue;
                    const auto kind = c.extras.back().kind;  // something to do now: not a part that should have come fitted, not a timer
                    if (kind == gh::Job::Extra::remove || kind == gh::Job::Extra::deadline) continue;
                    if (kind == gh::Job::Extra::upgrade || kind == gh::Job::Extra::wheels || kind == gh::Job::Extra::perf) c.allow_custom = true;
                    wish = c;
                    std::string said = c.request().size() > before.size() ? c.request().substr(before.size()) : std::string();
                    while (!said.empty() && said[0] == ' ') said.erase(0, 1);
                    const float pay = c.extras.back().pay;
                    for (auto& ph : wish->phases) if (ph.type == 0) { ph.text = before; break; }  // the request stays as it was asked
                    call_job = wish;
                    auto in = talk_input(gh::find_car(car_infos, c.car_id), &car_def);
                    sounds.play("sound/Sound16/job/bepbeep.wav");
                    show(gh::Dialog::confirm(gh::Dialog::Style::game, "Phone Call", gh::talk::call_text(talk_lib, st, c, said, pay, in, talk_rnd), "phonecall"));
                }
                m->talk = st.to_json();
                save_mech_raw();
            }
        }
        if (glide_t < 1) {  // the lot camera gliding to its next view
            glide_t = std::min(1.0f, glide_t + std::min(float(now - last_tick) / 1000.0f, 0.1f) / 0.75f);
            const float t = glide_t * glide_t * (3 - 2 * glide_t);
            cam = glide_to;
            cam.target = glide_from.target + (glide_to.target - glide_from.target) * t;
            cam.distance = glide_from.distance + (glide_to.distance - glide_from.distance) * t;
            cam.yaw = glide_from.yaw + std::remainder(glide_to.yaw - glide_from.yaw, 6.2831853f) * t;
            cam.pitch = glide_from.pitch + (glide_to.pitch - glide_from.pitch) * t;
            if (ui.current_name() != "carlot") glide_t = 1;
        }
        if (ui.current_name() == "auction" && settings.auction_updated() && !menu.open() && !manual.is_open() && !away) {  // the turntable
            const float dt = std::min(float(now - last_tick) / 1000.0f, 0.1f);
            if (turning) stage_hold = 6;  // the player is turning the view: hold still a while
            else if (stage_hold > 0) stage_hold -= dt;
            else stage_turn = std::fmod(stage_turn + 0.22f * dt, 6.2831853f);
            if (const char* t = std::getenv("GH_STAGE_TURN")) stage_turn = float(std::atof(t));  // screenshots: hold this turn
        }
        if (static bool show_test = std::getenv("GH_CAR_SHOW") != nullptr;  // tests and Manual shots: show day now
            show_test && mech() && settings.updated() && ui.current_name() == "workshop" && !dlg.open() && !menu.open()) {
            show_test = false;
            show_day_start(*mech(), gh::carshow::next_show(gh::cal::day(*mech())));
        }
        if (show_run.on && ui.current_name() == "auction" && !dlg.open() && !menu.open() && !manual.is_open() && !away &&
            now - show_run.shown_at > kShowEntryMs && !std::getenv("GH_SHOW_HOLD")) {  // the next entrant, or the results (GH_SHOW_HOLD: shots)
            if (show_run.at + 1 >= show_run.all.size()) show_finish();
            else { ++show_run.at; show_present(); }
        }
        if (ui.current_name() == "auction" && auction.open() && !dlg.open() && !menu.open() && !manual.is_open() && !away) {
            auction.tick(float(now - last_tick) / 1000.0f, rnd);
            if (auction.price() != auction_last_price) {  // someone on the floor bid
                static const char* calls[] = {"bid1", "bid4", "bid6", "bid7", "bid8", "bid9", "bida", "bidd", "bide", "bidf"};
                if (!auction.player_high()) {
                    sounds.play(std::string("sound/Sound16/auction/") + calls[size_t(SDL_rand(10))] + ".wav");
                    const int who = auction.high_bidder();
                    if (settings.auction_updated() && scene_gpu && who >= 1 && who <= 4) {  // that bidder's paddle goes up
                        bid_raise[who - 1] = gh::kPaddleUp;
                        sounds.play("sound/extra/bid_paddle.wav");
                        const gh::Vec3 at = chair_world(who - 1);  // the staff point at them, neighbors glance over
                        staff.bid(staff_dir(0, at), staff_dir(1, at));
                        const float bx = gh::kHallChairs[size_t(who - 1)].x + gh::kHallChairs[size_t(who - 1)].width * 0.5f;
                        for (auto& cs : crowd_seats) {
                            if (cs.chair == who - 1 || SDL_rand(10) < 4) continue;
                            const float cx = gh::kHallChairs[size_t(cs.chair)].x + gh::kHallChairs[size_t(cs.chair)].width * 0.5f;
                            cs.glance_t = 0;
                            cs.glance_dir = (bx < cx ? 1.0f : -1.0f) * (0.45f + 0.3f * SDL_randf());
                        }
                    }
                }
                auction_last_price = auction.price();
            }
            if (auction.open() && auction.has_bids()) {  // going once, going twice
                const float left = auction.time_left() / auction.going();
                stage_call = left < 1.0f / 3 ? 2 : left < 2.0f / 3 ? 1 : 0;
            }
            if (!auction.open()) auction_closed();
        }
        for (float& t : bid_raise) t = std::max(0.0f, t - float(now - last_tick) / 1000.0f);
        if (ui.current_name() == "auction" && settings.auction_updated() && !menu.open() && !away) {  // the hall's people
            const float dt = std::min(float(now - last_tick) / 1000.0f, 0.1f);
            for (auto& cs : crowd_seats) cs.glance_t += dt;
            if (stage_call != staff_call_seen) {
                staff_call_seen = stage_call;
                if (stage_call == 1) staff.call(gh::AuctionStaff::Call::once);
                else if (stage_call == 2) staff.call(gh::AuctionStaff::Call::twice);
                else if (stage_call == 0) staff.call(gh::AuctionStaff::Call::none);
            }
            staff.talking = auction.open();
            staff.tick(dt);
            if (const char* demo = std::getenv("GH_AUCTION_POSE")) {  // screenshots: hold a moment (bidN, twice, sold)
                const std::string d = demo;
                if (d.rfind("bid", 0) == 0 && d.size() == 4) {
                    const int k = std::clamp(d[3] - '1', 0, 3);
                    bid_raise[k] = gh::kPaddleUp * 0.5f;
                    if (staff.t - staff.point_at > 0.5f) {
                        const gh::Vec3 at = chair_world(k);
                        staff.bid(staff_dir(0, at), staff_dir(1, at));
                        staff.point_at = staff.t - 0.5f;
                    }
                } else if (d == "twice") {
                    staff.call(gh::AuctionStaff::Call::twice);
                } else if (d == "sold" && staff.bang < 0 && staff.t > 2) {
                    staff.sold();
                }
            }
        }
        if (!dlg.open() && !menu.open() && mech() && (ui.current_name() == "workshop" || ui.current_name() == "carlot")) {
            if (buyer_moment && ui.current_name() == "workshop" && !job_showcase_until) {
                buyer_moment = false;
                buyer_check();
                if (!dlg.open()) pile_check();  // no buyer: maybe someone wants a part from the sell pile
            }
            static Uint64 deal_last = 0;  // a waiting buyer comes for the car once its change is done
            if (now - deal_last > 1000) { deal_last = now; deal_check(); }
        }
        if (inspect_until && now >= inspect_until) {  // the quick look is over
            inspect_until = 0;
            if (ui.current_name() == "auction") sounds.play("sound/Sound16/misc/condition2.wav");
        }
        if (auction_hold_until && ui.current_name() != "auction") auction_hold_until = 0;
        else if (auction_hold_until && now >= auction_hold_until && !dlg.open()) auction_next();
        last_tick = now;
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (drive_out_at && (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN || ev.type == SDL_EVENT_KEY_DOWN ||
                                 ev.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN)) {
                drive_out_skip = true;  // N10: skip the drive-out
                continue;
            }
            switch (ev.type) {
                case SDL_EVENT_QUIT: running = false; break;
                case SDL_EVENT_MOUSE_MOTION:
                    if (!fixed_pointer) {
                        mouse = to_view(ev.motion.x, ev.motion.y);
                        mouse_c = draw.window_to_canvas(ev.motion.x, ev.motion.y);
                        mouse_c_set = true;
                    }
                    ui.mouse_move(mouse.x, mouse.y);
                    keypic.mouse_move(mouse.x, mouse.y);
                    if (turning) (store_walk_on() ? store_cam : cam).drag(ev.motion.xrel, ev.motion.yrel);
                    if (plan_open && plan_drag >= 0) plan_follow(mouse);
                    if (modeler_drag >= 0) modeler_drag_to(mouse);
                    if (modeler.picker_open && ui.current_name() == "modeler") modeler.picker_hover = modeler.picker_at(mouse.x, mouse.y);
                    if (spraying) spray_at(mouse);
                    if (mix_drag >= 0) mix_set(mouse);
                    // Shaking the paint can (0x416ab7): moving the pointer down rattles the bead one way,
                    // back up the other.
                    if (paint_picker && !spraying && ui.current_name() == "workshop") {
                        if (!bead_down && mouse.y - bead_y >= 12) { bead_down = true; sounds.play("sound/Sound16/misc/bead1.wav"); }
                        else if (bead_down && bead_y - mouse.y >= 12) { bead_down = false; sounds.play("sound/Sound16/misc/bead2.wav"); }
                        if ((bead_down && mouse.y > bead_y) || (!bead_down && mouse.y < bead_y)) bead_y = mouse.y;
                    }
                    break;
                case SDL_EVENT_MOUSE_WHEEL: {
                    SDL_FPoint p = to_view(ev.wheel.mouse_x, ev.wheel.mouse_y);
                    if (manual.is_open()) { manual.wheel(ev.wheel.y); break; }
                    if (menu.open()) { menu.wheel(ev.wheel.y); break; }  // scrolls the Changes list; no zooming behind it
                    if (ui.current_name() == "modeler" && modeler.picker_open) { modeler.picker_scroll_by(ev.wheel.y > 0 ? -3 : 3); break; }
                    if (stock_open) {
                        stock_scroll = std::clamp(stock_scroll + (ev.wheel.y > 0 ? -1 : ev.wheel.y < 0 ? 1 : 0), 0, gh::stock_max_scroll(int(stock_rows.size())));
                        break;
                    }
                    if (ui.current_name() == "carlot" && lot_list_open) {
                        lot_list_scroll = std::clamp(lot_list_scroll + (ev.wheel.y > 0 ? -1 : ev.wheel.y < 0 ? 1 : 0), 0,
                                                     gh::lot_list_max_scroll(int(lot_rows.size())));
                        break;
                    }
                    if (ui.current_name() == "modeler" && modeler.row_at(p.x, p.y) >= -1 && p.x >= gh::ModelCreator::kList.x &&
                        p.y >= gh::ModelCreator::kList.y && p.y < gh::ModelCreator::kList.y + gh::ModelCreator::kList.h) {
                        modeler.scroll_by(ev.wheel.y > 0 ? -3 : 3);
                        break;
                    }
                    if ((ui.current_name() == "workshop" || ui.current_name() == "junkyard") && in_rect(bin_rect, p) && !dlg.open() && !bin_folded()) {
                        shop.scroll(ev.wheel.y > 0 ? -1 : 1);  // the wheel steps the Parts Bin like its arrow buttons
                        break;
                    }
                    if (ui.current_name() == "catalog" && !dlg.open() && ev.wheel.y != 0) {  // the wheel turns catalog pages
                        act(ev.wheel.y > 0 ? "page_back" : "page_next");
                        break;
                    }
                    if (ui.current_name() == "editor" && editor.picker_open) editor.picker_scroll_by(ev.wheel.y > 0 ? -3 : 3);
                    else if (ui.current_name() == "editor" && editor.row_at(p.x, p.y) >= -1 && p.x >= gh::CarEditor::kList.x &&
                             p.y >= gh::CarEditor::kList.y && p.y < gh::CarEditor::kList.y + gh::CarEditor::kList.h)
                        editor.scroll_by(ev.wheel.y > 0 ? -3 : 3);
                    else if (ui.current_name() == "carlot" && settings.lot_updated() && in_view3d(p) && scene_gpu &&
                             mech() && !mech()->lot_cars().empty() &&
                             ((!lot_overview && ev.wheel.y < 0 && cam.distance >= cam.max_distance * 0.999f) || (lot_overview && ev.wheel.y > 0))) {
                        if (!lot_overview) {  // zoomed all the way out: rise over the whole lot
                            lot_cam_saved = glide_t < 1 ? glide_to : cam;
                            gh::Camera over = cam;
                            auto slots = scene.car_slots();
                            gh::Vec3 lo{1e30f, 0, 1e30f}, hi{-1e30f, 0, -1e30f};
                            for (const auto* sm : slots) {
                                lo = {std::min(lo.x, sm->center.x), 0, std::min(lo.z, sm->center.z)};
                                hi = {std::max(hi.x, sm->center.x), 0, std::max(hi.z, sm->center.z)};
                            }
                            if (lot_row2_shown > 0) lo.x = std::min(lo.x, gh::kLotRow2X + 250);  // the second row too
                            const float len = std::max(hi.z - lo.z, hi.x - lo.x) + 1500;
                            over.target = {(lo.x + hi.x) * 0.5f - 350, -12, (lo.z + hi.z) * 0.5f + 150};
                            over.yaw = 0;
                            over.pitch = 0.9f;
                            over.max_distance = std::max(cam.max_distance, len * 1.2f);
                            over.distance = len * 0.74f;
                            start_glide(over);
                            lot_overview = true;
                        } else {
                            start_glide(lot_cam_saved);
                            lot_overview = false;
                        }
                    }
                    else if (ui.current_name() == "carlot" && lot_overview) {}  // no zooming in the overview
                    else if (walk_in_view(p) && !stock_open) store_cam.zoom(ev.wheel.y);
                    else if ((in_view3d(p) || photo_mode) && mouse_camera()) cam.zoom(ev.wheel.y);
                    break;
                }
                case SDL_EVENT_MOUSE_BUTTON_DOWN:
                    if (photo_mode && !menu.open()) {  // no buttons: left takes a photo, right turns, middle zooms in
                        if (ev.button.button == SDL_BUTTON_LEFT) { sounds.play("sound/Sound16/misc/camera.wav"); photo_pending = true; }
                        else if (ev.button.button == SDL_BUTTON_RIGHT) turning = true;
                    } else if (ev.button.button == SDL_BUTTON_LEFT) {
                        press(to_view(ev.button.x, ev.button.y));
                    } else if (ev.button.button == SDL_BUTTON_RIGHT && plan_open) {  // the floor plan: turn the rack
                        plan_turn(plan_drag >= 0 ? plan_drag : plan_rack_at(to_view(ev.button.x, ev.button.y)));
                    } else if (ev.button.button == SDL_BUTTON_RIGHT && drag_held) {  // Drag Lock: right-click lets go
                        drag_row = -1;
                        drag_held = false;
                    } else if (ev.button.button == SDL_BUTTON_RIGHT && !dlg.open() && !menu.open() && bay_plate_right(to_view(ev.button.x, ev.button.y))) {
                    } else if (ev.button.button == SDL_BUTTON_RIGHT) {
                        turning = !menu.open() && !manual.is_open() && mouse_camera() &&
                                  (in_view3d(to_view(ev.button.x, ev.button.y)) || (walk_in_view(to_view(ev.button.x, ev.button.y)) && !stock_open));
                    } else if (ev.button.button == SDL_BUTTON_MIDDLE && !menu.open() && !dlg.open() &&
                               (ui.current_name() == "workshop" || ui.current_name() == "carlot")) {
                        zoom_to_part(to_view(ev.button.x, ev.button.y));
                    }
                    break;
                case SDL_EVENT_MOUSE_BUTTON_UP:
                    if (ev.button.button == SDL_BUTTON_LEFT) {
                        release(to_view(ev.button.x, ev.button.y));
                    } else if (ev.button.button == SDL_BUTTON_RIGHT) {
                        turning = false;
                    }
                    break;
                case SDL_EVENT_WINDOW_FOCUS_LOST: window_away = true; break;
                case SDL_EVENT_WINDOW_FOCUS_GAINED: window_away = false; break;
                case SDL_EVENT_WINDOW_RESIZED:
                    // Remember the window size the player picks (only while windowed).
                    // Saved on exit, so dragging the window edge doesn't write the file many times.
                    if (!(SDL_GetWindowFlags(win) & (SDL_WINDOW_FULLSCREEN | SDL_WINDOW_MAXIMIZED)) &&
                        ev.window.data1 >= 320 && ev.window.data2 >= 240) {
                        settings.width = ev.window.data1;
                        settings.height = ev.window.data2;
                        size_changed = true;
                    }
                    break;
                case SDL_EVENT_TEXT_INPUT:
                    if (manual.is_open()) { manual.text(ev.text.text); break; }
                    if (find_typing && ui.current_name() == "catalog" && !dlg.open() && !menu.open()) {
                        for (const char* c = ev.text.text; *c; ++c)
                            if (*c >= 32 && *c < 127 && catalog.find.size() < 20) catalog.find += *c;
                        catalog.spread = 0;
                        break;
                    }
                    if (dlg.open()) dlg.type(ev.text.text);
                    else if (ui.current_name() == "editor" && editor.picker_open) editor.find_type(ev.text.text);  // C9
                    else if (ui.current_name() == "modeler" && modeler.picker_open) modeler.find_type(ev.text.text);
                    else if (ui.current_name() == "editor") editor.type(ev.text.text);
                    else if (ui.current_name() == "modeler") modeler.type(ev.text.text);
                    break;
                case SDL_EVENT_KEY_UP:
                    if (keys_sheet_on && gh::key_action(settings, ev.key.key) == "keysheet") keys_sheet_on = false;
                    break;
                case SDL_EVENT_KEY_DOWN: {
                    if (SDL_GetTicks() < splash_until) { splash_until = 0; break; }
                    if (plans_open && ev.key.key == SDLK_ESCAPE && !dlg.open()) { plans_open = false; break; }  // the Shop Plans sheet
                    if (recap_roll.is_open()) {  // Esc ends the recap; other keys wait for it
                        if (ev.key.key == SDLK_ESCAPE && recap_roll.can_skip(SDL_GetTicks())) recap_roll.close();
                        break;
                    }
                    if (keypic.is_open()) {  // every key lights up on the picture; the display keys still work unless it waits for one
                        const SDL_Keycode k = ev.key.key;
                        if (ev.key.repeat) break;
                        const bool display = k == SDLK_F1 || k == SDLK_F2 || k == SDLK_F3 || k == SDLK_F4 || k == SDLK_F11;
                        const std::string r = keypic.key(k, settings, SDL_GetTicks());
                        if (r == "bound") save_settings();
                        if (!display || keypic.waiting()) break;
                    } else if (manual.is_open()) {  // like the menu: the scaling, art and fullscreen keys still work over it
                        const SDL_Keycode k = ev.key.key;
                        if (manual.typing() || (k != SDLK_F1 && k != SDLK_F2 && k != SDLK_F3 && k != SDLK_F4 && k != SDLK_F11)) {
                            const bool own = k == SDLK_ESCAPE || k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_UP || k == SDLK_DOWN ||
                                             k == SDLK_PAGEUP || k == SDLK_PAGEDOWN || k == SDLK_BACKSPACE || k == SDLK_SLASH || k == SDLK_F ||
                                             k == SDLK_RETURN || k == SDLK_KP_ENTER || manual.typing();
                            if (own) manual_result(manual.key(k));
                            else if (gh::key_action(settings, k) == "manual") manual_result((manual.close(), "close"));  // its key closes it too
                            break;
                        }
                    } else if (menu.open()) {  // the scaling, art and fullscreen keys still work over it
                        SDL_Keycode k = ev.key.key;
                        if (menu.waiting_for_key() || (k != SDLK_F1 && k != SDLK_F2 && k != SDLK_F3 && k != SDLK_F4 && k != SDLK_F11)) {
                            menu_result(menu.key(k, settings));
                            break;
                        }
                    } else if (dlg.open() && ev.key.key != SDLK_F11) {
                        dialog_answer(dlg.key(ev.key.key));
                        break;
                    }
                    if (!menu.open() && ui.current_name() == "workshop" && paint_picker && settings.updated() && ev.key.key == SDLK_Z &&
                        (ev.key.mod & SDL_KMOD_CTRL)) {  // paint layers: undo the last step
                        if (layers.undo(paint_tex, paint_replay())) layers_changed();
                        break;
                    }
                    if (!menu.open() && ui.current_name() == "modeler") {  // typing, Ctrl+Z, arrows move the piece
                        if (modeler.typing()) { modeler.key(ev.key.key, false); break; }
                        if ((ev.key.key == SDLK_Y && (ev.key.mod & SDL_KMOD_CTRL)) ||
                            (ev.key.key == SDLK_Z && (ev.key.mod & SDL_KMOD_CTRL) && (ev.key.mod & SDL_KMOD_SHIFT))) { modeler.redo(); break; }
                        if (ev.key.key == SDLK_Z && (ev.key.mod & SDL_KMOD_CTRL)) { modeler.undo(); break; }
                        if (ev.key.key == SDLK_ESCAPE && modeler.picker_open) { modeler.picker_open = false; break; }
                        if (ev.key.key == SDLK_BACKSPACE && modeler.picker_open) { modeler.find_type("\\b"); break; }
                        if (ev.key.key == SDLK_ESCAPE && !modeler.active_tool.empty()) { modeler.cancel_tool(); break; }
                        if (ev.key.key == SDLK_ESCAPE && modeler.measuring) { modeler.measuring = false; modeler.measure_from = -1; modeler.status.clear(); break; }
                        if ((ev.key.key == SDLK_ESCAPE || ev.key.key == SDLK_INSERT) && modeler.active_handle >= 0) {
                            modeler.key(ev.key.key, false);
                            break;
                        }
                        const SDL_Keycode k = ev.key.key;
                        if (modeler.picker_open && (k == SDLK_UP || k == SDLK_DOWN || k == SDLK_PAGEUP || k == SDLK_PAGEDOWN)) {
                            modeler.picker_scroll_by(k == SDLK_UP ? -1 : k == SDLK_DOWN ? 1 : k == SDLK_PAGEUP ? -10 : 10);
                            break;
                        }
                        if (modeler.picker_open && (k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_DELETE)) break;  // not behind the list
                        if (k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_UP || k == SDLK_DOWN || k == SDLK_PAGEUP ||
                            k == SDLK_PAGEDOWN || k == SDLK_DELETE) {
                            modeler.key(k, (ev.key.mod & SDL_KMOD_SHIFT) != 0);
                            break;
                        }
                    }
                    if (!menu.open() && ui.current_name() == "editor") {  // typing into a box, Ctrl+Z, Esc leaves a list mode
                        if (editor.typing()) { editor.key(ev.key.key); break; }
                        if (ev.key.key == SDLK_Z && (ev.key.mod & SDL_KMOD_CTRL)) { editor.undo(); break; }
                        if (editor.bolt_mode && editor.held_bolt >= 0 && (ev.key.key == SDLK_DELETE || ev.key.key == SDLK_ESCAPE)) {
                            if (ev.key.key == SDLK_DELETE) editor.remove_bolt(editor.selected, editor.held_bolt);
                            editor.held_bolt = -1;
                            break;
                        }
                        if (editor.place_mode && editor.selected >= 0) {  // arrows move the add-on part, like the model creator
                            const float st = (ev.key.mod & SDL_KMOD_SHIFT) ? 1.0f : 5.0f;
                            const SDL_Keycode k = ev.key.key;
                            int axis = -1;
                            float amount = 0;
                            if (k == SDLK_LEFT) { axis = 0; amount = -st; }
                            else if (k == SDLK_RIGHT) { axis = 0; amount = st; }
                            else if (k == SDLK_UP) { axis = 2; amount = -st; }
                            else if (k == SDLK_DOWN) { axis = 2; amount = st; }
                            else if (k == SDLK_PAGEUP) { axis = 1; amount = st; }
                            else if (k == SDLK_PAGEDOWN) { axis = 1; amount = -st; }
                            if (axis >= 0) { editor.nudge(editor.selected, 0, axis, amount); break; }
                            if (k == SDLK_ESCAPE) { editor.place_mode = false; break; }
                        }
                        if (ev.key.key == SDLK_BACKSPACE && editor.picker_open) { editor.find_type("\\b"); break; }
                        if ((ev.key.key == SDLK_RETURN || ev.key.key == SDLK_KP_ENTER) && editor.picker_open && editor.about_part >= 0) {
                            act("editortool:about:keep");
                            break;
                        }
                        if (ev.key.key == SDLK_ESCAPE && (editor.picker_open || editor.rel_mode != gh::CarEditor::Relation::none)) {
                            editor.close_picker();
                            editor.rel_mode = gh::CarEditor::Relation::none;
                            break;
                        }
                    }
                    if (ui.current_name() == "catalog" && catalog.tab >= 1 && catalog.tab <= 3 && car_state) {  // the Find box
                        const SDL_Keycode k = ev.key.key;
                        if (!find_typing && (k == SDLK_SLASH || (k == SDLK_F && (ev.key.mod & SDL_KMOD_CTRL)))) { find_typing = true; break; }
                        if (find_typing) {
                            if (k == SDLK_BACKSPACE && !catalog.find.empty()) { catalog.find.pop_back(); catalog.spread = 0; }
                            else if (k == SDLK_ESCAPE) { catalog.find.clear(); catalog.spread = 0; find_typing = false; }
                            else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) find_typing = false;
                            if (k != SDLK_PAGEUP && k != SDLK_PAGEDOWN && k != SDLK_F11) break;  // letters go into the box
                        }
                    }
                    if (plan_open && !menu.open() && !dlg.open()) {  // the floor plan: Esc puts it away, R turns a rack
                        if (ev.key.key == SDLK_ESCAPE) {
                            if (plan_drag >= 0) { plan_racks[size_t(plan_drag)] = plan_drag_from; plan_drag = -1; }
                            else plan_open = false;
                            break;
                        }
                        if (ev.key.key == SDLK_R) { plan_turn(plan_drag >= 0 ? plan_drag : plan_rack_at(mouse)); break; }
                        if (ev.key.key != SDLK_F11) break;
                    }
                    if (!stock_open && store_walk_on() && !menu.open() && !dlg.open() && ev.key.key == SDLK_ESCAPE) { store_walk_leave(); break; }
                    if (stock_open && !menu.open() && !dlg.open()) {  // the stock sheet: Esc or its key closes, arrows pick
                        const SDL_Keycode k = ev.key.key;
                        if (k == SDLK_ESCAPE || gh::key_action(settings, k) == "stock_sheet") { stock_open = false; break; }
                        if ((k == SDLK_UP || k == SDLK_DOWN) && !stock_rows.empty()) {
                            int at = 0;
                            int& pick = stock_tab == int(gh::StockTab::wish) ? wish_pick : stock_pick;
                            for (size_t r = 0; r < stock_rows.size(); ++r) if (int(stock_rows[r].index) == pick) at = int(r) + (k == SDLK_UP ? -1 : 1);
                            at = std::clamp(at, 0, int(stock_rows.size()) - 1);
                            pick = int(stock_rows[size_t(at)].index);
                            stock_scroll = std::clamp(stock_scroll, std::max(0, at - gh::kStockRows + 1), at);
                            break;
                        }
                        if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { stock_button(gh::StockBtn::take); break; }
                        if (k != SDLK_F11 && k != SDLK_F1 && k != SDLK_F2 && k != SDLK_F3 && k != SDLK_F4) break;
                    }
                    if (settings.updated() && !(ev.key.mod & (SDL_KMOD_CTRL | SDL_KMOD_ALT | SDL_KMOD_GUI)) && !dlg.open() &&
                        !find_typing && !(ui.current_name() == "editor" && (editor.picker_open || editor.typing())) &&
                        !(ui.current_name() == "modeler" && (modeler.picker_open || modeler.typing())) &&
                        gh::key_action(settings, ev.key.key) == "keysheet") { keys_sheet_on = true; break; }
                    if (!ev.key.repeat && !(ev.key.mod & (SDL_KMOD_CTRL | SDL_KMOD_ALT | SDL_KMOD_GUI)) &&
                        ui.current_name() != "editor" && ui.current_name() != "modeler" && ui.current_name() != "signin")
                        if (const std::string ka = gh::key_action(settings, ev.key.key); !ka.empty() && run_shortcut(ka)) break;
                    // The Manual's key works on every screen (the editors' typing boxes took their keys above).
                    if (!ev.key.repeat && !(ev.key.mod & (SDL_KMOD_CTRL | SDL_KMOD_ALT | SDL_KMOD_GUI)) && !dlg.open() &&
                        !find_typing && !(ui.current_name() == "editor" && editor.picker_open) &&
                        !(ui.current_name() == "modeler" && (modeler.picker_open || modeler.typing())) &&
                        gh::key_action(settings, ev.key.key) == "manual" && run_shortcut("manual")) break;
                    const char* scale = nullptr;
                    switch (ev.key.key) {
                        case SDLK_ESCAPE:  // first leaves photo mode or puts down an Air Ratchet job, else quits
                            if (drag_held) { drag_row = -1; drag_held = false; }  // Drag Lock: lets go of the part
                            else if (photo_mode) photo_mode = false;
                            else if (lot_list_open && ui.current_name() == "carlot") lot_list_open = false;
                            else if (haul_map_open) haul_map_open = false;
                            else if (shop.ratchet_on() && car_state) { shop.cancel_ratchet(*car_state); ratchet_done(); save_mech(); }
                            else if (!settings.updated()) running = false;  // the original: Esc quits
                            else {  // the Esc menu: Resume, Settings, Quit
                                menu.set_saves(settings.updated() && mech() && !in_sandbox ? gh::list_saves(mech_dir, mech()->slot) : std::vector<gh::SaveInfo>{});
                                records_refresh();
                                menu.open_menu(menu_look());
                                sounds.play("sound/Sound16/dialog/dialog8.wav");
                            }
                            break;
                        case SDLK_PAGEUP: case SDLK_PAGEDOWN: {  // Page Up/Down step whatever list the screen shows
                            const bool up = ev.key.key == SDLK_PAGEUP;
                            const std::string sc = ui.current_name();
                            if (sc == "catalog") act(up ? "page_back" : "page_next");
                            else if (sc == "junkyard") act(up ? "prev_part" : "next_part");
                            else if (sc == "carlot") act(up ? "prev_car" : "next_car");
                            else if (sc == "workshop" && car_state) act(up ? "bin_up" : "bin_down");
                            else if (sc == "editor") editor.scroll_by(up ? -10 : 10);
                            break;
                        }
                        case SDLK_F1: scale = "sharp"; break;
                        case SDLK_F2: scale = "smooth"; break;
                        case SDLK_F3: scale = "pixel"; break;
                        case SDLK_F4: {  // upscaled or original art
                            settings.art = settings.art == "upscaled" ? "original" : "upscaled";
                            apply_art();
                            save_settings();
                            break;
                        }
                        case SDLK_LEFT: case SDLK_RIGHT: case SDLK_UP: case SDLK_DOWN: {  // arrow keys turn the view
                            if (store_walk_on() && (ev.key.key == SDLK_LEFT || ev.key.key == SDLK_RIGHT)) {  // walk-in: along the shelves
                                store_walk_step(ev.key.key == SDLK_LEFT ? -1 : 1);
                                break;
                            }
                            if (store_walk_on()) { store_cam.drag(0, ev.key.key == SDLK_UP ? -8.0f : 8.0f); break; }
                            gh::Camera& c = ui.current_name() == "junkyard" ? yard_cam : ui.current_name() == "truckyard" ? ty_cam : cam;
                            float dx = ev.key.key == SDLK_LEFT ? -12.0f : ev.key.key == SDLK_RIGHT ? 12.0f : 0.0f;
                            float dy = ev.key.key == SDLK_UP ? -8.0f : ev.key.key == SDLK_DOWN ? 8.0f : 0.0f;
                            c.drag(dx, dy);
                            break;
                        }
                        case SDLK_F11:
                            settings.fullscreen = !(SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN);
                            SDL_SetWindowFullscreen(win, settings.fullscreen);
                            save_settings();
                            break;
                        default: break;
                    }
                    if (scale) {
                        settings.scale = scale;
                        gh::parse_scale_mode(settings.scale, mode);
                        draw.set_scale_mode(mode);
                        save_settings();
                    }
                    break;
                }
                default: break;
            }
        }
        if (!scripted_text.empty() && ui.current_name() == "modeler" && modeler.typing()) {
            modeler.type(scripted_text.c_str());
            modeler.commit_typing();
            scripted_text.clear();
        }
        if (!scripted_text.empty() && ui.current_name() == "catalog" && find_typing) {  // --type into the Find box
            catalog.find = scripted_text.substr(0, 20);
            catalog.spread = 0;
            scripted_text.clear();
        }
        if (!scripted_text.empty() && ui.current_name() == "editor" && editor.typing()) {  // --type into an editor box
            editor.type(scripted_text.c_str());
            editor.commit_typing();
            scripted_text.clear();
        }
        if (!scripted_text.empty() && dlg.open() && text_on) {  // scripted typing (--type), then Enter
            dlg.type(scripted_text);
            scripted_text.clear();
            dialog_answer(dlg.key(SDLK_RETURN));
        } else if (next_click < clicks.size() && SDL_GetTicks() >= click_hold_until) {  // scripted clicks
            ScriptedClick c = clicks[next_click++];
            if (c.wait_ms) {
                click_hold_until = SDL_GetTicks() + Uint64(c.wait_ms);
            } else if (c.move) {
                SDL_Event e{};
                e.type = SDL_EVENT_MOUSE_MOTION;
                e.motion.x = c.down.x;
                e.motion.y = c.down.y;
                e.motion.windowID = SDL_GetWindowID(win);
                SDL_PushEvent(&e);
            } else if (c.wheel != 0) {
                SDL_Event e{};
                e.type = SDL_EVENT_MOUSE_WHEEL;
                e.wheel.y = c.wheel;
                e.wheel.mouse_x = c.down.x;
                e.wheel.mouse_y = c.down.y;
                e.wheel.windowID = SDL_GetWindowID(win);
                SDL_PushEvent(&e);
            } else if (c.key != SDLK_UNKNOWN) {
                SDL_Event e{};
                e.type = SDL_EVENT_KEY_DOWN;
                e.key.key = c.key;
                e.key.down = true;
                e.key.windowID = SDL_GetWindowID(win);
                SDL_PushEvent(&e);
            } else if (c.hold) {
                press(c.down);
                mouse = c.up;
            } else {
                press(c.down);
                release(c.up);
            }
        }

        if (n % 120 == 0) refresh_style_locks();  // a goal met in play opens its style
        {   // Style Options: accent color and click sound of the style shown
            const std::string sk = skin_now();
            const std::string ac = sk.empty() ? std::string() : settings.accent_for(sk);
            static const std::map<std::string, SDL_Color> kAccents = {
                {"red", {210, 40, 40, 255}}, {"orange", {240, 130, 20, 255}}, {"yellow", {240, 200, 30, 255}},
                {"green", {60, 180, 70, 255}}, {"teal", {30, 170, 170, 255}}, {"blue", {40, 110, 220, 255}},
                {"purple", {140, 70, 210, 255}}, {"pink", {240, 90, 170, 255}}, {"white", {235, 235, 235, 255}},
                {"barn_red", {150, 30, 24, 255}}, {"gold", {212, 175, 55, 255}}, {"camo", {96, 104, 60, 255}}};
            auto fa = style_accent_rgb.find(sk);
            auto ta = kAccents.find(ac);
            const bool story = ac == "barn_red" || ac == "gold" || ac == "camo";
            const bool on = fa != style_accent_rgb.end() && ta != kAccents.end() && (!story || style_extras.count(ac));
            draw.set_accent(on ? fa->second : SDL_Color{}, on, on ? ta->second : SDL_Color{}, on && ac == "camo");
            auto sc = style_card.find(sk);
            card_edge = sc != style_card.end() ? sc->second.first : SDL_Color{214, 165, 33, 255};
            card_fill = sc != style_card.end() ? sc->second.second : SDL_Color{0, 0, 0, 255};
            if (on && sc != style_card.end()) card_edge = ta->second;  // the player's accent color edges the cards too
            const std::string click = "skins/" + sk + "/click.wav";
            ui.set_click_override(!sk.empty() && settings.style_click && pack.exists(click) ? click : std::string());
        }
        draw.set_skin(skin_now());  // UI style (cheap when unchanged)
        fonts.set_scale(settings.text_scale());  // Text Size
        gh::Dialog::set_big(settings.big_boxes() ? &fonts : nullptr, settings.text_scale());  // Pop-up Boxes: Big
        if (!opt.text_audit.empty()) {
            text_seen.clear();
            gh::BitmapFont::audit = &text_seen;
        }
        {   // wide screens: the canvas for this window, and the current screen's plan
            int ww = 0, wh = 0;
            SDL_GetWindowSizeInPixels(win, &ww, &wh);
            draw.layout.set_extra(gh::Layout::extra_for(ww, wh, settings.wide()));
            draw.layout.use(gh::wide_plan(ui.current_name()));
            draw.layout.use_skin(skin_layout(ui.current_name()));
            // Enhanced: the junkyard's Purchase Bin fills its whole box; wide bins show more columns
            bin_rect = ui.current_name() == "junkyard" && settings.updated() ? gh::kJunkyardBin : gh::kWorkshopBin;
            if (ui.current_name() == "workshop" && store_shown()) bin_rect.w = store_rect.x - 2 - bin_rect.x;  // room for STORE
            {
                const SDL_FRect& t = gh::kWorkshopTallView;
                ui.set_view3d("workshop", bin_folded() ? SDL_Rect{int(t.x), int(t.y), int(t.w), int(t.h)} : gh::kWorkshopView);
            }
            shop.set_columns(settings.updated() ? std::clamp(int(std::lround(draw.place(bin_rect).w / 94.5f)), 4, 8) : 4);
        }
        draw.begin_frame();
        if (SDL_GetTicks() < splash_until || pending_signin >= 0) {
            if (SDL_GetTicks() < logo_until && pending_signin < 0) {
                SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
                SDL_RenderClear(ren);
                draw.draw("gfx/Gfx24/splash/mekada.png", 320 - 77 / 2.0f, 240 - 128 / 2.0f);
            } else {
                if (SDL_GetTicks() < splash_until && !splash_sounds) {
                    splash_sounds = true;
                    sounds.play("sound/Sound16/misc/gamego.wav");
                    sounds.music("sound/Sound16/music/loop2.wav", true);
                }
                draw.draw(SDL_GetTicks() < splash_until ? "gfx/Gfx24/splash/loading1.png" : "gfx/Gfx24/splash/loading2.png", 0, 0);
            }
            if (pending_signin >= 0) loading_shown = true;
            bool last = opt.frames && n + 1 >= opt.frames;
            if (last && !opt.screenshot.empty()) rc = save_screenshot(ren, opt.screenshot) ? 0 : 1;
            SDL_RenderPresent(ren);
            if (last) running = false;
            continue;
        }
        ui.draw(draw);
        if (ui.current_name() == "workshop" && car_state && settings.updated()) {
            // E1: the vehicle type's own tab words (tools/skins/make_kind_tabs.py: the classic tab made from the
            // tabs' own letters, and each UI style's tab drawn fresh)
            const auto& names = gh::kind_profile(car_def).tabs;
            static const char* ids[3] = {"view_engine", "view_body", "view_running_gear"};
            static const char* slots[3] = {"engine", "body", "gear"};
            for (int i = 0; i < 3; ++i) {
                const gh::Button* b = names[size_t(i)].empty() ? nullptr : ui.find(ids[i]);
                if (!b || b->hidden) continue;
                const int st = ui.state(*b);
                if (st == 2) continue;  // a shut tab is the empty plate already
                draw.draw_fit(gh::kind_tab_picture(slots[i], names[size_t(i)], st == 1),
                              float(b->rect.x), float(b->rect.y), float(b->rect.w), float(b->rect.h));
            }
        }
        if (ui.current_name() == "workshop")
            if (const gh::Button* tl = ui.find("test_lights"); tl && !tl->hidden) {
                // the key stays; the arched "Start Engine" under and beside it gives way to the screen's own base
                // picture, and the new words go under the key in the game's gold title letters
                const std::string& bg = ui.current().background;
                draw.draw_part(bg, {401, 334, 89, 21}, 401, 334);
                draw.draw_part(bg, {401, 306, 22, 28}, 401, 306);
                draw.draw_part(bg, {468, 306, 22, 28}, 468, 306);
                const std::string w = "Test Lights";
                fonts.dialog_title.draw(draw, w, 445.5f - float(fonts.dialog_title.width(w)) / 2, 336);
            }
        const SDL_Rect& v3 = ui.current().view3d;
        const bool in_yard = ui.current_name() == "junkyard";
        const bool yard_rows = in_yard && settings.updated();  // Enhanced: the wreck rows (yardscene.h)
        const bool walk_now = store_walk_on() && v3.w > 0;
        store_walk_tex = nullptr;
        if (walk_now) {  // the StoreRoom walk-in (storescene.h) in place of the workshop car
            store_walk_build();
            int ow = 0, oh = 0;
            SDL_GetCurrentRenderOutputSize(ren, &ow, &oh);
            const float scale = std::min(ow / float(draw.layout.width()), oh / 480.0f);
            std::vector<gh::Renderer3D::Item> items;
            if (store_room_gpu) {
                items.emplace_back();
                items.back().model = store_room_gpu;
            }
            static const float kPrimer[4] = {0.52f, 0.53f, 0.55f, 1};  // painted panels on a shelf: gray primer
            for (const auto& sd : store_draws) {
                gh::Renderer3D::Item it;
                it.model = sd.lm->gpu;
                it.transform = sd.place;
                it.hidden_nodes = &sd.hidden;
                it.show_open = true;
                std::copy(std::begin(kPrimer), std::end(kPrimer), std::begin(it.paint));
                if (int(sd.item) == store_walk_pick) it.tints = &store_lit;
                items.push_back(it);
            }
            gh::Renderer3D::Env env;
            r3d.set_env(env);
            r3d.set_sky_override(nullptr, 0, 0);
            const SDL_FRect v3c = draw.place({float(v3.x), float(v3.y), float(v3.w), float(v3.h)});
            const float dark[4] = {0.10f, 0.10f, 0.11f, 1};
            store_walk_tex = r3d.draw(int(std::lround(v3c.w * scale)), int(std::lround(v3c.h * scale)), store_cam, items, dark, nullptr, 1.0f);
            if (store_walk_tex) tex_at(ren, draw, store_walk_tex, nullptr, SDL_FRect{float(v3.x), float(v3.y), float(v3.w), float(v3.h)});
        }
        const bool ty_on = ui.current_name() == "truckyard";  // Enhanced Truck Yard (truckyard.h)
        if (ty_on && ty_glide < 1) {  // a camera move under way
            const Uint64 now = SDL_GetTicks();
            ty_glide = std::min(1.0f, ty_glide + float(now - std::min(now, ty_glide_at)) / 1100.0f);  // about a second
            ty_glide_at = now;
            ty_cam = gh::truckyard::glide(ty_from, ty_want, ty_glide);
        }
        if (!walk_now && v3.w > 0 && (car_gpu || ty_on) && (!in_yard || yard_rows || !yard_list().empty())) {
            // Draw at the real pixel size of the view window, then place it in 640x480 coordinates.
            int ow = 0, oh = 0;
            SDL_GetCurrentRenderOutputSize(ren, &ow, &oh);
            float scale = std::min(ow / float(draw.layout.width()), oh / 480.0f);
            const float gray[4] = {0.30f, 0.29f, 0.30f, 1}, black[4] = {0, 0, 0, 1};
            const float* bg = in_yard || ui.current_name() == "auction" ? black : gray;
            std::vector<gh::Renderer3D::Item> items(1);
            items[0].model = car_gpu;
            gh::Mat4 car_at = car_place;  // N10: the finished car rolling out of the bay (toward -x, its front)
            float drive_dist = 0;
            if (drive_out_at) {
                const gh::BayDoor door = gh::bay_door(car.min, car.max, bay_floor_y);
                const float far = (car.max.x - door.x) + (car.max.x - car.min.x) + 80.0f;
                gh::Mat4 body;
                drive_dist = drive_pose(far, body);
                drive_dist_now = drive_dist;
                car_at = gh::translate({-drive_dist, 0, 0}) * car_place * body;
            }
            items[0].transform = car_at;
            items[0].show_photo_model = show_photo_model;
            std::copy(std::begin(car_paint), std::end(car_paint), std::begin(items[0].paint));
            items[0].paint_tex = paint_gpu.get();
            items[0].finish_map = fin_gpu.get();
            items[0].finish = settings.updated() ? car_finish : 0;
            if (settings.updated() && ui.current_name() == "workshop" && car_state)
                if (const gh::Mechanic* sm = mech(); sm && sm->job >= 0)
                    if (const gh::Job* sj = job_by_id(sm->job); sj && sj->car_id == car_def.id)  // B4: a winter job car comes in snowy; it melts in the warm shop
                        items[0].snow = gh::season_snow(clock_month) * std::clamp(1.0f - float(sm->work_time - sm->job_start_time) / 240.0f, 0.0f, 1.0f);
            if (settings.updated() && settings.lot_updated() && ui.current_name() == "carlot") items[0].snow = gh::season_snow(clock_month) * 0.8f;
            set_paint2(items[0].paint2);
            sync_my_colors();
            std::map<std::string, int> worn_inside;  // G1: worn inside parts look faded and grimy
            if (car_state && !car_def.interior.empty())
                for (const auto& f : car_state->fitted())
                    if (const gh::PartDef* d = car_def.part(f.id); d && f.condition < 2) worn_inside[d->mesh] = f.condition;
            car_looks = settings.updated() ? gh::build_part_looks(car, &car_def, car_look, {car_paint[0], car_paint[1], car_paint[2]}, paint_colors, &worn_inside)
                                           : std::vector<gh::PartLook>{};
            if (!car_looks.empty()) items[0].looks = &car_looks;
            if (car_state && overhead_cut < 1e29f) {  // INTERIOR tab cutaway: camera above the inside's top parts?
                const bool off = cam.eye().y > car_place.point({0, overhead_cut, 0}).y;
                if (off != overhead_off) { overhead_off = off; refresh_hidden(); }
                // I1: from above, the inside is sliced flat at the cut like a doll's house (walls, cupboards
                // and seats that reach past it are cut, not left out whole)
                items[0].clip = overhead_off;
                if (overhead_off) r3d.set_clip(true, 0, -1, 0, car_place.point({0, overhead_cut, 0}).y);
            }
            if (car_state) items[0].hidden_nodes = &car_hidden;
            refresh_car_stance();
            if (car_stance.any && !in_yard) {
                items[0].node_xf = &car_stance.node_xf;
                items[0].deform = &car_stance.deform;
            }
            if (drive_out_at && drive_wheel_r > 1) {  // N10: the wheels roll with the car
                drive_xf = car_stance.any ? car_stance.node_xf : std::map<std::string, gh::Mat4>{};
                const float turn = drive_dist / drive_wheel_r;
                for (const auto& [node, c] : drive_wheel_parts) {
                    const gh::Mat4 spin = gh::translate(c) * gh::rotate({0, 0, 1}, turn) * gh::translate(c * -1.0f);
                    auto f = drive_xf.find(node);
                    drive_xf[node] = f != drive_xf.end() ? f->second * spin : spin;
                }
                items[0].node_xf = &drive_xf;
            }
            if (drive_out_at && drive_style == 0) {  // the lights flash with the beeps
                const float ms = float(drive_elapsed());
                if ((ms > 1250 && ms < 1400) || (ms > 1550 && ms < 1700)) {
                    drive_tints = items[0].tints ? *items[0].tints : std::map<std::string, std::array<float, 4>>{};
                    for (const auto& p : car.parts)
                        if (gh::part_material(p) == gh::Material::glow) {
                            std::string n = p.node + " " + p.material;
                            for (auto& ch : n) ch = char(std::tolower((unsigned char)ch));
                            const bool front = n.find("head") != std::string::npos || n.find("fog") != std::string::npos ||
                                               n.find("front") != std::string::npos;
                            drive_tints[p.node] = front ? std::array<float, 4>{1.0f, 0.98f, 0.82f, 1} : std::array<float, 4>{1.0f, 0.12f, 0.08f, 1};
                        }
                    items[0].tints = &drive_tints;
                }
            }
            if (in_yard && !shelf_place.empty()) {  // every part on the shelf, one copy of the car each
                gh::Renderer3D::Item base = items[0];
                items.clear();
                for (size_t k = 0; k < shelf_place.size(); ++k) {
                    items.push_back(base);
                    items.back().transform = shelf_place[k];
                    items.back().hidden_nodes = &shelf_hidden[k];
                }
            } else if (in_yard) {
                items[0].transform = gh::Mat4{};
                items[0].hidden_nodes = &yard_hidden;
            }
            frame_tints.clear();
            if (settings.updated() && car_frame >= 0 && car_def.kind == gh::VehicleKind::bike && !paint_colors.empty()) {
                const auto& fc = paint_colors[size_t(car_frame % int(paint_colors.size()))];
                frame_tints[gh::kFrameNode] = {fc[0], fc[1], fc[2], 1};
                items[0].tints = &frame_tints;
            }
            if (settings.updated() && !taped.empty() && paint_picker && ui.current_name() == "workshop" && car_is_workshop) {
                for (const auto& n : taped) frame_tints[n] = {0.86f, 0.80f, 0.62f, 1};  // masking paper
                items[0].tints = &frame_tints;
            }
            if (car_state && ((shop.show_condition && ui.current_name() == "workshop") ||
                              (ui.current_name() == "auction" && SDL_GetTicks() < inspect_until))) {
                cond_tints = frame_tints;
                for (const auto& f : car_state->fitted())
                    if (const gh::PartDef* d = car_def.part(f.id)) {
                        const float* c = gh::Workshop::condition_color(f.condition);
                        cond_tints[d->mesh] = {c[0], c[1], c[2], c[3]};
                    }
                items[0].tints = &cond_tints;
            }
            // Attach Glow (Settings, gap check C2): while a Parts Bin part is dragged, the spot it goes on glows softly,
            // gold when it can go on now, a pale steel blue when something is still missing or in the way.
            static std::vector<std::string> spot_hidden;
            static std::map<std::string, std::array<float, 4>> spot_tint;
            if (settings.glow_on() && car_state && !in_yard && drag_row >= 0 && ui.current_name() == "workshop" &&
                (std::fabs(mouse.x - drag_from.x) > 4 || std::fabs(mouse.y - drag_from.y) > 4)) {
                const gh::FittedPart* f = shop.bin_part(drag_row);
                const gh::PartDef* d = f ? car_def.part(f->id) : nullptr;
                if (d && !d->mesh.empty() && !car_state->is_fitted(f->id)) {
                    spot_hidden.clear();  // only the spot itself shows
                    for (const auto& dp : car.parts) if (dp.node != d->mesh) spot_hidden.push_back(dp.node);
                    const bool fits = bool(car_state->can_attach(f->id));
                    const float pulse = 0.5f + 0.5f * std::sin(float(SDL_GetTicks() % 1400) / 1400.0f * 6.2831853f);
                    spot_tint.clear();
                    spot_tint[d->mesh] = fits ? std::array<float, 4>{1.0f, 0.80f, 0.32f, 0.42f + 0.22f * pulse}
                                              : std::array<float, 4>{0.62f, 0.72f, 0.82f, 0.30f + 0.12f * pulse};
                    gh::Renderer3D::Item g = items[0];
                    g.hidden_nodes = &spot_hidden;
                    g.tints = &spot_tint;
                    g.looks = nullptr;
                    g.spot_glow = true;
                    items.push_back(g);
                }
            }
            // Engine running: its parts shake (0x44409c), drawn as a second copy of the car showing only them;
            // "spinner" parts (PD_SPECIAL 3: crankshaft, flywheel, fan...) also turn about their own z axis.
            std::vector<std::string> engine_hidden, others_hidden;
            std::vector<std::vector<std::string>> spin_hidden;
            if (SDL_GetTicks() < engine_until && car_state && ui.current_name() == "workshop") {
                std::vector<std::string> engine_nodes, spinners;
                for (const auto& f : car_state->fitted())
                    if (const gh::PartDef* d = car_def.part(f.id); d && d->region == gh::Region::engine) {
                        engine_nodes.push_back(d->mesh);
                        if (d->special == 3) spinners.push_back(d->mesh);
                    }
                others_hidden = car_hidden;
                for (const auto& dp : car.parts) {
                    bool eng = std::find(engine_nodes.begin(), engine_nodes.end(), dp.node) != engine_nodes.end();
                    if (eng) others_hidden.push_back(dp.node);
                    else engine_hidden.push_back(dp.node);
                }
                for (const auto& h : car_hidden) engine_hidden.push_back(h);
                gh::Renderer3D::Item shake = items[0];
                items[0].hidden_nodes = &others_hidden;
                float a = car.radius() * 0.006f;
                shake.transform = car_at * gh::translate({(SDL_randf() - 0.5f) * a, (SDL_randf() - 0.5f) * a, (SDL_randf() - 0.5f) * a});
                for (const auto& s : spinners) engine_hidden.push_back(s);
                shake.hidden_nodes = &engine_hidden;
                items.push_back(shake);
                float turn = float(SDL_GetTicks() % 100000) * 0.001f * 0.6283185f * 30.0f;  // 36 degrees a frame at 30 fps
                spin_hidden.reserve(spinners.size());
                for (const auto& s : spinners) {
                    const gh::DrawPart* dp = nullptr;
                    for (const auto& p : car.parts) if (p.node == s) { dp = &p; break; }
                    if (!dp) continue;
                    spin_hidden.emplace_back();
                    for (const auto& p : car.parts) if (p.node != s) spin_hidden.back().push_back(p.node);
                    gh::Renderer3D::Item spin = shake;
                    spin.transform = shake.transform * gh::translate(dp->pivot) * gh::rotate(dp->axis, turn) *
                                     gh::translate(dp->pivot * -1.0f);
                    spin.hidden_nodes = &spin_hidden.back();
                    items.push_back(spin);
                }
            }
            // Underglow (C6): a colored pad of light under the car on the lot after dark.
            static std::vector<std::vector<gh::PartLook>> glow_looks;
            glow_looks.clear();
            glow_looks.reserve(lot_extra.size() + 1);
            auto underglow = [&](const gh::Mat4& place, gh::Vec3 mn, gh::Vec3 mx, float ground, int ci) {
                if (ci < 0 || paint_colors.empty()) return;
                if (!glow_gpu) glow_gpu = r3d.upload(gh::underglow_model());
                if (!glow_gpu) return;
                gh::Renderer3D::Item it;
                it.model = glow_gpu;
                gh::Mat4 sc;
                sc.at(0, 0) = (mx.x - mn.x) * 1.15f;
                sc.at(2, 2) = (mx.z - mn.z) * 1.35f;
                it.transform = place * gh::translate({(mn.x + mx.x) * 0.5f, ground + 0.4f, (mn.z + mx.z) * 0.5f}) * sc;
                const auto& c = paint_colors[size_t(ci) % paint_colors.size()];
                gh::PartLook pl;
                pl.color[0] = c[0]; pl.color[1] = c[1]; pl.color[2] = c[2];
                pl.mode = 1;
                glow_looks.push_back({pl});
                it.looks = &glow_looks.back();
                it.soft_glow = true;
                items.push_back(it);
            };
            const bool lot_night = ui.current_name() == "carlot" && settings.updated() && settings.lot_updated() &&
                                   gh::outdoor_light(clock_hour).lamps > 0.3f;
            if (lot_night && car_state && car_look.glow >= 0 && !in_yard) underglow(car_place, car.min, car.max, car.min.y, car_look.glow);
            if (ui.current_name() == "carlot")
                for (const auto& lc : lot_extra) {
                    if (lot_night && lc.glow >= 0) underglow(lc.place, lc.mn, lc.mx, lc.rest, lc.glow);
                    gh::Renderer3D::Item it;
                    it.model = lc.gpu;
                    it.transform = lc.place;
                    std::copy(std::begin(lc.paint), std::end(lc.paint), std::begin(it.paint));
                    it.paint_tex = lc.tex.get();
                    it.finish_map = settings.updated() ? lc.fin.get() : nullptr;
                    it.finish = settings.updated() ? lc.finish : 0;
                    std::copy(std::begin(lc.paint2), std::end(lc.paint2), std::begin(it.paint2));
                    it.hidden_nodes = &lc.hidden;
                    it.grime = settings.updated() ? lc.grime : 0.0f;
                    if (settings.updated() && settings.lot_updated()) it.snow = gh::season_snow(clock_month) * 0.8f;  // B4: parked out in the snow
                    if (settings.updated() && !lc.tints.empty()) it.tints = &lc.tints;
                    if (settings.updated() && !lc.looks.empty()) it.looks = &lc.looks;
                    if (lc.stance) { it.node_xf = &lc.stance->node_xf; it.deform = &lc.stance->deform; }
                    items.push_back(it);
                }
            if (ui.current_name() == "modeler") {  // the chosen piece stands out
                modeler_tints.clear();
                for (int k : modeler.also)  // the rest of a multi-pick, a softer orange
                    if (k >= 0 && k < int(modeler.doc.pieces.size())) modeler_tints[gh::piece_node(modeler.doc.pieces[size_t(k)])] = {1.0f, 0.75f, 0.4f, 1};
                if (modeler.selected >= 0) modeler_tints[gh::piece_node(modeler.doc.pieces[size_t(modeler.selected)])] = {1.0f, 0.55f, 0.1f, 1};
                items[0].tints = &modeler_tints;
                items[0].hidden_nodes = nullptr;
                if (modeler_solo && modeler.selected >= 0) {  // only the chosen piece's part
                    const std::string keep = gh::piece_node(modeler.doc.pieces[size_t(modeler.selected)]);
                    modeler_solo_hidden.clear();
                    for (const auto& dp : car.parts)
                        if (dp.node != keep && dp.node != "model") modeler_solo_hidden.push_back(dp.node);
                    items[0].hidden_nodes = &modeler_solo_hidden;
                }
                if (ghost_gpu && !ghost_in_editor && !modeler.part_mode) {  // the size ghost stands beside the model, pale blue
                    gh::Renderer3D::Item g;
                    g.model = ghost_gpu;
                    const float w = std::max(car.max.z - car.min.z, 40.0f);
                    g.transform = gh::translate({0, car.min.y - ghost_model.min.y, -(w * 0.5f + (ghost_model.max.z - ghost_model.min.z) * 0.5f + 30) - ghost_model.center().z});
                    g.tints = &ghost_tints;
                    items.push_back(g);
                }
            }
            if (ui.current_name() == "editor") {  // the chosen part stands out
                editor_tints.clear();
                if (editor.selected >= 0) editor_tints[editor.def().parts[size_t(editor.selected)].mesh] = {1.0f, 0.55f, 0.1f, 1};
                items[0].tints = &editor_tints;
                items[0].hidden_nodes = &editor_hidden;
                if (ghost_gpu && ghost_in_editor) {  // C10: side by side, in its own colors, on the same floor
                    gh::Renderer3D::Item g;
                    g.model = ghost_gpu;
                    const float w = std::max(car.max.z - car.min.z, 40.0f);
                    g.transform = car_place * gh::translate({car.center().x - ghost_model.center().x, car.min.y - ghost_model.min.y,
                                                             -(w * 0.5f + (ghost_model.max.z - ghost_model.min.z) * 0.5f + 30) - ghost_model.center().z + car.center().z});
                    std::copy(std::begin(items[0].paint), std::end(items[0].paint), std::begin(g.paint));
                    items.push_back(g);
                }
            }
            if (ui.current_name() == "workshop" && r3d.ok() && !drive_out_at)
                if (const gh::Job* ej = egg_job()) {  // J2: the eggs still hidden on the car
                    static std::shared_ptr<gh::GpuModel> egg_gpu[gh::egghunt::kColors];
                    const unsigned got = gh::egghunt::found(*mech(), ej->id);
                    for (size_t i = 0; i < eggs_on.size(); ++i) {
                        const auto& e = eggs_on[i];
                        if (((got >> i) & 1u) || std::find(car_hidden.begin(), car_hidden.end(), e.node) != car_hidden.end()) continue;
                        auto& g = egg_gpu[size_t(e.color)];
                        if (!g) g = r3d.upload(gh::egghunt::egg_model(e.color));
                        if (!g) continue;
                        gh::Renderer3D::Item it;
                        it.model = g;
                        it.transform = car_place * gh::translate({e.pos.x, e.pos.y - gh::egghunt::kHalfHeight, e.pos.z}) *
                                       gh::rotate({0, 1, 0}, 0.7f * float(i));
                        items.push_back(it);
                    }
                }
            cam.min_pitch = gh::Camera::kMinPitch;
            float lift_off = 0;  // E1: how far the room has dropped under the car on the lift
            {
                const gh::Mechanic* lm = mech();
                lift_allowed = ui.current_name() == "workshop" && settings.workshop_bay() && settings.updated() && r3d.ok() && lm &&
                               !lm->sandbox && !in_practice && gh::plans::lift(*lm) && car_state && !show_bike && !show_kart && !dyno_bay_on;
                if (!lift_allowed) lift_up = false;
                const Uint64 now_ms = SDL_GetTicks();
                const float step = lift_tick ? std::min(float(now_ms - lift_tick) / 1000.0f, 0.1f) / 2.2f : 0.0f;  // 2.2 s up or down
                lift_tick = now_ms;
                lift_e = std::clamp(lift_e + (lift_up ? step : -step), 0.0f, 1.0f);
                if (!lift_allowed) lift_e = 0;
                lift_off = gh::kLiftRaise * lift_e * lift_e * (3 - 2 * lift_e);
            }
            if (ui.current_name() == "workshop" && settings.workshop_bay() && r3d.ok()) {
                static std::string bay_holiday;  // the holiday the room was dressed for (and the rank certificate, R4)
                const std::string holiday_now = gh::holidaydeco::today() + "|" + std::to_string(gh::talk::When::now().day) + "|" +
                                                (mech() && settings.updated() ? std::to_string(gh::ranks::total_steps(*mech())) : std::string());
                if (bay_car != car_gpu.get() || bay_car_hidden != car_hidden || !bay_gpu || bay_dyno_rev != dyno_bay_rev || bay_holiday != holiday_now) {
                    const bool have_state = car_state != nullptr;
                    float fy = gh::bay_floor(car, [&](const std::string& node) {
                        return !have_state || std::find(car_hidden.begin(), car_hidden.end(), node) == car_hidden.end();
                    }, car.min.y);
                    if (!bay_gpu || bay_car != car_gpu.get() || std::fabs(fy - bay_floor_y) > 0.5f || bay_dyno_rev != dyno_bay_rev || bay_holiday != holiday_now) {
                        bay_holiday = holiday_now;
                        bay_floor_y = fy;
                        std::vector<gh::Image> photos;  // Enhanced photo wall (D13): the latest finished customers
                        if (const gh::Mechanic* pm = mech(); pm && settings.updated())  // N11: the regulars' keepsakes from the send-off party
                            for (const auto& face : gh::recap::keepsakes(*pm))
                                if (auto im = pack.load_image("ui/keepsakes/" + face + ".png")) photos.push_back(std::move(*im));
                        if (const gh::Mechanic* pm = mech(); pm && settings.updated()) {  // trades C5: restored chassis first
                            std::vector<std::string> shots;
                            std::error_code ec;
                            for (const auto& e : std::filesystem::directory_iterator(gh::u8path(gh::photo_dir(userdir, pm->name)), ec)) {
                                const std::string f = gh::u8str(e.path().filename());
                                if (f.rfind("phoenix_", 0) == 0 && f.size() > 4 && f.compare(f.size() - 4, 4, ".png") == 0) shots.push_back(gh::u8str(e.path()));
                            }
                            std::sort(shots.rbegin(), shots.rend());
                            const size_t phoenix_max = photos.size() + 3;
                            for (const auto& f : shots)
                                if (photos.size() < phoenix_max)
                                    if (auto im = pack.load_image(f)) photos.push_back(std::move(*im));
                        }
                        if (const gh::Mechanic* pm = mech(); pm && talk_on()) {
                            for (const auto& met : gh::talk::met_people(talk_lib, gh::talk::State::from_json(pm->talk))) {
                                if (photos.size() >= gh::kBayPhotos) break;
                                const std::string mood = !met.log.moods.empty() && gh::talk::positive_mood(met.log.moods.back()) ? met.log.moods.back() : "happy";
                                if (auto im = pack.load_image(gh::talk::portrait(*met.person, mood, pack))) photos.push_back(std::move(*im));
                            }
                        }
                        gh::DynoBay cell;  // D4: the dyno cell while the car is on the rollers
                        if (dyno_bay_on) {
                            if (!gh::dyno_bay_wheels(car, car_hidden, cell)) {
                                cell.drive_x = car.max.x - (car.max.x - car.min.x) * 0.2f;
                                cell.wheel_r = std::max(8.0f, (car.max.y - fy) * 0.25f);
                                cell.track_z0 = car.min.z;
                                cell.track_z1 = car.max.z;
                            }
                            const gh::OwnedCar* oc = mech() ? mech()->workshop_car() : nullptr;
                            cell.pto = car_def.kind_id == "tractor";  // D1: tractors are tested through the PTO
                            cell.screen = gh::dyno_screen_picture(dyno_live.ran() ? dyno_live : oc ? oc->dyno : gh::DynoSheet{});
                            if (const gh::Mechanic* pm = mech())
                                for (size_t i = 0; i < pm->dyno_wall.size(); ++i)
                                    cell.sheets.push_back(gh::dyno_sheet_picture(pm->dyno_wall[i].sheet, unsigned(pm->dyno_wall[i].car_id)));
                        }
                        gh::set_bay_painted_shadow(gh::look3_active() ? 0.12f : 0.45f);  // look 3: the real shadow does it
                        gh::set_bay_trophies(settings.updated() && mech() && mech()->job_done(302) ? gh::kTrophyPedalTractor : 0u);  // L4: Earl's line done
                        const gh::talk::When today = gh::talk::When::now();  // the wall calendar: the PC's month, today ringed
                        const gh::Image calendar = gh::holidaydeco::calendar_image(today.year, today.month, today.day,
                                                                                   gh::talk::holiday_mode() != gh::talk::HolidayMode::off);
                        gh::BayLooks looks;  // shop growth: looks bought on the Shop Plans sheet
                        if (const gh::Mechanic* pm = mech(); pm && settings.updated() && !pm->sandbox) {
                            looks.radio = gh::plans::look(*pm, "radio");
                            looks.coffee = gh::plans::look(*pm, "coffee");
                            looks.fridge = gh::plans::look(*pm, "fridge");
                            looks.posters = gh::plans::look(*pm, "posters");
                            looks.floor_paint = gh::plans::look(*pm, "floor_paint");
                            looks.lights = gh::plans::look(*pm, "lights");
                            looks.trophies = gh::plans::look(*pm, "trophies");
                            looks.certificate = gh::ranks::tier(*pm);  // R4: framed on the bay wall from Novice up
                            looks.cert_step = gh::ranks::step(*pm);
                        }
                        bay_model = gh::make_bay(car.min, car.max, fy, dyno_bay_on ? std::vector<gh::Image>{} : photos, dyno_bay_on ? &cell : nullptr,
                                                 gh::holidaydeco::today(), &calendar, looks);
                        bay_dyno_rev = dyno_bay_rev;
                        bay_gpu = r3d.upload(bay_model);
                    }
                    bay_car = car_gpu.get();
                    bay_car_hidden = car_hidden;
                }
                if (bay_gpu) {
                    gh::bay_hidden(bay_model, cam.eye() + gh::Vec3{0, lift_off, 0}, bay_hide);
                    items.emplace_back();
                    items.back().model = bay_gpu;
                    items.back().hidden_nodes = &bay_hide;
                    if (lift_off > 0) items.back().transform = gh::translate({0, -lift_off, 0});
                    if (drive_out_at) {  // N10: the door rolls up into its housing
                        const gh::BayDoor door = gh::bay_door(car.min, car.max, bay_floor_y);
                        const float p = std::clamp(float(drive_elapsed()) / float(kDoorMs), 0.0f, 1.0f);
                        const float e = p * p * (3 - 2 * p);
                        gh::Mat4 sc;
                        sc.m[5] = std::max(0.04f, 1 - e);
                        bay_xf["bay:front:door"] = gh::translate({0, door.top, 0}) * sc * gh::translate({0, -door.top, 0});
                        items.back().node_xf = &bay_xf;
                        items.back().scene = true;
                    }
                    if (settings.updated()) {  // D2: the player's props in the bay, left out with a wall the camera is past
                        const gh::Mat4 bay_at = items.back().transform;
                        props_refresh();
                        for (const auto& ps : props_on_show) {
                            if (ps.place != "workshop") continue;
                            float face = 0;
                            const char* wall = "";
                            const gh::Vec3 at = gh::bay_prop_spot(ps.spot, car.min, car.max, bay_floor_y, face, wall);
                            const std::string pre = std::string("bay:") + wall + ":";
                            if (std::any_of(bay_hide.begin(), bay_hide.end(), [&](const std::string& n) { return n.rfind(pre, 0) == 0; }))
                                continue;
                            items.emplace_back();
                            items.back().model = ps.gpu;
                            items.back().transform = bay_at * gh::translate(at) *
                                                     gh::rotate({0, 1, 0}, face + ps.turn * 3.14159265f / 180) * gh::translate({0, -ps.ground, 0});
                        }
                    }
                }
            }
            if (lift_allowed && bay_gpu) {  // E1: the car lift, its posts on the floor and its arms under the car
                if (!lift_gpu || lift_car != car_gpu.get() || std::fabs(bay_floor_y - lift_floor_y) > 0.5f) {
                    lift_gpu = r3d.upload(gh::make_car_lift(car.min, car.max, bay_floor_y));
                    lift_car = car_gpu.get();
                    lift_floor_y = bay_floor_y;
                }
                if (lift_gpu) {
                    items.emplace_back();
                    items.back().model = lift_gpu;
                    items.back().transform = gh::translate({0, -lift_off, 0});
                    lift_xf["lift:arms"] = lift_xf["lift:pads"] = gh::translate({0, lift_off, 0});
                    items.back().node_xf = &lift_xf;
                }
                if (lift_off > 1) {  // the camera may dip under the car, but not through the floor
                    const float below = (bay_floor_y - lift_off + 14 - cam.target.y) / std::max(1.0f, cam.distance);
                    cam.min_pitch = std::clamp(std::asin(std::clamp(below, -1.0f, 1.0f)), -1.2f, gh::Camera::kMinPitch);
                }
            }
            if (ui.current_name() == "workshop") cam.pitch = std::max(cam.pitch, std::min(cam.min_pitch, gh::Camera::kMinPitch));
            // Enhanced: a two-wheeler stands on a stand under its engine in the Workshop (red paddock stand once
            // the first Chapter 3 act is done)
            if (ui.current_name() == "workshop" && settings.updated() && r3d.ok() && show_kart) {
                const bool have_state = car_state != nullptr;
                const float fy = gh::bay_floor(car, [&](const std::string& node) {
                    return !have_state || std::find(car_hidden.begin(), car_hidden.end(), node) == car_hidden.end();
                }, car.min.y);
                if (!stand_gpu || stand_car != car_gpu.get() || std::fabs(fy - stand_floor_y) > 0.5f || !stand_kart) {
                    stand_gpu = r3d.upload(gh::make_kart_stand(car.min, car.max, fy));
                    stand_car = car_gpu.get();
                    stand_floor_y = fy;
                    stand_kart = true;
                }
                if (stand_gpu) {
                    items.emplace_back();
                    items.back().model = stand_gpu;
                }
            }
            if (ui.current_name() == "workshop" && settings.updated() && r3d.ok() && show_bike && !show_upright) {
                const gh::Mechanic* sm = mech();
                const bool paddock = sm && sm->job_done(202);
                const bool have_state = car_state != nullptr;
                const float fy = gh::bay_floor(car, [&](const std::string& node) {
                    return !have_state || std::find(car_hidden.begin(), car_hidden.end(), node) == car_hidden.end();
                }, car.min.y);
                if (!stand_gpu || stand_car != car_gpu.get() || std::fabs(fy - stand_floor_y) > 0.5f || paddock != stand_paddock || stand_kart) {
                    stand_gpu = r3d.upload(gh::make_bike_stand(car.min, car.max, fy, paddock));
                    stand_car = car_gpu.get();
                    stand_floor_y = fy;
                    stand_paddock = paddock;
                    stand_kart = false;
                }
                if (stand_gpu) {
                    items.emplace_back();
                    items.back().model = stand_gpu;
                }
            }
            if (ty_on) {  // the Truck Yard's dressing and every rig and trailer in it
                items.clear();
                if (ty_dress_gpu) {
                    items.emplace_back();
                    items.back().model = ty_dress_gpu;
                    items.back().ground = true;
                }
                for (const TyDraw& d : ty_draws) {
                    gh::Renderer3D::Item it;
                    it.model = d.gpu;
                    it.transform = d.place;
                    if (!d.hidden.empty()) it.hidden_nodes = &d.hidden;
                    std::copy(std::begin(d.paint), std::end(d.paint), std::begin(it.paint));
                    it.ground = true;
                    it.grime = d.grime;
                    items.push_back(it);
                }
            }
            if (yard_rows) {  // the yard's dressing and every wreck in place of the workshop car
                items.clear();
                if (yard_dress_gpu) {
                    items.emplace_back();
                    items.back().model = yard_dress_gpu;
                    items.back().ground = true;
                }
                for (size_t i = 0; i < yard_draws.size(); ++i) {
                    const YardDraw& yd = yard_draws[i];
                    gh::Renderer3D::Item it;
                    it.model = yd.lm->gpu;
                    it.transform = yd.place;
                    it.hidden_nodes = &yd.hidden;
                    it.paint_tex = yd.tex.get();
                    it.ground = true;
                    if (int(i) == yard_draw_on) it.tints = &yard_lit;
                    items.push_back(it);
                    if (yd.blocks) {
                        gh::Renderer3D::Item bl;
                        bl.model = yd.blocks;
                        bl.transform = yd.place;
                        bl.ground = true;
                        items.push_back(bl);
                    }
                }
            }
            // Enhanced car lot / auction (Updated): car shadows on the ground and outdoor light.
            const bool outdoor = ty_on || (scene_gpu && ((ui.current_name() == "carlot" && settings.lot_updated()) ||
                                               (ui.current_name() == "auction" && settings.auction_updated()) || yard_rows));
            gh::Renderer3D::Env env;
            r3d.set_sky_override(nullptr, 0, 0);
            if (outdoor) {
                env.on = true;
                if (SDL_GetTicks() >= clock_checked) { read_clock(); clock_checked = SDL_GetTicks() + 5000; }
                // the auction hall is lit the same day and night (its own lights); the lot follows the clock
                const bool hall = ui.current_name() == "auction" && std::getenv("GH_STAGE_STYLE") == nullptr;
                const bool grey_day = weather_today && ui.current_name() == "carlot";
                const gh::OutdoorLight light = grey_day ? gh::overcast(gh::outdoor_light(clock_hour)) : gh::outdoor_light(hall ? 13.0f : clock_hour);
                std::copy(std::begin(light.sun), std::end(light.sun), std::begin(env.sun));
                env.lamp_strength = light.lamps * 0.85f;
                if (hall) env.lamp_strength = 0.22f;
                // the clouds picture tinted to match, made again when the light has moved on a little
                char kb[64];
                snprintf(kb, sizeof kb, "%s|%d|%.2f|%d", ui.current().sky.c_str(), int(draw.upscaled()), std::round(clock_hour * 4) / 4, int(grey_day));
                if (sky_tinted_key != kb && !ui.current().sky.empty()) {
                    sky_tinted_key = kb;
                    sky_tinted.reset();
                    const std::string rel = ui.current().sky;
                    auto img = draw.upscaled() && pack.exists("hd/" + rel) ? pack.load_image("hd/" + rel) : pack.load_image(rel);
                    if (img) sky_tinted = r3d.upload_texture(gh::tint_sky(*img, light));
                    sky_w_tinted = img ? img->width : 0;
                    sky_h_tinted = img ? img->height : 0;
                }
                if (sky_tinted) r3d.set_sky_override(sky_tinted.get(), sky_w_tinted, sky_h_tinted);
                if (car_gpu && !yard_rows && !ty_on) gh::add_car_shadow(env, car.min, car.max, car_place);
                if (ty_on) {  // the rigs nearest the camera cast the renderer's 16 shadows
                    std::vector<const TyDraw*> near;
                    for (const auto& d : ty_draws) near.push_back(&d);
                    const gh::Vec3 eye = ty_cam.eye();
                    auto dist = [&](const TyDraw* d) { const gh::Vec3 p = d->place.point((d->mn + d->mx) * 0.5f); return gh::length(p - eye); };
                    std::sort(near.begin(), near.end(), [&](const TyDraw* a, const TyDraw* b) { return dist(a) < dist(b); });
                    for (const TyDraw* d : near) gh::add_car_shadow(env, d->mn, d->mx, d->place);
                }
                if (yard_rows) {  // the wrecks nearest the camera cast the renderer's 16 shadows
                    std::vector<const YardDraw*> near;
                    for (const auto& yd : yard_draws) near.push_back(&yd);
                    auto dist = [&](const YardDraw* yd) {
                        const gh::Vec3 p = yd->place.point(yd->lm->model.center());
                        return (p.x - yard_cam.target.x) * (p.x - yard_cam.target.x) + (p.z - yard_cam.target.z) * (p.z - yard_cam.target.z);
                    };
                    std::sort(near.begin(), near.end(), [&](const YardDraw* a, const YardDraw* b) { return dist(a) < dist(b); });
                    for (const YardDraw* yd : near) gh::add_car_shadow(env, yd->lm->model.min, yd->lm->model.max, yd->place);
                }
                if (ui.current_name() == "carlot") {  // carports keep the snow off; one over a tall vehicle is left out
                    std::vector<std::pair<gh::Vec3, gh::Vec3>> boxes;
                    auto world_box = [&](gh::Vec3 mn, gh::Vec3 mx, const gh::Mat4& place) {
                        gh::Vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f};
                        for (float x : {mn.x, mx.x}) for (float y : {mn.y, mx.y}) for (float z : {mn.z, mx.z}) {
                            const gh::Vec3 w = place.point({x, y, z});
                            lo = {std::min(lo.x, w.x), std::min(lo.y, w.y), std::min(lo.z, w.z)};
                            hi = {std::max(hi.x, w.x), std::max(hi.y, w.y), std::max(hi.z, w.z)};
                        }
                        boxes.push_back({lo, hi});
                    };
                    if (car_gpu) world_box(car.min, car.max + gh::Vec3{0, car_stance.top_rise, 0}, car_place);
                    for (const auto& lc : lot_extra) world_box(lc.mn, lc.mx, lc.place);
                    lot_carport_tall = gh::lot_carport_blocked(scene, lot_row2_shown, boxes);
                    gh::add_lot_roof_shade(env, scene, lot_row2_shown, lot_carport_tall);
                }
                if (ui.current_name() == "carlot") {  // nearest first: the renderer takes 16 shadows
                    std::vector<const LotCar*> near;
                    for (const auto& lc : lot_extra) near.push_back(&lc);
                    auto dist = [&](const LotCar* lc) {
                        const gh::Vec3 p = lc->place.point((lc->mn + lc->mx) * 0.5f);
                        return (p.x - cam.target.x) * (p.x - cam.target.x) + (p.z - cam.target.z) * (p.z - cam.target.z);
                    };
                    std::sort(near.begin(), near.end(), [&](const LotCar* a, const LotCar* b) { return dist(a) < dist(b); });
                    for (const LotCar* lc : near) gh::add_car_shadow(env, lc->mn, lc->mx, lc->place);
                }
            } else if (modeler.light_preview > 0 && (ui.current_name() == "modeler" || ui.current_name() == "editor")) {
                // C12: the lot's light on the model (noon, evening, night), with its shadow; no sky or scenery
                static constexpr float kHour[4] = {12, 12.5f, 19.0f, 22.5f};
                const gh::OutdoorLight light = gh::outdoor_light(kHour[modeler.light_preview]);
                env.on = true;
                std::copy(std::begin(light.sun), std::end(light.sun), std::begin(env.sun));
                env.lamp_strength = light.lamps * 0.85f;
                if (modeler.light_preview == 3) {  // two lot lamps either side, as the lot's poles stand
                    const float r = std::max(car.radius(), 60.0f);
                    const gh::Vec3 c = car_place.point(car.center());
                    env.lamps = {{c.x - r * 1.4f, car.max.y + r * 1.2f, c.z - r * 1.6f, r * 5},
                                 {c.x + r * 1.4f, car.max.y + r * 1.2f, c.z + r * 1.6f, r * 5}};
                }
                if (car_gpu) gh::add_car_shadow(env, car.min, car.max, car_place);
                static float lit_bg[4];  // the gray behind it takes the sky's color (dark at night)
                for (int k = 0; k < 3; ++k) lit_bg[k] = gray[k] * std::clamp(light.sky[k], 0.15f, 1.0f);
                lit_bg[3] = gray[3];
                bg = lit_bg;
            }
            if (outdoor && ui.current_name() == "carlot") {
                const std::string who = mech() ? mech()->name : std::string();
                const std::string holiday = gh::holidaydeco::today();
                const std::string key = who + "|" + std::to_string(clock_month) + "|" + std::to_string(lot_row2_shown) + "|" + holiday;
                if (!lotdress_gpu || lotdress_for != key) {
                    lotdress_model = gh::make_lot_dressing(scene, who, clock_month, lot_row2_shown, holiday);
                    lotdress_gpu = r3d.upload(lotdress_model);
                    lotdress_for = key;
                    gh::Model paint = gh::make_lot_row2_paint(scene, lot_row2_shown);
                    lotrow2_gpu = paint.vertices.empty() ? nullptr : r3d.upload(paint);
                }
                if (!lotfar_gpu) {  // the fields out to the tree line (built once per scene)
                    gh::Model far = gh::make_lot_surroundings(scene);
                    if (!far.vertices.empty()) lotfar_gpu = r3d.upload(far);
                }
                if (gh::Mechanic* sm = mech(); sm && settings.updated() && settings.lot_updated()) {  // the StoreRoom's shed, against the garage
                    const int lvl = gh::storeroom::level(*sm);
                    const bool lit = gh::outdoor_light(clock_hour).lamps > 0.3f;
                    const std::string k = std::to_string(lvl) + (lit ? "n" : "d");
                    if (lotshed_for != k) {
                        lotshed_for = k;
                        const gh::Model shed = gh::make_storeroom_shed(lvl, lit);
                        lotshed_gpu = shed.vertices.empty() ? nullptr : r3d.upload(shed);
                    }
                    if (lotshed_gpu) {
                        items.emplace_back();
                        items.back().model = lotshed_gpu;
                    }
                }
                if (lotfar_gpu) {
                    items.emplace_back();
                    items.back().model = lotfar_gpu;
                    items.back().ground = true;
                }
                if (lotrow2_gpu) {  // the second row's lines and numbers, painted on the asphalt
                    items.emplace_back();
                    items.back().model = lotrow2_gpu;
                    items.back().ground = true;
                }
                env.snow = gh::season_snow(clock_month);
                env.wet = weather_today && env.snow <= 0 ? 1.0f : 0.0f;
                if (lotdress_gpu) {
                    gh::lot_dressing_hidden(lotdress_model, cam.eye(), lotdress_hide);
                    static const char* kPorts[3] = {"lot:carport:", "lot:carport2:", "lot:carport3:"};
                    for (int k = 0; k < 3; ++k)  // over a tall vehicle (lot_carport_blocked)
                        if (lot_carport_tall & (1 << k))
                            for (const auto& part : lotdress_model.parts)
                                if (part.node.rfind(kPorts[k], 0) == 0) lotdress_hide.push_back(part.node);
                    items.emplace_back();
                    items.back().model = lotdress_gpu;
                    items.back().hidden_nodes = &lotdress_hide;
                }
                env.lamps = gh::lot_lamps(scene);
                if (settings.updated()) props_items(items, "lot", {}, 0);
                if (gh::Mechanic* m = mech(); m && settings.updated()) {  // L4: the waiting buyer, and a browser now and then
                    auto lot = m->lot_cars();
                    if (lot_people_screen != "carlot") {  // a new visit
                        lot_browser = !lot.empty() && (gh::lot_browser_comes(SDL_randf()) || std::getenv("GH_BROWSER"));
                        lot_browser_car = lot.empty() ? 0 : std::min(lot.size() - 1, size_t(SDL_randf() * float(lot.size())));
                        lot_browser_seed = uint32_t(SDL_rand(1 << 30));
                        lot_browser_since = SDL_GetTicks();
                        if (const char* b = std::getenv("GH_BROWSER"); b && std::atoi(b) > 0)  // tests: round lot car N
                            lot_browser_car = std::min(lot.size() - 1, size_t(std::atoi(b) - 1));
                    }
                    if (!customer_people_read) {
                        customer_people_read = true;
                        if (auto j = pack.exists("people/customers.json") ? pack.load_json("people/customers.json") : std::nullopt)
                            customer_people = gh::people_from_json(*j);
                        if (auto j = pack.exists("people/people.json") ? pack.load_json("people/people.json") : std::nullopt)
                            for (auto& p : gh::people_from_json(*j)) customer_people.push_back(std::move(p));  // the painted buyers
                    }
                    auto footprint = [&](size_t k, gh::LotFootprint& f) {
                        if (k == lot_pos && car_gpu) { f = gh::lot_footprint(car.min, car.max, car_place); return true; }
                        for (const auto& lc : lot_extra)
                            if (lc.k == k && !lc.towed) { f = gh::lot_footprint(lc.mn, lc.mx, lc.place); return true; }
                        return false;
                    };
                    // the buyer: a deal waiting on a car in the lot
                    const gh::PersonLook* buyer = nullptr;
                    size_t buyer_car = lot.size();
                    if (m->buyer_deal.is_object()) {
                        const gh::BuyerOffer deal = gh::BuyerOffer::from_json(m->buyer_deal);
                        for (size_t k = 0; k < lot.size(); ++k)
                            if (lot[k]->career_num == deal.car_num) buyer_car = k;
                        buyer = gh::customer_for_face(customer_people, deal.face);
                        static gh::PersonLook fallback;
                        if (!buyer && buyer_car < lot.size()) { fallback = gh::person_look(uint32_t(deal.car_num) * 7919u); buyer = &fallback; }
                    }
                    const bool browse = lot_browser && lot_browser_car < lot.size() && lot_browser_car != buyer_car;
                    const gh::PersonLook browser_look = gh::person_look(lot_browser_seed);
                    gh::LotFootprint bf, wf;
                    const bool show_buyer = buyer && buyer_car < lot.size() && footprint(buyer_car, bf);
                    const bool show_browser = browse && footprint(lot_browser_car, wf);
                    const std::string key = (show_buyer ? buyer->id + "#" + std::to_string(buyer->top_colour) : std::string("-")) + "|" +
                                            (show_browser ? std::to_string(lot_browser_seed) : std::string("-"));
                    if (key != lotpeople_for) {
                        lotpeople_for = key;
                        lotpeople_gpu.reset();
                        if (show_buyer || show_browser) {
                            gh::Model pm;
                            pm.name = "lotpeople";
                            if (show_buyer) gh::add_person(pm, *buyer, "lb");
                            if (show_browser) gh::add_person(pm, browser_look, "lw");
                            lotpeople_gpu = r3d.upload(pm);
                        }
                    }
                    if (lotpeople_gpu) {
                        lotpeople_xf.clear();
                        const float t = float(SDL_GetTicks() - lot_browser_since) / 1000.0f;
                        auto put = [&](const gh::PersonLook& look, const std::string& prefix, gh::Vec3 at, float yaw, const gh::PersonPose& pose) {
                            std::map<std::string, gh::Mat4> one;
                            gh::person_pose_nodes(look, prefix, pose, one);
                            const gh::Mat4 place = gh::person_place(at, yaw);
                            for (auto& [node, mx] : one) lotpeople_xf[node] = place * mx;
                            env.shadows.push_back({at.x, at.z, 16, 12, at.y, 0, 0.35f, 10});
                        };
                        if (show_buyer) {
                            float yaw = 0;
                            const gh::Vec3 at = gh::lot_buyer_spot(bf, cam.eye(), yaw);
                            put(*buyer, "lb", at, yaw, gh::pose_standing(t, uint32_t(buyer_car) + 11));
                        }
                        if (show_browser) {
                            const gh::LotWalk w = gh::lot_browser_walk(wf, browser_look, t, lot_browser_seed);
                            put(browser_look, "lw", w.at, w.yaw, w.pose);
                        }
                        items.emplace_back();
                        items.back().model = lotpeople_gpu;
                        items.back().node_xf = &lotpeople_xf;
                    }
                }
                if (gh::Mechanic* m = mech(); m && settings.updated() && car_gpu) {  // the car on show is For Sale
                    auto lot = m->lot_cars();
                    if (lot_pos < lot.size() && (lot[lot_pos]->for_sale || deal_for(*lot[lot_pos]))) {
                        const bool sold = deal_for(*lot[lot_pos]);
                        const std::string key = std::to_string(reinterpret_cast<uintptr_t>(car_gpu.get())) + (sold ? ":sold" : ":sale");
                        if (!salesign_gpu || salesign_for != key) {
                            salesign_gpu = r3d.upload(gh::make_sale_sign(car, sold));
                            salesign_for = key;
                        }
                        items.emplace_back();
                        items.back().model = salesign_gpu;
                        items.back().transform = car_place;
                        if (!sold && car_state) {  // the asking price on cards behind the glass
                            const int price = gh::asking_price(gh::car_value(*car_state) * gh::paint_value_factor(car_worn));
                            std::string ckey = key + ":" + std::to_string(price);
                            for (const auto& h : car_hidden) ckey += "|" + h;
                            if (windowcards_for != ckey) {
                                const gh::Model wc = gh::make_window_cards(car, car_state->def(), car_hidden, price);
                                windowcards_gpu = wc.parts.empty() ? nullptr : r3d.upload(wc);
                                windowcards_for = ckey;
                            }
                            if (windowcards_gpu) {
                                items.emplace_back();
                                items.back().model = windowcards_gpu;
                                items.back().transform = car_place;
                            }
                        }
                    }
                }
            }
            {
                static bool first_cam = true;  // started straight on the auction screen (--screen): its own view
                if (first_cam && ui.current_name() == "auction" && car_gpu) { first_cam = false; place_car(); auction_cam(); items[0].transform = car_place; }
            }
            if (ui.current_name() == "auction" && stage_placed_updated != (settings.auction_updated() && scene_gpu != nullptr)) {
                place_car();  // the Auction setting changed: move the car on or off the turntable
                auction_cam();
                items[0].transform = car_place;
            }
            if (outdoor && ui.current_name() == "auction" && stage_placed_updated && car_gpu) {
                const char* banner = show_run.on ? "CAR SHOW" : auction.mode() == gh::Auction::Mode::selling ? "AUCTION" : gh::sale_day_banner(sale_day);
                const std::string key = std::to_string(reinterpret_cast<uintptr_t>(car_gpu.get())) + ":" +
                                        std::to_string(int(stage_radius)) + ":" + std::to_string(stage_lot) + ":" + banner;
                if (!stage_gpu || stage_for != key) {
                    const gh::Image* plank = scene.model.textures.empty() ? nullptr : &scene.model.textures[0];
                    stage_model = gh::make_stage_dressing(stage_centre, stage_radius, car.max.y - car.min.y, std::max(1, stage_lot), plank, banner);
                    stage_gpu = r3d.upload(stage_model);
                    turntable_gpu = r3d.upload(gh::make_turntable(stage_radius, gh::kTurntableHeight, plank));
                    // the crowd sits in the chairs below the view: one person per chair, side by side in a row drawn on
                    // its own and laid over the chairs (gh::kHallChairs; the first four bid). People come from 48
                    // regulars, shuffled for each car; in the hall the two empty edge seats are taken now and then.
                    {
                        const bool hall_rows = std::getenv("GH_STAGE_STYLE") == nullptr;
                        int pool[48];
                        for (int k = 0; k < 48; ++k) pool[k] = k;
                        for (int k = 47; k > 0; --k) std::swap(pool[k], pool[SDL_rand(k + 1)]);
                        crowd_seats.clear();
                        // G6: people the player made for the crowd (Model Creator, Person) take a seat now and then
                        std::vector<gh::PersonLook> own = settings.updated() ? gh::own_crowd_people(people_dir) : std::vector<gh::PersonLook>{};
                        for (size_t k = own.size(); k > 1; --k) std::swap(own[k - 1], own[size_t(SDL_rand(int(k)))]);
                        size_t own_used = 0;
                        for (int c : {4, 0, 1, 5, 2, 3}) {  // back row first
                            if (c >= 4 && (!hall_rows || SDL_rand(10) < 4)) continue;
                            CrowdSeat cs;
                            cs.chair = c;
                            cs.seed = uint32_t(pool[crowd_seats.size()]) + 1;
                            cs.look = gh::person_look(cs.seed);
                            if (own_used < own.size() && own_used < 2 && SDL_rand(4) == 0) cs.look = own[own_used++];
                            crowd_seats.push_back(cs);
                        }
                        gh::Model cm;
                        cm.name = "crowd";
                        for (size_t i = 0; i < crowd_seats.size(); ++i) {
                            gh::PersonProps pp;
                            if (crowd_seats[i].chair < 4) pp.paddle = 100 + int(SDL_rand(900));
                            gh::add_person(cm, crowd_seats[i].look, "c" + std::to_string(i), pp);
                        }
                        bidders_gpu = r3d.upload(cm);
                    }
                    stage_for = key;
                    staff.car(staff_dir(0, stage_centre), staff_dir(1, stage_centre));  // a new car: the staff present it
                }
                const gh::Mat4 spin = gh::translate(stage_centre) * gh::rotate({0, 1, 0}, stage_turn) * gh::translate(stage_centre * -1.0f);
                items[0].transform = spin * car_place;
                gh::Vec3 crate_lo{-90, 0, -60}, crate_hi{90, 100, 60};
                if (parts_lot) {  // the sell pile's Parts Lot: a crate of parts on the turntable instead of the car
                    const std::string ck = std::to_string(pile_count(false));
                    if (!crate_gpu || crate_for != ck) {
                        const gh::Image* plank = scene.model.textures.empty() ? nullptr : &scene.model.textures[0];
                        crate_gpu = r3d.upload(gh::make_parts_crate(plank, pile_count(false)));
                        crate_for = ck;
                    }
                    items[0] = gh::Renderer3D::Item{};
                    items[0].model = crate_gpu;
                    items[0].transform = gh::translate(stage_centre + gh::Vec3{0, gh::kTurntableHeight, 0}) * gh::rotate({0, 1, 0}, stage_turn + 0.5f);
                }
                if (!parts_lot && car_state && (!car_state->def().moves.empty() || !car_state->def().steers.empty())) {
                    // A5: made vehicles show off with hood and doors open; C1: front wheels turned, like a showroom car
                    static std::vector<gh::NodeMove> stage_moves;
                    stage_moves = car_state->def().moves;
                    stage_moves.insert(stage_moves.end(), car_state->def().steers.begin(), car_state->def().steers.end());
                    items[0].moves = &stage_moves;
                    items[0].open = 1;
                }
                env.shadows.clear();
                if (parts_lot) gh::add_car_shadow(env, crate_lo, crate_hi, items[0].transform, stage_turn + 0.5f);
                else gh::add_car_shadow(env, car.min, car.max, car_place, stage_turn);
                for (float side : {-0.5f, 0.5f})  // the two spotlights, aimed at the car
                    env.lamps.push_back({stage_centre.x + side * stage_radius, stage_centre.y + 200, stage_centre.z, stage_radius * 2.4f});
                if (std::getenv("GH_STAGE_STYLE") == nullptr)  // the hall's hanging lights, in pools on the floor
                    for (float lx : {-700.0f, 0.0f, 700.0f}) env.lamps.push_back({lx, stage_centre.y + 380, stage_centre.z + 160, 520});
                if (turntable_gpu) {
                    items.emplace_back();
                    items.back().model = turntable_gpu;
                    items.back().transform = gh::translate(stage_centre) * gh::rotate({0, 1, 0}, stage_turn);
                    items.back().ground = true;
                }
                if (settings.updated()) props_items(items, "stage", stage_centre, stage_radius);
                if (stage_gpu) {
                    stage_hide = gh::stage_hidden_calls(stage_call);
                    if (settings.updated()) stage_hide.push_back("stage:gavel");  // the auctioneer holds it
                    items.emplace_back();
                    items.back().model = stage_gpu;
                    items.back().hidden_nodes = &stage_hide;
                }
                if (settings.updated()) {  // the two auctioneers (Enhanced people)
                    if (!staff_gpu || staff_for != int(staff_swap)) {
                        if (named_people.empty())
                            if (auto j = pack.exists("people/people.json") ? pack.load_json("people/people.json") : std::nullopt) named_people = gh::people_from_json(*j);
                        auto named = [&](const char* id, bool woman) {
                            for (const auto& p : named_people) if (p.id == id) return p;
                            return gh::auctioneer_look(woman);
                        };
                        staff_look[0] = named(staff_swap ? "auctioneer_f" : "auctioneer_m", staff_swap);
                        staff_look[1] = named(staff_swap ? "auctioneer_m" : "auctioneer_f", !staff_swap);
                        gh::Model sm;
                        sm.name = "staff";
                        gh::PersonProps gavel;
                        gavel.gavel = true;
                        gh::add_person(sm, staff_look[0], "sp", gavel);
                        gh::add_person(sm, staff_look[1], "sr");
                        staff_gpu = r3d.upload(sm);
                        staff_for = int(staff_swap);
                    }
                    staff_xf.clear();
                    for (int who = 0; who < 2; ++who) {
                        const std::string prefix = who == 0 ? "sp" : "sr";
                        std::map<std::string, gh::Mat4> one;
                        gh::person_pose_nodes(staff_look[who], prefix, who == 0 ? staff.podium_pose() : staff.ring_pose(), one);
                        const gh::Vec3 at = staff_spot(who);
                        const gh::Mat4 place = gh::person_place(at, staff_facing(who));  // facing the crowd
                        for (auto& [node, mx] : one) staff_xf[node] = place * mx;
                        env.shadows.push_back({at.x, at.z, 16, 12, stage_centre.y, 0, 0.35f, 10});
                    }
                    items.emplace_back();
                    items.back().model = staff_gpu;
                    items.back().node_xf = &staff_xf;
                }
            }
            // cars with wheels off stand on cinder blocks (Enhanced, both looks: they stand at their wheels' height)
            if (scene_gpu && settings.updated() && (ui.current_name() == "carlot" || ui.current_name() == "auction")) {
                const size_t n = items.size();
                for (size_t i = 0; i < n; ++i) {
                    const auto& it = items[i];
                    if (!it.model || !it.hidden_nodes || it.hidden_nodes->empty()) continue;
                    const gh::Model* model = nullptr;
                    const std::vector<gh::WheelPoint>* wheels = nullptr;
                    if (it.model == car_gpu) { model = &car; if (car_state) wheels = &car_state->def().wheels; }
                    else
                        for (const auto& [folder, lm] : lot_models)
                            if (lm && lm->gpu == it.model) { model = &lm->model; if (lm->def_ok) wheels = &lm->def.wheels; }
                    if (!model) continue;
                    float ground = it.model == car_gpu ? car_rest : model->min.y;
                    for (const auto& lc : lot_extra)
                        if (&lc.hidden == it.hidden_nodes) ground = lc.rest;
                    if (auto blocks = blocks_for(it.model, *model, *it.hidden_nodes, ground, wheels)) {
                        gh::Renderer3D::Item bi;
                        bi.model = blocks;
                        bi.transform = it.transform;
                        items.push_back(bi);
                    }
                }
            }
            r3d.set_env(env);
            if (scene_gpu && !yard_rows && !ty_on) {
                items.emplace_back();
                items.back().model = scene_gpu;
                items.back().ground = outdoor;
            }
            const SDL_FRect v3c = draw.place({float(v3.x), float(v3.y), float(v3.w), float(v3.h)});  // on screen
            int tw = int(std::lround(v3c.w * scale)), th = int(std::lround(v3c.h * scale));
            // Sky first, like the original: stretched over the view except its bottom 10 pixels, 3D drawn on top.
            const std::string& sky_img = ui.current().sky;
            SDL_Texture* sky = ((scene_gpu || ty_on) && !sky_img.empty()) ? draw.image(sky_img) : nullptr;
            // photo mode covers the view with its own full-screen picture: no need to draw it twice
            if (const char* lc = std::getenv("GH_LOTCAM"); lc && ui.current_name() == "carlot") {  // pictures: x,y,z,yaw,pitch,dist
                float v[6];
                if (std::sscanf(lc, "%f,%f,%f,%f,%f,%f", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5]) == 6) {
                    cam.target = {v[0], v[1], v[2]}; cam.yaw = v[3]; cam.pitch = v[4]; cam.distance = v[5];
                }
            }
            if (SDL_Texture* t = photo_mode && photo_room() ? nullptr : r3d.draw(tw, th, in_yard ? yard_cam : ty_on ? ty_cam : cam, items, bg, sky, float(v3.h - 10) / float(v3.h))) {
                SDL_FRect dst{float(v3.x), float(v3.y), float(v3.w), float(v3.h)};
                tex_at(ren, draw, t, nullptr, dst);
                if (drive_out_at && drive_style == 1 && ui.current_name() == "workshop" && !in_yard) {
                    // N10 peel-out: soft puffs of tire smoke where the back wheels spin as it launches
                    const float ms = float(drive_elapsed());
                    const float launch = float(kDriveStyles[1].roll_from) - 300.0f;
                    std::vector<gh::Vec3> backs;
                    const float cxm = (car.min.x + car.max.x) * 0.5f;
                    for (const auto& [node, c] : drive_wheel_parts)
                        if (c.x > cxm && std::none_of(backs.begin(), backs.end(), [&](const gh::Vec3& b) { return gh::length(b - c) < 5; }))
                            backs.push_back(c);
                    const gh::Mat4 vp = gh::perspective(cam.fov_y, float(v3.w) / float(v3.h), std::max(1.0f, cam.distance * 0.02f),
                                                        cam.distance * 20 + 40000) * gh::look_at(cam.eye(), cam.target, {0, 1, 0});
                    auto to_screen = [&](gh::Vec3 w, SDL_FPoint& out) {
                        const float x = vp.at(0, 0) * w.x + vp.at(0, 1) * w.y + vp.at(0, 2) * w.z + vp.at(0, 3);
                        const float y = vp.at(1, 0) * w.x + vp.at(1, 1) * w.y + vp.at(1, 2) * w.z + vp.at(1, 3);
                        const float ww = vp.at(3, 0) * w.x + vp.at(3, 1) * w.y + vp.at(3, 2) * w.z + vp.at(3, 3);
                        if (ww < 1) return false;
                        const SDL_FRect pc = draw.place({float(v3.x) + (x / ww * 0.5f + 0.5f) * float(v3.w),
                                                         float(v3.y) + (0.5f - y / ww * 0.5f) * float(v3.h), 0, 0});
                        out = {pc.x, pc.y};
                        return true;
                    };
                    const SDL_FRect vc = draw.place({float(v3.x), float(v3.y), float(v3.w), float(v3.h)});
                    SDL_Rect clip{int(vc.x), int(vc.y), int(vc.w), int(vc.h)};
                    SDL_SetRenderClipRect(ren, &clip);
                    SDL_BlendMode was_blend;
                    SDL_GetRenderDrawBlendMode(ren, &was_blend);
                    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
                    for (int i = 0; i < 9; ++i) {  // a puff every 120 ms, each lives 1.2 s
                        const float born = launch + float(i) * 120.0f, age = (ms - born) / 1200.0f;
                        if (age <= 0 || age >= 1) continue;
                        for (size_t wi = 0; wi < backs.size(); ++wi) {
                            const gh::Vec3 c = car_place.point(backs[wi]);
                            const float wr = drive_wheel_r;
                            const float side = (backs[wi].z > (car.min.z + car.max.z) * 0.5f ? 1.0f : -1.0f);
                            if ((cam.eye().z - c.z) * side < 0) continue;  // drawn over the 3D: only the wheel on the camera's side
                            const gh::Vec3 at{c.x + 10 + age * 50 + float(i % 3) * 8, c.y - wr * 0.3f + age * wr * 1.6f, c.z + side * (10 + age * 40)};
                            const float r = wr * (0.3f + age * 0.9f);
                            SDL_FPoint m, top;
                            if (!to_screen(at, m) || !to_screen(at + gh::Vec3{0, r, 0}, top)) continue;
                            const float sr = std::max(2.0f, std::abs(top.y - m.y));
                            const Uint8 a0 = Uint8(170 * (1 - age) * std::min(1.0f, age * 6));
                            constexpr int kSeg = 20;
                            SDL_Vertex v[kSeg + 1];
                            int idx[kSeg * 3];
                            v[0] = {m, {0.93f, 0.93f, 0.95f, a0 / 255.0f}, {0, 0}};
                            for (int k = 0; k < kSeg; ++k) {
                                const float an = 6.2831853f * float(k) / kSeg;
                                v[k + 1] = {{m.x + std::cos(an) * sr, m.y + std::sin(an) * sr}, {0.90f, 0.90f, 0.92f, 0.0f}, {0, 0}};
                                idx[k * 3] = 0; idx[k * 3 + 1] = k + 1; idx[k * 3 + 2] = (k + 1) % kSeg + 1;
                            }
                            SDL_RenderGeometry(ren, nullptr, v, kSeg + 1, idx, kSeg * 3);
                        }
                    }
                    SDL_SetRenderDrawBlendMode(ren, was_blend);
                    SDL_SetRenderClipRect(ren, nullptr);
                }
                if (outdoor && ui.current_name() == "auction" && stage_placed_updated && !std::getenv("GH_STAGE_STYLE")) {
                    // The hall: a concrete floor and 3D director's chairs over the painted dirt and chairs (gh::kHallChairs)
                    if (!hall_floor_tex) {
                        const gh::Image fl = gh::hall_floor_image(3);
                        hall_floor_tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, fl.width, fl.height);
                        if (hall_floor_tex) {
                            SDL_UpdateTexture(hall_floor_tex, nullptr, fl.rgba.data(), fl.width * 4);
                            SDL_SetTextureScaleMode(hall_floor_tex, SDL_SCALEMODE_LINEAR);
                        }
                    }
                    if (!hall_chairs_gpu) hall_chairs_gpu = r3d.upload(gh::make_hall_chairs(int(gh::kHallChairs.size())));
                    const SDL_FRect clip_c = draw.place(SDL_FRect{float(v3.x), 0, float(v3.w), 470});
                    SDL_Rect clip{int(clip_c.x), 0, int(clip_c.w), 470};
                    SDL_SetRenderClipRect(ren, &clip);
                    if (hall_floor_tex) {
                        SDL_FRect fd{gh::kHallFloorX0, gh::kHallFloorTop, gh::kHallFloorX1 - gh::kHallFloorX0, 470 - gh::kHallFloorTop};
                        tex_at(ren, draw, hall_floor_tex, nullptr, fd);
                    }
                    if (hall_chairs_gpu) {
                        std::vector<gh::Renderer3D::Item> chairs(1);
                        chairs[0].model = hall_chairs_gpu;
                        const int n = int(gh::kHallChairs.size());
                        const float ppu = 1.7f * std::max(1.0f, scale);
                        const int cw = int(std::lround(gh::kCrowdCell * ppu)), ch = int(std::lround(gh::kHallChairTop * ppu));
                        gh::Camera cc;
                        cc.yaw = 1.5708f;
                        cc.pitch = gh::kCrowdPitch;
                        cc.distance = 20000;
                        cc.fov_y = 2 * std::atan(gh::kHallChairTop * 0.5f * std::cos(cc.pitch) / cc.distance);
                        cc.target = {float(n - 1) * gh::kCrowdCell * 0.5f, gh::kHallChairTop * 0.5f, 0};
                        const float clear0[4] = {0, 0, 0, 0};
                        if (SDL_Texture* ct = r3d.draw(cw * n, ch, cc, chairs, clear0, nullptr, 1, 1)) {
                            SDL_SetTextureBlendMode(ct, SDL_BLENDMODE_BLEND_PREMULTIPLIED);
                            for (int k : gh::kHallChairOrder) {
                                const gh::CrowdChair& c = gh::kHallChairs[size_t(k)];
                                const float g = c.width / gh::kChairBackUnits;
                                SDL_FRect src{float(k * cw), 0, float(cw), float(ch)};
                                SDL_FRect dst{c.x + c.width * 0.5f - gh::kCrowdCell * 0.5f * g, c.top - (gh::kHallChairTop - gh::kChairBackTop) * g,
                                              gh::kCrowdCell * g, gh::kHallChairTop * g};
                                draw.layout.push(chair_dx(c));  // one piece, never stretched across the wide-screen room
                                tex_at(ren, draw, ct, &src, dst);
                                draw.layout.pop();
                            }
                        }
                    }
                    SDL_SetRenderClipRect(ren, nullptr);
                }
                if (outdoor && ui.current_name() == "auction") {  // the painted chairs below the stage take the same light
                    const float* sn = env.sun;
                    auto c8 = [](float f) { return Uint8(std::clamp(f, 0.0f, 1.0f) * 255.0f + 0.5f); };
                    if (sn[0] < 0.99f || sn[1] < 0.99f || sn[2] < 0.99f) {
                        SDL_BlendMode old_mode;
                        SDL_GetRenderDrawBlendMode(ren, &old_mode);
                        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_MOD);
                        SDL_SetRenderDrawColor(ren, c8(sn[0]), c8(sn[1]), c8(sn[2]), 255);
                        SDL_FRect below{float(v3.x), float(v3.y + v3.h), float(v3.w), 470.0f - float(v3.y + v3.h)};
                        fill_at(ren, draw, below);
                        SDL_SetRenderDrawBlendMode(ren, old_mode);
                    }
                    if (bidders_gpu && stage_placed_updated && !crowd_seats.empty()) {  // the crowd in the chairs, backs to us
                        // each person posed in their own cell of the row: seated, looking round now and then, glancing
                        // at whoever bid, paddle up while bid_raise runs (gh::crowd_pose)
                        const float t = float(SDL_GetTicks()) / 1000.0f;
                        crowd_xf.clear();
                        bidders_hide.clear();
                        constexpr float kSeatScale = 0.88f;  // the crowd's size against the chairs
                        for (size_t i = 0; i < crowd_seats.size(); ++i) {
                            const CrowdSeat& cs = crowd_seats[i];
                            const std::string prefix = "c" + std::to_string(i);
                            const float raise = cs.chair < 4 ? bid_raise[cs.chair] : 0.0f;
                            const float g = cs.glance_t;
                            const float look = cs.glance_dir * (g < 0.25f ? g / 0.25f : g < 1.2f ? 1.0f : std::max(0.0f, 1 - (g - 1.2f) / 0.4f));
                            std::map<std::string, gh::Mat4> one;
                            gh::person_pose_nodes(cs.look, prefix, gh::crowd_pose(cs.look, 44.0f / kSeatScale, t, cs.seed, raise, look), one);
                            const gh::Mat4 place = gh::person_place({float(i) * gh::kCrowdCell, 0, 0}, 0, kSeatScale);
                            for (auto& [node, mx] : one) crowd_xf[node] = place * mx;
                            if (raise <= 0) bidders_hide.push_back(gh::person_prop_node(prefix, "paddle"));
                        }
                        std::vector<gh::Renderer3D::Item> crowd(1);
                        crowd[0].model = bidders_gpu;
                        crowd[0].hidden_nodes = &bidders_hide;
                        crowd[0].node_xf = &crowd_xf;
                        const int n = int(crowd_seats.size());
                        const float ppu = 1.7f * std::max(1.0f, scale);  // pixels per unit, about the front row's size
                        const int cw = int(std::lround(gh::kCrowdCell * ppu)), ch = int(std::lround(gh::kCrowdHeight * ppu));
                        gh::Camera cc;
                        cc.yaw = 1.5708f;  // from behind them, a little above, near-flat (far away, narrow)
                        cc.pitch = gh::kCrowdPitch;
                        cc.distance = 20000;
                        cc.fov_y = 2 * std::atan(gh::kCrowdHeight * 0.5f * std::cos(cc.pitch) / cc.distance);
                        cc.ortho = gh::kCrowdHeight * 0.5f * std::cos(cc.pitch);  // flat: no depth fighting on faces
                        cc.target = {float(n - 1) * gh::kCrowdCell * 0.5f, gh::kCrowdBottom + gh::kCrowdHeight * 0.5f, 0};
                        const float clear0[4] = {0, 0, 0, 0};
                        if (SDL_Texture* ct = r3d.draw(cw * n, ch, cc, crowd, clear0, nullptr, 1, 1)) {
                            SDL_SetTextureBlendMode(ct, SDL_BLENDMODE_BLEND_PREMULTIPLIED);
                            const SDL_FRect clip_f = draw.place(SDL_FRect{float(v3.x), 0, float(v3.w), 470});  // wide screens too
                            SDL_Rect clip{int(clip_f.x), int(clip_f.y), int(clip_f.w), int(clip_f.h)};
                            SDL_SetRenderClipRect(ren, &clip);
                            for (int k = 0; k < n; ++k) {
                                const gh::CrowdChair& c = gh::kHallChairs[size_t(crowd_seats[size_t(k)].chair)];
                                const float g = c.width / gh::kChairBackUnits;  // screen units per figure unit
                                const float vis = gh::kCrowdBottom + gh::kCrowdHeight - gh::kChairBackTop;  // above the chair back
                                SDL_FRect src{float(k * cw), 0, float(cw), vis * ppu};
                                SDL_FRect dst{c.x + c.width * 0.5f - gh::kCrowdCell * 0.5f * g, c.top - vis * g,
                                              gh::kCrowdCell * g, vis * g};
                                draw.layout.push(chair_dx(c));  // sits in its chair on wide screens too
                                tex_at(ren, draw, ct, &src, dst);
                                draw.layout.pop();
                            }
                            SDL_SetRenderClipRect(ren, nullptr);
                        }
                    }
                }
            }
            if (photo_mode && photo_room()) {  // the whole screen, kept for the end of the frame
                const float k = std::max(1.0f, scale);
                const int pw = int(std::lround(640 * k)), ph = int(std::lround(480 * k));
                if (!photo_view || photo_view_w != pw || photo_view_h != ph) {
                    if (photo_view) SDL_DestroyTexture(photo_view);
                    photo_view = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, pw, ph);
                    photo_view_w = pw;
                    photo_view_h = ph;
                }
                if (SDL_Texture* t = photo_view ? r3d.draw(pw, ph, cam, items, bg, sky, sky ? float(ph - 10) / float(ph) : 1) : nullptr) {
                    SDL_Texture* before = SDL_GetRenderTarget(ren);
                    SDL_SetRenderTarget(ren, photo_view);
                    SDL_RenderTexture(ren, t, nullptr, nullptr);
                    SDL_SetRenderTarget(ren, before);
                }
            }
            if (phoenix_shot >= 0 && ui.current_name() == "workshop" && mech()) {  // trades C5: the restored chassis' photo
                const int num = phoenix_shot;
                phoenix_shot = -1;
                constexpr int tw = 256, th = 192;
                SDL_Texture* shot = r3d.draw(tw, th, cam, items, bg, nullptr);
                SDL_Texture* frame = shot ? SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, tw, th) : nullptr;
                if (frame) {
                    SDL_Texture* before = SDL_GetRenderTarget(ren);
                    SDL_SetRenderTarget(ren, frame);
                    SDL_RenderTexture(ren, shot, nullptr, nullptr);
                    SDL_Surface* pix = SDL_RenderReadPixels(ren, nullptr);
                    SDL_SetRenderTarget(ren, before);
                    SDL_DestroyTexture(frame);
                    std::error_code ec;
                    const std::filesystem::path dir = gh::u8path(gh::photo_dir(userdir, mech()->name));
                    std::filesystem::create_directories(dir, ec);
                    char name[32];
                    std::snprintf(name, sizeof name, "phoenix_%05d.png", num);
                    if (pix) {
                        SDL_SavePNG(pix, gh::u8str(dir / name).c_str());
                        SDL_DestroySurface(pix);
                    }
                    bay_car = nullptr;  // the bay wall gets the new photo
                }
            }
            if (!modeler_thumb_pending.empty() && ui.current_name() == "modeler") {  // the Open list's picture (B15)
                const std::string stem = modeler_thumb_pending;
                modeler_thumb_pending.clear();
                std::vector<std::string> grid{"model"};
                std::vector<gh::Renderer3D::Item> shot_items = items;
                if (!shot_items.empty()) { shot_items[0].hidden_nodes = &grid; shot_items[0].tints = nullptr; }
                for (size_t k = 1; k < shot_items.size();)
                    if (shot_items[k].model == ghost_gpu) shot_items.erase(shot_items.begin() + long(k)); else ++k;
                constexpr int tw = 340, th = 256;  // twice the list's box, scaled down when drawn
                SDL_Texture* shot = r3d.draw(tw, th, cam, shot_items, bg, nullptr);
                SDL_Texture* frame = shot ? SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, tw, th) : nullptr;
                if (frame) {
                    SDL_Texture* before = SDL_GetRenderTarget(ren);
                    SDL_SetRenderTarget(ren, frame);
                    SDL_RenderTexture(ren, shot, nullptr, nullptr);
                    SDL_Surface* pix = SDL_RenderReadPixels(ren, nullptr);
                    SDL_SetRenderTarget(ren, before);
                    SDL_DestroyTexture(frame);
                    std::error_code ec;
                    const bool is_prop = stem.rfind("Prop: ", 0) == 0;  // props' pictures go with the props
                    const std::string& tdir = is_prop ? prop_thumbs_dir : model_thumbs_dir;
                    std::filesystem::create_directories(gh::u8path(tdir), ec);
                    const std::string file = gh::u8str(gh::u8path(tdir) / gh::u8path((is_prop ? stem.substr(6) : stem) + ".png"));
                    if (pix) {
                        SDL_SavePNG(pix, file.c_str());
                        SDL_DestroySurface(pix);
                    }
                    draw.forget_file(file);
                }
            }
            if (modeler_photo_pending && ui.current_name() == "modeler") {  // Photo tool: the model alone, no grid
                modeler_photo_pending = false;
                flash_until = SDL_GetTicks() + 250;
                std::vector<std::string> grid{"model"};
                std::vector<gh::Renderer3D::Item> shot_items = items;
                if (!shot_items.empty()) { shot_items[0].hidden_nodes = &grid; shot_items[0].tints = nullptr; }
                for (size_t k = 1; k < shot_items.size();)  // no ghost either
                    if (shot_items[k].model == ghost_gpu) shot_items.erase(shot_items.begin() + long(k)); else ++k;
                const float k = std::max(2.0f, scale);
                const int pw = int(std::lround(640 * k)), ph = int(std::lround(480 * k));
                SDL_Texture* shot = r3d.draw(pw, ph, cam, shot_items, bg, nullptr);
                SDL_Texture* frame = shot ? SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, pw, ph) : nullptr;
                if (frame) {
                    SDL_Texture* before = SDL_GetRenderTarget(ren);
                    SDL_SetRenderTarget(ren, frame);
                    SDL_RenderTexture(ren, shot, nullptr, nullptr);
                    SDL_Surface* pix = SDL_RenderReadPixels(ren, nullptr);
                    SDL_SetRenderTarget(ren, before);
                    SDL_DestroyTexture(frame);
                    const std::filesystem::path dir = gh::u8path(models_dir) / "photos";
                    std::error_code ec;
                    std::filesystem::create_directories(dir, ec);
                    std::string file = gh::free_snapshot_name(gh::u8str(dir), 10000);
                    if (pix && !file.empty() && SDL_SavePNG(pix, file.c_str())) modeler.status = "Photo saved: " + gh::u8str(gh::u8path(file).filename()) + " in models/photos.";
                    else modeler.status = "Couldn't save the photo.";
                    if (pix) SDL_DestroySurface(pix);
                }
            }
            if ((turntable_left > 0 || !owners_pic_pending.empty()) && ui.current_name() == "editor") {
                // G1 / G3: the vehicle alone (no ghost), drawn off screen at 320x240 (picture: 480x360)
                std::vector<gh::Renderer3D::Item> shot_items = items;
                for (size_t k = 1; k < shot_items.size();)
                    if (shot_items[k].model == ghost_gpu) shot_items.erase(shot_items.begin() + long(k)); else ++k;
                if (!shot_items.empty()) shot_items[0].tints = nullptr;
                const bool pic = !owners_pic_pending.empty();
                const int pw = pic ? 480 : 320, ph = pic ? 360 : 240;
                gh::Camera c = cam;
                if (!pic) c.yaw = turntable_yaw0 + 6.2831853f * float(kTurntableFrames - turntable_left) / float(kTurntableFrames);
                SDL_Texture* shot = r3d.draw(pw, ph, c, shot_items, bg, nullptr);
                SDL_Texture* frame = shot ? SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, pw, ph) : nullptr;
                SDL_Surface* rgba = nullptr;
                if (frame) {
                    SDL_Texture* before = SDL_GetRenderTarget(ren);
                    SDL_SetRenderTarget(ren, frame);
                    SDL_RenderTexture(ren, shot, nullptr, nullptr);
                    if (SDL_Surface* pix = SDL_RenderReadPixels(ren, nullptr)) {
                        rgba = SDL_ConvertSurface(pix, SDL_PIXELFORMAT_RGBA32);
                        SDL_DestroySurface(pix);
                    }
                    SDL_SetRenderTarget(ren, before);
                    SDL_DestroyTexture(frame);
                }
                if (pic) {
                    const std::string file = owners_pic_pending;
                    owners_pic_pending.clear();
                    flash_until = SDL_GetTicks() + 250;
                    editor.status = rgba && SDL_SavePNG(rgba, file.c_str()) ? "Owner's manual picture saved." : "Couldn't save the picture.";
                    draw.forget_file(file);
                } else {
                    if (rgba && rgba->w == pw && rgba->h == ph) {
                        std::vector<uint8_t> px(size_t(pw) * size_t(ph) * 4);
                        for (int y = 0; y < ph; ++y)
                            std::memcpy(px.data() + size_t(y) * size_t(pw) * 4, static_cast<const uint8_t*>(rgba->pixels) + size_t(y) * size_t(rgba->pitch), size_t(pw) * 4);
                        turntable_frames.push_back(std::move(px));
                    }
                    if (--turntable_left == 0) {
                        const auto dir = gh::u8path(userdir.empty() ? "." : userdir) / "clips";
                        std::error_code ec;
                        std::filesystem::create_directories(dir, ec);
                        const std::string file = gh::u8str(dir / gh::u8path(turntable_name + ".gif"));
                        editor.status = gh::write_gif(file, turntable_frames, pw, ph, 6)
                            ? "Saved clips/" + turntable_name + ".gif" : "Couldn't save the turntable clip.";
                        turntable_frames.clear();
                    }
                }
                if (rgba) SDL_DestroySurface(rgba);
            }
            // Camera (0x40d172): the car drawn over the whole 640x480 frame, the Mekada logo at 5,5, saved under
            // SnapShots/<mechanic>/NNN (first free number below 1000; Enhanced keeps going), then a white flash.
            if (photo_pending && photo_room()) {
                photo_pending = false;
                flash_until = SDL_GetTicks() + 250;
                float k = std::max(1.0f, scale);
                int pw = int(std::lround(640 * k)), ph = int(std::lround(480 * k));
                SDL_Texture* shot = r3d.draw(pw, ph, cam, items, bg, sky, sky ? float(ph - 10) / float(ph) : 1);
                SDL_Texture* frame = shot ? SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, pw, ph) : nullptr;
                if (frame) {
                    SDL_Texture* before = SDL_GetRenderTarget(ren);
                    SDL_SetRenderTarget(ren, frame);
                    SDL_RenderTexture(ren, shot, nullptr, nullptr);
                    if (SDL_Texture* logo = photo_mode ? nullptr : draw.image("gfx/Gfx24/overlays/mekadalogo.png")) {  // photo mode: a clean shot
                        SDL_FRect at{5 * k, 5 * k, 128 * k, 213 * k};
                        tex_at(ren, draw, logo, nullptr, at);
                    }
                    SDL_Surface* pix = SDL_RenderReadPixels(ren, nullptr);
                    SDL_SetRenderTarget(ren, before);
                    SDL_DestroyTexture(frame);
                    std::filesystem::path dir = gh::u8path(gh::photo_dir(userdir, mech() ? mech()->name : ""));
                    std::error_code ec;
                    std::filesystem::create_directories(dir, ec);
                    std::string file = gh::free_snapshot_name(gh::u8str(dir), settings.updated() ? gh::kManyPhotos : 1000);
                    if (pix && !file.empty() && SDL_SavePNG(pix, file.c_str())) {
                        SDL_Log("photo saved: %s", file.c_str());
                        if (mech()) { gh::add_stat(*mech(), "photos"); ++badge_facts.photos; save_mech_raw(); }
                    }
                    else SDL_Log("photo not saved: %s", SDL_GetError());
                    if (pix) SDL_DestroySurface(pix);
                }
            }
        }
        if (ui.current_name() == "editor") {  // its page around the 3D view, then its buttons again on top
            if (!car_gpu) draw.fill_rect({float(v3.x), float(v3.y), float(v3.w), float(v3.h)}, {77, 74, 77, 255});
            {
                const auto spots = editor_bolts();
                for (size_t k = 0; k < spots.size(); ++k) {  // the chosen part's bolts, drawn like the Air Ratchet's
                    const SDL_FPoint s = spots[k];
                    const bool held = editor.bolt_mode && int(k) == editor.held_bolt;  // picked up to move: orange
                    draw.fill_rect({s.x - 3, s.y - 3, 6, 6}, held ? SDL_Color{200, 90, 0, 255} : SDL_Color{120, 120, 120, 255});
                    draw.fill_rect({s.x - 2, s.y - 2, 4, 4}, held ? SDL_Color{255, 160, 40, 255} : SDL_Color{255, 255, 255, 255});
                }
            }
            if (editor.bolt_mode && in_view3d(mouse))
                if (int b = editor_bolt_at(mouse); b >= 0) {
                    SDL_FPoint s = editor_bolts()[size_t(b)];
                    draw.draw("gfx/Gfx24/overlays/boltarrow.png", s.x - 133, s.y - 121, true);
                }
            editor.draw(draw, fonts);
            ui.draw(draw);
            if (editor.picker_open) draw.layout.push(draw.layout.centre_dx());  // its list sits in the middle
            editor.draw_picker(draw, fonts);
            if (editor.picker_open && editor.list_title.rfind("PARTS BIN PICTURE", 0) == 0 && editor.selected >= 0 && car_gpu && r3d.ok()) {
                // D3: the part as its Parts Bin slot shows it (a slot of the wide bin, black like the bin)
                const gh::PartDef& pd = editor.def().parts[size_t(editor.selected)];
                gh::Vec3 lo, hi;
                const SDL_FRect slot{gh::CarEditor::kPicker.x + gh::CarEditor::kPicker.w - 112.0f, gh::CarEditor::kPicker.y + 40.0f, 96, 50};
                SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
                fill_at(ren, draw, slot);
                if (part_box(pd.mesh, lo, hi)) {
                    float turn = 0.7f, tilt = -0.35f;
                    gh_bin_view(pd, lo, hi, turn, tilt);
                    gh::Camera bc;
                    bc.target = {0, 0, 0};
                    bc.yaw = 0;
                    bc.pitch = 0;
                    bc.fov_y = 0.25f;
                    bc.distance = 3000;
                    const float units_per_px = 2 * bc.distance * std::tan(bc.fov_y / 2) / slot.h;
                    const float radius = std::max(0.5f, gh::length(hi - lo) / 2);
                    const float fit = std::min(slot.w, slot.h - 10) * 0.5f * units_per_px / radius;
                    gh::Mat4 sc;
                    sc.at(0, 0) = sc.at(1, 1) = sc.at(2, 2) = fit;
                    std::vector<gh::Renderer3D::Item> items(1);
                    gh::Renderer3D::Item& it = items[0];
                    it.model = car_gpu;
                    it.transform = gh::translate({0, 5 * units_per_px, 0}) * gh::rotate({0, 1, 0}, turn) * gh::rotate({0, 0, 1}, tilt) * sc *
                                   gh::translate((lo + hi) * -0.5f);
                    std::copy(std::begin(car_paint), std::end(car_paint), std::begin(it.paint));
                    it.paint_tex = paint_gpu.get();
                    it.finish_map = fin_gpu.get();
                    it.finish = car_finish;
                    set_paint2(it.paint2);
                    if (!car_looks.empty() && settings.updated()) it.looks = &car_looks;
                    it.show_open = true;
                    static std::vector<std::string> hid;
                    hid.clear();
                    for (const auto& dp : car.parts) if (dp.node != pd.mesh) hid.push_back(dp.node);
                    it.hidden_nodes = &hid;
                    int ow = 0, oh = 0;
                    SDL_GetCurrentRenderOutputSize(ren, &ow, &oh);
                    const float scale = std::min(ow / float(draw.layout.width()), oh / 480.0f);
                    const float black[4] = {0, 0, 0, 1};
                    if (SDL_Texture* tx = r3d.draw(int(std::lround(slot.w * scale)), int(std::lround(slot.h * scale)), bc, items, black, nullptr, 1, 1))
                        tex_at(ren, draw, tx, nullptr, slot);
                }
                const std::string nm = font_tiny.fit(pd.name, int(slot.w) - 4);
                font_tiny.draw(draw, nm, slot.x + (slot.w - float(font_tiny.width(nm))) / 2, slot.y + slot.h - float(font_tiny.height()) - 1);
            }
            if (editor.picker_open) draw.layout.pop();
        }
        if (ui.current_name() == "modeler") {
            if (!car_gpu) draw.fill_rect({float(v3.x), float(v3.y), float(v3.w), float(v3.h)}, {77, 74, 77, 255});
            const auto hs = modeler.handles();  // the chosen piece's point handles, like the bolt marks
            for (size_t i = 0; i < hs.size(); ++i) {
                SDL_FPoint s;
                if (!modeler_spot(hs[i].at, s) || !in_view3d(s)) continue;
                const bool on = int(i) == modeler.active_handle;
                if (gh::ModelCreator::gizmo(hs[i].kind)) {  // drag handles (B3): x red, y green, z blue
                    const bool mv = hs[i].kind == gh::ModelCreator::HandleKind::move;
                    const SDL_Color c = hs[i].index == 0 ? SDL_Color{220, 60, 50, 255} : hs[i].index == 1 ? SDL_Color{60, 170, 60, 255}
                                                                                                  : SDL_Color{60, 90, 220, 255};
                    SDL_FPoint o;
                    if (mv && modeler.selected >= 0 && modeler_spot(modeler.doc.pieces[size_t(modeler.selected)].pos, o))
                        for (int d = 1; d < 12; ++d) {  // a dotted stem from the center
                            const float t = float(d) / 12;
                            draw.fill_rect({o.x + (s.x - o.x) * t - 0.5f, o.y + (s.y - o.y) * t - 0.5f, 1.5f, 1.5f}, c);
                        }
                    const float r = mv ? 4.0f : 3.0f;
                    draw.fill_rect({s.x - r, s.y - r, r * 2, r * 2}, on ? SDL_Color{255, 220, 40, 255} : SDL_Color{40, 40, 50, 255});
                    draw.fill_rect({s.x - r + 1, s.y - r + 1, r * 2 - 2, r * 2 - 2}, mv ? c : SDL_Color{255, 255, 255, 255});
                    if (!mv) draw.fill_rect({s.x - 1, s.y - 1, 2, 2}, c);
                    continue;
                }
                const bool cut = hs[i].kind == gh::ModelCreator::HandleKind::cut_radius;
                draw.fill_rect({s.x - 3, s.y - 3, 6, 6}, on ? SDL_Color{255, 220, 40, 255} : SDL_Color{60, 60, 70, 255});
                draw.fill_rect({s.x - 2, s.y - 2, 4, 4}, cut ? SDL_Color{240, 120, 40, 255} : SDL_Color{255, 255, 255, 255});
            }
            if (modeler.part_mode)  // the part's bolts, drawn like the Air Ratchet's
                for (const auto& b : modeler.part.bolts) {
                    SDL_FPoint s;
                    if (!modeler_spot({b[0], b[1], b[2]}, s) || !in_view3d(s)) continue;
                    draw.fill_rect({s.x - 3, s.y - 3, 6, 6}, {120, 120, 120, 255});
                    draw.fill_rect({s.x - 2, s.y - 2, 4, 4}, {255, 255, 255, 255});
                }
            modeler.draw(draw, fonts);
            ui.draw(draw);
            modeler.thumb_dir = settings.updated() ? model_thumbs_dir : std::string();
            modeler.prop_thumb_dir = prop_thumbs_dir;
            const bool mid = modeler.picker_open && !modeler.picker_beside();  // TOOLS stands beside the model (H2)
            if (mid) draw.layout.push(draw.layout.centre_dx());  // other lists sit in the middle
            modeler.draw_picker(draw, fonts);
            if (mid) draw.layout.pop();
        }
        if (SDL_GetTicks() < flash_until) {  // the camera's flash
            float a = float(flash_until - SDL_GetTicks()) / 250.0f;
            SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(ren, 255, 255, 255, Uint8(std::clamp(a, 0.0f, 1.0f) * 255));
            SDL_FRect all{0, 0, 640, 480};
            fill_at(ren, draw, all);
        }
        if (in_yard && mech() && car_state) {
            auto list = yard_list();
            auto& yard = yard_bank().yard;
            if (list.empty() && settings.updated()) {
                const bool none = enh_yard.yard.empty();
                std::string line = none ? "No " + car_def.name + " in the yard today." : "Nothing left in this area on the " + car_def.name + " wrecks.";
                font_std.draw(draw, font_std.fit(line, v3.w - 16), float(v3.x) + 8, float(v3.y) + 6);
                font_tiny.draw(draw, font_tiny.fit(std::to_string(mech()->wrecks.size()) + " wrecks in the rows. New ones come in every few jobs.", v3.w - 16),
                               float(v3.x) + 8, float(v3.y) + 26);
                if (const char* day = gh::yardstock::day_name(gh::yardstock::YardDay(mech()->yard_day)); *day)
                    font_tiny.draw(draw, day, float(v3.x) + 8, float(v3.y) + 40);
            } else if (list.empty()) {
                font_std.draw(draw, "Nothing on these shelves.", float(v3.x) + 8, float(v3.y) + 8);
            } else {
                const YardTag tag = yard_tag();
                (void)yard;
                if (tag.ok) {
                    static const char* grades[4] = {"worn out", "poor", "fair", "perfect"};
                    std::string line = tag.name + "  ($" + money(tag.price) + ")";
                    font_std.draw(draw, font_std.fit(line, v3.w - 16), float(v3.x) + 8, float(v3.y) + 6);
                    std::string sub = std::string(grades[std::clamp(tag.condition, 0, 3)]) + "   " + std::to_string(tag.n) + " of " + std::to_string(tag.count);
                    if (settings.updated()) {  // J4: which row its wreck is in, and what it costs new; J6 today; J7 rare
                        sub += "   Row " + std::string(1, char('A' + std::clamp(tag.row, 0, 25))) + "   New about $" + money(tag.new_value);
                        std::string third = gh::yardstock::day_name(gh::yardstock::YardDay(mech()->yard_day));
                        if (const gh::PartDef* rp = car_def.part(tag.part.id); tag.rare && rp && rp->custom) third += std::string(third.empty() ? "" : "   ") + "Rare find!";
                        if (!third.empty()) font_tiny.draw(draw, third, float(v3.x) + 8, float(v3.y) + 40);
                    }
                    font_tiny.draw(draw, sub, float(v3.x) + 8, float(v3.y) + 26);
                }
            }
            draw_bin();  // the Purchase Bin shows the parts bin
            auto card_button = [&](const SDL_FRect& r, const std::string& label) {
                set_rgba(card_edge, 255);
                rect_at(ren, draw, r);
                set_rgba(card_fill, 220);
                SDL_FRect in{r.x + 1, r.y + 1, r.w - 2, r.h - 2};
                fill_at(ren, draw, in);
                const std::string t = font_std.fit(label, int(r.w) - 6);
                font_std.draw(draw, t, r.x + (r.w - float(font_std.width(t))) / 2, r.y + std::floor((r.h - float(font_std.height())) / 2));
            };
            if (yard_pull.on()) {  // O1: the part's bolts on the wreck (white = in, black = out), the BOLT arrow, the Air Ratchet box
                for (const auto& sp : yard_pull_spots()) {
                    SDL_FRect o{sp.at.x - 3, sp.at.y - 3, 6, 6}, r{sp.at.x - 2, sp.at.y - 2, 4, 4};
                    const bool tried = ((yard_pull.tried >> sp.bolt) & 1u) && sp.in;
                    SDL_SetRenderDrawColor(ren, tried ? 170 : 120, tried ? 60 : 120, tried ? 30 : 120, 255);
                    fill_at(ren, draw, o);
                    const Uint8 c = sp.in ? 255 : 0;
                    SDL_SetRenderDrawColor(ren, c, c, c, 255);
                    fill_at(ren, draw, r);
                }
                if (const int b = yard_pull_under(mouse); b >= 0)
                    for (const auto& sp : yard_pull_spots())
                        if (sp.bolt == b) draw.draw("gfx/Gfx24/overlays/boltarrow.png", sp.at.x - 133, sp.at.y - 121, true);
                SDL_FRect box{float(v3.x) + 4, float(v3.y) + 56, float(v3.w) - 8, 36};
                SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
                SDL_SetRenderDrawColor(ren, 0, 0, 0, 190);
                fill_at(ren, draw, box);
                int left = 0;
                for (int b = 0; b < yard_pull.bolts; ++b) left += ((yard_pull.out >> b) & 1u) ? 0 : 1;
                font_std.draw(draw, "Air Ratchet   $" + money(yard_pull.price), box.x + 6, box.y + 2);
                font_tiny.draw(draw, font_tiny.fit(std::to_string(left) + (left == 1 ? " bolt" : " bolts") + " to go. Rusty ones take a few turns.", int(box.w) - 12), box.x + 6, box.y + 21);
                card_button(yard_pull_rect(), "Stop");
            } else if (const float pp = yard_pull_offer(); pp > 0) {
                card_button(yard_pull_rect(), "Pull It $" + std::to_string(int(pp)));
            }
            if (yard_pull.on()) {
            } else if (settings.updated() && yard_draw_on >= 0) {  // J8: Buy Whole Wreck, the card button look
                const SDL_FRect r = yard_wreck_rect();
                set_rgba(card_edge, 255);
                rect_at(ren, draw, r);
                set_rgba(card_fill, 220);
                SDL_FRect in{r.x + 1, r.y + 1, r.w - 2, r.h - 2};
                fill_at(ren, draw, in);
                const std::string t = font_std.fit("Buy Whole Wreck", int(r.w) - 6);
                font_std.draw(draw, t, r.x + (r.w - float(font_std.width(t))) / 2, r.y + std::floor((r.h - float(font_std.height())) / 2));
            } else if (settings.updated() && !mech()->wrecks.empty()) {
                const std::string t = "Click a wreck to buy the whole thing.";
                font_tiny.draw(draw, t, float(v3.x) + 8, float(v3.y + v3.h) - 18);
            }
            if (settings.updated() && !yard_pull.on()) draw_store_to(yard_store_to_rect());  // B4
            if (settings.updated() && !yard_pull.on() && !mech()->sell_pile.empty()) {  // J5: Sell Pile (count), the card button look
                const SDL_FRect r = yard_pile_rect();
                set_rgba(card_edge, 255);
                rect_at(ren, draw, r);
                set_rgba(card_fill, 220);
                SDL_FRect in{r.x + 1, r.y + 1, r.w - 2, r.h - 2};
                fill_at(ren, draw, in);
                const std::string t = font_std.fit("Sell Pile (" + std::to_string(mech()->sell_pile.size()) + ")", int(r.w) - 6);
                font_std.draw(draw, t, r.x + (r.w - float(font_std.width(t))) / 2, r.y + std::floor((r.h - float(font_std.height())) / 2));
            }
        }
        if (ui.current_name() == "workshop" && mech()) {
            if (const gh::Job* j = job_by_id(mech()->job)) {
                draw.draw("gfx/Gfx24/overlays/job/jobtab.png", job_tab.x, job_tab.y);
                std::string img = request_image(*j);
                if (!img.empty()) draw.draw_fit(img, job_tab.x + 21, job_tab.y + 33, 75, 75);
            }
        }
        if (const auto plates = bay_plates(); !plates.empty() && !photo_mode) {  // shop growth: the bay plates
            gh::Mechanic* m = mech();
            SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
            for (const auto& pl : plates) {
                const bool cur = pl.bay == m->bay;
                const bool hot = mouse.x >= pl.r.x && mouse.x < pl.r.x + pl.r.w && mouse.y >= pl.r.y && mouse.y < pl.r.y + pl.r.h;
                set_rgba(SDL_Color{0, 0, 0, 255}, cur ? 235 : hot ? 210 : 150);  // white text stays readable on every plate
                fill_at(ren, draw, pl.r);
                set_rgba(cur || hot ? card_edge : SDL_Color{120, 120, 120, 255}, 255);
                rect_at(ren, draw, pl.r);
                if (cur) { SDL_FRect in{pl.r.x + 1, pl.r.y + 1, pl.r.w - 2, pl.r.h - 2}; rect_at(ren, draw, in); }  // the bay you're in: a double gold edge
                std::string t = pl.bay >= 0 ? (gh::bays::is_bike_bay(*m, pl.bay) ? std::string("BIKE") : "BAY " + std::to_string(pl.bay + 1)) : pl.bay == -2 ? "CREW" : pl.bay == -3 ? (lift_up ? "LOWER" : "LIFT") : "PLANS";
                const float tx = pl.r.x + (pl.r.w - float(font_tiny.width(t))) / 2 - (pl.bay >= 0 ? 4 : 0);
                font_tiny.draw(draw, t, tx, pl.r.y + std::floor((pl.r.h - float(font_tiny.height())) / 2));
                if (pl.bay >= 0) {  // the bay's state: gray empty, yellow working, green done, red late
                    const auto st = gh::bays::info(*m, pl.bay).state;
                    const SDL_Color c = st == gh::bays::State::empty ? SDL_Color{110, 110, 110, 255} : st == gh::bays::State::done ? SDL_Color{60, 200, 70, 255}
                                      : st == gh::bays::State::late ? SDL_Color{220, 50, 40, 255} : SDL_Color{240, 200, 40, 255};
                    set_rgba(c, 255);
                    SDL_FRect dot{pl.r.x + pl.r.w - 11, pl.r.y + pl.r.h / 2 - 3, 6, 6};
                    fill_at(ren, draw, dot);
                }
                if (pl.bay == -2 && !gh::crew::ads(*m).empty()) {  // Help Wanted replies waiting: a gold dot
                    set_rgba(card_edge, 255);
                    SDL_FRect dot{pl.r.x + pl.r.w - 9, pl.r.y + 3, 5, 5};
                    fill_at(ren, draw, dot);
                }
            }
        }
        if (SDL_FRect panel{}; !photo_mode && !dlg.open()) {  // shop growth: the Shop Plans sheet
            const auto rows = plans_layout(panel);
            if (gh::Mechanic* m = mech(); m && !rows.empty()) {
                SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
                set_rgba(card_fill, 240);
                fill_at(ren, draw, panel);
                set_rgba(card_edge, 255);
                rect_at(ren, draw, panel);
                const std::string title = "SHOP PLANS   cash $" + money(m->cash);
                font_tiny.draw(draw, title, panel.x + 8, panel.y + 6);
                const auto all = gh::plans::steps(*m);
                for (const auto& row : rows) {
                    const bool hot = mouse.x >= row.r.x && mouse.x < row.r.x + row.r.w && mouse.y >= row.r.y && mouse.y < row.r.y + row.r.h;
                    set_rgba(hot ? card_edge : SDL_Color{90, 90, 90, 255}, hot ? 255 : 160);
                    rect_at(ren, draw, row.r);
                    if (row.id.rfind("tab:", 0) == 0) {
                        const std::string t = row.id == "tab:shop" ? "SHOP" : "LOOKS";
                        if (row.id.substr(4) == plans_group) { set_rgba(card_edge, 90); fill_at(ren, draw, row.r); }
                        font_tiny.draw(draw, t, row.r.x + (row.r.w - float(font_tiny.width(t))) / 2, row.r.y + (row.r.h - float(font_tiny.height())) / 2);
                        continue;
                    }
                    if (row.id == "close") {
                        font_tiny.draw(draw, "CLOSE", row.r.x + (row.r.w - float(font_tiny.width("CLOSE"))) / 2, row.r.y + (row.r.h - float(font_tiny.height())) / 2);
                        continue;
                    }
                    const gh::plans::Step* st = gh::plans::find(all, row.id);
                    if (!st) continue;
                    const auto can = gh::plans::can_buy(*m, row.id);
                    std::string right = can == gh::plans::Can::owned ? "BUILT"
                                      : can == gh::plans::Can::rank ? std::string(gh::skill_level(st->rank).name) + " needed"
                                      : "$" + money(float(st->cost));
                    if (st->cost <= 0 && row.id == "bay") right = "ALL BUILT";
                    const float rw = float(font_tiny.width(right));
                    font_tiny.draw(draw, st->name, row.r.x + 6, row.r.y + 2);
                    font_tiny.draw(draw, right, row.r.x + row.r.w - rw - 6, row.r.y + 2);
                    font_tiny.draw(draw, font_tiny.fit(st->what, int(row.r.w) - 12), row.r.x + 6, row.r.y + 2 + float(font_tiny.height()));
                }
            }
        }
        if (ui.current_name() == "workshop" && car_state && gh::car_complete(*car_state, shop.tab)) {
            // ASSEMBLED in the view's top right corner once the tab's region is all there; its color is the
            // worst fitted part's condition (red worn out / poor, yellow fair, green perfect).
            int worst = 3;
            for (const auto& f : car_state->fitted())
                if (const gh::PartDef* d = car_def.part(f.id); d && !d->custom && (shop.tab == 0 || int(d->region) == shop.tab))
                    worst = std::min(worst, f.condition);
            static const char* assem[3] = {"assemr", "assemy", "assemg"};
            const SDL_Rect& av = ui.current().view3d;
            float ax = float(av.x + av.w - 92);
            draw.draw(std::string("gfx/Gfx24/overlays/") + assem[std::clamp(worst - 1, 0, 2)] + ".png", ax, float(av.y));
        }
        // Enhanced dyno: the DYNO plate under ASSEMBLED, the monitor during a run, and the sheet it prints
        if (dyno_start && (ui.current_name() != "workshop" || !car_state)) dyno_start = 0;  // left mid-run: no sheet
        if (dyno_start && SDL_GetTicks() >= dyno_start + Uint64(kDynoSecs * 1000)) {
            dyno_start = 0;
            dyno_card = true;
            if (gh::Mechanic* m = mech())
                if (gh::OwnedCar* c = m->workshop_car(); c && car_def.id == c->car_id) {
                    c->dyno = dyno_live;
                    ++c->dyno_runs;
                    c->dyno_best = std::max(c->dyno_best, dyno_live.hp);
                    gh::dyno_wall_add(m->dyno_wall, {car_def.id, car_def.name, dyno_live});  // the bay's wall of best pulls
                    save_mech();
                }
            if (dyno_bay_on) ++dyno_bay_rev;  // the monitor shows the new curve
            shop.status = gh::dyno_line(dyno_live) + ".";
            if (gh::Job* dj = diag_job(); dj && gh::diag::dyno_factor(*dj) < 0.99f) shop.status += " Well down on power.";
            sounds.play("sound/Sound16/dialog/dialog8.wav");
        }
        if (!dyno_shown() && !dyno_start) leave_dyno_bay();  // another tab, the paint picker, the car gone: back in the shop
        if (dyno_shown() && !dyno_start && !dyno_card) {
            auto plate = [&](SDL_FRect r, const char* t) {
                const bool over = in_rect(r, mouse);
                SDL_SetRenderDrawColor(ren, 0, 0, 0, 230);
                fill_at(ren, draw, r);
                SDL_SetRenderDrawColor(ren, over ? 255 : 214, over ? 210 : 165, over ? 80 : 33, 255);
                rect_at(ren, draw, r);
                font_tiny.draw(draw, t, r.x + (r.w - float(font_tiny.width(t))) / 2, r.y + (r.h - float(font_tiny.height())) / 2 + (over ? 1.0f : 0.0f));
            };
            const DynoActions act = dyno_actions();
            plate(act.run, act.bay ? "RUN AGAIN" : "DYNO");
            if (act.bay) plate(act.back, "BACK TO SHOP");
            if (act.can_pin) plate(act.pin, act.pinned ? "UNPIN" : "PIN TO WALL");
        }
        if ((dyno_start || dyno_card) && ui.current_name() == "workshop" && car_state) {  // Enhanced Screens placement
            const SDL_Rect& av = ui.current().view3d;
            if (dyno_start)  // along the bottom of the view
                draw_dyno_monitor({float(av.x) + 6, float(av.y + av.h) - 92, std::min(300.0f, float(av.w) - 12), 86}, dyno_live,
                                  float(SDL_GetTicks() - dyno_start) / 1000.0f, dyno_car_best(), dyno_bay_on ? dyno_session_runs : 0);
            if (dyno_card) {  // over the middle of the view
                const SDL_FPoint sz = dyno_sheet_size(dyno_live);
                draw_dyno_sheet({float(av.x) + (float(av.w) - sz.x) / 2, float(av.y) + (float(av.h) - sz.y) / 2, sz.x, sz.y}, dyno_live, car_def.name);
            }
        }
        if (ui.current_name() == "workshop" && car_state) {
            // "Use arrow keys to rotate view" in the view's top left corner, always on (0x410563, black see-through).
            const SDL_Rect& uv = ui.current().view3d;
            draw.draw("gfx/Gfx24/overlays/usekeys.png", float(uv.x), float(uv.y), true);
        }
        if (((ui.current_name() == "carlot" && settings.lot_updated() && !lot_overview) || ui.current_name() == "truckyard") && mech()) {
            const SDL_FRect r = ty_toggle_rect;  // Truck Yard / Car Lot, the card button look
            set_rgba(card_edge, 255);
            rect_at(ren, draw, r);
            set_rgba(card_fill, 220);
            SDL_FRect in{r.x + 1, r.y + 1, r.w - 2, r.h - 2};
            fill_at(ren, draw, in);
            const std::string t = font_std.fit(ui.current_name() == "truckyard" ? "Car Lot" : "Truck Yard", int(r.w) - 6);
            font_std.draw(draw, t, r.x + (r.w - float(font_std.width(t))) / 2, r.y + std::floor((r.h - float(font_std.height())) / 2));
        }
        if (ui.current_name() == "truckyard" && mech() && settings.updated())
            if (const gh::OwnedCar* c = ty_car()) {  // the bay's four boxes and its buttons, as on the car lot
                const std::string cells[4] = {std::to_string(c->career_num), "$" + money(c->purchase_cost),
                                              gh::format_time(c->repair_time), "$" + money(c->repair_cost)};
                const float centers[4] = {108, 245, 383, 521};
                for (int i = 0; i < 4; ++i)
                    font_std.draw(draw, cells[i], centers[i] - float(font_std.width(cells[i])) / 2, 428);
                auto button = [&](const SDL_FRect& r, const std::string& label) {
                    set_rgba(card_edge, 255);
                    rect_at(ren, draw, r);
                    set_rgba(card_fill, 220);
                    SDL_FRect in{r.x + 1, r.y + 1, r.w - 2, r.h - 2};
                    fill_at(ren, draw, in);
                    const std::string t = font_std.fit(label, int(r.w) - 6);
                    font_std.draw(draw, t, r.x + (r.w - float(font_std.width(t))) / 2, r.y + std::floor((r.h - float(font_std.height())) / 2));
                };
                button(forsale_rect, deal_for(*c) ? "Buyer Waiting" : c->for_sale ? "For Sale" : "Put Up For Sale");
                if (haul_is_rig(*c) && gh::haul::open(*mech())) button(lotphoto_rect, "Haul Board");
                if (const std::string h = ty_hitch_label(); !h.empty()) button(hitch_rect, h);
                button(lotlist_rect, ty_walk ? "Bay View" : "Walk Around");
            } else if (ty_bay < 0 && gh::haul::open(*mech())) {  // the overview: the yard office's Haul Board (rigs out on the road too)
                const SDL_FRect r = lotphoto_rect;
                set_rgba(card_edge, 255);
                rect_at(ren, draw, r);
                set_rgba(card_fill, 220);
                SDL_FRect in{r.x + 1, r.y + 1, r.w - 2, r.h - 2};
                fill_at(ren, draw, in);
                const std::string t = font_std.fit("Haul Board", int(r.w) - 6);
                font_std.draw(draw, t, r.x + (r.w - float(font_std.width(t))) / 2, r.y + std::floor((r.h - float(font_std.height())) / 2));
            }
        if (ui.current_name() == "workshop" && car_state) {
            // Air Ratchet: the part's bolts (white = in, black = out, as the original colors its bolt meshes), the
            // "BOLT" arrow on the nearest one still to turn, and the Air Ratchet box with what to do.
            auto spots = bolt_spots();
            for (const auto& s : spots) {
                SDL_FRect o{s.at.x - 3, s.at.y - 3, 6, 6}, r{s.at.x - 2, s.at.y - 2, 4, 4};
                SDL_SetRenderDrawColor(ren, 120, 120, 120, 255);
                fill_at(ren, draw, o);
                Uint8 c = s.in ? 255 : 0;
                SDL_SetRenderDrawColor(ren, c, c, c, 255);
                fill_at(ren, draw, r);
            }
            if (auto b = bolt_under(mouse)) draw.draw("gfx/Gfx24/overlays/boltarrow.png", b->at.x - 133, b->at.y - 121, true);
            if (shop.ratchet_on()) {
                const SDL_Rect& rv = ui.current().view3d;
                SDL_FRect box{float(rv.x) + 4, float(rv.y + rv.h) - 40, float(rv.w) - 8, 36};
                SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
                SDL_SetRenderDrawColor(ren, 0, 0, 0, 190);
                fill_at(ren, draw, box);
                font_std.draw(draw, "Air Ratchet", box.x + 6, box.y + 2);
                font_tiny.draw(draw, shop.ratchet.mode == 1 ? "Use the left mouse button to unscrew the bolts."
                                                            : "Use the left mouse button to attach the bolts.",
                               box.x + 6, box.y + 21);
            }
            if (paint_picker) {
                static const char* names[5] = {"Small", "Medium", "Large", "Part", "Car"};
                if (settings.updated()) {
                    SDL_FRect r = finish_rect();
                    SDL_SetRenderDrawColor(ren, paint_finish ? 200 : 30, paint_finish ? 160 : 30, paint_finish ? 40 : 30, 255);
                    fill_at(ren, draw, r);
                    const char* t = kFinishNames[paint_finish];
                    font_tiny.draw(draw, font_tiny.fit(t, int(r.w) - 4), r.x + (r.w - float(font_tiny.width(font_tiny.fit(t, int(r.w) - 4)))) / 2, r.y + 3);
                    if (finish_menu) {
                        const auto items = finish_menu_items();
                        const gh::Mechanic* pm = mech();
                        const bool booth = pm && gh::paint_booth_in_game() && gh::has_paint_booth(*pm);
                        for (int n = 0; n < int(items.size()); ++n) {
                            const int k = items[size_t(n)];
                            const SDL_FRect ir = finish_item_rect(n, int(items.size()));
                            const bool over = in_rect(ir, mouse);
                            SDL_SetRenderDrawColor(ren, k == paint_finish ? 200 : over ? 70 : 20, k == paint_finish ? 160 : over ? 70 : 20,
                                                   k == paint_finish ? 40 : over ? 70 : 20, 255);
                            fill_at(ren, draw, ir);
                            const int cost = k >= 4 && !(pm && pm->sandbox) ? gh::finish_cost(k - 3, booth) : 0;
                            const std::string label = std::string(kFinishNames[k]) + (cost > 0 ? "  $" + std::to_string(cost) : "");
                            font_tiny.draw(draw, font_tiny.fit(label, int(ir.w) - 6), ir.x + 4, ir.y + 2);
                        }
                    }
                    for (int k = 0; k < tone_count(); ++k) {
                        SDL_FRect tr = tone_rect(k);
                        SDL_SetRenderDrawColor(ren, 30, 30, 30, 255);
                        fill_at(ren, draw, tr);
                        const char* tn = is_bike() ? kBikeToneNames[k] : kToneNames[k];
                        font_tiny.draw(draw, tn, tr.x + (tr.w - float(font_tiny.width(tn))) / 2, tr.y + (is_bike() ? 2 : 4));
                    }
                    auto swatch = [&](SDL_FRect r, int ci, bool on) {
                        SDL_FRect edge{r.x - 1, r.y - 1, r.w + 2, r.h + 2};
                        SDL_SetRenderDrawColor(ren, on ? 255 : 0, on ? 210 : 0, on ? 60 : 0, 255);
                        fill_at(ren, draw, edge);
                        const auto& c = paint_colors[size_t(ci) % paint_colors.size()];
                        SDL_SetRenderDrawColor(ren, Uint8(c[0] * 255), Uint8(c[1] * 255), Uint8(c[2] * 255), 255);
                        fill_at(ren, draw, r);
                    };
                    if (!paint_colors.empty()) {
                        for (int sl = 0; sl < 3; ++sl) {
                            SDL_FRect r = slot_rect(sl);
                            swatch(r, slot_index(sl), sl == paint_slot);
                            font_tiny.draw(draw, std::to_string(sl + 1), r.x + 6, r.y + 3);
                        }
                        for (int k = 0; k < int(recent_colors.size()); ++k) swatch(recent_rect(k), recent_colors[size_t(k)], false);
                    }
                    SDL_FRect mr = mirror_rect();
                    SDL_SetRenderDrawColor(ren, mirror_brush ? 200 : 30, mirror_brush ? 160 : 30, mirror_brush ? 40 : 30, 255);
                    fill_at(ren, draw, mr);
                    font_tiny.draw(draw, "Mirror", mr.x + (mr.w - float(font_tiny.width("Mirror"))) / 2, mr.y + 3);
                    if (styles_shown()) {
                        auto button = [&](SDL_FRect r, const char* t, bool on) {
                            SDL_SetRenderDrawColor(ren, on ? 200 : 30, on ? 160 : 30, on ? 40 : 30, 255);
                            fill_at(ren, draw, r);
                            font_tiny.draw(draw, t, r.x + (r.w - float(font_tiny.width(t))) / 2, r.y + 3);
                        };
                        button(style_btn_rect(), "Styles", style_menu);
                        button(tape_rect(), taped.empty() ? "Tape" : ("Tape " + std::to_string(taped.size())).c_str(), tape_mode);
                        button(extras_rect(), "Extras", extras_menu);
                        if (mix_shown()) button(mix_rect(), "Mix", mix_open);
                        if (layers_shown()) button(layers_rect(), "Layers", layers_open);
                        if (layers_shown() && layers_open) {
                            const SDL_FRect pn = layers_panel();
                            SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
                            fill_at(ren, draw, SDL_FRect{pn.x - 1, pn.y - 1, pn.w + 2, pn.h + 2});
                            SDL_SetRenderDrawColor(ren, 30, 30, 30, 255);
                            fill_at(ren, draw, pn);
                            button(layers_undo_rect(), "Undo", false);
                            button(layers_close_rect(), "Close", false);
                            if (layers.steps.empty()) font_tiny.draw(draw, "No paint steps yet", pn.x + 8, pn.y + 27);
                            for (int r = 0; r < kLayerRows && r < int(layers.steps.size()); ++r) {
                                const int k = layer_step(r);
                                const gh::PaintStep& st = layers.steps[size_t(k)];
                                const SDL_FRect row = layer_row(r);
                                const bool over = in_rect(row, mouse);
                                SDL_SetRenderDrawColor(ren, k == layer_pick ? 200 : over ? 60 : 20, k == layer_pick ? 160 : over ? 60 : 20,
                                                       k == layer_pick ? 40 : over ? 60 : 20, 255);
                                fill_at(ren, draw, row);
                                if (st.recolorable()) {
                                    const gh::Rgb& kc = st.key_color();
                                    SDL_SetRenderDrawColor(ren, Uint8(kc[0] * 255), Uint8(kc[1] * 255), Uint8(kc[2] * 255), 255);
                                    fill_at(ren, draw, SDL_FRect{row.x + 2, row.y + 2, 12, 12});
                                }
                                font_tiny.draw(draw, font_tiny.fit(st.label(), int(row.w) - 40), row.x + 18, row.y + 2);
                                font_tiny.draw(draw, "x", row.x + row.w - 11, row.y + 2);
                            }
                        }
                        for (int a = 0; a < 2; ++a) {
                            const SDL_FRect ar = extra_arrow_rect(a);
                            if (ar.w <= 0) continue;
                            SDL_SetRenderDrawColor(ren, 30, 30, 30, 255);
                            fill_at(ren, draw, ar);
                            const char* t = a ? "v" : "^";
                            font_tiny.draw(draw, t, ar.x + (ar.w - float(font_tiny.width(t))) / 2, ar.y + ar.h / 2 - 4);
                        }
                        if (mix_open && mix_shown()) {
                            const SDL_FRect pn = mix_panel();
                            SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
                            fill_at(ren, draw, SDL_FRect{pn.x - 1, pn.y - 1, pn.w + 2, pn.h + 2});
                            SDL_SetRenderDrawColor(ren, 30, 30, 30, 255);
                            fill_at(ren, draw, pn);
                            static const char* kBars[3] = {"Hue", "Strength", "Brightness"};
                            for (int r = 0; r < 3; ++r) {
                                const SDL_FRect b = mix_bar(r);
                                font_tiny.draw(draw, kBars[r], pn.x + 6, b.y + 1);
                                for (int x = 0; x < int(b.w); x += 2) {
                                    const float t = (float(x) + 1) / b.w;
                                    const gh::Rgb c = r == 0 ? hsv_rgb(t, 0.9f, 0.95f) : r == 1 ? hsv_rgb(mix_hsv[0], t, mix_hsv[2])
                                                                                           : hsv_rgb(mix_hsv[0], mix_hsv[1], t);
                                    SDL_SetRenderDrawColor(ren, Uint8(c[0] * 255), Uint8(c[1] * 255), Uint8(c[2] * 255), 255);
                                    fill_at(ren, draw, SDL_FRect{b.x + float(x), b.y, 2, b.h});
                                }
                                const float kx = b.x + mix_hsv[r] * b.w;
                                SDL_SetRenderDrawColor(ren, 255, 255, 255, 255);
                                fill_at(ren, draw, SDL_FRect{kx - 1, b.y - 2, 3, b.h + 4});
                            }
                            const gh::Rgb mc = hsv_rgb(mix_hsv[0], mix_hsv[1], mix_hsv[2]);
                            SDL_SetRenderDrawColor(ren, Uint8(mc[0] * 255), Uint8(mc[1] * 255), Uint8(mc[2] * 255), 255);
                            fill_at(ren, draw, mix_swatch());
                            button(mix_keep_rect(), "Keep", false);
                            button(mix_close_rect(), "Close", false);
                        }
                        if (extras_menu) {
                            const auto items = extras_items();
                            for (int n = 0; n < int(items.size()); ++n) {
                                const SDL_FRect ir = extras_item_rect(n, int(items.size()));
                                const bool over = in_rect(ir, mouse);
                                SDL_SetRenderDrawColor(ren, over ? 70 : 20, over ? 70 : 20, over ? 70 : 20, 255);
                                fill_at(ren, draw, ir);
                                font_tiny.draw(draw, font_tiny.fit(items[size_t(n)].label, int(ir.w) - 6), ir.x + 4, ir.y + 2);
                            }
                        }
                        if (style_menu)
                            for (int n = 0; n <= int(gh::PaintTex::Style::count); ++n) {
                                const SDL_FRect ir = style_item_rect(n);
                                const bool over = in_rect(ir, mouse);
                                SDL_SetRenderDrawColor(ren, over ? 70 : 20, over ? 70 : 20, over ? 70 : 20, 255);
                                fill_at(ren, draw, ir);
                                const char* nm = n == int(gh::PaintTex::Style::count) ? "Donor Panels"
                                                                                      : gh::PaintTex::style_name(gh::PaintTex::Style(n));
                                font_tiny.draw(draw, font_tiny.fit(nm, int(ir.w) - 6), ir.x + 4, ir.y + 2);
                            }
                    }
                    // the color under the pointer, by name
                    int over = -1;
                    for (int i : chart_colors()) if (in_rect(paint_swatch(i), mouse)) over = i;
                    for (int k = 0; k < int(recent_colors.size()); ++k) if (in_rect(recent_rect(k), mouse)) over = recent_colors[size_t(k)];
                    for (int sl = 0; sl < 3; ++sl) if (in_rect(slot_rect(sl), mouse)) over = slot_index(sl);
                    if (over >= 0) {
                        std::string n = gh::paint_name(size_t(over));
                        if (!n.empty() && std::find(car_def.factory_colors.begin(), car_def.factory_colors.end(), over) != car_def.factory_colors.end())
                            n += " (factory)";
                        const SDL_FRect r5 = recent_rect(5);
                        if (!n.empty()) font_tiny.draw(draw, n, r5.x + 4, r5.y + 3);
                    }
                }
                for (int i = 0; i < 5; ++i) {
                    SDL_FRect r = brush_rect(i);
                    SDL_SetRenderDrawColor(ren, i == brush ? 200 : 30, i == brush ? 160 : 30, i == brush ? 40 : 30, 255);
                    fill_at(ren, draw, r);
                    font_tiny.draw(draw, names[i], r.x + (r.w - float(font_tiny.width(names[i]))) / 2, r.y + 3);
                }
                for (int i : chart_colors()) {
                    SDL_FRect r = paint_swatch(i), edge{r.x - 1, r.y - 1, r.w + 2, r.h + 2};
                    SDL_SetRenderDrawColor(ren, i == car_paint_index ? 255 : 0, i == car_paint_index ? 255 : 0, i == car_paint_index ? 255 : 0, 255);
                    fill_at(ren, draw, edge);
                    const auto& c = paint_colors[size_t(i)];
                    SDL_SetRenderDrawColor(ren, Uint8(c[0] * 255), Uint8(c[1] * 255), Uint8(c[2] * 255), 255);
                    fill_at(ren, draw, r);
                    if (settings.updated() && std::find(car_def.factory_colors.begin(), car_def.factory_colors.end(), i) != car_def.factory_colors.end()) {
                        // a factory color of this model: a small chrome badge in the corner
                        SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
                        fill_at(ren, draw, SDL_FRect{r.x + r.w - 6, r.y, 6, 6});
                        SDL_SetRenderDrawColor(ren, 230, 230, 236, 255);
                        fill_at(ren, draw, SDL_FRect{r.x + r.w - 5, r.y + 1, 4, 4});
                    }
                }
            }
            // Parts bin rows, and the last message along the top of the 3D view.
            if (!bin_folded()) draw_bin();
            if (bin_foldable()) {  // Fold Away beside the tab, or the folded bin's tab along the bottom
                const bool over = in_rect(bin_open ? bin_fold_rect : bin_unfold_rect, mouse);
                if (bin_open) {
                    const SDL_FRect r = bin_fold_rect;
                    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
                    fill_at(ren, draw, r);
                    set_rgba(card_edge, 255);
                    rect_at(ren, draw, r);
                    const char* t = "Fold Away";
                    font_tiny.draw(draw, t, r.x + (r.w - float(font_tiny.width(t))) / 2, r.y + (r.h - float(font_tiny.height())) / 2 + (over ? 1.0f : 0.0f));
                } else {
                    const SDL_FRect r = bin_unfold_rect;
                    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
                    fill_at(ren, draw, r);
                    SDL_SetRenderDrawColor(ren, over ? 255 : 214, over ? 210 : 165, over ? 80 : 33, 255);
                    rect_at(ren, draw, r);
                    const std::string t = "Open Parts Bin  -  " + std::to_string(shop.bin.size()) + (shop.bin.size() == 1 ? " part" : " parts");
                    small_font().draw(draw, small_font().fit(t, int(r.w) - 8), r.x + 6, r.y + (r.h - float(small_font().height())) / 2);
                }
            }
            if (car_state && ui.current_name() == "workshop" && !bin_folded()) {  // Parts Bin picks and the Sort label
                if (shop.bin.size() != bin_sel_size) bin_sel.clear();
                for (int k = 0; k < shop.shown(); ++k)
                    if (std::find(bin_sel.begin(), bin_sel.end(), shop.bin_scroll + k) != bin_sel.end()) {
                        SDL_FRect r = bin_slot_rect(k);
                        set_rgba(card_edge, 255);
                        rect_at(ren, draw, r);
                        SDL_FRect r2{r.x + 1, r.y + 1, r.w - 2, r.h - 2};
                        rect_at(ren, draw, r2);
                    }
                if (!shop.bin.empty()) {
                    static const char* next[] = {"Sort: Name", "Sort: Condition", "Sort: Tab"};
                    small_font().draw(draw, next[bin_sort], sort_rect.x, sort_rect.y + (settings.large_text ? -4.0f : 1.0f));
                }
            }
            if (ui.current_name() == "workshop" && store_shown() && !paint_picker) {  // the STORE square (B1b) and the wall clipboard (K1)
                gh::Mechanic* m = mech();
                const SDL_FRect r = store_rect;
                const bool hot = in_rect(r, mouse) || (drag_row >= 0 && in_rect(r, mouse));
                SDL_SetRenderDrawColor(ren, 12, 12, 12, 255);
                fill_at(ren, draw, r);
                set_rgba(card_edge, 255);
                rect_at(ren, draw, r);
                if (hot) { SDL_FRect r2{r.x + 1, r.y + 1, r.w - 2, r.h - 2}; rect_at(ren, draw, r2); }
                // a little steel shelf: two uprights, three shelves, a part on each
                SDL_SetRenderDrawColor(ren, hot ? 250 : 214, hot ? 210 : 165, hot ? 80 : 33, 255);
                const float sx = r.x + 9, sw = r.w - 18, sy = r.y + 10, sh = 50;
                for (const SDL_FRect& b : {SDL_FRect{sx, sy, 3, sh}, SDL_FRect{sx + sw - 3, sy, 3, sh}}) fill_at(ren, draw, b);
                for (int k = 0; k < 3; ++k) { SDL_FRect b{sx, sy + 14 + float(k) * 16, sw, 2}; fill_at(ren, draw, b); }
                SDL_SetRenderDrawColor(ren, 200, 60, 50, 255); { SDL_FRect b{sx + 6, sy + 6, 8, 8}; fill_at(ren, draw, b); }
                SDL_SetRenderDrawColor(ren, 150, 150, 160, 255); { SDL_FRect b{sx + 14, sy + 22, 10, 8}; fill_at(ren, draw, b); }
                SDL_SetRenderDrawColor(ren, 40, 40, 40, 255); { SDL_FRect b{sx + 6, sy + 37, 9, 9}; fill_at(ren, draw, b); }
                const char* t = "STORE";
                font_tiny.draw(draw, t, r.x + (r.w - float(font_tiny.width(t))) / 2, r.y + 66);
                const std::string cnt = gh::storeroom::open(*m) ? std::to_string(gh::storeroom::used_spots(store_for, *m)) + "/" + std::to_string(gh::storeroom::spots(*m)) : "$" + std::to_string(gh::storeroom::kSteps[0].cost);
                font_tiny.draw(draw, cnt, r.x + (r.w - float(font_tiny.width(cnt))) / 2, r.y + 80);
                if (v3.w > 0) {  // the clipboard on the wall: brown board, paper, steel clip
                    const SDL_FRect c = clipboard_rect;
                    const bool over = in_rect(c, mouse);
                    SDL_SetRenderDrawColor(ren, 138, 96, 56, 255); fill_at(ren, draw, c);
                    SDL_SetRenderDrawColor(ren, 240, 230, 200, 255); { SDL_FRect pr{c.x + 3, c.y + 6, c.w - 6, c.h - 9}; fill_at(ren, draw, pr); }
                    SDL_SetRenderDrawColor(ren, 120, 110, 95, 255);
                    for (int k = 0; k < 5; ++k) { SDL_FRect ln{c.x + 6, c.y + 12 + float(k) * 4, c.w - 12, 1}; fill_at(ren, draw, ln); }
                    SDL_SetRenderDrawColor(ren, 176, 180, 186, 255); { SDL_FRect cl{c.x + 8, c.y + 1, c.w - 16, 6}; fill_at(ren, draw, cl); }
                    if (over) { set_rgba(card_edge, 255); SDL_FRect o{c.x - 2, c.y - 2, c.w + 4, c.h + 4}; rect_at(ren, draw, o); }
                    if (over) {
                        const SDL_Keycode kc = gh::bound_key(settings, "stock_sheet");
                        const std::string tip = "Stock sheet: " + std::to_string(m->store.size()) + " parts" + (kc != SDLK_UNKNOWN ? "  (" + gh::key_name(kc) + ")" : "");
                        small_font().draw(draw, tip, c.x + c.w - float(small_font().width(tip)), c.y + c.h + 4);
                    }
                }
            }
            if (!shop.status.empty() && v3.w > 0)
                small_font().draw(draw, small_font().fit(shop.status, v3.w - 8), float(v3.x) + 4, float(v3.y) + 32);  // under the arrow-key hint
            if (shop.show_condition && car_state && v3.w > 0) draw_condition_key(v3);
            update_hover();
            draw_hover();
        }
        if (ui.current_name() == "signin") {
            for (int r = 0; r < gh::Mechanic::kMaxSlots; ++r) {
                auto c = signin.cells(r);
                if (!c) continue;
                float y = gh::SignIn::kRowY0 + float(r) * gh::SignIn::kRowStep + 1;
                // Enhanced: a Chapter 2 title takes the skill's place when it fits (the sign-in font has no apostrophes).
                std::string title = c->title;
                title.erase(std::remove(title.begin(), title.end(), '\''), title.end());
                if (settings.updated() && fonts.signin.width(c->rank) <= int(gh::SignIn::kCols[1][1] - gh::SignIn::kCols[1][0]) - 6)
                    c->skill = c->rank;  // R1: the rank and its step ("Handy II")
                if (settings.updated() && !title.empty() &&
                    fonts.signin.width(title) <= int(gh::SignIn::kCols[1][1] - gh::SignIn::kCols[1][0]) - 6) c->skill = title;
                const std::string* text[5] = {&c->name, &c->skill, &c->time, &c->cars, &c->cash};
                for (int col = 0; col < 5; ++col) {
                    float l = gh::SignIn::kCols[col][0], w = gh::SignIn::kCols[col][1] - l;
                    if (col == 0)  // room for the Sandbox button
                        if (const gh::Button* sb = ui.find_in("signin", "sandbox_" + std::to_string(r)); sb && !sb->hidden) w = float(sb->rect.x) - l - 2;
                    std::string t = fonts.signin.fit(*text[col], int(w) - 6);
                    float x = col == 0 ? l + 4 : l + (w - float(fonts.signin.width(t))) / 2;  // name left, numbers centered
                    fonts.signin.draw(draw, t, x, y);
                }
            }
        }
        if (ui.current_name() == "catalog" && catalog.tab == 4) {
            // The decal pages are the dark ones of CatalogDC (0x4221c5: pages 58,105-308,436 and 331,105-581,436).
            for (float px : {58.0f, 331.0f}) draw.draw_part("gfx/Gfx24/catalogdc.png", SDL_FRect{px, 105, 250, 331}, px, 105);
            sale_refresh();
            for (int sl = 0; sl < 2 * gh::Catalog::kRowsPerPage; ++sl) {
                size_t i = size_t(catalog.spread * 2 * gh::Catalog::kRowsPerPage + sl);
                if (i >= decal_sale.size()) break;
                SDL_FRect r = gh::Catalog::row_rect(sl);
                const gh::DecalDef& d = decal_sale[i];
                draw.draw_fit(d.image, r.x, r.y + 2, 28, 28);
                fonts.standard.draw(draw, fonts.standard.fit(d.name, int(r.w) - 34), r.x + 34, r.y);
                std::string pack_line = std::to_string(d.copies) + " in a pack";
                if (settings.updated()) {  // Enhanced: how many are left, and a NEW tag on fresh unlocks
                    if (const gh::Mechanic* hm = mech()) {
                        int have = 0;
                        for (const auto& o : hm->decals) if (o.id == d.id) have = o.copies;
                        if (have > 0) pack_line += ", you have " + std::to_string(have);
                        if (!d.unlock.empty() && std::find(hm->new_unlocks.begin(), hm->new_unlocks.end(), d.unlock) != hm->new_unlocks.end()) {
                            fonts.tiny_white.draw(draw, "NEW", r.x + 2, r.y + 30);
                            if (std::find(seen_unlocks.begin(), seen_unlocks.end(), d.unlock) == seen_unlocks.end())
                                seen_unlocks.push_back(d.unlock);
                        }
                    }
                }
                fonts.tiny_white.draw(draw, fonts.tiny_white.fit(pack_line, int(r.w) - 34 - 50), r.x + 34, r.y + 19);
                std::string price = "$" + money(d.price);
                fonts.standard.draw(draw, price, r.x + r.w - float(fonts.standard.width(price)), r.y + 17);
            }
            if (settings.updated()) {
                const auto starts = gh::section_starts(decal_sale);
                const int first = catalog.spread * 2 * gh::Catalog::kRowsPerPage;
                int cur = -1;  // the last section that starts on or before the open pages (the one a bookmark jumps to)
                for (int i = 0; i < int(starts.size()); ++i)
                    if (starts[size_t(i)] >= 0 && starts[size_t(i)] < first + 2 * gh::Catalog::kRowsPerPage) cur = i;
                static const Uint8 tint[4][3] = {{150, 190, 140}, {220, 150, 140}, {225, 210, 140}, {150, 170, 210}};  // the side tabs' pastels
                for (int i = 0; i < int(starts.size()); ++i) {
                    SDL_FRect r = bookmark_rect(i);
                    const bool on = i == cur, empty = starts[size_t(i)] < 0;
                    if (on) r.h += 4;
                    const Uint8* c = tint[i % 4];
                    const float k = empty ? 0.45f : on ? 1.0f : 0.8f;
                    SDL_SetRenderDrawColor(ren, Uint8(c[0] * k), Uint8(c[1] * k), Uint8(c[2] * k), 255);
                    fill_at(ren, draw, r);
                    SDL_SetRenderDrawColor(ren, 40, 40, 40, 255);
                    rect_at(ren, draw, r);
                    const char* t = gh::decal_sections()[size_t(i)].label;
                    fonts.tiny_black.draw(draw, t, r.x + (r.w - float(fonts.tiny_black.width(t))) / 2, r.y + 5);
                }
            }
            std::string pg = std::to_string(catalog.spread + 1) + " / " + std::to_string(decal_spreads());
            fonts.tiny_black.draw(draw, pg, 320 - float(fonts.tiny_black.width(pg)) / 2, 440);
        } else if (ui.current_name() == "catalog" && car_state) {
            auto list = catalog.entries(car_def);
            for (int s = 0; s < 2 * gh::Catalog::kRowsPerPage; ++s) {
                size_t i = size_t(catalog.spread * 2 * gh::Catalog::kRowsPerPage + s);
                if (i >= list.size()) break;
                SDL_FRect r = gh::Catalog::row_rect(s);
                const gh::PartDef& d = *list[i];
                std::string price = "$" + money(catalog_price(d));
                {   // Large text: a long name shrinks back before it runs into the price under its end
                    const std::string nm = fonts.dialog.fit(d.name, int(r.w));
                    const int room = int(r.w) - fonts.dialog.width(price) - 4;
                    fonts.dialog.draw(draw, fonts.dialog.width(nm) > room ? fonts.dialog.fit_large(d.name, std::min(room, int(r.w))) : nm, r.x, r.y);
                }
                bool have = car_state->is_fitted(d.id);
                std::string kind = have ? "on the car" : (d.custom ? "aftermarket" : "stock");
                if (d.sizes && settings.updated()) {
                    const std::string sz = gh::tyre_label(choice_size[tyre_choice], choice_wide[tyre_choice]);
                    if (!sz.empty()) kind += ", " + sz;
                }
                fonts.tiny_black.draw(draw, kind, r.x, r.y + 19);
                fonts.dialog.draw(draw, price, r.x + r.w - float(fonts.dialog.width(price)), r.y + 17);
                if (settings.updated() && mech()) draw_star(catalog_star_rect(s, d), gh::wishlist::has(*mech(), car_def.id, d.id));
            }
            std::string pg = std::to_string(catalog.spread + 1) + " / " + std::to_string(catalog.spreads(car_def));
            fonts.tiny_black.draw(draw, pg, 320 - float(fonts.tiny_black.width(pg)) / 2, 440);
            // the Find box and Order Missing, on the strip under the book
            set_rgba(card_edge, 255);
            rect_at(ren, draw, find_rect);
            SDL_FRect fin{find_rect.x + 1, find_rect.y + 1, find_rect.w - 2, find_rect.h - 2};
            set_rgba(card_fill, 220);
            fill_at(ren, draw, fin);
            const bool blink = find_typing && (SDL_GetTicks() / 500) % 2 == 0;
            std::string ft = catalog.find.empty() && !find_typing ? "Find a part" : catalog.find + (blink ? "_" : "");
            small_font().draw(draw, small_font().fit(ft, int(find_rect.w) - 8), find_rect.x + 4, find_rect.y + (settings.large_text ? 2.0f : 5.0f));
            if (!catalog.find.empty() && list.empty())
                fonts.dialog.draw(draw, "No parts called that", 120, 120);
            if (tyre_choice_on()) {  // Enhanced: the tire size the catalog sells (click to change)
                set_rgba(card_edge, 255);
                rect_at(ren, draw, tyre_rect);
                set_rgba(card_fill, 220);
                SDL_FRect tin{tyre_rect.x + 1, tyre_rect.y + 1, tyre_rect.w - 2, tyre_rect.h - 2};
                fill_at(ren, draw, tin);
                const std::string sz = gh::tyre_label(choice_size[tyre_choice], choice_wide[tyre_choice]);
                const std::string tt = "Tires: " + (sz.empty() ? std::string("Stock") : sz);
                small_font().draw(draw, tt, tyre_rect.x + (tyre_rect.w - float(small_font().width(tt))) / 2, tyre_rect.y + (settings.large_text ? 2.0f : 5.0f));
            }
            if (!order_missing_list().empty()) {
                set_rgba(card_edge, 255);
                rect_at(ren, draw, order_rect);
                set_rgba(card_fill, 220);
                SDL_FRect oin{order_rect.x + 1, order_rect.y + 1, order_rect.w - 2, order_rect.h - 2};
                fill_at(ren, draw, oin);
                const std::string ot = "Order Missing";
                small_font().draw(draw, ot, order_rect.x + (order_rect.w - float(small_font().width(ot))) / 2, order_rect.y + (settings.large_text ? 2.0f : 5.0f));
            }
            draw_store_to(store_to_rect);
        }
        if (ui.current_name() == "auction" && mech() && auction_selling && settings.updated() && car_state) {
            // Enhanced: our car's dyno sheet on show for the buyers, in the view's top left corner
            const SDL_Rect& av = ui.current().view3d;
            if (gh::OwnedCar* c = mech()->workshop_car(); c && c->car_id == car_def.id) draw_dyno_note({float(av.x) + 8, float(av.y) + 8, float(av.w) - 16, float(small_font().height()) + 4}, c->dyno);
        }
        if (ui.current_name() == "auction" && mech()) {
            // Current Bid / Asking Price / Your Bid boxes, and the time left before the hammer falls.
            auto box = [&](const std::string& t, float y) {
                fonts.cash.draw(draw, t, 625 - float(fonts.cash.width(t)), y);
            };
            if (auction.open() || auction.has_bids()) {
                box(std::to_string(auction.price()), 128);
                if (auction.mode() == gh::Auction::Mode::buying) box(std::to_string(auction.asking()), 210);
                if (auction_my_bid > 0) box(std::to_string(auction_my_bid), 287);
            }
            if (auction.open()) {
                float left = std::clamp(auction.time_left() / auction.going(), 0.0f, 1.0f);
                // The clock on the auctioneer's stand: 16 faces of 23x23, the hand going round as time runs out.
                if (SDL_Texture* t = draw.image("gfx/Gfx24/overlays/timer.png")) {
                    float tw = 0, th = 0;  // the upscaled art is bigger than 368x23
                    SDL_GetTextureSize(t, &tw, &th);
                    int face = std::clamp(int((1 - left) * 16), 0, 15);
                    SDL_FRect src{tw * float(face) / 16, 0, tw / 16, th}, dst{266, 294, 23, 23};
                    tex_at(ren, draw, t, &src, dst);
                }
            }
            if (show_run.on && show_run.at < show_run.all.size()) {  // car show: who's on the turntable, and the judges' card
                namespace cs = gh::carshow;
                const auto& e = show_run.all[show_run.at];
                const std::string who = e.player() ? "Your " + e.vehicle : e.who + (e.who.back() == 's' ? "' " : "'s ") + e.vehicle;
                const std::string head = "Entry " + std::to_string(show_run.at + 1) + " of " + std::to_string(show_run.all.size()) + ": " + who;
                font_std.draw(draw, font_std.fit(head, int(float(v3.w) * 0.6f)), float(v3.x) + 8, float(v3.y) + 6);
                font_tiny.draw(draw, font_tiny.fit(std::string(cs::theme_name(show_run.plan.theme)) + ", " + cs::class_name(e.cls), v3.w - 16),
                               float(v3.x) + 8, float(v3.y) + 26);
                const bool shown = SDL_GetTicks() - show_run.shown_at > kShowRevealMs;
                std::vector<std::pair<std::string, std::string>> rows;
                auto n = [](float v) { return std::to_string(int(std::lround(v))); };
                if (shown) {
                    rows = {{"Condition", n(e.score.condition)}, {"Paint", n(e.score.paint)}, {cs::parts_heading(show_run.plan.theme), n(e.score.parts)},
                            {e.score.guessed ? "Performance (no dyno)" : "Performance", n(e.score.perf)}};
                    if (e.score.bonus > 0) rows.push_back({"Holiday Trim", "+" + n(e.score.bonus)});
                    rows.push_back({"Total", std::to_string(e.score.total)});
                } else rows = {{"The judges are looking", ""}};
                float w = float(font_tiny.width("Judges Card"));
                for (const auto& rw : rows) w = std::max(w, float(font_tiny.width(rw.first) + font_tiny.width(rw.second)) + 14);
                const float lh = float(font_tiny.height()) + 2, cw = w + 10, chh = lh * float(rows.size() + 1) + 7;
                const float cx = float(v3.x + v3.w) - 5 - cw, cy = float(v3.y) + 5;
                SDL_FRect edge{cx, cy, cw, chh}, box{cx + 1, cy + 1, cw - 2, chh - 2};
                set_rgba(card_edge, 255);
                fill_at(ren, draw, edge);
                set_rgba(card_fill, 235);
                fill_at(ren, draw, box);
                font_tiny.draw(draw, "Judges Card", cx + 5, cy + 4);
                set_rgba(card_edge, 255);
                SDL_FRect rule{cx + 5, cy + 4 + lh - 1, cw - 10, 1};
                fill_at(ren, draw, rule);
                for (size_t i = 0; i < rows.size(); ++i) {
                    const float y = cy + 4 + lh * float(i + 1) + 1;
                    font_tiny.draw(draw, rows[i].first, cx + 5, y);
                    font_tiny.draw(draw, rows[i].second, cx + cw - 5 - float(font_tiny.width(rows[i].second)), y);
                }
            }
            if (show_run.on) {  // car show: the show board over the bid boxes, and the day's banner over the bid line
                namespace cs = gh::carshow;
                auto card = [&](SDL_FRect r) {
                    set_rgba(card_edge, 255);
                    fill_at(ren, draw, r);
                    set_rgba(card_fill, 245);
                    SDL_FRect in{r.x + 1, r.y + 1, r.w - 2, r.h - 2};
                    fill_at(ren, draw, in);
                };
                card({8, 52, 316, 26});
                const std::string band = std::string(cs::theme_name(show_run.plan.theme)) + " at the Expo Hall";
                font_std.draw(draw, font_std.fit(band, 304), 14, 52 + std::floor((26 - float(font_std.height())) / 2));
                const SDL_FRect board{514, 92, 122, 296};
                card(board);
                const float lh = float(font_tiny.height()) + 2;
                float y = board.y + 5;
                font_tiny.draw(draw, "Show Board", board.x + 5, y);
                y += lh + 3;
                const bool now_shown = SDL_GetTicks() - show_run.shown_at > kShowRevealMs;
                for (cs::Cls c : show_run.plan.classes) {
                    std::vector<const cs::Entrant*> seen;
                    for (size_t i = 0; i < show_run.all.size() && (i < show_run.at || (i == show_run.at && now_shown)); ++i)
                        if (show_run.all[i].cls == c) seen.push_back(&show_run.all[i]);
                    bool entered = false;
                    for (const auto& e : show_run.all) entered = entered || e.cls == c;
                    if (!entered) continue;
                    set_rgba(card_edge, 255);
                    SDL_FRect rule{board.x + 5, y + lh - 1, board.w - 10, 1};
                    font_tiny.draw(draw, cs::class_name(c), board.x + 5, y);
                    fill_at(ren, draw, rule);
                    y += lh + 2;
                    std::stable_sort(seen.begin(), seen.end(), [](const cs::Entrant* a, const cs::Entrant* b) { return a->score.total > b->score.total; });
                    for (const cs::Entrant* e : seen) {
                        if (y + lh > board.y + board.h - 4) break;
                        const std::string sc = std::to_string(e->score.total);
                        const std::string nm = font_tiny.fit(e->player() ? "You" : e->who, int(board.w) - 16 - font_tiny.width(sc));
                        font_tiny.draw(draw, nm, board.x + 5, y);
                        font_tiny.draw(draw, sc, board.x + board.w - 5 - float(font_tiny.width(sc)), y);
                        y += lh;
                    }
                    y += 4;
                }
            }
            std::string line = show_run.on ? std::string() : parts_lot ? "Your parts lot is on the block (" + std::to_string(pile_count(false)) + " parts)."
                             : auction_selling ? "Your " + car_def.name + " is on the block."
                             : auction.mode() == gh::Auction::Mode::buying && car_state ? car_def.name : std::string();
            if (!line.empty()) font_std.draw(draw, font_std.fit(line, v3.w - 16), float(v3.x) + 8, float(v3.y) + 6);
            if (!auction_note.empty()) font_tiny.draw(draw, font_tiny.fit(auction_note, v3.w - 16), float(v3.x) + 8, float(v3.y) + 26);
            if (settings.auction_updated() && !show_run.on && auction_queue.size() >= 3 && auction.mode() == gh::Auction::Mode::buying) {
                // Coming Up: the next three cars on a card in the view's top right, like the car lot's hover card
                std::string names[3];
                float w = float(font_tiny.width("Coming Up"));
                for (size_t i = 0; i < 3; ++i) {
                    names[i] = auction_queue[i];
                    for (const auto& ci : car_infos)
                        if (ci.folder == auction_queue[i]) names[i] = ci.name;
                    names[i] = font_tiny.fit(names[i], 130);
                    w = std::max(w, float(font_tiny.width(names[i])));
                }
                const float lh = float(font_tiny.height()) + 2, cw = w + 10, chh = lh * 4 + 7;
                const float cx = float(v3.x + v3.w) - 5 - cw, cy = float(v3.y) + 5;
                SDL_FRect edge{cx, cy, cw, chh}, box{cx + 1, cy + 1, cw - 2, chh - 2};
                set_rgba(card_edge, 255);
                fill_at(ren, draw, edge);
                set_rgba(card_fill, 235);
                fill_at(ren, draw, box);
                font_tiny.draw(draw, "Coming Up", cx + 5, cy + 4);
                set_rgba(card_edge, 255);
                SDL_FRect rule{cx + 5, cy + 4 + lh - 1, cw - 10, 1};
                fill_at(ren, draw, rule);
                for (int i = 0; i < 3; ++i) font_tiny.draw(draw, names[i], cx + 5, cy + 4 + lh * float(i + 1) + 1);
            }
            if (inspect_shown()) {
                const bool on = SDL_GetTicks() < inspect_until;
                set_rgba(card_edge, 255);
                rect_at(ren, draw, inspect_rect);
                set_rgba(card_fill, 220);
                SDL_FRect in{inspect_rect.x + 1, inspect_rect.y + 1, inspect_rect.w - 2, inspect_rect.h - 2};
                fill_at(ren, draw, in);
                const std::string t = on ? "Inspecting " + std::to_string(int((inspect_until - SDL_GetTicks()) / 1000) + 1)
                                         : inspect_used ? "Inspected" : "Inspect";
                const std::string tf = font_std.fit(t, int(inspect_rect.w) - 6);
                font_std.draw(draw, tf, inspect_rect.x + (inspect_rect.w - float(font_std.width(tf))) / 2,
                              inspect_rect.y + std::floor((inspect_rect.h - float(font_std.height())) / 2));
                if (on && car_state) draw_condition_key(v3, true);
            }
        }
        if (ui.current_name() == "carlot" && mech()) {
            auto lot = mech()->lot_cars();
            std::string line = lot.empty() ? "Your Car Lot is empty." : car_def.name + "   " + std::to_string(lot_pos + 1) +
                               " of " + std::to_string(lot.size());
            font_std.draw(draw, font_std.fit(line, v3.w - 16), float(v3.x) + 8, float(v3.y) + 6);
            if (settings.updated() && !lot.empty() && lot_pos < lot.size() && car_state)  // Enhanced: its last dyno sheet
                draw_dyno_note({float(v3.x) + 8, float(v3.y) + 8 + float(font_std.height()), float(v3.w) - 16, float(small_font().height()) + 4}, lot[lot_pos]->dyno);
            if (settings.updated() && !lot.empty() && lot_pos < lot.size() && lot[lot_pos]->show_trophies > 0) {  // car shows: its trophies
                const int t = lot[lot_pos]->show_trophies;
                const std::string tl = std::to_string(t) + (t == 1 ? " show trophy" : " show trophies") + ", best score " + std::to_string(lot[lot_pos]->show_best);
                font_tiny.draw(draw, font_tiny.fit(tl, v3.w - 16), float(v3.x) + 8, float(v3.y) + 14 + float(font_std.height()) + float(small_font().height()) + 4);
            }
            // The car arrow along the view's bottom edge, under the car on show (0x42acc9).
            float nx = 0, ny = 0;
            if (!lot.empty() && car_gpu && v3.w > 0 &&
                gh::project_point(car_place, cam, view_aspect(v3), car.center(), nx, ny)) {
                float ax = std::clamp(float(v3.x) + (nx + 1) * 0.5f * float(v3.w), float(v3.x) + 16, float(v3.x + v3.w) - 16);
                draw.draw("gfx/Gfx24/overlays/cararrow.png", ax - 16, float(v3.y + v3.h) - 32, true);
            }
            if (!lot.empty() && lot_pos < lot.size()) {  // Number, Orig Cost, Repair Time, Repair Cost boxes
                const gh::OwnedCar& c = *lot[lot_pos];
                const std::string cells[4] = {std::to_string(c.career_num), "$" + money(c.purchase_cost),
                                              gh::format_time(c.repair_time), "$" + money(c.repair_cost)};
                const float centers[4] = {108, 245, 383, 521};
                for (int i = 0; i < 4; ++i)
                    font_std.draw(draw, cells[i], centers[i] - float(font_std.width(cells[i])) / 2, 428);
            }
            if (settings.updated() && !lot.empty() && lot_pos < lot.size() && !lot_overview) {  // For Sale
                const gh::OwnedCar& c = *lot[lot_pos];
                set_rgba(card_edge, 255);
                rect_at(ren, draw, forsale_rect);
                set_rgba(card_fill, 220);
                SDL_FRect in{forsale_rect.x + 1, forsale_rect.y + 1, forsale_rect.w - 2, forsale_rect.h - 2};
                fill_at(ren, draw, in);
                const std::string t = font_std.fit(deal_for(c) ? "Buyer Waiting" : c.for_sale ? "For Sale" : "Put Up For Sale",
                                                   int(forsale_rect.w) - 6);
                font_std.draw(draw, t, forsale_rect.x + (forsale_rect.w - float(font_std.width(t))) / 2,
                              forsale_rect.y + std::floor((forsale_rect.h - float(font_std.height())) / 2));
            }
            if (hitch_shown()) {  // H1: Hitch Up / Unhitch
                const SDL_FRect r = hitch_rect;
                set_rgba(card_edge, 255);
                rect_at(ren, draw, r);
                set_rgba(card_fill, 220);
                SDL_FRect in{r.x + 1, r.y + 1, r.w - 2, r.h - 2};
                fill_at(ren, draw, in);
                const bool on = lot_pos < lot.size() && gh::towed_behind(*mech(), *lot[lot_pos]);
                const std::string t = font_std.fit(on ? "Unhitch" : "Hitch Up", int(r.w) - 6);
                font_std.draw(draw, t, r.x + (r.w - float(font_std.width(t))) / 2, r.y + std::floor((r.h - float(font_std.height())) / 2));
            }
            if (settings.lot_updated() && !lot.empty()) {  // Lot List and Photo, beside For Sale
                for (int b = 0; b < 2; ++b) {
                    if (b == 1 && lot_overview) continue;
                    const SDL_FRect r = b == 0 ? lotlist_rect : lotphoto_rect;
                    set_rgba(card_edge, 255);
                    rect_at(ren, draw, r);
                    set_rgba(card_fill, 220);
                    SDL_FRect in{r.x + 1, r.y + 1, r.w - 2, r.h - 2};
                    fill_at(ren, draw, in);
                    const std::string t = font_std.fit(b == 0 ? "Lot List" : "Photo", int(r.w) - 6);
                    font_std.draw(draw, t, r.x + (r.w - float(font_std.width(t))) / 2, r.y + std::floor((r.h - float(font_std.height())) / 2));
                }
            }
            if (settings.lot_updated() && !lot.empty() && car_state && v3.w > 0) {
                // Updated lot: the car's condition in the view's corner, and a card with more when the pointer
                // rests on the car
                const int pct = gh::condition_percent(*car_state);
                const std::string cond = "Condition " + std::to_string(pct) + "%";
                font_std.draw(draw, cond, float(v3.x + v3.w) - 8 - float(font_std.width(cond)), float(v3.y) + 6);
                bool on_car = false;
                if (!lot_overview && glide_t >= 1 && !dlg.open() && !menu.open() && !turning && in_view3d(mouse)) {
                    const float mx = (mouse.x - float(v3.x)) / float(v3.w) * 2 - 1, my = 1 - (mouse.y - float(v3.y)) / float(v3.h) * 2;
                    on_car = gh::pick_part(car, car_place, cam, view_aspect(v3), mx, my, [&](const gh::DrawPart& dp) {
                        return !dp.photo_model && std::find(car_hidden.begin(), car_hidden.end(), dp.node) == car_hidden.end();
                    }) >= 0;
                }
                const int key = on_car ? int(lot_pos) : -1;
                if (key != lot_card_key) { lot_card_key = key; lot_card_since = SDL_GetTicks(); }
                if (key >= 0 && SDL_GetTicks() - lot_card_since >= 350) {
                    static const char* paints[4] = {"Fresh", "Worn", "Weathered", "Rusty"};
                    const gh::OwnedCar* lc = nullptr;  // the lot car shown, for its logbook
                    if (gh::Mechanic* lm = mech()) {
                        const auto lcs = lm->lot_cars();
                        if (lot_pos < lcs.size() && lcs[lot_pos]->car_id == car_def.id) lc = lcs[lot_pos];
                    }
                    const float worth = gh::car_value(*car_state) * gh::paint_value_factor(car_worn) * (lc ? gh::logbook::resale_factor(*lc) : 1.0f);
                    const int missing = gh::missing_stock_parts(*car_state);
                    std::vector<std::string> lines = {
                        "Worth about $" + std::to_string(int(std::lround(worth))),
                        missing == 0 ? std::string("Nothing missing") : std::to_string(missing) + (missing == 1 ? " part missing" : " parts missing"),
                        std::string("Paint: ") + paints[std::clamp(car_worn, 0, 3)]};
                    if (!car_def.about.empty())  // G2: the maker's own words, a line or two
                        for (const auto& l : gh::Fonts::wrap(font_std, car_def.about, 240)) if (lines.size() < 5) lines.push_back(l);
                    if (lc && !lc->log.empty()) {  // C4: the logbook's line and its newest entry (key O opens the whole book)
                        const auto log = gh::logbook::card_lines(*lc, 1);
                        lines.push_back(log[0]);
                        if (log.size() > 1)
                            for (const auto& l : gh::Fonts::wrap(font_std, log[1], 240)) if (lines.size() < 9) lines.push_back(l);
                    }
                    float w = 0;
                    for (const auto& l : lines) w = std::max(w, float(font_std.width(l)));
                    w += 8;
                    const float lh = float(font_std.height()), h = (lh + 1) * float(lines.size()) + 7;
                    float x = mouse.x + 20, y = mouse.y + 18;
                    if (x + w > 638) x = mouse.x - w - 4;
                    if (y + h > 478) y = mouse.y - h - 4;
                    SDL_FRect edge{x, y, w, h}, box{x + 1, y + 1, w - 2, h - 2};
                    set_rgba(card_edge, 255);  // like the parts hover card
                    fill_at(ren, draw, edge);
                    set_rgba(card_fill, 235);
                    fill_at(ren, draw, box);
                    for (size_t i = 0; i < lines.size(); ++i) font_std.draw(draw, lines[i], x + 4, y + 4 + (lh + 1) * float(i));
                }
            }
        }
        if (ui.current_name() != "signin" && ui.current_name() != "credits") {
            if (gh::Mechanic* m = mech()) {
                font_std.draw(draw, font_std.fit(m->name, 140), 392, 7);
                std::string cash = gh::format_cash(m->cash);
                cash.erase(std::remove(cash.begin(), cash.end(), ','), cash.end());
                const gh::Button* tab = ui.current_name() == "workshop" ? ui.find("view_interior") : nullptr;
                if (tab && !tab->hidden)   // Enhanced: the INTERIOR tab sits where the money goes; it moves up a line
                    font_std.draw(draw, cash, 628 - float(font_std.width(cash)), 31);
                else
                    fonts.cash.draw(draw, cash, 628 - float(fonts.cash.width(cash)), 58);
            }
        }
        if (ui.current_name() == "workshop" && paint_picker && mech()) {
            SDL_FRect r = decals_button();
            draw.draw(decal_mode ? "gfx/Gfx24/overlays/decalsdn.png" : "gfx/Gfx24/overlays/decalsup.png", r.x, r.y);
        }
        if (ui.current_name() == "workshop" && decal_mode == 1 && mech()) {
            draw.draw("gfx/Gfx24/dbrowser1.png", db.x, db.y);
            const auto& have = mech()->decals;
            for (int r = 0; r < kDecalRows && r + decal_scroll < int(have.size()); ++r) {
                const gh::OwnedDecal& o = have[size_t(r + decal_scroll)];
                const gh::DecalDef* d = gh::find_decal(decal_defs, o.id);
                if (!d) continue;
                SDL_FRect rr = decal_row_rect(r);
                draw.draw_fit(d->image, rr.x + 2, rr.y + 2, 34, 34);
                font_std.draw(draw, font_std.fit(d->name, int(rr.w) - 120), rr.x + 44, rr.y + 10);
                std::string left = std::to_string(o.copies) + " left";
                font_tiny.draw(draw, left, rr.x + rr.w - float(font_tiny.width(left)) - 6, rr.y + 14);
            }
        }
        if (ui.current_name() == "workshop" && decal_mode == 2) {
            draw.draw("gfx/Gfx24/dbrowser2.png", db.x, db.y);
            if (const gh::DecalDef* d = gh::find_decal(decal_defs, decal_pick))
                if (SDL_Texture* t = draw.image(d->image)) {
                    float tw = 0, th = 0;
                    SDL_GetTextureSize(t, &tw, &th);
                    float k = std::min(110 / tw, 110 / th);
                    SDL_FRect box = db_rect(85, 88, 128, 129);
                    SDL_FRect dst{box.x + box.w / 2 - tw * k / 2, box.y + box.h / 2 - th * k / 2, tw * k, th * k};
                    int flip = (decal_flip_h ? SDL_FLIP_HORIZONTAL : 0) | (decal_flip_v ? SDL_FLIP_VERTICAL : 0);
                    dst = draw.place(dst);
                    SDL_RenderTextureRotated(ren, t, nullptr, &dst, 90.0 * decal_turns, nullptr, SDL_FlipMode(flip));
                }
        }
        if (ui.current_name() == "workshop" && decal_mode == 3)
            if (const gh::DecalDef* d = gh::find_decal(decal_defs, decal_pick)) draw.draw_fit(d->image, mouse.x + 10, mouse.y + 10, 24, 24);
        if (photo_mode && (!photo_room() || !car_state || dlg.open())) photo_mode = false;
        if (lot_list_open && (ui.current_name() != "carlot" || dlg.open() || !mech())) lot_list_open = false;
        if (stock_open && (!mech() || !settings.updated() || ui.current_name() == "signin" || ui.current_name() == "editor" || ui.current_name() == "modeler"))
            stock_open = false;
        if (plan_open && (!mech() || !settings.updated() || ui.current_name() == "signin" || ui.current_name() == "editor" || ui.current_name() == "modeler"))
            plan_open = false;
        if (store_walk && !store_walk_on()) { store_walk = false; store_draws.clear(); store_draw_key.clear(); }
        if (photo_mode && photo_view) {
            SDL_FRect all{0, 0, 640, 480};
            tex_at(ren, draw, photo_view, nullptr, all);
            if (SDL_GetTicks() - photo_mode_since < 3000) {
                const std::string hint = "Space takes a photo     P goes back";
                small_font().draw(draw, hint, (640 - float(small_font().width(hint))) / 2, 480 - float(small_font().height()) - 4);
            }
            if (SDL_GetTicks() < flash_until) {  // the flash again, over the full-screen view
                SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
                SDL_SetRenderDrawColor(ren, 255, 255, 255, Uint8(std::clamp(float(flash_until - SDL_GetTicks()) / 250.0f, 0.0f, 1.0f) * 255));
                fill_at(ren, draw, all);
            }
        }
        draw.layout.push(draw.layout.centre_dx());  // pop-up boxes and the menu sit in the middle
        if (haul_map_open && (!mech() || !settings.updated() || ui.current_name() == "signin")) haul_map_open = false;
        if (haul_map_open && !dlg.open()) {  // G2: the road map, each rig on the road as a pencil route and a pin
            gh::Mechanic* m = mech();
            const SDL_FRect c{30, 34, 580, 412};
            SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
            set_rgba(card_edge, 255);
            fill_at(ren, draw, c);
            const SDL_FRect pr{c.x + 3, c.y + 3, c.w - 6, c.h - 6};
            if (!haul_map_tex) {
                const gh::Image img = gh::haulmap::paper(1152, 812);
                haul_map_tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, img.width, img.height);
                if (haul_map_tex) {
                    SDL_UpdateTexture(haul_map_tex, nullptr, img.rgba.data(), img.width * 4);
                    SDL_SetTextureScaleMode(haul_map_tex, SDL_SCALEMODE_LINEAR);
                }
            }
            if (haul_map_tex) tex_at(ren, draw, haul_map_tex, nullptr, pr);
            auto at = [&](gh::haulmap::Spot s) { return SDL_FPoint{pr.x + s.x * pr.w, pr.y + s.y * pr.h}; };
            const gh::BitmapFont& ink = fonts.tiny_black;
            for (const auto& name : gh::haulmap::towns()) {
                const SDL_FPoint q = at(gh::haulmap::town(name));
                ink.draw(draw, name == "Millbrook" ? name + " (shop)" : name, q.x + 5, q.y - float(ink.height()) - 1);
            }
            fonts.dialog.draw(draw, "Road Map", pr.x + 8, pr.y + 6);
            const int today = gh::cal::day(*m);
            const auto trips = gh::haul::trips(*m);
            float ly = pr.y + pr.h - 6 - float(ink.height() + 1) * float(std::max<size_t>(1, trips.size()));
            if (trips.empty()) ink.draw(draw, "No rigs on the road.", pr.x + 8, ly);
            for (const auto& tr : trips) {
                std::string who = tr.driver;
                for (const auto& s : m->staff) if (s.id == tr.driver) who = s.name;
                // the route in pencil: shop, pickup, delivery, back home
                const gh::haulmap::Spot pts[4] = {gh::haulmap::town("Millbrook"), gh::haulmap::town(tr.load.from), gh::haulmap::town(tr.load.to), gh::haulmap::town("Millbrook")};
                SDL_SetRenderDrawColor(ren, 70, 70, 75, 200);
                for (int i = 0; i < 3; ++i) {
                    const SDL_FPoint a = at(pts[i]), b = at(pts[i + 1]);
                    const SDL_FRect pa = draw.place(SDL_FRect{a.x, a.y, 0, 0}), pb = draw.place(SDL_FRect{b.x, b.y, 0, 0});
                    for (int o = -1; o <= 1; ++o) SDL_RenderLine(ren, pa.x + float(o) * 0.5f, pa.y, pb.x + float(o) * 0.5f, pb.y);
                }
                const int span = std::max(1, tr.due + tr.late - tr.left);
                const float t = std::clamp((float(today - tr.left) + 0.5f) / float(span), 0.0f, 1.0f);
                const SDL_FPoint pin = at(gh::haulmap::along(tr.load.from, tr.load.to, t));
                SDL_SetRenderDrawColor(ren, 40, 30, 25, 255);
                fill_at(ren, draw, SDL_FRect{pin.x - 4, pin.y - 4, 8, 8});
                SDL_SetRenderDrawColor(ren, 205, 40, 35, 255);
                fill_at(ren, draw, SDL_FRect{pin.x - 3, pin.y - 3, 6, 6});
                ink.draw(draw, who, pin.x + 6, pin.y + 2);
                ink.draw(draw, ink.fit(who + ": " + tr.load.cargo + ", " + tr.load.from + " to " + tr.load.to + ", home day " + std::to_string(tr.due + tr.late) +
                                       (tr.late > 0 ? " (late)" : ""), int(pr.w) - 16), pr.x + 8, ly);
                ly += float(ink.height() + 1);
            }
        }
        if (lot_list_open && ui.current_name() == "carlot") {  // the Lot List (L3): black card, gold edge, like Coming Up
            const int n = int(lot_rows.size());
            const SDL_FRect c = gh::lot_list_card(n);
            SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
            set_rgba(card_edge, 255);
            fill_at(ren, draw, c);
            set_rgba(card_fill, 240);
            SDL_FRect in{c.x + 1, c.y + 1, c.w - 2, c.h - 2};
            fill_at(ren, draw, in);
            const float cx[4] = {c.x + 10, c.x + 250, c.x + 330, c.x + 395};  // car, condition, worth, status
            const float lh = float(font_std.height());
            font_std.draw(draw, "Car Lot", cx[0], c.y + 7);
            font_tiny.draw(draw, "Condition", cx[1], c.y + 11);
            font_tiny.draw(draw, "Worth", cx[2], c.y + 11);
            const int top = std::clamp(lot_list_scroll, 0, gh::lot_list_max_scroll(n));
            const int hover = gh::lot_list_at(n, top, mouse.x, mouse.y);
            for (int i = 0; i < std::min(n, gh::kLotListRows); ++i) {
                const int k = top + i;
                const gh::LotListRow& r = lot_rows[size_t(k)];
                const SDL_FRect rr = gh::lot_list_row(n, i);
                if (k == hover || k == int(lot_pos)) {
                    set_rgba(card_edge, k == hover ? 90 : 45);
                    fill_at(ren, draw, rr);
                }
                const float ty = rr.y + std::floor((rr.h - lh) / 2);
                font_std.draw(draw, font_std.fit(std::to_string(r.num) + "  " + r.name, int(cx[1] - cx[0]) - 8), cx[0] - 4, ty);
                font_std.draw(draw, std::to_string(r.condition) + "%", cx[1], ty);
                font_std.draw(draw, "$" + std::to_string(r.worth), cx[2], ty);
                font_std.draw(draw, font_std.fit(gh::lot_list_status(r.status), int(c.x + c.w - cx[3]) - 8), cx[3], ty);
            }
            if (gh::Mechanic* m = mech()) {  // the spaces in use, and Buy 4 More Spaces while the second row has room
                const int size = m->lot_size(settings.updated());
                const std::string used = std::to_string(n) + " of " + std::to_string(size) + " spaces";
                const SDL_FRect br = gh::lot_list_buy_rect(n);
                font_std.draw(draw, used, cx[0] - 4, br.y + std::floor((br.h - lh) / 2));
                if (const int price = gh::lot_space_price(m->lot_spaces); price > 0) {
                    const bool hot = hover == -3;
                    set_rgba(card_edge, 255);
                    rect_at(ren, draw, br);
                    if (hot) { set_rgba(card_edge, 90); SDL_FRect bi{br.x + 1, br.y + 1, br.w - 2, br.h - 2}; fill_at(ren, draw, bi); }
                    const std::string t = font_std.fit("4 More Spaces $" + std::to_string(price), int(br.w) - 6);
                    font_std.draw(draw, t, br.x + (br.w - float(font_std.width(t))) / 2, br.y + std::floor((br.h - lh) / 2));
                }
            }
            if (gh::lot_list_max_scroll(n) > 0) {  // a thin bar on the right when the list is longer than the card
                const SDL_FRect r0 = gh::lot_list_row(n, 0);
                const float th = r0.h * float(gh::kLotListRows);
                const float bh = th * float(gh::kLotListRows) / float(n), by = r0.y + (th - bh) * float(top) / float(gh::lot_list_max_scroll(n));
                set_rgba(card_edge, 255);
                SDL_FRect bar{c.x + c.w - 5, by, 2, bh};
                fill_at(ren, draw, bar);
            }
        }
        if (wish_check_store && mech()) { wish_check_store = false; wish_tell(gh::wishlist::in_store(*mech())); }
        if (!wish_tags.empty()) {  // wishlist paper tags (wishlist.h): hang at the top right for 9 seconds each
            const Uint64 now = SDL_GetTicks();
            while (!wish_tags.empty() && now - wish_tags.front().at > 9000) wish_tags.erase(wish_tags.begin());
            const gh::BitmapFont& tf = fonts.tiny_black;
            for (size_t i = 0; i < wish_tags.size(); ++i) {
                const SDL_FRect t{444, 96 + float(i) * 40, 184, 34};
                SDL_SetRenderDrawColor(ren, 120, 100, 70, 255);  // the string to the hole
                const SDL_FPoint s0 = draw.place_pt(t.x + 10, t.y - 8), s1 = draw.place_pt(t.x + 10, t.y + 8);
                SDL_RenderLine(ren, s0.x, s0.y, s1.x, s1.y);
                SDL_SetRenderDrawColor(ren, 236, 224, 186, 255); fill_at(ren, draw, t);
                SDL_SetRenderDrawColor(ren, 150, 130, 95, 255); rect_at(ren, draw, t);
                SDL_SetRenderDrawColor(ren, 120, 100, 70, 255); { SDL_FRect hole{t.x + 8, t.y + 6, 4, 4}; fill_at(ren, draw, hole); }
                draw_star({t.x + 4, t.y + 15, 12, 12}, true);
                tf.draw(draw, tf.fit("WISHLIST: " + wish_tags[i].part, int(t.w) - 26), t.x + 20, t.y + 5);
                tf.draw(draw, tf.fit(wish_tags[i].place, int(t.w) - 26), t.x + 20, t.y + 19);
            }
        }
        if (store_walk_on() && !stock_open) {  // the walk-in's tag card and plates over the room
            namespace st = gh::storeroom;
            gh::Mechanic* m = mech();
            const SDL_Rect& v = ui.current().view3d;
            if (store_walk_tex) tex_at(ren, draw, store_walk_tex, nullptr, SDL_FRect{float(v.x), float(v.y), float(v.w), float(v.h)});
            auto fill = [&](SDL_FRect r, int R, int G, int B, int A = 255) { SDL_SetRenderDrawColor(ren, Uint8(R), Uint8(G), Uint8(B), Uint8(A)); fill_at(ren, draw, r); };
            const gh::BitmapFont& sf = small_font();
            const float lh = float(sf.height()) + 2;
            std::vector<std::string> lines;
            std::string title = "StoreRoom";
            if (store_walk_pick >= 0 && store_walk_pick < int(m->store.size())) {
                const gh::StoredPart& sp = m->store[size_t(store_walk_pick)];
                const gh::CarDef* cd = store_def(sp.part.car_id);
                const gh::PartDef* d = cd ? cd->part(sp.part.id) : nullptr;
                static const char* words[4] = {"Worn Out", "Poor", "Good", "Excellent"};
                title = d ? d->name : "Part";
                lines.push_back(std::string(words[std::clamp(sp.part.condition, 0, 3)]) + (d ? ", worth $" + money(gh::part_value(*d, sp.part.condition, sp.part.wiggle)) : ""));
                if (const gh::CarInfo* info = gh::find_car(car_infos, sp.part.car_id)) lines.push_back("Fits a " + info->name);
                if (const StoreDraw* sd = store_walk_draw()) {
                    const gh::ShelfSpot& at = store_lay.spots[size_t(sd->spot)];
                    lines.push_back(at.tire ? std::string("Tire stack by the door")
                                            : "Rack " + std::to_string(at.bay + 1) + (at.low ? ", low shelf" : ", shelf " + std::to_string(at.row + 1)));
                }
                lines.push_back("Stored " + st::age_text(*m, sp) + (st::kept(store_for, *m, size_t(store_walk_pick)) ? ", keep-safe" : ""));
            } else {
                lines.push_back(std::to_string(st::used_spots(store_for, *m)) + " of " + std::to_string(st::spots(*m)) + " spots in use");
                lines.push_back(m->store.empty() ? "The shelves are empty." : "Click a part or use the arrows.");
            }
            float w = float(font_std.width(title));
            for (const auto& l : lines) w = std::max(w, float(sf.width(l)));
            w = std::min(w + 14, float(v.w) - 16);
            const SDL_FRect card{float(v.x) + 8, float(v.y) + 8, w, float(font_std.height()) + 8 + lh * float(lines.size())};
            fill(card, 0, 0, 0, 190);
            SDL_SetRenderDrawColor(ren, 232, 180, 40, 255);
            rect_at(ren, draw, card);
            font_std.draw(draw, font_std.fit(title, int(w) - 10), card.x + 6, card.y + 4);
            for (size_t i = 0; i < lines.size(); ++i)
                sf.draw(draw, sf.fit(lines[i], int(w) - 10), card.x + 6, card.y + 6 + float(font_std.height()) + lh * float(i));
            const gh::BitmapFont& ink = fonts.tiny_black;
            static const char* names[] = {"<", "Take to Bin", "Stock Sheet", "Back to Shop", ">"};
            for (int b = 0; b < int(WalkBtn::count); ++b) {
                const SDL_FRect r = walk_btn_rect(WalkBtn(b));
                const bool hv = in_rect(r, mouse);
                fill(r, hv ? 250 : 232, hv ? 214 : 180, 60);
                SDL_SetRenderDrawColor(ren, 40, 30, 10, 255);
                rect_at(ren, draw, r);
                const std::string t = names[b];
                if (b == int(WalkBtn::prev) || b == int(WalkBtn::next)) {  // a dark arrow
                    const float cx = r.x + r.w / 2, cy = r.y + r.h / 2, dx = b == int(WalkBtn::prev) ? -5.0f : 5.0f;
                    for (int k = 0; k < 6; ++k) fill({cx - dx * 0.6f + dx * float(k) / 5.0f - 0.5f, cy - float(5 - k) - 0.5f, 1.5f, float(2 * (5 - k)) + 1}, 40, 30, 10);
                } else {
                    ink.draw(draw, ink.fit(t, int(r.w) - 6), r.x + (r.w - float(ink.width(ink.fit(t, int(r.w) - 6)))) / 2, r.y + (r.h - float(ink.height())) / 2);
                }
            }
        }
        if (stock_open && mech()) {  // the StoreRoom stock sheet: a clipboard with a typed sheet (K2), vehicle tabs (K3)
            gh::Mechanic* m = mech();
            namespace st = gh::storeroom;
            stock_build();
            SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(ren, 0, 0, 0, 120);
            { SDL_FRect all{-400, 0, 1440, 480}; fill_at(ren, draw, all); }
            const gh::BitmapFont& ink = fonts.signin;
            const gh::BitmapFont& tiny = fonts.tiny_black;
            const float lh = float(ink.height());
            auto fill = [&](SDL_FRect r, int R, int G, int B, int A = 255) { SDL_SetRenderDrawColor(ren, Uint8(R), Uint8(G), Uint8(B), Uint8(A)); fill_at(ren, draw, r); };
            auto edge = [&](SDL_FRect r, int R, int G, int B) { SDL_SetRenderDrawColor(ren, Uint8(R), Uint8(G), Uint8(B), 255); rect_at(ren, draw, r); };
            const int hov_n = int(stock_rows.size());
            const gh::StockHit hov = gh::stock_at(hov_n, stock_scroll, mouse.x, mouse.y, int(stock_projects.size()));
            // vehicle tabs first (they tuck under the board)
            for (size_t k = 0; k < stock_projects.size(); ++k) {
                static const int pal[6][3] = {{90, 140, 200}, {200, 70, 60}, {90, 170, 90}, {230, 190, 60}, {200, 120, 200}, {120, 200, 200}};
                SDL_FRect r = gh::stock_project_rect(int(k));
                const bool on = stock_project == stock_projects[k].car_id;
                r.x -= on ? 0 : 6;
                fill(r, pal[k][0], pal[k][1], pal[k][2]);
                edge(r, 40, 30, 20);
                std::string nm;
                if (const gh::CarInfo* info = gh::find_car(car_infos, stock_projects[k].car_id)) nm = info->name;
                const size_t sp = nm.rfind(' ');
                const std::string last = sp == std::string::npos ? nm : nm.substr(sp + 1);
                tiny.draw(draw, tiny.fit(last, int(r.w) - 6), r.x + 4, r.y + 8);
                tiny.draw(draw, std::to_string(stock_projects[k].stored) + " stored", r.x + 4, r.y + 24);
            }
            const SDL_FRect bd = gh::stock_board(), pp = gh::stock_paper();
            fill(bd, 138, 96, 56);
            edge(bd, 80, 52, 28);
            fill(pp, 240, 230, 200);
            // the clip
            fill({bd.x + bd.w / 2 - 50, bd.y - 6, 100, 22}, 176, 180, 186);
            edge({bd.x + bd.w / 2 - 50, bd.y - 6, 100, 22}, 70, 72, 78);
            // title and space
            fonts.signin.draw(draw, "STOCK SHEET", pp.x + 8, pp.y + 6);
            const std::string space = st::open(*m) ? std::to_string(st::used_spots(store_for, *m)) + " of " + std::to_string(st::spots(*m)) + " spots"
                                                   : "No StoreRoom yet";
            ink.draw(draw, space, pp.x + pp.w - 10 - float(ink.width(space)), pp.y + 10);
            // tabs
            for (int t = 0; t < gh::kStockTabs; ++t) {
                const SDL_FRect r = gh::stock_tab_rect(t);
                if (t == stock_tab) fill(r, 250, 214, 90);
                else if (hov.tab == t) fill(r, 250, 214, 90, 90);
                edge(r, 40, 35, 30);
                const char* nm = gh::stock_tab_name(t);
                tiny.draw(draw, nm, r.x + (r.w - float(tiny.width(nm))) / 2, r.y + (r.h - float(tiny.height())) / 2);
            }
            const float cx[4] = {gh::stock_row_rect(0).x + 4, gh::stock_row_rect(0).x + 270, gh::stock_row_rect(0).x + 330, gh::stock_row_rect(0).x + 400};
            const float hy = gh::stock_row_rect(0).y - 11;
            if (stock_tab == int(gh::StockTab::wish)) {
                tiny.draw(draw, "STARRED PART / FITS", cx[0], hy);
                tiny.draw(draw, "WHERE ONE TURNED UP", cx[1], hy);
            } else if (stock_tab != int(gh::StockTab::notes)) {
                tiny.draw(draw, "PART / FITS", cx[0], hy);
                tiny.draw(draw, "CONDITION", cx[1], hy);
                tiny.draw(draw, "MY CARS", cx[2], hy);
                tiny.draw(draw, "WORTH", cx[3], hy);
            }
            SDL_SetRenderDrawColor(ren, 60, 50, 40, 255);
            { SDL_FRect ln{pp.x + 8, hy + 9, pp.w - 16, 1}; fill_at(ren, draw, ln); }
            if (stock_tab == int(gh::StockTab::notes)) {  // what customers really said (K3b)
                float y = gh::stock_row_rect(0).y + 2;
                int shown = 0;
                for (auto it = m->store_notes.rbegin(); it != m->store_notes.rend() && shown < 8; ++it, ++shown) {
                    const char* state = it->state == 0 ? "" : it->state == 1 ? "  (asked)" : it->state == 2 ? "  (done)" : "  (faded)";
                    const std::string head = it->who + ", " + std::to_string(st::jobs_paid(*m) - it->job) + " jobs ago" + state;
                    ink.draw(draw, ink.fit(head, int(pp.w) - 24), cx[0], y);
                    tiny.draw(draw, tiny.fit("\"" + it->text + "\"", int(pp.w) - 24), cx[0] + 8, y + lh);
                    y += lh + float(tiny.height()) + 6;
                }
                if (m->store_notes.empty())
                    ink.draw(draw, "No notes yet. When a customer mentions a part, it goes here.", cx[0], y);
            } else if (stock_tab == int(gh::StockTab::wish)) {  // the parts wishlist (wishlist.h)
                const int top = std::clamp(stock_scroll, 0, gh::stock_max_scroll(hov_n));
                for (int i = 0; i < std::min(hov_n - top, gh::kStockRows); ++i) {
                    const gh::StockRow& r = stock_rows[size_t(top + i)];
                    const SDL_FRect rr = gh::stock_row_rect(i);
                    if (int(r.index) == wish_pick) fill(rr, 250, 214, 90, 170);
                    else if (hov.row == top + i) fill(rr, 250, 214, 90, 70);
                    const float ty = rr.y + std::floor((rr.h - lh) / 2);
                    ink.draw(draw, ink.fit(r.name, 166), cx[0], ty);
                    tiny.draw(draw, tiny.fit(r.model, 96), cx[0] + 170, ty + 3);
                    tiny.draw(draw, tiny.fit(r.note.empty() ? "Not yet" : r.note, int(rr.x + rr.w - cx[1]) - 4), cx[1], ty + 3);
                }
                if (hov_n == 0)
                    ink.draw(draw, "Nothing starred. Click the star by a part in the Catalog.", cx[0], gh::stock_row_rect(0).y + 4);
            } else {
                const int top = std::clamp(stock_scroll, 0, gh::stock_max_scroll(hov_n));
                for (int i = 0; i < std::min(hov_n - top, gh::kStockRows); ++i) {
                    const gh::StockRow& r = stock_rows[size_t(top + i)];
                    const SDL_FRect rr = gh::stock_row_rect(i);
                    if (int(r.index) == stock_pick) fill(rr, 250, 214, 90, 170);
                    else if (hov.row == top + i) fill(rr, 250, 214, 90, 70);
                    const float ty = rr.y + std::floor((rr.h - lh) / 2);
                    const std::string nm = r.name + (r.keep ? " *" : "");
                    ink.draw(draw, ink.fit(nm, 166), cx[0], ty);
                    tiny.draw(draw, tiny.fit(r.here ? "Fits this car" : r.model, 96), cx[0] + 170, ty + 3);
                    // condition as pencil marks
                    for (int k = 0; k < 4; ++k) {
                        const bool on = k < (r.condition + 24) / 25;
                        SDL_SetRenderDrawColor(ren, on ? 60 : 200, on ? 60 : 190, on ? 60 : 170, 255);
                        SDL_RenderLine(ren, draw.place_pt(cx[1] + float(k) * 6, ty + lh - 2).x, draw.place_pt(cx[1] + float(k) * 6, ty + lh - 2).y,
                                       draw.place_pt(cx[1] + float(k) * 6 + 4, ty + 1).x, draw.place_pt(cx[1] + float(k) * 6 + 4, ty + 1).y);
                    }
                    tiny.draw(draw, std::to_string(r.condition) + "%", cx[1] + 28, ty + 3);
                    if (r.mine || r.here) {
                        SDL_SetRenderDrawColor(ren, 30, 120, 50, 255);
                        const SDL_FPoint a1 = draw.place_pt(cx[2] + 10, ty + 7), a2 = draw.place_pt(cx[2] + 14, ty + 11), a3 = draw.place_pt(cx[2] + 22, ty + 1);
                        SDL_RenderLine(ren, a1.x, a1.y, a2.x, a2.y);
                        SDL_RenderLine(ren, a2.x, a2.y, a3.x, a3.y);
                    }
                    ink.draw(draw, "$" + std::to_string(r.worth), cx[3], ty);
                }
                if (hov_n == 0)
                    ink.draw(draw, st::open(*m) ? (m->store.empty() ? "Nothing on the shelves yet. Drag spare parts onto STORE." : "No parts here.")
                                                : "", cx[0], gh::stock_row_rect(0).y + 4);
                if (gh::stock_max_scroll(hov_n) > 0) {
                    const SDL_FRect r0 = gh::stock_row_rect(0);
                    const float th = r0.h * float(gh::kStockRows), bh = th * float(gh::kStockRows) / float(hov_n);
                    const float by = r0.y + (th - bh) * float(top) / float(gh::stock_max_scroll(hov_n));
                    fill({r0.x + r0.w + 2, by, 2, bh}, 60, 50, 40);
                }
            }
            // the part card (picked row)
            const SDL_FRect card = gh::stock_card();
            edge(card, 120, 105, 85);
            if (stock_tab == int(gh::StockTab::wish)) {
                if (wish_pick >= 0 && wish_pick < int(m->wishlist.size())) {
                    const gh::WishPart& w = m->wishlist[size_t(wish_pick)];
                    const gh::CarDef* cd = store_def(w.car_id);
                    const gh::PartDef* d = cd ? cd->part(w.part_id) : nullptr;
                    const gh::CarInfo* info = gh::find_car(car_infos, w.car_id);
                    std::string where = "Not turned up yet.";
                    for (const auto& r : stock_rows) if (int(r.index) == wish_pick && !r.note.empty()) where = r.note + ".";
                    const std::string lines[4] = {d ? d->name : "Part", info ? info->name : std::string("?"), where,
                                                  d ? "New: $" + money(gh::part_value(*d, 3, 0)) : ""};
                    for (int k = 0; k < 4; ++k) ink.draw(draw, ink.fit(lines[k], int(card.w) - 130), card.x + 6, card.y + 4 + float(k) * (lh + 2));
                    const SDL_FRect r = gh::stock_btn_rect(gh::StockBtn::take);
                    fill(r, hov.btn == 0 ? 250 : 232, hov.btn == 0 ? 214 : 180, hov.btn == 0 ? 90 : 40);
                    edge(r, 40, 30, 10);
                    const std::string t = tiny.fit("Take off Wishlist", int(r.w) - 6);
                    tiny.draw(draw, t, r.x + (r.w - float(tiny.width(t))) / 2, r.y + (r.h - float(tiny.height())) / 2);
                } else {
                    ink.draw(draw, m->wishlist.empty() ? "" : "Pick a starred part.", card.x + 6, card.y + 6);
                }
            } else if (stock_pick >= 0 && stock_pick < int(m->store.size())) {
                const gh::StoredPart& spt = m->store[size_t(stock_pick)];
                const gh::CarDef* cd = store_def(spt.part.car_id);
                const gh::PartDef* d = cd ? cd->part(spt.part.id) : nullptr;
                const gh::CarInfo* info = gh::find_car(car_infos, spt.part.car_id);
                static const char* cond_word[] = {"scrap only", "worn", "fair", "perfect"};
                std::vector<std::string> lines = {
                    d ? d->name : "Part",
                    (info ? info->name : std::string("?")) + ",  " + cond_word[std::clamp(spt.part.condition, 0, 3)],
                    "From " + (spt.from == "bin" ? std::string("your Parts Bin") : spt.from == "leftover" ? std::string("a car that left") : "the " + spt.from) + ", " + st::age_text(*m, spt),
                    d ? "Worth $" + money(gh::part_value(*d, spt.part.condition, spt.part.wiggle)) + "   Scrap $" + money(gh::junk_value(*d, spt.part.condition, spt.part.wiggle)) : ""};
                if (d && st::big(*d)) lines.push_back("Big part: sits on a low shelf");
                for (size_t k = 0; k < lines.size(); ++k) ink.draw(draw, ink.fit(lines[k], int(card.w) - 130), card.x + 6, card.y + 4 + float(k) * (lh + 2));
                const float rp = st::repair_price(store_for, *m, size_t(stock_pick));
                const bool here = car_state && car_is_workshop && car_def.id == spt.part.car_id;
                const std::string bl[5] = {here ? "Take to Bin" : "Send to its Bin", rp > 0 ? "Repair $" + money(rp) : "Repair", "Scrap", "Add to Sell Pile",
                                           spt.keep ? "Unpin Keep" : "Keep Safe"};
                for (int b = 0; b < 5; ++b) {
                    const SDL_FRect r = gh::stock_btn_rect(gh::StockBtn(b));
                    fill(r, hov.btn == b ? 250 : 232, hov.btn == b ? 214 : 180, hov.btn == b ? 90 : 40);
                    edge(r, 40, 30, 10);
                    tiny.draw(draw, tiny.fit(bl[b], int(r.w) - 6), r.x + (r.w - float(tiny.width(tiny.fit(bl[b], int(r.w) - 6)))) / 2, r.y + (r.h - float(tiny.height())) / 2);
                }
            } else {
                ink.draw(draw, st::open(*m) ? "Pick a part to see its card." : "", card.x + 6, card.y + 6);
            }
            // footer: buy / next step, low shelves, clean-up, close
            {
                const gh::storeroom::Step* nx = st::next_step(*m);
                const SDL_FRect br = gh::stock_btn_rect(gh::StockBtn::buy);
                std::string bt = !nx ? "Full shed" : !st::for_sale(*m) ? "Opens after " + std::to_string(gh::storeroom::kUnlockJobs) + " jobs"
                                 : !st::open(*m) ? "Buy StoreRoom $" + std::to_string(nx->cost) : "More shelving $" + std::to_string(nx->cost);
                const bool can = nx && st::for_sale(*m);
                fill(br, can ? (hov.btn == int(gh::StockBtn::buy) ? 250 : 232) : 190, can ? (hov.btn == int(gh::StockBtn::buy) ? 214 : 180) : 185, can ? 60 : 170);
                edge(br, 40, 30, 10);
                tiny.draw(draw, tiny.fit(bt, int(br.w) - 6), br.x + 6, br.y + (br.h - float(tiny.height())) / 2);
                if (st::open(*m)) {
                    const SDL_FRect mn = gh::stock_btn_rect(gh::StockBtn::low_minus), pl = gh::stock_btn_rect(gh::StockBtn::low_plus);
                    for (const SDL_FRect& r : {mn, pl}) { fill(r, 232, 180, 40); edge(r, 40, 30, 10); }
                    fill({mn.x + 5, mn.y + 9, 8, 2}, 40, 30, 10);
                    fill({pl.x + 5, pl.y + 9, 8, 2}, 40, 30, 10);
                    fill({pl.x + 8, pl.y + 6, 2, 8}, 40, 30, 10);
                    const std::string low = "Low " + std::to_string(m->store_low * 25) + "%";
                    tiny.draw(draw, low, mn.x + mn.w + (pl.x - mn.x - mn.w - float(tiny.width(low))) / 2, mn.y + 6);
                    tiny.draw(draw, "Low shelves hold big parts", mn.x, mn.y - 12);
                    const SDL_FRect cl = gh::stock_btn_rect(gh::StockBtn::clean);
                    fill(cl, hov.btn == int(gh::StockBtn::clean) ? 250 : 232, hov.btn == int(gh::StockBtn::clean) ? 214 : 180, 60);
                    edge(cl, 40, 30, 10);
                    tiny.draw(draw, "Clean Up Worn", cl.x + 8, cl.y + (cl.h - float(tiny.height())) / 2);
                    const SDL_FRect wk = gh::stock_btn_rect(gh::StockBtn::walk);  // V3: step into the room
                    fill(wk, hov.btn == int(gh::StockBtn::walk) ? 250 : 232, hov.btn == int(gh::StockBtn::walk) ? 214 : 180, 60);
                    edge(wk, 40, 30, 10);
                    tiny.draw(draw, "Walk In", wk.x + (wk.w - float(tiny.width("Walk In"))) / 2, wk.y + (wk.h - float(tiny.height())) / 2);
                    const SDL_FRect fp = gh::stock_btn_rect(gh::StockBtn::plan);  // S2: arrange the racks
                    fill(fp, hov.btn == int(gh::StockBtn::plan) ? 250 : 232, hov.btn == int(gh::StockBtn::plan) ? 214 : 180, 60);
                    edge(fp, 40, 30, 10);
                    tiny.draw(draw, "Floor Plan", fp.x + (fp.w - float(tiny.width("Floor Plan"))) / 2, fp.y + (fp.h - float(tiny.height())) / 2);
                }
                const SDL_FRect cr = gh::stock_btn_rect(gh::StockBtn::close);
                fill(cr, 70, 70, 70);
                edge(cr, 20, 20, 20);
                font_tiny.draw(draw, "Close", cr.x + (cr.w - float(font_tiny.width("Close"))) / 2, cr.y + (cr.h - float(font_tiny.height())) / 2);
                if (!stock_msg.empty()) ink.draw(draw, ink.fit(stock_msg, int(pp.w) - 140), pp.x + 8, card.y + card.h + 4);
            }
        }
        if (plan_open && mech()) {  // the StoreRoom floor plan (S2/S3): grid paper on the clipboard
            namespace st = gh::storeroom;
            gh::Mechanic* m = mech();
            if (plan_drag >= 0) plan_follow(mouse);
            SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
            auto fill = [&](SDL_FRect r, int R, int G, int B, int A = 255) { SDL_SetRenderDrawColor(ren, Uint8(R), Uint8(G), Uint8(B), Uint8(A)); fill_at(ren, draw, r); };
            auto edge = [&](SDL_FRect r, int R, int G, int B) { SDL_SetRenderDrawColor(ren, Uint8(R), Uint8(G), Uint8(B), 255); rect_at(ren, draw, r); };
            fill({-400, 0, 1440, 480}, 0, 0, 0, 120);
            const gh::BitmapFont& tiny = fonts.tiny_black;
            const SDL_FRect bd = gh::stock_board(), pp = gh::stock_paper();
            fill(bd, 138, 96, 56);
            edge(bd, 80, 52, 28);
            fill({bd.x + bd.w / 2 - 40, bd.y - 6, 80, 16}, 150, 150, 156);  // the clip
            fill(pp, 236, 240, 232);
            fonts.signin.draw(draw, "FLOOR PLAN", pp.x + 8, pp.y + 4);
            tiny.draw(draw, "Drag a rack to move it. R or a right-click turns it.", pp.x + 130, pp.y + 8);
            const gh::StoreLayout lay = plan_layout();
            const PlanView v = plan_view(lay);
            // blue grid lines every 50 units (half a meter), the room's walls in pencil
            const SDL_FRect room{v.x0, v.ymid - lay.width / 2 * v.k, lay.depth * v.k, lay.width * v.k};
            for (float z = 0; z <= lay.depth + 0.1f; z += 50) fill({v.x0 + z * v.k, room.y, 1, room.h}, 150, 180, 220);
            for (float x = -lay.width / 2; x <= lay.width / 2 + 0.1f; x += 50) fill({room.x, v.ymid + x * v.k, room.w, 1}, 150, 180, 220);
            SDL_SetRenderDrawColor(ren, 60, 60, 66, 255);
            for (int t = 0; t < 2; ++t) rect_at(ren, draw, {room.x - float(t), room.y - float(t), room.w + 2 * float(t), room.h + 2 * float(t)});
            fill({v.x0 - 2, v.ymid - 45 * v.k, 4, 90 * v.k}, 236, 240, 232);  // the doorway in the front wall
            tiny.draw(draw, "DOOR", v.x0 - 30, v.ymid - 4);
            for (const gh::Vec3& t : gh::tire_stacks(lay)) {  // tire stacks: dark rings
                const SDL_FRect r{v.x0 + (t.z - 20) * v.k, v.ymid + (t.x - 20) * v.k, 40 * v.k, 40 * v.k};
                fill(r, 50, 50, 54);
                fill({r.x + r.w * 0.3f, r.y + r.h * 0.3f, r.w * 0.4f, r.h * 0.4f}, 236, 240, 232);
            }
            const int hov = plan_drag >= 0 ? plan_drag : plan_rack_at(mouse);
            for (size_t i = 0; i < plan_racks.size(); ++i) {
                const SDL_FRect r = plan_rack_rect(v, plan_racks[i]);
                const bool ok = gh::store_rack_ok(lay, plan_racks, i);
                if (!ok) fill(r, 220, 70, 50);
                else if (int(i) == hov) fill(r, 250, 214, 90);
                else fill(r, 232, 180, 40);
                edge(r, 40, 30, 10);
                // the open front (the side the shelves face) in orange
                const int t = plan_racks[i][2] & 3;
                const float th = std::max(2.0f, 4 * v.k);
                SDL_FRect f = r;
                if (t == 0) { f.w = th; }                    // faces the door (-z): the left edge on paper
                else if (t == 2) { f.x = r.x + r.w - th; f.w = th; }
                else if (t == 1) { f.y = r.y + r.h - th; f.h = th; }  // +x is down on paper
                else { f.h = th; }
                fill(f, 200, 90, 20);
                const std::string n = std::to_string(i + 1);
                tiny.draw(draw, n, r.x + (r.w - float(tiny.width(n))) / 2, r.y + (r.h - float(tiny.height())) / 2);
            }
            // footer: reset, low shelves for big parts (S3), done
            auto button = [&](SDL_FRect r, const std::string& t) {
                const bool over = in_rect(r, mouse);
                fill(r, over ? 250 : 232, over ? 214 : 180, 60);
                edge(r, 40, 30, 10);
                tiny.draw(draw, t, r.x + (r.w - float(tiny.width(t))) / 2, r.y + (r.h - float(tiny.height())) / 2);
            };
            button(plan_reset_rect, "Reset Layout");
            button(plan_minus_rect, "-");
            button(plan_plus_rect, "+");
            const std::string low = "Low " + std::to_string(m->store_low * 25) + "%";
            tiny.draw(draw, low, plan_minus_rect.x + plan_minus_rect.w + (plan_plus_rect.x - plan_minus_rect.x - plan_minus_rect.w - float(tiny.width(low))) / 2, plan_minus_rect.y + 6);
            tiny.draw(draw, "Low shelves hold big parts", plan_minus_rect.x, plan_minus_rect.y - 12);
            button(plan_done_rect, "Done");
            const std::string info = std::to_string(plan_racks.size()) + (plan_racks.size() == 1 ? " rack, " : " racks, ") +
                                     std::to_string(st::spots(*m)) + " spots";
            tiny.draw(draw, info, pp.x + 8, plan_area.y + plan_area.h + 4);
            if (!plan_msg.empty()) tiny.draw(draw, tiny.fit(plan_msg, int(pp.w) - 140), pp.x + 130, plan_area.y + plan_area.h + 4);
        }
        dlg.draw(draw, fonts);
        manual.draw(draw, fonts, SDL_GetTicks());
        menu.draw(draw, fonts, settings);
        { gh::Draw2D::RawScope raw(draw); keypic.draw(draw, fonts, settings, float(draw.layout.width()), SDL_GetTicks()); }
        if (static bool recap_env = false; !recap_env && mech() && std::getenv("GH_RECAP")) {  // screenshots
            recap_env = true;
            start_recap(unsigned(std::max(0, std::atoi(std::getenv("GH_RECAP")))));
        }
        recap_roll.draw(draw, fonts, SDL_GetTicks());
        draw.layout.pop();
        // The game's own pointer inside the view; the system pointer over the side bars.
        const SDL_FPoint mc = fixed_pointer || !mouse_c_set ? draw.place_pt(mouse.x, mouse.y) : mouse_c;
        bool in_view = mc.x >= 0 && mc.y >= 0 && mc.x < float(draw.layout.width()) && mc.y < gh::Draw2D::kHeight;
        // Tooltips: the button under the pointer, after a short rest, in the hover-info box.
        {
            std::string tip_id;
            if (settings.tooltips && settings.updated() && !dlg.open() && !menu.open() && !manual.is_open() && !turning &&
                drag_row < 0 && !photo_mode && hover_info.key < 0)
                for (auto it = ui.current().buttons.rbegin(); it != ui.current().buttons.rend(); ++it)
                    if (!it->hidden && mouse.x >= float(it->rect.x) && mouse.y >= float(it->rect.y) &&
                        mouse.x < float(it->rect.x + it->rect.w) && mouse.y < float(it->rect.y + it->rect.h)) { tip_id = it->id; break; }
            tooltips.hover(ui.current_name(), tip_id, SDL_GetTicks());
            if (const gh::Tip* tip = tooltips.shown(SDL_GetTicks())) {
                const gh::BitmapFont& sf = small_font();
                const SDL_Keycode kc = tip->key.empty() ? SDLK_UNKNOWN : gh::bound_key(settings, tip->key);
                const std::string key = kc == SDLK_UNKNOWN ? "" : gh::key_name(kc);
                const float kw = key.empty() ? 0 : float(sf.width(key)) + 8;
                const float w = std::max(float(sf.width(tip->name)) + (kw > 0 ? kw + 10 : 0), float(sf.width(tip->line))) + 10;
                const float h = float(sf.height()) * (tip->line.empty() ? 1 : 2) + 8;
                gh::Draw2D::RawScope raw(draw);  // at the pointer, in canvas units
                float x = mc.x + 20, y = mc.y + 18;
                if (x + w > float(draw.layout.width()) - 2) x = mc.x - w - 4;
                if (y + h > 478) y = mc.y - h - 4;
                draw.fill_rect({x, y, w, h}, card_edge);  // the game's button yellow
                draw.fill_rect({x + 1, y + 1, w - 2, h - 2}, {0, 0, 0, 235});
                sf.draw(draw, tip->name, x + 5, y + 3);
                if (!key.empty()) {  // the key in a little cap at the right
                    const SDL_FRect cap{x + w - kw - 5, y + 3, kw, float(sf.height())};
                    draw.fill_rect(cap, {150, 150, 150, 255});
                    draw.fill_rect({cap.x + 1, cap.y + 1, cap.w - 2, cap.h - 2}, {60, 60, 60, 255});
                    sf.draw(draw, key, cap.x + 4, cap.y);
                }
                if (!tip->line.empty()) sf.draw(draw, tip->line, x + 5, y + 4 + float(sf.height()));
            }
        }
        if (keys_sheet_on && (dlg.open() || menu.open() || manual.is_open() || !settings.updated())) keys_sheet_on = false;
        if (keys_sheet_on) {  // the keys sheet: every key for this screen, in two columns, while its key is held
            const gh::BitmapFont& sf = small_font();
            const auto lines = gh::keys_sheet(settings, ui.current_name());
            const float lh = float(sf.height()) + 2;
            const int per = int((lines.size() + 1) / 2);
            float capw[2] = {0, 0}, colw[2] = {0, 0};  // each column's widest key cap and widest line
            for (size_t i = 0; i < lines.size(); ++i) {
                const int c = int(i) >= per;
                capw[c] = std::max(capw[c], float(sf.width(lines[i].second)) + 8);
            }
            for (size_t i = 0; i < lines.size(); ++i) {
                const int c = int(i) >= per;
                colw[c] = std::max(colw[c], capw[c] + 6 + float(sf.width(lines[i].first)));
            }
            const float gap = 18, w = colw[0] + colw[1] + gap + 20, h = lh * float(per) + 40;
            const float x0 = std::max(2.0f, (float(draw.layout.width()) - w) / 2), y0 = std::max(4.0f, (480 - h) / 2);
            draw.fill_rect({x0, y0, w, h}, card_edge);
            draw.fill_rect({x0 + 2, y0 + 2, w - 4, h - 4}, {0, 0, 0, 235});
            font_std.draw(draw, "Keys", x0 + 10, y0 + 6);
            for (size_t i = 0; i < lines.size(); ++i) {
                const int c = int(i) >= per;
                const float x = x0 + 10 + (c ? colw[0] + gap : 0), y = y0 + 30 + lh * float(int(i) % per);
                const std::string& key = lines[i].second;
                const float kw = float(sf.width(key)) + 8;
                draw.fill_rect({x, y, kw, float(sf.height())}, {150, 150, 150, 255});
                draw.fill_rect({x + 1, y + 1, kw - 2, float(sf.height()) - 2}, {60, 60, 60, 255});
                sf.draw(draw, key, x + 4, y);
                sf.draw(draw, lines[i].first, x + capw[c] + 6, y);
            }
        }
        if (drag_row >= 0 && car_state) {  // the part being dragged follows the pointer
            std::string label = shop.bin_label(*car_state, drag_row);
            if (!label.empty()) { gh::Draw2D::RawScope raw(draw); font_std.draw(draw, label, mc.x + 12, mc.y + 4); }
        }
        std::string pointer = "gfx/Gfx24/pointers/glove.png";
        if (ui.current_name() == "workshop" && shop.wrench) pointer = "gfx/Gfx24/pointers/wrench.png";
        if (ui.current_name() == "workshop" && paint_picker) pointer = "gfx/Gfx24/pointers/paint.png";
        if (ui.current_name() == "workshop" && camera_mode) pointer = "gfx/Gfx24/pointers/camera.png";
        if (menu.open() || manual.is_open()) pointer = "gfx/Gfx24/pointers/glove.png";
        if (pointer == "gfx/Gfx24/pointers/glove.png" && settings.ui_pointer == "spark" && style_extras.count("spark") &&
            settings.updated() && pack.exists("gfx/Gfx24/pointers/sparkplug.png"))
            pointer = "gfx/Gfx24/pointers/sparkplug.png";  // Two-Wheel Legend's reward
        if (settings.ui_pointer != "style" && pointer.rfind("gfx/Gfx24/pointers/sparkplug", 0) != 0) pointer = "!" + pointer;
        if (in_view) { gh::Draw2D::RawScope raw(draw); draw.draw(pointer, mc.x, mc.y, true); }
        if (in_view == cursor_shown) {
            cursor_shown = !in_view;
            cursor_shown ? SDL_ShowCursor() : SDL_HideCursor();
        }

        if (keypic_save) {  // Save Picture: this frame, keyboard and all, as keyboard.png in the player folder
            keypic_save = false;
            const bool ok = !userdir.empty() && save_screenshot(ren, userdir + "/keyboard.png");
            keypic.set_saved_note(ok ? "Saved keyboard.png in your player folder" : "Couldn't save the picture", SDL_GetTicks());
        }
        bool last = opt.frames && n + 1 >= opt.frames;
        if (last && !opt.screenshot.empty()) rc = save_screenshot(ren, opt.screenshot) ? 0 : 1;
        if (last && !opt.text_audit.empty()) {  // text x y w h (normal size) then x y w h (as drawn), 640 design coordinates
            std::ofstream ta(opt.text_audit);
            ta << "canvas " << draw.layout.width() << " 480 " << ui.current_name() << " " << (dlg.open() ? "dialog" : "-") << "\n";
            for (const auto& t : text_seen)
                ta << t.normal.x << ' ' << t.normal.y << ' ' << t.normal.w << ' ' << t.normal.h << ' ' << t.drawn.x << ' ' << t.drawn.y
                   << ' ' << t.drawn.w << ' ' << t.drawn.h << '\t' << t.text << "\n";
        }
        if (!opt.record.empty()) {  // Shop Manual clip frames (tools/manual_shots.py), timed like the --clicks waits
            static const uint64_t rec_start = SDL_GetTicks();
            static int rec_next = 0;
            const uint64_t t = SDL_GetTicks() - rec_start;
            if (rec_next < opt.record_count && t >= uint64_t(opt.record_from) + uint64_t(rec_next) * uint64_t(opt.record_every)) {
                // BMP: quick to write, so the game keeps its pace (the tool turns them into small PNGs). A frame
                // that came late stands in for the ones it missed, so the clip keeps the real timing.
                char name[16];
                std::snprintf(name, sizeof name, "/%03d.bmp", rec_next);
                std::error_code ec;
                std::filesystem::create_directories(opt.record, ec);
                const std::string first = opt.record + name;
                if (!save_screenshot(ren, first)) rc = 1;
                const int upto = std::min(opt.record_count, int((t - uint64_t(opt.record_from)) / uint64_t(opt.record_every)) + 1);
                for (int k = rec_next + 1; k < upto; ++k) {
                    std::snprintf(name, sizeof name, "/%03d.bmp", k);
                    std::filesystem::copy_file(gh::u8path(first), gh::u8path(opt.record + name), std::filesystem::copy_options::overwrite_existing, ec);
                }
                rec_next = upto;
                if (rec_next >= opt.record_count) running = false;  // the clip is done
            }
        }
        lot_people_screen = ui.current_name();  // the lot people roll a browser when the lot comes up again
        SDL_RenderPresent(ren);
        if (++frames_drawn == 60) loop_start_ns = SDL_GetTicksNS();  // speed is measured after start-up
        if (last) running = false;
        if (settings.fps_cap > 0) {  // frame cap: wait out the rest of this frame's time
            const Uint64 frame_ns = 1000000000ull / Uint64(settings.fps_cap);
            Uint64 t = SDL_GetTicksNS();
            if (next_frame_ns == 0) next_frame_ns = t;
            next_frame_ns += frame_ns;
            if (next_frame_ns > t) SDL_DelayPrecise(next_frame_ns - t);
            else if (t - next_frame_ns > frame_ns) next_frame_ns = t;  // slower than the cap: no waiting, and no racing to catch up
        } else {
            next_frame_ns = 0;
        }
    }

    save_mech();
    if (size_changed) save_settings();
    if (photo_view) SDL_DestroyTexture(photo_view);
    sounds.close();
    car_gpu.reset();
    scene_gpu.reset();
    paint_gpu.reset();
    bay_gpu.reset();
    stand_gpu.reset();
    lotdress_gpu.reset();
    lotrow2_gpu.reset();
    lotfar_gpu.reset();
    lotshed_gpu.reset();
    stage_gpu.reset();
    crate_gpu.reset();
    yard_draws.clear();
    yard_dress_gpu.reset();
    ty_dress_gpu.reset();
    ty_vans.clear();
    yard_tex.clear();
    salesign_gpu.reset();
    windowcards_gpu.reset();
    bidders_gpu.reset();
    staff_gpu.reset();
    hall_chairs_gpu.reset();
    if (hall_floor_tex) SDL_DestroyTexture(hall_floor_tex);
    blocks_cache.clear();
    sky_tinted.reset();
    turntable_gpu.reset();
    lot_extra.clear();   // GPU things must go before the renderer does
    store_draws.clear(); store_room_gpu.reset();
    lot_models.clear(); yard_draws.clear(); ty_draws.clear(); store_draws.clear(); store_draw_key.clear(); store_room_gpu.reset();
    r3d.release();
    draw.release();
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    if (double secs = double(SDL_GetTicksNS() - loop_start_ns) / 1e9; secs > 0)
        if (frames_drawn > 60) SDL_Log("%d frames in %.2f s after start-up (%.1f fps)", frames_drawn - 60, secs, double(frames_drawn - 60) / secs);
    SDL_Log("closed normally");
    gh::stop_log_file();
    SDL_Quit();
    return rc;
}
