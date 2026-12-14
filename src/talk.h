// Customer talk (Enhanced only): moods, lines that fit who is talking, and customer events.
//
// The line library lives in data/talk/*.txt (installed to talk/ in the pack). A file is a list of sections:
//
//   ; a comment
//   @story mood=angry age=adult,senior then=joyride
//   I lent {kid} the {car} for ONE evening. Look at it.
//   {Kid} says a mailbox jumped out. {A mailbox|The mailbox}. Jumped.
//
// A section header names the category (what the line is for) and filters (who may say it, and when). Every line
// under it is one template. Templates fill {slots} (see slot_ages) and {a|b|c} choices. A person never says the
// same template twice while the pool has fresh ones, and the whole shop avoids lines heard recently (the memory is
// kept in the save), so a regular met a dozen times still has new things to say.
//
// Filters (any number, each "key=a,b"): mood, age (teen young adult senior), sex (m f), role, not_role, kind
// (story regular variant oneoff), vehicle (car bike offroad), season (winter spring summer fall), month (1-12),
// holiday (valentine july4 halloween thanksgiving christmas newyear), time (morning afternoon evening night), weather
// (clear rain snow hot cold), result (great good slow sloppy), event, then (queue a follow-up event), back (yes: only
// for someone met before), notice (paint_fav paint_new paint_old upgrade decal rust none).
#pragma once

#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "assets.h"
#include "jobs.h"

