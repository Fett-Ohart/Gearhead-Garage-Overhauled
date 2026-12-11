// The game's log file: everything SDL_Log prints also goes to userdata/gearhead.log (the last run's log is kept
// as gearhead.old.log). On Windows the program has no console, so this file is the only place to read it.
#pragma once
#include <string>

namespace gh {

bool start_log_file(const std::string& path);  // false if it can't be written (logging then stays as it was)
void stop_log_file();
const std::string& log_file_path();            // "" when no log file is open

// A problem the player has to see: a message box (plus the log). `what` should say what to do about it.
void show_problem(const std::string& what);

}  // namespace gh
