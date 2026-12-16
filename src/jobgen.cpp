#include <array>
#include "jobgen.h"

#include "economy.h"
#include "kinds.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <set>
#include <sstream>

#include "autocar.h"

namespace gh {

namespace {

std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
}

// Every "quoted" string on the line, in order.
std::vector<std::string> quoted_strings(const std::string& line) {
    std::vector<std::string> out;
    size_t p = 0;
    while ((p = line.find('"', p)) != std::string::npos) {
        size_t q = line.find('"', p + 1);
        if (q == std::string::npos) break;
        out.push_back(line.substr(p + 1, q - p - 1));
        p = q + 1;
    }
    return out;
}

size_t pick(size_t n, const JobRandom& rnd) { return n ? std::min(n - 1, size_t(rnd() * float(n))) : 0; }

const char* kRegionKeys[4] = {"Complete", "Engine", "Body", "RGear"};

}  // namespace

bool parse_comments(const std::string& text, CommentBook& book) {
    book = CommentBook{};
    std::istringstream in(text);
    std::string line;
    CommentBook::Customer* cust = nullptr;
    while (std::getline(in, line)) {
        line = trim(line);
        if (line.empty() || line[0] == ';') continue;
        auto q = quoted_strings(line);
        if (line[0] == '%') {  // %Name = Kind: "a", "b", ...
            size_t eq = line.find('='), colon = line.find(':');
            if (eq == std::string::npos || colon == std::string::npos || colon < eq) continue;
            book.vars[trim(line.substr(1, eq - 1))] = {trim(line.substr(eq + 1, colon - eq - 1)), q};
            continue;
        }
        if (q.empty()) continue;
        size_t colon = line.find(':');
        std::string key = trim(line.substr(0, colon));
        if (key == "Symptom" || key == "Cause") {  // Symptom: Engine: "..."  ("Sympton" lines are skipped, as in the original)
            size_t c2 = line.find(':', colon + 1);
            std::string region = trim(line.substr(colon + 1, c2 - colon - 1));
            (key == "Symptom" ? book.symptom : book.cause)[region].push_back(q[0]);
        } else if (key == "RegionPerc") {
            book.region_perc.push_back(q[0]);
        } else if (key == "PartDam") {
            book.part_dam.push_back(q[0]);
        } else if (key == "PartGone") {
            book.part_gone.push_back(q[0]);
        } else if (key == "Face") {
            if (line.find("Happy") != std::string::npos) {
                book.customers.emplace_back();
                cust = &book.customers.back();
                cust->happy = q[0];
            } else if (cust) {
                cust->sad = q[0];
            }
        } else if (cust && key == "PreReq") {
            cust->pre = q[0];
        } else if (cust && key == "PostReq") {
            cust->post = q[0];
        } else if (cust && key == "Thank") {
            cust->thank = q[0];
        }
    }
    return !book.customers.empty() && !book.part_dam.empty();
}

bool load_comments(const AssetPack& pack, CommentBook& book) {
    auto bytes = pack.read_bytes("jobs/random/comments.txt");
    if (!bytes) return false;
    if (!parse_comments(std::string(bytes->begin(), bytes->end()), book)) return false;
    if (auto extra = pack.read_bytes("jobs/random/comments_extra.txt")) {
        CommentBook more;
        parse_comments(std::string(extra->begin(), extra->end()), more);  // customers only; needs no PartDam lines
        for (auto& c : more.customers)
            if (pack.exists("jobs/random/" + c.happy) && pack.exists("jobs/random/" + c.sad)) {
                c.added = true;
                book.customers.push_back(c);
            }
    }
    if (auto bike = pack.read_bytes("jobs/random/comments_bike.txt")) {
        CommentBook more;
        parse_comments(std::string(bike->begin(), bike->end()), more);  // symptoms and causes only
        book.bike_symptom = std::move(more.symptom);
        book.bike_cause = std::move(more.cause);
    }
    for (const char* k : {"rig", "camper", "tractor", "trailer"})
        if (auto lines = pack.read_bytes(std::string("jobs/random/comments_") + k + ".txt")) {
            CommentBook more;
            parse_comments(std::string(lines->begin(), lines->end()), more);
            book.kind_symptom[k] = std::move(more.symptom);
            book.kind_cause[k] = std::move(more.cause);
        }
    return true;
}

