#include "jobs.h"

#include <algorithm>

#include "mechanic.h"
#include "tags.h"

namespace gh {

using nlohmann::json;

std::string Job::request() const {
    for (const auto& p : phases)
        if (p.type == 0) return p.text;
    return {};
}

std::vector<const JobPhase*> Job::hints() const {
    std::vector<const JobPhase*> out;
    for (const auto& p : phases)
        if (p.type == 1) out.push_back(&p);
    return out;
}

const JobPhase* Job::thanks() const {
    for (const auto& p : phases)
        if (p.type == 2) return &p;
    return nullptr;
}

std::string Job::difficulty() const {
    static const char* names[4] = {"Easy", "Medium", "Hard", "Expert"};
    return names[std::clamp(anxiety, 0, 3)];
}

namespace {

int ival(const json& v, int def = 0) { return v.is_number() ? v.get<int>() : def; }

JobReq req_of(const json& list) {
    JobReq r;
    if (!list.is_array()) return r;
    for (const auto& f : list) {
        int t = f.value("tag", -1);
        const json& v = f["value"];
        if (t == tag::JS_TYPE) r.type = ival(v);
        if (t == tag::JS_SUBJECT) r.subject = ival(v);
        if (t == tag::JS_CONDITION) r.condition = ival(v, 3);
    }
    return r;
}

}  // namespace

std::vector<Job> load_jobs(const AssetPack& pack) {
    std::vector<Job> jobs;
    for (const auto& folder : pack.list("jobs")) {
        std::string rel = "jobs/" + folder + "/" + folder + ".jpk.json";
        if (!pack.exists(rel)) continue;
        auto j = pack.load_json(rel);
        if (!j || !j->is_array() || j->empty()) continue;
        const json& root = (*j)[0]["value"];
        if (!root.is_array()) continue;
        std::vector<std::string> images;
        for (const auto& r : root)
            if (r.value("tag", -1) == tag::JOBPHASEIMAGE && r["value"].is_object())
                images.push_back("jobs/" + folder + "/" + r["value"].value("image", std::string()));
        for (const auto& r : root) {
            if (r.value("tag", -1) != tag::JOBDATA || !r["value"].is_array()) continue;
            Job job;
            job.images = images;
            for (const auto& f : r["value"]) {
                int t = f.value("tag", -1);
                const json& v = f["value"];
                switch (t) {
                    case tag::JOB_ID: job.id = ival(v, -1); break;
                    case tag::JOB_CARID: job.car_id = ival(v, -1); break;
                    case tag::JOB_ANXIETY: job.anxiety = ival(v); break;
                    case tag::JOB_FEE: job.fee = v.is_number() ? v.get<float>() : 0; break;
                    case tag::JOB_CARCOLOR:
                        if (v.is_object() && v.contains("floats") && v["floats"].size() == 3)
                            for (size_t i = 0; i < 3; ++i) job.color[i] = v["floats"][i].get<float>();
                        break;
                    case tag::JOB_LEGALMODES:
                        if (v.is_object() && v.contains("ints") && v["ints"].size() == 4)
                            for (size_t i = 0; i < 4; ++i) job.legal[i] = v["ints"][i].get<int>() != 0;
                        break;
                    case tag::JOB_ALLOWCUSTOMPARTS: job.allow_custom = ival(v) != 0; break;
                    case tag::JOB_PHASE: {
                        JobPhase p;
                        if (v.is_array())
                            for (const auto& x : v) {
                                int xt = x.value("tag", -1);
                                if (xt == tag::JP_TYPE) p.type = ival(x["value"]);
                                if (xt == tag::JP_TEXT && x["value"].is_string()) p.text = x["value"].get<std::string>();
                                if (xt == tag::JP_IMAGEINDEX) p.image = ival(x["value"]);
                            }
                        job.phases.push_back(std::move(p));
                        break;
                    }
                    case tag::JOB_STARTSTAT: job.start.push_back(req_of(v)); break;
                    case tag::JOB_COMPLETESTAT: job.complete.push_back(req_of(v)); break;
                    default: break;
                }
            }
            if (job.id >= 0) jobs.push_back(std::move(job));
        }
    }
    std::sort(jobs.begin(), jobs.end(), [](const Job& a, const Job& b) { return a.id < b.id; });
    return jobs;
}

void setup_job_car(const Job& job, Auto& car) {
    car.fill_stock(3);
    for (const auto& r : job.start) {
        if (r.type == 1) {
            for (const auto& f : car.fitted()) {
                const PartDef* d = car.def().part(f.id);
                // Accessories (PD_SPECIAL 4) and custom parts are left alone, like the original (0x40a5xx).
                // Enhanced: a story job about the body (rust, dents) leaves the added INTERIOR tab parts alone; the
                // job's budget was set before they existed.
                if (d && d->kit && r.subject == int(Region::body) && car.def().is_interior(d->mesh)) continue;
                if (d && d->special != 4 && !d->custom && (r.subject == 0 || int(d->region) == r.subject)) car.find(f.id)->condition = std::clamp(r.condition, 0, 3);
            }
        }
    }
    std::vector<FittedPart> parts = car.fitted();
    for (int id : job.has) {  // Chapter 2: parts the customer already had put on (a Hemi, a convertible top)
        const PartDef* d = car.def().part(id);
        if (!d || std::any_of(parts.begin(), parts.end(), [&](const FittedPart& f) { return f.id == id; })) continue;
        if (d->mutex)
            parts.erase(std::remove_if(parts.begin(), parts.end(), [&](const FittedPart& f) {
                const PartDef* o = car.def().part(f.id);
                return o && (o->mutex & d->mutex);
            }), parts.end());
        FittedPart f;
        f.id = id;
        f.condition = 3;
        parts.push_back(f);
    }
    for (const auto& r : job.start) {
        if (r.type != 0) continue;
        auto it = std::find_if(parts.begin(), parts.end(), [&](const FittedPart& f) { return f.id == r.subject; });
        if (it == parts.end()) continue;
        if (r.condition < 0) parts.erase(it);
        else it->condition = std::clamp(r.condition, 0, 3);
    }
    // Chapter 2 jobs: parts that sat on a part swapped out or missing go with it (the old crankshaft doesn't
    // float on a Hemi). The original's own jobs list every missing part themselves.
    for (bool gone = job.id >= 100 && job.id < 5000; gone;) {
        gone = false;
        for (auto it = parts.begin(); it != parts.end(); ++it) {
            const PartDef* d = car.def().part(it->id);
            if (!d) continue;
            bool ok = true;
            for (int dep : d->attach_dep)
                ok = ok && std::any_of(parts.begin(), parts.end(), [&](const FittedPart& p) { return p.id == dep; });
            if (!ok) { parts.erase(it); gone = true; break; }
        }
    }
    car.set_fitted(parts);
}

EngineStart engine_start(const Auto& car) {
    bool starter = false;
    int sum = 0, n = 0;
    for (const auto& f : car.fitted()) {
        const PartDef* d = car.def().part(f.id);
        if (!d) continue;
        if (d->special == 2) starter = true;
        if (d->region == Region::engine) { sum += f.condition; ++n; }
    }
    if (!starter) return EngineStart::no_starter;
    if (!car_complete(car, 1) || n == 0 || sum / n < 2) return EngineStart::false_start;
    return EngineStart::runs;
}

bool car_complete(const Auto& car, int region) {
    // Like the original (0x443dc7): complete unless some stock part of the region is missing AND could be
    // fitted right now (can_attach, 0x4431cc). Parts that can't go on (an alternative is fitted, or they only
    // fit on a custom part that isn't there, like monster wheels on monster axles) don't count.
    const CarDef& def = car.def();
    for (const auto& p : def.parts) {
        if (p.custom || (region != 0 && int(p.region) != region)) continue;
        if (car.is_fitted(p.id)) continue;
        if (car.can_attach(p.id)) return false;
    }
    return true;
}

bool req_met(const JobReq& r, const Auto& car) {
    if (r.type == 0) {
        const FittedPart* f = car.find(r.subject);
        return f && f->condition >= r.condition;
    }
    if (!car_complete(car, r.subject)) return false;
    for (const auto& f : car.fitted()) {
        const PartDef* d = car.def().part(f.id);
        if (d && (r.subject == 0 || int(d->region) == r.subject) && f.condition < r.condition) return false;
    }
    return true;
}

bool job_done(const Job& job, const Auto& car) {
    for (const auto& r : job.complete)
        if (!req_met(r, car)) return false;
    return true;
}

std::vector<int> parts_to_order(const Job& job, const Auto& car, const std::vector<FittedPart>& bin) {
    const CarDef& def = car.def();
    std::vector<int> want;  // ids, may repeat
    auto in_bin = [&](int id, int cond) {
        for (const auto& b : bin) if (b.id == id && b.condition >= cond) return true;
        return false;
    };
    for (const auto& r : job.complete) {
        if (r.type == 0) {
            const FittedPart* f = car.find(r.subject);
            if ((!f || f->condition < r.condition) && !in_bin(r.subject, r.condition) && def.part(r.subject)) want.push_back(r.subject);
            continue;
        }
        // Worn fitted parts of the region, then what is missing: fit stock parts on a copy until nothing more goes on.
        for (const auto& f : car.fitted()) {
            const PartDef* d = def.part(f.id);
            if (d && (r.subject == 0 || int(d->region) == r.subject) && f.condition < r.condition && !in_bin(f.id, r.condition))
                want.push_back(f.id);
        }
        Auto sim = car;
        for (bool more = true; more;) {
            more = false;
            for (const auto& p : def.parts) {
                if (p.custom || (r.subject != 0 && int(p.region) != r.subject) || sim.is_fitted(p.id)) continue;
                if (!sim.attach(p.id, 3)) continue;
                more = true;
                if (!in_bin(p.id, r.condition)) want.push_back(p.id);
            }
        }
    }
    std::vector<int> out;
    for (const auto& p : def.parts)
        if (std::find(want.begin(), want.end(), p.id) != want.end()) out.push_back(p.id);
    return out;
}

const Job* next_job(const std::vector<Job>& jobs, const Mechanic& m, const std::vector<CarInfo>& cars) {
    for (const auto& j : jobs)
        if (!m.job_done(j.id) && find_car(cars, j.car_id)) return &j;
    return nullptr;
}

const Job* find_job(const std::vector<Job>& jobs, int id) {
    for (const auto& j : jobs)
        if (j.id == id) return &j;
    return nullptr;
}

}  // namespace gh
