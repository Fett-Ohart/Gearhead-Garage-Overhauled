// Gearhead Garage native rebuild: program entry.
// Phase 1: a native window at any resolution on SDL3 GPU (Vulkan on Linux) showing the original screens
// from the asset pack, fitted 4:3, with working buttons laid out from the game code (data/ui/screens.json).
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "assets.h"
#include "draw2d.h"
#include "model.h"
#include "options.h"
#include "autocar.h"
#include "dialog.h"
#include "mechanic.h"
#include "signin.h"
#include "font.h"
#include "paint.h"
#include "pick.h"
#include "workshop.h"
#include "render3d.h"
#include "scene.h"
#include "settings.h"
#include "ui.h"

namespace {

void log_error(const char* what) { SDL_Log("%s failed: %s", what, SDL_GetError()); }

bool ends_with(const std::string& s, const std::string& end) {
    return s.size() >= end.size() && s.compare(s.size() - end.size(), end.size(), end) == 0;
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
class Sounds {
public:
    explicit Sounds(const gh::AssetPack& pack) : pack_(pack) {}
    ~Sounds() { close(); }
    void close() {
        if (stream_) SDL_DestroyAudioStream(stream_);
        stream_ = nullptr;
    }
    void play(const std::string& rel) {
        if (rel.empty()) return;
        auto it = cache_.find(rel);
        if (it == cache_.end()) it = cache_.emplace(rel, pack_.load_sound(rel)).first;  // failures cached too
        const auto& s = it->second;
        if (!s) return;
        SDL_AudioSpec spec{SDL_AudioFormat(s->format), s->channels, s->freq};
        if (!stream_) {
            stream_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
            if (!stream_) { SDL_Log("no sound: %s", SDL_GetError()); return; }
            SDL_ResumeAudioStreamDevice(stream_);
        } else {
            SDL_SetAudioStreamFormat(stream_, &spec, nullptr);
        }
        SDL_ClearAudioStream(stream_);
        SDL_PutAudioStreamData(stream_, s->data.data(), int(s->data.size()));
    }
private:
    const gh::AssetPack& pack_;
    SDL_AudioStream* stream_ = nullptr;
    std::map<std::string, std::optional<gh::Sound>> cache_;
};

std::vector<SDL_FPoint> parse_clicks(const std::string& s) {
    std::vector<SDL_FPoint> out;
    std::stringstream ss(s);
    std::string item;
    while (std::getline(ss, item, ';')) {
        float x = 0, y = 0;
        if (std::sscanf(item.c_str(), "%f,%f", &x, &y) == 2) out.push_back({x, y});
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
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Gearhead Garage", problem.c_str(), nullptr);
        std::fprintf(stderr, "%s\n", problem.c_str());
        return 1;
    }
    SDL_Log("asset pack %s: %zu files; player folder %s", pack.root().c_str(), pack.manifest_size(),
            userdir.empty() ? "(none)" : userdir.c_str());
    if (!opt.screen.empty() && !ui.show(opt.screen)) SDL_Log("no screen called '%s'", opt.screen.c_str());

    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO)) { log_error("SDL_Init"); return 1; }

    SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (settings.fullscreen) flags |= SDL_WINDOW_FULLSCREEN;
    SDL_Window* win = SDL_CreateWindow("Gearhead Garage", settings.width, settings.height, flags);
    if (!win) { log_error("SDL_CreateWindow"); return 1; }

