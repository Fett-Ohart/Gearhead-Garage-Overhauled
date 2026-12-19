#include "mechanic.h"

#include "haul.h"
#include "hitch.h"

#include <SDL3/SDL_log.h>

#include "saves.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <system_error>

#include "skill.h"
#include "tags.h"
#include "u8path.h"

namespace gh {

using nlohmann::json;

int Mechanic::completed_job_count() const {
    int n = 0;
    for (uint32_t w : completed_jobs)
        for (; w; w &= w - 1) ++n;
    return n;
}

bool Mechanic::job_done(int n) const {
    if (n < 0 || n >= 64 * 32) return false;
    return (completed_jobs[size_t(n / 32)] >> (n % 32)) & 1u;
}

void Mechanic::set_job_done(int n) {
    if (n < 0 || n >= 64 * 32) return;
    completed_jobs[size_t(n / 32)] |= 1u << (n % 32);
}

int Mechanic::own_car_count() const {
    int n = 0;
    for (const auto& c : cars) n += c.job_car ? 0 : 1;
    return n;
}

std::vector<OwnedCar*> Mechanic::lot_cars() {
    std::vector<OwnedCar*> out;
    for (auto& c : cars) {
        if (c.job_car || c.in_workshop || c.parked_bay >= 0 || haul::on_road(*this, c.career_num)) continue;  // out hauling (haul.h)
        if (is_yard_car_id(c.car_id)) continue;  // semis and their trailers park in the Truck Yard (truckyard.h)
        if (c.career_num > 0 && std::find(show_cars.begin(), show_cars.end(), c.career_num) != show_cars.end()) continue;  // on a Showroom platform
        bool riding = false;  // hitched behind another own car in the lot: it parks with that one (hitch.h)
        if (c.towed_by > 0)
            for (const auto& t : cars)
                if (&t != &c && !t.job_car && !t.in_workshop && t.parked_bay < 0 && t.career_num == c.towed_by) { riding = true; break; }
        if (!riding) out.push_back(&c);
    }
    return out;
}

PartsBank& Mechanic::bank(int car_id) {
    for (auto& b : banks)
        if (b.car_id == car_id) return b;
    banks.push_back(PartsBank{car_id, {}, {}, false});
    return banks.back();
}

OwnedCar* Mechanic::workshop_car() {
    for (auto& c : cars)
        if (c.in_workshop) return &c;
    return nullptr;
}

std::optional<std::string> Mechanic::advance_skill(const std::array<bool, 5>& reached) {
    const int start = skill;
    std::string msg;
    for (int level = 1; level <= 4; ++level) {  // 0x461536: only ever one step up
        if (!reached[size_t(level)] || !(skill < level && level <= skill + 1)) continue;
        const char* from = skill_level(skill).name;
        skill = level;
        if (!msg.empty()) msg += "\n";
        msg += std::string("Congratulations! You just moved up from ") + from + " skill to the " +
               skill_level(skill).name + " skill level!";
    }
    if (skill == start) return std::nullopt;
    if (skill > 1) msg += "\nYou'll have access to more cars in the Auction, and there may be new jobs to complete.";
    return msg;
}

std::optional<std::string> Mechanic::check_skill_advance() {
    const int jobs = completed_job_count();
    const int owned = own_car_count();
    std::array<bool, 5> r{};
    r[1] = jobs == 9;  // the original checks these two for exactly 9 and 20
    r[2] = jobs == 20 || cash >= 15000.0f || owned > 4;
    r[3] = cash >= 35000.0f || owned > 10;
    r[4] = cash >= 120000.0f;
    return advance_skill(r);
}

namespace {

json part_json(const OwnedPart& p) {
    json j = {{"id", p.id}, {"car", p.car_id}, {"condition", p.condition}, {"wiggle", p.wiggle}};
    if (!p.bolted) j["bolted"] = false;
    if (p.bolts_out) j["bolts_out"] = p.bolts_out;
    if (p.size) j["size"] = p.size;
    if (p.wide) j["wide"] = true;
    if (!p.lib.empty()) j["lib"] = p.lib;
    return j;
}

OwnedPart part_from(const json& j) {
    OwnedPart p;
    p.id = j.value("id", -1);
    p.car_id = j.value("car", -1);
    p.condition = std::clamp(j.value("condition", 3), 0, 3);
    p.wiggle = j.value("wiggle", 0.0f);
    p.bolted = j.value("bolted", true);
    p.bolts_out = j.value("bolts_out", uint32_t(0));
    p.size = std::clamp(j.value("size", 0), 0, 2);
    p.wide = j.value("wide", false);
    if (auto l = j.find("lib"); l != j.end() && l->is_string()) p.lib = l->get<std::string>().substr(0, 64);
    return p;
}

json parts_json(const std::vector<OwnedPart>& v) {
    json a = json::array();
    for (const auto& p : v) a.push_back(part_json(p));
    return a;
}

std::vector<OwnedPart> parts_from(const json& j, const char* key) {
    std::vector<OwnedPart> out;
    if (j.contains(key) && j[key].is_array())
        for (const auto& p : j[key]) if (p.is_object()) out.push_back(part_from(p));
    return out;
}

}  // namespace

json Mechanic::to_json() const {
    json j;
    j["format"] = 1;
    j["slot"] = slot;
    j["name"] = name;
    j["skill"] = skill;
    j["cash"] = cash;
    j["career_cars"] = career_cars;
    j["work_time"] = work_time;
    j["last_car_num"] = last_car_num;
    j["job_request"] = job_request;
    j["job"] = job;
    j["job_start_cash"] = job_start_cash;
    j["job_spent"] = job_spent;
    j["job_start_bin"] = parts_json(job_start_bin);
    if (!random_job.is_null()) j["random_job"] = random_job;
    j["random_done"] = random_done;
    j["random_since_story"] = random_since_story;
    j["story_roll"] = story_roll;
    j["rumour_act"] = rumour_act;
    j["chapter2_opened"] = chapter2_opened;
    j["chapter3_opened"] = chapter3_opened;
    j["chapter4_opened"] = chapter4_opened;
    j["chapter5_opened"] = chapter5_opened;
    j["jobs_since_car"] = jobs_since_car;
    j["jobs_since_buyer"] = jobs_since_buyer;
    j["jobs_since_diag"] = jobs_since_diag;
    if (diag_comeback.is_object()) j["diag_comeback"] = diag_comeback;
    if (lot_spaces > 0) j["lot_spaces"] = lot_spaces;
    if (!wrecks.empty()) {
        j["wrecks"] = json::array();
        for (const auto& w : wrecks) {
            json e = {{"car", w.car_id}, {"slot", w.slot}, {"arrived", w.arrived}, {"parts", json::array()}};
            if (w.rare) e["rare"] = true;
            for (const auto& p : w.parts) e["parts"].push_back(part_json(p));
            j["wrecks"].push_back(e);
        }
    }
    if (yard_jobs) j["yard_jobs"] = yard_jobs;
    if (yard_stamp) j["yard_stamp"] = yard_stamp;
    if (yard_seen) j["yard_seen"] = yard_seen;
    if (yard_day) j["yard_day"] = yard_day;
    if (truck_bays != 4) j["truck_bays"] = truck_bays;
    for (const auto& [stall, day] : ty_sold) j["ty_sold"].push_back({stall, day});
    if (!show_cars.empty()) j["show_cars"] = show_cars;
    if (!sell_pile.empty()) {
        j["sell_pile"] = json::array();
        for (const auto& it : sell_pile) {
            json e = part_json(it.part);
            if (it.keep_ok) e["keep_ok"] = true;
            if (it.job >= 0) e["job"] = it.job;
            if (it.job >= 0 && it.job_bay >= 0) e["job_bay"] = it.job_bay;
            j["sell_pile"].push_back(e);
        }
    }
    if (store_level > 0 || !store.empty()) {
        j["store_level"] = store_level;
        j["store_low"] = store_low;
        j["store"] = json::array();
        for (const auto& it : store) {
            json e = part_json(it.part);
            e["stored_at"] = it.stored_at;
            if (it.from != "bin") e["from"] = it.from;
            if (it.keep) e["keep"] = true;
            if (it.job >= 0) e["job"] = it.job;
            if (it.job >= 0 && it.job_bay >= 0) e["job_bay"] = it.job_bay;
            if (it.cars > 0) e["cars"] = it.cars;
            if (it.rusted) e["rusted"] = true;
            j["store"].push_back(e);
        }
        if (!store_racks.empty()) j["store_racks"] = store_racks;
    }
    for (const auto& it : job_taken) {
        json e = part_json(it.part);
        e["stored_at"] = it.stored_at;
        if (it.from != "bin") e["from"] = it.from;
        if (it.keep) e["keep"] = true;
        e["job"] = it.job;
        e["job_bay"] = it.job_bay;
        if (it.cars > 0) e["cars"] = it.cars;
        if (it.rusted) e["rusted"] = true;
        j["job_taken"].push_back(e);
    }
    if (!store_notes.empty()) {
        j["store_notes"] = json::array();
        for (const auto& n : store_notes)
            j["store_notes"].push_back({{"who", n.who}, {"text", n.text}, {"part", n.part}, {"job", n.job}, {"state", n.state}, {"reply", n.reply},
                                        {"car", n.car_id}, {"part_id", n.part_id}, {"asked", n.asked}, {"price", n.price}, {"fresh", n.fresh}});
    }
    if (!wishlist.empty()) {
        j["wishlist"] = json::array();
        for (const auto& w : wishlist) {
            json e = {{"car", w.car_id}, {"part", w.part_id}};
            if (!w.told.empty()) e["told"] = w.told;
            j["wishlist"].push_back(e);
        }
    }
    if (buyer_deal.is_object()) j["buyer_deal"] = buyer_deal;
    if (talk.is_object()) j["talk"] = talk;
    j["jobs_since_special"] = jobs_since_special;
    j["story_cars"] = story_cars;
    j["reward_cars"] = reward_cars;
    j["titles"] = titles;
    if (!shown_title.empty()) j["shown_title"] = shown_title;
    if (!dyno_wall.empty()) j["dyno_wall"] = dyno_wall_to_json(dyno_wall);
    if (!pull_wall.empty()) j["pull_wall"] = dyno_wall_to_json(pull_wall);
    if (!stats.empty()) j["stats"] = stats;
    if (!dates.empty()) j["dates"] = dates;
    if (sandbox) j["sandbox"] = true;
    if (owner) j["owner"] = true;
    if (!staff.empty()) {
        j["staff"] = json::array();
        for (const auto& st : staff) j["staff"].push_back(st.to_json());
    }
    if (crew.is_object() && !crew.empty()) j["crew"] = crew;
    if (money.is_object() && !money.empty()) j["money"] = money;
    if (haul.is_object() && !haul.empty()) j["haul"] = haul;
    if (office.is_object() && !office.empty()) j["office"] = office;
    {
        const ShopBills& b = bills;
        if (b.owed > 0 || b.late_since || b.last_chance_used || b.loan > 0 || b.over || b.fresh_starts || b.power_cut)
            j["bills"] = {{"owed", b.owed}, {"late_since", b.late_since}, {"fee", b.fee_charged}, {"power_cut", b.power_cut},
                          {"seized", b.seized}, {"meeting", b.meeting}, {"last_chance", b.last_chance_used}, {"loan", b.loan},
                          {"over", b.over}, {"fresh_starts", b.fresh_starts}};
    }
    if (bays > 1) {
        j["bays"] = bays;
        j["bay"] = bay;
        if (bike_bay >= 0) j["bike_bay"] = bike_bay;
        j["bay_jobs"] = json::array();
        for (const auto& b : bay_jobs)
            j["bay_jobs"].push_back({{"job", b.job}, {"random_job", b.random_job}, {"spent", b.spent}, {"start_bin", parts_json(b.start_bin)},
                                     {"start_time", b.start_time}, {"paint", b.paint}, {"worn", b.worn}, {"finish", b.finish},
                                     {"style", b.style}, {"decals", b.decals}});
    }
    if (cal_day > 0) j["cal_day"] = cal_day;
    if (cal_pc_month > 0) j["cal_pc_month"] = cal_pc_month;
    j["paints"] = paints;
    if (!my_colors.empty()) {
        j["my_colors"] = nlohmann::json::array();
        for (const auto& c : my_colors) j["my_colors"].push_back({c[0], c[1], c[2]});
    }
    j["unlocks"] = unlocks;
    j["new_unlocks"] = new_unlocks;
    j["job_paint"] = job_paint;
    j["job_worn"] = job_worn;
    if (job_finish >= 0) j["job_finish"] = job_finish;
    if (job_style >= 0) j["job_style"] = job_style;
    j["job_decals"] = job_decals;
    j["job_start_time"] = job_start_time;
    j["completed_jobs"] = completed_jobs;
    j["banks"] = json::array();
    for (const auto& b : banks) {
        j["banks"].push_back({{"car", b.car_id}, {"bin", parts_json(b.bin)}, {"yard", parts_json(b.yard)}});
        if (b.kit) j["banks"].back()["kit"] = true;
    }
    j["cars"] = json::array();
    for (const auto& c : cars) {
        j["cars"].push_back({{"car", c.car_id}, {"in_workshop", c.in_workshop}, {"repair_time", c.repair_time},
                             {"repair_cost", c.repair_cost}, {"purchase_cost", c.purchase_cost},
                             {"career_num", c.career_num}, {"paint", c.paint}, {"finish", c.finish}, {"worn", c.worn}, {"job_car", c.job_car}, {"complete_shown", c.complete_shown},
                             {"parts", parts_json(c.parts)}});
        if (c.view_dist > 0) j["cars"].back()["view"] = {c.view_yaw, c.view_pitch, c.view_dist, c.view_tab};
        if (c.kit) j["cars"].back()["kit"] = true;
        if (c.parked_bay >= 0) j["cars"].back()["parked_bay"] = c.parked_bay;
        if (c.dyno.ran()) j["cars"].back()["dyno"] = dyno_to_json(c.dyno);
        if (c.dyno_runs > 0) j["cars"].back()["dyno_runs"] = c.dyno_runs;
        if (c.dyno_best > 0) j["cars"].back()["dyno_best"] = c.dyno_best;
        if (!c.log.empty()) {
            auto& lj = j["cars"].back()["log"] = json::array();
            for (const auto& e : c.log) lj.push_back({e.day, e.kind, e.text});
        }
        if (c.log_snap.set) {
            const LogSnap& s = c.log_snap;
            j["cars"].back()["log_snap"] = {{"parts", s.parts}, {"paint", s.paint}, {"paint2", s.paint2}, {"finish", s.finish},
                                            {"worn", s.worn}, {"frame", s.frame}, {"dyno_best", s.dyno_best}, {"style", s.style}};
        }
        if (c.show_trophies > 0) j["cars"].back()["show_trophies"] = c.show_trophies;
        if (c.show_best > 0) j["cars"].back()["show_best"] = c.show_best;
        if (c.frame >= 0) j["cars"].back()["frame"] = c.frame;
        if (c.paint2 >= 0) j["cars"].back()["paint2"] = c.paint2;
        if (c.paint3 >= 0) j["cars"].back()["paint3"] = c.paint3;
        if (!c.style.empty()) j["cars"].back()["style"] = c.style;
        if (c.look.any()) {
            const CarLook& l = c.look;
            nlohmann::json lj = nlohmann::json::object();
            if (l.rim >= 0) lj["rim"] = l.rim;
            if (l.rim_special) lj["rim_special"] = l.rim_special;
            if (l.strips) lj["strips"] = true;
            if (l.blackout) lj["blackout"] = true;
            if (l.tint) lj["tint"] = l.tint;
            if (l.bay >= 0) lj["bay"] = l.bay;
            if (l.bay_chrome) lj["bay_chrome"] = true;
            if (l.glow >= 0) lj["glow"] = l.glow;
            if (l.stripe >= 0) lj["stripe"] = l.stripe;
            if (l.inside >= 0) lj["inside"] = l.inside;
            j["cars"].back()["look"] = lj;
        }
        if (c.for_sale) j["cars"].back()["for_sale"] = true;
        if (c.parked > 0) j["cars"].back()["parked"] = c.parked;
        if (c.towed_by > 0) j["cars"].back()["towed_by"] = c.towed_by;
    }
    j["decals"] = nlohmann::json::array();
    for (const auto& d : decals) j["decals"].push_back({d.id, d.copies});
    return j;
}

std::optional<Mechanic> Mechanic::from_json(const json& j) {
    try {
        if (!j.is_object() || !j.contains("name")) return std::nullopt;
        Mechanic m;
        m.slot = std::clamp(j.value("slot", 0), 0, kMaxSlots - 1);
        m.name = j.value("name", std::string());
        m.skill = std::clamp(j.value("skill", 0), 0, 4);
        m.cash = j.value("cash", kStartCash);
        if (!std::isfinite(m.cash)) m.cash = 0;
        m.career_cars = j.value("career_cars", 0);
        m.work_time = std::max(0, j.value("work_time", 0));
        m.last_car_num = j.value("last_car_num", 0);
        m.job_request = j.value("job_request", 0);
        m.job = j.value("job", -1);
        m.job_start_cash = j.value("job_start_cash", 0.0f);
        m.job_spent = j.contains("job_spent") && j["job_spent"].is_number() ? j["job_spent"].get<float>()
                      : std::max(0.0f, m.job_start_cash - m.cash);  // 1.0-1.2 saves
        m.job_start_bin = parts_from(j, "job_start_bin");
        if (j.contains("random_job")) m.random_job = j["random_job"];
        m.random_done = std::max(0, j.value("random_done", 0));
        m.random_since_story = std::max(0, j.value("random_since_story", 0));
        m.story_roll = j.value("story_roll", 0.0f);
        if (!std::isfinite(m.story_roll)) m.story_roll = 0;
        m.rumour_act = std::clamp(j.value("rumour_act", -1), -1, 9);
        m.chapter2_opened = j.value("chapter2_opened", false);
        m.chapter3_opened = j.value("chapter3_opened", false);
        m.chapter4_opened = j.value("chapter4_opened", false);
        m.chapter5_opened = j.value("chapter5_opened", false);
        m.jobs_since_car = std::max(0, j.value("jobs_since_car", 0));
        if (j.contains("lot_spaces") && j["lot_spaces"].is_number_integer())
            m.lot_spaces = std::clamp(j["lot_spaces"].get<int>() / 4 * 4, 0, 12);
        if (j.contains("wrecks") && j["wrecks"].is_array())
            for (const auto& e : j["wrecks"]) {
                if (!e.is_object() || m.wrecks.size() >= 40) continue;
                YardWreck w;
                w.car_id = e.value("car", -1);
                w.slot = std::max(0, e.value("slot", 0));
                w.arrived = std::max(0, e.value("arrived", 0));
                w.rare = e.value("rare", false);
                if (e.contains("parts") && e["parts"].is_array())
                    for (const auto& pe : e["parts"]) if (pe.is_object()) {
                        OwnedPart p = part_from(pe);
                        if (p.id >= 0) w.parts.push_back(p);
                    }
                if (w.car_id >= 0) m.wrecks.push_back(std::move(w));
            }
        m.yard_jobs = std::max(0, j.value("yard_jobs", 0));
        m.yard_stamp = std::max(0, j.value("yard_stamp", 0));
        m.yard_seen = std::max(0, j.value("yard_seen", 0));
        m.yard_day = std::clamp(j.value("yard_day", 0), 0, 4);
        m.truck_bays = std::clamp(j.value("truck_bays", 4), 4, 10);
        if (j.contains("show_cars") && j["show_cars"].is_array())
            for (const auto& e : j["show_cars"])
                if (e.is_number_integer() && m.show_cars.size() < 5) m.show_cars.push_back(e.get<int>());
        if (j.contains("ty_sold") && j["ty_sold"].is_array())
            for (const auto& e : j["ty_sold"])
                if (e.is_array() && e.size() == 2 && e[0].is_number_integer() && e[1].is_number_integer())
                    m.ty_sold.push_back({e[0].get<int>(), e[1].get<int>()});
        if (j.contains("sell_pile") && j["sell_pile"].is_array())
            for (const auto& e : j["sell_pile"]) {
                if (!e.is_object()) continue;
                SellItem it;
                it.part = part_from(e);
                it.keep_ok = e.value("keep_ok", false);
                if (e.contains("job") && e["job"].is_number_integer()) it.job = e["job"].get<int>();
                if (e.contains("job_bay") && e["job_bay"].is_number_integer()) it.job_bay = e["job_bay"].get<int>();
                if (it.part.id >= 0 && it.part.car_id >= 0 && m.sell_pile.size() < 12) m.sell_pile.push_back(it);  // sellpile::kCap
            }
        if (j.contains("store_level") && j["store_level"].is_number_integer()) m.store_level = std::clamp(j["store_level"].get<int>(), 0, 5);
        if (j.contains("store_low") && j["store_low"].is_number_integer()) m.store_low = std::clamp(j["store_low"].get<int>(), 0, 4);
        if (j.contains("store") && j["store"].is_array())
            for (const auto& e : j["store"]) {
                if (!e.is_object()) continue;
                StoredPart it;
                it.part = part_from(e);
                it.stored_at = std::max(0, e.value("stored_at", 0));
                it.from = e.value("from", std::string("bin"));
                it.keep = e.value("keep", false);
                it.job = e.value("job", -1);
                it.job_bay = e.value("job_bay", -1);
                it.cars = e.value("cars", 0);
                it.rusted = e.value("rusted", false);
                if (it.part.id >= 0 && it.part.car_id >= 0) m.store.push_back(it);
            }
        if (j.contains("job_taken") && j["job_taken"].is_array())
            for (const auto& e : j["job_taken"]) {
                if (!e.is_object()) continue;
                StoredPart it;
                it.part = part_from(e);
                it.stored_at = std::max(0, e.value("stored_at", 0));
                it.from = e.value("from", std::string("bin"));
                it.keep = e.value("keep", false);
                it.job = e.value("job", -1);
                it.job_bay = e.value("job_bay", -1);
                it.cars = e.value("cars", 0);
                it.rusted = e.value("rusted", false);
                if (it.part.id >= 0 && it.part.car_id >= 0 && it.job >= 0) m.job_taken.push_back(it);
            }
        if (j.contains("store_racks") && j["store_racks"].is_array())
            for (const auto& e : j["store_racks"])
                if (e.is_array() && e.size() == 3 && e[0].is_number_integer() && e[1].is_number_integer() && e[2].is_number_integer())
                    m.store_racks.push_back({e[0].get<int>(), e[1].get<int>(), e[2].get<int>() & 3});
        if (j.contains("store_notes") && j["store_notes"].is_array())
            for (const auto& e : j["store_notes"]) {
                if (!e.is_object()) continue;
                StoreNote n;
                n.who = e.value("who", std::string());
                n.text = e.value("text", std::string());
                n.part = e.value("part", std::string());
                n.job = e.value("job", 0);
                n.state = std::clamp(e.value("state", 0), 0, 5);
                n.reply = e.value("reply", std::string());
                n.car_id = e.value("car", -1);
                n.part_id = e.value("part_id", -1);
                n.asked = e.value("asked", 0);
                n.price = e.value("price", 0);
                n.fresh = e.value("fresh", false);
                if (!n.text.empty()) m.store_notes.push_back(n);
            }
        if (j.contains("wishlist") && j["wishlist"].is_array())
            for (const auto& e : j["wishlist"]) {
                if (!e.is_object()) continue;
                WishPart w;
                w.car_id = e.value("car", -1);
                w.part_id = e.value("part", -1);
                w.told = e.value("told", std::string());
                if (w.car_id >= 0 && w.part_id >= 0) m.wishlist.push_back(w);
            }
        if (j.contains("diag_comeback") && j["diag_comeback"].is_object()) m.diag_comeback = j["diag_comeback"];
        if (j.contains("jobs_since_diag") && j["jobs_since_diag"].is_number_integer())
            m.jobs_since_diag = std::clamp(j["jobs_since_diag"].get<int>(), 0, 99);
        if (j.contains("jobs_since_buyer") && j["jobs_since_buyer"].is_number_integer())
            m.jobs_since_buyer = std::max(0, j["jobs_since_buyer"].get<int>());
        if (j.contains("buyer_deal") && j["buyer_deal"].is_object()) m.buyer_deal = j["buyer_deal"];
        if (j.contains("talk") && j["talk"].is_object()) m.talk = j["talk"];
        m.jobs_since_special = std::max(0, j.value("jobs_since_special", 10));
        m.story_cars = std::max(0, j.value("story_cars", 0));
        m.reward_cars = std::max(0, j.value("reward_cars", 0));
        m.job_paint = j.value("job_paint", -1);
        m.job_worn = std::clamp(j.value("job_worn", -1), -1, 3);
        m.job_finish = std::clamp(j.value("job_finish", -1), -1, 63);
        m.job_style = std::clamp(j.value("job_style", -1), -1, 63);
        if (j.contains("job_decals") && j["job_decals"].is_array())
            for (const auto& d : j["job_decals"])
                if (d.is_array() && d.size() == 2 && d[0].is_number_integer() && d[1].is_number_integer())
                    m.job_decals.push_back({d[0].get<int>(), d[1].get<int>()});
        m.job_start_time = std::max(0, j.value("job_start_time", 0));
        if (j.contains("new_unlocks") && j["new_unlocks"].is_array())
            for (const auto& t : j["new_unlocks"]) if (t.is_string()) m.new_unlocks.push_back(t.get<std::string>());
        if (j.contains("unlocks") && j["unlocks"].is_array())
            for (const auto& t : j["unlocks"]) if (t.is_string()) m.unlocks.push_back(t.get<std::string>());
        if (j.contains("paints") && j["paints"].is_array())
            for (const auto& t : j["paints"]) if (t.is_string()) m.paints.push_back(t.get<std::string>());
        if (j.contains("my_colors") && j["my_colors"].is_array())
            for (const auto& t : j["my_colors"])
                if (t.is_array() && t.size() == 3 && t[0].is_number() && t[1].is_number() && t[2].is_number() && m.my_colors.size() < 12)
                    m.my_colors.push_back({std::clamp(t[0].get<float>(), 0.0f, 1.0f), std::clamp(t[1].get<float>(), 0.0f, 1.0f),
                                           std::clamp(t[2].get<float>(), 0.0f, 1.0f)});
        if (j.contains("stats") && j["stats"].is_object())
            for (const auto& [k, v] : j["stats"].items())
                if (v.is_number() && std::isfinite(v.get<double>()))  // old saves: "colour:N" is now "color:N"
                    m.stats[k.rfind("colour:", 0) == 0 ? "color:" + k.substr(7) : k] += v.get<double>();
        m.sandbox = j.value("sandbox", false);
        m.owner = j.value("owner", false);
        if (j.contains("crew") && j["crew"].is_object()) m.crew = j["crew"];
        if (j.contains("money") && j["money"].is_object()) m.money = j["money"];
        if (j.contains("haul") && j["haul"].is_object()) m.haul = j["haul"];
        if (j.contains("office") && j["office"].is_object()) m.office = j["office"];
        if (j.contains("staff") && j["staff"].is_array())
            for (const auto& sj : j["staff"]) {
                Staff st = Staff::from_json(sj);
                if (!st.id.empty()) m.staff.push_back(std::move(st));
            }
        if (j.contains("bills") && j["bills"].is_object()) {
            const auto& b = j["bills"];
            ShopBills& o = m.bills;
            o.owed = std::max(0.0f, b.value("owed", 0.0f));
            if (!std::isfinite(o.owed)) o.owed = 0;
            o.late_since = std::max(0, b.value("late_since", 0));
            o.fee_charged = b.value("fee", false);
            o.power_cut = b.value("power_cut", false);
            o.seized = b.value("seized", false);
            o.meeting = b.value("meeting", false);
            o.last_chance_used = b.value("last_chance", false);
            o.loan = std::max(0.0f, b.value("loan", 0.0f));
            if (!std::isfinite(o.loan)) o.loan = 0;
            o.over = b.value("over", false);
            o.fresh_starts = std::max(0, b.value("fresh_starts", 0));
        }
        m.bays = std::clamp(j.value("bays", 1), 1, 5);
        m.bike_bay = j.value("bike_bay", -1);
        if (m.bike_bay < 1 || m.bike_bay >= m.bays) m.bike_bay = -1;
        if (m.bike_bay < 0) m.bays = std::min(m.bays, 4);
        m.bay = std::clamp(j.value("bay", 0), 0, m.bays - 1);
        if (j.contains("bay_jobs") && j["bay_jobs"].is_array())
            for (const auto& b : j["bay_jobs"]) {
                if (!b.is_object() || int(m.bay_jobs.size()) >= m.bays) continue;
                BayJob bj;
                bj.job = b.value("job", -1);
                if (b.contains("random_job") && b["random_job"].is_object()) bj.random_job = b["random_job"];
                bj.spent = b.value("spent", 0.0f);
                if (!std::isfinite(bj.spent)) bj.spent = 0;
                bj.start_bin = parts_from(b, "start_bin");
                bj.start_time = std::max(0, b.value("start_time", 0));
                bj.paint = b.value("paint", -1);
                bj.worn = std::clamp(b.value("worn", -1), -1, 3);
                bj.finish = std::clamp(b.value("finish", -1), -1, 63);
                bj.style = std::clamp(b.value("style", -1), -1, 63);
                if (b.contains("decals") && b["decals"].is_array())
                    for (const auto& d : b["decals"])
                        if (d.is_array() && d.size() == 2 && d[0].is_number_integer() && d[1].is_number_integer())
                            bj.decals.push_back({d[0].get<int>(), d[1].get<int>()});
                m.bay_jobs.push_back(std::move(bj));
            }
        m.bay_jobs.resize(size_t(m.bays));
        m.cal_day = std::max(0, j.value("cal_day", 0));
        m.cal_pc_month = std::clamp(j.value("cal_pc_month", 0), 0, 12);
        if (j.contains("dates") && j["dates"].is_object())
            for (const auto& [k, v] : j["dates"].items())
                if (v.is_string()) m.dates[k] = v.get<std::string>();
        if (j.contains("dyno_wall")) m.dyno_wall = dyno_wall_from_json(j["dyno_wall"]);
        if (j.contains("pull_wall"))
            for (const auto& b : dyno_wall_from_json(j["pull_wall"])) pull_wall_add(m.pull_wall, b);
        if (j.contains("titles") && j["titles"].is_array())
            for (const auto& t : j["titles"]) if (t.is_string()) m.titles.push_back(t.get<std::string>());
        if (j.contains("shown_title") && j["shown_title"].is_string()) m.shown_title = j["shown_title"].get<std::string>();
        if (j.contains("completed_jobs") && j["completed_jobs"].is_array()) {
            size_t i = 0;
            for (const auto& w : j["completed_jobs"])
                if (i < m.completed_jobs.size() && w.is_number_unsigned()) m.completed_jobs[i++] = w.get<uint32_t>();
        }
        if (j.contains("banks") && j["banks"].is_array())
            for (const auto& b : j["banks"])
                if (b.is_object()) m.banks.push_back(PartsBank{b.value("car", -1), parts_from(b, "bin"), parts_from(b, "yard"), b.value("kit", false)});
        if (j.contains("cars") && j["cars"].is_array())
            for (const auto& c : j["cars"]) {
                if (!c.is_object()) continue;
                OwnedCar o;
                o.car_id = c.value("car", -1);
                o.in_workshop = c.value("in_workshop", false);
                o.repair_time = c.value("repair_time", 0);
                o.repair_cost = c.value("repair_cost", 0.0f);
                o.purchase_cost = c.value("purchase_cost", 0.0f);
                o.career_num = c.value("career_num", 0);
                o.paint = c.value("paint", 0);
                o.finish = std::clamp(c.value("finish", 0), 0, 13);
                o.worn = std::clamp(c.value("worn", 0), 0, 3);
                o.job_car = c.value("job_car", false);
                o.complete_shown = c.value("complete_shown", false);
                o.parked_bay = std::clamp(c.value("parked_bay", -1), -1, 4);  // 4 full bays + the Bike Bay = index 4
                o.kit = c.value("kit", false);
                if (c.contains("dyno")) o.dyno = dyno_from_json(c["dyno"]);
                o.dyno_runs = std::max(0, c.value("dyno_runs", 0));
                o.dyno_best = std::clamp(c.value("dyno_best", 0), 0, 5000);
                if (c.contains("log") && c["log"].is_array())
                    for (const auto& e : c["log"])
                        if (e.is_array() && e.size() == 3 && e[0].is_number_integer() && e[1].is_string() && e[2].is_string())
                            o.log.push_back({std::max(0, e[0].get<int>()), e[1].get<std::string>(), e[2].get<std::string>()});
                if (c.contains("log_snap") && c["log_snap"].is_object()) {
                    const json& s = c["log_snap"];
                    LogSnap& t = o.log_snap;
                    t.set = true;
                    if (s.contains("parts") && s["parts"].is_array())
                        for (const auto& p : s["parts"])
                            if (p.is_array() && p.size() == 4 && p[0].is_number_integer() && p[1].is_number_integer() &&
                                p[2].is_number_integer() && p[3].is_number_integer())
                                t.parts.push_back({p[0].get<int>(), p[1].get<int>(), p[2].get<int>(), p[3].get<int>()});
                    t.paint = s.value("paint", 0);
                    t.paint2 = s.value("paint2", -1);
                    t.finish = s.value("finish", 0);
                    t.worn = s.value("worn", 0);
                    t.frame = s.value("frame", -1);
                    t.dyno_best = s.value("dyno_best", 0);
                    t.style = s.contains("style") && s["style"].is_string() ? s["style"].get<std::string>() : std::string();
                }
                o.show_trophies = std::clamp(c.value("show_trophies", 0), 0, 9999);
                o.show_best = std::clamp(c.value("show_best", 0), 0, 100);
                o.frame = std::max(-1, c.value("frame", -1));
                o.paint2 = std::max(-1, c.value("paint2", -1));
                o.paint3 = std::max(-1, c.value("paint3", -1));
                o.style = c.value("style", std::string());
                if (o.style.size() > 40) o.style.clear();
                if (c.contains("look") && c["look"].is_object()) {
                    const auto& lj = c["look"];
                    o.look.rim = std::max(-1, lj.value("rim", -1));
                    o.look.rim_special = std::clamp(lj.value("rim_special", 0), 0, 4);
                    o.look.strips = lj.value("strips", false);
                    o.look.blackout = lj.value("blackout", false);
                    o.look.tint = std::clamp(lj.value("tint", 0), 0, 3);
                    o.look.bay = std::max(-1, lj.value("bay", -1));
                    o.look.bay_chrome = lj.value("bay_chrome", false);
                    o.look.glow = std::max(-1, lj.value("glow", -1));
                    o.look.stripe = std::max(-1, lj.value("stripe", -1));
                    o.look.inside = std::max(-1, lj.value("inside", -1));
                }
                o.for_sale = c.contains("for_sale") && c["for_sale"].is_boolean() && c["for_sale"].get<bool>();
                if (c.contains("parked") && c["parked"].is_number_integer()) o.parked = std::clamp(c["parked"].get<int>(), 0, 99);
                if (c.contains("towed_by") && c["towed_by"].is_number_integer()) o.towed_by = std::max(0, c["towed_by"].get<int>());
                o.parts = parts_from(c, "parts");
                if (auto v = c.find("view"); v != c.end() && v->is_array() && v->size() == 4 && (*v)[2].is_number() &&
                                             (*v)[2].get<float>() > 0) {
                    o.view_yaw = (*v)[0].is_number() ? (*v)[0].get<float>() : 0;
                    o.view_pitch = (*v)[1].is_number() ? (*v)[1].get<float>() : 0;
                    o.view_dist = (*v)[2].get<float>();
                    o.view_tab = (*v)[3].is_number_integer() ? std::clamp((*v)[3].get<int>(), 0, 3) : 0;
                }
                m.cars.push_back(std::move(o));
            }
        if (j.contains("decals") && j["decals"].is_array())
            for (const auto& d : j["decals"])
                if (d.is_array() && d.size() == 2 && d[0].is_number_integer() && d[1].is_number_integer() && d[1].get<int>() > 0)
                    m.decals.push_back({d[0].get<int>(), d[1].get<int>()});
        return m;
    } catch (const json::exception&) {
        return std::nullopt;
    }
}

namespace {

// Tagged tree helpers: a node is {"tag": n, "value": ...}.
const json* child(const json& list, int tag) {
    if (!list.is_array()) return nullptr;
    for (const auto& r : list)
        if (r.is_object() && r.value("tag", -1) == tag) return &r["value"];
    return nullptr;
}
int int_of(const json& list, int tag, int def = 0) {
    const json* v = child(list, tag);
    return v && v->is_number() ? v->get<int>() : def;
}
float float_of(const json& list, int tag, float def = 0) {
    const json* v = child(list, tag);
    return v && v->is_number() ? v->get<float>() : def;
}
OwnedPart tagged_part(const json& list) {
    OwnedPart p;
    p.id = int_of(list, tag::PART_ID, -1);
    p.car_id = int_of(list, tag::PART_AUTOID, -1);
    p.condition = std::clamp(int_of(list, tag::PART_CONDITION, 3), 0, 3);
    p.wiggle = float_of(list, tag::PART_VALUEWIGGLE);
    return p;
}

}  // namespace

std::optional<Mechanic> Mechanic::from_tagged(const json& tree) {
    // file root (MECHANICFILE) > MECHANIC block
    const json* root = child(tree, tag::MECHANICFILE);
    const json* mech = root ? child(*root, tag::MECHANIC) : nullptr;
    if (!mech || !mech->is_array()) return std::nullopt;
    Mechanic m;
    if (const json* n = child(*mech, tag::MECH_NAME); n && n->is_string()) m.name = n->get<std::string>();
    m.slot = std::clamp(int_of(*mech, tag::MECH_ID), 0, kMaxSlots - 1);
    m.skill = std::clamp(int_of(*mech, tag::MECH_SKILLINDEX), 0, 4);
    m.cash = float_of(*mech, tag::MECH_CASH, kStartCash);
    m.career_cars = int_of(*mech, tag::MECH_TOTALCAREERAUTOS);
    m.work_time = int_of(*mech, tag::MECH_TOTALWORKTIME);
    m.last_car_num = int_of(*mech, tag::MECH_LASTAUTONUM);
    m.job_request = int_of(*mech, tag::MECH_AUTOJOBREQUEST);
    if (const json* bits = child(*mech, tag::MECH_COMPLETEDJOBS); bits && bits->is_object() && bits->contains("ints")) {
        size_t i = 0;
        for (const auto& w : (*bits)["ints"])
            if (i < m.completed_jobs.size()) m.completed_jobs[i++] = uint32_t(w.get<int64_t>());
    }
    for (const auto& r : *mech) {
        const int t = r.value("tag", -1);
        const json& v = r["value"];
        if (t == tag::MECH_PARTSBANK && v.is_array()) {
            PartsBank b{int_of(v, tag::PBANK_AUTOID, -1), {}, {}};
            for (const auto& e : v) {
                int et = e.value("tag", -1);
                if (et == tag::PBANK_INBINPART) b.bin.push_back(tagged_part(e["value"]));
                if (et == tag::PBANK_INYARDPART) b.yard.push_back(tagged_part(e["value"]));
            }
            m.banks.push_back(std::move(b));
        } else if (t == tag::MECH_AUTO && v.is_array()) {
            OwnedCar c;
            c.car_id = int_of(v, tag::CAR_ID, -1);
            c.in_workshop = int_of(v, tag::CAR_ISTOP) != 0;
            c.repair_time = int_of(v, tag::CAR_REPAIRTIME);
            c.repair_cost = float_of(v, tag::CAR_REPAIRCOST);
            c.purchase_cost = float_of(v, tag::CAR_PURCHASECOST);
            c.career_num = int_of(v, tag::CAR_CAREERNUM);
            c.paint = int_of(v, tag::CAR_PAINTONTEX);
            for (const auto& e : v)
                if (e.value("tag", -1) == tag::CAR_PART) c.parts.push_back(tagged_part(e["value"]));
            m.cars.push_back(std::move(c));
        } else if (t == tag::MECH_DECAL && v.is_array()) {
            int copies = int_of(v, tag::DECAL_COPIES);
            if (copies > 0) m.decals.push_back({int_of(v, tag::DECAL_ID, -1), copies});
        }
    }
    // The original keeps the car on the floor first; make sure one is marked when it owns any.
    if (!m.cars.empty() && !m.workshop_car()) m.cars.front().in_workshop = true;
    return m;
}

std::string format_time(int seconds) {
    seconds = std::max(0, seconds);
    char buf[32];
    std::snprintf(buf, sizeof buf, "%02d:%02d:%02d", seconds / 3600, seconds / 60 % 60, seconds % 60);
    return buf;
}

std::string format_time_words(int seconds) {
    seconds = std::max(0, seconds);
    int h = seconds / 3600, m = seconds / 60 % 60, sec = seconds % 60;
    std::string out;
    if (h) out += std::to_string(h) + (h < 2 ? " hour and " : " hours and ");
    if (m) out += std::to_string(m) + (m < 2 ? " minute and " : " minutes and ");
    out += std::to_string(sec) + (sec < 2 ? " second" : " seconds");
    return out;
}

std::string format_cash(float cash) {
    const bool neg = cash < 0;
    long long cents = std::llround(std::fabs(double(cash)) * 100.0);
    std::string whole = std::to_string(cents / 100);
    for (int i = int(whole.size()) - 3; i > 0; i -= 3) whole.insert(size_t(i), ",");
    char frac[8];
    std::snprintf(frac, sizeof frac, ".%02lld", cents % 100);
    return std::string(neg ? "-$" : "$") + whole + frac;
}

std::string clean_mechanic_name(const std::string& s) {
    static const std::string ok = "!$()-=:?,./";
    std::string out;
    for (unsigned char c : s) {
        if (out.size() >= 20) break;
        if (std::isalnum(c) || c == ' ' || ok.find(char(c)) != std::string::npos) out += char(c);
    }
    return out;
}

namespace {
std::optional<Mechanic> read_mechanic(const std::filesystem::path& p) {
    std::ifstream f(p, std::ios::binary);
    if (!f) return std::nullopt;
    json j = json::parse(f, nullptr, false);
    if (j.is_discarded() || !j.is_object()) return std::nullopt;
    auto m = Mechanic::from_json(j);
    if (m && m->name.empty()) return std::nullopt;
    return m;
}
}  // namespace

void Roster::load() {
    recovered_.clear();
    for (int i = 0; i < Mechanic::kMaxSlots; ++i) {
        slots_[size_t(i)].reset();
        std::error_code ec;
        if (!std::filesystem::exists(file(i), ec)) continue;
        auto m = read_mechanic(file(i));
        if (!m && rescue(i)) m = read_mechanic(file(i));
        if (m) {
            m->slot = i;
            slots_[size_t(i)] = std::move(*m);
        }
    }
}

bool Roster::rescue(int slot) {
    namespace fs = std::filesystem;
    std::error_code ec;
    const fs::path live = file(slot);
    std::vector<std::pair<std::string, fs::path>> tries;  // where from (for the message), the copy's save
    tries.push_back({"", fs::path(live) += ".prev"});
    const fs::path saves = dir_ / "saves" / std::to_string(slot);
    for (const auto& id : save_ids()) tries.push_back({id, saves / id / "save.json"});
    for (const auto& [id, p] : tries) {
        auto m = read_mechanic(p);
        if (!m) continue;
        fs::path damaged = live;
        damaged += ".damaged";
        fs::remove(damaged, ec);
        fs::rename(live, damaged, ec);
        bool ok = false;
        std::string when;
        if (id.empty()) ok = fs::copy_file(p, live, fs::copy_options::overwrite_existing, ec);
        else {
            ok = load_copy(u8str(dir_), slot, id);  // puts its car paint back too
            for (const auto& si : list_saves(u8str(dir_), slot)) if (si.id == id) when = si.when;
        }
        if (!ok) { fs::rename(damaged, live, ec); continue; }
        std::string from = id.empty() ? "the save before it" : id.rfind("auto", 0) == 0 ? "an autosave" : "a save slot";
        if (!when.empty()) from += " from " + when;
        recovered_.push_back(m->name + "'s save could not be read, so " + from + " was loaded.");
        SDL_Log("saves: slot %d damaged, rescued from %s (bad copy kept as %s)", slot, u8str(p).c_str(), u8str(damaged).c_str());
        return true;
    }
    SDL_Log("saves: slot %d damaged and no good copy found", slot);
    return false;
}

Mechanic* Roster::create(int slot, const std::string& name) {
    if (slot < 0 || slot >= Mechanic::kMaxSlots || slots_[size_t(slot)]) return nullptr;
    Mechanic m;
    m.slot = slot;
    m.name = clean_mechanic_name(name);
    if (m.name.empty()) return nullptr;
    slots_[size_t(slot)] = std::move(m);
    save(*slots_[size_t(slot)]);
    return &*slots_[size_t(slot)];
}

bool Roster::save(const Mechanic& m) const {
    std::error_code ec;
    std::filesystem::create_directories(dir_, ec);
    const auto path = file(m.slot);
    auto tmp = path;
    tmp += ".tmp";
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        if (!f) { error_ = "can't write " + u8str(tmp); return false; }
        f << m.to_json().dump(1, ' ', false, nlohmann::json::error_handler_t::replace);
        if (!f) { error_ = "can't write " + u8str(tmp); return false; }
    }
    {   // check the new file reads back before it replaces the old one (gap check P4)
        std::ifstream back(tmp, std::ios::binary);
        if (!back || json::parse(back, nullptr, false).is_discarded()) { error_ = "save check failed for " + u8str(tmp); return false; }
    }
    if (std::filesystem::exists(path, ec)) {  // keep the save before this one as <slot>.json.prev
        auto prev = path;
        prev += ".prev";
        std::filesystem::copy_file(path, prev, std::filesystem::copy_options::overwrite_existing, ec);
        ec.clear();
    }
    std::filesystem::rename(tmp, path, ec);  // replace in one step, so a crash never leaves half a save
    if (ec) { error_ = "can't save " + u8str(path) + ": " + ec.message(); return false; }
    return true;
}

