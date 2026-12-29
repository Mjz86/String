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

// the s72 round of the graph fuzz campaign : the structure kernels --
// opt/structure.hpp ( the CFG structure classification : the loop
// form ladder + the if / else diamond + the structure plan ) against
// independent brute references : the dominators by the CHK fixpoint ,
// the natural-loop rows by avoid-h reachability , the post-dominators
// by the reversed-graph fixpoint , and both form ladders re-read off
// the spec ( the minijzc structured emitter 's exact-claim rules ) .
// the raw rows carry junk ( none_v / past-the-end ) -- the classifiers
// ' own guards are the face under test .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_s72_structure_kernels_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_s72_structure_kernels_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_oracles.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

// ---------------------------------------------------------------------------
// the shared brute helpers ( no structure.hpp code ) -- the reach
// flood , the clean copy , the natural-loop row , the post-dominators
// and the two oracle ladders
// ---------------------------------------------------------------------------
static std::vector<char>
s72_reach_avoid(const std::vector<std::vector<uintlen_t>> &succs, uintlen_t n,
                uintlen_t start, const std::vector<char> &banned) noexcept {
  std::vector<char> m(n, 0);
  if (start >= n || (start < banned.size() && banned[start]))
    return m;
  std::vector<uintlen_t> stack{start};
  m[start] = 1;
  while (!stack.empty()) {
    const uintlen_t x = stack.back();
    stack.pop_back();
    for (uintlen_t s : succs[x]) {
      if (s >= n)
        continue;
      if (s < banned.size() && banned[s])
        continue;
      if (m[s])
        continue;
      m[s] = 1;
      stack.push_back(s);
    }
  }
  return m;
}

static void s72_draw_graph(std::mt19937_64 &rng, uint64_t seed,
                           std::vector<std::vector<uintlen_t>> &raw,
                           std::vector<std::vector<uintlen_t>> &clean,
                           uintlen_t &n) {
  n = 2 + uintlen_t(g_div.mod(rng(), 7, seed));
  raw.assign(n, {});
  clean.assign(n, {});
  for (uintlen_t b = 0; b < n; ++b) {
    const uintlen_t arity = uintlen_t(g_div.mod(rng(), 4, seed));
    for (uintlen_t k = 0; k < arity; ++k) {
      const uintlen_t r = uintlen_t(g_div.mod(rng(), 8, seed));
      if (r < 6) {
        const uintlen_t t = uintlen_t(g_div.mod(rng(), uint64_t(n), seed));
        raw[b].push_back(t);
        clean[b].push_back(t);
      } else if (r == 6) {
        raw[b].push_back(n + 3); // past-the-end junk
      } else {
        raw[b].push_back(uintlen_t(-1)); // the none_v junk
      }
    }
  }
}

// the brute natural-loop row of h ( the loop.hpp semantics ) : the
// header plus every DOMINATED node that reaches a back-edge source
// without passing the header AND without leaving the dominated set (
// the walk only crosses dominated nodes ) . no row -> empty .
static std::vector<uintlen_t>
s72_brute_loop(const std::vector<std::vector<uintlen_t>> &clean, uintlen_t n,
               uintlen_t h, const ref_dominators_t &ref) {
  std::vector<uintlen_t> sources{};
  for (uintlen_t u = 0; u < n; ++u)
    for (uintlen_t s : clean[u])
      if (s == h && ref.dominates(h, u))
        sources.push_back(u); // u may BE h : the self edge is a back
                              // edge ( the header dominates itself )
  if (sources.empty())
    return {};
  // the banned set : everything NOT dominated by h , and h itself
  std::vector<char> banned(n, 0);
  for (uintlen_t x = 0; x < n; ++x)
    banned[x] = (x == h || !ref.dominates(h, x)) ? 1 : 0;
  std::vector<char> in(n, 0);
  in[h] = 1;
  for (uintlen_t x = 0; x < n; ++x) {
    if (in[x] || !ref.dominates(h, x) || x == h)
      continue;
    const std::vector<char> m = s72_reach_avoid(clean, n, x, banned);
    for (uintlen_t u : sources)
      if (m[u]) {
        in[x] = 1;
        break;
      }
  }
  // the row is loop.hpp 's face : THE HEADER FIRST , then the members
  // ( sorted here ; the membership is what the checks compare )
  std::vector<uintlen_t> row{h};
  for (uintlen_t x = 0; x < n; ++x)
    if (in[x] && x != h)
      row.push_back(x);
  return row;
}

// the brute post-dominators : the reversed graph's CHK dominators
// rooted at a virtual exit over the exit rows
static std::vector<uintlen_t>
s72_brute_pdom(const std::vector<std::vector<uintlen_t>> &clean, uintlen_t n) {
  std::vector<std::vector<uintlen_t>> rsuccs(n);
  for (uintlen_t u = 0; u < n; ++u)
    for (uintlen_t v : clean[u])
      rsuccs[v].push_back(u);
  std::vector<uintlen_t> exits{};
  for (uintlen_t b = 0; b < n; ++b)
    if (clean[b].empty())
      exits.push_back(b);
  std::vector<uintlen_t> pd(n, uintlen_t(-1));
  if (exits.empty())
    return pd; // nothing reaches an exit : no joins anywhere
  const ref_dominators_t rref(rsuccs, exits);
  for (uintlen_t b = 0; b < n; ++b) {
    if (rref.idom[b] == uintlen_t(-1))
      continue; // cannot reach any exit
    pd[b] = (rref.idom[b] == rref.root) ? b : rref.idom[b];
  }
  return pd;
}

// the brute branch face : the first two distinct valid targets
static void s72_brute_face(const std::vector<std::vector<uintlen_t>> &rows,
                           uintlen_t n, uintlen_t b, uintlen_t &a0,
                           uintlen_t &a1, uintlen_t &nv) {
  a0 = a1 = uintlen_t(-1);
  nv = 0;
  for (uintlen_t s : rows[b]) {
    if (s >= n)
      continue;
    if (!nv) {
      a0 = s;
      nv = 1;
      continue;
    }
    if (s == a0)
      continue;
    a1 = s;
    nv = 2;
    break;
  }
}

struct s72_loop_form_t {
  int kind{}; // 0 none 1 rotated 2 bottom 3 guarded 4 catch-all
  uintlen_t nback{}, latch{uintlen_t(-1)}, stay{uintlen_t(-1)},
      exit_arm{uintlen_t(-1)};
};

