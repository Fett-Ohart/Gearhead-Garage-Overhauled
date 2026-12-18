// Deep check pass 2 (Dec 18): platforms, locked states, Classic.
#include "calendar.h"
#include "settings.h"
#include "storeroom.h"

// Days played in Classic (or practice) move the calendar on without running the day hooks, so switching back to
// Overhauled doesn't bill every missed day at once.
TEST(pass2_calendar_skip_bills_no_missed_days) {
    gh::cal::clear_hooks();
    int days = 0;
    gh::cal::on_new_day([&](gh::Mechanic&, int) { ++days; });
    gh::Mechanic m;
    gh::cal::tick(m, 3);  // the calendar starts counting
    m.work_time = gh::cal::kDaySeconds * 10;  // ten days of Classic play
    gh::cal::skip(m);
    CHECK((gh::cal::tick(m, 3)) == (0));
    CHECK((days) == (0));
    m.work_time += gh::cal::kDaySeconds;  // back in Overhauled: one more day runs as usual
    CHECK((gh::cal::tick(m, 3)) == (1));
    CHECK((days) == (1));
    gh::Mechanic fresh;  // a career the calendar never started stays unstarted
    fresh.work_time = gh::cal::kDaySeconds * 5;
    gh::cal::skip(fresh);
    CHECK((fresh.cal_day) == (0));
    gh::cal::clear_hooks();
}

// A first-launch window bigger than the screen shrinks to fit, same shape; one that fits is left alone.
TEST(pass2_window_fits_the_screen) {
    CHECK((gh::fit_window(1280, 960, 1920, 1040)) == (0));
    const int w = gh::fit_window(1280, 960, 1366, 728);  // a 1366x768 laptop with a taskbar
    CHECK(w > 0 && w <= 1366 && w * 960 / 1280 <= 728 - 40);
    const int deck = gh::fit_window(1280, 960, 1280, 800);  // Steam Deck desktop
    CHECK(deck > 0 && deck * 960 / 1280 <= 760);
}

// Random jobs all have one id: parts held for the job in one bay are not touched by RESTART or the end of a random
// job in another bay. Shelf parts taken into the job's bin go back on the shelf on RESTART.
TEST(pass2_job_tags_stay_with_their_bay) {
    namespace st = gh::storeroom;
    gh::Mechanic m;
    m.store_level = 2;
    m.job = gh::kRandomJobId;
    m.bay = 0;
    gh::StoredPart a;
    a.part = storeroom_part(200);
    st::tag_for_job(m, a);
    gh::SellItem pa;
    pa.part = storeroom_part(202);
    st::tag_for_job(m, pa);
    m.store.push_back(a);
    m.sell_pile.push_back(pa);
    m.bay = 1;  // another random job in Bay 2
    gh::StoredPart b;
    b.part = storeroom_part(201);
    st::tag_for_job(m, b);
    m.store.push_back(b);
    CHECK(st::restart_job(m, gh::kRandomJobId) == 1);
    CHECK(m.store.size() == 1 && m.store[0].part.id == 200 && m.sell_pile.size() == 1);  // Bay 1's parts stay
    st::job_ended(m);  // Bay 2's job paid: Bay 1's marks stay
    CHECK(m.store[0].job == gh::kRandomJobId && m.store[0].job_bay == 0 && m.sell_pile[0].job == gh::kRandomJobId);
    const auto back = gh::Mechanic::from_json(m.to_json());
    CHECK(back && back->store.size() == 1 && back->store[0].job_bay == 0 && back->sell_pile[0].job_bay == 0);
    m.bay = 0;
    // a shelf part taken into Bay 1's bin, then RESTART: the bin is back as it was and the part is back on the shelf
    gh::StoredPart spare;
    spare.part = storeroom_part(203);
    m.store.push_back(spare);
    st::taken_for_job(m, m.store.back());
    st::take(m, m.store.size() - 1, false);
    CHECK(m.job_taken.size() == 1);
    const auto saved = gh::Mechanic::from_json(m.to_json());
    CHECK(saved && saved->job_taken.size() == 1 && saved->job_taken[0].part.id == 203);
    st::restart_job(m, gh::kRandomJobId);
    CHECK(m.job_taken.empty());
    CHECK(std::any_of(m.store.begin(), m.store.end(), [](const gh::StoredPart& s) { return s.part.id == 203 && s.job < 0; }));
    CHECK(m.sell_pile.empty());  // Bay 1's pile part went back to its bin
    // Closed Down: every mark goes
    gh::SellItem q;
    q.part = storeroom_part(204);
    st::tag_for_job(m, q);
    m.sell_pile.push_back(q);
    st::clear_job_tags(m);
    CHECK(m.sell_pile[0].job == -1 && m.sell_pile[0].job_bay == -1);
}

// Saves from before 1.4 have job marks with no bay: they still match (and clear) as before.
TEST(pass2_old_job_tags_without_bay_still_work) {
    namespace st = gh::storeroom;
    gh::Mechanic m;
    m.store_level = 2;
    m.job = 7;
    m.bay = 1;
    gh::StoredPart a;
    a.part = storeroom_part(200);
    a.job = 7;  // job_bay -1
    m.store = {a};
    CHECK(st::restart_job(m, 7) == 1 && m.store.empty());
    m.store = {a};
    st::job_ended(m);
    CHECK(m.store[0].job == -1);
}
