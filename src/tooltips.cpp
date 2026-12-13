#include "tooltips.h"

namespace gh {

bool Tooltips::load(const nlohmann::json& j, std::string* why) {
    tips_.clear();
    if (!j.is_object()) { if (why) *why = "not an object"; return false; }
    for (const auto& [screen, list] : j.items()) {
        if (!list.is_object()) { if (why) *why = screen + ": not an object"; return false; }
        for (const auto& [id, t] : list.items()) {
            if (!t.is_object() || !t.contains("name")) { if (why) *why = screen + "/" + id + ": needs a name"; return false; }
            tips_[screen][id] = {t.value("name", ""), t.value("line", ""), t.value("key", "")};
        }
    }
    return true;
}

const Tip* Tooltips::find(const std::string& screen, const std::string& id) const {
    if (id.empty()) return nullptr;
    for (const std::string& s : {screen, std::string("*")}) {
        auto it = tips_.find(s);
        if (it == tips_.end()) continue;
        auto t = it->second.find(id);
        if (t != it->second.end()) return &t->second;
    }
    return nullptr;
}

size_t Tooltips::size() const {
    size_t n = 0;
    for (const auto& [s, l] : tips_) n += l.size();
    return n;
}

void Tooltips::hover(const std::string& screen, const std::string& id, Uint64 now_ms) {
    if (screen == screen_ && id == id_) return;
    screen_ = screen;
    id_ = id;
    since_ = now_ms;
}

const Tip* Tooltips::shown(Uint64 now_ms) const {
    if (id_.empty() || now_ms - since_ < kDelayMs) return nullptr;
    return find(screen_, id_);
}

}  // namespace gh
