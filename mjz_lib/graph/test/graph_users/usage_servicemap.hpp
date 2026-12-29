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
// usage_servicemap.hpp -- UX round 8: dot.hpp + bijective.hpp as the core.
//
// scenario : an ops dashboard exporter for a microservice call map.
//   * 9 hardcoded services, ids by onboarding order:
//       0 edge  1 gateway  2 legacy-audit  3 auth  4 search  5 users
//       6 billing  7 cache  8 reports
//   * call edges (old id space):
//       edge->gateway, gateway->auth, gateway->search, legacy-audit->users,
//       auth->users, search->users, users->cache, billing->reports,
//       billing->users, reports->users            (10 edges total)
//   * mid-session DECOMMISSION: legacy-audit (id 2) and billing (id 6).
//     the graph is compacted: dead ids removed, survivors renumbered
//     densely 0..6 by the bijective reorder family.
//
// every expected fact below was HAND-DERIVED before any driver ran:
//   compaction map (old->new)     : {0,1,-1,2,3,4,-1,5,6}
//   inverse (new->old, -1 tail)   : {0,1,3,4,5,7,8,-1,-1}
//   compact names (new id order) : edge gateway auth search users cache reports
//   compact rows (new id space)  : {1} {2,3} {4} {4} {5} {} {4}   (7 edges)
//   display argsort P (by name)  : {2,5,0,1,6,3,4},  invP {2,3,0,5,6,1,4}
//   alphabetical display rows    : {4} {} {1} {2,3} {4} {4} {5}
//   alphabetical-space rows      : {6} {} {3} {0,5} {6} {6} {1}
//   exact dot texts              : see k_expected_dot_* below (whitespace and
//     all -- 12-space section indents, glued `name;` / `src -> dest;`
//     declarations, a 64-space indent before the closing `};`, no trailing
//     newline; decoded from dot.hpp's raw format literal + the format
//     engine's `s` spec = no brackets, empty separator).
//
// FINDING (include gap -- FIXED in-tree): graph/dot.hpp did not compile from
// its own include set -- it emits tuple_t-typed rows through the lib's format
// engine, but the tuple/range formatters live in
// byte_str/formatting/range_formatters.hpp, which dot.hpp never included (the
// lib's own fuzz harness only worked because it includes the full
// alllib_import.hpp aggregate first). every emission failed ~100 lines deep in
// format_to_pv. the missing include landed in dot.hpp itself; this header now
// rides the plain graph/*.hpp set again.

#ifndef MJZ_GRAPH_USERS_USAGE_SERVICEMAP_FILE_
#define MJZ_GRAPH_USERS_USAGE_SERVICEMAP_FILE_

#include "../../bijective.hpp" // the index-reorder family under test
#include "../../csr.hpp"       // make_basic_forest: the glue
#include "../../dot.hpp"       // the dot emitter under test

