// Gap-check N4 (Enhanced): quick service jobs. Short filler jobs a real shop lives on: an oil change, brake pads,
// a battery, wiper blades, a coolant flush, spark plugs. A few wear parts, a small fee, a few minutes. The customer
// says it in their own words (talk cat "service", event = the service key); no extra wishes, no mystery noises.
#pragma once

#include <optional>
#include <string>
#include <vector>

#include "cardef.h"
#include "jobgen.h"
#include "jobs.h"

namespace gh::service {

// The services, in the order they are offered: "oil", "brakes", "battery", "wipers", "coolant", "plugs".
const std::vector<std::string>& keys();
// Which service a part belongs to ("" none): the part's own "service" tag when the data has one, else its name
// ("Oil Filter" and "Engine Oil" are both "oil", "Front Brake Pads" and a semi's "Front Brake Shoes" are "brakes").
std::string of(const PartDef& d);
// The services this model can have: each needs at least one stock part.
std::vector<std::string> offered(const CarDef& def);
// How often a random customer comes for a service instead of a repair (0 in Original mode, by skill: rookies more).
float chance(int skill);
// A service job on this model: the service's parts worn out, everything else fine. want = a service key, or ""
// for a weighted pick (now and then two services at once). Nothing when the model has none of the parts.
std::optional<Job> make(const CommentBook& book, const CarDef& def, const JobRandom& rnd, const JobTuning& t,
                        const std::string& want = "");
// A job made by make() carries its services in job.talk["service"] ("oil" or "oil,wipers").
std::vector<std::string> job_services(const Job& j);
// Plain words for a service, for the job box when the talk library has no line ("an oil change").
std::string words(const std::string& key);

}  // namespace gh::service
