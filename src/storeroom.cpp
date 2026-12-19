#include "storeroom.h"
#include "changes.h"

#include <algorithm>
#include <cctype>
#include <map>
#include <set>

#include "autocar.h"
#include "records.h"
#include "sellpile.h"

namespace gh::storeroom {

namespace {
const PartDef* part_def(const DefFor& def, const OwnedPart& p) {
    const CarDef* c = def ? def(p.car_id) : nullptr;
    return c ? c->part(p.id) : nullptr;
}
std::string lower(std::string s) {
    for (char& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
bool has(const std::string& s, const char* w) { return s.find(w) != std::string::npos; }
}  // namespace

int jobs_paid(const Mechanic& m) { return m.completed_job_count() + m.random_done; }

int level(const Mechanic& m) { return m.sandbox ? kLevels : std::clamp(m.store_level, 0, kLevels); }
bool open(const Mechanic& m) { return level(m) > 0; }
int spots(const Mechanic& m) { return open(m) ? kSteps[level(m) - 1].spots : 0; }

const Step* next_step(const Mechanic& m) {
    const int lv = level(m);
    return lv < kLevels ? &kSteps[lv] : nullptr;
}

bool for_sale(const Mechanic& m) {
    if (!next_step(m)) return false;
    return open(m) || jobs_paid(m) >= kUnlockJobs;
}

std::string buy_next(Mechanic& m) {
    const Step* s = next_step(m);
    if (!s) return "The StoreRoom is as big as it gets.";
    if (!for_sale(m)) return "Finish a few more jobs first.";
    if (m.cash < float(s->cost)) return "You don't have the cash!";
    m.cash -= float(s->cost);
    add_stat(m, "spent", s->cost);
    m.store_level = level(m) + 1;
    return "";
}

int size_q(const PartDef& d) {
    if (d.store_size > 0) return d.store_size * 4;
    const std::string n = lower(d.name);
    if (d.sizes || has(n, "tire") || has(n, "tyre") || has(n, "rim") || has(n, "wheel") || has(n, "hubcap")) {
        if (!has(n, "steering")) return 1;
    }
    if (has(n, "frame") || has(n, "chassis") || has(n, "body shell") || has(n, "cab") || has(n, "truck bed") ||
        has(n, "pickup bed") || has(n, "flatbed") || has(n, "camper") || has(n, "roof"))
        return 12;
    if (has(n, "block") || has(n, "engine") || has(n, "transmission") || has(n, "gearbox") || has(n, "hood") ||
        has(n, "door") || has(n, "trunk") || has(n, "tailgate") || has(n, "fender") || has(n, "bumper") ||
        has(n, "quarter panel") || has(n, "axle") || has(n, "seat") || has(n, "convertible") || has(n, "hatch"))
        return 8;
    return 4;
}

int used_q(const DefFor& def, const Mechanic& m) {
    int q = 0;
    for (const auto& s : m.store)
        if (const PartDef* d = part_def(def, s.part)) q += size_q(*d);
        else q += 4;
    return q;
}

int used_low_q(const DefFor& def, const Mechanic& m) {
    int q = 0;
    for (const auto& s : m.store)
        if (const PartDef* d = part_def(def, s.part); d && big(*d)) q += size_q(*d);
    return q;
}

int low_q(const Mechanic& m) { return spots(m) * 4 * std::clamp(m.store_low, 0, 4) / 4; }

int used_spots(const DefFor& def, const Mechanic& m) { return (used_q(def, m) + 3) / 4; }

std::string room_for(const DefFor& def, const Mechanic& m, const PartDef& d) {
    if (!open(m)) return "You don't have a StoreRoom yet.";
    const int q = size_q(d);
    if (used_q(def, m) + q > spots(m) * 4) return "The StoreRoom shelves are full.";
    if (big(d) && used_low_q(def, m) + q > low_q(m))
        return "No low shelf free for the " + d.name + ". Set aside more low shelves in the rack setup.";
    return "";
}

std::string put(const DefFor& def, Mechanic& m, OwnedPart p, const std::string& from) {
    const PartDef* d = part_def(def, p);
    if (!d) return "That part can't be stored.";
    if (std::string why = room_for(def, m, *d); !why.empty()) return why;
    p.bolted = true;
    p.bolts_out = 0;
    StoredPart s;
    s.part = p;
    s.stored_at = jobs_paid(m);
    s.cars = m.career_cars;
    s.from = from.empty() ? "bin" : from;
    m.store.push_back(s);
    add_stat(m, "parts_stored");
    return "";
}

// A job tag belongs to the open job: same job id, and (every random job has the same id) the same bay.
// Tags from saves before 1.4 have no bay and match any.
static bool ours(int tag, int tag_bay, const Mechanic& m) {
    return tag >= 0 && tag == m.job && (tag_bay < 0 || tag_bay == m.bay);
}
static bool this_bay(int tag, int tag_bay, const Mechanic& m) { return tag >= 0 && (tag_bay < 0 || tag_bay == m.bay); }

void tag_for_job(Mechanic& m, StoredPart& s) {
    s.job = m.job;
    s.job_bay = m.job >= 0 ? m.bay : -1;
}
void tag_for_job(Mechanic& m, SellItem& s) {
    s.job = m.job;
    s.job_bay = m.job >= 0 ? m.bay : -1;
}

void taken_for_job(Mechanic& m, const StoredPart& s) {
    if (m.job < 0) return;
    StoredPart t = s;
    tag_for_job(m, t);
    m.job_taken.push_back(t);
}

OwnedPart take(Mechanic& m, size_t i, bool to_bin) {
    if (i >= m.store.size()) return {};
    const OwnedPart p = m.store[i].part;
    m.store.erase(m.store.begin() + long(i));
    if (to_bin) m.bank(p.car_id).bin.push_back(p);
    return p;
}

float repair_price(const DefFor& def, const Mechanic& m, size_t i) {
    if (i >= m.store.size()) return 0;
    const OwnedPart& p = m.store[i].part;
    const PartDef* d = part_def(def, p);
    if (!d || p.condition >= 3 || p.condition <= 0) return 0;
    return float(int(repair_cost(*d, p.condition, p.wiggle)));
}

std::string repair(const DefFor& def, Mechanic& m, size_t i) {
    if (i >= m.store.size()) return "No such part.";
    OwnedPart& p = m.store[i].part;
    if (p.condition >= 3) return "That part's in perfect condition!";
    if (p.condition <= 0) return "That part's too messed up to repair.";
    const float price = repair_price(def, m, i);
    if (m.cash < price) return "You don't have the cash!";
    m.cash -= price;
    if (ours(m.store[i].job, m.store[i].job_bay, m)) m.job_spent += price;  // a job's part: its budget, and RESTART gives it back
    add_stat(m, "spent", price);
    add_stat(m, "parts_repaired");
    p.condition = 3;
    return "";
}

float scrap(const DefFor& def, Mechanic& m, size_t i) {
    if (i >= m.store.size()) return 0;
    const PartDef* d = part_def(def, m.store[i].part);
    const float pay = d ? junk_value(*d, m.store[i].part.condition, m.store[i].part.wiggle) : 0.0f;
    if (ours(m.store[i].job, m.store[i].job_bay, m)) m.job_spent -= pay;  // RESTART takes the scrap money back too
    m.store.erase(m.store.begin() + long(i));
    m.cash += pay;
    add_stat(m, "earned", pay);
    add_stat(m, "parts_scrapped");
    return pay;
}

bool to_sell_pile(Mechanic& m, size_t i) {
    if (i >= m.store.size() || int(m.sell_pile.size()) >= sellpile::kCap) return false;
    SellItem it;
    it.part = m.store[i].part;
    it.job = m.store[i].job;  // still the open job's: RESTART takes it back
    it.job_bay = m.store[i].job_bay;
    m.store.erase(m.store.begin() + long(i));
    m.sell_pile.push_back(it);
    return true;
}

bool kept(const DefFor& def, const Mechanic& m, size_t i) {
    if (i >= m.store.size()) return false;
    return m.store[i].keep || sellpile::keep_flag(def, m.store[i].part);
}

bool fits_mine(const Mechanic& m, const OwnedPart& p) {
    for (const auto& c : m.cars)
        if (!c.job_car && c.car_id == p.car_id) return true;
    return false;
}

int clean_up(const DefFor& def, Mechanic& m, int max_condition, float* paid) {
    int n = 0;
    float sum = 0;
    for (size_t i = m.store.size(); i-- > 0;) {
        const OwnedPart& p = m.store[i].part;
        if (p.condition > max_condition || kept(def, m, i) || fits_mine(m, p)) continue;
        sum += scrap(def, m, i);
        ++n;
    }
    if (paid) *paid = sum;
    return n;
}

int move_leftovers(const DefFor& def, Mechanic& m, int car_id) {
    if (!open(m)) return 0;
    for (const auto& c : m.cars)
        if (c.car_id == car_id) return 0;  // still one of that model here (own or a customer's)
    PartsBank& b = m.bank(car_id);
    int n = 0;
    for (size_t i = 0; i < b.bin.size();) {
        OwnedPart p = b.bin[i];
        p.car_id = car_id;
        if (put(def, m, p, "leftover").empty()) {
            b.bin.erase(b.bin.begin() + long(i));
            ++n;
        } else {
            ++i;
        }
    }
    return n;
}

std::vector<Project> projects(const Mechanic& m) {
    std::vector<Project> out;
    auto add = [&](int id, int k) {
        for (auto& p : out)
            if (p.car_id == id) { p.stored += k; return; }
        out.push_back({id, k});
    };
    for (const auto& c : m.cars)
        if (!c.job_car) add(c.car_id, 0);
    for (const auto& s : m.store) add(s.part.car_id, 1);
    std::stable_sort(out.begin(), out.end(), [](const Project& a, const Project& b) { return a.stored > b.stored; });
    return out;
}

void add_note(Mechanic& m, const std::string& who, const std::string& text, const std::string& part) {
    if (text.empty()) return;
    for (const auto& n : m.store_notes)
        if (n.who == who && n.part == part && n.state <= 1) return;
    StoreNote n;
    n.who = who;
    n.text = text.substr(0, 200);
    n.part = part;
    n.job = jobs_paid(m);
    m.store_notes.push_back(n);
    if (m.store_notes.size() > 20) m.store_notes.erase(m.store_notes.begin());
}

void fade_notes(Mechanic& m) {
    const int now = jobs_paid(m);
    for (auto& n : m.store_notes)
        if (n.state <= 1 && now - n.job >= kNoteJobs) n.state = 3;
}

std::string age_text(const Mechanic& m, const StoredPart& s) {
    const int ago = jobs_paid(m) - s.stored_at;
    if (ago <= 0) return "this job";
    if (ago == 1) return "1 job ago";
    return std::to_string(ago) + " jobs ago";
}

std::string job_note(const Mechanic& m, const Job& j, const CarDef* def) {
    if (!open(m) || j.car_id < 0) return {};
    int n = 0;
    for (const StoredPart& s : m.store) n += s.part.car_id == j.car_id;
    if (n == 0) return {};
    if (def)
        for (const Job::Extra& e : j.extras) {
            std::vector<int> want = e.parts;
            if (e.kind == Job::Extra::upgrade && e.a >= 0) want.push_back(e.a);
            for (int id : want)
                for (const StoredPart& s : m.store)
                    if (s.part.car_id == j.car_id && s.part.id == id)
                        for (const PartDef& d : def->parts)
                            if (d.id == id) return (!d.name.empty() && d.name.back() == 's' ? "Spare " + d.name + " for this one are" : "A spare " + d.name + " for this one is") + std::string(" in your StoreRoom.");
        }
    return n == 1 ? "You have a spare part for this one in your StoreRoom."
                  : "You have " + std::to_string(n) + " spare parts for this one in your StoreRoom.";
}

int restart_job(Mechanic& m, int job_id) {
    const size_t was = m.store.size();
    if (job_id >= 0) {
        auto mine = [&](int tag, int bay) { return tag == job_id && (bay < 0 || bay == m.bay); };
        m.store.erase(std::remove_if(m.store.begin(), m.store.end(), [&](const StoredPart& s) { return mine(s.job, s.job_bay); }), m.store.end());
        m.sell_pile.erase(std::remove_if(m.sell_pile.begin(), m.sell_pile.end(), [&](const SellItem& s) { return mine(s.job, s.job_bay); }),
                          m.sell_pile.end());
        // shelf parts taken into the bin during the job: the bin is back as it was, so they go back on the shelf
        for (auto it = m.job_taken.begin(); it != m.job_taken.end();) {
            if (!mine(it->job, it->job_bay)) { ++it; continue; }
            StoredPart s = *it;
            s.job = -1;
            s.job_bay = -1;
            m.store.push_back(s);
            it = m.job_taken.erase(it);
        }
    }
    return int(was > m.store.size() ? was - m.store.size() : 0);
}

void job_ended(Mechanic& m) {
    for (StoredPart& s : m.store) if (this_bay(s.job, s.job_bay, m)) { s.job = -1; s.job_bay = -1; }
    for (SellItem& s : m.sell_pile) if (this_bay(s.job, s.job_bay, m)) { s.job = -1; s.job_bay = -1; }
    m.job_taken.erase(std::remove_if(m.job_taken.begin(), m.job_taken.end(), [&](const StoredPart& s) { return this_bay(s.job, s.job_bay, m); }),
                      m.job_taken.end());
}

void clear_job_tags(Mechanic& m) {
    for (StoredPart& s : m.store) { s.job = -1; s.job_bay = -1; }
    for (SellItem& s : m.sell_pile) { s.job = -1; s.job_bay = -1; }
    m.job_taken.clear();
}

int match_model(const DefFor& def, const Mechanic& m) {
    if (!open(m)) return -1;
    std::map<int, std::set<int>> have;
    for (const StoredPart& s : m.store) have[s.part.car_id].insert(s.part.id);
    int best = -1;
    float best_f = 0.75f - 1e-4f;
    for (const auto& [car_id, ids] : have) {
        if (m.stats.count("store_match:" + std::to_string(car_id))) continue;
        const CarDef* d = def(car_id);
        if (!d) continue;
        int stock = 0, got = 0;
        for (const PartDef& p : d->parts) {
            if (p.custom) continue;
            ++stock;
            got += ids.count(p.id) ? 1 : 0;
        }
        if (stock < 4) continue;
        const float f = float(got) / float(stock);
        if (f > best_f) { best_f = f; best = car_id; }
    }
    return best;
}

void match_seen(Mechanic& m, int car_id) {
    if (open(m)) m.stats["store_match:" + std::to_string(car_id)] = 1;
}

bool bare_metal(const PartDef& d) {
    const std::string n = lower(d.name);
    if (has(n, "seat") || has(n, "glass") || has(n, "window") || has(n, "tire") || has(n, "rubber") || has(n, "chrome"))
        return false;
    return has(n, "frame") || has(n, "fender") || has(n, "hood") || has(n, "door") || has(n, "trunk") || has(n, "tailgate") ||
           has(n, "quarter panel") || has(n, "bumper") || has(n, "panel") || has(n, "bed") || has(n, "rocker");
}

std::vector<size_t> rust_shelf(const DefFor& def, Mechanic& m, const std::function<float()>& rnd) {
    std::vector<size_t> out;
    if (!open(m)) return out;
    const int now = jobs_paid(m);
    for (size_t i = 0; i < m.store.size(); ++i) {
        StoredPart& s = m.store[i];
        if (s.rusted || s.keep || s.part.condition <= 1 || now - s.stored_at < kRustJobs) continue;
        const PartDef* d = part_def(def, s.part);
        if (!d || !bare_metal(*d) || kept(def, m, i)) continue;
        if (rnd() >= kRustChance) continue;
        s.rusted = true;
        s.part.condition -= 1;
        out.push_back(i);
    }
    return out;
}

namespace {
std::vector<size_t> for_sale_rows(const DefFor& def, const Mechanic& m) {
    std::vector<size_t> v;
    for (size_t i = 0; i < m.store.size(); ++i)
        if (part_def(def, m.store[i].part) && !kept(def, m, i) && !fits_mine(m, m.store[i].part)) v.push_back(i);
    return v;
}
}  // namespace

int sale_candidates(const DefFor& def, const Mechanic& m) { return open(m) ? int(for_sale_rows(def, m).size()) : 0; }

int yard_sale(const DefFor& def, Mechanic& m, const std::function<float()>& rnd, float* paid) {
    if (paid) *paid = 0;
    if (!open(m)) return 0;
    std::vector<size_t> rows = for_sale_rows(def, m);
    if (rows.empty()) return 0;
    for (size_t k = rows.size(); k > 1; --k) std::swap(rows[k - 1], rows[std::min(k - 1, size_t(rnd() * float(k)))]);
    const int want = std::min(int(rows.size()), 2 + int(rnd() * float(kSaleMax - 1)));
    rows.resize(size_t(std::min(want, kSaleMax)));
    std::sort(rows.begin(), rows.end(), std::greater<size_t>());
    float total = 0;
    for (size_t i : rows) {
        const PartDef* d = part_def(def, m.store[i].part);
        total += std::round(part_value(*d, m.store[i].part.condition, m.store[i].part.wiggle) * (0.7f + 0.2f * rnd()));
        m.store.erase(m.store.begin() + long(i));
    }
    m.cash += total;
    add_stat(m, "earned", total);
    add_stat(m, "yard_sale_parts", float(rows.size()));
    if (paid) *paid = total;
    return int(rows.size());
}

namespace {
const std::string& pick_line(const std::vector<std::string>& v, const std::function<float()>& rnd, std::string& last) {
    size_t k = std::min(v.size() - 1, size_t(rnd() * float(v.size())));
    if (v.size() > 1 && v[k] == last) k = (k + 1) % v.size();
    last = v[k];
    return v[k];
}
std::string fill_in(std::string t, const std::string& part, const std::string& model, int price) {
    auto put = [&](const std::string& key, const std::string& val) {
        for (size_t p = t.find(key); p != std::string::npos; p = t.find(key, p + val.size())) t.replace(p, key.size(), val);
    };
    put("{part}", part);
    put("{model}", model);
    put("{price}", "$" + std::to_string(price));
    fix_articles(t);  // "an Engine Block off an Indycar Racer"
    return t;
}
}  // namespace

std::string add_tip(Mechanic& m, const std::string& who, int car_id, int part_id, const std::string& part,
                    const std::string& model, const std::function<float()>& rnd) {
    static const std::vector<std::string> lines = {
        "Say, I have a {part} off a {model} sitting in my garage. Give me a ring if you ever need it.",
        "My brother pulled a {part} out of his old {model}. He would let it go cheap.",
        "There is a {model} {part} under a tarp in my shed. Yours if the price is right.",
        "If you ever want a {part} for a {model}, I know where one is. Just call.",
        "I kept the {part} when I sold my {model}. No use to me now.",
        "Got a spare {part} for a {model} out back. Holler if you need it.",
    };
    static std::string last;
    const std::string text = fill_in(pick_line(lines, rnd, last), part, model, 0);
    const size_t before = m.store_notes.size();
    add_note(m, who, text, part + " (" + model + ")");
    if (m.store_notes.size() == before && (m.store_notes.empty() || m.store_notes.back().text != text)) return {};
    StoreNote& n = m.store_notes.back();
    n.car_id = car_id;
    n.part_id = part_id;
    return text;
}

bool ask(Mechanic& m, size_t note) {
    if (note >= m.store_notes.size() || m.store_notes[note].state != 0) return false;
    m.store_notes[note].state = 1;
    m.store_notes[note].asked = jobs_paid(m);
    return true;
}

std::vector<size_t> answer_notes(const DefFor& def, Mechanic& m, const std::function<float()>& rnd) {
    static const std::vector<std::string> deal = {
        "Sure thing. The {part} is yours for {price}.",
        "Still have it. {price} and you can come get it.",
        "Glad you called. How about {price} for the {part}?",
        "It is sitting right here. {price} and it is yours.",
    };
    static const std::vector<std::string> counter = {
        "My wife says it is worth more than I thought. {price}, take it or leave it.",
        "Somebody else asked about it, so {price} now.",
        "I looked it over and it is in better shape than I said. {price}.",
    };
    static const std::vector<std::string> gift = {
        "Just take it, it was cluttering up the garage. I dropped the {part} off at your shop.",
        "No charge. You did right by me. The {part} is by your back door.",
    };
    static const std::vector<std::string> sold = {
        "Sorry, a fellow from the swap meet bought the {part} last weekend.",
        "Ah, too late. It went in the scrap pile.",
        "Sold it to my neighbor, sorry about that.",
    };
    static const std::vector<std::string> nope = {
        "I thought it over and I am going to hang on to it.",
        "Turns out my son wants the {part} for his own project.",
    };
    static std::string last;
    std::vector<size_t> out;
    const int now = jobs_paid(m);
    for (size_t i = 0; i < m.store_notes.size(); ++i) {
        StoreNote& n = m.store_notes[i];
        if (n.state != 1 || now - n.asked < 1) continue;
        const CarDef* cd = n.car_id >= 0 ? def(n.car_id) : nullptr;
        const PartDef* d = cd ? cd->part(n.part_id) : nullptr;
        const std::string part = d ? d->name : "part";
        const float worth = d ? part_value(*d, 2, 0) : 100.0f;
        const float r = rnd();
        if (r < 0.10f) continue;  // no answer yet: try again after the next job (fade_notes ends it in time)
        out.push_back(i);
        n.fresh = true;
        if (!d || r < 0.25f) {
            n.reply = fill_in(pick_line(r < 0.18f ? sold : nope, rnd, last), part, "", 0);
            n.state = 5;
        } else if (r < 0.31f && room_for(def, m, *d).empty()) {
            n.reply = fill_in(pick_line(gift, rnd, last), part, "", 0);
            OwnedPart p;
            p.id = n.part_id; p.car_id = n.car_id; p.condition = 2;
            put(def, m, p, "tip");
            n.state = 2;
        } else {
            const bool more = r > 0.85f;
            n.price = std::max(10, int(std::round(worth * (more ? 0.9f + 0.15f * rnd() : 0.55f + 0.25f * rnd()))));
            n.reply = fill_in(pick_line(more ? counter : deal, rnd, last), part, "", n.price);
            n.state = 4;
        }
    }
    return out;
}

std::string accept(const DefFor& def, Mechanic& m, size_t note) {
    if (note >= m.store_notes.size() || m.store_notes[note].state != 4) return "That offer is gone.";
    StoreNote& n = m.store_notes[note];
    const CarDef* cd = def(n.car_id);
    const PartDef* d = cd ? cd->part(n.part_id) : nullptr;
    if (!d) return "That part is gone.";
    if (m.cash < float(n.price)) return "You don't have the cash!";
    if (std::string why = room_for(def, m, *d); !why.empty()) return why;
    OwnedPart p;
    p.id = n.part_id; p.car_id = n.car_id; p.condition = 2;
    if (std::string why = put(def, m, p, "tip"); !why.empty()) return why;
    m.cash -= float(n.price);
    add_stat(m, "spent", float(n.price));
    n.state = 2;
    n.fresh = false;
    return "";
}

void decline(Mechanic& m, size_t note) {
    if (note < m.store_notes.size() && m.store_notes[note].state == 4) {
        m.store_notes[note].state = 5;
        m.store_notes[note].fresh = false;
    }
}


std::vector<size_t> flip_spares(const DefFor& def, const Mechanic& m, int car_id) {
    std::vector<size_t> v;
    for (size_t i = 0; i < m.store.size(); ++i)
        if (m.store[i].part.car_id == car_id && m.store[i].job < 0 && !kept(def, m, i) && sellpile::part_worth(def, m.store[i].part) > 0)
            v.push_back(i);
    std::stable_sort(v.begin(), v.end(), [&](size_t a, size_t b) {
        return sellpile::part_worth(def, m.store[a].part) < sellpile::part_worth(def, m.store[b].part);
    });
    return v;
}

float use_for_flip(const DefFor& def, Mechanic& m, int car_id, float max_value, int* count) {
    float used = 0;
    std::vector<size_t> take_ix;
    for (size_t i : flip_spares(def, m, car_id)) {
        const float w = sellpile::part_worth(def, m.store[i].part);
        if (used + w > max_value) break;
        used += w;
        take_ix.push_back(i);
    }
    std::sort(take_ix.rbegin(), take_ix.rend());
    for (size_t i : take_ix) m.store.erase(m.store.begin() + long(i));
    if (count) *count = int(take_ix.size());
    if (!take_ix.empty()) add_stat(m, "flip_spares", float(take_ix.size()));
    return used;
}

}  // namespace gh::storeroom
