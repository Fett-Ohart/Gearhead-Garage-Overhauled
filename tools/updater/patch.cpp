#include "patch.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <nlohmann/json.hpp>
#include <set>
#include <chrono>
#include <thread>

extern "C" char* stbi_zlib_decode_noheader_malloc(const char* buffer, int len, int* outlen);
extern "C" void stbi_image_free(void* p);

namespace ghp {

// ---------------------------------------------------------------- sha256 (FIPS 180-4, small and plain)
namespace {
struct Sha {
    uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    uint8_t buf[64];
    uint64_t len = 0;
    size_t used = 0;
    static uint32_t ror(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }
    void block(const uint8_t* p) {
        static const uint32_t k[64] = {
            0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01,
            0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc,
            0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147,
            0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
            0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08,
            0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208,
            0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
        uint32_t w[64];
        for (int i = 0; i < 16; i++) w[i] = (uint32_t)p[i * 4] << 24 | (uint32_t)p[i * 4 + 1] << 16 | (uint32_t)p[i * 4 + 2] << 8 | p[i * 4 + 3];
        for (int i = 16; i < 64; i++) {
            uint32_t s0 = ror(w[i - 15], 7) ^ ror(w[i - 15], 18) ^ (w[i - 15] >> 3);
            uint32_t s1 = ror(w[i - 2], 17) ^ ror(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
        for (int i = 0; i < 64; i++) {
            uint32_t t1 = hh + (ror(e, 6) ^ ror(e, 11) ^ ror(e, 25)) + ((e & f) ^ (~e & g)) + k[i] + w[i];
            uint32_t t2 = (ror(a, 2) ^ ror(a, 13) ^ ror(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
            hh = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
    }
    void add(const void* data, size_t n) {
        const uint8_t* p = (const uint8_t*)data;
        len += n;
        while (n) {
            size_t k = std::min(n, 64 - used);
            memcpy(buf + used, p, k);
            used += k; p += k; n -= k;
            if (used == 64) { block(buf); used = 0; }
        }
    }
    std::string hex() {
        uint64_t bits = len * 8;
        uint8_t pad = 0x80, z = 0;
        add(&pad, 1);
        while (used != 56) add(&z, 1);
        uint8_t l[8];
        for (int i = 0; i < 8; i++) l[i] = (uint8_t)(bits >> (56 - 8 * i));
        add(l, 8);
        char out[65];
        for (int i = 0; i < 8; i++) snprintf(out + i * 8, 9, "%08x", h[i]);
        return std::string(out, 64);
    }
};
}  // namespace

std::string sha256_hex(const void* data, size_t n) {
    Sha s;
    s.add(data, n);
    return s.hex();
}

bool sha256_file(const fs::path& p, std::string& out) {
    std::ifstream f(p, std::ios::binary);
    if (!f) return false;
    Sha s;
    std::vector<char> b(1 << 16);
    while (f) {
        f.read(b.data(), (std::streamsize)b.size());
        s.add(b.data(), (size_t)f.gcount());
    }
    out = s.hex();
    return true;
}

fs::path self_exe;

fs::path u8(const std::string& s) { return fs::path(std::u8string(s.begin(), s.end())); }
std::string u8s(const fs::path& p) {
    auto x = p.u8string();
    return std::string(x.begin(), x.end());
}

// ---------------------------------------------------------------- reading the payload
static uint64_t le64(const unsigned char* p) {
    uint64_t v = 0;
    for (int i = 7; i >= 0; i--) v = v << 8 | p[i];
    return v;
}

static Blob blob_from(const nlohmann::json& j) {
    Blob b;
    b.off = j.value("off", (uint64_t)0);
    b.csize = j.value("csize", (uint64_t)0);
    b.size = j.value("size", (uint64_t)0);
    b.deflate = j.value("deflate", true);
    b.sha = j.value("sha", std::string());
    return b;
}

static bool safe_rel(const std::string& p) {
    if (p.empty() || p[0] == '/' || p[0] == '\\' || p.find(':') != std::string::npos) return false;
    size_t i = 0;
    while (i <= p.size()) {
        size_t j = p.find_first_of("/\\", i);
        if (j == std::string::npos) j = p.size();
        std::string part = p.substr(i, j - i);
        if (part.empty() || part == "..") return false;
        i = j + 1;
    }
    return true;
}

bool open_payload(const std::string& carrier, Payload& p, std::string& err) {
    std::ifstream f(u8(carrier), std::ios::binary | std::ios::ate);
    if (!f) { err = "Can't open " + carrier; return false; }
    uint64_t n = (uint64_t)f.tellg();
    if (n < 32) { err = "No update inside this file."; return false; }
    unsigned char t[32];
    f.seekg((std::streamoff)(n - 32));
    f.read((char*)t, 32);
    if (memcmp(t, "GHPATCH1", 8) != 0 || memcmp(t + 24, "GHPEND", 6) != 0) { err = "No update inside this file."; return false; }
    p.carrier = carrier;
    p.base = le64(t + 8);
    p.size = le64(t + 16);
    if (p.base + p.size + 32 > n || p.size < 4) { err = "The update file is cut short (download it again)."; return false; }
    unsigned char l4[4];
    f.seekg((std::streamoff)p.base);
    f.read((char*)l4, 4);
    uint32_t jl = l4[0] | l4[1] << 8 | l4[2] << 16 | (uint32_t)l4[3] << 24;
    if (jl + 4ull > p.size) { err = "The update file is damaged."; return false; }
    p.body = p.base + 4 + jl;
    uint64_t body_size = p.size - 4 - jl;
    std::string js(jl, '\0');
    f.read(js.data(), jl);
    nlohmann::json j = nlohmann::json::parse(js, nullptr, false);
    if (j.is_discarded() || j.value("format", 0) != 1) { err = "This update needs a newer updater."; return false; }
    Manifest& m = p.m;
    m.game = j.value("game", m.game);
    m.from = j.value("from", std::vector<std::string>{});
    m.to = j.value("to", std::string());
    m.title = j.value("title", m.game + " " + m.to);
    m.notes = j.value("notes", std::string());
    m.date = j.value("date", std::string());
    m.cumulative = j.value("cumulative", false);
    m.stamp = j.value("stamp", m.stamp);
    m.stamp_text = j.value("stamp_text", std::string());
    if (j.contains("online") && j["online"].is_object()) m.online_repo = j["online"].value("repo", std::string());
    if (!safe_rel(m.stamp)) { err = "The update file is damaged."; return false; }
    for (auto& e : j.value("files", nlohmann::json::array())) {
        FileOp o;
        o.path = e.value("path", std::string());
        o.old_sha = e.value("old", std::string());
        o.exec = e.value("exec", false);
        o.blob = blob_from(e);
        if (!safe_rel(o.path) || o.blob.off + o.blob.csize > body_size) { err = "The update file is damaged."; return false; }
        m.total_bytes += o.blob.size;
        m.files.push_back(o);
    }
    for (auto& e : j.value("deletes", nlohmann::json::array())) {
        DelOp d{e.value("path", std::string()), e.value("old", std::string())};
        if (!safe_rel(d.path)) { err = "The update file is damaged."; return false; }
        m.deletes.push_back(d);
    }
    const nlohmann::json ui = j.value("ui", nlohmann::json::object());
    for (auto& [k, v] : ui.items()) {
        m.ui[k] = blob_from(v);
        if (m.ui[k].off + m.ui[k].csize > body_size) { err = "The update file is damaged."; return false; }
    }
    return true;
}

bool Payload::read_blob(const Blob& b, std::string& out, std::string& err) const {
    std::ifstream f(u8(carrier), std::ios::binary);
    std::string c(b.csize, '\0');
    f.seekg((std::streamoff)(body + b.off));
    f.read(c.data(), (std::streamsize)b.csize);
    if ((uint64_t)f.gcount() != b.csize) { err = "The update file is cut short (download it again)."; return false; }
    if (b.deflate) {
        int ol = 0;
        char* d = stbi_zlib_decode_noheader_malloc(c.data(), (int)c.size(), &ol);
        if (!d) { err = "The update file is damaged."; return false; }
        out.assign(d, (size_t)ol);
        stbi_image_free(d);
    } else {
        out = std::move(c);
    }
    if (out.size() != b.size || (!b.sha.empty() && sha256_hex(out.data(), out.size()) != b.sha)) {
        err = "The update file is damaged (download it again).";
        return false;
    }
    return true;
}

// ---------------------------------------------------------------- version stamp, finding the game
std::string read_stamp(const fs::path& game, const std::string& stamp_name) {
    std::ifstream f(game / u8(stamp_name));
    if (!f) return "";
    std::string line, first;
    while (std::getline(f, line)) {
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
        if (line.rfind("version=", 0) == 0) return line.substr(8);
        if (line.rfind("version ", 0) == 0) { std::string v = line.substr(8); v.erase(0, v.find_first_not_of(' ')); return v; }
        if (line.rfind("Version:", 0) == 0) { std::string v = line.substr(8); v.erase(0, v.find_first_not_of(' ')); return v; }
        if (first.empty()) {
            // first token that looks like 1.0 / 1.0.2
            for (size_t i = 0; i < line.size(); i++)
                if (isdigit((unsigned char)line[i]) && (i == 0 || line[i - 1] == ' ' || line[i - 1] == 'v')) {
                    size_t j = i;
                    while (j < line.size() && (isdigit((unsigned char)line[j]) || line[j] == '.')) j++;
                    std::string tok = line.substr(i, j - i);
                    if (tok.find('.') != std::string::npos) { first = tok; break; }
                }
        }
    }
    return first;
}

std::vector<fs::path> find_game_dirs(const fs::path& start, const std::string& stamp_name) {
    std::vector<fs::path> out;
    std::error_code ec;
    auto try_dir = [&](const fs::path& d) {
        if (fs::is_regular_file(d / u8(stamp_name), ec)) {
            for (auto& o : out) if (fs::equivalent(o, d, ec)) return;
            out.push_back(d);
        }
    };
    try_dir(start);
    if (start.has_parent_path()) try_dir(start.parent_path());
    for (auto it = fs::directory_iterator(start, ec); !ec && it != fs::directory_iterator(); it.increment(ec))
        if (it->is_directory(ec)) try_dir(it->path());
    return out;
}

// ---------------------------------------------------------------- apply / undo
fs::path backup_dir(const Payload& p, const fs::path& game, const std::string& from) {
    return game / "backups" / u8("update-" + from + "-to-" + p.m.to);
}

static bool write_file(const fs::path& dst, const std::string& data, bool exec, std::string& err) {
    std::error_code ec;
    fs::create_directories(dst.parent_path(), ec);
    fs::path tmp = dst;
    tmp += ".ghp-new";
    {
        std::ofstream o(tmp, std::ios::binary | std::ios::trunc);
        if (!o) { err = "Can't write " + u8s(dst) + " (is the game still running, or the folder read-only?)"; return false; }
        o.write(data.data(), (std::streamsize)data.size());
        o.flush();
        if (!o) { err = "Disk full? Couldn't write " + u8s(dst); fs::remove(tmp, ec); return false; }
    }
    {   // the file it replaces keeps its permissions (a program stays runnable even when the patch lost its run bit)
        std::error_code pe;
        const fs::perms had = fs::status(dst, pe).permissions();
        if (!pe && had != fs::perms::unknown) fs::permissions(tmp, had, fs::perm_options::replace, ec);
    }
    if (exec) fs::permissions(tmp, fs::perms::owner_exec | fs::perms::group_exec | fs::perms::others_exec, fs::perm_options::add, ec);
    fs::rename(tmp, dst, ec);
    for (int tries = 0; ec && tries < 10; ++tries) {  // Windows: a virus scan may hold the new file a moment
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        ec.clear();
        fs::rename(tmp, dst, ec);
    }
    std::error_code ec2;
    if (ec && !self_exe.empty() && fs::equivalent(dst, self_exe, ec2)) {
        // Windows won't overwrite the running Update.exe but lets it be renamed: move it aside, it's removed next start
        fs::path old = dst;
        old += ".old";
        fs::remove(old, ec2);
        fs::rename(dst, old, ec2);
        if (!ec2) fs::rename(tmp, dst, ec);
    }
    if (ec) {
        // Windows can refuse to replace a file that is open (the game is running).
        fs::remove(tmp, ec);
        err = "Can't replace " + u8s(dst) + ". Close the game and try again.";
        return false;
    }
    return true;
}

static bool copy_into(const fs::path& src, const fs::path& dst, std::string& err) {
    std::error_code ec;
    fs::create_directories(dst.parent_path(), ec);
    fs::copy_file(src, dst, fs::copy_options::overwrite_existing, ec);
    if (ec) { err = "Couldn't back up " + u8s(src) + ": " + ec.message(); return false; }
    return true;
}

namespace {
struct Undo {
    // what to do to put the folder back: restore these from the backup, remove these new files
    std::vector<std::string> restore, remove;
};
}  // namespace

static void save_undo(const fs::path& bdir, const Undo& u, const std::string& from) {
    nlohmann::json j;
    j["from"] = from;
    j["restore"] = u.restore;
    j["remove"] = u.remove;
    std::ofstream(bdir / "undo.json") << j.dump(1);
}

static void write_log(const fs::path& bdir, const std::vector<std::string>& log) {
    std::error_code ec;
    fs::create_directories(bdir, ec);
    std::ofstream o(bdir / "update.log", std::ios::app);
    for (auto& l : log) o << l << "\n";
}

static bool roll_back(const fs::path& game, const fs::path& bdir, const Undo& u, std::vector<std::string>& log) {
    std::error_code ec;
    bool ok = true;
    for (auto it = u.remove.rbegin(); it != u.remove.rend(); ++it) {
        fs::remove(game / u8(*it), ec);
        log.push_back("  removed new file " + *it);
    }
    for (auto it = u.restore.rbegin(); it != u.restore.rend(); ++it) {
        std::string e;
        fs::path src = bdir / "files" / u8(*it), dst = game / u8(*it);
        fs::create_directories(dst.parent_path(), ec);
        fs::copy_file(src, dst, fs::copy_options::overwrite_existing, ec);
        if (ec) { ok = false; log.push_back("  COULD NOT RESTORE " + *it + ": " + ec.message()); }
        else log.push_back("  restored " + *it);
    }
    return ok;
}

Report apply(const Payload& p, const fs::path& game, Progress& prog) {
    Report r;
    const Manifest& m = p.m;
    std::string have = read_stamp(game, m.stamp);
    r.log.push_back("Update " + m.to + " for " + m.game + " in " + u8s(game));
    if (have.empty()) { r.r = Result::NoGame; r.msg = "Can't find the game here (no " + m.stamp + ")."; return r; }
    if (have == m.to) { r.r = Result::AlreadyUpToDate; r.msg = "Already up to date (" + have + ")."; return r; }
    bool ok_from = false;
    for (auto& f : m.from) ok_from |= (f == have);
    if (!ok_from) {
        std::string list;
        for (auto& f : m.from) list += (list.empty() ? "" : ", ") + f;
        r.r = Result::WrongVersion;
        r.msg = "This update is for version " + list + "; this game is " + have + ".";
        return r;
    }
    const char* fail_env = getenv("GHP_TEST_FAIL_AT");  // test hook: pretend writing this file fails
    fs::path bdir = backup_dir(p, game, have);
    std::error_code ec;
    // A finished earlier try left undo.json: its copies are stale. Without one, an earlier try was cut off (or
    // couldn't put everything back): its copies are the only old versions of files it already wrote, so they stay.
    const bool resumed = fs::exists(bdir / "files", ec) && !fs::exists(bdir / "undo.json", ec);
    if (!resumed) fs::remove_all(bdir / "files", ec);
    fs::create_directories(bdir / "files", ec);
    if (ec) { r.r = Result::Failed; r.msg = "Can't write in the game folder: " + ec.message(); return r; }
    Undo u;
    prog.total_files = (int)(m.files.size() + m.deletes.size() + 1);
    uint64_t done_bytes = 0;
    std::string err;
    auto fail = [&](const std::string& why) {
        r.log.push_back("FAILED: " + why);
        r.log.push_back("Putting everything back:");
        bool ok = roll_back(game, bdir, u, r.log);
        r.r = ok ? Result::RolledBack : Result::Failed;
        r.msg = ok ? why + " Nothing was changed." : why + " Some files could not be put back; see the backups folder.";
        write_log(bdir, r.log);
        if (ok) { std::error_code rec; fs::remove_all(bdir / "files", rec); }  // all put back: a later try isn't a resume
        return r;
    };
    // stamp first in the backup so a failure can always restore it
    if (!copy_into(game / u8(m.stamp), bdir / "files" / u8(m.stamp), err)) return fail(err);
    for (const FileOp& o : m.files) {
        prog.current = o.path;
        fs::path dst = game / u8(o.path);
        std::string cur;
        bool exists = fs::is_regular_file(dst, ec);
        if (exists) sha256_file(dst, cur);
        if (exists && cur == o.blob.sha) {
            r.log.push_back("  same already: " + o.path);
            if (resumed && fs::is_regular_file(bdir / "files" / u8(o.path), ec)) u.restore.push_back(o.path);  // written by the cut-off try
            else if (resumed && o.old_sha.empty()) u.remove.push_back(o.path);  // a new file the cut-off try added
        } else {
            std::string data;
            if (!p.read_blob(o.blob, data, err)) return fail(err);
            if (exists) {
                if (!o.old_sha.empty() && cur != o.old_sha) { r.replaced_changed++; r.log.push_back("  (was changed by hand/mod) " + o.path); }
                if (!(resumed && fs::is_regular_file(bdir / "files" / u8(o.path), ec)) && !copy_into(dst, bdir / "files" / u8(o.path), err))
                    return fail(err);
                u.restore.push_back(o.path);
            } else {
                u.remove.push_back(o.path);
            }
            if (fail_env && o.path == fail_env) return fail("Test failure at " + o.path + ".");
            if (!write_file(dst, data, o.exec, err)) return fail(err);
            r.log.push_back(std::string(exists ? "  updated " : "  added ") + o.path);
        }
        done_bytes += o.blob.size;
        prog.done_files++;
        prog.frac = m.total_bytes ? 0.97 * (double)done_bytes / (double)m.total_bytes : 0.5;
    }
    for (const DelOp& d : m.deletes) {
        fs::path dst = game / u8(d.path);
        if (fs::is_regular_file(dst, ec)) {
            if (!copy_into(dst, bdir / "files" / u8(d.path), err)) return fail(err);
            u.restore.push_back(d.path);
            fs::remove(dst, ec);
            if (ec) return fail("Can't remove " + d.path + ". Close the game and try again.");
            r.log.push_back("  removed " + d.path);
        } else if (resumed && fs::is_regular_file(bdir / "files" / u8(d.path), ec)) {
            u.restore.push_back(d.path);  // removed by the cut-off try: its copy is in the backup
        }
        prog.done_files++;
    }
    // version stamp last: a half-done update never claims the new version
    // the patch carries the new stamp text (same layout as the release's VERSION.txt)
    std::string stamp_txt = m.stamp_text.empty() ? m.game + "\nversion " + m.to + "\n" : m.stamp_text;
    if (fail_env && std::string(fail_env) == m.stamp) return fail("Test failure at the version stamp.");
    if (!write_file(game / u8(m.stamp), stamp_txt, false, err)) return fail(err);
    u.restore.push_back(m.stamp);
    save_undo(bdir, u, have);
    prog.done_files++;
    prog.frac = 1.0;
    r.r = Result::Ok;
    r.msg = "Updated to " + m.to + ".";
    r.log.push_back("Done: " + m.to);
    write_log(bdir, r.log);
    return r;
}

bool can_undo(const Payload& p, const fs::path& game) {
    if (read_stamp(game, p.m.stamp) != p.m.to) return false;
    for (auto& f : p.m.from) {
        std::error_code ec;
        if (fs::is_regular_file(backup_dir(p, game, f) / "undo.json", ec)) return true;
    }
    return false;
}

Report undo(const Payload& p, const fs::path& game, Progress& prog) {
    Report r;
    for (auto& f : p.m.from) {
        fs::path bdir = backup_dir(p, game, f);
        std::ifstream in(bdir / "undo.json");
        if (!in) continue;
        nlohmann::json j = nlohmann::json::parse(in, nullptr, false);
        if (j.is_discarded()) continue;
        Undo u;
        u.restore = j.value("restore", std::vector<std::string>{});
        u.remove = j.value("remove", std::vector<std::string>{});
        for (auto& s : u.restore) if (!safe_rel(s)) { r.msg = "The backup list is damaged."; return r; }
        for (auto& s : u.remove) if (!safe_rel(s)) { r.msg = "The backup list is damaged."; return r; }
        prog.total_files = (int)(u.restore.size() + u.remove.size());
        r.log.push_back("Undo update " + p.m.to + " -> " + f);
        bool ok = roll_back(game, bdir, u, r.log);
        prog.frac = 1.0;
        write_log(bdir, r.log);
        if (ok) {
            std::error_code ec;
            fs::rename(bdir / "undo.json", bdir / "undo.done.json", ec);
            fs::remove_all(bdir / "files", ec);  // undone: a later update takes fresh copies instead of resuming
            r.r = Result::Ok;
            r.msg = "Back to version " + f + ".";
        } else {
            r.r = Result::Failed;
            r.msg = "Some files could not be put back; see the backups folder.";
        }
        return r;
    }
    r.r = Result::Failed;
    r.msg = "No backup of the old version was found.";
    return r;
}

}  // namespace ghp