std::string kind_words(const std::string& text, const std::string& kind_id, const JobRandom& rnd) {
    const char* a = nullptr; const char* b = nullptr;
    if (kind_id == "rig") { a = "truck"; b = "rig"; }
    else if (kind_id == "camper") { a = "camper"; b = "trailer"; }
    else if (kind_id == "rv") { a = "RV"; b = "motorhome"; }
    else if (kind_id == "tractor") { a = "tractor"; b = "machine"; }
    else if (kind_id == "semi_trailer") { a = "trailer"; b = "trailer"; }
    else if (kind_id == "atv") { a = "machine"; b = "ride"; }  // quads and side-by-sides ("an ATV": no a/an trouble)
    else if (kind_id == "kart") { a = "kart"; b = "kart"; }
    if (!a) return text;
    auto is_word = [](char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '\''; };
    std::string out;
    for (size_t i = 0; i < text.size();) {
        bool hit = i + 3 <= text.size() && (i == 0 || !is_word(text[i - 1])) && (i + 3 == text.size() || !is_word(text[i + 3]));
        if (hit)
            for (size_t k = 0; k < 3 && hit; ++k) hit = std::tolower(static_cast<unsigned char>(text[i + k])) == "car"[k];
        if (!hit) { out += text[i++]; continue; }
        std::string w = rnd() < 0.7f ? a : b;
        if (std::isupper(static_cast<unsigned char>(text[i]))) w[0] = char(std::toupper(static_cast<unsigned char>(w[0])));
        out += w;
        i += 3;
    }
    return out;
}

std::string bike_words(const std::string& text, const JobRandom& rnd) {
    struct Swap { const char* from; const char* to; };
    static const Swap kPhrases[] = {{"fender bender", "spill"}, {"wheels and suspension", "wheels and forks"},
                                    {"previous driver", "previous rider"}};
    static const Swap kWords[] = {{"cars", "bikes"}, {"vehicle", "motorcycle"}, {"driver", "rider"}, {"drive", "ride"},
                                  {"driving", "riding"}, {"drove", "rode"}, {"driven", "ridden"}};
    std::string s = text;
    auto is_word = [](char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '\''; };
    auto swap_all = [&](const std::string& from, const std::function<std::string()>& to) {
        std::string out;
        for (size_t i = 0; i < s.size();) {
            bool hit = i + from.size() <= s.size() && (i == 0 || !is_word(s[i - 1])) &&
                       (i + from.size() == s.size() || !is_word(s[i + from.size()]));
            if (hit)
                for (size_t k = 0; k < from.size() && hit; ++k)
                    hit = std::tolower(static_cast<unsigned char>(s[i + k])) == from[k];
            if (!hit) { out += s[i++]; continue; }
            std::string w = to();
            if (std::isupper(static_cast<unsigned char>(s[i]))) w[0] = char(std::toupper(static_cast<unsigned char>(w[0])));
            out += w;
            i += from.size();
        }
        s = out;
    };
    for (const auto& p : kPhrases) swap_all(p.from, [&] { return std::string(p.to); });
    for (const auto& w : kWords) swap_all(w.from, [&] { return std::string(w.to); });
    swap_all("car", [&] { return std::string(rnd() < 0.25f ? "motorcycle" : "bike"); });
    return s;
}

bool bike_face(const std::string& happy_picture) {
    std::string f;
    for (char c : happy_picture) f += char(std::tolower(static_cast<unsigned char>(c)));
    for (const char* k : {"biker-", "fonz-", "cop-", "teen-", "biff-", "damage-", "meat-", "cap-"})
        if (f.rfind(k, 0) == 0) return true;
    return false;
}

