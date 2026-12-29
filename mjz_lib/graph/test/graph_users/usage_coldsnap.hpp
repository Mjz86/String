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
// usage_coldsnap.hpp -- task "coldsnap": a cold-chain warehouse alias audit.
//
// SCENARIO (the TUI face draws exactly this): a cold-chain warehouse moves
// pallets between six freezer cells over one week.  The week's move log is
// the only evidence.  Two pallets that ever shared a cell MAY alias the same
// physical stock (thaw residue, mis-scanned returns, re-wrapping), and the
// relation is TRANSITIVE through shared cells: if P1 met P2 and later P2 met
// P3, then P1 and P3 may alias too.  The auditor needs the may-alias pairs at
// week end, and the definitely-not pairs.
//
// THE WEEK'S LOG (11 moves, 5 pallets, 6 cells; day tags in comments):
//    1. Mon  P1 Cod        -> C1   (pristine cell)
//    2. Mon  P2 IceCream   -> C2   (pristine cell)
//    3. Tue  P1 Cod        -> C2   CHAIN 1/2: P1 joins P2's cell
//    4. Tue  P0 Broccoli   -> C4   (pristine cell)
//    5. Wed  P4 Peas       -> C5   (pristine cell)
//    6. Wed  P0 Broccoli   -> C5   SWAP 1/2: P0 moves into P4's cell
//    7. Thu  P4 Peas       -> C4   SWAP 2/2: P4 moves into P0's cell
//    8. Thu  P3 Vaccines   -> C3   (pristine cell)
//    9. Fri  P2 IceCream   -> C3   CHAIN 2/2: P2 joins P3's cell
//   10. Fri  P1 Cod        -> C3   SWEEP: P1 enters a cell with TWO priors
//   11. Sat  P3 Vaccines   -> C0   (pristine cell)
//
// HAND DERIVATION (BEFORE any kernel call): build the pallet-cell bipartite
// shares-graph and take its connected components:
//    share events: (P1,P2) via C2 [move 3], (P0,P4) via C5 [move 6] and via
//    C4 [move 7], (P2,P3) via C3 [move 9], and move 10 ties P1 to both P3
//    and P2 (already one component).
//    => group alpha = {P1,P2,P3} (cod, ice cream, vaccines)
//    => group beta  = {P0,P4}    (broccoli, peas)
//    => P3 x P4 provably NEVER meet (and so does every alpha x beta pair).
//
// THE 10 UNORDERED PAIRS AND THEIR VERDICTS (the pinned answer):
//    (P0,P1) NO   (P0,P2) NO   (P0,P3) NO   (P0,P4) MAY
//    (P1,P2) MAY  (P1,P3) MAY  (P1,P4) NO
//    (P2,P3) MAY  (P2,P4) NO
//    (P3,P4) NO
//    => 4 may-alias pairs, 6 definitely-not pairs.
//
// THE ENCODING into opt/alias.hpp (read before use): resolve_single_ids is
// a copy/phi fixpoint over per-var def records, single[] pre-seeded with
// "the allocations".  Model: single[v] = pallet v's STOCK-GROUP id; the seed
// is each pallet's own id (five pristine groups, the Alloc pass).  A move
// into a cell with prior occupants is a SYMMETRIC share, so each sharing
// move contributes BOTH directed copy edges (p:=q and q:=p): the engine's
// round-robin rescans re-fire OLD edges after later merges, which is what
// propagates a group id across a whole component (the transitive closure)
// without any unification primitive.  A move into a cell with SEVERAL
// priors contributes a phi over the priors (the entrant's group is the
// priors' COMMON group -- resolves iff every prior carries the same
// non-none id, which holds because the priors shared that very cell) plus
// the reverse copies.  A move into a pristine cell contributes an inert
// alias_other_v record (group unchanged; also proves kind-0 records never
// reset a relabeled var).
//
// THE DEF LIST (17 records, log order; hand-built):
//    m1 : other P1            m6 : copy P0:=P4, copy P4:=P0
//    m2 : other P2            m7 : copy P4:=P0, copy P0:=P4
//    m3 : copy P1:=P2,        m8 : other P3
//         copy P2:=P1         m9 : copy P2:=P3, copy P3:=P2
//    m4 : other P0           m10: phi  P1 args={P3,P2}, copy P3:=P1,
//    m5 : other P4                 copy P2:=P1
//                           m11: other P3
//
// HAND-SIMULATED FIXPOINT (the kernel's exact round-robin, seeded
// single=[0,1,2,3,4]):
//    round 1: m3 sets single[P1]=2; m6 sets single[P0]=4; m9 sets
//            single[P2]=3; the m10 phi sees args P3,P2 both == 3 and sets
//            single[P1]=3; every reverse copy and every other record is a
//            no-op on the new values  => [4,3,3,3,4], grew.
//    round 2: every copy joins equal values, the phi wants 3 and reads 3,
//            nothing changes => quiet.  FIXPOINT [4,3,3,3,4].
//    (dropping the m10 sweep entirely: round 1 => [4,2,3,3,4]; round 2
//     re-fires the old m3 edge P1:=P2 (P2's group moved to 3 at m9) =>
//     [4,3,3,3,4]; round 3 quiet.  Same answer, one extra round -- the
//     transitivity through P2 rides the re-scan of an OLD edge.)
//    (cap semantics: max_rounds=0 runs no round, table == seed; with this
//     log round 1 already lands on the fixpoint, so cap=1 answers final.)
//
// VERDICT RULE pinned against the kernel answer: two pallets may alias iff
// their final single[] ids are the same non-none value; definitely-not iff
// the ids differ.  Labels [4,3,3,3,4] give exactly the 10 verdicts above.
//
// Kernel exercised: mjz::graph_ns::opt_ns::resolve_single_ids
// (mjz_lib/graph/opt/alias.hpp, line 56; contract in-file + ALGO.md
// "opt/alias.hpp": in-place fixpoint, client patience cap, junk rules).
#ifndef MJZ_GRAPH_USERS_USAGE_COLDSNAP_FILE_
#define MJZ_GRAPH_USERS_USAGE_COLDSNAP_FILE_