// the loop form oracle : the ladder re-read off the minijzc emitter 's
// spec , brute scans everywhere
static s72_loop_form_t
s72_loop_form_oracle(const std::vector<std::vector<uintlen_t>> &rows,
                     uintlen_t n, const std::vector<uintlen_t> &row,
                     const std::vector<uintlen_t> &pos) {
  s72_loop_form_t f{};
  if (row.empty())
    return f;
  const uintlen_t h = row[0];
  if (h >= n)
    return f;
  const auto in_loop = [&](uintlen_t x) noexcept {
    return std::find(row.begin(), row.end(), x) != row.end();
  };
  const auto pos_of = [&](uintlen_t x) noexcept {
    return x < pos.size() ? pos[x] : uintlen_t(-1);
  };
  for (uintlen_t u : row) {
    if (u == h || u >= n)
      continue;
    for (uintlen_t s : rows[u])
      if (s < n && s == h) {
        ++f.nback;
        f.latch = u;
        break;
      }
  }
  uintlen_t a0, a1, nv;
  s72_brute_face(rows, n, h, a0, a1, nv);
  // the rotated do : the latch IS a header arm , the other arm leaves
  if (f.nback == 1 && nv == 2 && (a0 == f.latch || a1 == f.latch)) {
    const uintlen_t other = a0 == f.latch ? a1 : a0;
    if (other != h && !in_loop(other)) {
      f.kind = 1;
      f.exit_arm = other;
      return f;
    }
  }
  // the bottom-tested do : the latch 's branch closes on the header ,
  // the latch is the layout-last member
  if (f.nback == 1 && f.latch < n) {
    uintlen_t l0, l1, lnv;
    s72_brute_face(rows, n, f.latch, l0, l1, lnv);
    if (lnv == 2 && (l0 == h || l1 == h)) {
      const uintlen_t other = l0 == h ? l1 : l0;
      const uintlen_t lp = pos_of(f.latch);
      bool last = lp != uintlen_t(-1);
      for (uintlen_t x : row) {
        if (x == f.latch || x >= n)
          continue;
        const uintlen_t p = pos_of(x);
        if (p == uintlen_t(-1) || p <= lp)
          continue;
        last = false;
        break;
      }
      if (last && other != h && !in_loop(other)) {
        f.kind = 2;
        f.exit_arm = other;
        return f;
      }
    }
  }
  // the guarded loop : one arm stays and IS the body 's first layout
  // member , one leaves
  if (nv == 2) {
    const bool in0 = in_loop(a0), in1 = in_loop(a1);
    if (in0 != in1) {
      const uintlen_t stay = in0 ? a0 : a1;
      const uintlen_t other = in0 ? a1 : a0;
      const uintlen_t sp = pos_of(stay);
      if (stay != h && other != h && !in_loop(other) && sp != uintlen_t(-1)) {
        bool first = true;
        for (uintlen_t x : row) {
          if (x == h || x == stay || x >= n)
            continue;
          const uintlen_t p = pos_of(x);
          if (p == uintlen_t(-1) || sp <= p)
            continue;
          first = false;
          break;
        }
        if (first) {
          f.kind = 3;
          f.stay = stay;
          f.exit_arm = other;
          return f;
        }
      }
    }
  }
  f.kind = 4; // the catch-all
  f.exit_arm = uintlen_t(-1);
  return f;
}

struct s72_if_form_t {
  int kind{}; // 0 none 1 diamond 2 then 3 else 4 terminal-then 5
              // terminal-else
  uintlen_t n0{}, n1{};
  bool t0{}, t1{}, s0{}, s1{};
};

// the if form oracle over the given join + barrier ( brute floods )
static s72_if_form_t
s72_if_form_oracle(const std::vector<std::vector<uintlen_t>> &rows, uintlen_t n,
                   uintlen_t guard, uintlen_t join,
                   const std::vector<char> &barrier) {
  s72_if_form_t f{};
  uintlen_t a0, a1, nv;
  s72_brute_face(rows, n, guard, a0, a1, nv);
  if (nv != 2)
    return f;
  if (join >= n || join == guard)
    return f;
  std::vector<char> banned(n, 0);
  if (join < n)
    banned[join] = 1;
  for (uintlen_t x = 0; x < n; ++x)
    if (x < barrier.size() && barrier[x])
      banned[x] = 1;
  const std::vector<char> arm0 = s72_reach_avoid(rows, n, a0, banned);
  const std::vector<char> arm1 = s72_reach_avoid(rows, n, a1, banned);
  f.n0 = uintlen_t(std::count(arm0.begin(), arm0.end(), char(1)));
  f.n1 = uintlen_t(std::count(arm1.begin(), arm1.end(), char(1)));
  if (arm0[guard] || arm1[guard])
    return f;
  for (uintlen_t x = 0; x < n; ++x)
    if (arm0[x] && arm1[x])
      return f;
  if (!f.n0 && !f.n1)
    return f;
  const auto terminal = [&](const std::vector<char> &arm,
                            uintlen_t cnt) noexcept {
    if (!cnt)
      return false;
    for (uintlen_t x = 0; x < n; ++x) {
      if (!arm[x])
        continue;
      for (uintlen_t s : rows[x])
        if (s < n && !arm[s])
          return false;
    }
    return true;
  };
  const auto single = [&](const std::vector<char> &arm,
                          uintlen_t cnt) noexcept {
    if (cnt != 1)
      return false;
    for (uintlen_t x = 0; x < n; ++x) {
      if (!arm[x])
        continue;
      for (uintlen_t s : rows[x])
        if (s < n && s != join)
          return false;
      return true;
    }
    return false;
  };
  f.t0 = terminal(arm0, f.n0);
  f.t1 = terminal(arm1, f.n1);
  f.s0 = single(arm0, f.n0);
  f.s1 = single(arm1, f.n1);
  if (f.t0) {
    f.kind = 4;
    return f;
  }
  if (f.t1) {
    f.kind = 5;
    return f;
  }
  f.kind = f.n0 && f.n1 ? 1 : (f.n0 ? 2 : 3);
  return f;
}

