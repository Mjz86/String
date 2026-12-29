/*MIT License

Copyright (c) 2026 Mjz86

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/
// usage_aquarium.hpp -- "aquarium": a public aquarium's daily-operations log
// over the containers + lifetime + id family (unordered_vector.hpp, ring.hpp,
// ccoro.hpp, id.hpp, lifetimes.hpp, memories.hpp, outputs.hpp). first-time
// user; every expected answer below was hand-derived on paper BEFORE the first
// run (a small include/protocol smoke-probe was compiled first to learn the
// ccoro entry protocol and the __PRETTY_FUNCTION__ name format -- it pinned no
// answers; every table below is derived from the header text).
//
// -------------------------- the domain story ------------------------------
// 5 tanks: T0 "Reef Gateway" (tag type reef_gateway_t), T1 "Shark Tunnel"
// (shark_tunnel_t), T2 "Ray Lagoon" (ray_lagoon_t), T3 "Jelly Gallery"
// (jelly_gallery_t), T4 "Quarantine Bay" (quarantine_bay_t). Tank ids come from
// id.hpp (type-name ids). 12 fish across the 5 tanks ride the census
// (unordered_vector_str_t, tag keys "F01".."F12"); the morning feeding rounds
// walk as a ccoro sequence (each tank yields (tank, food_grams, done)); the
// last-8 water-quality readings ride ring.hpp (an index ring over caller-owned
// slots); the scrubber-cage borrows are records whose every move the
// lifetimes.hpp indicator traces; the quarantine bay keeps a fixed scratchpad
// driven by memories.hpp; the keeper's end-of-day report prints through the
// mjz_cout_t_ template face of outputs.hpp.
//
// --------------------- hand-derivation summary ---------------------------
// CENSUS (unordered_vector.hpp): insert appends the value and returns the NEW
// back slot, so F01..F12 (inserted in order) get slots 0..11. insert on an
// existing key returns the EXISTING slot and does NOT overwrite the value
// (insert-or-find, not upsert: unordered_vector.hpp:143-145). erase(key) is
// swap-and-pop (unordered_vector.hpp:176-191): erasing a slot that is not the
// back moves the LAST record into the hole; the moved fish's KEY lookup still
// works (tree relink) but any slot id you saved for it is stale:
//   erase F04 (slot 3): F12 (back, slot 11) moves to slot 3; size 11.
//   erase F07 (slot 6): F11 (back, slot 10) moves to slot 6; size 10.
//   reinsert F04 -> slot 10; reinsert F07 -> slot 11; size 12.
// final mapping (hand): 0:F01 1:F02 2:F03 3:F12 4:F05 5:F06 6:F11 7:F08 8:F09
// 9:F10 10:F04 11:F07 -- so find(F12)==3 although its insert-time slot was 11,
// while the id.hpp tank ids (compile-time type names/hashes) cannot move.
// Erasing the CURRENT back moves nothing. Interning (interning_vector_t) is
// append-only: interning the 12 fishes' tank-name hashes (first-seen order
// T0,T1,T2,T3,T4) gives ids 0,0,0,1,1,1,2,2,3,3,2,4 and size 5.
//
// RING (ring.hpp): capacity-8 index ring; enqueue() returns the slot to WRITE,
// dequeue() the slot to READ; both answer uintlen_t(-1) when full/empty.
// head/tail are monotone counters, tail-head=size, head is kept < capacity by
// normalize(). Pushing h0..h7 fills slots 0..7 (head=0 tail=8, full; a 9th
// enqueue is REFUSED with -1). Keep-last-8: drop-oldest then push:
//   h8: dequeue()->0 (h0 dropped, head=1), enqueue()->0 (h8 in slot 0,
//       head=1 tail=9, front=1 back=0);
//   h9: dequeue()->1 (h1 dropped, head=2), enqueue()->1 (head=2 tail=10,
//       front=2 back=1).
// FIFO window = h2..h9 at slots (2+k)%8 = 2,3,4,5,6,7,0,1. Draining 8 slots
// dequeues exactly 2,3,4,5,6,7,0,1 and leaves head==tail==2: the physical
// origin never rewinds (after drain, after clear(), the next write goes to the
// OLD head slot, not slot 0). A capacity-0 ring is empty AND full at once.
//
// CCORO (ccoro.hpp): a frame = {program_counter, state_machine_fnp}; pc=1 means
// on_start; each execute()/resume() drives the state machine once from its pc;
// reached_nth_suspend(n) parks at pc=n; achieved_final_suspend() sets pc=0
// (is_done); destroy() re-enters at pc==0 (the cleanup state) and
// end_final_suspend() nulls the fnp (is_none). request_cancel() negates a
// positive pc (sticky: reached_nth_suspend keeps the sign); a well-behaved
// state machine fast-forwards to final suspend when entered with pc<0.
// reached_retry() re-enters the same state inside ONE execute call.
// Feeding plan (5 steps): (T0,120) (T1,850) (T2,400, retries once) (T3,35)
// (T4,12, done) -> pc trace 2,3,4,5,0, total 1417 g; the canceled run (cancel
// at pc=3) feeds 2, skips 3.
//
// LIFETIMES (lifetimes.hpp): lifetimes_indicator_t prints every special
// member when MJZ_DO_DEBUG_COUT is on (this file pre-defines it). Cage borrows
// derive from it, so the swap-and-pop erase is countable: erasing a MIDDLE
// cage = exactly 1 move-assign ("[move]=") + 1 dtor (the popped back);
// erasing the CURRENT back = 0 move-assigns + 1 dtor. A reference taken at a
// slot keeps pointing at that slot: after a middle erase it silently shows the
// MOVED-IN record (borrow = slot alias, not record alias).
//
// MEMORIES (memories.hpp): the quarantine scratchpad is memset/memcpy/memcpy_
// swap driven; unbounded_stack_t<8> is a downward bump: push(13) reserves 16
// bytes, push(4) reserves 8, pop rewinds. byteswap(0x01020304)=0x04030201;
// bitswap(0x01020304)=0x20C04080 (full 32-bit reversal). mjz_binary_search on
// doses {2,5,8,12,20}: lower_bound(8)=2, upper_bound(8)=3, lower(13)=4,
// lower(21)=5, lower(1)=0, lower(5)=1.
//
// OUTPUTS (outputs.hpp): mjz_cout_t_<Cout_get> is a template sink -- passing
// my own always-on getter prints unconditionally; the default mjz_debug_cout
// is gated by MJZ_DO_DEBUG_COUT (compiled out in a plain release build:
// outputs.hpp:36-44 `if constexpr (log)`).

#ifndef MJZ_DO_DEBUG_COUT
#define MJZ_DO_DEBUG_COUT 1 // pre-include knob: lifetimes.hpp traces need it on
#endif

#ifndef MJZ_USERS_USAGE_AQUARIUM_FILE_
#define MJZ_USERS_USAGE_AQUARIUM_FILE_

#include "../../../ccoro.hpp"            // morning feeding rounds
#include "../../../id.hpp"               // tank ids
#include "../../../lifetimes.hpp"        // scrubber-cage borrow tracing
#include "../../../memories.hpp"         // quarantine scratchpad
#include "../../../outputs.hpp"          // keeper's report
#include "../../../ring.hpp"             // water-quality index ring
#include "../../../unordered_vector.hpp" // census + interning containers

#if !(MJZ_DO_DEBUG_COUT && MJZ_WITH_iostream)
#error "usage_aquarium.hpp must be included FIRST (it pre-defines " \
       "MJZ_DO_DEBUG_COUT=1 for its lifetimes trace checks)"
#endif

namespace aquarium_demo {
using namespace mjz;
using ull = unsigned long long;

inline constexpr version_t version_v{};

// ------------------------- the check helper (reference shape) -----------
inline ull g_checks = 0;
inline ull g_failed = 0;
inline void check(const char *what, bool ok) noexcept {
  ++g_checks;
  std::printf("  [%s] check %2llu: %s\n", ok ? "PASS" : "FAIL", g_checks, what);
  if (!ok) {
    ++g_failed;
  }
}

// ------------------------- the scenario data (hand) ---------------------
struct tank_tag_t {
  const char *label;
  const char *spelling;
};
inline constexpr std::array<tank_tag_t, 5> hand_tanks{{
    {"Reef Gateway", "reef_gateway"},
    {"Shark Tunnel", "shark_tunnel"},
    {"Ray Lagoon", "ray_lagoon"},
    {"Jelly Gallery", "jelly_gallery"},
    {"Quarantine Bay", "quarantine_bay"},
}};
// the 5 tank tag TYPES (id.hpp mints each tank's stable id from its type)
struct reef_gateway_t {};
struct shark_tunnel_t {};
struct ray_lagoon_t {};
struct jelly_gallery_t {};
struct quarantine_bay_t {};

template <size_t Cap, size_t N>
constexpr std::array<char, Cap> pad_str(const char (&s)[N]) noexcept {
  static_assert(N - 1 <= Cap);
  std::array<char, Cap> ret{};
  for (size_t i = 0; i + 1 < N; ++i) {
    ret[i] = s[i];
  }
  return ret;
}

struct fish_rec_t {
  std::array<char, 24> species{};
  uintlen_t tank{};
  MJZ_CX_FN bool operator==(const fish_rec_t &) const noexcept = default;
};
struct fish_row_t {
  std::array<char, 12> tag{};
  std::array<char, 24> species{};
  uintlen_t tank{};
};
// 12 fish across 5 tanks (tag, species, tank) -- insertion order F01..F12:
inline constexpr std::array<fish_row_t, 12> hand_fish{{
    {pad_str<12>("F01"), pad_str<24>("Ocellaris Clownfish"), 0},
    {pad_str<12>("F02"), pad_str<24>("Blue Tang"), 0},
    {pad_str<12>("F03"), pad_str<24>("Regal Angelfish"), 0},
    {pad_str<12>("F04"), pad_str<24>("Zebra Moray"), 1},
    {pad_str<12>("F05"), pad_str<24>("Blacktip Reef Shark"), 1},
    {pad_str<12>("F06"), pad_str<24>("Tawny Nurse Shark"), 1},
    {pad_str<12>("F07"), pad_str<24>("Cownose Ray"), 2},
    {pad_str<12>("F08"), pad_str<24>("Giant Oceanic Manta Ray"), 2},
    {pad_str<12>("F09"), pad_str<24>("Moon Jellyfish"), 3},
    {pad_str<12>("F10"), pad_str<24>("Crystal Jellyfish"), 3},
    {pad_str<12>("F11"), pad_str<24>("Cleaner Wrasse"), 2},
    {pad_str<12>("F12"), pad_str<24>("Banggai Cardinalfish"), 4},
}};
// hand: insert returns the new back slot, so F0k -> slot k-1 (0..11).

// the swap-and-pop drama (hand): the final slot of EVERY fish, indexed by
// fish (F01 first ... F12 last): F04 re-registers as the new back 10 and F07
// as 11; F11 was swapped into F07's hole 6 and F12 into F04's hole 3 --
// every other fish keeps its intake slot.
inline constexpr std::array<uintlen_t, 12> hand_final_slots{
    {0, 1, 2, 10, 4, 5, 11, 7, 8, 9, 6, 3}};

// water-quality readings, fixed-point (hour, pH x100, O2 x10 mg/L):
struct reading_t {
  uintlen_t hour{};
  uintlen_t ph{};
  uintlen_t o2{};
};
inline constexpr std::array<reading_t, 10> hand_readings{{
    {6, 812, 69},
    {7, 818, 67},
    {8, 821, 65},
    {9, 815, 68},
    {10, 809, 70},
    {11, 803, 72},
    {12, 798, 74},
    {13, 805, 71},
    {14, 811, 68},
    {15, 807, 73},
}};
inline constexpr uintlen_t RING_CAP = 8;

// morning feeding rounds: 5 steps (tank, grams, done):
struct feed_row_t {
  uintlen_t tank{};
  uintlen_t grams{};
  bool done{};
};
inline constexpr std::array<feed_row_t, 5> hand_feeding{{
    {0, 120, false},
    {1, 850, false},
    {2, 400, false}, // Ray Lagoon: the rays must settle first (one retry)
    {3, 35, false},
    {4, 12, true},
}};
inline constexpr uintlen_t HAND_FEED_TOTAL = 120 + 850 + 400 + 35 + 12; // 1417

// scrubber-cage borrows (cage tag, tank, minutes):
struct cage_borrow_t : mjz::lifetimes_indicator_t {
  std::array<char, 8> cage{};
  uintlen_t tank{};
  uintlen_t minutes{};
};
inline constexpr std::array<std::array<char, 8>, 4> hand_cages{{
    pad_str<8>("CAGE-1"),
    pad_str<8>("CAGE-2"),
    pad_str<8>("CAGE-3"),
    pad_str<8>("CAGE-4"),
}};

// ------------------------- tiny local helpers ---------------------------
inline ull count_of(const std::string &hay, const char *needle) noexcept {
  ull n = 0;
  size_t pos = 0;
  const std::string nd(needle);
  while ((pos = hay.find(nd, pos)) != std::string::npos) {
    ++n;
    pos += nd.size();
  }
  return n;
}
struct cout_capture_t {
  std::ostringstream ss{};
  std::streambuf *old{std::cout.rdbuf(ss.rdbuf())};
  ~cout_capture_t() { std::cout.rdbuf(old); }
};
// the independent census oracle: plain vector + my own swap-and-pop
using oracle_row_t = std::pair<std::array<char, 12>, fish_rec_t>;
inline std::optional<uintlen_t> oracle_find(std::vector<oracle_row_t> &v,
                                            const std::array<char, 12> &k) {
  for (size_t i = 0; i < v.size(); ++i) {
    if (v[i].first == k) {
      return uintlen_t(i);
    }
  }
  return std::nullopt;
}
inline bool oracle_erase(std::vector<oracle_row_t> &v,
                         const std::array<char, 12> &k) noexcept {
  for (size_t i = 0; i < v.size(); ++i) {
    if (v[i].first == k) {
      if (i + 1 != v.size()) {
        v[i] = std::move(v.back());
      }
      v.pop_back();
      return true;
    }
  }
  return false;
}
inline std::array<char, 12> fish_tag(uintlen_t i) noexcept {
  return hand_fish[size_t(i)].tag;
}
inline fish_rec_t fish_val(uintlen_t i) noexcept {
  return fish_rec_t{hand_fish[size_t(i)].species, hand_fish[size_t(i)].tank};
}

// the feeding-round coroutine frame (ccoro.hpp protocol)
struct feeding_frame_t : mjz::base_coroutine_stack_frame_t {
  std::array<feed_row_t, 5> results{};
  uintlen_t fed{};
  uintlen_t skipped{};
  uintlen_t ray_attempts{};
  bool cleanup_done{};
  // state machine: pc==1..5 feeds tank pc-1; pc==0 is the destroy/cleanup
  // state; pc<0 means canceled (fast-forward, keep the bookkeeping honest).
  static mjz::base_coroutine_handle_t
  step(mjz::base_coroutine_frame_ABI_t &fr) noexcept {
    feeding_frame_t &f = static_cast<feeding_frame_t &>(fr);
    const mjz::intlen_t pc = f.program_counter;
    if (pc == 0) { // destroy() re-enters here (end_final_suspend kills frame)
      f.cleanup_done = true;
      return f.end_final_suspend();
    }
    if (pc < 0) { // canceled: skip the remaining tanks, finish immediately
      f.skipped = 5 - f.fed;
      return f.achieved_final_suspend();
    }
    if (5 < pc) { // unreachable state -> fatal frame
      return f.reached_fatal();
    }
    if (pc == 3 && f.ray_attempts < 1) { // the rays must settle: one retry
      ++f.ray_attempts;                  // re-entered inside the SAME execute
      return f.reached_retry();
    }
    f.results[f.fed] = hand_feeding[size_t(pc - 1)];
    ++f.fed;
    if (f.fed == 5) { // last tank: final suspend (is_done)
      return f.achieved_final_suspend();
    }
    return f.reached_nth_suspend(pc + 1); // park at the next tank
  }
};

// my own always-on sink for the mjz_cout_t_ template face (outputs.hpp)
struct keeper_cout_t {
  template <class T> keeper_cout_t operator<<(T &&arg) const {
    std::cout << std::forward<T>(arg);
    return {};
  }
};
using keeper_cout = mjz::mjz_cout_t_<[]() -> keeper_cout_t { return {}; }>;

// ------------------------------ the run ---------------------------------
inline int run_aquarium() noexcept {
  std::printf("=== aquarium: a public aquarium's daily-operations log "
              "(containers + lifetime + id family) ===\n");

  // == 1. tank ids from id.hpp (type-name ids) ==
  std::printf("\n== 1. the tank roster: ids minted from id.hpp ==\n");
  const std::array<std::optional<std::string_view>, 5> names{
      {mjz::any_ns::type_id_t<reef_gateway_t>::name(),
       mjz::any_ns::type_id_t<shark_tunnel_t>::name(),
       mjz::any_ns::type_id_t<ray_lagoon_t>::name(),
       mjz::any_ns::type_id_t<jelly_gallery_t>::name(),
       mjz::any_ns::type_id_t<quarantine_bay_t>::name()}};
  {
    bool ok = true;
    for (uintlen_t i = 0; i < 5; ++i) {
      ok = ok && names[size_t(i)].has_value() && !names[size_t(i)]->empty();
      for (uintlen_t j = i + 1; j < 5; ++j) {
        ok = ok && *names[size_t(i)] != *names[size_t(j)];
      }
      ok = ok && names[size_t(i)]->find(hand_tanks[size_t(i)].spelling) !=
                     std::string_view::npos;
    }
    check("all 5 tank type-ids: name() present, non-empty, pairwise distinct, "
          "and each contains its tag spelling (e.g. '...reef_gateway_t')",
          ok);
  }
  std::array<uintlen_t, 5> tank_hash_snap{};
  {
    bool ok = true;
    const std::array<uintlen_t, 5> h{
        {mjz::any_ns::hash_of_t_nzero_v<version_v, reef_gateway_t>,
         mjz::any_ns::hash_of_t_nzero_v<version_v, shark_tunnel_t>,
         mjz::any_ns::hash_of_t_nzero_v<version_v, ray_lagoon_t>,
         mjz::any_ns::hash_of_t_nzero_v<version_v, jelly_gallery_t>,
         mjz::any_ns::hash_of_t_nzero_v<version_v, quarantine_bay_t>}};
    tank_hash_snap = h;
    for (uintlen_t i = 0; i < 5; ++i) {
      ok = ok && h[size_t(i)] != 0; // the "nzero" contract
    }
    // actual_name() must equal type_id_t::name() byte-for-byte (checked for
    // all five tanks), and the nzero hash must be max(1, hash(view)) --
    // checked for one tank; the contract is per-template, not per-type
    ok = ok &&
         std::string_view(
             mjz::any_ns::actual_name<version_v, reef_gateway_t>().data(),
             mjz::any_ns::actual_name<version_v, reef_gateway_t>().length()) ==
             *names[0];
    ok = ok &&
         std::string_view(
             mjz::any_ns::actual_name<version_v, shark_tunnel_t>().data(),
             mjz::any_ns::actual_name<version_v, shark_tunnel_t>().length()) ==
             *names[1];
    ok = ok &&
         std::string_view(
             mjz::any_ns::actual_name<version_v, ray_lagoon_t>().data(),
             mjz::any_ns::actual_name<version_v, ray_lagoon_t>().length()) ==
             *names[2];
    ok = ok &&
         std::string_view(
             mjz::any_ns::actual_name<version_v, jelly_gallery_t>().data(),
             mjz::any_ns::actual_name<version_v, jelly_gallery_t>().length()) ==
             *names[3];
    ok =
        ok &&
        std::string_view(
            mjz::any_ns::actual_name<version_v, quarantine_bay_t>().data(),
            mjz::any_ns::actual_name<version_v, quarantine_bay_t>().length()) ==
            *names[4];
    const uintlen_t h0 =
        uintlen_t(mjz::any_ns::actual_name<version_v, reef_gateway_t>().hash());
    ok = ok && (h0 == h[0] || (h0 == 0 && h[0] == 1));
    check("hash_of_t_nzero_v != 0 for all 5 tanks, actual_name() == "
          "type_id_t::name() byte-for-byte for all five (the id.hpp twin "
          "faces agree), and the nzero hash is max(1, hash(view))",
          ok);
  }

  // == 2. morning census intake (unordered_vector.hpp) ==
  std::printf("\n== 2. the fish census: 12 fish into unordered_vector ==\n");
  using census_t =
      mjz::unordered_vector_str_t<version_v, std::array<char, 12>, fish_rec_t>;
  census_t census{};
  std::vector<oracle_row_t> oracle{};
  std::array<uintlen_t, 12> insert_slot{};
  {
    bool ok = true;
    for (uintlen_t i = 0; i < 12; ++i) {
      insert_slot[size_t(i)] =
          census.insert(fish_tag(i), fish_val(i)); // hand: returns i
      oracle.emplace_back(fish_tag(i), fish_val(i));
      ok = ok && insert_slot[size_t(i)] == i; // new back slot == old size
    }
    check("12 inserts return slots 0..11 exactly (insert appends and answers "
          "the NEW back slot); size()==12 and both spans have 12 rows",
          ok && census.size() == 12 && census.values().size() == 12 &&
              census.keys().size() == 12);
  }
  {
    check("spot rows: values()[0] is F01/Ocellaris Clownfish/T0 and "
          "values()[11] is F12/Banggai Cardinalfish/T4 (hand table)",
          census.values()[0] == fish_val(0) &&
              census.values()[11] == fish_val(11));
  }
  {
    // duplicate insert: insert-or-find, NOT upsert (header comment + code
    // path unordered_vector.hpp:143-145 returns without touching the value)
    fish_rec_t decoy{};
    decoy.species = pad_str<24>("GOLDFISH");
    decoy.tank = 4;
    const uintlen_t slot = census.insert(fish_tag(4), std::move(decoy));
    check("duplicate insert of F05 answers the EXISTING slot 4, size stays "
          "12, and the value is NOT overwritten (insert-or-find, not upsert)",
          slot == 4 && census.size() == 12 &&
              census.values()[4] == fish_val(4));
  }
  {
    bool ok = true;
    for (uintlen_t i = 0; i < 12; ++i) {
      const auto f = census.find(fish_tag(i));
      ok = ok && f.has_value() && *f == insert_slot[size_t(i)];
    }
    ok = ok && !census.find(pad_str<12>("F99")).has_value();
    check("find() answers every tag with its insert-time slot; find(\"F99\") "
          "misses with nullopt",
          ok);
  }
  {
    bool ok = true;
    uintlen_t seen = 0;
    for (const auto &[k, v] : census) { // MJZ_random_access_interface_of face
      ok = ok && seen < 12 && k == fish_tag(seen) &&
           v.species == fish_val(seen).species;
      ++seen;
    }
    check("range-for (structured bindings) walks all 12 rows in insertion "
          "order (keys and species both match the hand table)",
          ok && seen == 12);
  }
  {
    // operator[] returns references (a "borrow" INTO the vector)
    auto p = census[1]; // pair_t<const key_t&, value_t&>
    const auto saved = p.second;
    p.second.species = pad_str<24>("RENAMED");
    const bool mutated = census.values()[1].species == pad_str<24>("RENAMED");
    p.second = saved; // restore
    check("non-const operator[] yields reference pairs: writing p.second "
          "mutates the stored row (and keys() stays a const span)",
          mutated && census.values()[1] == saved);
  }

  // == 3. the swap-and-pop drama (the id story) ==
  std::printf("\n== 3. illness, recovery and the swap-and-pop id story ==\n");
  census.erase(fish_tag(3)); // F04 Bruno (Zebra Moray) falls ill, slot 3
  census.erase(fish_tag(6)); // F07 Poe (Cownose Ray) follows, slot 6
  oracle_erase(oracle, fish_tag(3));
  oracle_erase(oracle, fish_tag(6));
  {
    const auto f12 = census.find(fish_tag(11));
    const auto f11 = census.find(fish_tag(10));
    check("after erasing F04 (slot 3) and F07 (slot 6): size 10, both erased "
          "tags are gone, and the swap-and-pop moved F12 11->3 and F11 10->6 "
          "with their full records intact",
          census.size() == 10 && !census.find(fish_tag(3)).has_value() &&
              !census.find(fish_tag(6)).has_value() && f12.has_value() &&
              *f12 == 3 && census.values()[3] == fish_val(11) &&
              f11.has_value() && *f11 == 6 &&
              census.values()[6] == fish_val(10));
  }
  {
    census.insert(fish_tag(3), fish_val(3)); // Bruno recovers -> new back
    census.insert(fish_tag(6), fish_val(6)); // Poe too
    oracle.emplace_back(fish_tag(3), fish_val(3));
    oracle.emplace_back(fish_tag(6), fish_val(6));
    bool ok = census.size() == 12;
    for (uintlen_t i = 0; i < 12; ++i) {
      const auto f = census.find(fish_tag(i));
      ok = ok && f.has_value() && *f == hand_final_slots[size_t(i)];
    }
    check("after re-registering F04 and F07 the full 12-slot mapping equals "
          "the hand table {0:F01 1:F02 2:F03 3:F12 4:F05 5:F06 6:F11 7:F08 "
          "8:F09 9:F10 10:F04 11:F07}",
          ok);
  }
  {
    bool ok = census.size() == oracle.size();
    for (size_t i = 0; ok && i < oracle.size(); ++i) {
      ok = census.keys()[i] == oracle[i].first &&
           census.values()[i] == oracle[i].second;
    }
    check("ORACLE (plain vector + my own swap-and-pop): lib values()/keys() "
          "sequence == my mirror, row for row",
          ok);
  }
  {
    const auto f12 = census.find(fish_tag(11));
    const bool slot_moved =
        f12.has_value() && *f12 == 3 && insert_slot[11] == 11 &&
        *f12 != insert_slot[11] &&
        census.values()[size_t(*f12)].species == fish_val(11).species;
    // id.hpp ids are compile-time constants: re-read all five and compare
    // with the pre-churn snapshot (they cannot move; slots can and did)
    const std::array<uintlen_t, 5> now{
        {mjz::any_ns::hash_of_t_nzero_v<version_v, reef_gateway_t>,
         mjz::any_ns::hash_of_t_nzero_v<version_v, shark_tunnel_t>,
         mjz::any_ns::hash_of_t_nzero_v<version_v, ray_lagoon_t>,
         mjz::any_ns::hash_of_t_nzero_v<version_v, jelly_gallery_t>,
         mjz::any_ns::hash_of_t_nzero_v<version_v, quarantine_bay_t>}};
    check("THE ID STORY: F12's insert-time slot id 11 is stale (find now says "
          "3) although its key lookup and record are intact -- while the "
          "id.hpp tank ids (re-read after all the churn) are unchanged",
          slot_moved && now == tank_hash_snap);
  }

  // == 4. erasing the current back moves nothing ==
  std::printf("\n== 4. the quiet case: erasing the current back ==\n");
  census.erase(fish_tag(6)); // F07 is the back row now (slot 11)
  oracle_erase(oracle, fish_tag(6));
  {
    const std::array<std::pair<uintlen_t, uintlen_t>, 5> pins{{
        {0, 0},  // F01
        {11, 3}, // F12
        {10, 6}, // F11
        {9, 9},  // F10
        {3, 10}, // F04
    }};
    bool ok = census.size() == 11;
    for (const auto &pin : pins) {
      const auto f = census.find(fish_tag(pin.first));
      ok = ok && f.has_value() && *f == pin.second;
    }
    check("erasing the CURRENT back row (F07, slot 11) scrambles nothing: "
          "size 11 and every other fish keeps its slot (the no-swap branch)",
          ok);
  }

  // == 5. drain the census and re-scan ==
  std::printf("\n== 5. closing time: drain and evening re-scan ==\n");
  {
    bool ok = true;
    for (uintlen_t i = 0; i < 12; ++i) {
      if (i == 6) {
        continue; // F07 already gone
      }
      census.erase(fish_tag(i));
      oracle_erase(oracle, fish_tag(i));
      ok = ok && census.size() == oracle.size();
    }
    ok = ok && census.size() == 0 && census.values().empty() &&
         !census.find(fish_tag(0)).has_value();
    for (uintlen_t i = 0; i < 12; ++i) {
      const uintlen_t s = census.insert(fish_tag(i), fish_val(i));
      ok = ok && s == i; // empty vector -> fresh identity mapping
    }
    check("rolling drain (oracle mirrors every erase): sizes stay equal down "
          "to 0, every find misses, and the evening re-scan restores the "
          "identity mapping find(F0k)==k-1",
          ok);
  }

  // == 6. tank-name interning (interning_vector_t) ==
  std::printf("\n== 6. interning the tank names (interning_vector_t) ==\n");
  {
    mjz::interning_vector_t<version_v, uintlen_t> tank_ids{};
    std::array<uintlen_t, 5> thash{};
    for (uintlen_t t = 0; t < 5; ++t) {
      const char *nm = hand_tanks[size_t(t)].label;
      thash[size_t(t)] = mjz::hash_bytes_t<version_v>::hash_bytes(
          nm, uintlen_t(std::strlen(nm)));
    }
    bool ok = true;
    for (uintlen_t i = 0; i < 12; ++i) { // every fish interns ITS tank
      const uintlen_t t = hand_fish[size_t(i)].tank;
      const uintlen_t id = tank_ids.insert(thash[size_t(t)]);
      // hand: first-seen order T0,T1,T2,T3,T4 -> ids 0,0,0,1,1,1,2,2,3,3,2,4
      ok = ok && id == hand_fish[size_t(i)].tank;
    }
    const uintlen_t again = tank_ids.insert(thash[1]);
    ok = ok && tank_ids.size() == 5 && again == 1;
    for (uintlen_t t = 0; t < 5; ++t) {
      const auto f = tank_ids.find(thash[size_t(t)]);
      ok = ok && f.has_value() && *f == t;
    }
    ok = ok && !tank_ids.find(0xDEADBEEFull).has_value();
    check("interning the 12 fishes' tank-name hashes: 12 inserts answer "
          "{0,0,0,1,1,1,2,2,3,3,2,4}, size 5 (stable first-seen ids), "
          "duplicate re-insert answers 1, all 5 finds hit, foreign hash "
          "misses",
          ok);
  }

  // == 7. the water-quality ring (ring.hpp) ==
  std::printf("\n== 7. the last-8 water-quality window (ring.hpp) ==\n");
  std::array<reading_t, RING_CAP> wq_slots{};
  mjz::basic_index_ring_t<version_v> wq{};
  wq.capacity = RING_CAP; // head/tail default 0
  bool ring_ok = wq.has_invariant();
  {
    check("fresh capacity-8 ring: empty, not full, size 0, invariant holds, "
          "and front()/back() both answer the uintlen_t(-1) sentinel",
          wq.is_empty() && !wq.is_full() && wq.size() == 0 &&
              wq.has_invariant() && wq.front() == uintlen_t(-1) &&
              wq.back() == uintlen_t(-1));
  }
  {
    bool ok = true;
    for (uintlen_t i = 0; i < 8; ++i) {    // readings h0..h7 arrive
      const uintlen_t slot = wq.enqueue(); // hand: 0,1,2,...,7
      ok = ok && slot == i;
      wq_slots[size_t(slot)] = hand_readings[size_t(i)];
      ring_ok = ring_ok && wq.has_invariant();
    }
    ok = ok && wq.size() == 8 && wq.is_full() && !wq.is_empty() &&
         wq.front() == 0 && wq.back() == 7;
    const uintlen_t refused = wq.enqueue(); // full: silently refused
    ok = ok && refused == uintlen_t(-1) && wq.size() == 8;
    ring_ok = ring_ok && wq.has_invariant();
    check("8 enqueues answer slots 0..7; ring is full (front=0 back=7); the "
          "9th enqueue is REFUSED with the uintlen_t(-1) sentinel and the "
          "size stays 8",
          ok);
  }
  {
    const uintlen_t dropped = wq.dequeue(); // keep-last-8: drop h0
    ring_ok = ring_ok && wq.has_invariant();
    bool ok = dropped == 0 && wq.head == 1 && wq.tail == 8 && wq.size() == 7;
    ok = ok && !wq.in_range(0); // slot 0 is free again
    for (uintlen_t s = 1; s < 8; ++s) {
      ok = ok && wq.in_range(s); // 1..7 still occupied
    }
    const uintlen_t slot = wq.enqueue();       // hand: the freed slot 0
    wq_slots[size_t(slot)] = hand_readings[8]; // h8 goes into slot 0
    ok = ok && slot == 0 && wq.head == 1 && wq.tail == 9 && wq.size() == 8 &&
         wq.front() == 1 && wq.back() == 0;
    ring_ok = ring_ok && wq.has_invariant();
    check("drop-oldest for h8: dequeue answers slot 0 (h0 dropped, public "
          "head=1 tail=8), in_range() marks exactly slot 0 free, and enqueue "
          "reuses slot 0 (head=1 tail=9, front=1 back=0)",
          ok);
  }
  {
    const uintlen_t dropped = wq.dequeue(); // drop h1 for h9
    const uintlen_t slot = wq.enqueue();
    wq_slots[size_t(slot)] = hand_readings[9];
    ring_ok = ring_ok && wq.has_invariant();
    check("h9 wraps: dequeue answers slot 1, enqueue answers slot 1; the "
          "ring parks at public head=2 tail=10 with front=2 (oldest h2) and "
          "back=1 (newest h9)",
          dropped == 1 && slot == 1 && wq.head == 2 && wq.tail == 10 &&
              wq.size() == 8 && wq.front() == 2 && wq.back() == 1);
  }
  {
    // ORACLE: a std::deque with the same keep-last-8 discipline
    std::deque<reading_t> mirror{};
    for (const auto &r : hand_readings) {
      mirror.push_back(r);
      if (mirror.size() > RING_CAP) {
        mirror.pop_front();
      }
    }
    bool ok = mirror.size() == RING_CAP;
    for (uintlen_t k = 0; k < RING_CAP; ++k) {
      const uintlen_t slot = (wq.head + k) % RING_CAP; // FIFO order
      ok = ok && wq.in_range(slot) &&
           wq_slots[size_t(slot)].hour == mirror[size_t(k)].hour &&
           wq_slots[size_t(slot)].ph == mirror[size_t(k)].ph &&
           wq_slots[size_t(slot)].o2 == mirror[size_t(k)].o2;
    }
    check("ORACLE (std::deque): the last-8 window holds exactly h2..h9, and "
          "the FIFO walk (slot (head+k)%8 = 2,3,4,5,6,7,0,1) matches the "
          "deque row for row (hour, pH and O2 all pinned)",
          ok);
  }
  {
    // drain a COPY (the ring is a plain copyable index calculator)
    mjz::basic_index_ring_t<version_v> drained = wq;
    std::array<uintlen_t, 8> got{};
    for (uintlen_t k = 0; k < 8; ++k) {
      got[size_t(k)] = drained.dequeue();
      ring_ok = ring_ok && drained.has_invariant();
    }
    const uintlen_t sentinel = drained.dequeue(); // empty now
    const bool was_empty = drained.is_empty();    // read BEFORE the late push
    const bool head_eq_tail = drained.head == drained.tail;
    const uintlen_t late = drained.enqueue(); // origin never rewinds
    check("draining a COPY of the ring dequeues exactly slots 2,3,4,5,6,7,0,"
          "1 (the wrap order), then answers uintlen_t(-1); the ORIGINAL still "
          "holds all 8 readings; a post-drain enqueue writes slot 2 -- the "
          "physical origin never rewinds",
          (got == std::array<uintlen_t, 8>{{2, 3, 4, 5, 6, 7, 0, 1}}) &&
              sentinel == uintlen_t(-1) && was_empty && head_eq_tail &&
              late == 2 && wq.size() == 8 && wq.front() == 2 && wq.back() == 1);
  }
  {
    // clear() keeps the old head: a fresh cap-4 ring
    mjz::basic_index_ring_t<version_v> r4{};
    r4.capacity = 4;
    bool ok = r4.enqueue() == 0 && r4.enqueue() == 1;
    r4.clear();
    ok = ok && r4.is_empty() && r4.head == 2 && r4.tail == 2;
    const uintlen_t slot = r4.enqueue(); // hand: slot 2, NOT slot 0
    check("clear() quirk: a cleared ring resumes writing at the OLD head slot "
          "(2 pushes into cap-4, clear, next enqueue answers slot 2, not 0)",
          ok && slot == 2);
  }
  {
    mjz::basic_index_ring_t<version_v> r0{};
    r0.capacity = 0;
    check("degenerate capacity-0 ring: is_empty() AND is_full() are BOTH "
          "true, and enqueue/dequeue both answer uintlen_t(-1)",
          r0.is_empty() && r0.is_full() && r0.size() == 0 &&
              r0.enqueue() == uintlen_t(-1) && r0.dequeue() == uintlen_t(-1));
  }
  check("has_invariant() held at every step of the whole water-quality "
        "walk (checked after every enqueue/dequeue/clear)",
        ring_ok);

  // == 8. morning feeding rounds as a ccoro sequence (ccoro.hpp) ==
  std::printf("\n== 8. the morning feeding rounds (ccoro.hpp) ==\n");
  feeding_frame_t ff{};
  ff.set_handle(&feeding_frame_t::step); // pc=1, fnp=step
  mjz::base_coroutine_handle_t fh{&ff};
  {
    check("fresh frame: on_start (pc==1), has_work, not done, resumable, and "
          "the handle's frame()/promise<feeding_frame_t>() both resolve",
          fh.on_start() && fh.has_work() && !fh.is_done() && fh.can_resume() &&
              bool(fh.frame()) && bool(fh.promise<feeding_frame_t>()));
  }
  {
    const bool e1 = fh.execute(); // driver face 1
    const mjz::intlen_t pc1 = ff.program_counter;
    const uintlen_t fed1 = ff.fed; // read right after the first step
    const bool r2 = fh.resume();   // driver face 2
    const mjz::intlen_t pc2 = ff.program_counter;
    const uintlen_t fed2 = ff.fed;          // read right after the second step
    auto [last, good] = fh.execute_stack(); // driver face 3 (retry inside)
    const mjz::intlen_t pc3 = ff.program_counter;
    check("the stepping protocol: execute() advances to pc=2, resume() to "
          "pc=3, and execute_stack() (with the Ray-Lagoon retry looping "
          "INSIDE one call) to pc=4 -- one feeding per driver call",
          e1 && pc1 == 2 && fed1 == 1 && r2 && pc2 == 3 && fed2 == 2 && good &&
              last == fh && pc3 == 4 && ff.fed == 3 && ff.ray_attempts == 1);
  }
  {
    const bool r4 = fh.resume();
    const bool r5 = fh.resume(); // step 5: achieved_final_suspend
    bool ok = r4 && r5 && fh.is_done() && !fh.has_work() && !fh.can_resume() &&
              ff.program_counter == 0 && ff.fed == 5 && ff.skipped == 0;
    for (uintlen_t i = 0; i < 5; ++i) {
      ok = ok && ff.results[size_t(i)].tank == hand_feeding[size_t(i)].tank &&
           ff.results[size_t(i)].grams == hand_feeding[size_t(i)].grams &&
           ff.results[size_t(i)].done == hand_feeding[size_t(i)].done;
    }
    uintlen_t total = 0;
    for (const auto &row : ff.results) {
      total += row.grams;
    }
    check("after the last step the frame is done (pc=0): the 5 results equal "
          "the hand table {(T0,120),(T1,850),(T2,400),(T3,35),(T4,12,done)} "
          "and the day's food totals 1417 g",
          ok && total == HAND_FEED_TOTAL);
  }
  {
    const bool resumed = fh.resume();            // done: harmless no-op
    const bool recanceled = fh.request_cancel(); // pc==0: refused
    check("done-frame protocol: resume() answers false (can_resume()==false) "
          "and request_cancel() answers false (pc is not positive)",
          !resumed && fh.is_done() && !recanceled);
  }
  {
    // the canceled run: two tanks fed, then the phone rings
    feeding_frame_t fc{};
    fc.set_handle(&feeding_frame_t::step);
    mjz::base_coroutine_handle_t ch{&fc};
    ch.execute();
    ch.execute();
    const bool c1 = ch.request_cancel();         // pc 3 -> -3
    const bool c2 = ch.request_cancel();         // already negative: refused
    const bool canceled_now = ch.was_canceled(); // read BEFORE resuming
    const bool dr = ch.resume(); // fast-forwards under cancellation
    check("cancellation: request_cancel() flips pc 3 -> -3 and answers true "
          "(a second request is refused); the canceled step skips the "
          "remaining 3 tanks (fed=2, skipped=3) and finishes done",
          c1 && !c2 && canceled_now && dr && ch.is_done() && fc.fed == 2 &&
              fc.skipped == 3 && fc.results[2].grams == 0 &&
              fc.results[4].grams == 0);
  }
  {
    const bool d1 = fh.destroy(); // re-enters at pc==0: the cleanup state
    const bool dead = fh.is_none();
    const bool d2 = fh.destroy(); // is_done()==false now (none != done)
    check("destroy() re-enters the pc==0 cleanup state (cleanup_done set), "
          "end_final_suspend() kills the fnp: the frame goes none "
          "(is_done()==false from then on) and a second destroy() answers "
          "false",
          d1 && ff.cleanup_done && dead && !fh.is_done() && !d2);
  }
  {
    mjz::base_coroutine_handle_t noo = mjz::base_coroutine_handle_t::noop();
    mjz::base_coroutine_handle_t nul{};
    check("handle degenerates: the noop handle is_noop/not-executable (its "
          "execute() answers false) and the null handle is_none, falsy, and "
          "refuses every operation",
          noo.is_noop() && !noo.can_exe() && !noo.execute() && !noo.is_done() &&
              !noo.is_none() && nul.is_none() && !bool(nul) && !nul.execute() &&
              !nul.resume() && !nul.destroy());
  }

  // == 9. the scrubber-cage borrows (lifetimes.hpp) ==
  std::printf("\n== 9. scrubber-cage borrows (lifetimes.hpp) ==\n");
  {
    using borrows_t =
        mjz::unordered_vector_str_t<version_v, std::array<char, 8>,
                                    cage_borrow_t>;
    cout_capture_t cage_trace_sink{}; // swallows the map's end-of-scope
                                      // destruction trace (honest, but noisy)
    borrows_t borrows{};
    { // the intake window: 4 borrows registered
      cout_capture_t cap{};
      for (uintlen_t i = 0; i < 4; ++i) {
        cage_borrow_t b{};
        b.cage = hand_cages[size_t(i)];
        b.tank = i;
        b.minutes = 15 + i * 5;
        auto k = hand_cages[size_t(i)];
        borrows.insert(std::move(k), std::move(b));
      }
      const std::string trace = cap.ss.str();
      // hand: exactly 4 default-constructions (one temporary per insert);
      // at least one move-construction per insert (vector growth may add
      // more, so only >= is pinned)
      const ull ctors = count_of(trace, "lifetimes_indicator_t()->") -
                        count_of(trace, "~lifetimes_indicator_t");
      const ull moves = count_of(trace, "lifetimes_indicator_t[move](");
      check("intake trace: exactly 4 borrow temporaries are constructed "
            "(one per insert) and at least 4 move-constructions carry them "
            "into the census vector",
            ctors == 4 && moves >= 4 && borrows.size() == 4);
    }
    { // erase a MIDDLE cage: exactly one move-assign + one dtor
      cout_capture_t cap{};
      borrows.erase(hand_cages[1]); // CAGE-2 (slot 1); back is CAGE-4
      const std::string trace = cap.ss.str();
      check("swap-and-pop trace: erasing MIDDLE cage CAGE-2 performs "
            "EXACTLY 1 move-assignment ('[move]=') and EXACTLY 1 destructor "
            "(the popped back row) and nothing else",
            count_of(trace, "lifetimes_indicator_t[move]=") == 1 &&
                count_of(trace, "~lifetimes_indicator_t") == 1 &&
                count_of(trace, "lifetimes_indicator_t[move](") == 0 &&
                borrows.size() == 3);
    }
    { // erase the CURRENT back: no move at all
      cout_capture_t cap{};
      borrows.erase(hand_cages[2]); // CAGE-3 is the back row now (slot 2)
      const std::string trace = cap.ss.str();
      check("erasing the CURRENT back row (CAGE-3, slot 2) performs 0 "
            "move-assignments (only 1 destructor) -- the quiet asymmetry of "
            "swap-and-pop",
            count_of(trace, "lifetimes_indicator_t[move]=") == 0 &&
                count_of(trace, "~lifetimes_indicator_t") == 1 &&
                borrows.size() == 2);
    }
    { // the borrow hazard: a slot alias survives, its data silently changes
      // (hand: after the two erases the layout is [CAGE-1@0, CAGE-4@1], so
      // erasing CAGE-1 backfills slot 0 with the back row CAGE-4)
      cout_capture_t cap{}; // keep the trace out of the demo's own output
      const std::array<char, 8> *slot0_before = &borrows.values()[0].cage;
      const cage_borrow_t &alias = borrows.values()[0]; // CAGE-1's row
      const bool was_cage1 = alias.cage == hand_cages[0];
      borrows.erase(hand_cages[0]); // CAGE-1 leaves; CAGE-4 moves into slot 0
      const auto f4 = borrows.find(hand_cages[3]);
      check("BORROW RULES: a reference taken at slot 0 (CAGE-1's row) keeps "
            "its address after the erase, but now silently shows CAGE-4's "
            "data -- the borrow aliases the SLOT, not the record (the "
            "key lookup still finds CAGE-4 intact at slot 0; an alias to a "
            "popped back row would be destroyed memory)",
            was_cage1 && &alias.cage == slot0_before &&
                alias.cage == hand_cages[3] && f4.has_value() && *f4 == 0 &&
                borrows.values()[0].minutes == 30);
    }
  }

  // == 10. the quarantine scratchpad (memories.hpp) ==
  std::printf("\n== 10. the quarantine-bay scratchpad (memories.hpp) ==\n");
  {
    std::array<char, 64> pad{};
    mjz::memset(pad.data(), 64, 'Q');
    bool ok = true;
    for (char c : pad) {
      ok = ok && c == 'Q';
    }
    const char obs1[] = "ECHO:appetite OK"; // 16 bytes
    const char obs2[] = "MED 250mg";        // 9 bytes
    mjz::memcpy(pad.data() + 8, obs1, 16);
    mjz::memcpy(pad.data() + 32, obs2, 9);
    ok = ok && std::memcmp(pad.data() + 8, obs1, 16) == 0 &&
         std::memcmp(pad.data() + 32, obs2, 9) == 0 && pad[0] == 'Q' &&
         pad[24] == 'Q';
    check("memset/memcpy scratchpad: the pad is 'Q'-filled and both "
          "observation blobs land byte-exact at their offsets (gap "
          "untouched)",
          ok);
  }
  {
    std::array<char, 64> pad{};
    const char obs1[] = "ECHO:appetite OK";
    const char obs2[] = "MED 250mg";
    mjz::memcpy(pad.data() + 8, obs1, 16);
    mjz::memcpy(pad.data() + 32, obs2, 9);
    mjz::memcpy_swap(pad.data() + 8, pad.data() + 32, 9);
    check("memcpy_swap: the first 9 bytes of the two blobs are exchanged "
          "(the pad now reads 'MED 250mg' at offset 8 and 'ECHO:appe' at "
          "32)",
          std::memcmp(pad.data() + 8, "MED 250mg", 9) == 0 &&
              std::memcmp(pad.data() + 32, "ECHO:appe", 9) == 0);
  }
  {
    std::array<char, 64> pad{};
    const char foreign[] = "not-in-pad";
    check(
        "memory_is_inside/memory_has_overlap: a scratch blob is inside the "
        "pad (a foreign buffer is not); disjoint blobs do not overlap, a "
        "blob overlaps itself, and touching-but-disjoint ranges do NOT "
        "(half-open)",
        mjz::memory_is_inside(pad.data(), 64, pad.data() + 8, 16) &&
            !mjz::memory_is_inside(pad.data(), 64, foreign, 10) &&
            !mjz::memory_has_overlap(pad.data() + 8, 16, pad.data() + 32, 9) &&
            mjz::memory_has_overlap(pad.data() + 8, 16, pad.data() + 8, 16) &&
            !mjz::memory_has_overlap(pad.data() + 8, 16, pad.data() + 24, 8));
  }
  {
    // the quarantine-bay scratchpad is a stack buffer, so align it (the
    // unbounded_stack_t<8> alignment claim must not ride on ABI luck)
    alignas(8) std::array<char, 64> pad{};
    char *const base = pad.data() + 64;
    mjz::unbounded_stack_t<8> stk{base};
    char *const p1 = stk.push(13); // 13 rounds up to 16
    char *const p2 = stk.push(4);  // 8
    stk.pop(4);
    char *const p3 = stk.push(20); // 24
    const bool aligned = (reinterpret_cast<uintptr_t>(p1) % 8) == 0 &&
                         (reinterpret_cast<uintptr_t>(p2) % 8) == 0 &&
                         (reinterpret_cast<uintptr_t>(p3) % 8) == 0;
    const bool offsets =
        (base - p1 == 16) && (base - p2 == 24) && (base - p3 == 40);
    stk.pop(20);
    stk.pop(13);
    check("unbounded_stack_t<8>: push(13)/push(4)/pop(4)/push(20) park the "
          "stack pointer at base-16, base-24 and base-40 (all 8-aligned), "
          "and unwinding in reverse order returns exactly to base",
          aligned && offsets &&
              mjz::unbounded_stack_t<8>::normalize(13) == 16 &&
              mjz::unbounded_stack_t<8>::normalize(20) == 24 && stk.sp == base);
  }
  {
    const uint32_t v = 0x01020304u;
    const uint32_t swapped = mjz::byteswap(v);
    const uint32_t bitflipped = mjz::bitswap(v);
    const uint32_t roundtrip =
        mjz::cpy_bitcast<uint32_t>(mjz::make_bitcast(0xDEADBEEFu).data());
    check("swaps: byteswap(0x01020304)==0x04030201, bitswap==0x20C04080 "
          "(full 32-bit reversal), and cpy_bitcast round-trips 0xDEADBEEF "
          "through bytes",
          swapped == 0x04030201u && bitflipped == 0x20C04080u &&
              roundtrip == 0xDEADBEEFu);
  }
  {
    const std::array<uintlen_t, 5> doses{{2, 5, 8, 12, 20}};
    const auto at = [&](uintlen_t i) noexcept -> uintlen_t {
      return doses[size_t(i)];
    };
    check("mjz_binary_search over the medication doses {2,5,8,12,20}: "
          "lower_bound(8)=2, upper_bound(8)=3, lower(13)=4, lower(21)=5 "
          "(== size), lower(1)=0, lower(5)=1",
          mjz::mjz_binary_search(8u, 5, at) == 2 &&
              mjz::mjz_binary_search(8u, 5, at, true) == 3 &&
              mjz::mjz_binary_search(13u, 5, at) == 4 &&
              mjz::mjz_binary_search(21u, 5, at) == 5 &&
              mjz::mjz_binary_search(1u, 5, at) == 0 &&
              mjz::mjz_binary_search(5u, 5, at) == 1);
  }
  {
    check("is_trivially_relocatable_v: uint32_t relocates trivially, but the "
          "lifetimes-traced cage_borrow_t does NOT (its tracing members "
          "force real move operations -- exactly what section 9 counted)",
          mjz::is_trivially_relocatable_v<uint32_t> &&
              !mjz::is_trivially_relocatable_v<cage_borrow_t>);
  }

  // == 11. the keeper's end-of-day report (outputs.hpp) ==
  std::printf("\n== 11. the keeper's end-of-day report (outputs.hpp) ==\n");
  {
    cout_capture_t cap{};
    const uintlen_t oldest = wq.front();
    const uintlen_t newest = wq.back();
    keeper_cout::println("== END OF DAY: census ", census.size(), " fish, fed ",
                         HAND_FEED_TOTAL, " g, window ",
                         wq_slots[size_t(oldest)].hour, ":00-",
                         wq_slots[size_t(newest)].hour, ":00 ==");
    const std::string report = cap.ss.str();
    check("the mjz_cout_t_ template face with MY always-on sink: the report "
          "prints (census 12, 1417 g, window 8:00-15:00) and ends with a "
          "newline",
          report.find("END OF DAY") != std::string::npos &&
              report.find("12") != std::string::npos &&
              report.find("1417") != std::string::npos &&
              report.find("8:00-15:00") != std::string::npos &&
              !report.empty() && report.back() == '\n');
  }
  {
    cout_capture_t cap1{};
    keeper_cout::print("abc");
    const std::string no_nl = cap1.ss.str();
    cout_capture_t cap2{};
    keeper_cout::println("abc");
    const std::string with_nl = cap2.ss.str();
    cout_capture_t cap3{};
    keeper_cout::println_FE("tanks:", " ring:", " ccoro:");
    const std::string fe = cap3.ss.str();
    check("newline discipline: print() adds none, println() adds exactly one, "
          "and println_FE prints each argument on its own line (3 args -> 3 "
          "newlines)",
          no_nl == "abc" && with_nl == "abc\n" &&
              fe == "tanks:\n ring:\n ccoro:\n");
  }
  {
    cout_capture_t cap{};
    mjz::mjz_debug_cout::println("debug line ", 7);
    const std::string traced = cap.ss.str();
    check("the DEFAULT mjz_debug_cout obeys the knob this file turned on "
          "(MY_cout_t::log is true, so it prints) -- in a plain release "
          "build the same call compiles to nothing (outputs.hpp:36-44)",
          mjz::defualt_mjz_cout_namespace_stuff::MY_cout_t::log &&
              traced.find("debug line") != std::string::npos);
  }

  std::printf("\nRESULT: aquarium %llu/%llu checks passed, %llu failed\n",
              g_checks - g_failed, g_checks, g_failed);
  return int(g_failed);
}

} // namespace aquarium_demo

using aquarium_demo::run_aquarium;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_test_users_usage_aquarium(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_aquarium();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_USERS_USAGE_AQUARIUM_FILE_