std::string expand_comment(const CommentBook& book, const std::string& text, const CommentContext& ctx, const JobRandom& rnd) {
    std::string out = text;
    for (int depth = 0; depth < 4 && out.find('%') != std::string::npos; ++depth) {
        std::string next;
        for (size_t i = 0; i < out.size();) {
            if (out[i] != '%') { next += out[i++]; continue; }
            size_t j = i + 1;
            while (j < out.size() && std::isalnum(static_cast<unsigned char>(out[j]))) ++j;
            std::string name = out.substr(i + 1, j - i - 1);
            // Longest known name at this spot ("%PartName" vs a shorter variable).
            std::string value;
            bool found = false;
            for (size_t len = name.size(); len > 0 && !found; --len) {
                std::string n = name.substr(0, len);
                if (n == "PartName") { value = ctx.part; found = true; }
                else if (auto it = book.vars.find(n); it != book.vars.end() && !it->second.options.empty()) {
                    const auto& v = it->second;
                    size_t k = 0, cnt = v.options.size();
                    if (v.kind == "CondRange") k = size_t(std::clamp(int((1 - ctx.cond / 3) * float(cnt)), 0, int(cnt) - 1));
                    else if (v.kind == "PercRange") k = size_t(std::clamp(int(ctx.perc * float(cnt)), 0, int(cnt) - 1));
                    else if (v.kind == "RegionName") k = size_t(std::clamp(ctx.region, 0, int(cnt) - 1));
                    else k = pick(cnt, rnd);
                    value = v.options[k];
                    found = true;
                }
                if (found) j = i + 1 + len;
            }
            next += found ? value : out.substr(i, j - i);
            i = j;
        }
        out = next;
    }
    for (size_t p = 0; (p = out.find(" i ", p)) != std::string::npos; ++p) out[p + 1] = 'I';  // "so i need it"
    for (size_t p = 0; (p = out.find(" i'", p)) != std::string::npos; ++p) out[p + 1] = 'I';
    // Capital letter at the start and after . ! ?
    bool cap = true;
    for (char& c : out) {
        if (cap && std::isalpha(static_cast<unsigned char>(c))) { c = char(std::toupper(static_cast<unsigned char>(c))); cap = false; }
        else if (c == '.' || c == '!' || c == '?') cap = true;
        else if (std::isalnum(static_cast<unsigned char>(c))) cap = false;
    }
    return out;
}