namespace servicemap_demo {

using namespace mjz;           // the scalars
using namespace mjz::graph_ns; // the graph family

using sv_t = mjz::bstr_ns::basic_string_view_t<version_t{}>;
using vec_t = std::vector<uintlen_t>;

// ---------------------------------------------------------------------------
// the hardcoded scenario data (old id space)
// ---------------------------------------------------------------------------
inline constexpr uintlen_t k_old_count = 9;
inline constexpr uintlen_t k_dead_legacy_audit =
    2;                                         // decommissioned mid-session
inline constexpr uintlen_t k_dead_billing = 6; // decommissioned mid-session
inline constexpr uintlen_t k_alive_count = 7;

inline constexpr std::array<sv_t, k_old_count> k_old_names{
    sv_t{"edge"},    sv_t{"gateway"}, sv_t{"legacy-audit"},
    sv_t{"auth"},    sv_t{"search"},  sv_t{"users"},
    sv_t{"billing"}, sv_t{"cache"},   sv_t{"reports"}};

// per-node call rows (old id space), hand-written from the edge list
inline const std::array<vec_t, k_old_count> k_old_rows{
    vec_t{1},    // 0 edge         -> gateway
    vec_t{3, 4}, // 1 gateway      -> auth, search
    vec_t{5},    // 2 legacy-audit -> users        (dead node)
    vec_t{5},    // 3 auth         -> users
    vec_t{5},    // 4 search       -> users
    vec_t{7},    // 5 users        -> cache
    vec_t{8, 5}, // 6 billing      -> reports, users (dead node)
    vec_t{},     // 7 cache        -> none
    vec_t{5}};   // 8 reports      -> users

// ---------------------------------------------------------------------------
// the pinned expectations (the hand-derived oracle)
// ---------------------------------------------------------------------------
// compaction map, old id -> new id (-1 = dead): survivors 0,1,3,4,5,7,8
// keep their onboarding order and renumber densely 0..6.
inline constexpr std::array<uintlen_t, k_old_count> k_pinned_old_to_new{
    0, 1, uintlen_t(-1), 2, 3, 4, uintlen_t(-1), 5, 6};
// its inverse (new id -> old id), with a -1 tail for the dead slots.
inline constexpr std::array<uintlen_t, k_old_count> k_pinned_new_to_old{
    0, 1, 3, 4, 5, 7, 8, uintlen_t(-1), uintlen_t(-1)};
// what original_order_transform answers for this map, piped over the seat
// range: seat j is occupied by original id k_pinned_seats[j].
inline constexpr std::array<uintlen_t, k_alive_count> k_pinned_seats{0, 1, 3, 4,
                                                                     5, 7, 8};
// dashboard display order: alphabetize the compacted names
// auth cache edge gateway reports search users -> new ids {2,5,0,1,6,3,4}.
inline constexpr std::array<uintlen_t, k_alive_count> k_pinned_P{2, 5, 0, 1,
                                                                 6, 3, 4};
inline constexpr std::array<uintlen_t, k_alive_count> k_pinned_invP{2, 3, 0, 5,
                                                                    6, 1, 4};
inline constexpr std::array<std::string_view, k_alive_count>
    k_pinned_names_compact{"edge",  "gateway", "auth",   "search",
                           "users", "cache",   "reports"};
inline constexpr std::array<std::string_view, k_alive_count>
    k_pinned_names_alpha{"auth",    "cache",  "edge", "gateway",
                         "reports", "search", "users"};

// the exact expected dot texts (decoded from dot.hpp + the format engine):
//   `digraph {name} {` / 12sp style / 12sp glued `name;` node declarations /
//   12sp glued `src -> dest;` edge declarations / 64sp `};`, no final newline.
inline constexpr std::string_view k_expected_dot_main =
    "digraph servicemap {\n"
    "            node [shape=circle, style=filled, "
    "fillcolor=lightblue,fontname=\"Helvetica\"];edge [color=gray40];\n"
    "            edge;gateway;auth;search;users;cache;reports;\n"
    "            edge -> gateway;gateway -> auth;gateway -> search;auth -> "
    "users;search -> users;users -> cache;reports -> users;\n"
    "                                                                };";
inline constexpr std::string_view k_expected_dot_plain =
    "digraph servicemap {\n"
    "            node [shape=circle, style=filled, "
    "fillcolor=lightblue,fontname=\"Helvetica\"];edge [color=gray40];\n"
    "            0;1;2;3;4;5;6;\n"
    "            0 -> 1;1 -> 2;1 -> 3;2 -> 4;3 -> 4;4 -> 5;6 -> 4;\n"
    "                                                                };";
inline constexpr std::string_view k_expected_dot_alpha =
    "digraph servicemap {\n"
    "            node [shape=circle, style=filled, "
    "fillcolor=lightblue,fontname=\"Helvetica\"];edge [color=gray40];\n"
    "            auth;cache;edge;gateway;reports;search;users;\n"
    "            auth -> users;edge -> gateway;gateway -> auth;gateway -> "
    "search;reports -> users;search -> users;users -> cache;\n"
    "                                                                };";

// ---------------------------------------------------------------------------
// tiny test helpers (all noexcept, printf only)
// ---------------------------------------------------------------------------
inline int &check_fails() noexcept {
  static int fails = 0;
  return fails;
}
inline int &check_total() noexcept {
  static int total = 0;
  return total;
}
inline void check(const bool ok, const std::string_view label) noexcept {
  ++check_total();
  std::printf("[%s] check %2d: %.*s\n", ok ? "PASS" : "FAIL", check_total(),
              (int)label.size(), label.data());
  if (!ok)
    ++check_fails();
}
MJZ_NODISCRAD inline std::string_view to_std_sv(const sv_t &s) noexcept {
  return std::string_view(s.data(), s.size());
}
MJZ_NODISCRAD inline std::string_view
to_std_sv(const mjz::bstr_ns::basic_str_t<version_t{}> &s) noexcept {
  return std::string_view(s.data(), s.size());
}
template <uintlen_t n_v>
MJZ_NODISCRAD inline bool
idx_eq(const vec_t &got, const std::array<uintlen_t, n_v> &want) noexcept {
  if (got.size() != n_v)
    return false;
  for (uintlen_t i = 0; i < n_v; ++i)
    if (got[i] != want[i])
      return false;
  return true;
}
MJZ_NODISCRAD inline bool
names_eq(const std::vector<sv_t> &got,
         const std::array<std::string_view, k_alive_count> &want) noexcept {
  if (got.size() != k_alive_count)
    return false;
  for (uintlen_t i = 0; i < k_alive_count; ++i)
    if (to_std_sv(got[i]) != want[i])
      return false;
  return true;
}
MJZ_NODISCRAD inline bool
rows_eq(const std::vector<vec_t> &got,
        std::initializer_list<std::initializer_list<uintlen_t>> want) noexcept {
  if (got.size() != want.size())
    return false;
  uintlen_t j = 0;
  for (const std::initializer_list<uintlen_t> row : want) {
    if (got[j].size() != row.size())
      return false;
    uintlen_t i = 0;
    for (const uintlen_t v : row)
      if (got[j][i++] != v)
        return false;
    ++j;
  }
  return true;
}
MJZ_NODISCRAD inline std::string_view line_at(const std::string_view s,
                                              const uintlen_t k) noexcept {
  uintlen_t b = 0;
  for (uintlen_t line = 0;; ++line) {
    const uintlen_t e = (b < s.size()) ? uintlen_t(s.find('\n', b))
                                       : uintlen_t(std::string_view::npos);
    const uintlen_t end =
        (e == std::string_view::npos) ? uintlen_t(s.size()) : e;
    if (line == k)
      return s.substr(b, end - b);
    if (e == std::string_view::npos)
      return {};
    b = e + 1;
  }
}
MJZ_NODISCRAD inline uintlen_t count_sub(const std::string_view s,
                                         const std::string_view sub) noexcept {
  uintlen_t n = 0, p = 0;
  while (p + sub.size() <= s.size()) {
    if (s.compare(p, sub.size(), sub) == 0) {
      ++n;
      p += sub.size();
    } else {
      ++p;
    }
  }
  return n;
}

// ---------------------------------------------------------------------------
// the scenario
// ---------------------------------------------------------------------------
inline int run_servicemap() noexcept {
  std::printf("== servicemap: dot.hpp + bijective.hpp ==\n");

  // -- part A : the original map ------------------------------------------
  const auto g_old = make_basic_forest(k_old_rows);
  check(g_old.node_count() == k_old_count, "original graph: node_count == 9");
  check(g_old.edge_count() == 10, "original graph: edge_count == 10");
  check(g_old.is_graph(), "original graph: is_graph() (no junk targets)");

  // -- part B : the compaction (the bijective family does the renumbering) --
  // keep-map: old id -> new dense id, -1 for the dead slots.
  vec_t old_to_new(k_old_count, uintlen_t(-1));
  uintlen_t kept = 0;
  for (uintlen_t old = 0; old < k_old_count; ++old)
    if (old != k_dead_legacy_audit && old != k_dead_billing)
      old_to_new[old] = kept++;
  check(idx_eq(old_to_new, k_pinned_old_to_new),
        "compaction map (old->new) == {0,1,-1,2,3,4,-1,5,6}");

  // the inverse map (new->old) via range_bijective_inv: -1 holes are
  // skipped by contract, so the dead slots leave a -1 tail.
  const vec_t new_to_old_full = range_bijective_inv(old_to_new);
  check(idx_eq(new_to_old_full, k_pinned_new_to_old),
        "range_bijective_inv(keep) == {0,1,3,4,5,7,8,-1,-1}");
  const vec_t roundtrip_map = range_bijective_inv(new_to_old_full);
  check(idx_eq(roundtrip_map, k_pinned_old_to_new),
        "roundtrip: inv(inv(keep)) == keep (original id space restored)");

  // the renumbered rows: gather the surviving name rows.
  const std::vector<sv_t> names_compact =
      make_reorder_bijective_transform_indices(
          std::span(new_to_old_full).first(k_alive_count), k_old_names.begin());
  check(names_eq(names_compact, k_pinned_names_compact),
        "reordered rows == hand-written compacted service list "
        "(edge gateway auth search users cache reports)");

  // the renumbered edge rows: row of the surviving old id, each target
  // remapped through the keep-map by original_order_transform (a lazy
  // permuting view: piped element e -> captured_map[e]).
  std::vector<vec_t> rows_compact{};
  for (uintlen_t j = 0; j < k_alive_count; ++j) {
    auto remapped =
        k_old_rows[new_to_old_full[j]] | original_order_transform(old_to_new);
    rows_compact.emplace_back(remapped.begin(), remapped.end());
  }
  check(rows_eq(rows_compact, {{1}, {2, 3}, {4}, {4}, {5}, {}, {4}}),
        "compacted rows == {1} {2,3} {4} {4} {5} {} {4}");

  // -- part C : the compacted forest ---------------------------------------
  const auto g_compact = make_basic_forest(rows_compact);
  check(g_compact.node_count() == k_alive_count,
        "compacted graph: node_count == 7");
  check(g_compact.edge_count() == 7,
        "compacted graph: edge_count == 7 (3 edges died with the dead rows)");
  check(g_compact.is_graph(), "compacted graph: is_graph()");

  // -- part D : what original_order_transform answers for this map ----------
  // piped over the compacted seat range it answers: seat j is occupied by
  // original id m[j] -- the new->old lookup as a lazy, non-allocating view.
  vec_t seat_view{};
  for (uintlen_t s : std::views::iota(uintlen_t(0), k_alive_count) |
                         original_order_transform(
                             std::span(new_to_old_full).first(k_alive_count)))
    seat_view.push_back(s);
  check(idx_eq(seat_view, k_pinned_seats),
        "original_order_transform over seats == {0,1,3,4,5,7,8}");

  // -- part E : the alphabetical dashboard view ------------------------------
  // argsort of the compacted names (the argsort face; callback is noexcept).
  vec_t P = optimize_transformer_ordering(
      k_alive_count, [&names_compact](const uintlen_t i) noexcept {
        return names_compact[i];
      });
  check(idx_eq(P, k_pinned_P), "argsort by name P == {2,5,0,1,6,3,4}");

  const std::vector<sv_t> names_alpha =
      make_reorder_bijective_transform_indices(P, names_compact.begin());
  check(names_eq(names_alpha, k_pinned_names_alpha),
        "gathered display order == auth cache edge gateway reports search "
        "users");

  // the inverse reorder restores the original (id) order exactly.
  const std::vector<sv_t> names_back =
      make_reorder_inv_bijective_transform_indices(P, names_alpha.begin());
  check(names_eq(names_back, k_pinned_names_compact),
        "roundtrip: inverse reorder of the display order == original order");

  // -- part F : the in-place faces (and their map-destruction contract) -----
  std::vector<vec_t> rows_display = rows_compact;
  reorder_range_bijective_transform_indices(P, rows_display.begin());
  check(rows_eq(rows_display, {{4}, {}, {1}, {2, 3}, {4}, {4}, {5}}),
        "in-place reorder: rows == alphabetical rows {4} {} {1} {2,3} {4} "
        "{4} {5}");
  check(idx_eq(P, std::array<uintlen_t, k_alive_count>{0, 1, 2, 3, 4, 5, 6}),
        "map-destruction: after the in-place reorder P == identity (undoc'd "
        "in the header, documented in ALGO.md)");

  std::vector<sv_t> names_disp = names_compact;
  using name_it_t = std::vector<sv_t>::iterator;
  std::vector<name_it_t> it_map{};
  for (uintlen_t j = 0; j < k_alive_count; ++j)
    it_map.push_back(names_disp.begin() + intlen_t(k_pinned_P[j]));
  reorder_range_bijective_transform_iterators(it_map, names_disp.begin());
  check(names_eq(names_disp, k_pinned_names_alpha),
        "iterator-map face: names reordered in place to alphabetical");
  bool it_map_identity = true;
  for (uintlen_t j = 0; j < k_alive_count; ++j)
    it_map_identity &= (it_map[j] - names_disp.begin()) == intlen_t(j);
  check(it_map_identity,
        "map-destruction: iterator map rewritten to identity iterators");

  // -- part G : the alphabetical-space rows ---------------------------------
  // invP (the seat of each new id) -- a true permutation, so
  // range_bijective_inv is in its comfort zone; piping the display rows through
  // it via original_order_transform converts id-space targets to seat-space
  // targets.
  const vec_t P3{k_pinned_P.begin(), k_pinned_P.end()};
  const vec_t invP = range_bijective_inv(P3);
  check(idx_eq(invP, k_pinned_invP),
        "range_bijective_inv(P) == {2,3,0,5,6,1,4}");
  std::vector<vec_t> rows_alpha{};
  for (const vec_t &row : rows_display) {
    auto seat_row = row | original_order_transform(invP);
    rows_alpha.emplace_back(seat_row.begin(), seat_row.end());
  }
  check(rows_eq(rows_alpha, {{6}, {}, {3}, {0, 5}, {6}, {6}, {1}}),
        "alphabetical-space rows == {6} {} {3} {0,5} {6} {6} {1}");
  const auto g_alpha = make_basic_forest(rows_alpha);

  // -- part H : the dot emissions -------------------------------------------
  const auto dot_main = directed_graph_to_dot_styled(g_compact, names_compact,
                                                     sv_t{"servicemap"});
  check(!dot_main.is_error(),
        "primary emission: format run produced a non-error string");
  const std::string_view got_main = to_std_sv(dot_main);
  check(got_main == k_expected_dot_main,
        "primary emission == hand-written expected dot text (exact)");
  std::printf("-- emitted (styled, id order) --\n%.*s\n--\n",
              (int)got_main.size(), got_main.data());

  const auto dot_plain = directed_graph_to_dot(g_compact, sv_t{"servicemap"});
  check(to_std_sv(dot_plain) == k_expected_dot_plain,
        "plain emission (iota names) == hand-written expected text (exact)");

  const auto dot_alpha =
      directed_graph_to_dot_styled(g_alpha, names_alpha, sv_t{"servicemap"});
  check(to_std_sv(dot_alpha) == k_expected_dot_alpha,
        "alphabetical emission == hand-written expected text (exact)");
  std::printf("-- emitted (styled, alphabetical) --\n%.*s\n--\n",
              (int)to_std_sv(dot_alpha).size(), to_std_sv(dot_alpha).data());

  // -- part I : structural facts about the emitted text ----------------------
  uintlen_t lines = count_sub(got_main, "\n") + 1;
  check(lines == 5, "emitted dot has exactly 5 lines (got the raw-literal "
                    "indentation, no trailing newline)");
  const std::string_view nodes_line = line_at(got_main, 2);
  const uintlen_t node_decls = count_sub(nodes_line, ";");
  check(node_decls == k_alive_count,
        "emitted node declarations == 7 == compacted node count");
  const uintlen_t arrow_count = count_sub(got_main, " -> ");
  check(arrow_count == g_compact.edge_count(),
        "emitted edge count (\" -> \" occurrences) == 7 == compacted "
        "edge_count()");

  // -- the result ------------------------------------------------------------
  const int fails = check_fails();
  std::printf("RESULT: servicemap %d/%d checks passed, %d failed\n",
              check_total() - fails, check_total(), fails);
  return fails;
}
} // namespace servicemap_demo

using servicemap_demo::run_servicemap;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_servicemap(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_servicemap();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_SERVICEMAP_FILE_
