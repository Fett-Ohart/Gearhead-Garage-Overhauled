// Economy (money balance picks, Dec 14): labor pay, the Owner dial, supplies, upkeep, the Mekada fee, the weekly money
// sheet, and the money curve (B2): bot careers (src/careersim.h) must stay inside the target curve (T1).
#include "careersim.h"
#include "economy.h"

TEST(economy_labor_owner_supplies_upkeep) {
    using namespace gh::econ;
    CHECK(labor(3, 8, 0) > tuning().min_labor);
    CHECK(labor(3, 8, 4) > labor(3, 8, 0));                       // I1: rank earns more...
    CHECK(labor(3, 8, 4) < labor(3, 8, 0) * 1.5f);                 // ...but not a lot more per hour
    CHECK(labor(6, 16, 2) > labor(3, 8, 2) * 1.9f);                // I2: twice the work, about twice the pay
    CHECK(labor(0, 0, 0) == tuning().min_labor);
    CHECK(owner_pay(false, 1000) == 1000 && owner_pay(true, 1000) < 1000);  // T4
    CHECK(supplies(0) == 0 && supplies(10) == 1 && supplies(1000) == std::round(1000 * tuning().supplies));
    CHECK(dollars(25000) == "$25,000" && dollars(-1234.4f) == "-$1,234" && dollars(7) == "$7");
    gh::Mechanic m;
    CHECK(upkeep(m).empty() && upkeep_total(m) == 0);
    m.unlocks = {"equip:lift", "equip:air_compressor", "finish:pearl"};
    const auto u = upkeep(m);
    CHECK(u.size() == 2 && u[0].name == "Car Lift" && u[1].name == "Air Compressor" && u[1].cost > 0);
    CHECK(equipment_count(m) == 2);
    m.owner = true;
    CHECK(upkeep_total(m) >= 40 + u[1].cost);  // Owner bills run no lower
}

TEST(economy_mekada_fee_and_story_fees) {
    gh::Mechanic m;
    m.cash = 1000;
    CHECK(!gh::econ::pay_mekada_fee(m) && !gh::econ::mekada_fee_paid(m) && m.cash == 1000);
    m.cash = gh::econ::tuning().mekada_fee + 5;
    CHECK(gh::econ::pay_mekada_fee(m) && gh::econ::mekada_fee_paid(m) && int(m.cash) == 5);
    CHECK(gh::econ::pay_mekada_fee(m) && int(m.cash) == 5);  // once only
    gh::Job j;
    j.id = 150;
    j.fee = 1000;
    CHECK(gh::story_fee(j, false, true) == 1000);  // Original mode: never
    CHECK(gh::story_fee(j, true, false) == 1000);
    CHECK(gh::story_fee(j, true, true) < 1000);    // T4
}

TEST(economy_weekly_money_sheet) {
    gh::Mechanic m;
    m.cash = 5000;
    gh::econ::book(m, gh::econ::line::jobs, 0);  // opens week 1 at $5,000
    m.cash += 800;
    gh::econ::book(m, gh::econ::line::jobs, 800);
    m.cash -= 300;
    gh::econ::book(m, gh::econ::line::parts, -300);
    m.cash -= 50;  // something not booked
    auto s = gh::econ::sheets(m);
    CHECK(s.size() == 1 && s[0].week == 1);
    CHECK(s[0].in.size() == 1 && s[0].in[0].first == gh::econ::line::jobs && s[0].in[0].second == 800);
    CHECK(s[0].out.size() == 2 && s[0].out[0].second == -300 && s[0].out[1].first == gh::econ::line::other);
    CHECK(s[0].net == 450);
    m.work_time = 8 * 60 * 7 + 5;  // a week later
    m.cash += 100;
    gh::econ::book(m, gh::econ::line::tips, 100);
    s = gh::econ::sheets(m);
    CHECK(s.size() == 2 && s[0].week == 2 && s[0].net == 100 && s[1].net == 450);
    // hauling and car shows have their own lines, in and out in the same line
    m.cash += 1200; gh::econ::book(m, gh::econ::line::hauling, 1200);
    m.cash -= 200; gh::econ::book(m, gh::econ::line::hauling, -200);
    m.cash -= 100; gh::econ::book(m, gh::econ::line::shows, -100);
    s = gh::econ::sheets(m);
    bool haul_in = false, show_out = false;
    for (const auto& [k, v] : s[0].in) haul_in |= k == gh::econ::line::hauling && v == 1000;
    for (const auto& [k, v] : s[0].out) show_out |= k == gh::econ::line::shows && v == -100;
    CHECK(haul_in && show_out && s[0].net == 1000);
    const auto back = gh::Mechanic::from_json(m.to_json());
    CHECK(back && gh::econ::sheets(*back).size() == 2);
    gh::Mechanic sb;
    sb.sandbox = true;
    gh::econ::book(sb, gh::econ::line::jobs, 10);
    CHECK(gh::econ::sheets(sb).empty());
}