namespace {

std::string join_names(const std::vector<std::string>& n) {  // "A, B and C"
    std::string s;
    for (size_t i = 0; i < n.size(); ++i) s += (i == 0 ? "" : i + 1 == n.size() ? " and " : ", ") + n[i];
    return s;
}

std::optional<Job> make_once(const CommentBook& book, const CarDef& def, const JobRandom& rnd, const JobTuning& t) {
    Auto car(def);
    car.fill_stock(3);
    const auto& fitted = car.fitted();
    if (fitted.empty()) return std::nullopt;
    auto region_of = [&](int id) { const PartDef* d = def.part(id); return d ? int(d->region) : 0; };

    // Which parts: 0x44fd37 picks regions (whole car 1 in 5, each other region 1 in 2), then 0x4506b7 picks
    // a few parts per region, each with some of the parts it's connected to.
    std::vector<int> chosen;
    for (int attempt = 0; attempt < 20 && chosen.empty(); ++attempt) {
        const bool big = t.size && rnd() < big_job_chance(t.skill);  // (no extra dice in the original's way)
        bool want[4] = {rnd() > 0.8f || big, false, false, false};
        want[2] = rnd() > 0.5f;
        want[1] = rnd() > 0.5f;
        want[3] = rnd() > 0.5f;
        if (!want[0] && !want[1] && !want[2] && !want[3]) want[0] = true;
        for (int r = 0; r < 4; ++r) {
            if (!want[r]) continue;
            int groups = int(rnd() * 2.999f), extra = int(rnd() * 4.999f);
            if (r == 0) { groups *= 3; extra *= 3; }
            if (r == 0 && big) { groups = std::max(groups, 3); extra = std::max(extra, 3); }
            auto taken = [&](int id) { return std::find(chosen.begin(), chosen.end(), id) != chosen.end(); };
            for (int g = 0; g < groups; ++g) {
                int seed = -1;
                for (int t = 0; t < 1000; ++t) {
                    int id = fitted[pick(fitted.size(), rnd)].id;
                    if ((r == 0 || region_of(id) == r) && !taken(id)) { seed = id; break; }
                }
                if (seed < 0) break;
                // The part and its neighbors: what it sits on and what sits on it.
                std::vector<int> group{seed};
                const PartDef* sd = def.part(seed);
                for (int d : sd->attach_dep) if (car.is_fitted(d)) group.push_back(d);
                for (const auto& f : fitted) {
                    const PartDef* fd = def.part(f.id);
                    if (fd && std::find(fd->attach_dep.begin(), fd->attach_dep.end(), seed) != fd->attach_dep.end())
                        group.push_back(f.id);
                }
                int left = std::min(extra, int(group.size()) - 1);
                for (int id : group) {
                    if ((r != 0 && region_of(id) != r) || taken(id)) continue;
                    chosen.push_back(id);
                    if (--left < 1) break;
                }
            }
            if (r == 0) break;
        }
    }
    if (chosen.empty()) return std::nullopt;

    // How bad: -1 missing (often softened to worn), 0..3 a grade. Only one worn-out part per region.
    Job job;
    job.id = kRandomJobId;
    job.car_id = def.id;
    float fee = 0;
    int bolts = 0;          // Enhanced pay: labor for the parts' bolts (economy.h)
    float parts_bill = 0;   // Enhanced pay: the parts as the customer pays them (a part too far gone to repair is new)
    std::map<int, int> cond;  // part -> start condition
    std::set<int> worn_regions;
    for (int id : chosen) {
        int c = int(rnd() * 4.999f) - 1;
        if (c < 0 && rnd() > 0.75f) c = int(rnd() * 2.999f);
        if (c == 0 && rnd() > 0.5f) c = int(rnd() * 1.999f);
        if (c == 0 && worn_regions.count(region_of(id))) c = 1;
        if (c == 0) worn_regions.insert(region_of(id));
        cond[id] = c;
    }
    // A missing part takes whatever sits on it along (0x450315).
    for (bool grew = true; grew;) {
        grew = false;
        for (const auto& f : fitted) {
            if (cond.count(f.id) && cond[f.id] < 0) continue;
            const PartDef* fd = def.part(f.id);
            for (int d : fd->attach_dep)
                if (cond.count(d) && cond[d] < 0) { cond[f.id] = -1; grew = true; break; }
        }
    }
    int damaged[4] = {0, 0, 0, 0}, total[4] = {0, 0, 0, 0};
    float cond_sum[4] = {0, 0, 0, 0};
    std::vector<std::pair<std::string, int>> dam_parts;  // name, condition
    std::vector<std::string> gone_parts;
    for (const auto& f : fitted) ++total[region_of(f.id)];
    for (const auto& [id, c] : cond) {
        const PartDef* d = def.part(id);
        if (!d || c >= 3) continue;
        job.start.push_back({0, id, c});
        bolts += int(d->bolts.size());
        parts_bill += c <= 0 ? d->cost_max : repair_cost(*d, c, 0);
        if (c < 0) {
            fee += d->cost_max;
            gone_parts.push_back(d->name);
        } else {
            fee += repair_cost(*d, c, 0);
            ++damaged[int(d->region)];
            cond_sum[int(d->region)] += float(c);
            dam_parts.push_back({d->name, c});
        }
    }
    if (job.start.empty()) return std::nullopt;
    job.fee = std::round(fee * 1.25f);
    // Enhanced pay (economy I1 + I2): the customer pays for the parts at catalog or repair price (new for a part too far
    // gone to repair), plus the labor for
    // their parts and bolts at the shop's rate for your rank. Fixing cheaper than that (a repair instead of a new part,
    // a junkyard find) is where the extra money is. Owner mode pays less.
    if (t.pay) {
        const float kind = kind_profile(def).labor[size_t(std::clamp(t.skill, 0, 4))];  // a vehicle type's own dial (1 = normal)
        job.fee = std::max(kMinFee, std::round(econ::owner_pay(t.owner, parts_bill + econ::labor(int(job.start.size()), bolts, t.skill) * kind)));
    }
    job.complete.push_back({1, 0, 3});
    int n_parts = int(job.start.size());
    job.anxiety = n_parts <= 2 ? 0 : n_parts <= 5 ? 1 : n_parts <= 10 ? 2 : 3;

    // What the customer says (0x450c8c).
    std::vector<std::string> said;
    static const std::vector<std::string> kNone;
    const bool bike = def.kind == VehicleKind::bike;
    const std::string group = def.kind_id == "rig" ? "rig" : def.kind_id == "camper" || def.kind_id == "rv" ? "camper"
                            : def.kind_id == "tractor" ? "tractor" : def.kind_id == "semi_trailer" ? "trailer" : "";
    auto get = [&](const std::map<std::string, std::vector<std::string>>& m, const std::string& k) -> const std::vector<std::string>& {
        if (bike) {  // half the time a motorcycle line, when there is one
            const auto& alt = &m == &book.symptom ? book.bike_symptom : book.bike_cause;
            auto b = alt.find(k);
            if (b != alt.end() && !b->second.empty() && rnd() < 0.5f) return b->second;
        }
        if (!group.empty()) {  // semis, campers, RVs, tractors: mostly their own lines
            const auto& by = &m == &book.symptom ? book.kind_symptom : book.kind_cause;
            if (auto g = by.find(group); g != by.end())
                if (auto b = g->second.find(k); b != g->second.end() && !b->second.empty() && rnd() < 0.65f) return b->second;
        }
        auto it = m.find(k);
        return it == m.end() ? kNone : it->second;
    };
    auto line = [&](const std::vector<std::string>& list, const CommentContext& ctx) {
        if (!list.empty()) said.push_back(expand_comment(book, list[pick(list.size(), rnd)], ctx, rnd));
    };
    const int dam_total = damaged[1] + damaged[2] + damaged[3];
    int regions = 0, region = 0;
    for (int r = 1; r < 4; ++r) if (damaged[r]) { ++regions; region = r; }
    if (dam_total < 3) {
        for (const auto& [name, c] : dam_parts) line(book.part_dam, {name, 0, float(c), 0.5f});
        if (t.text && gone_parts.size() > 2) {  // one sentence for them all, in one of a few ways
            static const char* ways[] = {"the %s are gone.", "there's no %s on the car.", "I'm missing the %s.",
                                         "somebody took the %s.", "the %s are missing, so they'll have to be replaced."};
            // A long list (a stripped car) names the first few, so the request still fits the job box
            const bool long_list = gone_parts.size() > 10;
            std::string w = ways[long_list ? std::array<int, 4>{0, 2, 3, 4}[pick(4, rnd)] : pick(5, rnd)];
            std::vector<std::string> named = gone_parts;
            if (long_list) {
                named.resize(8);
                named.push_back(std::to_string(gone_parts.size() - 8) + " more parts");
            }
            std::string names = join_names(named);
            if (w.find("there's no") != std::string::npos) {  // "no A, B or C"
                size_t k = names.rfind(" and ");
                if (k != std::string::npos) names.replace(k, 5, " or ");
            }
            w.replace(w.find("%s"), 2, names);
            said.push_back(expand_comment(book, w, {}, rnd));
        } else {
            for (const auto& name : gone_parts) line(book.part_gone, {name, 0, 0, 0.5f});
        }
    } else if (regions == 1) {
        line(book.region_perc, {"", region, cond_sum[region] / float(damaged[region]),
                                float(damaged[region]) / float(std::max(1, total[region]))});
    } else {
        bool symptom_first = rnd() > 0.5f;
        auto& first = symptom_first ? book.symptom : book.cause;
        auto& second = symptom_first ? book.cause : book.symptom;
        float avg = cond_sum[1] + cond_sum[2] + cond_sum[3];
        avg /= float(std::max(1, dam_total));
        if (regions == 3) {
            line(get(first, "Complete"), {"", 0, avg, 0.5f});
            if (rnd() > 0.5f) line(get(second, "Complete"), {"", 0, avg, 0.5f});
        } else {
            for (int r = 1; r < 4; ++r) {
                if (!damaged[r]) continue;
                const auto& pool = get(rnd() > 0.5f ? first : second, kRegionKeys[r]);
                line(pool.empty() ? book.region_perc : pool, {"", r, cond_sum[r] / float(damaged[r]),
                                                              float(damaged[r]) / float(std::max(1, total[r]))});
            }
        }
    }
    std::string comment;
    for (size_t i = 0; i < said.size(); ++i) {
        std::string s = said[i];
        if (i > 0) {  // "Also, the hood is gone!": the joining word, then the sentence without its capital
            std::string head = expand_comment(book, "%And", {}, rnd);
            if (s.size() > 1 && !(s[0] == 'I' && (s[1] == ' ' || s[1] == '\'')))
                s[0] = char(std::tolower(static_cast<unsigned char>(s[0])));
            s = head + " " + s;
        }
        comment += (comment.empty() ? "" : " ") + s;
    }

    std::vector<const CommentBook::Customer*> people;  // the original's customers, plus ours when allowed
    const bool bikers = bike && rnd() < 0.7f;  // most bike jobs come from bike people
    const bool farmers = def.kind_id == "tractor" && rnd() < 0.6f;  // most tractor jobs from country folk
    auto farm_face = [](const std::string& h) {
        for (const char* k : {"cowboy-", "hank-", "granny", "cap-", "jack-"})
            if (h.rfind(k, 0) == 0) return true;
        return false;
    };
    for (const auto& c : book.customers)
        if ((!c.added || t.new_customers) && (!bikers || bike_face(c.happy)) && (!farmers || farm_face(c.happy))) people.push_back(&c);
    if (people.empty())
        for (const auto& c : book.customers)
            if (!c.added || t.new_customers) people.push_back(&c);
    const CommentBook::Customer& who = *people[pick(people.size(), rnd)];
    std::string request;
    if (rnd() > 0.5f && !who.pre.empty()) request = expand_comment(book, who.pre, {}, rnd) + " ";
    request += comment;
    if (rnd() > 0.5f && !who.post.empty()) request += " " + expand_comment(book, who.post, {}, rnd);
    if (t.text) {
        request = tidy_request(request);
        comment = tidy_request(comment);
    }
    auto lower = [](std::string f) { for (char& c : f) c = char(std::tolower(static_cast<unsigned char>(c))); return f; };
    job.images = {"jobs/random/" + lower(who.sad), "jobs/random/" + lower(who.happy)};
    std::string thank = expand_comment(book, who.thank, {}, rnd);
    if (bike) { request = bike_words(request, rnd); comment = bike_words(comment, rnd); thank = bike_words(thank, rnd); }
    else if (!group.empty()) {
        request = kind_words(request, def.kind_id, rnd); comment = kind_words(comment, def.kind_id, rnd);
        thank = kind_words(thank, def.kind_id, rnd);
    }
    job.phases.push_back({0, request, 0});
    job.phases.push_back({1, comment, 0});
    job.phases.push_back({2, thank, 1});
    return job;
}

}  // namespace