#include "../../opt/alias.hpp"

namespace coldsnap_demo {
using namespace mjz;                   // the scalars
using namespace mjz::graph_ns;         // the graph family
using namespace mjz::graph_ns::opt_ns; // the opt family (alias lives here)

// ------------------------------------------------------------------ scenario
enum : uintlen_t {
  P_broc = 0, // P0 Broccoli
  P_cod,      // P1 Cod
  P_ice,      // P2 IceCream
  P_vax,      // P3 Vaccines
  P_peas,     // P4 Peas
  P_count
};
enum : uintlen_t { CELL_COUNT = 6 };
inline constexpr uintlen_t N_VARS = P_count;
inline constexpr uintlen_t N_MOVES = 11;

// the week's log: (pallet, cell), in code order
inline constexpr uintlen_t move_pallet[N_MOVES] = {
    P_cod,  P_ice, P_cod, P_broc, P_peas, P_broc,
    P_peas, P_vax, P_ice, P_cod,  P_vax};
inline constexpr uintlen_t move_cell[N_MOVES] = {1, 2, 2, 4, 5, 5,
                                                 4, 3, 3, 3, 0};

// pallet display names (fixed data, TUI + log lines)
inline const char *const pallet_name[P_count] = {
    "P0 Broccoli", "P1 Cod", "P2 IceCream", "P3 Vaccines", "P4 Peas"};

// ------------------------------------------------- hand-pinned expectations
// final single[] table, hand-simulated above:
inline constexpr uintlen_t pin_single[P_count] = {4, 3, 3, 3, 4};
// may[i][j] : 1 iff pallets i,j may alias at week end (the 10 verdicts)
inline constexpr bool pin_may[P_count][P_count] = {
    {0, 0, 0, 0, 1},  // P0: only P4
    {0, 0, 1, 1, 0},  // P1: P2, P3
    {0, 1, 0, 1, 0},  // P2: P1, P3
    {0, 1, 1, 0, 0},  // P3: P1, P2
    {1, 0, 0, 0, 0}}; // P4: only P0

// ------------------------------------------------------------- test plumbing
struct coldsnap_report_t {
  uintlen_t fails{};
  uintlen_t total{};
};
inline void check(coldsnap_report_t &rep, bool ok, const char *what,
                  const char *detail = "") noexcept {
  ++rep.total;
  rep.fails += !ok;
  std::printf("[%s] check %2u : %s%s%s\n", ok ? "PASS" : "FAIL",
              (unsigned)rep.total, what, *detail ? "  -> " : "", detail);
}
inline const char *fmt_table(const uintlen_t *t, uintlen_t n) noexcept {
  static char buf[12][128];
  static uintlen_t rot{};
  rot = (rot + 1) % 12;
  char *w = buf[rot];
  *w++ = '[';
  for (uintlen_t i = 0; i < n; ++i) {
    if (i)
      *w++ = ',';
    w += std::snprintf(w, 32, "%u", unsigned(t[i]));
  }
  *w++ = ']';
  *w = 0;
  return buf[rot];
}

// ---------------------------------------------------------------- the defs
// my def-list builder, straight from the log + the hand-derived priors rule
// (priors of a move = the distinct earlier movers into the same cell).
// with_sweep=false drops the move-10 records (the robustness experiment).
inline std::vector<alias_def_t> make_defs(bool with_sweep) noexcept {
  std::vector<alias_def_t> defs{};
  defs.reserve(17);
  for (uintlen_t i = 0; i < N_MOVES; ++i) {
    const uintlen_t p = move_pallet[i];
    const uintlen_t c = move_cell[i];
    // collect the distinct prior occupants of cell c (first-entry order)
    uintlen_t priors[P_count];
    uintlen_t np = 0;
    for (uintlen_t j = 0; j < i; ++j)
      if (move_cell[j] == c) {
        bool dup = false;
        for (uintlen_t k = 0; k < np; ++k)
          dup = dup || priors[k] == move_pallet[j];
        if (!dup)
          priors[np++] = move_pallet[j];
      }
    if (!np) { // pristine cell: inert record, group unchanged
      defs.push_back(alias_def_t{.var = p, .kind = alias_other_v});
      continue;
    }
    if (np == 1) { // one prior: the symmetric share, two directed copies
      defs.push_back(
          alias_def_t{.var = p, .kind = alias_copy_v, .src = priors[0]});
      defs.push_back(
          alias_def_t{.var = priors[0], .kind = alias_copy_v, .src = p});
      continue;
    }
    // several priors: the entrant's group is the priors' common group
    // (a phi over the priors, all-agree contract), plus the reverse copies
    if (with_sweep) {
      alias_def_t phi{};
      phi.var = p;
      phi.kind = alias_phi_v;
      for (uintlen_t k = 0; k < np; ++k)
        phi.args.push_back(priors[k]);
      defs.push_back(phi);
      for (uintlen_t k = 0; k < np; ++k)
        defs.push_back(
            alias_def_t{.var = priors[k], .kind = alias_copy_v, .src = p});
    }
  }
  return defs;
}
inline std::vector<uintlen_t> seeded_single() noexcept {
  return std::vector<uintlen_t>{0, 1, 2, 3, 4}; // the Alloc pass
}

// ------------------------------------------------------------------ the demo
inline int run_coldsnap() noexcept {
  coldsnap_report_t rep{};
  std::printf("== coldsnap: 11 moves, 5 pallets, 6 cells, alias fixpoint ==\n");
  const std::vector<alias_def_t> defs = make_defs(true);
  std::vector<uintlen_t> single = seeded_single();
  const std::vector<uintlen_t> seed = single;

  // ---- A. the def census (my construction, pinned) ------------------------
  {
    uintlen_t n_other = 0, n_copy = 0, n_phi = 0;
    uintlen_t phi_args = 0, phi_var = 99;
    for (const alias_def_t &d : defs) {
      n_other += d.kind == alias_other_v;
      n_copy += d.kind == alias_copy_v;
      if (d.kind == alias_phi_v) {
        ++n_phi;
        phi_args = uintlen_t(d.args.size());
        phi_var = d.var;
      }
    }
    check(rep,
          defs.size() == 17 && n_other == 6 && n_copy == 10 && n_phi == 1 &&
              phi_args == 2 && phi_var == P_cod,
          "def census: 17 records = 6 other (pristine cells) + 10 copies"
          " (symmetric shares) + 1 N-ary phi (move 10, 2 args, var P1)");
  }
  // ---- B. the fixpoint run ------------------------------------------------
  resolve_single_ids(defs, single, N_VARS, 64); // 64: the historical cap
  {
    bool ok = single.size() == N_VARS;
    for (uintlen_t i = 0; ok && i < N_VARS; ++i)
      ok = single[i] == pin_single[i];
    check(rep, ok, "fixpoint single[] == hand-simulated [4,3,3,3,4]",
          fmt_table(single.data(), N_VARS));
  }
  // ---- C. all 10 unordered pairs, every verdict pinned ---------------------
  {
    uintlen_t n_may = 0, n_not = 0;
    for (uintlen_t i = 0; i < P_count; ++i)
      for (uintlen_t j = i + 1; j < P_count; ++j) {
        const bool may = single[i] != none_v && single[i] == single[j];
        const bool ok = may == pin_may[i][j];
        check(rep, ok,
              may ? "verdict: pair may alias (same stock group)"
                  : "verdict: definitely-not (distinct groups)",
              "kernel labels agree with the hand pin");
        n_may += may;
        n_not += !may;
      }
    check(rep, n_may == 4 && n_not == 6,
          "verdict census: 4 may-alias pairs + 6 definitely-not pairs");
  }
  // ---- D. fixpoint stability + determinism --------------------------------
  {
    std::vector<uintlen_t> again = single;
    resolve_single_ids(defs, again, N_VARS, 64);
    bool ok = again.size() == single.size();
    for (uintlen_t i = 0; ok && i < N_VARS; ++i)
      ok = again[i] == single[i];
    check(rep, ok,
          "stability: re-running the engine on the final table changes"
          " nothing (a quiet round), incl. the 6 inert other-records");
  }
  {
    std::vector<uintlen_t> fresh = seeded_single();
    resolve_single_ids(defs, fresh, N_VARS, 64);
    bool ok = fresh.size() == single.size();
    for (uintlen_t i = 0; ok && i < N_VARS; ++i)
      ok = fresh[i] == single[i];
    check(rep, ok, "determinism: re-seeded run reproduces the same table",
          fmt_table(fresh.data(), N_VARS));
  }
  {
    uintlen_t distinct = 0;
    bool no_none = true;
    for (uintlen_t i = 0; i < N_VARS; ++i) {
      no_none = no_none && single[i] != none_v;
      bool seen = false;
      for (uintlen_t j = 0; j < i; ++j)
        seen = seen || single[j] == single[i];
      distinct += !seen;
    }
    check(rep, distinct == 2 && no_none,
          "exactly two stock groups, every label concrete (none_v nowhere):"
          " alpha={P1,P2,P3} beta={P0,P4}");
  }
  {
    bool ok = single[P_ice] == single[P_vax] && single[P_ice] != none_v &&
              single[P_cod] == single[P_ice];
    check(rep, ok,
          "phi contract visible: move-10's phi args (P3,P2) agree on one"
          " non-none id and P1 inherited it");
  }
  // ---- E. robustness + cap semantics (all hand-simulated) -----------------
  {
    const std::vector<alias_def_t> defs_ns = make_defs(false);
    std::vector<uintlen_t> s_ns = seeded_single();
    resolve_single_ids(defs_ns, s_ns, N_VARS, 64);
    bool ok = defs_ns.size() == 14 && s_ns.size() == N_VARS;
    for (uintlen_t i = 0; ok && i < N_VARS; ++i)
      ok = s_ns[i] == pin_single[i];
    check(rep, ok,
          "no-sweep run (move 10 dropped, 14 records): the old m3 edge"
          " re-fires and the answer is still [4,3,3,3,4]",
          fmt_table(s_ns.data(), N_VARS));
  }
  {
    std::vector<uintlen_t> s0 = seeded_single();
    resolve_single_ids(defs, s0, N_VARS, 0); // the cap: zero rounds
    bool ok = s0.size() == seed.size();
    for (uintlen_t i = 0; ok && i < N_VARS; ++i)
      ok = s0[i] == seed[i];
    check(rep, ok, "cap semantics: max_rounds=0 runs no round (seed intact)",
          fmt_table(s0.data(), N_VARS));
  }
  {
    std::vector<uintlen_t> s1 = seeded_single();
    resolve_single_ids(defs, s1, N_VARS, 1); // one round only
    bool ok = s1.size() == single.size();
    for (uintlen_t i = 0; ok && i < N_VARS; ++i)
      ok = s1[i] == single[i];
    check(rep, ok,
          "cap semantics: this log reaches the fixpoint inside round 1,"
          " so max_rounds=1 answers final",
          fmt_table(s1.data(), N_VARS));
  }
  std::printf("RESULT: coldsnap %u checks, %u failed -> %s\n",
              (unsigned)rep.total, (unsigned)rep.fails,
              rep.fails ? "FAILURE" : "ALL PINS HOLD");
  return int(rep.fails);
}

// ------------------------------------------------------------------ the TUI
// 24 lines x 80 visible columns per frame; pure function of `frame`.  The
// freezer wall: six cells in two bands of three boxes; the right rail is the
// dock board (pallet -> current cell).  Colors:
//   \x1b[92m pristine group  \x1b[91m alpha {P1,P2,P3}  \x1b[94m beta {P0,P4}
//   \x1b[93m a MAY verdict (final table)  \x1b[90m plain/grey
struct tui_row_t {
  std::string s{};
  uintlen_t vis{};
  void at(uintlen_t col) noexcept {
    while (vis < col) {
      s += ' ';
      ++vis;
    }
  }
  void txt(uintlen_t col, const std::string &t, const char *c) noexcept {
    at(col);
    if (c && *c) {
      s += c;
      s += t;
      s += "\x1b[0m";
    } else {
      s += t;
    }
    vis += uintlen_t(t.size());
  }
  void fin(std::string &out) noexcept {
    at(80);
    out += s;
    out += '\n';
    s.clear(); // one row per fin(): the builder resets for the next line
    vis = 0;
  }
};
// per-frame state tables (all hand-derived in the banner): moves replayed by
// the end of frame f, and each pallet's group at that point (0 pristine,
// 1 alpha, 2 beta).
inline constexpr uintlen_t frame_moves[8] = {0, 2, 3, 5, 7, 9, 11, 11};
inline constexpr uintlen_t frame_group[8][P_count] = {
    {0, 0, 0, 0, 0}, {0, 0, 0, 0, 0}, {0, 1, 1, 0, 0}, {0, 1, 1, 0, 0},
    {2, 1, 1, 0, 2}, {2, 1, 1, 1, 2}, {2, 1, 1, 1, 2}, {2, 1, 1, 1, 2}};
inline const char *group_color(uintlen_t g) noexcept {
  return g == 1 ? "\x1b[91m" : g == 2 ? "\x1b[94m" : "\x1b[92m";
}
inline std::string pad_to(const std::string &t, uintlen_t w) noexcept {
  std::string r = t;
  while (r.size() < w)
    r += ' ';
  return r;
}
inline void tui_coldsnap_frame(uintlen_t frame, std::string &out) noexcept {
  const uintlen_t f = frame % 8;
  const uintlen_t k = frame_moves[f];
  char tag[16];
  std::snprintf(tag, sizeof tag, "frame %u/8", (unsigned)f);
  // replay the fixed log up to k: current cell + occupants, my own loop
  uintlen_t cell_of[P_count];
  for (uintlen_t p = 0; p < P_count; ++p)
    cell_of[p] = uintlen_t(-1); // still at the dock
  for (uintlen_t i = 0; i < k; ++i)
    cell_of[move_pallet[i]] = move_cell[i];
  std::string occ[CELL_COUNT];
  for (uintlen_t c = 0; c < CELL_COUNT; ++c)
    occ[c] = "empty";
  for (uintlen_t p = 0; p < P_count; ++p)
    if (cell_of[p] != uintlen_t(-1)) {
      std::string nm = "P" + std::to_string(p);
      std::string &o = occ[cell_of[p]];
      o = (o == "empty") ? nm : o + "," + nm;
    }
  const uintlen_t colx[3] = {2, 20, 38};
  const uintlen_t dock_p[5] = {P_broc, P_cod, P_ice, P_vax, P_peas};
  tui_row_t r;
  // y0: title
  r.txt(0, "COLDSNAP -- cold-chain may-alias audit (opt/alias.hpp)", "");
  r.txt(66, tag, "");
  r.fin(out);
  r.fin(out); // y1: blank
  // y2..y9: the freezer wall (two bands of three boxes) + the dock rail.
  // band b draws cells 3b..3b+2; the dock rail lines ride rows y3..y7.
  for (uintlen_t band = 0; band < 2; ++band) {
    for (uintlen_t q = 0; q < 3; ++q)
      r.txt(colx[q], "+------------+", "");
    if (band == 0)
      r.txt(56, "dock board:", "");
    else // y6: P3's dock line rides band 1's opening border
      r.txt(56,
            pallet_name[dock_p[3]] +
                (cell_of[dock_p[3]] == uintlen_t(-1)
                     ? " @ dock"
                     : " @ C" + std::to_string(cell_of[dock_p[3]])),
            group_color(frame_group[f][dock_p[3]]));
    r.fin(out); // border row (y2 / y6)
    for (uintlen_t q = 0; q < 3; ++q) {
      char nm[32];
      std::snprintf(nm, sizeof nm, "| freezer C%u |", (unsigned)(3 * band + q));
      r.txt(colx[q], nm, "");
    }
    { // dock line for the name rows (y3: P0 / y7: P4)
      const uintlen_t p = dock_p[4 * band + 0];
      std::string dl =
          pallet_name[p] + (cell_of[p] == uintlen_t(-1)
                                ? " @ dock"
                                : " @ C" + std::to_string(cell_of[p]));
      r.txt(56, dl, group_color(frame_group[f][p]));
    }
    r.fin(out); // name row (y3 / y7)
    for (uintlen_t q = 0; q < 3; ++q) {
      const uintlen_t c = 3 * band + q;
      const std::string cell_line = "| " + pad_to(occ[c], 10) + " |";
      const char *oc = "\x1b[90m"; // empty cells are grey
      for (uintlen_t p = 0; p < P_count; ++p)
        if (cell_of[p] == c) { // all cellmates share a group by design
          oc = group_color(frame_group[f][p]);
          break;
        }
      r.txt(colx[q], cell_line, oc);
    }
    { // dock line for the occupant rows (y4: P1 / y8: the legend)
      if (band == 0) {
        const uintlen_t p = dock_p[1];
        std::string dl =
            pallet_name[p] + (cell_of[p] == uintlen_t(-1)
                                  ? " @ dock"
                                  : " @ C" + std::to_string(cell_of[p]));
        r.txt(56, dl, group_color(frame_group[f][p]));
      } else {
        r.txt(56, "colors = may-alias", "\x1b[90m");
      }
    }
    r.fin(out); // occupant row (y4 / y8)
    for (uintlen_t q = 0; q < 3; ++q)
      r.txt(colx[q], "+------------+", "");
    if (band == 0) { // y5: P2's dock line rides band 0's closing border
      const uintlen_t p = dock_p[2];
      std::string dl =
          pallet_name[p] + (cell_of[p] == uintlen_t(-1)
                                ? " @ dock"
                                : " @ C" + std::to_string(cell_of[p]));
      r.txt(56, dl, group_color(frame_group[f][p]));
    }
    r.fin(out); // border row (y5 / y9)
  }
  // y10: the log header
  if (f == 7)
    r.txt(0, "the whole week is replayed; the audit answers:", "");
  else
    r.txt(0,
          std::string("the week's move log (") +
              std::to_string((unsigned long long)k) + "/11 replayed):",
          "");
  r.fin(out);
  // y11..y21: per-frame content (log replay, or the final verdict table)
  if (f < 7) {
    static const char *const day[N_MOVES] = {"Mon", "Mon", "Tue", "Tue",
                                             "Wed", "Wed", "Thu", "Thu",
                                             "Fri", "Fri", "Sat"};
    static const char *const tags[N_MOVES] = {
        "",
        "",
        "MAY-ALIAS: P1~P2 shared C2",
        "",
        "",
        "SWAP 1/2: P0~P4 shared C5",
        "SWAP 2/2: P0~P4 shared C4",
        "",
        "CHAIN: P2~P3 shared C3",
        "SWEEP: phi(P3,P2) agree -> group id",
        "pristine cell; group unchanged"};
    for (uintlen_t i = 0; i < N_MOVES; ++i) {
      char lhs[48];
      std::snprintf(lhs, sizeof lhs, "%2u. %s  %s", (unsigned)(i + 1), day[i],
                    pallet_name[move_pallet[i]]);
      char rhs[16];
      std::snprintf(rhs, sizeof rhs, "-> C%u", (unsigned)move_cell[i]);
      const bool done = i < k;
      const char *mc =
          done ? group_color(frame_group[f][move_pallet[i]]) : "\x1b[90m";
      r.txt(1, lhs, mc);
      r.txt(24, rhs, mc);
      r.txt(31, tags[i], done ? mc : "\x1b[90m");
      r.fin(out);
    }
  } else {
    // the final audit: all 10 verdicts + the fixpoint evidence
    r.txt(0, "FINAL AUDIT -- all 10 unordered pallet pairs, week end:", "");
    r.fin(out);
    const uintlen_t pa[10] = {0, 0, 0, 0, 1, 1, 1, 2, 2, 3};
    const uintlen_t pb[10] = {1, 2, 3, 4, 2, 3, 4, 3, 4, 4};
    for (uintlen_t q = 0; q < 5; ++q) {
      char l0[24], l1[24];
      std::snprintf(l0, sizeof l0, "P%u~P%u: %s", (unsigned)pa[q],
                    (unsigned)pb[q], pin_may[pa[q]][pb[q]] ? "MAY" : "NO ");
      std::snprintf(l1, sizeof l1, "P%u~P%u: %s", (unsigned)pa[q + 5],
                    (unsigned)pb[q + 5],
                    pin_may[pa[q + 5]][pb[q + 5]] ? "MAY" : "NO ");
      r.txt(2, l0, pin_may[pa[q]][pb[q]] ? "\x1b[93m" : "\x1b[92m");
      r.txt(30, l1, pin_may[pa[q + 5]][pb[q + 5]] ? "\x1b[93m" : "\x1b[92m");
      r.fin(out);
    }
    r.txt(0, "group labels single[] = [4,3,3,3,4]; re-run changes nothing.",
          "");
    r.fin(out);
    r.txt(0, "chain: P1~P2 at C2, then P2~P3 at C3 -> transitive P1~P3.", "");
    r.fin(out);
    r.txt(0, "swap: P0<->P4 across C5/C4 -> ONE group, not swapped labels.",
          "");
    r.fin(out);
    r.txt(0, "phi at move 10: priors P3,P2 agreed (id 3) -> P1 confirmed.", "");
    r.fin(out);
    r.txt(0, "provably never meet: P3 x P4 (and every cross-group pair).", "");
    r.fin(out);
  }
  // y22: group status line
  const char *const gstat[8] = {
      "alias groups so far: none -- five pristine pallets at the dock.",
      "alias groups so far: none -- no cell has been shared yet.",
      "alias groups: {P1,P2} (cod, ice) -- NEW at move 3.",
      "alias groups: {P1,P2} (cod, ice).",
      "alias groups: {P1,P2} + {P0,P4} -- the swap merged broccoli+peas.",
      "alias groups: {P1,P2,P3} + {P0,P4} -- chain complete.",
      "alias groups: {P1,P2,P3} + {P0,P4} -- fixpoint stable.",
      "may-alias: {(0,4),(1,2),(1,3),(2,3)}  definitely-not: other 6."};
  r.txt(0, gstat[f], "");
  r.fin(out);
  // y23: footer / PASS badge
  r.txt(0,
        f == 7 ? "[PASS] every hand-derived pin verified -- coldsnap holds"
               : "audit in progress...",
        f == 7 ? "\x1b[92m" : "\x1b[90m");
  r.txt(66, tag, "");
  r.fin(out);
}
} // namespace coldsnap_demo
using coldsnap_demo::run_coldsnap;
using coldsnap_demo::tui_coldsnap_frame;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_coldsnap(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_coldsnap();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_COLDSNAP_FILE_
