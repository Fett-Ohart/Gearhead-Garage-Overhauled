#include <cmath>
#include "font.h"
#include "workshop.h"
#include "jobs.h"

TEST(font_standard_glyphs) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    gh::BitmapFont f;
    CHECK(f.load(p, "gfx/Gfx24/fonts/standard.png", gh::BitmapFont::kAllChars));
    CHECK(f.ok() && f.height() > 5);
    CHECK(f.width("A") > 0);
    CHECK(f.width("AB") > f.width("A"));
    CHECK(f.width("") == 0);
    std::string cut = f.fit("Front Windshield Front Windshield Front Windshield", 60);
    CHECK(cut.size() > 3 && cut.substr(cut.size() - 3) == "...");
    CHECK(f.width(cut) <= 60);
}

TEST(workshop_take_off_and_put_back) {
    gh::CarDef d;
    if (!load_def("Mustang", d)) { CHECK(false); return; }
    gh::Auto a(d);
    a.fill_stock();
    gh::Workshop w;
    int hood = -1;
    for (const auto& p : d.parts) if (p.name == "Hood") hood = p.id;
    CHECK(a.is_fitted(hood));
    // Complete tab only looks.
    CHECK(!w.click_part(a, hood));
    CHECK(a.is_fitted(hood) && w.status == "Hood");
    // Wrong tab only looks too.
    w.tab = int(gh::Region::engine);
    CHECK(!w.click_part(a, hood));
    w.tab = int(d.part(hood)->region);
    // Something sitting on top blocks it; otherwise it comes off.
    gh::FitCheck c = a.can_remove(hood);
    if (!c) {
        CHECK(!w.click_part(a, hood));
        CHECK(w.status.rfind("Remove first: ", 0) == 0);
        for (int id : c.parts) if (a.is_fitted(id)) a.remove(id);
    }
    int cond = a.find(hood)->condition;
    CHECK(w.click_part(a, hood));
    CHECK(!a.is_fitted(hood) && w.bin.size() == 1 && w.status == "Removed Hood");
    CHECK(w.bin_label(a, 0) == "Hood" && w.bin_label(a, 1).empty());
    CHECK(w.click_bin(a, 0));
    CHECK(a.is_fitted(hood) && a.find(hood)->condition == cond && w.bin.empty());
    CHECK(!w.click_bin(a, 0));
}

TEST(workshop_engine_strip_and_rebuild) {
    // Take every engine part off in an allowed order, then put them all back from the bin.
    gh::CarDef d;
    if (!load_def("Mustang", d)) { CHECK(false); return; }
    gh::Auto a(d);
    a.fill_stock();
    gh::Workshop w;
    w.tab = int(gh::Region::engine);
    size_t engine = 0;
    for (const auto& f : a.fitted()) if (d.part(f.id)->region == gh::Region::engine) ++engine;
    CHECK(engine > 5);
    for (int pass = 0; pass < 50; ++pass) {
        bool any = false;
        std::vector<int> ids;
        for (const auto& f : a.fitted()) if (d.part(f.id)->region == gh::Region::engine) ids.push_back(f.id);
        for (int id : ids) {
            // Unbolt with the wrench first, then take it off.
            const gh::PartDef* pd = d.part(id);
            w.wrench = true;
            for (size_t b = 0; b < pd->bolts.size(); ++b)
                if (!((a.find(id)->bolts_out >> b) & 1u)) w.click_bolt(a, id, int(b));
            w.wrench = false;
            if (w.click_part(a, id)) any = true;
        }
        if (!any) break;
    }
    size_t left = 0;
    for (const auto& f : a.fitted()) if (d.part(f.id)->region == gh::Region::engine) ++left;
    CHECK(left == 0);
    CHECK(w.bin.size() == engine);
    for (int pass = 0; pass < 50 && !w.bin.empty(); ++pass)
        for (int r = int(w.bin.size()) - 1; r >= 0; --r) { w.bin_scroll = 0; w.click_bin(a, r); }
    CHECK(w.bin.empty());
    // Parts go back on loose: their bolts are out until the wrench puts them in.
    int loose = 0;
    for (const auto& f : a.fitted()) loose += gh::Workshop::bolted_in(a, f) ? 0 : (d.part(f.id)->bolts.empty() ? 0 : 1);
    CHECK(loose > 0);
    // Scrolling stays inside the bin.
    w.scroll(5);
    CHECK(w.bin_scroll == 0);
}

