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
// -----------------------------------------------------------------------------
// usage_opt_abstract.hpp -- first-time-user UX harness for the six opt
// "abstract interpretation family" headers:
//   mjz_lib/graph/opt/interval.hpp   (the iv_t interval lattice)
//   mjz_lib/graph/opt/ai.hpp          (solve_forward / edge_state_at driver)
//   mjz_lib/graph/opt/ipa.hpp        (calculate_live_params / census)
//   mjz_lib/graph/opt/equi.hpp        (refine_by_keys)
//   mjz_lib/graph/opt/constraints.hpp (difference constraint solver)
//   mjz_lib/graph/opt/divcert.hpp     (division magic certificates)
//
// Written only from reading the headers (no tests / docs). Every check is a
// hand-computed expectation on a tiny input. Everything is inline so the
// header may be included from several TUs.
// -----------------------------------------------------------------------------
#ifndef MJZ_UX_OPT_ABSTRACT_FILE_
#define MJZ_UX_OPT_ABSTRACT_FILE_

// first-time-user include guesses: the six faces themselves (true relative
// paths from THIS file); everything else arrives through their own chains.
#include "../../../opt/ai.hpp"
#include "../../../opt/constraints.hpp"
#include "../../../opt/divcert.hpp"
#include "../../../opt/equi.hpp"
#include "../../../opt/interval.hpp"
#include "../../../opt/ipa.hpp"

