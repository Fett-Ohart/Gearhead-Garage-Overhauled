#include "workshop.h"

#include <cstring>

#include <algorithm>
#include <functional>

#include "stance.h"

namespace gh {

// Enhanced fit rule for wheels and stance (stance.h): a Huge tire needs a lift, slammed takes Stock tires only.
std::string stance_fit_problem(const Auto& car, const PartDef& d, const FittedPart& p) {
    if (!d.sizes && d.stance_step.empty()) return "";
    std::string step;
    int biggest = 0;
    for (const auto& f : car.fitted()) {
        const PartDef* fd = car.def().part(f.id);
        if (!fd) continue;
        if (!fd->stance_step.empty() && !(d.stance_step.size() && fd->mutex & d.mutex)) step = fd->stance_step;
        if (fd->sizes) biggest = std::max(biggest, f.size);
    }
    if (!d.stance_step.empty()) return tyre_fit_problem(car.def(), d.stance_step, biggest);
    return tyre_fit_problem(car.def(), step, p.size);
}

std::string stance_remove_problem(const Auto& car, const PartDef& d) {
    if (d.stance_step.empty()) return "";
    int biggest = 0;
    for (const auto& f : car.fitted())
        if (const PartDef* fd = car.def().part(f.id); fd && fd->sizes) biggest = std::max(biggest, f.size);
    if (tyre_fit_problem(car.def(), "", biggest).empty()) return "";
    return "Those Huge tires need the lift. Take them off first.";
}

std::string Workshop::names(const Auto& car, const std::vector<int>& ids) {
    std::string out;
    std::vector<int> seen;
    for (int id : ids) {
        if (std::find(seen.begin(), seen.end(), id) != seen.end()) continue;
        seen.push_back(id);
        const PartDef* d = car.def().part(id);
        if (!out.empty()) out += ", ";
        out += d ? d->name : std::to_string(id);
    }
    return out;
}

std::string Workshop::assembly_error(FitCheck::Code code, const std::string& part, bool worn_out) {
    if (worn_out) return "That part's too messed up. It won't last ten minutes. You'll have to scrap it.";
    const bool plural = !part.empty() && part.back() == 's';  // the original's "ends in s" test
    const std::string is = plural ? " are " : " is ";
    switch (code) {
        case FitCheck::already_fitted:
            if (plural) return "There's already some " + part + " on the car. Remove those first.";
            return std::string("There's already a") + (!part.empty() && std::strchr("aeiouAEIOU", part[0]) ? "n" : "") + " " +
                   part + " on the car. Remove that first.";
        case FitCheck::needs_parts: return "You can't attach that part until the " + part + is + "attached.";
        case FitCheck::blocked: return "You can't remove that part until the " + part + is + "taken off.";
        case FitCheck::conflict: return "That part replaces the " + part + ", which" + is + "already attached.";
        default: return "";
    }
}

std::string Workshop::other_tab_note(const Auto& car, int part_id) const {
    const CarDef& def = car.def();
    const PartDef* d = def.part(part_id);
    if (!d || def.interior.empty() || tab != int(Region::body) || int(d->region) != tab) return "";
    const bool inside = def.is_interior(d->mesh);
    if (inside == interior) return "";
    const bool plural = !d->name.empty() && d->name.back() == 's';
    return std::string(plural ? " They're" : " It's") + " on the " + (inside ? "INTERIOR" : "BODY") + " tab.";
}

std::vector<int> Workshop::removal_chain(const Auto& car, int part_id) const {
    if (!car.find(part_id) || car.can_remove(part_id)) return {};
    Auto copy = car;  // taken apart on paper, in order
    std::vector<int> order, stack;
    bool ok = true;
    std::function<void(int)> peel = [&](int id) {
        if (!ok) return;
        if (std::find(stack.begin(), stack.end(), id) != stack.end() || stack.size() > 40) { ok = false; return; }
        stack.push_back(id);
        for (int guard = 0; ok && guard < 64; ++guard) {
            FitCheck c = copy.can_remove(id);
            if (c) break;
            int next = -1;
            for (int b : c.parts) {
                if (copy.is_fitted(b)) { next = b; break; }
                if (const FittedPart* f = copy.conflict(b)) { next = f->id; break; }
            }
            if (next < 0) { ok = false; break; }
            peel(next);
        }
        stack.pop_back();
        if (!ok || id == part_id) return;
        const PartDef* d = copy.def().part(id);
        if (!d || !stance_remove_problem(copy, *d).empty() || !copy.remove(id)) { ok = false; return; }
        order.push_back(id);
    };
    peel(part_id);
    if (!ok || !copy.can_remove(part_id)) return {};
    return order;
}

bool Workshop::take_off_now(Auto& car, int part_id) {
    const PartDef* d = car.def().part(part_id);
    const FittedPart* f = car.find(part_id);
    if (!d || !f || !car.can_remove(part_id) || !stance_remove_problem(car, *d).empty()) return false;
    FittedPart taken = *f;
    taken.bolts_out = 0;
    car.remove(part_id);
    const std::string said = on_take ? on_take(taken) : std::string();
    bin.push_back(taken);
    status = said.empty() ? "Removed " + d->name : said;
    return true;
}

std::string Workshop::chain_question(const Auto& car, const std::vector<int>& chain) {
    std::string list;
    bool many = chain.size() > 1;
    for (size_t i = 0; i < chain.size(); ++i) {
        const PartDef* d = car.def().part(chain[i]);
        const std::string n = d ? d->name : std::to_string(chain[i]);
        if (chain.size() == 1 && !n.empty() && n.back() == 's') many = true;  // "the Door Panels come"
        list += (i == 0 ? "" : i + 1 == chain.size() ? " and " : ", ") + n;
    }
    return "The " + list + (many ? " come" : " comes") + " off with it. You'll need to put " + (many ? "them" : "it") +
           " back on later. Take " + (many ? "them" : "it") + " off?";
}

bool Workshop::click_part(Auto& car, int part_id) {
    error.clear();
    const PartDef* d = car.def().part(part_id);
    const FittedPart* f = car.find(part_id);
    if (!d || !f) return false;
    if (tab == 0) {
        status = d->name;
        return false;
    }
    if (int(d->region) != tab) {
        status = d->name;
        return false;
    }
    if (wrench) return false;  // the wrench works on bolts (click_bolt)
    FitCheck c = car.can_remove(part_id);
    if (!c) {
        status = "Remove first: " + names(car, c.parts);
        const PartDef* first = c.parts.empty() ? nullptr : car.def().part(c.parts[0]);
        error = assembly_error(c.code, first ? first->name : "");
        if (first) error += other_tab_note(car, first->id);
        return false;
    }
    if (std::string why = stance_remove_problem(car, *d); !why.empty()) {
        status = error = why;
        return false;
    }
    if (bolted_in(car, *f)) {
        status = "Bolted on: " + d->name;
        return false;
    }
    FittedPart taken = *f;
    car.remove(part_id);
    const std::string said = on_take ? on_take(taken) : std::string();
    bin.push_back(taken);
    status = said.empty() ? "Removed " + d->name : said;
    return true;
}

bool Workshop::click_bin(Auto& car, int row) {
    int i = bin_scroll + row;
    if (row < 0 || i < 0 || i >= int(bin.size())) return false;
    const FittedPart p = bin[size_t(i)];
    const PartDef* d = car.def().part(p.id);
    if (!d) return false;
    error.clear();
    if (p.condition <= 0) {  // the original's Assembly Error for worn-out parts
        status = "That part's too messed up. It won't last ten minutes. You'll have to scrap it.";
        error = assembly_error(FitCheck::ok, "", true);
        return false;
    }
    FitCheck c = car.can_attach(p.id);
    if (!c) {
        // The original names the first part in the way (for "already on", the part itself).
        int who = c.code == FitCheck::already_fitted || c.parts.empty() ? p.id : c.parts[0];
        const PartDef* wd = car.def().part(who);
        error = assembly_error(c.code, wd ? wd->name : d->name);
        if (wd && who != p.id) error += other_tab_note(car, who);
        if (c.code == FitCheck::needs_parts) status = "Fit first: " + names(car, c.parts);
        else if (c.code == FitCheck::conflict) status = "In the way: " + names(car, c.parts);
        else status = d->name + " is already on";
        return false;
    }
    if (std::string why = stance_fit_problem(car, *d, p); !why.empty()) {  // Enhanced: Huge tires need a lift
        status = why;
        error = why;
        return false;
    }
    car.attach(p.id, p.condition, p.wiggle);
    if (FittedPart* on = car.find(p.id)) {
        on->bolts_out = all_bolts(*d);  // goes on loose; the wrench bolts it in
        on->size = p.size;
        on->wide = p.wide;
        on->lib = p.lib;
    }
    bin.erase(bin.begin() + i);
    scroll(0);
    status = "Fitted " + d->name;
    return true;
}

void Workshop::scroll(int rows) {
    const int over = int(bin.size()) - shown();
    const int max_scroll = over > 0 ? (over + bin_cols - 1) / bin_cols * bin_cols : 0;
    bin_scroll = std::clamp(bin_scroll + rows * bin_cols, 0, max_scroll);
}

void Workshop::set_columns(int cols) {
    cols = std::clamp(cols, 1, kBinMax / 2);
    if (cols == bin_cols) return;
    bin_cols = cols;
    bin_scroll = bin_scroll / cols * cols;
    scroll(0);
}

bool Workshop::bolted_in(const Auto& car, const FittedPart& f) {
    const PartDef* d = car.def().part(f.id);
    return d && !d->bolts.empty() && (f.bolts_out & all_bolts(*d)) != all_bolts(*d);
}

bool Workshop::click_bolt(Auto& car, int part_id, int bolt) {
    FittedPart* f = car.find(part_id);
    const PartDef* d = car.def().part(part_id);
    if (!f || !d || bolt < 0 || bolt >= int(d->bolts.size()) || bolt >= 32) return false;
    f->bolts_out ^= 1u << bolt;
    f->bolted = bolted_in(car, *f);
    int left = 0;
    for (size_t b = 0; b < d->bolts.size() && b < 32; ++b) left += (f->bolts_out >> b) & 1u ? 0 : 1;
    status = d->name + ": " + std::to_string(left) + " of " + std::to_string(d->bolts.size()) + " bolts in";
    return true;
}

std::optional<FittedPart> Workshop::take_from_bin(int row) {
    int i = bin_scroll + row;
    if (row < 0 || i < 0 || i >= int(bin.size())) return std::nullopt;
    FittedPart p = bin[size_t(i)];
    bin.erase(bin.begin() + i);
    scroll(0);
    return p;
}

const char* Workshop::sort_bin(const Auto& car, int mode) {
    auto name = [&](const FittedPart& f) { const PartDef* d = car.def().part(f.id); return d ? d->name : std::string(); };
    auto region = [&](const FittedPart& f) { const PartDef* d = car.def().part(f.id); return d ? int(d->region) : 9; };
    std::stable_sort(bin.begin(), bin.end(), [&](const FittedPart& a, const FittedPart& b) {
        if (mode == 1 && a.condition != b.condition) return a.condition > b.condition;
        if (mode == 2 && region(a) != region(b)) return region(a) < region(b);
        return name(a) < name(b);
    });
    return mode == 1 ? "condition" : mode == 2 ? "tab" : "name";
}

FittedPart* Workshop::bin_part(int row) {
    int i = bin_scroll + row;
    if (row < 0 || i < 0 || i >= int(bin.size())) return nullptr;
    return &bin[size_t(i)];
}

bool Workshop::colorblind = false;

const float* Workshop::condition_color(int condition) {
    // The tutorial jobs name them: GRAY (worn out), RED, YELLOW, GREEN (excellent).
    static const float colors[4][4] = {{0.45f, 0.45f, 0.45f, 1}, {0.85f, 0.12f, 0.1f, 1}, {0.95f, 0.85f, 0.15f, 1},
                                       {0.2f, 0.8f, 0.25f, 1}};
    // Color-blind friendly (Okabe-Ito): gray, vermilion, yellow, blue.
    static const float safe[4][4] = {{0.45f, 0.45f, 0.45f, 1}, {0.84f, 0.37f, 0.0f, 1}, {0.94f, 0.89f, 0.26f, 1},
                                     {0.0f, 0.45f, 0.70f, 1}};
    const int c = condition < 0 ? 0 : condition > 3 ? 3 : condition;
    return colorblind ? safe[c] : colors[c];
}

std::string Workshop::bin_label(const Auto& car, int row) const {
    int i = bin_scroll + row;
    if (row < 0 || row >= shown() || i < 0 || i >= int(bin.size())) return {};
    const FittedPart& f = bin[size_t(i)];
    const PartDef* d = car.def().part(f.id);
    if (!d) return "?";
    const std::string sz = d->sizes ? tyre_label(f.size, f.wide) : "";  // Enhanced: "Big Whitewall Tire"
    return sz.empty() ? d->name : sz + " " + d->name;
}

Workshop::Start Workshop::start_remove(Auto& car, int part_id) {
    error.clear();
    const PartDef* d = car.def().part(part_id);
    FittedPart* f = car.find(part_id);
    if (!d || !f || ratchet_on()) return Start::refused;
    status = d->name;
    if (tab == 0 || int(d->region) != tab) return Start::refused;
    FitCheck c = car.can_remove(part_id);
    if (!c) {
        const PartDef* first = c.parts.empty() ? nullptr : car.def().part(c.parts[0]);
        error = assembly_error(c.code, first ? first->name : "");
        if (first) error += other_tab_note(car, first->id);
        return Start::refused;
    }
    if (std::string why = stance_remove_problem(car, *d); !why.empty()) {
        error = why;
        return Start::refused;
    }
    uint32_t todo = all_bolts(*d) & ~f->bolts_out;
    if (todo == 0) {
        FittedPart taken = *f;
        taken.bolts_out = 0;
        car.remove(part_id);
        const std::string said = on_take ? on_take(taken) : std::string();
        bin.push_back(taken);
        status = said.empty() ? "Removed " + d->name : said;
        return Start::done;
    }
    ratchet = Ratchet{};
    ratchet.mode = 1;
    ratchet.part = part_id;
    ratchet.todo = todo;
    return Start::ratchet;
}

Workshop::Start Workshop::start_attach(Auto& car, int row) {
    int i = bin_scroll + row;
    if (ratchet_on() || row < 0 || i < 0 || i >= int(bin.size())) return Start::refused;
    const FittedPart p = bin[size_t(i)];
    if (!click_bin(car, row)) return Start::refused;  // checks, puts it on loose, takes it out of the bin
    const PartDef* d = car.def().part(p.id);
    FittedPart* on = car.find(p.id);
    if (!d || !on || all_bolts(*d) == 0) {
        if (on) { on->bolts_out = 0; on->bolted = true; }
        return Start::done;
    }
    ratchet = Ratchet{};
    ratchet.mode = 2;
    ratchet.part = p.id;
    ratchet.todo = all_bolts(*d);
    ratchet.from_bin = p;
    ratchet.bin_index = i;
    return Start::ratchet;
}

int Workshop::ratchet_bolt(Auto& car, int bolt) {
    if (!ratchet_on() || bolt < 0 || bolt >= 32 || !((ratchet.todo >> bolt) & 1u)) return -1;
    FittedPart* f = car.find(ratchet.part);
    const PartDef* d = car.def().part(ratchet.part);
    if (!f || !d) { ratchet = Ratchet{}; return -1; }
    ratchet.todo &= ~(1u << bolt);
    if (ratchet.mode == 1) f->bolts_out |= 1u << bolt;
    else f->bolts_out &= ~(1u << bolt);
    f->bolted = bolted_in(car, *f);
    if (ratchet.todo) return 0;
    if (ratchet.mode == 1) {
        FittedPart taken = *f;
        taken.bolts_out = 0;
        car.remove(ratchet.part);
        const std::string said = on_take ? on_take(taken) : std::string();
        bin.push_back(taken);
        status = said.empty() ? "Removed " + d->name : said;
    } else {
        f->bolts_out = 0;
        f->bolted = true;
        status = "Fitted " + d->name;
    }
    ratchet = Ratchet{};
    return 1;
}

void Workshop::cancel_ratchet(Auto& car) {
    if (!ratchet_on()) return;
    if (ratchet.mode == 1) {
        if (FittedPart* f = car.find(ratchet.part)) { f->bolts_out = 0; f->bolted = true; }
    } else {
        car.remove(ratchet.part);
        int at = std::clamp(ratchet.bin_index, 0, int(bin.size()));
        bin.insert(bin.begin() + at, ratchet.from_bin);
    }
    ratchet = Ratchet{};
}

}  // namespace gh