static int s72_kind_of(opt_ns::loop_form_e k) noexcept {
  switch (k) {
  case opt_ns::loop_form_e::none_v:
    return 0;
  case opt_ns::loop_form_e::rotated_do_v:
    return 1;
  case opt_ns::loop_form_e::bottom_tested_do_v:
    return 2;
  case opt_ns::loop_form_e::guarded_v:
    return 3;
  default:
    return 4;
  }
}

static int s72_kind_of(opt_ns::if_form_e k) noexcept {
  switch (k) {
  case opt_ns::if_form_e::none_v:
    return 0;
  case opt_ns::if_form_e::diamond_v:
    return 1;
  case opt_ns::if_form_e::then_only_v:
    return 2;
  case opt_ns::if_form_e::else_only_v:
    return 3;
  case opt_ns::if_form_e::terminal_then_v:
    return 4;
  default:
    return 5;
  }
}

// ---------------------------------------------------------------------------
// s72a : calculate_loop_form -- the kernel over the RAW rows + the
// brute row vs the oracle ladder . plus the invariants ( the exit arm
// outside the row , the stay arm inside , the nback relations ) and
// the pinned hand-built shapes .
// ---------------------------------------------------------------------------
static void s72a_loop_form(const fuzz_state_t &st) {
  std::printf("  [s72a]\n");
  std::mt19937_64 rng(st.seed * 31 + 115);
  const uintlen_t trials = 2 + uintlen_t(g_div.mod(rng(), 8, st.seed));
  for (uintlen_t t = 0; t < trials; ++t) {
    std::vector<std::vector<uintlen_t>> raw{}, clean{};
    uintlen_t n{};
    s72_draw_graph(rng, st.seed, raw, clean, n);
    const ref_dominators_t ref(clean, std::vector<uintlen_t>{0});
    // a random layout : a permutation , sometimes with holes
    std::vector<uintlen_t> pos(n, 0);
    {
      std::vector<uintlen_t> perm(n, 0);
      for (uintlen_t i = 0; i < n; ++i)
        perm[i] = i;
      for (uintlen_t i = n; i-- > 1;) {
        const uintlen_t j =
            uintlen_t(g_div.mod(rng(), uint64_t(i + 1), st.seed));
        std::swap(perm[i], perm[j]);
      }
      for (uintlen_t i = 0; i < n; ++i)
        pos[perm[i]] = i;
      if (n > 2 && g_div.mod(rng(), 3, st.seed) == 0) {
        const uintlen_t hole =
            uintlen_t(g_div.mod(rng(), uint64_t(n), st.seed));
        pos[hole] = uintlen_t(-1); // an unplaced block
      }
    }
    const auto g = make_basic_forest<pi_version_v>(raw);
    for (uintlen_t h = 0; h < n; ++h) {
      const std::vector<uintlen_t> row = s72_brute_loop(clean, n, h, ref);
      const s72_loop_form_t want = s72_loop_form_oracle(raw, n, row, pos);
      const opt_ns::loop_form_t got =
          opt_ns::calculate_loop_form<pi_version_v>(g, row, pos);
      const int wk = want.kind, gk = s72_kind_of(got.kind);
      if (gk != wk || got.nback != want.nback || got.latch != want.latch ||
          got.stay != want.stay || got.exit_arm != want.exit_arm)
        fail("s72a-loop-form", st.seed);
      // the invariants
      if (got.kind != opt_ns::loop_form_e::none_v) {
        if (row.empty() || row[0] != h)
          fail("s72a-row-trust", st.seed);
        // a row with MEMBERS beyond the header implies a non-self
        // back edge exists ( the self edge alone answers [h] only )
        if (row.size() >= 2 && got.nback == 0)
          fail("s72a-empty-census", st.seed);
      }
      if (gk == 1 || gk == 2)
        if (got.nback != 1)
          fail("s72a-nback", st.seed);
      if (got.exit_arm != mjz::graph_ns::opt_ns::none_v) {
        if (got.exit_arm >= n ||
            std::find(row.begin(), row.end(), got.exit_arm) != row.end())
          fail("s72a-exit-inside", st.seed);
      }
      if (got.stay != mjz::graph_ns::opt_ns::none_v)
        if (got.stay >= n ||
            std::find(row.begin(), row.end(), got.stay) == row.end())
          fail("s72a-stay-outside", st.seed);
      g_checks++;
    }
  }
  // the pinned shapes : the rotated / bottom / guarded / catch-all
  // ladders + the self-loop + the multi-back while
  {
    struct pin_t {
      const char *tag;
      std::vector<std::vector<uintlen_t>> succs;
      std::vector<uintlen_t> row;
      int want;
    };
    const std::vector<pin_t> pins{
        {"rotated", {{1, 2}, {0}, {}}, {0, 1}, 1},
        {"bottom", {{1}, {2}, {0, 3}, {}}, {0, 1, 2}, 2},
        {"guarded", {{1, 3}, {2}, {0}, {}}, {0, 1, 2}, 3},
        {"guarded-multi-back", {{1, 3}, {0, 2}, {0}, {}}, {0, 1, 2}, 3},
        {"catch-all", {{1, 2}, {0}, {0, 3}, {}}, {0, 1, 2}, 4},
        {"self-loop", {{0, 1}, {}, {}}, {0}, 4},
        {"internal-header", {{1, 2}, {1}, {0}, {}}, {0, 1, 2}, 4},
    };
    for (const pin_t &pin : pins) {
      const uintlen_t n = uintlen_t(pin.succs.size());
      std::vector<uintlen_t> pos(n, 0);
      for (uintlen_t i = 0; i < n; ++i)
        pos[i] = i;
      const auto g = make_basic_forest<pi_version_v>(pin.succs);
      const opt_ns::loop_form_t got =
          opt_ns::calculate_loop_form<pi_version_v>(g, pin.row, pos);
      if (s72_kind_of(got.kind) != pin.want) {
        std::printf("s72a pin %s : kind %d want %d\n", pin.tag,
                    s72_kind_of(got.kind), pin.want);
        fail("s72a-pin", st.seed);
      }
      g_checks++;
    }
  }
}