float pay_factor(int skill) {
    static const float f[] = {1.0f, 1.2f, 1.4f, 1.6f, 1.8f};  // gentle: the career is meant to take a while
    return f[std::clamp(skill, 0, 4)];
}

float bike_labour(int skill) { return kind_profile("bike").labor[size_t(std::clamp(skill, 0, 4))]; }

float big_job_chance(int skill) {
    static const float c[] = {0.0f, 0.1f, 0.2f, 0.3f, 0.4f};
    return c[std::clamp(skill, 0, 4)];
}

std::string tidy_request(std::string s) {
    auto replace_all = [&](const std::string& a, const std::string& b) {
        for (size_t p = 0; (p = s.find(a, p)) != std::string::npos; p += b.size()) s.replace(p, a.size(), b);
    };
    // Words the original's comments.txt gets wrong.
    for (const char* n : {"one or two", "a few", "One or two", "A few"}) {
        replace_all(std::string(n) + " my ", std::string(n) + " of my ");
        replace_all(std::string(n) + " the ", std::string(n) + " of the ");
    }
    replace_all("you're help", "your help");
    replace_all("I having", "I'm having");
    replace_all("there's a lot of", "there are a lot of");
    replace_all("there's tons of", "there are tons of");
    replace_all("there's a few", "there are a few");
    replace_all("there's one or two", "there are one or two");
    replace_all("There's one or two", "There are one or two");
    replace_all("There's a lot of", "There are a lot of");
    replace_all("There's tons of", "There are tons of");
    replace_all("There's a few", "There are a few");
    // A greeting that runs into the sentence ("my son says You'll..."): no capital, one space.
    for (size_t p = 0; p + 2 < s.size(); ++p) {
        if (s[p] != ' ' || s[p + 1] != ' ') continue;
        size_t q = p;
        while (q < s.size() && s[q] == ' ') ++q;
        bool runs_on = p > 0 && s[p - 1] != '.' && s[p - 1] != '!' && s[p - 1] != '?';
        bool is_i = q + 1 < s.size() && s[q] == 'I' && (s[q + 1] == ' ' || s[q + 1] == '\'');
        if (runs_on && q < s.size() && !is_i) s[q] = char(std::tolower(static_cast<unsigned char>(s[q])));
        s.erase(p + 1, q - p - 1);
    }
    return s;
}

