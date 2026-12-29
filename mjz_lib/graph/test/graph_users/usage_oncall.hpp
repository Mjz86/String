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
// usage_oncall.hpp -- a hospital on-call night roster (maximum bipartite
// matching + Koenig's minimum vertex cover), written by a first-time user
// of mjz::graph_ns as a UX probe of the library.
//
// Scenario: 6 doctors (left side) x 8 night shifts (right side); each
// doctor is eligible for only some nights (the eligibility matrix below).
// Questions asked of the library:
//   (1) how many nights can distinct doctors cover at most -- maximum
//       bipartite matching, via BOTH the Hopcroft-Karp face and the Kuhn
//       face (they must agree);
//   (2) a valid roster: every matched doctor holds an eligible night, no
//       doctor holds two nights, no night holds two doctors;
//   (3) is the matching MAXIMUM -- verified against MY OWN brute-force
//       oracle (recursive backtracking over shift->doctor assignments);
//   (4) Koenig's minimum vertex cover: which doctors + nights touch every
//       eligibility pair, with |cover| == |matching| (the duality).
//
// THE INSTANCE (eligibility designed by hand; 15 pairs):
//   D0 Alice : {S0, S1}
//   D1 Bob   : {S1, S2}
//   D2 Carol : {S2, S0}
//   D3 Dan   : {S0, S1, S2}
//   D4 Erin  : {S3, S4, S5}
//   D5 Frank : {S5, S6, S7}
//
// HAND DERIVATION OF THE EXPECTED MAXIMUM (pinned before any run):
//   Upper bound: all four Mon-Wed doctors A = {D0,D1,D2,D3} are eligible
//   only for the three nights {S0,S1,S2} (Hall: 4 > 3), so at most 3 of
//   them hold a night; D4 and D5 add at most 2 more; total <= 3 + 2 = 5.
//   Achievable: D0->S0, D1->S1, D2->S2, D4->S3, D5->S5 = 5 nights.
//   => EXPECTED MAXIMUM = 5 of the 8 nights; S4, S6, S7 stay uncovered,
//   and one of the four Mon-Wed doctors is idle (the engines'
//   deterministic answer leaves D3 Dan idle).
//
// HAND DERIVATION OF THE EXPECTED KOENIG COVER (for that roster):
//   Free left D3 reaches alternatingly the matched nights S0,S1,S2 and
//   through them D0,D1,D2; their rows stay inside {S0,S1,S2}, so
//   Z_L = {D0..D3}, Z_R = {S0,S1,S2} and the cover is
//   (L \ Z_L) + Z_R = {D4 Erin, D5 Frank} + {S0, S1, S2}
//   -- 5 vertices, exactly the matching size (the duality).

#ifndef MJZ_GRAPH_USERS_USAGE_ONCALL_FILE_
#define MJZ_GRAPH_USERS_USAGE_ONCALL_FILE_

#include "../../opt/base.hpp" // none_v lives here (mjz::graph_ns::opt_ns);
                              // matching.hpp uses it without including it
#include "../../opt/matching.hpp"