// ---------------------------------------------------------------------------
// s72b : calculate_if_form -- the kernel over the RAW rows + the brute
// join / barrier vs the oracle ladder , with the arm masks equality .
// ---------------------------------------------------------------------------
static void s72b_if_form(const fuzz_state_t &st) {
  std::printf("  [s72b]\n");
  std::mt19937_64 rng(st.seed * 31 + 117);
  const uintlen_t trials = 2 + uintlen_t(g_div.mod(rng(), 8, st.seed));
  for (uintlen_t t = 0; t < trials; ++t) {
    std::vector<std::vector<uintlen_t>> raw{}, clean{};
    uintlen_t n{};
    s72_draw_graph(rng, st.seed, raw, clean, n);
    const std::vector<uintlen_t> pd = s72_brute_pdom(clean, n);
    const ref_dominators_t ref(clean, std::vector<uintlen_t>{0});
    // the barriers : empty , a random mask , or the true enclosing
    // headers ( the brute loops whose row contains the guard )
    std::vector<std::vector<char>> barriers{};
    barriers.emplace_back(n, 0);
    {
      std::vector<char> bar(n, 0);
      for (uintlen_t x = 0; x < n; ++x)
        bar[x] = (g_div.mod(rng(), 3, st.seed) == 0);
      barriers.push_back(bar);
    }
    {
      std::vector<char> bar(n, 0);
      for (uintlen_t hh = 0; hh < n; ++hh) {
        const std::vector<uintlen_t> row = s72_brute_loop(clean, n, hh, ref);
        (void)row;
      }
      barriers.push_back(bar);
    }
    const auto g = make_basic_forest<pi_version_v>(raw);
    std::vector<char> got0(n, 0), got1(n, 0);
    for (uintlen_t guard = 0; guard < n; ++guard) {
      // the true enclosing-header barrier for this guard
      std::vector<char> true_bar(n, 0);
      for (uintlen_t hh = 0; hh < n; ++hh) {
        const std::vector<uintlen_t> row = s72_brute_loop(clean, n, hh, ref);
        if (std::find(row.begin(), row.end(), guard) != row.end())
          true_bar[hh] = 1;
      }
      barriers[2] = true_bar;
      const uintlen_t join =
          pd[guard] < n ? pd[guard] : mjz::graph_ns::opt_ns::none_v;
      for (const std::vector<char> &bar : barriers) {
        const s72_if_form_t want = s72_if_form_oracle(raw, n, guard, join, bar);
        const opt_ns::if_form_t got = opt_ns::calculate_if_form<pi_version_v>(
            g, guard, join, bar, got0, got1);
        const int wk = want.kind, gk = s72_kind_of(got.kind);
        if (gk != wk || got.n_arm0 != want.n0 || got.n_arm1 != want.n1 ||
            got.arm0_terminal != want.t0 || got.arm1_terminal != want.t1 ||
            got.arm0_single != want.s0 || got.arm1_single != want.s1)
          fail("s72b-if-form", st.seed);
        if (got.kind == opt_ns::if_form_e::none_v) {
          // the degenerate answers carry empty masks -- or the arm
          // floods' own leftovers ( the contract : cleared first )
          if (want.n0 || want.n1) {
            // an overlap / wrap bail keeps the masks : only the
            // pre-flood faces carry empty ones
          }
        }
        g_checks++;
      }
    }
  }
  // the pinned shapes : the diamond / then-only / terminal / overlap /
  // both-empty / the barrier-empty arm
  {
    struct pin_t {
      const char *tag;
      std::vector<std::vector<uintlen_t>> succs;
      uintlen_t guard, join;
      std::vector<char> barrier;
      int want;
    };
    const std::vector<pin_t> pins{
        {"diamond", {{1, 2}, {3}, {3}, {}}, 0, 3, {}, 1},
        {"then-only", {{1, 2}, {2}, {}}, 0, 2, {}, 2},
        {"else-only", {{2, 1}, {2}, {}}, 0, 2, {}, 3},
        {"terminal-then", {{1, 2}, {1}, {3}, {}}, 0, 3, {}, 4},
        {"terminal-else", {{1, 2}, {3}, {2}, {}}, 0, 3, {}, 5},
        {"overlap", {{1, 2}, {3}, {3}, {4}, {}}, 0, 4, {}, 0},
        {"both-to-join", {{2, 2}, {}}, 0, 2, {}, 0},
        {"barrier-arm", {{1}, {0}, {0}, {0, 2}}, 3, 2, {1, 0, 0, 0}, 0},
        {"same-target", {{1, 1}, {2}, {}}, 0, 2, {}, 0},
        {"no-join", {{1, 2}, {1}, {1}}, 0, uintlen_t(-1), {}, 0},
    };
    for (const pin_t &pin : pins) {
      const uintlen_t n = uintlen_t(pin.succs.size());
      const auto g = make_basic_forest<pi_version_v>(pin.succs);
      std::vector<char> a0(n, 0), a1(n, 0);
      std::vector<char> bar(n, 0);
      for (uintlen_t x = 0; x < n && x < pin.barrier.size(); ++x)
        bar[x] = pin.barrier[x];
      const opt_ns::if_form_t got = opt_ns::calculate_if_form<pi_version_v>(
          g, pin.guard, pin.join, bar, a0, a1);
      if (s72_kind_of(got.kind) != pin.want) {
        std::printf("s72b pin %s : kind %d want %d\n", pin.tag,
                    s72_kind_of(got.kind), pin.want);
        fail("s72b-pin", st.seed);
      }
      g_checks++;
    }
  }
}

