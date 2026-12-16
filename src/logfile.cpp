#include "logfile.h"

#include <SDL3/SDL.h>

namespace gh {
namespace {

SDL_IOStream* g_log = nullptr;
std::string g_path;
SDL_LogOutputFunction g_prev_fn = nullptr;
void* g_prev_data = nullptr;

void SDLCALL log_out(void* userdata, int category, SDL_LogPriority priority, const char* message) {
    if (g_prev_fn) g_prev_fn(g_prev_data, category, priority, message);
    if (!g_log || !message) return;
    Uint64 ms = SDL_GetTicks();
    char stamp[32];
    SDL_snprintf(stamp, sizeof stamp, "[%5llu.%03llu] ", (unsigned long long)(ms / 1000), (unsigned long long)(ms % 1000));
    SDL_WriteIO(g_log, stamp, SDL_strlen(stamp));
    SDL_WriteIO(g_log, message, SDL_strlen(message));
    SDL_WriteIO(g_log, "\n", 1);
    SDL_FlushIO(g_log);
    (void)userdata;
}

}  // namespace

bool start_log_file(const std::string& path) {
    stop_log_file();
    std::string old = path;
    if (old.size() > 4 && old.compare(old.size() - 4, 4, ".log") == 0) old.insert(old.size() - 4, ".old");
    else old += ".old";
    SDL_RemovePath(old.c_str());
    SDL_RenamePath(path.c_str(), old.c_str());  // fine if there was none
    g_log = SDL_IOFromFile(path.c_str(), "wb");
    if (!g_log) return false;
    g_path = path;
    SDL_GetLogOutputFunction(&g_prev_fn, &g_prev_data);
    SDL_SetLogOutputFunction(log_out, nullptr);
    return true;
}

void stop_log_file() {
    if (!g_log) return;
    SDL_SetLogOutputFunction(g_prev_fn, g_prev_data);
    SDL_CloseIO(g_log);
    g_log = nullptr;
    g_path.clear();
}

const std::string& log_file_path() { return g_path; }

void show_problem(const std::string& what) {
    SDL_Log("problem: %s", what.c_str());
    std::string text = what;
    if (!g_path.empty()) text += "\n\nDetails are in " + g_path;
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Gearhead Garage: Overhauled", text.c_str(), nullptr);
}

}  // namespace gh
