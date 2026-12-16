// Picture sheets of the Enhanced 3D people (src/people.h), drawn with the game's own 3D renderer, for checking how
// they look without starting the game. Usage: gh_people_sheet <out.png> [crowd|staff|poses|lot] [first seed]
//   crowd: 12 crowd people, front and back; staff: the two auctioneers in their gestures; poses: seated, walking,
//   pointing; lot: standing people at car-lot size.
#include <SDL3/SDL.h>

#include <cmath>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

#include "camera.h"
#include "people.h"
#include "render3d.h"

namespace {

struct Cell {
    gh::PersonLook look;
    gh::PersonPose pose;
    gh::PersonProps props;
    float yaw = 0;  // camera yaw for this cell
    std::vector<std::string> hide;
};

}  // namespace

int felt_demo_main(int argc, char** argv);  // tools/felt_demo.cpp

int main(int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "felt") return felt_demo_main(argc - 1, argv + 1);
    if (argc < 2) { std::fprintf(stderr, "usage: %s out.png [crowd|staff|poses] [seed]\n", argv[0]); return 2; }
    const std::string out = argv[1], mode = argc > 2 ? argv[2] : "crowd";
    const uint32_t seed0 = argc > 3 ? uint32_t(std::atoi(argv[3])) : 1;
    if (!SDL_Init(SDL_INIT_VIDEO)) { std::fprintf(stderr, "SDL_Init: %s\n", SDL_GetError()); return 1; }
    SDL_Window* win = SDL_CreateWindow("people", 64, 64, SDL_WINDOW_HIDDEN);
    SDL_Renderer* ren = win ? SDL_CreateGPURenderer(nullptr, win) : nullptr;
    if (!ren) { std::fprintf(stderr, "renderer: %s\n", SDL_GetError()); return 1; }
    int code = 0;
    {
        gh::Renderer3D r3d(ren);
        if (!r3d.ok()) { std::fprintf(stderr, "3D: %s\n", r3d.error().c_str()); return 1; }
        std::vector<Cell> cells;
        int cols = 6;
        bool bust = false;
        const float kFront = -1.5708f, kBack = 1.5708f, kSide = 0.35f;
        if (mode == "crowd") {
            for (int k = 0; k < 12; ++k) {
                Cell c;
                c.look = gh::person_look(seed0 + uint32_t(k));
                c.pose = gh::pose_standing(0, uint32_t(k));
                c.yaw = (k / 6) % 2 ? kBack : kFront + 0.3f;
                cells.push_back(c);
            }
            for (int k = 0; k < 6; ++k) {  // and the backs of the first six, as the hall sees them
                Cell c = cells[size_t(k)];
                c.yaw = kBack - 0.25f;
                cells.push_back(c);
            }
        } else if (mode == "staff") {
            cols = 5;
            for (int w = 0; w < 2; ++w) {
                const gh::PersonLook look = gh::auctioneer_look(w == 1);
                gh::AuctionStaff st;
                for (int k = 0; k < 5; ++k) {
                    Cell c;
                    c.look = look;
                    c.props.gavel = w == 0;
                    c.yaw = kFront + 0.25f;
                    gh::AuctionStaff s = st;
                    s.talking = true;
                    if (k == 1) { s.bid(0.6f, 0.6f); s.tick(0.6f); }
                    if (k == 2) { s.bid(-0.7f, -0.7f); s.tick(0.6f); }
                    if (k == 3) { s.car(-1.2f, 1.2f); s.tick(1.1f); }
                    if (k == 4) { s.call(gh::AuctionStaff::Call::twice); for (int i = 0; i < 30; ++i) s.tick(0.05f); }
                    if (k == 0) s.tick(0.3f);
                    c.pose = w == 0 ? s.podium_pose() : s.ring_pose();
                    cells.push_back(c);
                }
            }
        } else if (mode == "poses") {
            cols = 6;
            for (int k = 0; k < 6; ++k) {
                Cell c;
                c.look = gh::person_look(seed0 + uint32_t(k) * 3);
                c.yaw = kSide;
                if (k == 0) c.pose = gh::pose_seated(c.look, 44);
                if (k == 1) { c.pose = gh::crowd_pose(c.look, 44, 1, 3, 0.8f, 0); c.props.paddle = 147; c.yaw = kBack - 0.3f; }
                if (k >= 2 && k <= 4) c.pose = gh::pose_walking(float(k - 2) / 4.0f);
                if (k == 5) { c.pose = gh::crowd_pose(c.look, 44, 1, 3, 0.8f, 0); c.props.paddle = 312; c.yaw = kFront + 0.4f; }
                cells.push_back(c);
            }
        } else if (mode == "busts") {  // head-and-shoulders of named people: argv[3] = people.json, argv[4] = id,id,...
            cols = 6; bust = true;
            nlohmann::json all = nlohmann::json::parse(std::ifstream(argv[3]));
            std::string ids = argv[4];
            size_t at = 0;
            while (at <= ids.size()) {
                size_t e = ids.find(',', at); if (e == std::string::npos) e = ids.size();
                const std::string id = ids.substr(at, e - at); at = e + 1;
                for (const auto& j : all) if (j.value("id", "") == id) {
                    Cell c; c.look = gh::person_look_from_json(j); c.pose = gh::pose_standing(0, 1); c.yaw = kFront + 0.22f;
                    cells.push_back(c);
                }
            }
        } else {
            cols = 6;
            for (int k = 0; k < 6; ++k) {
                Cell c;
                c.look = gh::person_look(seed0 + uint32_t(k) * 7);
                c.pose = gh::pose_standing(1.0f, uint32_t(k));
                c.yaw = kFront + 0.7f;
                cells.push_back(c);
            }
        }
        const int cw = bust ? 400 : 300, ch = bust ? 400 : 520;
        const int rows = int((cells.size() + size_t(cols) - 1) / size_t(cols));
        SDL_Surface* sheet = SDL_CreateSurface(cw * cols, ch * rows, SDL_PIXELFORMAT_RGBA32);
        SDL_Texture* cell = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, cw, ch);
        const float bg[4] = {0.42f, 0.40f, 0.37f, 1};
        for (size_t i = 0; i < cells.size(); ++i) {
            Cell& c = cells[i];
            gh::Model m = gh::make_person(c.look, "p", c.props);
            auto gpu = r3d.upload(m);
            std::map<std::string, gh::Mat4> xf;
            gh::person_pose_nodes(c.look, "p", c.pose, xf);
            std::vector<gh::Renderer3D::Item> items(1);
            items[0].model = gpu;
            items[0].node_xf = &xf;
            gh::Camera cam;
            cam.yaw = c.yaw;
            cam.pitch = 0.12f;
            cam.distance = 520;
            cam.fov_y = 0.42f;
            cam.target = {0, 92, 0};
            if (bust) {
                const float h = gh::person_height(c.look) * 0.75f;  // kPersonScale
                cam.pitch = 0.05f; cam.distance = 230; cam.fov_y = 0.40f; const char* by = getenv("GH_BUST_Y"); const char* bd = getenv("GH_BUST_D"); cam.target = {0, h * (by ? float(atof(by)) : 0.86f), 0}; if (bd) cam.distance = float(atof(bd)); std::printf("h=%g\n", h);
            }
            if (SDL_Texture* t = r3d.draw(cw, ch, cam, items, bg)) {
                SDL_SetRenderTarget(ren, cell);
                SDL_RenderTexture(ren, t, nullptr, nullptr);
                if (SDL_Surface* px = SDL_RenderReadPixels(ren, nullptr)) {
                    SDL_Rect dst{int(i) % cols * cw, int(i) / cols * ch, cw, ch};
                    SDL_BlitSurface(px, nullptr, sheet, &dst);
                    SDL_DestroySurface(px);
                }
                SDL_SetRenderTarget(ren, nullptr);
            }
        }
        if (!SDL_SavePNG(sheet, out.c_str())) { std::fprintf(stderr, "save: %s\n", SDL_GetError()); code = 1; }
        SDL_DestroySurface(sheet);
        SDL_DestroyTexture(cell);
        r3d.release();
    }
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return code;
}