std::optional<Job> make_random_job(const CommentBook& book, const CarDef& def, const JobRandom& rnd, const JobTuning& t) {
    if (book.customers.empty()) return std::nullopt;
    for (int tries = 0; tries < 20; ++tries)  // now and then every part picked comes up fine: ask again
        if (auto j = make_once(book, def, rnd, t)) return j;
    return std::nullopt;
}

nlohmann::json job_to_json(const Job& j) {
    nlohmann::json o;
    o["id"] = j.id;
    o["car"] = j.car_id;
    o["anxiety"] = j.anxiety;
    o["fee"] = j.fee;
    o["color"] = j.color;
    o["legal"] = j.legal;
    o["allow_custom"] = j.allow_custom;
    o["images"] = j.images;
    for (const auto& p : j.phases) o["phases"].push_back({{"type", p.type}, {"text", p.text}, {"image", p.image}});
    for (const auto& r : j.start) o["start"].push_back({r.type, r.subject, r.condition});
    for (const auto& r : j.complete) o["complete"].push_back({r.type, r.subject, r.condition});
    for (const auto& e : j.extras) {
        o["extras"].push_back({int(e.kind), e.a, e.b, e.minutes, e.pay});
        if (!e.parts.empty() || e.style >= 0) o["extras"].back().push_back(e.parts);
        if (e.style >= 0) o["extras"].back().push_back(e.style);
    }
    if (j.paint >= 0) o["paint"] = j.paint;
    if (j.budget > 0) o["budget"] = j.budget;
    if (j.arrive_worn > 0) o["worn"] = j.arrive_worn;
    if (!j.person.empty()) o["person"] = j.person;
    if (!j.person_mood.empty()) o["person_mood"] = j.person_mood;
    if (j.talk.is_object()) o["talk"] = j.talk;
    if (j.diag.is_object()) o["diag"] = j.diag;
    return o;
}