TEST(workshop_bolts_and_prices) {
    gh::CarDef d;
    if (!load_def("Mustang", d)) { CHECK(false); return; }
    gh::Auto a(d);
    a.fill_stock();
    gh::Workshop w;
    const gh::PartDef* crank = d.part(4);
    CHECK(crank && crank->bolts.size() == 3);
    // Find a part with bolts that nothing sits on.
    int id = -1;
    for (const auto& f : a.fitted()) {
        const gh::PartDef* pd = d.part(f.id);
        if (pd->bolts.size() >= 2 && a.can_remove(f.id)) { id = f.id; break; }
    }
    CHECK(id >= 0);
    if (id < 0) return;
    const gh::PartDef* pd = d.part(id);
    w.tab = int(pd->region);
    CHECK(!w.click_part(a, id) && w.status.rfind("Bolted on: ", 0) == 0);
    w.wrench = true;
    CHECK(!w.click_part(a, id));              // the wrench doesn't pull parts
    CHECK(w.click_bolt(a, id, 0));
    CHECK(gh::Workshop::bolted_in(a, *a.find(id)));  // one bolt out is not enough
    for (size_t b = 1; b < pd->bolts.size(); ++b) w.click_bolt(a, id, int(b));
    CHECK(!gh::Workshop::bolted_in(a, *a.find(id)));
    CHECK(w.click_bolt(a, id, 0));            // and back in again
    CHECK(gh::Workshop::bolted_in(a, *a.find(id)));
    w.click_bolt(a, id, 0);
    CHECK(!w.click_bolt(a, id, 99));
    w.wrench = false;
    CHECK(w.click_part(a, id));
    // Prices (0x43e03a / 0x43e151 / 0x43e0bc).
    gh::PartDef p;
    p.cost_min = 10;
    p.cost_max = 100;
    CHECK(gh::part_value(p, 0, 0) == 0);
    CHECK(std::fabs(gh::part_value(p, 3, 0) - 100) < 0.01f);
    CHECK(std::fabs(gh::part_value(p, 3, 0.1f) - 109) < 0.01f);
    CHECK(std::fabs(gh::repair_cost(p, 1, 0) - 30) < 0.01f);   // value 40 -> (100-40)/2
    CHECK(gh::repair_cost(p, 3, 0.1f) == 0);                 // never negative
    CHECK(std::fabs(gh::junk_value(p, 3, 0) - 70) < 0.01f);    // two thirds of the way up
    CHECK(std::fabs(gh::junk_value(p, 0, 0) - 10) < 0.01f);    // a wreck still fetches COSTMIN
    // Taking from the bin.
    CHECK(w.bin.size() == 1 && w.bin_part(0) && !w.bin_part(1));
    auto taken = w.take_from_bin(0);
    CHECK(taken && taken->id == id && w.bin.empty() && !w.take_from_bin(0));
    CHECK(gh::Workshop::condition_color(1)[0] > 0.5f && gh::Workshop::condition_color(3)[1] > 0.5f);
}

#include "catalog.h"

TEST(catalog_pages) {
    gh::CarDef d;
    if (!load_def("Mustang", d)) { CHECK(false); return; }
    gh::Catalog c;
    auto engine = c.entries(d);
    CHECK(!engine.empty());
    for (auto* p : engine) CHECK(p->region == gh::Region::engine);
    CHECK(engine[0]->name == "V8 Block" && gh::Catalog::price(*engine[0]) == engine[0]->cost_max);
    SDL_FRect r = gh::Catalog::row_rect(0);
    CHECK(c.at(d, r.x + 5, r.y + 5) == engine[0]);
    CHECK(c.at(d, 5, 5) == nullptr);
    c.set_tab(2);
    size_t body = c.entries(d).size();
    CHECK(body > 0 && c.entries(d)[0]->region == gh::Region::body);
    int n = c.spreads(d);
    CHECK(n == int((body + 15) / 16));
    c.turn(d, 99);
    CHECK(c.spread == n - 1);
    c.turn(d, -99);
    CHECK(c.spread == 0);
    c.set_tab(4);  // decals: no parts
    CHECK(c.entries(d).empty() && c.spreads(d) == 1);
}