namespace ux_opt_abstract_ns {

using namespace mjz::graph_ns::opt_ns;
using iv_t = mjz::graph_ns::opt_ns::iv_t;
using U = mjz::uintlen_t;
using Vt = mjz::version_t;
inline constexpr Vt uv{};

static constexpr int64_t I64_MIN = std::numeric_limits<int64_t>::min();
static constexpr int64_t I64_MAX = std::numeric_limits<int64_t>::max();

// the check bookkeeper: one printf per check, PASS/FAIL
struct chk_t {
  unsigned p{0}, f{0};
  void operator()(bool ok, const char *what) noexcept {
    if (ok) {
      ++p;
      std::printf("[PASS] check %u: %s\n", p + f, what);
    } else {
      ++f;
      std::printf("[FAIL] check %u: %s\n", p + f, what);
    }
  }
};

// ============================ interval.hpp =================================
inline void face_interval(chk_t &c) {
  const iv_t botv{0, 0, true};

  // -- default construction: the TOP lattice shape
  const iv_t top{};
  c(top.lo == I64_MIN && top.hi == I64_MAX && !top.bot,
    "interval: default iv_t is TOP [INT64_MIN,INT64_MAX], bot=false");

  // -- iv_equal
  c(iv_equal(iv_t{5, 5, false}, iv_t{5, 5, false}),
    "interval: iv_equal on identical singletons");
  c(!iv_equal(iv_t{1, 2, false}, iv_t{1, 3, false}),
    "interval: iv_equal sees a hi difference");
  c(!iv_equal(iv_t{1, 2, false}, iv_t{1, 2, true}),
    "interval: iv_equal distinguishes bot");
  c(iv_equal(botv, iv_t{0, 0, true}), "interval: iv_equal on two bots");

  // -- iv_join: the hull
  const iv_t j = iv_join(iv_t{2, 5, false}, iv_t{10, 20, false});
  c(j.lo == 2 && j.hi == 20 && !j.bot,
    "interval: iv_join hull [2,5]+[10,20] = [2,20]");
  c(iv_join(botv, iv_t{3, 4, false}).lo == 3 &&
        !iv_join(botv, iv_t{3, 4, false}).bot,
    "interval: iv_join(bot,x) = x");
  c(iv_join(iv_t{3, 4, false}, botv).hi == 4, "interval: iv_join(x,bot) = x");
  c(iv_join(botv, botv).bot, "interval: iv_join(bot,bot) = bot");
  c(iv_join(iv_t{5, 5, false}, iv_t{5, 5, false}).lo == 5 &&
        iv_join(iv_t{5, 5, false}, iv_t{5, 5, false}).hi == 5,
    "interval: iv_join of identical singletons stays the singleton");

  // -- iv_narrow: the narrowing meet (in place on old)
  iv_t o1{0, 100, false};
  iv_narrow(o1, iv_t{50, 150, false});
  c(o1.lo == 50 && o1.hi == 100 && !o1.bot,
    "interval: iv_narrow [0,100]x[50,150] -> [50,100]");

  iv_t o2{0, 10, false};
  iv_narrow(o2, iv_t{20, 30, false});
  c(o2.lo == 0 && o2.hi == 10,
    "interval: iv_narrow keeps old on empty intersection [0,10]x[20,30]");

  iv_t o3{0, 10, false};
  iv_narrow(o3, botv);
  c(o3.lo == 0 && o3.hi == 10 && !o3.bot,
    "interval: iv_narrow skips when the narrowing operand is bot");

  iv_t o4{0, 0, true};
  iv_narrow(o4, iv_t{5, 5, false});
  c(o4.bot, "interval: iv_narrow leaves an old bot untouched");

  iv_t o5{0, 100, false};
  iv_narrow(o5, iv_t{0, 100, false});
  c(o5.lo == 0 && o5.hi == 100,
    "interval: iv_narrow with equal operand is idempotent");

  // -- the trap-safety predicates
  c(iv_excludes_zero(iv_t{-5, -2, false}),
    "interval: iv_excludes_zero [-5,-2] true");
  c(!iv_excludes_zero(iv_t{-2, 3, false}),
    "interval: iv_excludes_zero [-2,3] straddling 0 false");
  c(iv_excludes_zero(iv_t{1, 4, false}),
    "interval: iv_excludes_zero [1,4] true");
  c(iv_excludes_zero(botv), "interval: iv_excludes_zero bot true");
  c(iv_excludes_minus1(iv_t{-5, -2, false}),
    "interval: iv_excludes_minus1 [-5,-2] true");
  c(!iv_excludes_minus1(iv_t{-2, 0, false}),
    "interval: iv_excludes_minus1 [-2,0] contains -1 false");
  c(iv_excludes_minus1(iv_t{0, 5, false}),
    "interval: iv_excludes_minus1 [0,5] true");
  c(!iv_excludes_min(iv_t{I64_MIN, 5, false}),
    "interval: iv_excludes_min [MIN,5] false");
  c(iv_excludes_min(iv_t{I64_MIN + 1, 5, false}),
    "interval: iv_excludes_min [MIN+1,5] true");
  c(iv_excludes_min(botv), "interval: iv_excludes_min bot true");
}

// ================================ ai.hpp ===================================
// the callback bundle the driver contract demands (interval.hpp comment):
// entry_top(st) / refine_edge(p,b,st) / phi_join(b,st,exits,nv) /
// transfer(b,st).
struct ai_cb_t {
  // entry block: variable x := [1,3]
  void entry_top(std::vector<iv_t> &st) const { st[0] = iv_t{1, 3, false}; }
  // the facts the edges carry out of block 0: then-branch x<=2, else x>=2
  void refine_edge(U p, U b, std::vector<iv_t> &edge) const {
    if (p == 0 && b == 1)
      edge[0] = iv_t{edge[0].lo, 2, false}; // x <= 2
    else if (p == 0 && b == 2)
      edge[0] = iv_t{2, edge[0].hi, false}; // x >= 2
  }
  // no phi rule in this CFG: the hull join already carried the state
  void phi_join(U, std::vector<iv_t> &, const iv_t *, U) const {}
  // the block bodies: block 1 does x:=x+1, block 2 does x:=x*2
  void transfer(U b, std::vector<iv_t> &st) const {
    if (b == 1)
      st[0] = iv_t{st[0].lo + 1, st[0].hi + 1, false};
    else if (b == 2)
      st[0] = iv_t{st[0].lo * 2, st[0].hi * 2, false};
  }
};

inline void face_ai(chk_t &c) {
  // ---- a 4-block branchy CFG, hand-solvable, no widening points:
  //   0 (entry, x=[1,3]) --> 1 (x<=2, x:=x+1) --> 3
  //                     \-> 2 (x>=2, x:=x*2) --> 3 (phi)
  const std::vector<std::vector<U>> preds{{}, {0}, {0}, {1, 2}};
  const std::vector<char> widen{0, 0, 0, 0};
  const ai_cb_t cb{};
  const auto R = solve_forward(4, 1, preds, widen, 0, 16, 16, 4, cb);

  c(R.converged, "ai: solve_forward reports converged on the branchy CFG");
  c(R.entry.size() == 4 && R.exit_.size() == 4,
    "ai: result tables are nb*nv sized (4x1)");
  c(iv_equal(R.exit_[0], iv_t{1, 3, false}),
    "ai: exit of entry block is [1,3] (transfer no-op)");
  c(iv_equal(R.entry[1], iv_t{1, 2, false}),
    "ai: entry of block1 refined by the then-branch fact x<=2 -> [1,2]");
  c(iv_equal(R.exit_[1], iv_t{2, 3, false}),
    "ai: exit of block1 after x:=x+1 -> [2,3]");
  c(iv_equal(R.entry[2], iv_t{2, 3, false}),
    "ai: entry of block2 refined by the else-branch fact x>=2 -> [2,3]");
  c(iv_equal(R.exit_[2], iv_t{4, 6, false}),
    "ai: exit of block2 after x:=x*2 -> [4,6]");
  c(iv_equal(R.entry[3], iv_t{2, 6, false}),
    "ai: phi entry of block3 is the hull [2,3]+[4,6] = [2,6]");
  c(iv_equal(R.exit_[3], iv_t{2, 6, false}), "ai: exit of block3 unchanged");

  // ---- the B4 edge-state query face over the same fixpoint
  const auto e01 = edge_state_at<uv>(R, 1, 0, 1, cb);
  c(e01.size() == 1 && iv_equal(e01[0], iv_t{1, 2, false}),
    "ai: edge_state_at(0->1) = exit[0] refined by the branch fact [1,2]");
  const auto junk = edge_state_at<uv>(R, 1, 99, 0, cb);
  c(junk.size() == 1 && junk[0].lo == I64_MIN && junk[0].hi == I64_MAX &&
        !junk[0].bot,
    "ai: edge_state_at with junk pred p returns default TOP row, bot=false");

  // ---- degenerate: nb=0 -> empty tables, not converged
  const auto R0 = solve_forward(0, 1, preds, widen, 0, 16, 16, 4, cb);
  c(R0.entry.empty() && R0.exit_.empty() && !R0.converged,
    "ai: solve_forward(nb=0) returns empty tables, converged=false");
}

// the loop CFG: 0 (entry, x=[0,0]) -> 1 (x:=x+1) -> 1 (self loop); block 1
// is the widening point.
struct ai_loop_cb_t {
  void entry_top(std::vector<iv_t> &st) const { st[0] = iv_t{0, 0, false}; }
  void refine_edge(U, U, std::vector<iv_t> &) const {}
  void phi_join(U, std::vector<iv_t> &, const iv_t *, U) const {}
  void transfer(U b, std::vector<iv_t> &st) const {
    if (b == 1) { // x := x+1 saturating
      const int64_t lo = st[0].lo + 1;
      const int64_t hi = st[0].hi == I64_MAX ? I64_MAX : st[0].hi + 1;
      st[0] = iv_t{lo, hi, false};
    }
  }
};

inline void face_ai_widening(chk_t &c) {
  const std::vector<std::vector<U>> preds{{}, {0, 1}};
  const std::vector<char> widen{0, 1}; // block 1 is the widening point
  const ai_loop_cb_t cb{};

  // plain_cap=1 -> widening from round 2; the loop state must open to TOP
  // above and converge.
  const auto R = solve_forward(2, 1, preds, widen, 0, 1, 8, 2, cb);
  c(R.converged, "ai: widening run on the loop CFG converges");
  c(R.entry.size() == 2 && R.entry[1].lo == 0 && R.entry[1].hi == I64_MAX,
    "ai: widened loop-header entry is [0,INT64_MAX] (upper side to TOP)");
  c(iv_equal(R.exit_[1], iv_t{1, I64_MAX, false}),
    "ai: loop-header exit after x:=x+1 (saturating) is [1,INT64_MAX]");
  c(iv_equal(R.entry[0], iv_t{0, 0, false}) &&
        iv_equal(R.exit_[0], iv_t{0, 0, false}),
    "ai: entry block stays the exact [0,0] singleton");

  // give-up budget: widen_cap=0 -> the driver gives up, converged=false
  const auto R2 = solve_forward(2, 1, preds, widen, 0, 1, 0, 2, cb);
  c(!R2.converged && R2.exit_.size() == 2,
    "ai: exhausted patience (widen_cap=0) reports converged=false");
}

// ================================ ipa.hpp ==================================
inline void face_ipa_live(chk_t &c) {
  // 3 fns: f0(p0->f1.q0, p1->f1.q1), f1(q0->f2.q0), f2 (leaf, no forwarding)
  const std::vector<std::vector<std::vector<soft_edge_t>>> softs{
      {{{1, 0}}, {{1, 1}}}, {{{2, 0}}, {}}, {{}}};

  // scenario A: nothing observed -> every param is dead
  {
    const std::vector<char> elig{1, 1, 1};
    std::vector<std::vector<char>> alive{{0, 0}, {0, 0}, {0}};
    calculate_live_params(elig, softs, alive);
    c(alive[0] == std::vector<char>{0, 0} &&
          alive[1] == std::vector<char>{0, 0} &&
          alive[2] == std::vector<char>{0},
      "ipa: all-dead chain stays dead (least fixpoint)");
  }
  // scenario B: f2's q0 is a hard root -> aliveness flows back to f0.p0 only
  {
    const std::vector<char> elig{1, 1, 1};
    std::vector<std::vector<char>> alive{{0, 0}, {0, 0}, {1}};
    calculate_live_params(elig, softs, alive);
    c(alive[0] == std::vector<char>{1, 0} &&
          alive[1] == std::vector<char>{1, 0} &&
          alive[2] == std::vector<char>{1},
      "ipa: hard root at f2.q0 propagates back f0.p0->f1.q0->f2.q0");
  }
  // scenario C: non-candidate callee is hard alive
  {
    const std::vector<char> elig{1, 1, 0}; // f2 not eligible
    const std::vector<std::vector<std::vector<soft_edge_t>>> s2{
        {{{2, 0}}, {{1, 1}}}, {{}, {}}, {{}}};
    std::vector<std::vector<char>> alive{{0, 0}, {0, 0}, {0}};
    calculate_live_params(elig, s2, alive);
    c(alive[0] == std::vector<char>{1, 0} &&
          alive[1] == std::vector<char>{0, 0},
      "ipa: soft edge into a non-candidate callee is hard alive (f0.p0)");
  }
  // scenario D: junk callee id (h out of the window) tolerated as alive
  {
    const std::vector<char> elig{1, 1};
    const std::vector<std::vector<std::vector<soft_edge_t>>> s3{
        {{{1, 0}}, {{99, 0}}}, {{}, {}}};
    std::vector<std::vector<char>> alive{{0, 0}, {0, 0}};
    calculate_live_params(elig, s3, alive);
    c(alive[0] == std::vector<char>{0, 1} &&
          alive[1] == std::vector<char>{0, 0},
      "ipa: junk soft-edge target (h=99) is treated non-candidate -> alive");
  }
  // scenario E: degenerate empty program
  {
    const std::vector<char> elig{};
    const std::vector<std::vector<std::vector<soft_edge_t>>> s0{};
    std::vector<std::vector<char>> alive{};
    calculate_live_params(elig, s0, alive);
    c(alive.empty(), "ipa: empty program is a no-op");
  }
  // scenario F: no soft edges at all -> seeds untouched
  {
    const std::vector<char> elig{1, 1};
    const std::vector<std::vector<std::vector<soft_edge_t>>> s4{{{}, {}},
                                                                {{}, {}}};
    std::vector<std::vector<char>> alive{{1, 0}, {0, 1}};
    calculate_live_params(elig, s4, alive);
    c(alive[0] == std::vector<char>{1, 0} &&
          alive[1] == std::vector<char>{0, 1},
      "ipa: no soft edges -> hard roots pass through unchanged");
  }
}

inline void face_ipa_census(chk_t &c) {
  // sites (caller, site, callee): (0,0,1) (0,1,1) (1,0,2) (2,0,1)
  const std::vector<std::array<U, 3>> rows{
      {{0, 0, 1}}, {{0, 1, 1}}, {{1, 0, 2}}, {{2, 0, 1}}};
  const auto C = calculate_call_site_census<uv>(rows, 3);

  c(C.sites.size() == 4 && C.sites[0][0] == 0 && C.sites[0][1] == 0 &&
        C.sites[0][2] == 1,
    "ipa: census keeps the site rows in (caller,site) order");
  c(C.sites[3][0] == 2 && C.sites[3][1] == 0 && C.sites[3][2] == 1,
    "ipa: census site list carries the last row verbatim");

  auto srows = C.sites_of.range();
  const std::vector<U> s_of_1{srows[1].begin(), srows[1].end()};
  c(s_of_1 == std::vector<U>{0, 1, 3},
    "ipa: sites_of row of callee 1 = site indices {0,1,3} in census order");
  const std::vector<U> s_of_2{srows[2].begin(), srows[2].end()};
  c(s_of_2 == std::vector<U>{2},
    "ipa: sites_of row of callee 2 = site index {2}");
  c(C.sites[s_of_1[0]][0] == 0 && C.sites[s_of_1[2]][0] == 2,
    "ipa: sites_of indices point back into the site list");

  auto crows = C.callers_of.range();
  const std::vector<U> c_of_1{crows[1].begin(), crows[1].end()};
  const std::vector<U> c_of_2{crows[2].begin(), crows[2].end()};
  const std::vector<U> c_of_0{crows[0].begin(), crows[0].end()};
  c(c_of_1 == std::vector<U>{0, 2} && c_of_2 == std::vector<U>{1} &&
        c_of_0.empty(),
    "ipa: callers_of rows are the deduped ascending caller sets");

  // degenerate: no sites at all
  const std::vector<std::array<U, 3>> none{};
  const auto C0 = calculate_call_site_census<uv>(none, 2);
  c(C0.sites.empty() && C0.sites_of.node_count() == 2 &&
        C0.callers_of.node_count() == 2,
    "ipa: census of an empty program keeps empty rows per callee");

  // junk tolerance: an out-of-window callee id is kept in `sites` but
  // grouped nowhere
  const std::vector<std::array<U, 3>> junk{{{0, 0, 5}}};
  const auto C1 = calculate_call_site_census<uv>(junk, 2);
  c(C1.sites.size() == 1 && C1.sites_of.node_count() == 2 &&
        C1.sites_of.edge_count() == 0,
    "ipa: census tolerates a junk callee id (ungrouped, no callers)");
}

// ================================ equi.hpp =================================
inline void face_equi(chk_t &c) {
  // scenario A: 5 candidates, keys 10,20,10,20,30
  const std::vector<uint64_t> kv{10, 20, 10, 20, 30};
  const std::span<const uint64_t> keys{kv};
  const std::vector<char> all{1, 1, 1, 1, 1};
  std::vector<U> rep{0, 1, 2, 3, 4};
  const bool ch1 = refine_by_keys<uv>(keys, all, rep);
  c(ch1 && rep == std::vector<U>{0, 1, 0, 1, 4},
    "equi: round 1 groups by key, head = lowest id in the run");
  const bool ch2 = refine_by_keys<uv>(keys, all, rep);
  c(!ch2 && rep == std::vector<U>{0, 1, 0, 1, 4},
    "equi: round 2 is the fixpoint (changed=false, map stable)");

  // scenario B: id 2 retired from the candidate set keeps its own class
  const std::vector<char> part{1, 1, 0, 1, 1};
  std::vector<U> rep2{0, 1, 2, 3, 4};
  const bool ch3 = refine_by_keys<uv>(keys, part, rep2);
  c(ch3 && rep2 == std::vector<U>{0, 1, 2, 1, 4},
    "equi: a non-candidate with an equal key keeps its own class");

  // scenario C: degenerate empty
  std::vector<U> rep0{};
  const std::span<const uint64_t> keys0{};
  const std::vector<char> none{};
  const bool ch0 = refine_by_keys<uv>(keys0, none, rep0);
  c(!ch0 && rep0.empty(), "equi: empty refinement round is a no-op");

  // scenario D: no candidates at all
  std::vector<U> rep3{0, 1, 2};
  const std::vector<uint64_t> kv3{7, 7, 7};
  const std::span<const uint64_t> keys3{kv3};
  const std::vector<char> nope{0, 0, 0};
  const bool ch4 = refine_by_keys<uv>(keys3, nope, rep3);
  c(!ch4 && rep3 == std::vector<U>{0, 1, 2},
    "equi: all-retired candidate set leaves the identity map");
}

// ============================= constraints.hpp =============================
inline void face_constraints(chk_t &c) {
  // the infinity constant is max/4 (hand-checkable for both widths)
  c(constraint_inf<uv, int64_t>() == I64_MAX / 4,
    "constraints: constraint_inf<int64_t> = INT64_MAX/4");
  c(constraint_inf<uv, int32_t>() ==
        int64_t(std::numeric_limits<int32_t>::max() / 4),
    "constraints: constraint_inf<int32_t> = INT32_MAX/4");

  // feasible DAG: x1<=x0-5, x2<=x0-10, x2<=x1-3, all xi<=0 (virtual root)
  // greatest solution: x=[0,-5,-10]
  {
    const std::vector<std::vector<U>> rows{{1, 2}, {2}, {}};
    const auto F = mjz::graph_ns::make_basic_forest<uv>(rows);
    // edge order: (0->1, 0->2, 1->2) = indices 0,1,2
    const std::vector<int64_t> w{-5, -10, -3};
    const auto wcb = [&w](U i) noexcept -> int64_t { return w[i]; };
    auto res = calculate_difference_constraint_bounds<uv, int64_t>(F, wcb);
    c(res.first == std::vector<int64_t>{0, -5, -10} && res.second.empty(),
      "constraints: DAG greatest solution [0,-5,-10], empty witness");

    // the checked convenience face with the witness pointer
    std::vector<U> wit{};
    auto b2 = calculate_difference_constraint_bounds_checked<uv, int64_t>(
        F, wcb, &wit);
    c(b2 == std::vector<int64_t>{0, -5, -10} && wit.empty(),
      "constraints: checked face agrees, feasible -> empty cycle witness");

    // default (nullptr) witness pointer still works
    auto b3 =
        calculate_difference_constraint_bounds_checked<uv, int64_t>(F, wcb);
    c(b3 == std::vector<int64_t>{0, -5, -10},
      "constraints: checked face default witness out-param is optional");
  }
  // infeasible 2-cycle: x1<=x0-1 and x0<=x1-1
  {
    const std::vector<std::vector<U>> rows{{1}, {0}};
    const auto F = mjz::graph_ns::make_basic_forest<uv>(rows);
    const std::vector<int64_t> w{-1, -1};
    const auto wcb = [&w](U i) noexcept -> int64_t { return w[i]; };
    auto res = calculate_difference_constraint_bounds<uv, int64_t>(F, wcb);
    const auto &wit = res.second;
    const bool walk_ok =
        wit.size() == 2 && wit[0] != wit[1] && wit[0] < 2 && wit[1] < 2;
    c(walk_ok, "constraints: negative 2-cycle yields a 2-node witness walk");
  }
  // infeasible self-loop: x0 <= x0 - 1
  {
    const std::vector<std::vector<U>> rows{{0}};
    const auto F = mjz::graph_ns::make_basic_forest<uv>(rows);
    const std::vector<int64_t> w{-1};
    const auto wcb = [&w](U i) noexcept -> int64_t { return w[i]; };
    auto res = calculate_difference_constraint_bounds<uv, int64_t>(F, wcb);
    c(res.second.size() == 1 && res.second[0] == 0,
      "constraints: negative self-loop yields a 1-node witness");
  }
  // degenerate: empty variable set
  {
    const std::vector<std::vector<U>> rows{};
    const auto F = mjz::graph_ns::make_basic_forest<uv>(rows);
    const std::vector<int64_t> w{};
    const auto wcb = [&w](U) noexcept -> int64_t { return 0; };
    auto res = calculate_difference_constraint_bounds<uv, int64_t>(F, wcb);
    c(res.first.empty() && res.second.empty(),
      "constraints: empty forest -> empty bounds, empty witness");
  }
  // degenerate: singleton variable, no constraints -> x0 = 0
  {
    const std::vector<std::vector<U>> rows{{}};
    const auto F = mjz::graph_ns::make_basic_forest<uv>(rows);
    const std::vector<int64_t> w{};
    const auto wcb = [&w](U) noexcept -> int64_t { return 0; };
    auto res = calculate_difference_constraint_bounds<uv, int64_t>(F, wcb);
    c(res.first == std::vector<int64_t>{0} && res.second.empty(),
      "constraints: singleton system (only the root bound) -> [0]");
  }
}

// =============================== divcert.hpp ================================
// floor(n * m / 2^s) == floor(n / D) spot-checked with native 128-bit math
inline bool div_semantic(uint64_t m, uint32_t s, uint64_t D, uint64_t n) {
  const unsigned __int128 prod = (unsigned __int128)n * m;
  const uint64_t q = uint64_t(prod >> s);
  return q == n / D;
}

inline void face_divcert(chk_t &c) {
  const uint64_t m3 = 0xAAAAAAAAAAAAAAABull; // ceil(2^65/3)
  const uint64_t m5 = 0x6666666666666667ull; // ceil(2^65/5)
  const uint64_t m4 = 0x4000000000000000ull; // 2^62

  c(check_exactness<uv>(m3, 65, 3),
    "divcert: exactness of (m=0xAAAA..AB, s=65, D=3): eps=1, M'*eps<m");
  c(check_exactness<uv>(m5, 65, 5),
    "divcert: exactness of (m=0x6666..67, s=65, D=5): eps=3, M'*3<m");
  c(check_exactness<uv>(m4, 64, 4),
    "divcert: exactness of (m=2^62, s=64, D=4): eps=0 exact");
  c(!check_exactness<uv>(m3 - 1, 65, 3),
    "divcert: under-shooting reciprocal (m=floor(2^65/3)) rejected");
  c(!check_exactness<uv>(m3, 128, 3), "divcert: s=128 rejected");
  c(!check_exactness<uv>(m3, 65, 0), "divcert: D=0 rejected");

  c(check_candidate<uv>(m3, 65, 3), "divcert: candidate gate accepts D=3 pair");
  c(check_candidate<uv>(m5, 65, 5), "divcert: candidate gate accepts D=5 pair");
  c(!check_candidate<uv>(0, 65, 3), "divcert: candidate gate rejects m=0");
  c(!check_candidate<uv>(m3, 63, 3), "divcert: candidate gate rejects s<64");
  c(!check_candidate<uv>(m3, 128, 3), "divcert: candidate gate rejects s>127");
  c(!check_candidate<uv>(0, 65, 0), "divcert: candidate gate rejects D=0");

  // semantics on hand-picked dividends (incl. the 2^63-1 window edge)
  const uint64_t ns[]{0, 1, 2, 3, 4, 5, 7, 100, 9223372036854775807ull};
  bool all3 = true, all5 = true, all4 = true;
  for (const uint64_t n : ns) {
    all3 &= div_semantic(m3, 65, 3, n);
    all5 &= div_semantic(m5, 65, 5, n);
    all4 &= div_semantic(m4, 64, 4, n);
  }
  c(all3, "divcert: floor(n*m>>s)==n/3 on 9 dividends incl 2^63-1");
  c(all5, "divcert: floor(n*m>>s)==n/5 on 9 dividends incl 2^63-1");
  c(all4, "divcert: floor(n*m>>s)==n/4 on 9 dividends incl 2^63-1");
}

// ================================ the entry ================================
} // namespace ux_opt_abstract_ns

// the single entry point (global scope: called unqualified from main()).
inline int ux_opt_abstract() {
  ux_opt_abstract_ns::chk_t c{};
  ux_opt_abstract_ns::face_interval(c);
  ux_opt_abstract_ns::face_ai(c);
  ux_opt_abstract_ns::face_ai_widening(c);
  ux_opt_abstract_ns::face_ipa_live(c);
  ux_opt_abstract_ns::face_ipa_census(c);
  ux_opt_abstract_ns::face_equi(c);
  ux_opt_abstract_ns::face_constraints(c);
  ux_opt_abstract_ns::face_divcert(c);
  std::printf("ux_opt_abstract: %u/%u checks passed, %u failed\n", c.p,
              c.p + c.f, c.f);
  return int(c.f);
}

#endif // MJZ_UX_OPT_ABSTRACT_FILE_