void Roster::remove(int slot) {
    if (slot < 0 || slot >= Mechanic::kMaxSlots) return;
    std::error_code ec;
    std::filesystem::remove(file(slot), ec);
    for (const char* ext : {".prev", ".damaged"}) {
        auto p = file(slot);
        p += ext;
        std::filesystem::remove(p, ec);
    }
    std::filesystem::remove_all(dir_ / "saves" / std::to_string(slot), ec);  // its autosaves and save slots (saves.h)
    // ...and its car paint (paint/<slot>-<car>.png and the layer / finish files): a new mechanic in this row starts
    // at car 1 again and used to get the deleted one's paint on its first cars
    const std::string mine = std::to_string(slot) + "-";
    std::vector<std::filesystem::path> gone;
    for (std::filesystem::directory_iterator it(dir_ / "paint", ec), end; !ec && it != end; it.increment(ec))
        if (u8str(it->path().filename()).rfind(mine, 0) == 0) gone.push_back(it->path());
    for (const auto& p : gone) std::filesystem::remove(p, ec);
    slots_[size_t(slot)].reset();
}

int title_rank(const std::string& title) {
    return title == "The Car Whisperer" ? 3 : 2;  // rare drops above the story's titles
}

std::string title_on_show(const Mechanic& m) {
    if (!m.shown_title.empty() && std::find(m.titles.begin(), m.titles.end(), m.shown_title) != m.titles.end()) return m.shown_title;
    std::string best;
    int rank = -1;
    for (const auto& t : m.titles)  // newest last: an equal one later takes over, a lesser one never does
        if (title_rank(t) >= rank) { rank = title_rank(t); best = t; }
    return best;
}

void restart_job_cash(Mechanic& m, bool overhauled) {
    if (overhauled) m.cash += m.job_spent;
    else m.cash = m.job_start_cash;  // the 1999 rule
    m.job_spent = 0;
    m.job_start_cash = m.cash;
}

}  // namespace gh