    // The renderer runs on an SDL GPU device (Vulkan on Linux); phase 2 reuses that device for 3D.
    // Our 3D shaders are SPIR-V, so ask for Vulkan on every platform (Windows would otherwise pick D3D12).
    if (!SDL_GetHint(SDL_HINT_GPU_DRIVER)) SDL_SetHint(SDL_HINT_GPU_DRIVER, "vulkan");
    SDL_Renderer* ren = SDL_CreateGPURenderer(nullptr, win);
    if (!ren) {
        // No usable Vulkan driver: fall back to SDL's other renderers (OpenGL, then software).
        log_error("SDL_CreateGPURenderer");
        ren = SDL_CreateRenderer(win, nullptr);
        if (!ren) { log_error("SDL_CreateRenderer"); return 1; }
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
    draw.set_upscaled(settings.art == "upscaled");
    Sounds sounds(pack);

    // 3D: the car shown in the 3D view windows.
    gh::Renderer3D r3d(ren);
    if (!r3d.ok()) SDL_Log("3D off: %s", r3d.error().c_str());
    std::shared_ptr<gh::GpuModel> car_gpu;
    gh::Model car;
    gh::Camera cam;
    // The 3D backdrop of the current screen, and where the car stands in it.
    gh::Scene scene;
    std::shared_ptr<gh::GpuModel> scene_gpu;
    std::string scene_name;
    gh::Mat4 car_place;
    // Puts the car in the current screen's scene (first parking slot) and points the camera at it.
    auto place_car = [&]() {
        car_place = gh::Mat4{};
        auto slots = scene_gpu ? scene.car_slots() : std::vector<const gh::SceneMarker*>{};
        gh::Vec3 c = car.center();
        if (!slots.empty()) {
            const gh::SceneMarker& s = *slots[0];
            float ground = scene.ground_height(s.center.x, s.center.z, s.max.y, s.min.y);
            car_place = gh::translate({s.center.x - c.x, ground - car.min.y, s.center.z - c.z});
        }
        cam.frame(car_place.point(c), car.radius());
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
    // All cars in the pack, for paging through them in the car lot.
    std::vector<std::string> car_list;
    for (const auto& d : pack.list("cars"))
        if (pack.exists("cars/" + d + "/" + d + ".gltf")) car_list.push_back(d);
    size_t car_index = 0;
    // Paint: each car shown gets a random colour from the game's paint chart (--paint N fixes it for checks).
    const std::vector<gh::Rgb> paint_colors = gh::load_paint_colors(pack);
    float car_paint[4] = {0, 0, 0, 0};
    int car_paint_index = 0;
    auto new_paint = [&]() {
        if (paint_colors.empty()) return;
        size_t i = opt.paint >= 0 ? size_t(opt.paint) % paint_colors.size()
                                  : gh::pick_paint(paint_colors.size(), SDL_randf());
        car_paint[0] = paint_colors[i][0]; car_paint[1] = paint_colors[i][1]; car_paint[2] = paint_colors[i][2];
        car_paint[3] = 1;
        car_paint_index = int(i);
    };
    // Workshop: taking parts off and putting them back.
    gh::Workshop shop;
    // The car's part data and which parts are fitted (a full stock car for now).
    gh::CarDef car_def;
    std::unique_ptr<gh::Auto> car_state;
    std::vector<std::string> car_hidden;
    auto refresh_hidden = [&]() { car_hidden = car_state ? car_state->hidden_nodes() : std::vector<std::string>{}; };
    // fresh: a new car (new paint, all stock parts, empty bin); false keeps them (art reload).
    auto load_car = [&](const std::string& folder, bool fresh = true) {
        std::string err;
        if (!gh::load_model(pack, "cars/" + folder + "/" + folder + ".gltf", car, err, draw.upscaled())) {
            SDL_Log("car: %s", err.c_str());
            return false;
        }
        car_gpu = r3d.upload(car);
        if (fresh || !car_state) {
            new_paint();
            std::string derr;
            car_state.reset();
            shop.bin.clear();
            shop.bin_scroll = 0;
            shop.status.clear();
            if (gh::load_cardef(pack, folder, car_def, derr)) {
                car_state = std::make_unique<gh::Auto>(car_def);
                car_state->fill_stock();
            } else {
                SDL_Log("car parts: %s", derr.c_str());
            }
        }
        refresh_hidden();
        auto it = std::find(car_list.begin(), car_list.end(), folder);
        if (it != car_list.end()) car_index = size_t(it - car_list.begin());
        place_car();
        SDL_Log("car: %s (%zu triangles)", car.name.c_str(), car.vertices.size() / 3);
        return true;
    };
    // Mechanics: the sign-in roster, the one signed in, and pop-up boxes.
    const std::vector<gh::CarInfo> car_infos = gh::list_cars(pack);
    gh::Roster roster(std::filesystem::path(userdir.empty() ? "." : userdir) / "mechanics");
    roster.load();
    gh::SignIn signin(roster);
    signin.update_buttons(ui);
    gh::Dialog dlg;
    int mech_slot = -1;
    auto mech = [&]() -> gh::Mechanic* { return mech_slot >= 0 && roster.at(mech_slot) ? &*roster.at(mech_slot) : nullptr; };
    // Copies the workshop car and parts bin back into the mechanic and writes the save.
    auto save_mech = [&]() {
        gh::Mechanic* m = mech();
        if (!m) return;
        if (gh::OwnedCar* c = m->workshop_car(); c && car_state && car_def.id == c->car_id) {
            c->parts.clear();
            for (const auto& f : car_state->fitted()) c->parts.push_back({f.id, c->car_id, f.condition, f.wiggle, f.bolted});
            c->paint = car_paint_index;
            auto& bank = m->bank(c->car_id);
            bank.bin.clear();
            for (const auto& f : shop.bin) bank.bin.push_back({f.id, c->car_id, f.condition, f.wiggle, true});
        }
        if (!roster.save(*m)) SDL_Log("save: %s", roster.error().c_str());
    };
    // Shows the skill-up message when the mechanic has just moved up a level.
    auto check_skill = [&]() {
        gh::Mechanic* m = mech();
        if (!m) return;
        if (auto msg = m->check_skill_advance()) {
            dlg = gh::Dialog::message(gh::Dialog::Style::game, "Skill Advance", *msg);
            save_mech();
        }
    };
    // Puts the mechanic's workshop car (or nothing) on the floor.
    auto show_mech_car = [&]() {
        gh::Mechanic* m = mech();
        gh::OwnedCar* c = m ? m->workshop_car() : nullptr;
        const gh::CarInfo* info = c ? gh::find_car(car_infos, c->car_id) : nullptr;
        if (!info || !r3d.ok() || !load_car(info->folder)) {
            car_gpu.reset();
            car_state.reset();
            car_hidden.clear();
            shop.bin.clear();
            return;
        }
        std::vector<gh::FittedPart> parts;
        for (const auto& p : c->parts) parts.push_back({p.id, p.condition, p.bolted, p.wiggle});
        car_state->set_fitted(parts);
        shop.bin.clear();
        for (const auto& p : m->bank(c->car_id).bin) shop.bin.push_back({p.id, p.condition, true, p.wiggle});
        if (!paint_colors.empty()) {
            car_paint_index = c->paint % int(paint_colors.size());
            const auto& col = paint_colors[size_t(car_paint_index)];
            car_paint[0] = col[0]; car_paint[1] = col[1]; car_paint[2] = col[2]; car_paint[3] = 1;
        }
        refresh_hidden();
    };
    auto sign_in = [&](int slot) {
        mech_slot = slot;
        gh::Mechanic* m = mech();
        if (!m) { mech_slot = -1; return; }
        SDL_Log("mechanic: %s signed in (%s, %s)", m->name.c_str(), gh::skill_level(m->skill).name,
                gh::format_cash(m->cash).c_str());
        show_mech_car();
        ui.show("workshop");
        set_scene(ui.current().scene);
        if (car_gpu) place_car();
        check_skill();
    };
    auto sign_out = [&]() {
        save_mech();
        mech_slot = -1;
        signin.update_buttons(ui);
    };

    if (r3d.ok()) set_scene(ui.current().scene);
    if (r3d.ok() && load_car(opt.car)) {
        cam.drag(float(opt.cam_dx), float(opt.cam_dy));
        cam.zoom(float(opt.cam_wheel));
    }

    SDL_HideCursor();
    SDL_FPoint mouse{320, 240};
    bool fixed_pointer = opt.pointer_x >= 0;
    if (fixed_pointer) mouse = SDL_FPoint{opt.pointer_x, opt.pointer_y};
    std::vector<SDL_FPoint> clicks = parse_clicks(opt.clicks);
    size_t next_click = 0;

    bool running = true;
    bool show_photo_model = false;  // "Model in Photo" in the workshop
    bool turning = false;  // right mouse button held down in a 3D view
    bool size_changed = false;
    bool cursor_shown = false;
    int rc = 0;
    auto in_view3d = [&](SDL_FPoint p) {
        const SDL_Rect& v = ui.current().view3d;
        return car_gpu && v.w > 0 && p.x >= v.x && p.y >= v.y && p.x < v.x + v.w && p.y < v.y + v.h;
    };
    gh::Fonts fonts;
    if (!fonts.load(pack)) SDL_Log("some fonts are missing");
    const gh::BitmapFont& font_std = fonts.standard;
    const gh::BitmapFont& font_tiny = fonts.tiny_white;
    const SDL_FRect bin_rect{5, 370, 380, 105};  // the black Parts Bin box of the workshop art
    auto click_3d = [&](SDL_FPoint p) {
        if (!car_state || ui.current_name() != "workshop" || !in_view3d(p)) return;
        const SDL_Rect& v = ui.current().view3d;
        float nx = (p.x - float(v.x)) / float(v.w) * 2 - 1, ny = 1 - (p.y - float(v.y)) / float(v.h) * 2;
        // Nearest drawn part under the pointer.
        int hit = gh::pick_part(car, car_place, cam, float(v.w) / float(v.h), nx, ny, [&](const gh::DrawPart& dp) {
            if (dp.photo_model && !show_photo_model) return false;
            return std::find(car_hidden.begin(), car_hidden.end(), dp.node) == car_hidden.end();
        });
        if (hit < 0) return;
        const std::string& node = car.parts[size_t(hit)].node;
        for (const auto& pd : car_def.parts)
            if (pd.mesh == node && car_state->is_fitted(pd.id)) {
                if (shop.click_part(*car_state, pd.id)) save_mech();
                refresh_hidden();
                SDL_Log("workshop: %s", shop.status.c_str());
                return;
            }
    };
    auto click_bin = [&](SDL_FPoint p) {
        if (!car_state || ui.current_name() != "workshop") return;
        if (p.x < bin_rect.x || p.y < bin_rect.y || p.x >= bin_rect.x + bin_rect.w || p.y >= bin_rect.y + bin_rect.h) return;
        int row = int((p.y - bin_rect.y - 4) / 17);
        if (shop.click_bin(*car_state, row)) { refresh_hidden(); save_mech(); }
        SDL_Log("workshop: %s", shop.status.c_str());
    };
    auto act = [&](const std::string& action) {
        if (action.empty()) return;
        sounds.play(ui.click_sound());
        if (signin.act(action, dlg)) return;
        if (action == "quit") {
            running = false;
        } else if (action.rfind("goto:", 0) == 0) {
            if (action == "goto:signin") sign_out();
            else save_mech();
            ui.show(action.substr(5));
            SDL_Log("screen: %s", ui.current_name().c_str());
            set_scene(ui.current().scene);
            if (car_gpu) place_car();
        } else if (action == "view_complete" || action == "view_engine" || action == "view_body" ||
                   action == "view_running_gear") {
            shop.tab = action == "view_engine" ? 1 : action == "view_body" ? 2 : action == "view_running_gear" ? 3 : 0;
            shop.status.clear();
        } else if (action == "bin_up" || action == "bin_down") {
            shop.scroll(action == "bin_up" ? -1 : 1);
        } else if (action == "model_in_photo") {
            show_photo_model = !show_photo_model;
        } else if ((action == "next_car" || action == "prev_car") && r3d.ok() && !car_list.empty()) {
            size_t n = car_list.size();
            for (size_t tries = 0; tries < n; ++tries) {  // skip any car that fails to load
                car_index = action == "next_car" ? (car_index + 1) % n : (car_index + n - 1) % n;
                if (load_car(car_list[car_index])) break;
            }
        } else {
            SDL_Log("button '%s' (not built yet)", action.c_str());
        }
    };

    // A finished pop-up box: act on its answer.
    auto dialog_answer = [&](const std::string& button) {
        if (button.empty()) return;
        sounds.play(ui.click_sound());
        std::string purpose = dlg.purpose();
        int slot = signin.answer(dlg, button);
        signin.update_buttons(ui);
        if (slot >= 0) sign_in(slot);
        (void)purpose;
    };
    auto press = [&](SDL_FPoint p) {
        if (dlg.open()) dlg.mouse_down(p.x, p.y);
        else ui.mouse_down(p.x, p.y);
    };
    auto release = [&](SDL_FPoint p) {
        if (dlg.open()) { dialog_answer(dlg.mouse_up(p.x, p.y)); return; }
        std::string a = ui.mouse_up(p.x, p.y);
        if (a.empty()) {
            click_3d(p);
            click_bin(p);
            if (ui.current_name() == "signin") {
                int r = signin.row_at(p.x, p.y);
                if (r >= 0) { sounds.play(ui.click_sound()); sign_in(r); }
            }
        }
        act(a);
    };
    bool text_on = false;
    std::string scripted_text = opt.type;
    Uint64 last_tick = SDL_GetTicks(), time_ms = 0;

    for (int n = 0; running; ++n) {
        // Typing only while a box asks for it.
        bool want_text = dlg.open() && dlg.purpose().rfind("new:", 0) == 0;
        if (want_text != text_on) {
            text_on = want_text;
            text_on ? SDL_StartTextInput(win) : SDL_StopTextInput(win);
        }
        // Time on the job: the mechanic's total and the workshop car's repair time, in whole seconds.
        Uint64 now = SDL_GetTicks();
        if (gh::Mechanic* m = mech()) {
            time_ms += now - last_tick;
            while (time_ms >= 1000) {
                time_ms -= 1000;
                ++m->work_time;
                if (gh::OwnedCar* c = m->workshop_car(); c && ui.current_name() == "workshop") ++c->repair_time;
            }
        }
        last_tick = now;
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            switch (ev.type) {
                case SDL_EVENT_QUIT: running = false; break;
                case SDL_EVENT_MOUSE_MOTION:
                    if (!fixed_pointer) mouse = draw.window_to_view(ev.motion.x, ev.motion.y);
                    ui.mouse_move(mouse.x, mouse.y);
                    if (turning) cam.drag(ev.motion.xrel, ev.motion.yrel);
                    break;
                case SDL_EVENT_MOUSE_WHEEL: {
                    SDL_FPoint p = draw.window_to_view(ev.wheel.mouse_x, ev.wheel.mouse_y);
                    if (in_view3d(p)) cam.zoom(ev.wheel.y);
                    break;
                }
                case SDL_EVENT_MOUSE_BUTTON_DOWN:
                    if (ev.button.button == SDL_BUTTON_LEFT) {
                        press(draw.window_to_view(ev.button.x, ev.button.y));
                    } else if (ev.button.button == SDL_BUTTON_RIGHT) {
                        turning = in_view3d(draw.window_to_view(ev.button.x, ev.button.y));
                    }
                    break;
                case SDL_EVENT_MOUSE_BUTTON_UP:
                    if (ev.button.button == SDL_BUTTON_LEFT) {
                        release(draw.window_to_view(ev.button.x, ev.button.y));
                    } else if (ev.button.button == SDL_BUTTON_RIGHT) {
                        turning = false;
                    }
                    break;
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
                    if (dlg.open()) dlg.type(ev.text.text);
                    break;
                case SDL_EVENT_KEY_DOWN: {
                    if (dlg.open() && ev.key.key != SDLK_F11) {
                        dialog_answer(dlg.key(ev.key.key));
                        break;
                    }
                    const char* scale = nullptr;
                    switch (ev.key.key) {
                        case SDLK_ESCAPE: running = false; break;
                        case SDLK_F1: scale = "sharp"; break;
                        case SDLK_F2: scale = "smooth"; break;
                        case SDLK_F3: scale = "pixel"; break;
                        case SDLK_F4: {  // upscaled or original art
                            settings.art = settings.art == "upscaled" ? "original" : "upscaled";
                            draw.set_upscaled(settings.art == "upscaled");
                            if (r3d.ok()) {
                                std::string s = scene_name;
                                scene_name = "-";
                                set_scene(s);
                                if (!car_list.empty()) load_car(car_list[car_index], false);
                            }
                            save_settings();
                            SDL_Log("art: %s", settings.art.c_str());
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
        if (!scripted_text.empty() && dlg.open() && text_on) {  // scripted typing (--type), then Enter
            dlg.type(scripted_text);
            scripted_text.clear();
            dialog_answer(dlg.key(SDLK_RETURN));
        } else if (next_click < clicks.size()) {  // scripted clicks for checks without a mouse
            SDL_FPoint c = clicks[next_click++];
            press(c);
            release(c);
        }

        draw.begin_frame();
        ui.draw(draw);
        const SDL_Rect& v3 = ui.current().view3d;
        if (v3.w > 0 && car_gpu) {
            // Draw at the real pixel size of the view window, then place it in 640x480 coordinates.
            int ow = 0, oh = 0;
            SDL_GetCurrentRenderOutputSize(ren, &ow, &oh);
            float scale = std::min(ow / 640.0f, oh / 480.0f);
            const float bg[4] = {0.30f, 0.29f, 0.30f, 1};
            std::vector<gh::Renderer3D::Item> items(1);
            items[0].model = car_gpu;
            items[0].transform = car_place;
            items[0].show_photo_model = show_photo_model;
            std::copy(std::begin(car_paint), std::end(car_paint), std::begin(items[0].paint));
            if (car_state) items[0].hidden_nodes = &car_hidden;
            if (scene_gpu) {
                items.emplace_back();
                items.back().model = scene_gpu;
            }
            int tw = int(std::lround(v3.w * scale)), th = int(std::lround(v3.h * scale));
            // Sky first, like the original: stretched over the view except its bottom 10 pixels, 3D drawn on top.
            const std::string& sky_img = ui.current().sky;
            SDL_Texture* sky = (scene_gpu && !sky_img.empty()) ? draw.image(sky_img) : nullptr;
            if (SDL_Texture* t = r3d.draw(tw, th, cam, items, bg, sky, float(v3.h - 10) / float(v3.h))) {
                SDL_FRect dst{float(v3.x), float(v3.y), float(v3.w), float(v3.h)};
                SDL_RenderTexture(ren, t, nullptr, &dst);
            }
        }
        if (ui.current_name() == "workshop" && car_state) {
            // Parts bin rows, and the last message along the top of the 3D view.
            for (int r = 0; r < gh::Workshop::kBinRows; ++r) {
                std::string label = shop.bin_label(*car_state, r);
                if (!label.empty())
                    font_std.draw(draw, font_std.fit(label, int(bin_rect.w) - 12), bin_rect.x + 6, bin_rect.y + 4 + float(r) * 17);
            }
            if (!shop.status.empty() && v3.w > 0)
                font_tiny.draw(draw, font_tiny.fit(shop.status, v3.w - 8), float(v3.x) + 4, float(v3.y) + 4);
        }
        if (ui.current_name() == "signin") {
            for (int r = 0; r < gh::Mechanic::kMaxSlots; ++r) {
                auto c = signin.cells(r);
                if (!c) continue;
                float y = gh::SignIn::kRowY0 + float(r) * gh::SignIn::kRowStep + 1;
                const std::string* text[5] = {&c->name, &c->skill, &c->time, &c->cars, &c->cash};
                for (int col = 0; col < 5; ++col) {
                    float l = gh::SignIn::kCols[col][0], w = gh::SignIn::kCols[col][1] - l;
                    std::string t = fonts.signin.fit(*text[col], int(w) - 6);
                    float x = col == 0 ? l + 4 : l + (w - float(fonts.signin.width(t))) / 2;  // name left, numbers centred
                    fonts.signin.draw(draw, t, x, y);
                }
            }
        }
        if (ui.current_name() == "workshop") {
            if (gh::Mechanic* m = mech()) {
                font_std.draw(draw, font_std.fit(m->name, 140), 392, 7);
                std::string cash = gh::format_cash(m->cash);
                cash.erase(std::remove(cash.begin(), cash.end(), ','), cash.end());
                fonts.cash.draw(draw, cash, 628 - float(fonts.cash.width(cash)), 58);
            }
        }
        dlg.draw(draw, fonts);
        // The game's own pointer inside the 640x480 view; the system pointer over the side bars.
        bool in_view = mouse.x >= 0 && mouse.y >= 0 && mouse.x < gh::Draw2D::kWidth && mouse.y < gh::Draw2D::kHeight;
        if (in_view) draw.draw("gfx/Gfx24/pointers/glove.png", mouse.x, mouse.y, true);
        if (in_view == cursor_shown) {
            cursor_shown = !in_view;
            cursor_shown ? SDL_ShowCursor() : SDL_HideCursor();
        }

        bool last = opt.frames && n + 1 >= opt.frames;
        if (last && !opt.screenshot.empty()) rc = save_screenshot(ren, opt.screenshot) ? 0 : 1;
        SDL_RenderPresent(ren);
        if (last) running = false;
    }

    save_mech();
    if (size_changed) save_settings();
    sounds.close();
    car_gpu.reset();
    scene_gpu.reset();
    r3d.release();
    draw.release();
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return rc;
}