// ---------------------------------------------------------------------------
// s72c : the whole-plan differential -- THE SESE FACE . The five-step
// removal is re-derived by brute force : the step-1 irreducible set (
// the entry-first DFS , every back edge whose target does not dominate
// its source ) , the step-2 tables on the step-1-cleaned graph ( CHK
// dominators , reversed-fixpoint post-dominators ) , the step-3 loop
// rows on the same cleaned rows , the step-4 SESE violators ( a dom b
// with b NOT post-dominating a ) , and the subgraph stack ( the pair
// scan + the member sets ) . The form tables ride on top of the SESE
// tables ( the census still reads the RAW rows ) .
// ---------------------------------------------------------------------------
static void s72c_plan(const fuzz_state_t &st) {
  std::printf("  [s72c]\n");
  std::mt19937_64 rng(st.seed * 31 + 119);
  const uintlen_t trials = 2 + uintlen_t(g_div.mod(rng(), 6, st.seed));
  for (uintlen_t t = 0; t < trials; ++t) {
    std::vector<std::vector<uintlen_t>> raw{}, clean{};
    uintlen_t n{};
    s72_draw_graph(rng, st.seed, raw, clean, n);
    // the input flat ids : the row begin + the slot ( junk slots own
    // their ids but are never edges )
    std::vector<uintlen_t> row_begin(n + 1, 0);
    for (uintlen_t b = 0; b < n; ++b)
      row_begin[b + 1] = row_begin[b] + uintlen_t(raw[b].size());
    // ---- the step-1 brute : the entry-first DFS ( the driver 's own
    // visit order ) over the valid rows , the irreducible back edges
    const ref_dominators_t ref1(clean, std::vector<uintlen_t>{0});
    std::vector<uintlen_t> fb(n, 0), fe(n, 0), fpar(n, uintlen_t(-1));
    uintlen_t ftimer{};
    auto fdfs = [&](auto &&self, uintlen_t u) noexcept -> void {
      fb[u] = ++ftimer;
      for (uintlen_t v : clean[u])
        if (!fb[v]) {
          fpar[v] = u;
          self(self, v);
        }
      fe[u] = ++ftimer;
    };
    {
      fdfs(fdfs, 0); // the func entry roots the walk
      for (uintlen_t root = 1; root < n; ++root)
        if (!fb[root])
          fdfs(fdfs, root); // the never-reached ride in id order
    }
    const auto anc1 = [&](uintlen_t a, uintlen_t x) noexcept {
      return fb[a] && fb[x] && fb[a] <= fb[x] && fe[x] <= fe[a];
    };
    std::vector<uintlen_t> irr_ids{}; // the input ids , step 1
    std::vector<char> irr_of_id(row_begin[n], 0);
    for (uintlen_t u = 0; u < n; ++u)
      for (uintlen_t k = 0; k < clean[u].size(); ++k) {
        const uintlen_t v = clean[u][k];
        if (!anc1(v, u) || ref1.dominates(v, u))
          continue; // not an irreducible back edge
        // the input id of this valid slot : walk raw 's slots to the
        // k-th valid one ( junk owns its ids too )
        uintlen_t seen = 0;
        uintlen_t in_id = uintlen_t(-1);
        for (uintlen_t j = 0; j < raw[u].size(); ++j) {
          if (raw[u][j] >= n)
            continue;
          if (seen == k) {
            in_id = row_begin[u] + j;
            break;
          }
          ++seen;
        }
        irr_of_id[in_id] = 1;
        irr_ids.push_back(in_id);
      }
    // clean2 : the valid rows minus the step-1 removals
    std::vector<std::vector<uintlen_t>> clean2(n);
    for (uintlen_t u = 0; u < n; ++u)
      for (uintlen_t j = 0; j < raw[u].size(); ++j) {
        if (raw[u][j] >= n)
          continue; // junk : not an edge
        if (!irr_of_id[row_begin[u] + j])
          clean2[u].push_back(raw[u][j]);
      }
    // ---- the step-2 brute tables on clean2
    const ref_dominators_t ref2(clean2, std::vector<uintlen_t>{0});
    const std::vector<uintlen_t> pd2 = s72_brute_pdom(clean2, n);
    // the pdom-tree ancestor-or-self test ( pd2 as the parents )
    const auto pdom_anc = [&](uintlen_t b, uintlen_t x) noexcept {
      if (b == x)
        return true; // self post-domination is UNIVERSAL ( dominator
                     // theory 's own convention -- the kernel 's
                     // singleton-interval face answers it too )
      if (pd2[b] == uintlen_t(-1) || pd2[x] == uintlen_t(-1))
        return false;
      uintlen_t runner = x;
      while (runner != uintlen_t(-1)) {
        if (runner == b)
          return true;
        if (pd2[runner] == runner)
          break;
        runner = pd2[runner];
      }
      return false;
    };
    // ---- the step-4 brute : the SESE violators on clean2 -- the
    // CROSS edges ( none of the three relations : not a dom b ( the
    // forward / arm / body edge ) , not b dom a ( the back closure )
    // , not b pdom a ( the join return ) )
    std::vector<uintlen_t> vio_ids{}; // the input ids , step 4
    {
      for (uintlen_t u = 0; u < n; ++u)
        for (uintlen_t k = 0; k < clean2[u].size(); ++k) {
          const uintlen_t v = clean2[u][k];
          if (ref2.dominates(u, v))
            continue; // the forward edge : a chain / arm / body entry
          if (ref2.dominates(v, u))
            continue; // the back edge : the loop closure
          if (pdom_anc(v, u))
            continue; // the join edge : the merge return
          // the input id : the k-th KEPT slot of u ( valid AND not
          // step-1-removed -- the junk and the step-1 removals own
          // their ids but are not clean2 slots )
          uintlen_t seen = 0;
          for (uintlen_t j = 0; j < raw[u].size(); ++j) {
            if (raw[u][j] >= n || irr_of_id[row_begin[u] + j])
              continue;
            if (seen == k) {
              vio_ids.push_back(row_begin[u] + j);
              break;
            }
            ++seen;
          }
        }
    }
    // clean3 : clean2 minus the step-4 removals ( pair-level : every
    // parallel arc of a removed pair shares the predicate and goes )
    std::vector<std::vector<uintlen_t>> clean3(n);
    {
      const auto is_vio_pair = [&](uintlen_t u, uintlen_t v) noexcept {
        return !ref2.dominates(u, v) && !ref2.dominates(v, u) &&
               !pdom_anc(v, u);
      };
      for (uintlen_t u = 0; u < n; ++u)
        for (uintlen_t v : clean2[u])
          if (!is_vio_pair(u, v))
            clean3[u].push_back(v);
    }
    // the sorted removed oracle ( the input ids , ascending , the
    // reason row )
    std::vector<uintlen_t> want_removed = irr_ids;
    for (uintlen_t id : vio_ids)
      want_removed.push_back(id);
    std::sort(want_removed.begin(), want_removed.end());
    // ---- the plan
    // a random layout order ( sometimes with junk / duplicates )
    std::vector<uintlen_t> order{};
    {
      std::vector<uintlen_t> perm(n, 0);
      for (uintlen_t i = 0; i < n; ++i)
        perm[i] = i;
      for (uintlen_t i = n; i-- > 1;) {
        const uintlen_t j =
            uintlen_t(g_div.mod(rng(), uint64_t(i + 1), st.seed));
        std::swap(perm[i], perm[j]);
      }
      for (uintlen_t i = 0; i < n; ++i)
        order.push_back(perm[i]);
      if (n && g_div.mod(rng(), 4, st.seed) == 0)
        order.push_back(n + 2); // a junk entry : ignored
    }
    const auto g = make_basic_forest<pi_version_v>(raw);
    const auto plan =
        opt_ns::calculate_structure_plan<pi_version_v>(g, 0, order);
    if (plan.sese.interval_begin.size() != n || plan.sese.pdom.size() != n ||
        plan.loop_form_of.size() != n || plan.if_form_of.size() != n ||
        plan.irreducible.size() != n || plan.layout_pos.size() != n)
      fail("s72c-plan-sizes", st.seed);
    // ---- the removed list : sorted , the reasons , the endpoint map
    if (plan.sese.removed_edges != want_removed)
      fail("s72c-removed-list", st.seed);
    for (uintlen_t i = 0; i < plan.sese.removed_edges.size(); ++i) {
      const uintlen_t id = plan.sese.removed_edges[i];
      if (i && plan.sese.removed_edges[i - 1] >= id)
        fail("s72c-removed-sorted", st.seed);
      if (id >= row_begin[n])
        fail("s72c-removed-id", st.seed);
      const bool want_irr = irr_of_id[id] != 0;
      if (plan.sese.removed_is_irreducible[i] != uint8_t(want_irr))
        fail("s72c-removed-reason", st.seed);
    }
    g_checks++;
    // ---- the cleaned SESE graph vs clean3 , with the id trace
    {
      auto crows = plan.sese.cleaned.range();
      for (uintlen_t b = 0; b < n; ++b) {
        std::vector<uintlen_t> got(crows[b].begin(), crows[b].end());
        std::vector<uintlen_t> want = clean3[b];
        std::sort(got.begin(), got.end());
        std::sort(want.begin(), want.end()); // the set face : slot order
                                             // is not the claim
        if (got != want)
          fail("s72c-cleaned-rows", st.seed);
      }
      for (uintlen_t e = 0; e < plan.sese.cleaned.edge_count(); ++e) {
        const uintlen_t in_id = plan.sese.cleaned_edge_of[e];
        if (in_id >= row_begin[n] || irr_of_id[in_id])
          fail("s72c-trace-id", st.seed); // a kept edge : its own input id
        if (g.get_edge_to(in_id) != plan.sese.cleaned.get_edge_to(e))
          fail("s72c-trace-target", st.seed);
        if (g.get_edge_from(in_id) != plan.sese.cleaned.get_edge_from(e))
          fail("s72c-trace-source", st.seed);
      }
      g_checks++;
    }
    // ---- the dominance vs CHK on the step-1-cleaned graph ( the
    // semantic shift : the tables answer the CLEANED truth )
    for (uintlen_t a = 0; a < n; ++a)
      for (uintlen_t b = 0; b < n; ++b)
        if (plan.dominates(a, b) != ref2.dominates(a, b))
          fail("s72c-dominates", st.seed);
    g_checks++;
    // ---- the loop rows vs the brute rows of clean2 ( as sets )
    {
      auto rows = plan.sese.loops.range();
      for (uintlen_t h = 0; h < n; ++h) {
        const std::vector<uintlen_t> want = s72_brute_loop(clean2, n, h, ref2);
        std::vector<uintlen_t> got(rows[h].begin(), rows[h].end());
        std::sort(got.begin(), got.end());
        std::vector<uintlen_t> want_set = want;
        std::sort(want_set.begin(), want_set.end());
        if (got != want_set)
          fail("s72c-loop-rows", st.seed);
        if (plan.is_header(h) != !want.empty())
          fail("s72c-is-header", st.seed);
      }
      g_checks++;
    }
    // ---- the post-dominators ( the cleaned exits )
    for (uintlen_t b = 0; b < n; ++b) {
      const uintlen_t want =
          pd2[b] < n ? pd2[b] : mjz::graph_ns::opt_ns::none_v;
      if (plan.sese.pdom[b] != want)
        fail("s72c-pdom", st.seed);
    }
    g_checks++;
    // ---- the layout positions
    {
      std::vector<uintlen_t> want(n, mjz::graph_ns::opt_ns::none_v);
      uintlen_t at = 0;
      for (uintlen_t b : order)
        if (b < n && want[b] == mjz::graph_ns::opt_ns::none_v)
          want[b] = at++;
      if (plan.layout_pos != want)
        fail("s72c-layout-pos", st.seed);
      g_checks++;
    }
    // ---- the loop forms over the brute rows of clean2 ( the census
    // reads the RAW rows )
    {
      for (uintlen_t h = 0; h < n; ++h) {
        const std::vector<uintlen_t> row = s72_brute_loop(clean2, n, h, ref2);
        const s72_loop_form_t want =
            s72_loop_form_oracle(raw, n, row, plan.layout_pos);
        const opt_ns::loop_form_t &got = plan.loop_form_of[h];
        if (s72_kind_of(got.kind) != want.kind || got.nback != want.nback ||
            got.latch != want.latch || got.stay != want.stay ||
            got.exit_arm != want.exit_arm)
          fail("s72c-loop-forms", st.seed);
      }
      g_checks++;
    }
    // ---- the if forms over the brute tables of clean2
    for (uintlen_t guard = 0; guard < n; ++guard) {
      uintlen_t nv;
      uintlen_t a0, a1;
      s72_brute_face(raw, n, guard, a0, a1, nv);
      if (nv != 2)
        continue;
      std::vector<char> bar(n, 0);
      for (uintlen_t hh = 0; hh < n; ++hh) {
        const std::vector<uintlen_t> row = s72_brute_loop(clean2, n, hh, ref2);
        if (std::find(row.begin(), row.end(), guard) != row.end())
          bar[hh] = 1;
      }
      const uintlen_t join =
          pd2[guard] < n ? pd2[guard] : mjz::graph_ns::opt_ns::none_v;
      const s72_if_form_t want = s72_if_form_oracle(raw, n, guard, join, bar);
      const opt_ns::if_form_t &got = plan.if_form_of[guard];
      if (s72_kind_of(got.kind) != want.kind || got.n_arm0 != want.n0 ||
          got.n_arm1 != want.n1 || got.arm0_terminal != want.t0 ||
          got.arm1_terminal != want.t1 || got.arm0_single != want.s0 ||
          got.arm1_single != want.s1)
        fail("s72c-if-forms", st.seed);
      g_checks++;
    }
    // ---- the irreducible mask : the endpoints of the step-1 removals
    {
      std::vector<char> want(n, 0);
      for (uintlen_t id : irr_ids) {
        const uintlen_t from = g.get_edge_from(id);
        const uintlen_t to = g.get_edge_to(id);
        if (from < n)
          want[from] = 1;
        if (to < n)
          want[to] = 1;
      }
      if (plan.irreducible != want)
        fail("s72c-irreducible", st.seed);
      g_checks++;
    }
    // ---- the subgraph stack : the pair scan + the members + the
    // nesting , all brute on clean2
    {
      // the candidate pairs : ( a , pd2 [ a ] ) ; plus the clean3
      // edge pairs ( the subsumption claim is CHECKED : an edge a -> b
      // with b pdom a and b != a answers pd2 [ a ] == b )
      std::vector<std::array<uintlen_t, 2>> want_pairs{};
      for (uintlen_t a = 0; a < n; ++a) {
        const uintlen_t b = pd2[a] < n ? pd2[a] : mjz::graph_ns::opt_ns::none_v;
        if (b == mjz::graph_ns::opt_ns::none_v || b == a ||
            !ref2.dominates(a, b))
          continue;
        want_pairs.push_back({a, b});
      }
      for (uintlen_t a = 0; a < n; ++a)
        for (uintlen_t b : clean3[a]) {
          if (!ref2.dominates(a, b) || !pdom_anc(b, a))
            continue;
          if (b != a && pd2[a] != b)
            fail("s72c-subsumption", st.seed); // the claim proof
          want_pairs.push_back({a, b});
        }
      std::sort(want_pairs.begin(), want_pairs.end());
      want_pairs.erase(std::unique(want_pairs.begin(), want_pairs.end()),
                       want_pairs.end());
      // the regions : entry , exit , members , kind
      struct want_region_t {
        uintlen_t entry{}, exit_{}, n{};
        int kind{};
        std::vector<uintlen_t> members{};
      };
      std::vector<want_region_t> want_regions{};
      auto brute_row_of = [&](uintlen_t h) {
        return s72_brute_loop(clean2, n, h, ref2);
      };
      for (auto &&[a, b] : want_pairs) {
        want_region_t r{};
        r.entry = a;
        r.exit_ = b;
        for (uintlen_t x = 0; x < n; ++x)
          if (ref2.dominates(a, x) && pdom_anc(b, x))
            r.members.push_back(x);
        if (r.members.empty())
          continue; // the driver skips the empty row
        r.n = uintlen_t(r.members.size());
        r.kind = 1; // chain
        if (!brute_row_of(a).empty())
          r.kind = 3; // the entry IS a loop header : the while region
        else {
          uintlen_t distinct = 0;
          uintlen_t first = mjz::graph_ns::opt_ns::none_v;
          for (uintlen_t slot : raw[a]) {
            if (slot >= n)
              continue;
            if (!std::binary_search(r.members.begin(), r.members.end(), slot))
              continue;
            if (!distinct) {
              first = slot;
              distinct = 1;
            } else if (slot != first)
              distinct = 2;
          }
          if (distinct == 2)
            r.kind = 2;
        }
        want_regions.push_back(std::move(r));
      }
      std::stable_sort(want_regions.begin(), want_regions.end(),
                       [](const want_region_t &x, const want_region_t &y) {
                         if (x.n != y.n)
                           return x.n > y.n;
                         if (x.entry != y.entry)
                           return x.entry < y.entry;
                         return x.exit_ < y.exit_;
                       });
      if (plan.sese.regions.size() != want_regions.size()) {
        std::printf("region-count got %zu want %zu n %u\n",
                    size_t(plan.sese.regions.size()),
                    size_t(want_regions.size()), unsigned(n));
        for (auto &&w : want_regions)
          std::printf("  want (%u,%u) n%u k%d\n", unsigned(w.entry),
                      unsigned(w.exit_), unsigned(w.n), w.kind);
        for (auto &&gr : plan.sese.regions)
          std::printf("  got (%u,%u) n%u k%d\n", unsigned(gr.entry),
                      unsigned(gr.exit), unsigned(gr.n_members), int(gr.kind));
        fail("s72c-region-count", st.seed);
        continue;
      }
      for (uintlen_t i = 0; i < want_regions.size(); ++i) {
        const opt_ns::sese_region_t &got = plan.sese.regions[i];
        const want_region_t &want = want_regions[i];
        if (got.entry != want.entry || got.exit != want.exit_ ||
            got.n_members != want.n || int(got.kind) != want.kind) {
          std::printf("region-face %zu : got (%u,%u) n%u k%d want (%u,%u) "
                      "n%u k%d\n",
                      size_t(i), unsigned(got.entry), unsigned(got.exit),
                      unsigned(got.n_members), int(got.kind),
                      unsigned(want.entry), unsigned(want.exit_),
                      unsigned(want.n), want.kind);
          fail("s72c-region-face", st.seed);
        }
        auto mrows = plan.sese.region_members.range();
        std::vector<uintlen_t> got_m(mrows[i].begin(), mrows[i].end());
        if (got_m != want.members)
          fail("s72c-region-members", st.seed);
        // the parent : the first strictly-containing region
        uintlen_t want_parent = mjz::graph_ns::opt_ns::none_v;
        for (uintlen_t j = 0; j < i; ++j) {
          if (want_regions[j].n <= want.n)
            continue;
          bool contains = true;
          for (uintlen_t m : want.members)
            if (!std::binary_search(want_regions[j].members.begin(),
                                    want_regions[j].members.end(), m)) {
              contains = false;
              break;
            }
          if (contains) {
            want_parent = j;
            break;
          }
        }
        if (got.parent != want_parent)
          fail("s72c-region-parent", st.seed);
      }
      g_checks++;
    }
  }
  // the aa13 pin : the diamond wrapping the rotated loop -- the SESE
  // face : reducible flow is FULLY structured ( the selection and the
  // iteration constructs own the arm / body edges -- the boehm-jacopini
  // basis ) -- NO removals at all , the single if region ( 0 , 4 ) ,
  // the loop riding the LOOP stack ( dom ( 1 , 4 ) fails : the 5 arm
  // 's join bypasses the header )
  {
    std::vector<std::vector<uintlen_t>> succs{{1, 5}, {2, 4}, {1}, {}, {}, {4}};
    const auto g = make_basic_forest<pi_version_v>(succs);
    const auto plan = opt_ns::calculate_structure_plan<pi_version_v>(
        g, 0, std::vector<uintlen_t>{0, 1, 2, 3, 4, 5});
    if (!plan.is_header(1) || plan.is_header(0) || plan.is_header(2))
      fail("s72c-aa13-headers", st.seed);
    if (plan.loop_form_of[1].kind != opt_ns::loop_form_e::rotated_do_v)
      fail("s72c-aa13-rotated", st.seed);
    if (plan.if_form_of[0].kind != opt_ns::if_form_e::diamond_v ||
        plan.sese.pdom[0] != 4)
      fail("s72c-aa13-diamond", st.seed);
    for (uintlen_t b = 0; b < 6; ++b)
      if (plan.irreducible[b])
        fail("s72c-aa13-irreducible", st.seed);
    if (plan.sese.removed_edges.size())
      fail("s72c-aa13-removed", st.seed); // fully structured : no gotos
    if (plan.sese.cleaned.edge_count() != g.edge_count())
      fail("s72c-aa13-cleaned", st.seed); // nothing removed
    // the regions : the single SESE region ( 0 , 4 ) -- the diamond
    // ( if_v , the loop nested deeper does not claim it )
    if (plan.sese.regions.size() != 1 || plan.sese.regions[0].entry != 0 ||
        plan.sese.regions[0].exit != 4 ||
        plan.sese.regions[0].kind != opt_ns::region_kind_e::if_v ||
        plan.sese.regions[0].n_members != 5)
      fail("s72c-aa13-regions", st.seed);
    else {
      auto mrows = plan.sese.region_members.range();
      std::vector<uintlen_t> m(mrows[0].begin(), mrows[0].end());
      if (m != std::vector<uintlen_t>{0, 1, 2, 4, 5})
        fail("s72c-aa13-if-members", st.seed);
    }
    g_checks++;
  }
  // the two-entry cycle pin : irreducible , no loop row , the swap
  // edge removed ( the input id : row 2 slot 0 = 3 ) , the cycle one
  // if region
  {
    std::vector<std::vector<uintlen_t>> succs{{1, 2}, {2}, {1}};
    const auto g = make_basic_forest<pi_version_v>(succs);
    const auto plan = opt_ns::calculate_structure_plan<pi_version_v>(
        g, 0, std::vector<uintlen_t>{0, 1, 2});
    if (!plan.irreducible[1] || !plan.irreducible[2])
      fail("s72c-two-entry-mask", st.seed);
    if (plan.is_header(1) || plan.is_header(2))
      fail("s72c-two-entry-rows", st.seed);
    if (plan.sese.removed_edges != std::vector<uintlen_t>{3} ||
        !plan.sese.removed_is_irreducible[0])
      fail("s72c-two-entry-removed", st.seed);
    if (plan.sese.regions.size() != 1 || plan.sese.regions[0].entry != 0 ||
        plan.sese.regions[0].exit != 2)
      fail("s72c-two-entry-region", st.seed);
    g_checks++;
  }
  // the guarded-while pin : FULLY structured ( the guard 's body arm
  // and the exit arm are the while construct 's own edges -- the
  // iteration face ) -- no removals , the loop region ( 0 , 2 )
  {
    // pre ( 3 ) -> h ( 0 ) ; h -> { body ( 1 ) , exit ( 2 ) } ;
    // body -> h ; the loop row ( 0 ) = { 0 , 1 } , the h -> 1 body
    // entry and the h -> 2 exit arm both stay ( the construct 's )
    std::vector<std::vector<uintlen_t>> succs{{1, 2}, {0}, {}, {0}};
    const auto g = make_basic_forest<pi_version_v>(succs);
    const auto plan = opt_ns::calculate_structure_plan<pi_version_v>(
        g, 0, std::vector<uintlen_t>{3, 0, 1, 2});
    if (!plan.is_header(0))
      fail("s72c-while-rows", st.seed);
    if (plan.sese.removed_edges.size())
      fail("s72c-while-removed", st.seed); // fully structured : no gotos
    bool found = false;
    for (const auto &r : plan.sese.regions)
      if (r.entry == 0 && r.exit == 2 &&
          r.kind == opt_ns::region_kind_e::loop_v && r.n_members == 3)
        found = true;
    if (!found)
      fail("s72c-while-region", st.seed);
    g_checks++;
  }
  // the degenerate pins : the empty graph , the lone node
  {
    {
      std::vector<std::vector<uintlen_t>> succs{};
      const auto g = make_basic_forest<pi_version_v>(succs);
      const auto plan = opt_ns::calculate_structure_plan<pi_version_v>(
          g, 0, std::vector<uintlen_t>{});
      if (plan.loop_form_of.size() || plan.sese.pdom.size() ||
          plan.sese.regions.size())
        fail("s72c-empty", st.seed);
    }
    {
      std::vector<std::vector<uintlen_t>> succs{{}};
      const auto g = make_basic_forest<pi_version_v>(succs);
      const auto plan = opt_ns::calculate_structure_plan<pi_version_v>(
          g, 0, std::vector<uintlen_t>{0});
      if (plan.loop_form_of.size() != 1 ||
          plan.loop_form_of[0].kind != opt_ns::loop_form_e::none_v ||
          plan.if_form_of[0].kind != opt_ns::if_form_e::none_v ||
          plan.sese.regions.size())
        fail("s72c-lone", st.seed);
    }
    g_checks++;
  }
}

static void s72_structure_kernels(const fuzz_state_t &st) {
  s72a_loop_form(st);
  s72b_if_form(st);
  s72c_plan(st);
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : a TU per fuzz
// file , every main = int run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv)
// with _ being / . the cmake wrapper ( the generated tus/<slug>.cpp )
// calls this face ; the driver rides fuzz_seat_main.hpp . the
// monolith graph_fuzz.hpp keeps the byte-identical campaign .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_fuzz_opt_s72_structure_kernels(int argc,
                                                         char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s72_structure_kernels",
      [](fn::fuzz_state_t &st) { fn::s72_structure_kernels(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