TEST(assembly_error_texts_like_the_original) {
    using W = gh::Workshop;
    CHECK(W::assembly_error(gh::FitCheck::already_fitted, "Oil Filter") ==
          "There's already an Oil Filter on the car. Remove that first.");
    CHECK(W::assembly_error(gh::FitCheck::already_fitted, "Hood") == "There's already a Hood on the car. Remove that first.");
    CHECK(W::assembly_error(gh::FitCheck::already_fitted, "Spark Plugs") ==
          "There's already some Spark Plugs on the car. Remove those first.");
    CHECK(W::assembly_error(gh::FitCheck::needs_parts, "Engine Block") ==
          "You can't attach that part until the Engine Block is attached.");
    CHECK(W::assembly_error(gh::FitCheck::blocked, "Headers") == "You can't remove that part until the Headers are taken off.");
    CHECK(W::assembly_error(gh::FitCheck::conflict, "Stock Hood") ==
          "That part replaces the Stock Hood, which is already attached.");
    CHECK(W::assembly_error(gh::FitCheck::ok, "", true).rfind("That part's too messed up.", 0) == 0);
}

TEST(air_ratchet_takes_off_and_puts_on_bolt_by_bolt) {
    gh::CarDef d;
    if (!load_def("Mustang", d)) { CHECK(false); return; }
    gh::Auto a(d);
    a.fill_stock();
    gh::Workshop w;
    int id = -1;
    for (const auto& f : a.fitted()) {
        const gh::PartDef* pd = d.part(f.id);
        if (pd->bolts.size() >= 2 && a.can_remove(f.id)) { id = f.id; break; }
    }
    CHECK(id >= 0);
    if (id < 0) return;
    const gh::PartDef* pd = d.part(id);
    w.tab = 0;
    CHECK(w.start_remove(a, id) == gh::Workshop::Start::refused);  // the Complete tab is look only
    w.tab = int(pd->region);
    CHECK(w.start_remove(a, id) == gh::Workshop::Start::ratchet && w.ratchet.mode == 1);
    CHECK(w.start_remove(a, id) == gh::Workshop::Start::refused);  // one job at a time
    CHECK(w.ratchet_bolt(a, 99) == -1);
    CHECK(w.ratchet_bolt(a, 0) == 0);
    CHECK(w.ratchet_bolt(a, 0) == -1);                                // already out
    for (size_t b = 1; b + 1 < pd->bolts.size(); ++b) CHECK(w.ratchet_bolt(a, int(b)) == 0);
    CHECK(a.is_fitted(id));
    CHECK(w.ratchet_bolt(a, int(pd->bolts.size()) - 1) == 1);         // last bolt: off it comes
    CHECK(!a.is_fitted(id) && w.bin.size() == 1 && !w.ratchet_on());
    // Back on: loose until every bolt is in; cancelling puts it back in the bin.
    CHECK(w.start_attach(a, 0) == gh::Workshop::Start::ratchet && w.ratchet.mode == 2);
    CHECK(a.is_fitted(id) && w.bin.empty());
    w.cancel_ratchet(a);
    CHECK(!a.is_fitted(id) && w.bin.size() == 1 && w.bin[0].id == id);
    CHECK(w.start_attach(a, 0) == gh::Workshop::Start::ratchet);
    for (size_t b = 0; b + 1 < pd->bolts.size(); ++b) CHECK(w.ratchet_bolt(a, int(b)) == 0);
    CHECK(gh::Workshop::bolted_in(a, *a.find(id)));
    CHECK(w.ratchet_bolt(a, int(pd->bolts.size()) - 1) == 1);
    CHECK(a.find(id)->bolts_out == 0 && !w.ratchet_on());
    // Cancelling a removal screws the bolts back in.
    CHECK(w.start_remove(a, id) == gh::Workshop::Start::ratchet);
    w.ratchet_bolt(a, 0);
    w.cancel_ratchet(a);
    CHECK(a.find(id)->bolts_out == 0 && a.is_fitted(id));
    // A refused removal names the part in the way.
    for (const auto& f : a.fitted()) {
        const gh::PartDef* q = d.part(f.id);
        gh::FitCheck c = a.can_remove(f.id);
        if (!c && c.code == gh::FitCheck::blocked) {
            w.tab = int(q->region);
            CHECK(w.start_remove(a, f.id) == gh::Workshop::Start::refused);
            CHECK(w.error.rfind("You can't remove that part until the ", 0) == 0);
            break;
        }
    }
}