std::optional<Job> job_from_json(const nlohmann::json& o) {
    try {
        if (!o.is_object() || !o.contains("id")) return std::nullopt;
        Job j;
        j.id = o.value("id", -1);
        j.car_id = o.value("car", -1);
        j.anxiety = o.value("anxiety", 0);
        j.fee = o.value("fee", 0.0f);
        if (o.contains("color")) j.color = o["color"].get<std::array<float, 3>>();
        if (o.contains("legal")) j.legal = o["legal"].get<std::array<bool, 4>>();
        j.allow_custom = o.value("allow_custom", false);
        if (o.contains("images")) j.images = o["images"].get<std::vector<std::string>>();
        if (o.contains("phases"))
            for (const auto& p : o["phases"]) j.phases.push_back({p.value("type", 0), p.value("text", std::string()), p.value("image", 0)});
        auto reqs = [&](const char* key, std::vector<JobReq>& out) {
            if (o.contains(key))
                for (const auto& r : o[key]) out.push_back({r.at(0).get<int>(), r.at(1).get<int>(), r.at(2).get<int>()});
        };
        reqs("start", j.start);
        reqs("complete", j.complete);
        if (o.contains("extras"))
            for (const auto& e : o["extras"]) {
                Job::Extra x;
                x.kind = Job::Extra::Kind(std::clamp(e.at(0).get<int>(), 0, int(Job::Extra::inside)));
                x.a = e.at(1).get<int>(); x.b = e.at(2).get<int>(); x.minutes = e.at(3).get<int>(); x.pay = e.at(4).get<float>();
                if (e.size() > 5) x.parts = e.at(5).get<std::vector<int>>();
                if (e.size() > 6 && e.at(6).is_number_integer()) x.style = std::clamp(e.at(6).get<int>(), -1, 63);
                j.extras.push_back(x);
            }
        j.paint = o.value("paint", -1);
        j.budget = o.value("budget", 0.0f);
        j.arrive_worn = std::clamp(o.value("worn", 0), 0, 3);
        j.person = o.value("person", std::string());
        j.person_mood = o.value("person_mood", std::string());
        if (o.contains("talk") && o["talk"].is_object()) j.talk = o["talk"];
        if (o.contains("diag") && o["diag"].is_object()) j.diag = o["diag"];
        return j;
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

}  // namespace gh