namespace {
double med(std::vector<double> v) {
    if (v.empty()) return -1;
    std::sort(v.begin(), v.end());
    return v[v.size() / 2];
}
}  // namespace

TEST(economy_money_curve) {
    gh::AssetPack pack;
    if (!pack.open(GH_DEFAULT_ASSETS)) return;
    gh::sim::World w;
    std::string err;
    if (!w.load(pack, err)) { std::printf("  %s\n", err.c_str()); CHECK(false); return; }
    struct Run { std::vector<gh::sim::Career> c; };
    auto play = [&](const char* who, bool owner, int n) {
        gh::sim::Options o;
        o.owner = owner;
        o.who = gh::sim::profile(who);
        std::vector<gh::sim::Career> out;
        for (int i = 0; i < n; ++i) out.push_back(gh::sim::run(w, o, unsigned(i * 7919 + 17)));
        return out;
    };
    auto cash_at = [](const std::vector<gh::sim::Career>& cs, int h) {
        std::vector<double> v;
        for (const auto& c : cs)
            if (auto it = c.cash_at_hour.find(h); it != c.cash_at_hour.end()) v.push_back(it->second);
        return med(v);
    };
    auto end_cash = [](const std::vector<gh::sim::Career>& cs) {
        std::vector<double> v;
        for (const auto& c : cs) if (!c.marks.empty()) v.push_back(c.marks.back().cash);
        return med(v);
    };
    auto finish = [](const std::vector<gh::sim::Career>& cs) {
        int n = 0;
        for (const auto& c : cs) n += c.everything && c.problems.empty();
        return n;
    };
    auto hours = [](const std::vector<gh::sim::Career>& cs) {
        std::vector<double> v;
        for (const auto& c : cs) v.push_back(c.hours_at("Everything"));
        return med(v);
    };
    auto report = [&](const char* name, const std::vector<gh::sim::Career>& cs) {
        std::printf("  %-16s 1h $%.0f, 3h $%.0f, 5h $%.0f, end $%.0f at %.1f h, %d of %zu finish\n", name, cash_at(cs, 1), cash_at(cs, 3),
                    cash_at(cs, 5), end_cash(cs), hours(cs), finish(cs), cs.size());
    };
    // T1, a typical player in Standard: tight start, comfortable middle, never a balloon.
    const auto typical = play("typical", false, 12);
    if (std::getenv("GH_ECON_REPORT")) report("typical", typical);
    CHECK(finish(typical) == 12);
    CHECK(cash_at(typical, 1) >= 3000 && cash_at(typical, 1) <= 15000);
    CHECK(cash_at(typical, 3) >= 8000 && cash_at(typical, 3) <= 35000);
    CHECK(cash_at(typical, 5) >= 15000 && cash_at(typical, 5) <= 55000);
    CHECK(end_cash(typical) >= 15000 && end_cash(typical) <= 90000);
    CHECK(hours(typical) >= 6 && hours(typical) <= 20);
    for (const auto& c : typical) CHECK(c.late_notices <= 2);
    // a careful player does better: the story in far fewer hours, ending with money in hand, but nothing like the old $200,000
    // (the Heavy Bay before Chapter 5 takes $40,000 of it, so end cash alone doesn't rank them)
    const auto careful = play("careful", false, 8);
    if (std::getenv("GH_ECON_REPORT")) report("careful", careful);
    CHECK(finish(careful) == 8);
    CHECK(hours(careful) < 0.75 * hours(typical));
    CHECK(end_cash(careful) >= 15000 && end_cash(careful) <= 120000);
    // Standard is kinder to a sloppy player, but not a free ride (option C, Dec 17): most finish, a few get closed down
    const auto sloppy = play("sloppy", false, 8);
    if (std::getenv("GH_ECON_REPORT")) report("sloppy", sloppy);
    if (std::getenv("GH_ECON_REPORT")) { int fs = 0; for (const auto& c : sloppy) fs += c.fresh_starts > 0; std::printf("  sloppy: %d of 8 closed down at least once\n", fs); }
    CHECK(finish(sloppy) >= 5);
    for (const auto& c : sloppy) CHECK(!c.game_over);
    // T4, Owner mode: a typical player gets through on less; a sloppy one can go under
    const auto owner = play("typical", true, 8);
    if (std::getenv("GH_ECON_REPORT")) report("owner typical", owner);
    CHECK(finish(owner) == 8);
    CHECK(end_cash(owner) < end_cash(typical));
    const auto owner_sloppy = play("sloppy", true, 6);
    int overs = 0;
    int ends = 0;
    for (const auto& c : owner_sloppy) { overs += c.game_over || c.last_chances > 0; ends += c.game_over; }
    if (std::getenv("GH_ECON_REPORT")) std::printf("  owner sloppy: %d of 6 in real trouble, %d game over\n", overs, ends);
    CHECK(overs >= 1);
}