namespace mjz_usage_oncall_ns {

using namespace mjz;                   // uintlen_t, version_t, pair_t
using namespace mjz::graph_ns;         // the graph family
using namespace mjz::graph_ns::opt_ns; // the matching kernels live here

inline constexpr uintlen_t DOC_COUNT = 6;   // left side: the doctors
inline constexpr uintlen_t SHIFT_COUNT = 8; // right side: the night shifts

// ---- the roster's eligibility rows (left rows: elig[d] lists right ids)
inline std::vector<std::vector<uintlen_t>> oncall_eligibility() {
  return std::vector<std::vector<uintlen_t>>{
      {0, 1},    // D0 Alice : nights S0 S1
      {1, 2},    // D1 Bob   : nights S1 S2
      {2, 0},    // D2 Carol : nights S2 S0
      {0, 1, 2}, // D3 Dan   : nights S0 S1 S2
      {3, 4, 5}, // D4 Erin  : nights S3 S4 S5
      {5, 6, 7}, // D5 Frank : nights S5 S6 S7
  };
}

// ---- MY brute-force oracle (no library): recursive backtracking over
// shift->doctor assignments -- night s is either left uncovered or given
// any eligible, not-yet-used doctor; 6 doctors -> a used-doctors bitmask.
// Exact on this 8-night instance, so it certifies MAXIMUM (not just
// maximal) matchings.
inline uintlen_t
oncall_oracle_best(const std::vector<std::vector<uintlen_t>> &docs_of_night,
                   uintlen_t s, uint32_t used_doctors, uintlen_t covered) {
  if (s == SHIFT_COUNT)
    return covered;
  uintlen_t best =
      oncall_oracle_best(docs_of_night, s + 1, used_doctors, covered);
  for (const uintlen_t d : docs_of_night[s]) {
    if (used_doctors & (uint32_t{1} << d))
      continue;
    const uintlen_t got = oncall_oracle_best(
        docs_of_night, s + 1, used_doctors | (uint32_t{1} << d), covered + 1);
    if (got > best)
      best = got;
  }
  return best;
}

inline int run_oncall() {
  int failed = 0;
  auto check = [&failed](bool ok, const char *what) noexcept {
    std::printf("  [%s] %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok)
      ++failed;
  };
  auto ull = [](uintlen_t v) noexcept -> unsigned long long {
    return static_cast<unsigned long long>(v);
  };
  static const char *doc_name[DOC_COUNT] = {"D0 Alice", "D1 Bob",  "D2 Carol",
                                            "D3 Dan",   "D4 Erin", "D5 Frank"};
  static const char *night_name[SHIFT_COUNT] = {"S0", "S1", "S2", "S3",
                                                "S4", "S5", "S6", "S7"};

  const std::vector<std::vector<uintlen_t>> elig = oncall_eligibility();

  // the transpose (night -> eligible doctors): the oracle's input + printing
  std::vector<std::vector<uintlen_t>> docs_of_night(SHIFT_COUNT);
  uintlen_t pair_count = 0;
  for (uintlen_t d = 0; d < DOC_COUNT; ++d)
    for (const uintlen_t s : elig[d]) {
      docs_of_night[s].push_back(d);
      ++pair_count;
    }

  std::printf("=== hospital on-call roster: %llu doctors x %llu nights, %llu "
              "eligibility pairs ===\n",
              ull(DOC_COUNT), ull(SHIFT_COUNT), ull(pair_count));
  for (uintlen_t d = 0; d < DOC_COUNT; ++d) {
    std::printf("  %s eligible for:", doc_name[d]);
    for (const uintlen_t s : elig[d])
      std::printf(" %s", night_name[s]);
    std::printf("\n");
  }

  // ---- the two engines, plain faces (left rows + right count) -----------
  const auto hk = calculate_maximum_bipartite_matching(elig, SHIFT_COUNT);
  const auto ku = calculate_maximum_bipartite_matching_kuhn(elig, SHIFT_COUNT);

  // ---- the same two engines, events faces -- the input contract the
  // header banner spells: right_of_slot(+l, +k) -> uintlen_t,
  // slot_count(+l) -> uintlen_t, on_augment(+l, +r) noexcept. My callbacks
  // read the very same matrix, so the answers must be identical. ---------
  std::vector<pair_t<uintlen_t, uintlen_t>> hk_events{}, ku_events{};
  auto right_of_slot = [&](uintlen_t l, uintlen_t k) noexcept -> uintlen_t {
    return elig[l][k];
  };
  auto slot_count = [&](uintlen_t l) noexcept -> uintlen_t {
    return uintlen_t(elig[l].size());
  };
  const auto hk_ev = calculate_maximum_bipartite_matching_events(
      DOC_COUNT, SHIFT_COUNT, right_of_slot, slot_count,
      [&](uintlen_t l, uintlen_t r) noexcept { hk_events.push_back({l, r}); });
  const auto ku_ev = calculate_maximum_bipartite_matching_kuhn_events(
      DOC_COUNT, SHIFT_COUNT, right_of_slot, slot_count,
      [&](uintlen_t l, uintlen_t r) noexcept { ku_events.push_back({l, r}); });

  // ---- the roster printout ---------------------------------------------
  std::printf("roster (Hopcroft-Karp): %llu of %llu nights covered\n",
              ull(hk.size), ull(SHIFT_COUNT));
  for (uintlen_t d = 0; d < DOC_COUNT; ++d) {
    const uintlen_t s = hk.right_of_left[d];
    if (s != none_v)
      std::printf("  %s -> %s\n", doc_name[d], night_name[s]);
    else
      std::printf("  %s -> (idle)\n", doc_name[d]);
  }
  std::printf("uncovered nights:");
  for (uintlen_t s = 0; s < SHIFT_COUNT; ++s)
    if (hk.left_of_right[s] == none_v)
      std::printf(" %s", night_name[s]);
  std::printf("\n");
  std::printf("on_augment fired %llu times (HK) / %llu times (Kuhn)\n",
              ull(uintlen_t(hk_events.size())),
              ull(uintlen_t(ku_events.size())));

  // ---- the facts --------------------------------------------------------
  check(hk.size == 5,
        "Hopcroft-Karp face: 5 of 8 nights staffed (hand-derived maximum)");
  check(ku.size == 5,
        "Kuhn face: 5 of 8 nights staffed (hand-derived maximum)");
  check(hk.size == ku.size,
        "Hopcroft-Karp and Kuhn agree on the maximum (both 5)");

  // roster validity, per engine
  auto every_match_eligible = [&](const auto &m) noexcept {
    for (uintlen_t d = 0; d < DOC_COUNT; ++d) {
      const uintlen_t s = m.right_of_left[d];
      if (s == none_v)
        continue;
      if (s >= SHIFT_COUNT)
        return false; // a junk right id
      bool ok = false;
      for (const uintlen_t e : elig[d])
        if (e == s)
          ok = true;
      if (!ok)
        return false; // doctor d holds a night they are not eligible for
    }
    return true;
  };
  auto no_double_booking = [&](const auto &m) noexcept {
    std::vector<uintlen_t> load(SHIFT_COUNT, 0);
    uintlen_t matched_docs = 0, matched_nights = 0;
    for (uintlen_t d = 0; d < DOC_COUNT; ++d) {
      const uintlen_t s = m.right_of_left[d];
      if (s == none_v)
        continue;
      if (s >= SHIFT_COUNT)
        return false;
      ++matched_docs;
      if (m.left_of_right[s] != d) // the two result maps disagree
        return false;
      if (++load[s] > 1) // two doctors on one night
        return false;
    }
    for (uintlen_t s = 0; s < SHIFT_COUNT; ++s)
      if (m.left_of_right[s] != none_v)
        ++matched_nights;
    return matched_docs == matched_nights && matched_docs == m.size;
  };
  check(every_match_eligible(hk),
        "HK roster valid: every matched doctor holds an eligible night");
  check(no_double_booking(hk),
        "HK roster valid: no doctor two nights, no night two doctors "
        "(result maps are inverses)");
  check(every_match_eligible(ku),
        "Kuhn roster valid: every matched doctor holds an eligible night");
  check(no_double_booking(ku),
        "Kuhn roster valid: no doctor two nights, no night two doctors "
        "(result maps are inverses)");

  // the oracle: certifies MAXIMUM, not just maximal
  const uintlen_t oracle = oncall_oracle_best(docs_of_night, 0, 0, 0);
  check(oracle == 5 && oracle == hk.size && oracle == ku.size,
        "brute-force oracle (recursive backtracking over shift->doctor) "
        "also finds 5 -> the roster is MAXIMUM, not just maximal");

  // the events faces reproduce the plain faces exactly
  check(hk_ev.size == hk.size && hk_ev.right_of_left == hk.right_of_left &&
            hk_ev.left_of_right == hk.left_of_right,
        "events face (my right_of_slot/slot_count callbacks) reproduces "
        "the plain Hopcroft-Karp result exactly");
  check(ku_ev.size == ku.size && ku_ev.right_of_left == ku.right_of_left &&
            ku_ev.left_of_right == ku.left_of_right,
        "events face reproduces the plain Kuhn result exactly");
  auto every_event_eligible = [&](const auto &events) noexcept {
    for (const auto &[l, r] : events) {
      bool ok = false;
      for (const uintlen_t e : elig[l])
        if (e == r)
          ok = true;
      if (!ok)
        return false; // an on_augment pair outside the eligibility relation
    }
    return true;
  };
  check(every_event_eligible(hk_events) && every_event_eligible(ku_events),
        "every on_augment(l,r) streamed pair is an eligibility pair");
  check(hk_events.size() == hk.size && ku_events.size() == ku.size,
        "on_augment fired exactly size times on both engines (5 fresh "
        "pairs; no re-pairing trails on this instance)");

  // the banner's junk-slot rule: a slot answering none_v rides the junk
  // rule ("it is the caller's own skip") -- the answer must not change
  std::vector<std::vector<uintlen_t>> junk = elig;
  junk[0].push_back(none_v);
  const auto hk_junk = calculate_maximum_bipartite_matching(junk, SHIFT_COUNT);
  check(hk_junk.size == hk.size && hk_junk.right_of_left == hk.right_of_left,
        "banner's junk-slot rule: a none_v slot in a row is skipped, "
        "answer unchanged");

  // ---- Koenig's minimum vertex cover, read off the HK matching ----------
  const std::vector<char> cover =
      calculate_bipartite_minimum_vertex_cover(elig, SHIFT_COUNT, hk);
  uintlen_t cover_size = 0;
  for (const char c : cover)
    cover_size += (c != 0);
  std::printf("Koenig minimum vertex cover (%llu vertices):", ull(cover_size));
  for (uintlen_t d = 0; d < DOC_COUNT; ++d)
    if (cover[d] != 0)
      std::printf(" %s", doc_name[d]);
  for (uintlen_t s = 0; s < SHIFT_COUNT; ++s)
    if (cover[DOC_COUNT + s] != 0)
      std::printf(" %s", night_name[s]);
  std::printf("\n");

  check(cover.size() == DOC_COUNT + SHIFT_COUNT,
        "cover vector is packed [doctors | nights] (6 + 8 slots)");
  check(cover_size == hk.size && cover_size == 5,
        "Koenig duality: |cover| == |matching| == 5 (with the oracle's 5: "
        "the cover is MINIMUM)");
  bool touches_all = true;
  for (uintlen_t d = 0; d < DOC_COUNT && touches_all; ++d)
    for (const uintlen_t s : elig[d])
      if (cover[d] == 0 && cover[DOC_COUNT + s] == 0) {
        touches_all = false; // an eligibility pair touched by nobody
        break;
      }
  check(touches_all, "the cover touches every one of the 15 eligibility pairs "
                     "(a real vertex cover)");
  bool composition = true;
  for (uintlen_t d = 0; d < 4; ++d)
    composition = composition && cover[d] == 0; // D0..D3 out of the cover
  composition = composition && cover[4] != 0 && cover[5] != 0; // D4, D5 in
  for (uintlen_t s = 0; s < 3; ++s)
    composition = composition && cover[DOC_COUNT + s] != 0; // S0,S1,S2 in
  for (uintlen_t s = 3; s < SHIFT_COUNT; ++s)
    composition = composition && cover[DOC_COUNT + s] == 0; // S3..S7 out
  check(composition, "cover composition matches the hand derivation: "
                     "{D4 Erin, D5 Frank} + {S0, S1, S2}");

  if (failed == 0)
    std::printf("all on-call facts pass\n");
  else
    std::printf("%d on-call fact(s) FAILED\n", failed);
  return failed;
}
} // namespace mjz_usage_oncall_ns

using mjz_usage_oncall_ns::run_oncall;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_oncall(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_oncall();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_ONCALL_FILE_
