// Enhanced: the painted portraits (faces thread, data/people/people.json) stand in for the old customer pictures
// wherever a job still names one: story jobs' "face" (jobs/random/<face>-s/-h.jpg) and the first chapter's own
// pictures (jobs/<car>/imgNNN.png, which are the same 1999 customers at a smaller size).
#pragma once

#include <functional>
#include <string>

namespace gh {

// Which person and mood an old picture shows: "jobs/random/cop-h.jpg" -> {"cop", "happy"},
// "jobs/cab/img000.png" -> {"cigar", "worried"}. Empty id when it is not one of the old customer pictures.
struct OldFace { std::string id, mood; };
OldFace old_face(const std::string& image);

// The painted picture for an old one, when the pack has it (exists: does the pack hold this file); else "".
std::string painted_for_old(const std::string& image, const std::function<bool(const std::string&)>& exists);

// A story job that names its own painted person (chapter2.json "person": Santa, Mrs. Claus, Jingles): that person's
// picture in the mood the old one shows (happy for the thank-you picture, worried for the request); "" when the
// job names nobody or the pack lacks them.
std::string painted_for_person(const std::string& person, const std::string& image, const std::function<bool(const std::string&)>& exists,
                               const std::string& request_mood = "worried");

}  // namespace gh
