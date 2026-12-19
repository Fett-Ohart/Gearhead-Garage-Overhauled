// Enhanced sell pile: up to kCap spare parts, of any car models, set aside to sell together (the Workshop tray's third
// slot, the JunkYard's whole-pile offer, the Auction's parts lot on sale days). The pile lives in Mechanic::sell_pile
// (save key "sell_pile"); these helpers are shared by every place that fills, prices or sells it.
#pragma once

#include <functional>

#include "cardef.h"
#include "mechanic.h"

namespace gh::sellpile {

constexpr int kCap = 12;

// The car model of a part (CD_ID to its definition), or nullptr when it is unknown.
using DefFor = std::function<const CarDef*(int car_id)>;

// keep?: a part worth thinking twice about before selling it in a pile. Rare = an aftermarket part costing
// kRareCustom or more new, or any part costing kRarePart or more new. Worked out from the part data each time, never
// stored. (Shared with the Storeroom's keep-safe flag; trade-only parts get added here when trades exist.)
constexpr float kRareCustom = 1000, kRarePart = 2500;
bool keep_flag(const PartDef& d);
bool keep_flag(const DefFor& def, const OwnedPart& p);
// What the part is worth in its condition (the same value as the Parts Bin and the auction's guide); 0 if unknown.
float part_worth(const DefFor& def, const OwnedPart& p);
// Does this pile item go in a whole-pile sale? Not a part from a job still open, and keep? parts only when OK'd
// (or include_keep).
bool goes(const DefFor& def, const SellItem& it, bool include_keep);
// Extra for selling many parts at once: nothing for one, rising to 15% of the worth for a full pile.
float pile_bonus(int count);
// The pile's price: the sum of part_worth x rate (callers pick 0.6..0.8), times 1 + pile_bonus(count). Parts with the
// keep? flag count only when include_keep or the player OK'd them (SellItem::keep_ok).
float offer(const DefFor& def, const Mechanic& m, float rate, bool include_keep);
// Moves part i of the car model's Parts Bin onto the pile. false when the pile is full or there is no such part.
bool add(Mechanic& m, int car_id, size_t bin_index);
// The player says the keep? parts may go too: OKs every pile item not held for an open job. Returns how many.
int ok_keep_parts(Mechanic& m);
// Puts pile item i back into the Parts Bin of its car model.
void take_back(Mechanic& m, size_t i);
// Sells the pile for price: the parts that went (all, or all but un-OK'd keep? parts) leave it and the cash is paid.
// Returns how many parts were sold. Records and achievements are up to the caller.
int sell_all(Mechanic& m, const DefFor& def, float price, bool include_keep);
// Sells only pile item i for price (a customer who asked for that one part). false when there is no such item.
bool sell_one(Mechanic& m, size_t i, float price);

}  // namespace gh::sellpile