namespace gh {

struct CommentBook;
struct CarInfo;
struct CarDef;

namespace talk {

using Rng = std::function<float()>;  // [0, 1)

enum class Age { teen, young, adult, senior };
const char* age_name(Age a);
std::optional<Age> age_from(const std::string& s);

// The moods a customer can be in (the portrait set, faces thread): every one has a picture per person, or falls
// back to the happy / sad picture.
const std::vector<std::string>& moods();
bool positive_mood(const std::string& mood);
// How a mood reads in a sentence ("in happy tears", "worn out").
std::string mood_words(const std::string& mood);

struct Person {
    std::string id;            // save key (people.json id, or the old face's file name: "granny")
    std::string name;          // full name, may be empty for old faces with none
    std::string call;          // what others call them in talk ("Mrs. Pickett", "the cowboy"); name if empty
    Age age = Age::adult;
    char sex = 'x';            // 'm', 'f', 'x' (no he/she words)
    std::vector<std::string> roles, vehicles;  // vehicles empty = any
    std::string kind = "regular";  // story, regular, variant, oneoff
    std::string happy, sad;    // the old pictures (jobs/random/...), the fallback portraits
    std::string pre, post, thank;  // the old greeting lines (kept: now and then a regular says them as in 1999)
    std::string portraits;     // "faces/people/<id>" when the pack has pictures for them, else ""
    std::string fav_color;     // a paint chart color they love (D6), by name
    std::string twin;          // people.json "twin": the other twin's id (same face, different name)
    bool has_role(const std::string& r) const;
    // A customer at all: story people, shop staff (crew) and one-of-a-kind visitors (unique) never walk in at random.
    bool walks_in() const { return kind != "story" && kind != "crew" && kind != "unique"; }
    bool fits_vehicle(const std::string& v) const;
};

struct Line {
    std::string text;
    uint32_t id = 0;     // hash of the category and template: the seen-line memory's key
    std::map<std::string, std::vector<std::string>> filter;  // key -> allowed values
    std::string then;    // follow-up event this line starts
    std::vector<std::string> needs;  // job slots it can't do without ({lastcar}, {offer}...): skipped when missing
    std::string file;    // where it came from (checker messages)
    int line_no = 0;
};

// What kind of vehicle it is, for fitting its owner (talk/vehicles.txt rows, the Car Editor's Year and Class).
// era: antique (before 1945) classic (to 1975) older (to 1990) modern. cls: family work muscle luxury cab hotrod
// race holiday cruiser tourer sport dirt scooter standard police offroad camper rig.
struct VehicleTag {
    int year = 0;
    std::string era = "older", cls = "family";
    std::vector<std::string> owners;  // roles that especially bring it (vehicles.txt 4th column, or car.json "owner_roles")
    std::string surprise;             // G5: car.json "surprise_owner": an odd owner who comes now and then, with a story
};

struct Library {
    std::map<std::string, VehicleTag> vehicles;  // by folder, lower case
    std::map<std::string, std::vector<Line>> cats;
    std::map<std::string, std::vector<std::string>> pools;  // @pool name: words for {name} slots
    std::vector<Person> cast;
    const std::vector<Line>& lines(const std::string& cat) const;
    const Person* person(const std::string& id) const;
    size_t size() const;  // every template
};

// Parses one library file into lib (sections add up over files). false with error on a malformed header.
bool parse_library(const std::string& text, const std::string& file, Library& lib, std::string& error);
// The cast: the old random customers (from comments.txt, tagged by talk/cast.txt) and people.json people with
// portraits. Then the library files in talk/. false when there is no library (Enhanced talk stays off).
bool load_library(const AssetPack& pack, const CommentBook& book, Library& lib, std::string& error);
// vehicles.txt lines: folder | year | class | owner roles (space separated, optional)
bool parse_vehicles(const std::string& text, Library& lib, std::string& error);
std::string era_of(int year);
const std::vector<std::string>& vehicle_classes();
// The tag for a vehicle: its vehicles.txt row, the car.json year and class, the year in its name, its type.
VehicleTag vehicle_tag(const Library& lib, const CarInfo* car, const std::string& kind_id);
// How well a person of this age fits the vehicle (1 normal, below 0.3 an odd match that gets a twist story).
float age_fit(const VehicleTag& v, Age a);
// age_fit times the boost for roles that tend to own it: the weight for picking who brings it in.
float owner_fit(const VehicleTag& v, const struct Person& p, Age a);
// cast.txt lines: id | age | sex | roles (space separated) | call | fav color | vehicles
bool parse_cast(const std::string& text, Library& lib, std::string& error);
// people.json (shared with the faces and crowd threads): fields id, name, age, sex, roles, vehicles, kind.
void merge_people(const nlohmann::json& doc, const AssetPack& pack, Library& lib);

// What the shop knows about a customer (the Customer Book, regulars remembering you).
struct PersonLog {
    int jobs = 0;
    int first = 0, last = 0;        // shop job counter when first and last seen
    std::string last_car;           // short name of the car they last brought
    std::vector<std::string> moods; // pickup moods, oldest first (last 12)
    bool grown = false;             // D2: came back older
    int happy = 0, unhappy = 0;
};

// A follow-up waiting to happen (D1 two-part jobs, D2 grow-ups, D7 word of mouth, D9 a bounced check paid back).
struct Pending {
    std::string event;     // follow-up category: "follow" lines with event=<this>
    std::string person;    // who comes (or, for a referral, who sent them)
    std::string car;       // the car it was about (short name)
    int due = 0;           // shop job counter it may happen from
    int until = 0;         // and expires after (0 never)
    float money = 0;       // a check to pay back
};

// A find-me-a-car order (D8).
struct Wanted {
    int car_id = -1;
    std::string person, car;
    float max_price = 0, fee = 0;
    int until = 0;
    bool active() const { return car_id >= 0; }
};

// Everything talk keeps in the save (Mechanic::talk).
struct State {
    int counter = 0;                       // random customers so far (the shop's clock for follow-ups)
    std::deque<uint32_t> recent;           // lines the shop heard lately (any customer), newest last
    std::map<std::string, std::vector<uint32_t>> said;  // per person: every line they've said, oldest first
    std::map<std::string, PersonLog> people;
    std::vector<std::string> deck;         // one-off customers not met yet, shuffled
    std::vector<Pending> pending;
    Wanted wanted;
    std::set<std::string> holidays_done;   // "halloween-2026"
    bool legend_done = false;
    nlohmann::json again;                  // Groundhog Day: Weather Wally's job, to come in again just the same
    std::map<std::string, int> repeat_cats;  // not saved: the same, by category
    int repeats = 0;  // not saved: lines a person said again (the variety check counts them)
    int last_call = -100, last_haggle = -100, last_bad = -100, last_find = -100, last_mystery = -100;
    int last_pile = -100;  // the last sell pile ask (jobs counter)
    int last_chassis = -100;  // the last rare chassis trade offered (jobs counter, trades.h C2)
    nlohmann::json to_json() const;
    static State from_json(const nlohmann::json& j);
};
inline constexpr size_t kRecent = 400;   // shop-wide memory
inline constexpr size_t kPerPerson = 600;

// Settings "Holiday Events": everything (visitors, lines, story), lines only, or off (no holiday at all).
enum class HolidayMode { full, lines, off };
void set_holiday_mode(HolidayMode m);
HolidayMode holiday_mode();
int easter_day_of_year(int year);

constexpr float kSleighNorthPole = 0.72f;  // December Sleigh jobs brought by Santa, Mrs. Claus or an elf (else a townsperson)
constexpr float kElfErrand = 0.05f;        // December car jobs (to the 24th) an elf brings in

// When and where (C6, C7): the real date and hour, and the day's weather (rolled from the date, by season).
struct When {
    int year = 2000, month = 6, day = 25, hour = 12;  // an ordinary summer day, no holiday
    std::string season() const;     // winter spring summer fall
    std::string holiday() const;    // "" or groundhog valentine stpatrick easter mothersday fathersday july4 halloween thanksgiving christmas newyear
    std::string time() const;       // morning afternoon evening night
    std::string weather;            // clear rain snow hot cold
    static When now();
    static std::string weather_for(int year, int month, int day);
};

// Who is talking, about what.
struct Ctx {
    const Person* person = nullptr;
    Age age = Age::adult;
    std::string mood = "neutral";
    std::string vehicle = "car";    // car bike offroad
    std::string noun = "car";       // car, bike, quad, kart...
    std::string car;                // short name ("Mustang")
    std::string era, cls, model;    // the vehicle's era and class (VehicleTag), its folder (lines for one model)
    std::string twist;              // why an odd owner has it (inherited raffle barn saved borrowed restoring late gift)
    std::string result, notice, event;
    bool back = false;              // met before
    When when;
    std::map<std::string, std::string> slots;  // part, minutes, fee, decal, color, lastcar, mycar, referrer...
};

// The slots a line may use, and which ages may say a line with it ("kid" needs a parent: adult or senior...).
// Unknown slots are an error for the checker.
const std::map<std::string, std::vector<Age>>& slot_ages();
// A line passes the context's filters.
bool fits(const Line& l, const Ctx& c);
// Fills a template: slots, {a|b} choices, capitals, a/an. Unfilled slots stay as {name} (the checker flags them).
std::string fill(const Library& lib, const std::string& text, const Ctx& c, const Rng& rnd);
// Picks a fitting line the person hasn't said and the shop hasn't heard lately, fills it and remembers it.
// "" when no line fits. pick_line gives the template (nullptr none) without remembering.
const Line* pick_line(const Library& lib, const State& st, const std::string& cat, const Ctx& c, const Rng& rnd);
std::string say(const Library& lib, State& st, const std::string& cat, const Ctx& c, const Rng& rnd, std::string* then = nullptr);
void remember(State& st, const std::string& person, uint32_t id);

// The short name customers use for a vehicle: "1967 Ford Mustang" -> "Mustang", "F350" -> "F-350".
std::string short_car_name(const std::string& name, int car_id);
// "car", "bike" or "offroad" for the lines' vehicle filter, from the vehicle's type id (kind_key).
std::string vehicle_group(const std::string& kind_id);

// ---- Jobs ----

struct DressInput {
    const CarInfo* car = nullptr;
    std::string kind_id = "car", noun = "car";
    int skill = 0;
    std::string player;             // the mechanic's name
    std::vector<std::string> lot;   // short names of the player's own cars in the lot (D10)
    When when;
    const CarDef* def = nullptr;    // the job car's model (mystery hints name its parts)
    const AssetPack* pack = nullptr;  // which portraits exist
    std::function<float(int car_id)> value_of;  // a car's going price (find-me-a-car orders)
};

// Turns a fresh random job (make_random_job, before add_extras) into a talking customer: picks the person (a due
// follow-up, a referral, a one-off from the deck or a regular), a mood and maybe an event (rush, mystery noise,
// haggle, phone call, bad payer), and writes the request in their words around the damage the job found. Sets
// job.talk and the request picture. Returns false (job untouched) when the library is empty.
bool dress_job(const Library& lib, State& st, Job& job, const DressInput& in, const Rng& rnd);
// The extra wishes in the customer's own words (add_extras' say hook): kind name, slots, the old line.
std::string extra_line(const Library& lib, State& st, const Job& job, const std::string& kind,
                       const std::map<std::string, std::string>& slots, const std::string& fallback, const Rng& rnd);
// After add_extras: deal changes from the mood (B10): an angry customer's deadline, a smug one's paint wish.
void mood_deal(const Library& lib, State& st, Job& job, const DressInput& in, const Rng& rnd);
// The talk fields of a dressed job (job.talk), with defaults.
std::string job_person(const Job& j);
std::string job_mood(const Job& j);
bool job_flag(const Job& j, const char* flag);  // "haggle", "call", "bad", "mystery", "rush", "plain"

// Picture for a person in a mood: their own portrait, else the old happy / sad one. pack decides what exists.
std::string portrait(const Person& p, const std::string& mood, const AssetPack& pack);

// D4: the price the customer asks for, and what they say when the player says no.
float haggle_price(const Job& j);
struct Answer { std::string text; bool walk = false; };
Answer haggle_answer(const Library& lib, State& st, const Job& j, bool accept, const DressInput& in, const Rng& rnd);

// D3: the mid-job phone call. call_due: worked long enough on a job that has one waiting. call_text: what they say;
// main sets job.talk "called" once the player has answered.
bool call_due(const Job& j, int seconds_on_job);
std::string call_text(const Library& lib, State& st, const Job& j, const std::string& wish, float pay, const DressInput& in, const Rng& rnd);

// D5 mystery noise: the hints the Job Help box cycles through, vaguer first.
std::vector<std::string> mystery_hints(const Library& lib, State& st, const Job& j, const CarDef& def, const DressInput& in, const Rng& rnd);

// The car as it leaves (D6, B9).
struct Pickup {
    int seconds = 0;               // time worked
    int paint_in = -1, paint_out = -1;   // chart colors at the start and at the end (-1 unknown)
    int worn_in = 0, worn_out = 0;
    int upgrades = 0;              // custom parts fitted that nobody asked for
    int decals = 0;                // stickers put on that nobody asked for
    std::string holiday_part;      // a holiday bolt-on fitted that nobody asked for ("Reindeer Antlers"), "" none
    std::string holiday_decal;     // a holiday sticker put on that nobody asked for, "" none
    bool extras_done = true;
};
struct PickupResult {
    std::string text;              // the thank-you
    std::string mood;              // the face that goes with it
    std::string result;            // great good slow sloppy
    float fee_factor = 1.0f;       // bad payer: less; excited: a tip
    std::string note;              // a second box ("The check bounced..."), "" for none
    bool turned_around = false;    // an angry customer left happy (D15)
    std::string title;             // a title earned (the legend's visit)
};
// Expected minutes of work for a job (B9 "late"): grows with the parts to fix.
int expected_seconds(const Job& j);
// The holiday a holiday bolt-on belongs to (holiday picks P1-P6): "christmas", "halloween", "july4", "easter",
// "valentine", or "" for any other part.
std::string holiday_part_theme(const std::string& part_name);
PickupResult pickup(const Library& lib, State& st, const Job& j, const Pickup& p, const DressInput& in, const Rng& rnd);

// D7/D9/D1: things that happen on the way to the next customer, shown before the request (a check paid back...).
struct Arrival { std::string title, text; float cash = 0; };
std::optional<Arrival> before_next(const Library& lib, State& st, const DressInput& in, const Rng& rnd);

// D8: an order offered now and then (Handy up). offer: fills st.wanted when the player says yes (accept_find).
struct FindOffer { int car_id = -1; std::string car, person, text; float max_price = 0, fee = 0; };
std::optional<FindOffer> find_offer(const Library& lib, State& st, const std::vector<const CarInfo*>& pool,
                                    const DressInput& in, const Rng& rnd);
void accept_find(State& st, const FindOffer& f);
// Trades at pickup (trades.h): how the customer regards the shop (X3: 1 a regular who likes you, -1 grumpy, 0) and
// their words: the offer (X1, slots {part} and {fits}), and their answer to Trade or to Cash.
int trade_regard(const State& st, const Job& j);
int regular_jobs(const State& st, const Job& j);  // jobs this job's customer has had from you
// C1: a regular's rare chassis offer ({car} the chassis' vehicle) and the line when you take it.
struct ChassisLines { std::string ask, took; };
ChassisLines chassis_lines(const Library& lib, State& st, const Job& j, const DressInput& in, const std::string& car, const Rng& rnd);
// The trade lines. fits "" (decals, a color): the offer comes from trade_ask_goods, which says no vehicle.
struct TradeLines { std::string ask, took, cash; };
TradeLines trade_lines(const Library& lib, State& st, const Job& j, const DressInput& in, const std::string& part,
                       const std::string& fits, const std::string& mood, const Rng& rnd);
// X2: a haggler offers a part on top of a smaller cut ({offer} the new price, {part}, {fits}; fits "" = goods).
std::string haggle_trade_line(const Library& lib, State& st, const Job& j, const DressInput& in, const std::string& part,
                              const std::string& fits, float offer, const Rng& rnd);
// X8: a pile buyer offers a swap instead of cash ({part} theirs, {mine} the pile part, {fits}); took = after the swap.
struct SwapLines { std::string ask, took; };
SwapLines pile_swap_line(const Library& lib, State& st, const std::string& person, const std::string& part, const std::string& fits,
                           const std::string& mine, const Rng& rnd);
// Sell pile (Enhanced): now and then someone asks to buy a spare part from the pile. The caller passes the pile's
// parts with their worth (sellpile::part_worth) and keep flags; parts flagged keep are never asked for. The offer is
// a good price, 80-95% of the worth, rounded to $5. sold/kept: their answer when you sell or keep it.
struct PileItem { std::string part, vehicle; float worth = 0; bool keep = false; };  // vehicle: "car", "bike"...
struct PileAsk { int index = -1; std::string person, text, sold, kept; float price = 0; };
std::optional<PileAsk> pile_ask(const Library& lib, State& st, const std::vector<PileItem>& items, const When& when, const Rng& rnd);
// The player has the car (in the lot): the customer's words and what they pay. Expired orders: a line, once.
std::string find_handover_text(const Library& lib, State& st, const DressInput& in, const Rng& rnd);
std::string find_expired_text(const Library& lib, State& st, const DressInput& in, const Rng& rnd);

// D11/D12: holiday visitors and the legend. Which one is due today (or ""), and dressing its job.
std::string visitor_due(const State& st, const When& w, int skill, const Rng& rnd);
// Cars a visitor likes to come in (official car ids, best first; any car when none of them is installed).
std::vector<int> visitor_cars(const std::string& visitor);
// Groundhog Day: Weather Wally's job once more, word for word (the job after his); nullopt when none is waiting.
std::optional<Job> groundhog_again(State& st);
bool dress_visitor(const Library& lib, State& st, Job& job, const std::string& visitor, const DressInput& in, const Rng& rnd);

// The Customer Book (D14) and photo wall (D13): everyone met, most recent first.
struct Met { const Person* person; PersonLog log; };
std::vector<Met> met_people(const Library& lib, const State& st);

// The talking context of a dressed job (who, mood, family words), for lines said later (diagnose.h).
Ctx job_ctx(const Library& lib, const Job& j, const DressInput& in);

// C8: every line through every kind of customer. Problems as readable messages ("talk/moods.txt:12: ...").
std::vector<std::string> check_library(const Library& lib);

}  // namespace talk
}  // namespace gh