TEST(parts_bin_sorts_by_name_condition_and_tab) {
    gh::CarDef d;
    if (!load_def("Mustang", d)) { CHECK(false); return; }
    gh::Auto a(d);
    gh::Workshop w;
    int cond = 0;
    for (const auto& p : d.parts) {  // a few parts from different tabs
        if (w.bin.size() >= 9) break;
        if (w.bin.empty() || d.part(w.bin.back().id)->region != p.region || w.bin.size() % 3 != 0)
            w.bin.push_back({p.id, cond++ % 4, true, 0});
    }
    CHECK(w.bin.size() >= 6);
    auto name = [&](const gh::FittedPart& f) { return d.part(f.id)->name; };
    CHECK(std::string(w.sort_bin(a, 0)) == "name");
    for (size_t i = 1; i < w.bin.size(); ++i) CHECK(name(w.bin[i - 1]) <= name(w.bin[i]));
    CHECK(std::string(w.sort_bin(a, 1)) == "condition");
    for (size_t i = 1; i < w.bin.size(); ++i) CHECK(w.bin[i - 1].condition >= w.bin[i].condition);
    CHECK(std::string(w.sort_bin(a, 2)) == "tab");
    for (size_t i = 1; i < w.bin.size(); ++i) CHECK(int(d.part(w.bin[i - 1].id)->region) <= int(d.part(w.bin[i].id)->region));
}

TEST(order_missing_lists_what_a_job_still_needs) {
    gh::CarDef d;
    if (!load_def("Mustang", d)) { CHECK(false); return; }
    gh::Auto a(d);
    a.fill_stock();
    gh::Job job;
    job.complete.push_back({1, 2, 2});  // the Body tab complete, everything Fair or better
    CHECK(gh::parts_to_order(job, a, {}).empty());
    // take off a body part with nothing on it, and wear another
    int off = -1, worn = -1;
    for (const auto& p : d.parts)
        if (!p.custom && int(p.region) == 2 && a.is_fitted(p.id) && a.can_remove(p.id)) {
            if (off < 0) off = p.id;
            else if (worn < 0) { worn = p.id; break; }
        }
    CHECK(off >= 0 && worn >= 0);
    CHECK(a.remove(off));
    a.find(worn)->condition = 1;
    auto want = gh::parts_to_order(job, a, {});
    CHECK(want.size() == 2 && std::count(want.begin(), want.end(), off) == 1 && std::count(want.begin(), want.end(), worn) == 1);
    std::vector<gh::FittedPart> bin = {{off, 3, true, 0}, {worn, 1, true, 0}};  // one good spare, one as bad as fitted
    want = gh::parts_to_order(job, a, bin);
    CHECK(want.size() == 1 && want[0] == worn);
    gh::Job single;
    single.complete.push_back({0, off, 3});  // just that part, perfect
    CHECK(gh::parts_to_order(single, a, {}) == std::vector<int>{off});
    CHECK(gh::parts_to_order(single, a, {{off, 3, true, 0}}).empty());
}

TEST(font_large_text_size) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    gh::BitmapFont f;
    CHECK(f.load(p, "gfx/Gfx24/fonts/standard.png", gh::BitmapFont::kAllChars));
    const std::string t = "Front Windshield";
    const int w = f.width(t), h = f.height();
    f.set_scale(1.25f);
    CHECK(f.width(t) >= w * 5 / 4 && f.width(t) <= w * 5 / 4 + 1);
    CHECK(f.height() == int(float(h) * 1.25f + 0.5f));
    CHECK(f.normal_width(t) == w);
    // a line with a little too little room shrinks back (never below normal) instead of being cut
    std::string s = f.fit(t, w + 5);
    CHECK(s.size() == t.size() + 2 && s[0] == gh::BitmapFont::kSizeMark && s.substr(2) == t);
    CHECK(f.width(s) <= w + 5 && f.width(s) >= w);
    // too little room even at normal: cut as before
    std::string c = f.fit(t, w - 10);
    CHECK(c.substr(c.size() - 3) == "..." && f.width(c) <= w - 10);
    // fit_large never cuts what fits at the normal size
    CHECK(f.width(f.fit_large(t, 10)) == w);
    {
        const gh::BitmapFont::Cap cap(1.0f);  // a tight list keeps the normal size
        CHECK(f.width(t) == w && f.height() == h);
    }
    CHECK(f.width(t) > w);
    f.set_scale(1.0f);
    CHECK(f.fit(t, w + 5) == t && f.width(t) == w);
}

TEST(settings_text_size) {
    gh::Settings s;
    CHECK(s.text_scale() == 1.0f);
    s.big_text = true;
    CHECK(s.text_scale() == 1.25f);
    CHECK(gh::Settings::parse(s.to_text()).big_text);
    s.original_game = true;  // the master switch puts the letters back too
    CHECK(s.text_scale() == 1.0f);
}
