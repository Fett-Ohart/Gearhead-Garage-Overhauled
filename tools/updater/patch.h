// Gearhead Garage: Overhauled updater: patch file format and the apply / undo engine (no UI here).
//
// A patch is a "payload" appended to the end of a carrier file (the Windows updater .exe, the Linux .sh, or a bare
// .ghpatch file). The last 32 bytes of the carrier are the trailer:
//   "GHPATCH1" | u64 payload offset | u64 payload size | "GHPEND\0\0"        (little endian)
// The payload starts with u32 manifest length + manifest JSON, then the blobs. Each blob is one file, raw deflate
// (zlib, no header) or stored; blob offsets count from the end of the manifest.
// See tools/updater/README.md for the manifest fields.
#pragma once
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace ghp {

namespace fs = std::filesystem;

std::string sha256_hex(const void* data, size_t n);
bool sha256_file(const fs::path& p, std::string& out);
fs::path u8(const std::string& s);       // UTF-8 string -> path
extern fs::path self_exe;               // the running updater (Windows: may be replaced by moving it aside first)
std::string u8s(const fs::path& p);     // path -> UTF-8 string

struct Blob {
    uint64_t off = 0, csize = 0, size = 0;
    bool deflate = true;
    std::string sha;  // sha256 of the unpacked bytes
};

struct FileOp {
    std::string path;      // relative, '/' separated
    std::string old_sha;   // what 1.0 had ("" = file is new in this version)
    Blob blob;
    bool exec = false;     // chmod +x on Linux
};

struct DelOp {
    std::string path, old_sha;
};

struct Manifest {
    std::string game = "Gearhead Garage: Overhauled";
    std::vector<std::string> from;  // versions this patch applies to
    std::string to;                 // version after the patch
    std::string title;              // window title / heading
    std::string notes;              // patch notes, light markup ("# heading", "- bullet")
    std::string date;
    bool cumulative = false;        // notes already list every update since the last major version, newest first
    std::string stamp = "VERSION.txt";
    std::string stamp_text;          // the whole new VERSION.txt
    std::vector<FileOp> files;
    std::vector<DelOp> deletes;
    std::map<std::string, Blob> ui;  // updater look: skin.json, art, fonts, music
    std::string online_repo;         // set on the Update.exe / Update.sh in the game folder: check GitHub for patches
    uint64_t total_bytes = 0;
};

struct Payload {
    std::string carrier;     // file holding the payload
    uint64_t base = 0, size = 0, body = 0;  // body = where blob offsets count from (after the manifest)
    Manifest m;
    bool read_blob(const Blob& b, std::string& out, std::string& err) const;
};

bool open_payload(const std::string& carrier, Payload& p, std::string& err);

// Version stamp in a game folder: a "version 1.0" / "version=1.0" line, or the first "N.N" token. "" if none.
std::string read_stamp(const fs::path& game, const std::string& stamp_name);
// Look for the game folder near `start`: start itself, its parent, and its sub folders (one level).
std::vector<fs::path> find_game_dirs(const fs::path& start, const std::string& stamp_name);

struct Progress {
    std::atomic<double> frac{0};
    std::atomic<int> done_files{0}, total_files{0};
    std::string current;     // guarded loosely; UI only reads it for display
};

enum class Result { Ok, AlreadyUpToDate, WrongVersion, NoGame, Failed, RolledBack };

struct Report {
    Result r = Result::Failed;
    std::string msg;                 // one line for the window
    std::vector<std::string> log;    // full log, also written to <game>/backups/.../update.log
    int replaced_changed = 0;        // files that did not match 1.0 (modded) but were replaced anyway
};

// Apply the patch to `game`. Backs up every file it replaces into <game>/backups/<from>-to-<to>/ first, writes new
// files through a temp name + rename, writes the version stamp last. Any failure restores the backup.
// Test hook: env GHP_TEST_FAIL_AT=<path> makes writing that file fail.
Report apply(const Payload& p, const fs::path& game, Progress& prog);
// Put the folder back the way it was before this patch (needs its backup folder).
Report undo(const Payload& p, const fs::path& game, Progress& prog);
bool can_undo(const Payload& p, const fs::path& game);
fs::path backup_dir(const Payload& p, const fs::path& game, const std::string& from);

}  // namespace ghp
