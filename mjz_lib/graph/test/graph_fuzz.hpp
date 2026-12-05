/*MIT License

Copyright (c) 2026 Mjz86

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software") to deal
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
// the structured fuzzer for the graph sub directory , the new SSA
// construction / destruction / optimization machinery , the division
// magic ( with the lib 's own unsigned integers ) and the optimization
// kernel family .
//
// every iteration builds a random CFG ( duplicate edges , self loops ,
// unreachable blocks , multiple entries , optional exceptional edge
// classes ) plus a random event program , then verifies :
//   - dominators ( single + multi entry ) against an independent
//     Cooper Harvey Kennedy fixpoint ,
//   - dominators again through the lib 's own dominance intervals ,
//   - phi placement against an independent brute force IDF closure ,
//   - rename_ssa against an independent recursive renaming reference ,
//   - the exact edge -> phi operand correspondence ( duplicates included ) ,
//   - uninitialized-on-some-paths reports against the reference ,
//   - SSA destruction vs the SSA interpreter on many paths ( semantics ) ,
//   - sparse conditional constant propagation soundness on branching paths ,
//   - dead code elimination against a reference liveness fixpoint ,
//   - live ranges + register allocation validity ( no conflicting colors ) ,
//   - the count changing transforms ( compress round trip ) ,
//   - graph lib pieces : SCC vs brute force reachability , natural loops ,
//     greedy + interval coloring validity , orderings , reorders ,
//     dijkstra vs Bellman Ford ,
//   - the scc ORDER contract : the row emission sequence is a reverse
//     topological order of the condensation for every entry order ( the
//     partition itself invariant under the entry order ) , the reversed
//     row sequence is a topological order , the unique destination copy
//     graph rows are one simple cycle walked in discovery order , the
//     topo scc kernel rows are topological , resolve_parallel_copies
//     serializes the parallel semantics whatever the input pair order ,
//     calculate_too_much_t 's dominators match the multi entry kernel over
//     the condensation 's source components and its wave numbers strictly
//     increase along the condensation , and the reachability checker
//     answers can_reach exactly as the brute condensation reachability ,
//   - the division magic : every / and % the generator needs goes through
//     make_division_magic and is cross checked against the native
//     operators ; plus dedicated random uintN_t<128/256> division checks
//     against the lib 's own long division ,
//   - lazy code motion against a per expression scalar reference LCM and
//     by path walks : every deleted evaluation is covered on every walked
//     path ,
//   - control dependence against the pdom tree convention + the adce
//     liveness flood against the brute fixpoint ,
//   - the loop exit phi layer : every out of loop block reachable from the
//     loop is dominated by a phi block ,
//   - the gcd dependence test vs the math + a box search , and the loop
//     distribution cuts ( exact forced / unforced ) ,
//   - the critical path list schedule ( dependency , resource and
//     unschedulable invariants ) and the recurrence mii vs a brute simple
//     cycle enumeration ,
//   - the difference constraints vs a dense Bellman Ford , the bound
//     satisfaction + maximality , and the negative cycle witness walk ,
//   - block frequencies vs a dense reference and the chain layout
//     permutation + determinism ,
//   - the live range splitting : the replayed cuts fit the register budget
//     and cover every use ,
//   - the shrink wrapping : every walked path keeps the hold discipline (
//     uses held , clobbers unheld , no leaks ) ,
//   - the known / demanded bits engines : known bits never disagree with a
//     concrete run , and masking the non demanded bits of every read does
//     not change a single print ,
//   - the fixed width integers ( 64 vs native , 128 vs __int128 , 256 vs a
//     schoolbook reference ) and the dynamic width span view against the
//     same references , plus the ascii round trips .
//   - the dijkstra family ( s26 ) : the parent returning variants vs
//     Bellman Ford ( every parent edge tight ) , the events kernel 's
//     settle / drop / select / stale / hit stream ( the settle order non
//     decreasing , exactly one tight hit per reachable non entry node ) ,
//     the early exit at the first entry event , the reweight wrapper
//     ( zero potentials identical , {0,1} potentials telescope :
//     d'[v] == d[v] + p[v] - p[entry] ) and the A star path ( the walked
//     path length equals the reference shortest distance ) ;
//   - the dependency graph family ( s27 ) : the uni graph 's Kahn waves
//     ( the wave count is the DAG height + 1 ) , the cycle taint set ,
//     the three dynamic make_edge cases ( the premature completion
//     contract ) , the unsafe variant 's free list recycling rounds ,
//     the bidirectional signal graph 's seed set + convergence , and the
//     event driven graph 's per wave event accounting ;
//   - the dot printer ( s28 ) : the node declarations and the edge
//     multiset round trip back out of the printed graph ( skipped under
//     gcc 's ubsan , see below ) ;
//   - the disjoint set union ( s29 ) : random find / unite sequences vs
//     the naive reference partition ( the ranked and the rankless
//     variants ) ;
//   - the graph edge ordering kernels + the regalloc compact linear scan
//     ( s30 ) : trim keeps exactly the comp satisfied edges in row order ,
//     organize sorts each row per the comparator with the multiset
//     preserved , and the compact linear scan assigns every range once
//     with no overlapping conflict and no register overflow .
//
// run : graph_fuzz [--iters N] [--seconds T] [--seed S] [--quiet]

// ------------------------------------------------------------------
// converted to a header test ( mjz_lib/graph/test/ ) from
// tests/fuzz/graph_fuzz.cpp : the program body is verbatim ; only the include
// paths moved and the file 's main ( ) became run_graph_fuzz_impl ( ) inside
// graph_fuzz_detail_ns . running the test :
//   include this header and call mjz::graph_ns::test_ns::run_graph_fuzz( )  (
//   returns 0 on pass ) .
// the 30-section fuzz harness ; the counters reset at every call ;
// run_graph_fuzz ( argc , argv ) keeps the command line verbatim
// ( --iters , --seconds , --seed , --quiet ) and the ( iters , seed ,
// quiet , seconds ) overload is the plain-call form .
// ------------------------------------------------------------------

#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_FILE_

#include "../../cmdline.hpp"
#include "ssa_pipeline.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <set>
#include <string>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

namespace fuzz_ns {

static uint64_t g_checks = 0;
static uint64_t g_fails = 0;
static bool g_quiet = false;

// the directed state space for the deps family drivers : the three
// state client enum with the invalid cap ( namespace scope — a
// function local enum template argument has no linkage ) .
enum class fuzz_dst_e : uint8_t { s0, s1, s2, max_invalid_v };

// the lib 's constexpr format machinery does not compile under gcc 's
// -fsanitize=undefined ( constant evaluation of the format parser goes
// non constant there ) , so the dot printer section ( the only section
// that formats through the lib ) is skipped under a ubsan build . asan
// only and the plain builds run it .
#if defined(__SANITIZE_UNDEFINED__) ||                                         \
    (defined(__has_feature) && __has_feature(undefined_behavior_sanitizer))
#define MJZ_FUZZ_UBSAN_ 1
#else
#define MJZ_FUZZ_UBSAN_ 0
#endif

static void fail(const char *what, uint64_t seed) {
  g_fails++;
  std::printf("FUZZ FAIL [%s] seed %llu\n", what, (unsigned long long)seed);
}

// ---------- the division magic as the fuzzer 's own / and % ----------
struct div_magic_fuzzer_t {
  uint64_t checked = 0;
  uint64_t failed = 0;
  uint64_t mod(uint64_t x, uint64_t d, uint64_t seed) {
    if (!d)
      return 0;
    auto magic = make_division_magic<version_t{}, 64>(~uint64_t(0), d);
    using wide = typename decltype(magic)::wide_uint_t;
    const wide prod = wide(x) * magic.magic_multiplier;
    const wide rem =
        ((prod & ((wide(1) << magic.fraction_shift) - wide(1))) * wide(d)) >>
        magic.fraction_shift;
    const uint64_t r = uint64_t(rem);
    const uint64_t q = uint64_t(prod >> magic.fraction_shift);
    checked += 2;
    if (r != x % d || q != x / d) {
      failed++;
      fail("div-magic-mod", seed);
    }
    return r;
  }
  uint64_t div_q_only(uint64_t x, uint64_t d, uint64_t seed) {
    if (!d)
      return 0;
    auto magic = make_division_magic<version_t{}, 64>(~uint64_t(0), d, true,
                                                      uint64_t(0), true);
    using wide = typename decltype(magic)::wide_uint_t;
    const wide prod =
        wide(x >> magic.dividend_pre_shift) * magic.magic_multiplier;
    const uint64_t q =
        uint64_t(prod >> (magic.fraction_shift - magic.dividend_pre_shift));
    checked++;
    if (q != x / d) {
      failed++;
      fail("div-magic-q-only", seed);
    }
    return q;
  }
};
static div_magic_fuzzer_t g_div{};

// the wide integer checks ( the lib 's own unsigned integers ) :
// quotient-only magic vs the lib 's own long division operator .
static void fuzz_wide_division(std::mt19937_64 &rng, uint64_t seed) {
  if (g_div.mod(rng(), 2, seed) == 0) {
    using U = uintN_t<version_t{}, 128>;
    U x{};
    U d{};
    for (int w = 0; w < 2; ++w) {
      x.nth_word(w) = rng();
      d.nth_word(w) = rng();
    }
    if (d == U{})
      d = d + U(1);
    x = x % d + U(1);
    auto magic = make_division_magic<version_t{}, 128>(x, d, true, U(0), true);
    using W = typename decltype(magic)::wide_uint_t;
    const W prod = W(x >> magic.dividend_pre_shift) * magic.magic_multiplier;
    const W q = prod >> (magic.fraction_shift - magic.dividend_pre_shift);
    g_div.checked++;
    if (U(q) != x / d)
      fail("uint128-q-only", seed);
  } else {
    using U = uintN_t<version_t{}, 256>;
    U x{};
    U d{};
    for (int w = 0; w < 4; ++w) {
      x.nth_word(w) = rng();
      d.nth_word(w) = rng();
    }
    if (d == U{})
      d = d + U(1);
    x = x % d + U(1);
    auto magic = make_division_magic<version_t{}, 256>(x, d, true, U(0), true);
    using W = typename decltype(magic)::wide_uint_t;
    const W prod = W(x >> magic.dividend_pre_shift) * magic.magic_multiplier;
    const W q = prod >> (magic.fraction_shift - magic.dividend_pre_shift);
    g_div.checked++;
    if (U(q) != x / d)
      fail("uint256-q-only", seed);
  }
}

// ---------- independent references ( no lib code ) ----------
struct ref_dominators_t {
  std::vector<uintlen_t> idom{};
  std::vector<uintlen_t> order{};
  uintlen_t root{};

  ref_dominators_t(const std::vector<std::vector<uintlen_t>> &succs,
                   const std::vector<uintlen_t> &entries) {
    const uintlen_t n = uintlen_t(succs.size());
    root = n;
    std::vector<std::vector<uintlen_t>> ext(succs);
    ext.push_back(entries);
    // reverse postorder from the virtual root
    std::vector<uintlen_t> post{};
    std::vector<uint8_t> visited(n + 1, 0);
    std::vector<std::pair<uintlen_t, uintlen_t>> frame{{root, 0}};
    visited[root] = 1;
    while (!frame.empty()) {
      auto &[node, i] = frame.back();
      if (i < ext[size_t(node)].size()) {
        const uintlen_t next = ext[size_t(node)][size_t(i++)];
        if (next <= n && !visited[next]) {
          visited[next] = 1;
          frame.emplace_back(next, 0);
        }
      } else {
        post.push_back(node);
        frame.pop_back();
      }
    }
    order.assign(post.rbegin(), post.rend());
    idom.assign(n + 1, uintlen_t(-1));
    idom[root] = root;
    std::vector<std::vector<uintlen_t>> preds(n + 1);
    for (uintlen_t u = 0; u <= n; ++u)
      for (uintlen_t v : ext[size_t(u)])
        preds[size_t(v)].push_back(u);
    std::vector<uintlen_t> pos(n + 1, uintlen_t(-1));
    for (uintlen_t i = 0; i < order.size(); ++i)
      pos[size_t(order[i])] = i;
    bool changed = true;
    while (changed) {
      changed = false;
      for (uintlen_t o = 0; o < order.size(); ++o) {
        const uintlen_t b = order[o];
        if (b == root)
          continue;
        uintlen_t new_idom = uintlen_t(-1);
        for (uintlen_t p : preds[size_t(b)]) {
          if (idom[size_t(p)] == uintlen_t(-1))
            continue;
          if (new_idom == uintlen_t(-1)) {
            new_idom = p;
            continue;
          }
          uintlen_t f1 = new_idom;
          uintlen_t f2 = p;
          while (f1 != f2) {
            while (pos[size_t(f1)] > pos[size_t(f2)])
              f1 = idom[size_t(f1)];
            while (pos[size_t(f2)] > pos[size_t(f1)])
              f2 = idom[size_t(f2)];
          }
          new_idom = f1;
        }
        if (new_idom != uintlen_t(-1) && idom[size_t(b)] != new_idom) {
          idom[size_t(b)] = new_idom;
          changed = true;
        }
      }
    }
  }
  bool dominates(uintlen_t a, uintlen_t b) const {
    uintlen_t runner = b;
    while (runner != uintlen_t(-1)) {
      if (runner == a)
        return true;
      if (idom[size_t(runner)] == runner)
        return false; // a root ( self idom ) : stop
      runner = idom[size_t(runner)];
    }
    return false;
  }
  bool strict_dominates(uintlen_t a, uintlen_t b) const {
    return a != b && dominates(a, b);
  }
};

// the reference renaming ( recursive dom tree walk ) .
struct ref_rename_t {
  std::map<std::pair<uintlen_t, uintlen_t>, uintlen_t> read_reach{};
  std::map<std::pair<uintlen_t, uintlen_t>, uintlen_t> phi_operand{};
  std::map<uintlen_t, uintlen_t> phi_entry{};

  void run(const pi_func_t &f, const ref_dominators_t &ref) {
    const uintlen_t n = f.node_count;
    std::vector<std::vector<uintlen_t>> children(size_t(n) + 1);
    for (uintlen_t b = 0; b < n; ++b) {
      const uintlen_t d = ref.idom[size_t(b)];
      if (d != uintlen_t(-1) && d != b && d <= n)
        children[size_t(d)].push_back(b);
    }
    std::vector<std::vector<uintlen_t>> var_stack(size_t(f.var_count));
    std::vector<std::vector<uintlen_t>> phi_row{size_t(n)};
    for (uintlen_t b = 0; b < n; ++b)
      for (uintlen_t phi : f.phis_f.index_range()[b])
        phi_row[size_t(b)].push_back(phi);
    for (uintlen_t root = 0; root < n; ++root) {
      // roots : entries hang off the virtual root ( idom == n ) , single
      // entry graphs self root ( idom == b ) .
      const uintlen_t my_idom = ref.idom[size_t(root)];
      if (my_idom != root && my_idom != ref.root)
        continue;
      std::function<void(uintlen_t)> visit = [&](uintlen_t b) noexcept {
        for (uintlen_t phi : phi_row[size_t(b)]) {
          const uintlen_t var = f.phi_var(phi);
          const uintlen_t reach = var_stack[size_t(var)].empty()
                                      ? uintlen_t(-1)
                                      : var_stack[size_t(var)].back();
          phi_entry[phi] = reach;
          var_stack[size_t(var)].push_back(f.phi_source(phi));
        }
        for (uintlen_t e = 0; e < f.events[b].size(); ++e) {
          const pi_event_t &ev = f.events[b][e];
          if (ev.reads)
            read_reach[{b, e}] = var_stack[size_t(ev.var)].empty()
                                     ? uintlen_t(-1)
                                     : var_stack[size_t(ev.var)].back();
          if (ev.writes)
            var_stack[size_t(ev.var)].push_back(ev.source);
        }
        const auto &row = f.succs_f.range()[b];
        for (uintlen_t i = 0; i < row.size(); ++i) {
          const uintlen_t to = row[i];
          const uintlen_t se =
              uintlen_t(f.succs_f.basic_index_range()[b].i) + i;
          const uintlen_t pe = f.succ_to_pred[se];
          for (uintlen_t phi : phi_row[size_t(to)]) {
            const uintlen_t var = f.phi_var(phi);
            phi_operand[{phi, pe}] = var_stack[size_t(var)].empty()
                                         ? uintlen_t(-1)
                                         : var_stack[size_t(var)].back();
          }
        }
        for (uintlen_t child : children[size_t(b)])
          visit(child);
        // pop in REVERSE push order : the writes ( reversed ) then the
        // phis ( reversed ) .
        for (uintlen_t e = uintlen_t(f.events[b].size()); e-- > 0;) {
          const pi_event_t &ev = f.events[b][e];
          if (ev.writes)
            var_stack[size_t(ev.var)].pop_back();
        }
        for (uintlen_t k = phi_row[size_t(b)].size(); k-- > 0;)
          var_stack[size_t(f.phi_var(phi_row[size_t(b)][k]))].pop_back();
      };
      visit(root);
    }
  }
};

// ---------- the random program ----------
struct fuzz_cfg_t {
  pi_func_t func{};
  std::vector<std::vector<uintlen_t>> raw_succs{};
  std::vector<uintlen_t> entries{};
  uint64_t seed{};
};

static fuzz_cfg_t make_random_cfg(std::mt19937_64 &rng, uint64_t seed) {
  fuzz_cfg_t c{};
  c.seed = seed;
  const uintlen_t n = uintlen_t(2 + g_div.mod(rng(), 11, seed)); // 2..12
  const uintlen_t entry_count = uintlen_t(1 + g_div.mod(rng(), 3, seed));
  const bool classes = (g_div.mod(rng(), 4, seed) == 0);
  const bool want_dups = (g_div.mod(rng(), 2, seed) == 0);
  const bool allow_self = (g_div.mod(rng(), 3, seed) == 0);
  c.raw_succs.assign(n, {});
  c.entries.clear();
  for (uintlen_t i = 0; i < entry_count; ++i)
    c.entries.push_back(uintlen_t(g_div.mod(rng(), n, seed)));
  for (uintlen_t from = 0; from < n; ++from) {
    const uintlen_t out_count = uintlen_t(g_div.mod(rng(), 5, seed));
    for (uintlen_t i = 0; i < out_count; ++i) {
      uintlen_t to = uintlen_t(g_div.mod(rng(), n, seed));
      if (to == from && !allow_self)
        to = (to + 1) % n;
      c.raw_succs[from].push_back(to);
      if (want_dups && g_div.mod(rng(), 6, seed) == 0)
        c.raw_succs[from].push_back(to);
    }
  }
  pi_func_t &f = c.func;
  f.node_count = n;
  f.succs = c.raw_succs;
  f.entries = c.entries;
  f.var_count = uintlen_t(1 + g_div.mod(rng(), 4, seed));
  if (classes) {
    f.class_count_v = 2;
    const uintlen_t landing = uintlen_t(g_div.mod(rng(), n, seed));
    f.edge_class_of = [landing](uintlen_t, uintlen_t to) {
      return to == landing ? 1u : 0u;
    };
  }
  f.events.assign(n, {});
  uintlen_t source_id = 0;
  // every entry defines every variable first : the generated programs have
  // no undefined reads on reachable paths ( the uninitialized-on-some-paths
  // machinery has its own dedicated tests ) , so the constant propagation
  // soundness oracle is well defined ( undef phi operands would be
  // " any value " under the LLVM convention the lib implements ) .
  {
    std::set<uintlen_t> entry_set(c.entries.begin(), c.entries.end());
    for (uintlen_t entry : entry_set)
      for (uintlen_t v = 0; v < f.var_count; ++v) {
        pi_event_t e{};
        e.source = source_id++;
        e.var = v;
        e.reads = false;
        e.writes = true;
        e.op = op_const_v;
        e.k = rng() % 100;
        f.events[entry].push_back(e);
      }
  }
  for (uintlen_t b = 0; b < n; ++b) {
    const uintlen_t count = uintlen_t(g_div.mod(rng(), 5, seed));
    for (uintlen_t i = 0; i < count; ++i) {
      pi_event_t e{};
      e.source = source_id++;
      e.var = uintlen_t(g_div.mod(rng(), f.var_count, seed));
      const uint32_t kind = uint32_t(g_div.mod(rng(), 100, seed));
      if (kind < 45) {
        e.reads = false;
        e.writes = true;
        e.op = op_const_v;
        e.k = rng() % 100;
      } else if (kind < 75) {
        e.reads = true;
        e.writes = true;
        e.op = op_copy_v;
      } else if (kind < 90) {
        e.reads = true;
        e.writes = true;
        e.op = op_add_v;
        e.k = rng() % 13;
      } else if (kind < 97) {
        e.reads = true;
        e.writes = false;
        e.op = op_print_v;
      } else {
        e.reads = true;
        e.writes = false;
        e.op = op_branch_v;
      }
      f.events[b].push_back(e);
    }
  }
  f.build();
  return c;
}

// ---------- the optimization kernel fuzz helpers ----------
struct fuzz_graph_t {
  std::vector<std::vector<uintlen_t>> succs{};
  std::vector<uintlen_t> entries{};
  treversal_result_t<pi_version_v> succs_f{}, preds_f{};
  uintlen_t n{};
};

static fuzz_graph_t make_fuzz_graph(std::mt19937_64 &rng, uint64_t seed,
                                    uintlen_t n_min, uintlen_t n_max,
                                    uintlen_t max_out) {
  fuzz_graph_t g{};
  g.n = uintlen_t(n_min + g_div.mod(rng(), n_max - n_min + 1, seed));
  g.succs.assign(g.n, {});
  for (uintlen_t from = 0; from < g.n; ++from) {
    const uintlen_t out = uintlen_t(g_div.mod(rng(), max_out + 1, seed));
    for (uintlen_t i = 0; i < out; ++i)
      g.succs[from].push_back(uintlen_t(g_div.mod(rng(), g.n, seed)));
  }
  g.entries.push_back(0);
  if (g.n > 1 && g_div.mod(rng(), 3, seed) == 0)
    g.entries.push_back(uintlen_t(1 + g_div.mod(rng(), g.n - 1, seed)));
  g.succs_f = make_basic_forest<pi_version_v>(g.succs);
  g.preds_f = g.succs_f.make_inv(g.n);
  return g;
}

// the slow reference lazy code motion : per expression scalars , the same
// equations written out one expression at a time ( a different shape than the
// packed word rows of the kernel ) .
static void ref_lcm(const fuzz_graph_t &g,
                    const std::vector<std::vector<uint8_t>> &antloc,
                    const std::vector<std::vector<uint8_t>> &transp,
                    uintlen_t expr_count,
                    std::set<std::pair<uintlen_t, uintlen_t>> &ins,
                    std::set<std::pair<uintlen_t, uintlen_t>> &del) {
  const uintlen_t n = g.n;
  std::vector<uint8_t> is_entry(n, 0);
  for (uintlen_t e : g.entries)
    is_entry[e] = 1;
  auto grid = [&](std::vector<std::vector<uint8_t>> & m) noexcept -> auto & {
    m.assign(n, std::vector<uint8_t>(expr_count, 0));
    return m;
  };
  std::vector<std::vector<uint8_t>> antin, antout, avin, avout, earliest,
      laterin, laterout, insert, finalin, finalout;
  grid(antin), grid(antout), grid(avin), grid(avout), grid(earliest),
      grid(laterin), grid(laterout), grid(insert), grid(finalin),
      grid(finalout);
  for (uintlen_t b = 0; b < n; ++b)
    for (uintlen_t e = 0; e < expr_count; ++e) {
      antin[b][e] = antout[b][e] = avin[b][e] = avout[b][e] = 1;
      laterin[b][e] = laterout[b][e] = 1;
      finalout[b][e] = 1; // the vacuous / optimistic init ( the kernel 's )
    }
  for (bool changed = true; changed;) {
    changed = false;
    for (uintlen_t b = n; b-- > 0;)
      for (uintlen_t e = 0; e < expr_count; ++e) {
        uint8_t meet = 0;
        if (!g.succs[b].empty()) {
          meet = 1;
          for (uintlen_t s : g.succs[b])
            meet &= antin[s][e];
        }
        if (antout[b][e] != meet)
          antout[b][e] = meet, changed = true;
        const uint8_t next =
            uint8_t(antloc[b][e] | (transp[b][e] & antout[b][e]));
        if (antin[b][e] != next)
          antin[b][e] = next, changed = true;
      }
  }
  for (bool changed = true; changed;) {
    changed = false;
    for (uintlen_t b = 0; b < n; ++b)
      for (uintlen_t e = 0; e < expr_count; ++e) {
        uint8_t meet = 0;
        if (is_entry[b])
          meet = 0;
        else if (!g.preds_f.range()[b].empty()) {
          meet = 1;
          for (uintlen_t p : g.preds_f.range()[b])
            meet &= avout[p][e];
        } else
          meet = 1;
        if (avin[b][e] != meet)
          avin[b][e] = meet, changed = true;
        const uint8_t next =
            uint8_t((avin[b][e] | antloc[b][e]) & transp[b][e]);
        if (avout[b][e] != next)
          avout[b][e] = next, changed = true;
      }
  }
  for (uintlen_t b = 0; b < n; ++b)
    for (uintlen_t e = 0; e < expr_count; ++e)
      earliest[b][e] = uint8_t(antin[b][e] & (1 - avin[b][e]));
  for (bool changed = true; changed;) {
    changed = false;
    for (uintlen_t b = 0; b < n; ++b)
      for (uintlen_t e = 0; e < expr_count; ++e) {
        uint8_t meet = 0;
        if (is_entry[b])
          meet = 0;
        else if (!g.preds_f.range()[b].empty()) {
          meet = 1;
          for (uintlen_t p : g.preds_f.range()[b])
            meet &= uint8_t(earliest[p][e] | laterout[p][e]);
        } else
          meet = 1;
        if (laterin[b][e] != meet)
          laterin[b][e] = meet, changed = true;
        const uint8_t next =
            uint8_t((laterin[b][e] & transp[b][e]) | antloc[b][e]);
        if (laterout[b][e] != next)
          laterout[b][e] = next, changed = true;
      }
  }
  for (uintlen_t b = 0; b < n; ++b)
    for (uintlen_t e = 0; e < expr_count; ++e)
      insert[b][e] =
          uint8_t(antin[b][e] & (1 - laterin[b][e]) & (1 - antloc[b][e]));
  for (bool changed = true; changed;) {
    changed = false;
    for (uintlen_t b = 0; b < n; ++b)
      for (uintlen_t e = 0; e < expr_count; ++e) {
        uint8_t meet = 0;
        if (is_entry[b])
          meet = 0;
        else if (!g.preds_f.range()[b].empty()) {
          meet = 1;
          for (uintlen_t p : g.preds_f.range()[b])
            meet &= finalout[p][e];
        } else
          meet = 1;
        finalin[b][e] = uint8_t(meet | insert[b][e]);
        const uint8_t next =
            uint8_t((finalin[b][e] | antloc[b][e]) & transp[b][e]);
        if (finalout[b][e] != next)
          finalout[b][e] = next, changed = true;
      }
  }
  for (uintlen_t b = 0; b < n; ++b)
    for (uintlen_t e = 0; e < expr_count; ++e) {
      if (insert[b][e])
        ins.insert({b, e});
      if (antloc[b][e] & finalin[b][e])
        del.insert({b, e});
    }
}

// the counted event : one event per passively triggered id per wave ,
// every event ignites , joins and defuses exactly once ( the event driven
// dependency graph 's accounting oracle , section s27 ) .
struct counted_event_t {
  using prev_states_t =
      previous_states_t<pi_version_v, states_ns::states_e::max_invalid_v>;
  prev_states_t sig{};
  static inline uintlen_t created = 0, ignites = 0, joins = 0, defuses = 0;
  counted_event_t(prev_states_t s, uintlen_t) noexcept : sig(s) { created++; }
  void ignite(uintlen_t) noexcept { ignites++; }
  void join(uintlen_t) noexcept { joins++; }
  void defuse(auto &self, uintlen_t) noexcept {
    defuses++;
    self.defuse(sig.id, self.resolved_state_v,
                basic_dependency_graph_flags_e::bidirectional);
  }
};

// ---------- one fuzz iteration ----------
static void fuzz_iteration(std::mt19937_64 &rng, uint64_t seed) {
  std::printf("  [cfg]\n");
  fuzz_cfg_t c = make_random_cfg(rng, seed);
  const pi_func_t &f = c.func;
  const uintlen_t n = f.node_count;
  const uintlen_t first_entry = c.entries.empty() ? 0 : c.entries.front();

  std::printf("  [s1]\n");
  // 1. dominators ( multi entry ) vs reference
  ref_dominators_t ref(c.raw_succs, c.entries);
  {
    auto idoms =
        calculate_dominators_from_entries<pi_version_v>(c.entries, f.succs_f);
    idoms.resize(n); // drop the synthetic root entry
    for (uintlen_t b = 0; b < n; ++b) {
      uintlen_t want = uintlen_t(-1);
      if (ref.idom[size_t(b)] != uintlen_t(-1))
        want = (ref.idom[size_t(b)] == ref.root)
                   ? b // the virtual root : a real root
                   : ref.idom[size_t(b)];
      if (idoms[b] != want)
        fail("dominators-multi-entry", seed);
      g_checks++;
    }
  }
  std::printf("  [s2]\n");
  // 2. dominators through the lib 's own dominance intervals
  {
    auto [dom_begin, dom_end] =
        calculate_dominance_intervals_given_dominators_and_forest<pi_version_v>(
            f.dom_forest_, f.idoms_);
    for (uintlen_t a = 0; a < n; ++a) {
      for (uintlen_t b = 0; b < n; ++b) {
        if (f.idoms_[a] == uintlen_t(-1) || f.idoms_[b] == uintlen_t(-1))
          continue;
        const bool via_intervals = dom_begin[a] != 0 && dom_begin[b] != 0 &&
                                   dom_begin[a] <= dom_begin[b] &&
                                   dom_end[a] >= dom_end[b];
        bool via_chain = false;
        uintlen_t runner = b;
        while (runner != uintlen_t(-1)) {
          if (runner == a) {
            via_chain = true;
            break;
          }
          if (f.idoms_[runner] == runner)
            break; // a root : stop
          runner = f.idoms_[runner];
        }
        if (via_intervals != via_chain)
          fail("dominance-intervals", seed);
        g_checks++;
      }
    }
  }
  std::printf("  [s3]\n");
  // 3. phi placement vs the brute force IDF closure
  // ( y in DF(x) iff x dominates some PREDECESSOR p of y and x does not
  //   strictly dominate y )
  {
    std::vector<std::vector<uintlen_t>> preds{size_t(n)};
    for (uintlen_t u = 0; u < n; ++u)
      for (uintlen_t v : c.raw_succs[size_t(u)])
        preds[size_t(v)].push_back(u);
    std::vector<std::set<uintlen_t>> ref_phi(size_t(f.var_count));
    for (uintlen_t v = 0; v < f.var_count; ++v) {
      std::set<uintlen_t> writes;
      for (uintlen_t b = 0; b < n; ++b)
        for (const pi_event_t &e : f.events[b])
          if (e.writes && e.var == v)
            writes.insert(b);
      std::set<uintlen_t> closure;
      std::set<uintlen_t> work(writes);
      while (!work.empty()) {
        const uintlen_t x = *work.begin();
        work.erase(work.begin());
        for (uintlen_t y = 0; y < n; ++y) {
          bool in_df = false;
          for (uintlen_t p : preds[size_t(y)])
            if (ref.dominates(x, p) && !ref.strict_dominates(x, y))
              in_df = true;
          if (!in_df)
            continue;
          if (!closure.count(y)) {
            closure.insert(y);
            work.insert(y);
          }
        }
      }
      ref_phi[size_t(v)] = closure;
    }
    std::vector<std::set<uintlen_t>> got_phi(size_t(f.var_count));
    for_each_phi_block_of_var<pi_version_v>(
        f.df_, f.write_blocks_f, [&](uintlen_t var, uintlen_t block) noexcept {
          if (var < f.var_count)
            got_phi[size_t(var)].insert(block);
        });
    for (uintlen_t v = 0; v < f.var_count; ++v) {
      if (got_phi[size_t(v)] != ref_phi[size_t(v)]) {
        fail("phi-placement", seed);
        if (std::getenv("FUZZ_DUMP")) {
          std::printf("  var %u : nodes %u vars %u\n", unsigned(v), unsigned(n),
                      unsigned(f.var_count));
          std::printf("  succs :");
          for (uintlen_t b = 0; b < n; ++b) {
            std::printf(" B%u:{", unsigned(b));
            for (uintlen_t t : c.raw_succs[size_t(b)])
              std::printf("%u,", unsigned(t));
            std::printf("}");
          }
          std::printf("\n  entries :");
          for (uintlen_t e : c.entries)
            std::printf(" %u", unsigned(e));
          std::printf("\n  idoms(lib) :");
          for (uintlen_t b = 0; b < n; ++b)
            std::printf(" %d", int(f.idoms_[b]));
          std::printf("\n  ref idom :");
          for (uintlen_t b = 0; b < n; ++b)
            std::printf(" %d", int(ref.idom[size_t(b)]));
          std::printf("\n  writes of var %u :", unsigned(v));
          for (uintlen_t b = 0; b < n; ++b)
            for (const pi_event_t &e : f.events[b])
              if (e.writes && e.var == v)
                std::printf(" B%u", unsigned(b));
          std::printf("\n  ref phi :");
          for (uintlen_t b : ref_phi[size_t(v)])
            std::printf(" %u", unsigned(b));
          std::printf("\n  got phi :");
          for (uintlen_t b : got_phi[size_t(v)])
            std::printf(" %u", unsigned(b));
          std::printf("\n  DF(lib) :");
          for (uintlen_t x = 0; x < n; ++x) {
            std::printf(" B%u:{", unsigned(x));
            for (uintlen_t y : f.df_.range()[x])
              std::printf("%u,", unsigned(y));
            std::printf("}");
          }
          std::printf("\n");
        }
      }
      g_checks++;
    }
  }
  std::printf("  [s4]\n");
  // 4. rename vs the reference renaming
  ref_rename_t rr{};
  rr.run(f, ref);
  for (uintlen_t b = 0; b < n; ++b)
    for (uintlen_t e = 0; e < f.events[b].size(); ++e) {
      if (!f.events[b][e].reads)
        continue;
      auto it = rr.read_reach.find({b, e});
      const uintlen_t want =
          (it == rr.read_reach.end()) ? uintlen_t(-1) : it->second;
      if (f.read_reach_of(b, e) != want)
        fail("rename-read", seed);
      g_checks++;
    }
  std::printf("  [s5]\n");
  // 5. exact edge -> phi operand correspondence ( duplicates included )
  for (const auto &[key, count] : f.slot_fire_count) {
    if (count != 1)
      fail("phi-operand-correspondence", seed);
    g_checks++;
  }
  for (uintlen_t b = 0; b < n; ++b) {
    for (uintlen_t phi : f.phis_f.index_range()[b])
      for (uintlen_t pe : f.preds_f.index_range()[b]) {
        const uintlen_t from = f.preds_f.edges[pe];
        auto it = rr.phi_operand.find({phi, pe});
        const uintlen_t want =
            (it == rr.phi_operand.end()) ? uintlen_t(-1) : it->second;
        const uintlen_t got = f.phi_operand_of(phi, pe);
        const bool unreachable_pred = f.idoms_[from] == uintlen_t(-1);
        if (!unreachable_pred && got != want)
          fail("rename-phi-operand", seed);
        if (unreachable_pred && got != uintlen_t(-1))
          fail("rename-phi-operand-unreachable", seed);
        g_checks++;
      }
  }
  std::printf("  [s6]\n");
  // 6. uninitialized on some paths : no false positives
  {
    std::vector<std::tuple<uintlen_t, uintlen_t, uintlen_t>> reads{};
    std::vector<uintlen_t> scratch{};
    for_each_maybe_uninitialized_read<pi_version_v>(
        scratch, f.var_count, f.source_count, f.source_count, f.idoms_,
        f.dom_forest_, f.succs_f, f.preds_f, f.succ_to_pred, f.phis_f, f.events,
        [&](uintlen_t, uintlen_t event, uintlen_t block, uintlen_t) noexcept {
          reads.emplace_back(event, 0, block);
        },
        [](uintlen_t, uintlen_t, uintlen_t, uintlen_t, uintlen_t, uintlen_t,
           uintlen_t) noexcept {},
        [](uintlen_t, uintlen_t, uintlen_t) noexcept {});
    for (const auto &[event, marker, block] : reads) {
      std::ignore = marker;
      std::ignore = block;
      auto it = rr.read_reach.find({block, event});
      const uintlen_t want =
          (it == rr.read_reach.end()) ? uintlen_t(-1) : it->second;
      if (want != uintlen_t(-1))
        fail("uninit-read-false-positive", seed);
      g_checks++;
    }
  }
  std::printf("  [s7]\n");
  // 7. SSA == destructed semantics on many paths
  {
    const auto edge_copies = f.destroy();
    std::vector<std::pair<uintlen_t, uint64_t>> ssa_prints, dst_prints;
    std::vector<uint64_t> ssa_values, dst_values;
    for (uint32_t policy = 0; policy < 5; ++policy) {
      const auto path = f.make_path(
          first_entry,
          [&](uintlen_t step, uintlen_t k) noexcept {
            return (policy * 11 + step * 7 + 1) % k;
          },
          40);
      f.eval_ssa(path, ssa_prints, ssa_values);
      f.eval_destructed(path, edge_copies, dst_prints, dst_values);
      if (ssa_prints != dst_prints)
        fail("destruct-semantics", seed);
      g_checks++;
    }
  }
  std::printf("  [s8]\n");
  // 8. constant propagation soundness on branching paths
  {
    std::map<uintlen_t, const_prop_value_t> values{};
    std::map<uintlen_t, bool> block_exec{}, edge_exec_map{};
    run_constant_propagation<pi_version_v>(
        f.succs_f, f.preds_f, f.succ_to_pred, f.phis_f, f.events,
        f.source_count, c.entries,
        [&](uintlen_t b, uintlen_t e) noexcept {
          return f.events[b][e].source;
        },
        [&](uintlen_t b, uintlen_t e) noexcept {
          return f.read_reach_of(b, e);
        },
        [&](uintlen_t phi, uintlen_t pe) noexcept {
          return f.phi_operand_of(phi, pe);
        },
        [&](uintlen_t b, uintlen_t e, uintlen_t,
            const_prop_value_t read) noexcept -> const_prop_value_t {
          const pi_event_t &ev = f.events[b][e];
          switch (ev.op) {
          case op_const_v:
            return const_prop_value_t{const_prop_const_v, ev.k};
          case op_add_v:
            if (read.kind == const_prop_const_v)
              return const_prop_value_t{const_prop_const_v, read.value + ev.k};
            if (read.kind == const_prop_top_v)
              return const_prop_value_t{const_prop_top_v, 0};
            return const_prop_value_t{const_prop_over_v, 0};
          default:
            return read;
          }
        },
        [&](uintlen_t b, auto &&value_of_source) noexcept -> uintlen_t {
          const uintlen_t src = f.branch_source_of_block[b];
          if (src == uintlen_t(-1))
            return ~uintlen_t(0); // no branch : every out edge
          const const_prop_value_t v = value_of_source(src);
          // fold only the 2-way branches ( the interpreter folds those too
          // too ) ; a const condition on a wider branch leaves every out
          // edge executable , a top condition none ( until it settles ) .
          if (v.kind == const_prop_const_v) {
            if (std::ranges::size(f.succs_f.range()[b]) == 2)
              return uintlen_t(1) << (v.value & 1u);
            return ~uintlen_t(0);
          }
          return 0;
        },
        [&](uintlen_t s, const_prop_value_t v) noexcept { values[s] = v; },
        [&](uintlen_t b, bool x) noexcept { block_exec[b] = x; },
        [&](uintlen_t se, bool x) noexcept { edge_exec_map[se] = x; });
    for (uint32_t policy = 0; policy < 3; ++policy) {
      const auto path = f.make_branching_path(
          first_entry,
          [&](uintlen_t step, uintlen_t k) noexcept {
            return (policy * 5 + step) % k;
          },
          32);
      // only fully prop-executable paths are comparable ( the prop has
      // not resolved a top-valued branch , so its out edges stay dead
      // until the condition settles ) :
      bool fully_executable = true;
      for (uintlen_t i = 0; i < path.blocks.size(); ++i) {
        if (!block_exec.count(path.blocks[i]) || !block_exec[path.blocks[i]])
          fully_executable = false;
        const uintlen_t out_edge = path.out_edges[i];
        if (out_edge != uintlen_t(-1) &&
            (!edge_exec_map.count(out_edge) || !edge_exec_map[out_edge]))
          fully_executable = false;
      }
      if (!fully_executable)
        continue;
      std::vector<std::pair<uintlen_t, uint64_t>> prints{};
      std::vector<uint64_t> vals{};
      f.eval_ssa(path, prints, vals);
      for (uintlen_t i = 0; i < path.blocks.size(); ++i) {
        const uintlen_t block = path.blocks[i];
        for (const pi_event_t &ev : f.events[block]) {
          // print events do not store values in the interpreter ; their
          // read value is checked through the defining event instead .
          if (ev.op == op_print_v)
            continue;
          auto it = values.find(ev.source);
          if (it == values.end() || it->second.kind != const_prop_const_v)
            continue;
          if (vals[ev.source] != it->second.value) {
            fail("const-prop-soundness", seed);
            if (std::getenv("FUZZ_DUMP")) {
              const uintlen_t block2 = path.blocks[i];
              std::printf("  source %u ( op %u var %u k %llu ) in B%u : "
                          "predicted %llu actual %llu\n",
                          unsigned(ev.source), unsigned(ev.op),
                          unsigned(ev.var), (unsigned long long)ev.k,
                          unsigned(block2),
                          (unsigned long long)it->second.value,
                          (unsigned long long)vals[ev.source]);
              if (ev.reads) {
                const uintlen_t reach = f.read_reach_of(block2, 0);
                std::ignore = reach;
              }
              // dump every event and its predicted/actual value
              std::printf("  all events (b , e , src , op , var , read-reach "
                          ", predicted) :\n");
              for (uintlen_t b = 0; b < n; ++b)
                for (uintlen_t e = 0; e < f.events[b].size(); ++e) {
                  const pi_event_t &ev2 = f.events[b][e];
                  auto it2 = values.find(ev2.source);
                  std::printf("   B%u e%u : src %u op %u var %u reads %d reach "
                              "%d pred %s\n",
                              unsigned(b), unsigned(e), unsigned(ev2.source),
                              unsigned(ev2.op), unsigned(ev2.var),
                              int(ev2.reads), int(f.read_reach_of(b, e)),
                              (it2 != values.end() &&
                                       it2->second.kind == const_prop_const_v
                                   ? std::to_string(it2->second.value).c_str()
                                   : "-"));
                }
              std::printf("  phis :\n");
              for (uintlen_t b = 0; b < n; ++b) {
                for (uintlen_t phi : f.phis_f.index_range()[b]) {
                  std::printf("   B%u phi%u var%u :", unsigned(b),
                              unsigned(phi), unsigned(f.phi_var(phi)));
                  for (uintlen_t pe : f.preds_f.index_range()[b])
                    std::printf(" [from B%u]=%d", unsigned(f.preds_f.edges[pe]),
                                int(f.phi_operand_of(phi, pe)));
                  std::printf("\n");
                }
              }
              std::printf("  path :");
              for (uintlen_t b : path.blocks)
                std::printf(" %u", unsigned(b));
              std::printf("\n  entries :");
              for (uintlen_t e : c.entries)
                std::printf(" %u", unsigned(e));
              std::printf("\n  succs :");
              for (uintlen_t b = 0; b < n; ++b) {
                std::printf(" B%u:{", unsigned(b));
                for (uintlen_t t : c.raw_succs[size_t(b)])
                  std::printf("%u,", unsigned(t));
                std::printf("}");
              }
              std::printf("\n");
            }
          }
          g_checks++;
        }
      }
    }
  }
  std::printf("  [s9]\n");
  // 9. DCE against a reference liveness fixpoint
  {
    std::vector<uint8_t> live_source(size_t(f.source_count + f.phi_count()), 0);
    std::vector<uint8_t> live_event(size_t(f.source_count), 0);
    std::vector<uint8_t> live_phi(size_t(f.phi_count()), 0);
    auto mark = [&](uintlen_t source) noexcept {
      if (source == uintlen_t(-1) || source >= f.source_count + f.phi_count())
        return;
      if (live_source[size_t(source)])
        return;
      live_source[size_t(source)] = 1;
    };
    bool changed = true;
    while (changed) {
      changed = false;
      for (uintlen_t b = 0; b < n; ++b) {
        for (uintlen_t e = 0; e < f.events[b].size(); ++e) {
          const pi_event_t &ev = f.events[b][e];
          if (ev.op != op_print_v && !live_source[size_t(ev.source)])
            continue; // dead event : its reads keep nothing
          const uintlen_t before = live_source.size() + 0; // ( size is fixed )
          std::ignore = before;
          // becoming live
          if (!live_event[size_t(ev.source)]) {
            live_event[size_t(ev.source)] = 1;
            changed = true;
          }
          if (ev.reads)
            mark(f.read_reach_of(b, e));
        }
      }
      for (uintlen_t b = 0; b < n; ++b) {
        for (uintlen_t phi : f.phis_f.index_range()[b]) {
          if (!live_source[size_t(f.phi_source(phi))])
            continue;
          if (!live_phi[size_t(phi)]) {
            live_phi[size_t(phi)] = 1;
            changed = true;
          }
          for (uintlen_t pe : f.preds_f.index_range()[b])
            mark(f.phi_operand_of(phi, pe));
        }
      }
      // events become live when their write source is live
      for (uintlen_t s = 0; s < f.source_count; ++s) {
        if (!live_source[size_t(s)] || live_event[size_t(s)])
          continue;
        live_event[size_t(s)] = 1;
        changed = true;
      }
    }
    std::vector<uintlen_t> dead_events{};
    std::vector<uintlen_t> dead_phis{};
    eliminate_dead_code<pi_version_v>(
        f.succs_f, f.preds_f, f.phis_f, f.events, f.source_count,
        [&](uintlen_t b, uintlen_t e) noexcept {
          return f.events[b][e].op == op_print_v;
        },
        [&](uintlen_t b, uintlen_t e) noexcept {
          return f.read_reach_of(b, e);
        },
        [&](uintlen_t b, uintlen_t e) noexcept {
          return f.events[b][e].writes ? uintlen_t(f.events[b][e].source)
                                       : uintlen_t(-1);
        },
        [&](uintlen_t phi, uintlen_t pe) noexcept {
          return f.phi_operand_of(phi, pe);
        },
        [&](uintlen_t b, uintlen_t e) noexcept {
          // compare by SOURCE id ( the interpreter 's value keys ) , not
          // the global event id .
          dead_events.push_back(f.events[b][e].source);
        },
        [&](uintlen_t, uintlen_t phi, uintlen_t) noexcept {
          dead_phis.push_back(phi);
        },
        [](uintlen_t, uintlen_t) noexcept {});
    for (uintlen_t s = 0; s < f.source_count; ++s) {
      const bool got_dead = std::find(dead_events.begin(), dead_events.end(),
                                      s) != dead_events.end();
      if (got_dead == bool(live_event[size_t(s)])) {
        fail("dce-liveness", seed);
        if (std::getenv("FUZZ_DUMP")) {
          // find the event
          for (uintlen_t b = 0; b < n; ++b)
            for (uintlen_t e = 0; e < f.events[b].size(); ++e)
              if (f.events[b][e].source == s)
                std::printf(
                    "  src %u : B%u e%u op %u var %u reads %d "
                    "reach %d ref-live %d\n",
                    unsigned(s), unsigned(b), unsigned(e),
                    unsigned(f.events[b][e].op), unsigned(f.events[b][e].var),
                    int(f.events[b][e].reads), int(f.read_reach_of(b, e)),
                    int(live_event[size_t(s)]));
        }
      }
      g_checks++;
    }
    for (uintlen_t phi = 0; phi < f.phi_count(); ++phi) {
      const bool got_dead =
          std::find(dead_phis.begin(), dead_phis.end(), phi) != dead_phis.end();
      if (got_dead == bool(live_phi[size_t(phi)]))
        fail("dce-phi-liveness", seed);
      g_checks++;
    }
  }
  std::printf("  [s10]\n");
  // 10. live ranges + register allocation validity
  {
    std::vector<uintlen_t> head_counts(n, 0);
    treversal_result_t<pi_version_v> after_counts{};
    after_counts.nodes_index.assign(n, 0);
    for (uintlen_t b = 0; b < n; ++b) {
      after_counts.nodes_index[b] = f.event_begin[b];
      for (uintlen_t e = 0; e < f.events[b].size(); ++e)
        after_counts.edges.push_back(0);
    }
    auto plan = calculate_reflow_plan<pi_version_v>(head_counts, after_counts);
    std::vector<std::array<uintlen_t, 3>> ranges{};
    for_each_source_live_range<pi_version_v>(
        f.succs_f, f.preds_f, f.succ_to_pred, f.phis_f, f.events,
        f.source_count, plan,
        [&](uintlen_t b, uintlen_t e) noexcept {
          return f.read_reach_of(b, e);
        },
        [&](uintlen_t b, uintlen_t e) noexcept {
          return f.events[b][e].writes ? uintlen_t(f.events[b][e].source)
                                       : uintlen_t(-1);
        },
        [&](uintlen_t phi, uintlen_t pe) noexcept {
          return f.phi_operand_of(phi, pe);
        },
        [&](uintlen_t source, uintlen_t first, uintlen_t span) noexcept {
          ranges.push_back({source, first, span});
        });
    std::map<uintlen_t, std::pair<uintlen_t, uintlen_t>> assigned_of{};
    uintlen_t assigned_count = 0;
    assign_locations_linear_scan<pi_version_v>(
        ranges, 3,
        [&](uintlen_t, uintlen_t, uintlen_t source, bool is_reg,
            uintlen_t idx) noexcept {
          assigned_of[source] = {is_reg ? 1u : 0u, idx};
          assigned_count++;
        });
    if (assigned_count != ranges.size())
      fail("regalloc-assignment-count", seed);
    for (uintlen_t i = 0; i < ranges.size(); ++i)
      for (uintlen_t j = i + 1; j < ranges.size(); ++j) {
        const basic_index_range_t<pi_version_v> ri{.i = ranges[i][1],
                                                   .n = ranges[i][2]};
        const basic_index_range_t<pi_version_v> rj{.i = ranges[j][1],
                                                   .n = ranges[j][2]};
        if (!ri.overlaps(rj))
          continue;
        const auto &ai = assigned_of[ranges[i][0]];
        const auto &aj = assigned_of[ranges[j][0]];
        if (ai.first == aj.first && ai.second == aj.second)
          fail("regalloc-conflict", seed);
        g_checks++;
      }
    // greedy coloring on the same ranges
    auto interference = build_interference_forest<pi_version_v>(ranges);
    auto [colors, color_count] = color_graph_greedy<pi_version_v>(interference);
    std::ignore = color_count;
    for (uintlen_t u = 0; u + 1 < ranges.size(); ++u)
      for (uintlen_t v : interference.range()[u])
        if (colors[u] == colors[v])
          fail("greedy-coloring", seed);
    g_checks++;
  }
  std::printf("  [s11]\n");
  // 11. the count changing transforms ( compress round trip )
  {
    std::vector<uintlen_t> keep(n, 0);
    for (uintlen_t b = 0; b < n; ++b) {
      keep[b] = (b & 1) ? 0u : 1u;
      if (std::find(c.entries.begin(), c.entries.end(), b) != c.entries.end())
        keep[b] = 1;
    }
    // the lib's compress_nodes reports only surviving EDGES ( its 6 arg
    // edge_mapping ) ; the node map is deterministic : kept blocks get
    // new ids in ascending old order ( the stable compaction order ) .
    std::vector<uintlen_t> old_to_new(n, uintlen_t(-1));
    {
      uintlen_t next_new = 0;
      for (uintlen_t b = 0; b < n; ++b)
        if (keep[b])
          old_to_new[b] = next_new++;
    }
    auto [kept, kept_new_to_old] = f.succs_f.compress_nodes(
        [&](uintlen_t b) noexcept { return !!keep[b]; },
        [](uintlen_t, uintlen_t, uintlen_t, uintlen_t, uintlen_t,
           uintlen_t) noexcept {});
    std::ignore = kept_new_to_old;
    for (uintlen_t from = 0; from < n; ++from) {
      if (!keep[from])
        continue;
      for (uintlen_t to : f.succs_f.range()[from]) {
        if (keep[to]) {
          bool found = false;
          for (uintlen_t t2 : kept.range()[old_to_new[from]])
            found = found || (t2 == old_to_new[to]);
          if (!found)
            fail("compress-edges", seed);
        }
        g_checks++;
      }
    }
  }
  std::printf("  [s12]\n");
  // 12. graph lib pieces : SCC vs brute force , loops , orderings ,
  //     dijkstra vs Bellman Ford
  {
    auto sccs = calculate_strongly_connected_components(f.succs_f);
    std::vector<std::vector<uint8_t>> reach(n, std::vector<uint8_t>(n, 0));
    for (uintlen_t s = 0; s < n; ++s) {
      reach[s][s] = 1;
      std::vector<uintlen_t> stack{s};
      while (!stack.empty()) {
        const uintlen_t u = stack.back();
        stack.pop_back();
        for (uintlen_t v : f.succs_f.range()[u])
          if (!reach[s][v]) {
            reach[s][v] = 1;
            stack.push_back(v);
          }
      }
    }
    for (auto &&row : sccs.range()) {
      if (row.empty())
        continue;
      for (uintlen_t u : row)
        for (uintlen_t v : row)
          if (!reach[u][v])
            fail("scc", seed);
      g_checks++;
    }
    // natural loops : every member of a loop row reaches its header
    {
      auto [db, de] = calculate_dominance_intervals_given_dominators_and_forest<
          pi_version_v>(f.dom_forest_, f.idoms_);
      auto loops =
          calculate_natural_loops_with_header_given_dominance_intervals<
              pi_version_v>(db, de, f.preds_f, false);
      for (auto &&row : loops.range()) {
        if (row.empty())
          continue;
        const uintlen_t header = row[0];
        for (uintlen_t m = 1; m < row.size(); ++m)
          if (!reach[row[m]][header])
            fail("natural-loop", seed);
        g_checks++;
      }
    }
    // orderings are permutations
    {
      auto order = optimize_maximum_degree_ordering<pi_version_v>(f.succs_f);
      std::vector<uint8_t> seen(n, 0);
      uintlen_t seen_count = 0;
      for (uintlen_t o : order) {
        if (o >= n || seen[o])
          fail("ordering-permutation", seed);
        if (o < n) {
          seen[o] = 1;
          seen_count++;
        }
      }
      if (seen_count != n)
        fail("ordering-permutation-count", seed);
      g_checks++;
    }
    // reorder utilities round trip ( bijective.hpp )
    {
      auto order = optimize_maximum_degree_ordering<pi_version_v>(f.succs_f);
      std::vector<uintlen_t> data(n);
      for (uintlen_t i = 0; i < n; ++i)
        data[i] = i * 3u + 1u;
      auto perm = make_index_vector_range<pi_version_v>(n);
      for (uintlen_t i = 0; i < n && i < order.size(); ++i)
        perm[size_t(i)] = order[i];
      auto reordered = make_reorder_bijective_transform_indexies<pi_version_v>(
          perm, data.begin());
      auto back = make_reorder_inv_bijective_transform_indexies<pi_version_v>(
          perm, reordered.begin());
      for (uintlen_t i = 0; i < n; ++i)
        if (back[i] != data[i])
          fail("reorder-roundtrip", seed);
      g_checks++;
    }
    // dijkstra vs Bellman Ford ( per edge weights )
    {
      const uintlen_t source = first_entry;
      std::vector<uint64_t> w(f.succs_f.edge_count(), 0);
      for (uintlen_t se = 0; se < f.succs_f.edge_count(); ++se)
        w[se] = 1 + rng() % 50;
      const uint64_t inf = distance_inf<pi_version_v, uint64_t>();
      std::vector<uint64_t> dist(n, inf);
      dist[source] = 0;
      bool bf_changed = true;
      while (bf_changed) {
        bf_changed = false;
        for (uintlen_t u = 0; u < n; ++u) {
          if (dist[u] == inf)
            continue;
          for (uintlen_t se : f.succs_f.index_range()[u]) {
            const uintlen_t v = f.succs_f.edges[se];
            if (dist[u] + w[se] < dist[v]) {
              dist[v] = dist[u] + w[se];
              bf_changed = true;
            }
          }
        }
      }
      auto lib_dist =
          calculate_shortest_positive_path_entry_edge_distance<pi_version_v>(
              source, f.succs_f, w);
      for (uintlen_t v = 0; v < n; ++v) {
        if (lib_dist[v] != dist[v]) {
          fail("dijkstra", seed);
          break;
        }
        g_checks++;
      }
    }
  }
  std::printf("  [s13]\n");
  // 13. wide division ( uintN_t )
  fuzz_wide_division(rng, seed);

  std::printf("  [s14]\n");
  // 14. lazy code motion vs the scalar reference + the path walks : every
  // deleted evaluation must be covered on every walked path .
  {
    fuzz_graph_t g = make_fuzz_graph(rng, seed, 2, 10, 3);
    const uintlen_t expr_count = uintlen_t(1 + g_div.mod(rng(), 4, seed));
    std::vector<std::vector<uint8_t>> antloc(g.n), transp(g.n);
    for (uintlen_t b = 0; b < g.n; ++b) {
      antloc[b].resize(expr_count);
      transp[b].resize(expr_count);
      for (uintlen_t e = 0; e < expr_count; ++e) {
        antloc[b][e] = uint8_t(g_div.mod(rng(), 100, seed) < 35);
        transp[b][e] = uint8_t(g_div.mod(rng(), 100, seed) < 80);
      }
    }
    std::set<std::pair<uintlen_t, uintlen_t>> k_ins, k_del;
    std::ignore = calculate_lazy_code_motion<pi_version_v>(
        g.succs_f, g.preds_f, g.entries, expr_count,
        [&](uintlen_t b, uintlen_t e) noexcept { return !!transp[b][e]; },
        [&](uintlen_t b, uintlen_t e) noexcept { return !!antloc[b][e]; },
        [&](uintlen_t b, uintlen_t e) noexcept {
          k_ins.insert({b, e});
        },
        [&](uintlen_t b, uintlen_t e) noexcept {
          k_del.insert({b, e});
        });
    std::set<std::pair<uintlen_t, uintlen_t>> r_ins, r_del;
    ref_lcm(g, antloc, transp, expr_count, r_ins, r_del);
    if (k_ins != r_ins)
      fail("lcm-inserts", seed);
    if (k_del != r_del)
      fail("lcm-deletes", seed);
    g_checks += 2;
    for (uintlen_t walk = 0; walk < 24; ++walk) {
      std::vector<uint8_t> computed(expr_count, 0);
      uintlen_t cur = g.entries[g_div.mod(rng(), g.entries.size(), seed)];
      for (uintlen_t step = 0; step < 48; ++step) {
        for (uintlen_t e = 0; e < expr_count; ++e)
          if (k_ins.count({cur, e}))
            computed[e] = 1;
        for (uintlen_t e = 0; e < expr_count; ++e)
          if (antloc[cur][e]) {
            if (k_del.count({cur, e}) && !computed[e])
              fail("lcm-delete-uncovered", seed);
            computed[e] = 1;
          }
        for (uintlen_t e = 0; e < expr_count; ++e)
          if (!transp[cur][e])
            computed[e] = 0;
        if (g.succs[cur].empty())
          break;
        cur = g.succs[cur][g_div.mod(rng(), g.succs[cur].size(), seed)];
      }
      g_checks++;
    }
  }

  std::printf("  [s15]\n");
  // 15. control dependence vs the brute pdom definition + the adce flood vs
  // the brute fixpoint .
  {
    fuzz_graph_t g = make_fuzz_graph(rng, seed, 2, 9, 3);
    std::vector<uintlen_t> exits{};
    for (uintlen_t b = 0; b < g.n; ++b)
      if (g.succs[b].empty())
        exits.push_back(b);
    if (!exits.empty()) {
      auto pdoms =
          calculate_post_dominators_from_exits<pi_version_v>(exits, g.succs_f);
      pdoms.resize(g.n); // drop the synthetic root
      auto cdf = make_control_dependence_forest<pi_version_v>(pdoms, g.succs_f);
      // the tree convention oracle : the ancestor sets of the given pdom
      // forest . c depends on b iff some succ s of b has c at or above it
      // and b itself does not ( the - 1 blocks control nothing : they sit
      // under no exit ) .
      std::vector<std::set<uintlen_t>> ancestors(g.n);
      for (uintlen_t x = 0; x < g.n; ++x) {
        uintlen_t walk = pdoms[x];
        while (walk != uintlen_t(-1) && walk != x) {
          ancestors[x].insert(walk);
          const uintlen_t next = pdoms[walk];
          if (next == walk)
            break;
          walk = next;
        }
      }
      auto tree_pdom = [&](uintlen_t c, uintlen_t x) noexcept {
        if (pdoms[x] == uintlen_t(-1))
          return false;
        return c == x || ancestors[x].count(c);
      };
      for (uintlen_t branch = 0; branch < g.n; ++branch)
        for (uintlen_t c = 0; c < g.n; ++c) {
          bool want = false;
          if (c != branch && pdoms[c] != uintlen_t(-1))
            for (uintlen_t s : g.succs[branch])
              if (pdoms[s] != uintlen_t(-1) && tree_pdom(c, s) &&
                  !tree_pdom(c, branch)) {
                want = true;
                break;
              }
          const bool have =
              std::ranges::find(cdf.range()[c], branch) != cdf.range()[c].end();
          if (want != have) {
            fail("control-dependence", seed);
            if (std::getenv("MJZ_DUMP_CD")) {
              std::printf("CD-DIFF c=%llu branch=%llu want=%d have=%d\n",
                          (unsigned long long)c, (unsigned long long)branch,
                          want, have);
              std::printf("n=%llu entries:", (unsigned long long)g.n);
              for (auto e : g.entries)
                std::printf(" %llu", (unsigned long long)e);
              std::printf("\nsuccs:\n");
              for (uintlen_t b = 0; b < g.n; b++) {
                std::printf("  %llu ->", (unsigned long long)b);
                for (auto s : g.succs[b])
                  std::printf(" %llu", (unsigned long long)s);
                std::printf("\n");
              }
              std::printf("pdoms:");
              for (uintlen_t b = 0; b < g.n; b++)
                std::printf(" %lld", (long long)pdoms[b]);
              std::printf("\ncdf rows:\n");
              for (uintlen_t b = 0; b < g.n; b++) {
                std::printf("  %llu :", (unsigned long long)b);
                for (auto x : cdf.range()[b])
                  std::printf(" %llu", (unsigned long long)x);
                std::printf("\n");
              }
            }
            break;
          }
          g_checks++;
        }
      // the adce flood : a branch lives iff it controls a live or observable
      // block ( the brute fixpoint ) .
      std::vector<uint8_t> obs(g.n, 0);
      for (uintlen_t b = 0; b < g.n; ++b)
        obs[b] = uint8_t(g_div.mod(rng(), 100, seed) < 25);
      std::vector<uintlen_t> live_cb =
          calculate_live_control_dependences<pi_version_v>(
              cdf, [&](uintlen_t b) noexcept { return !!obs[b]; });
      std::vector<uint8_t> live(g.n, 0);
      for (bool changed = true; changed;) {
        changed = false;
        for (uintlen_t b = 0; b < g.n; ++b)
          for (uintlen_t c = 0; c < g.n; ++c)
            if ((obs[c] || live[c]) &&
                std::ranges::find(cdf.range()[c], b) != cdf.range()[c].end() &&
                !live[b]) {
              live[b] = 1;
              changed = true;
            }
      }
      std::vector<uintlen_t> want_live{};
      for (uintlen_t b = 0; b < g.n; ++b)
        if (live[b])
          want_live.push_back(b);
      if (live_cb != want_live)
        fail("adce-flood", seed);
      g_checks++;
    }
  }

  std::printf("  [s16]\n");
  // 16. the loop exit phi layer : every out of loop block reachable from
  // the loop is dominated by a phi block ( the Cytron placement property ) .
  {
    fuzz_graph_t g = make_fuzz_graph(rng, seed, 3, 10, 3);
    std::vector<uint8_t> in_loop(g.n, 0);
    for (uintlen_t b = 0; b < g.n; ++b)
      in_loop[b] = uint8_t(g_div.mod(rng(), 100, seed) < 40);
    if (uintlen_t(std::count(in_loop.begin(), in_loop.end(), 1)) &&
        uintlen_t(std::count(in_loop.begin(), in_loop.end(), 0))) {
      auto idoms =
          calculate_dominators_from_entries<pi_version_v>(g.entries, g.succs_f);
      idoms.resize(g.n);
      auto df = calculate_dominance_frontiers_given_dominators<pi_version_v>(
          idoms, g.preds_f);
      auto phis = calculate_loop_exit_phi_blocks<pi_version_v>(
          df, g.preds_f, [&](uintlen_t b) noexcept { return !!in_loop[b]; });
      for (uintlen_t p : phis)
        if (in_loop[p])
          fail("lcssa-in-loop-phi", seed);
      // the blocks reachable from the loop , outside it , must be dominated
      // by a phi block ( brute : removing the dominator makes them
      // unreachable from the entries ) .
      std::vector<uint8_t> reach(g.n, 0);
      std::vector<uintlen_t> stack{};
      for (uintlen_t b = 0; b < g.n; ++b)
        if (in_loop[b]) {
          reach[b] = 1;
          stack.push_back(b);
        }
      while (!stack.empty()) {
        const uintlen_t b = stack.back();
        stack.pop_back();
        for (uintlen_t s : g.succs[b])
          if (!reach[s]) {
            reach[s] = 1;
            stack.push_back(s);
          }
      }
      auto dom_by = [&](uintlen_t dom, uintlen_t u) noexcept {
        std::vector<uint8_t> seen(g.n, 0);
        std::vector<uintlen_t> work(g.entries);
        for (auto e : g.entries)
          seen[e] = 1;
        while (!work.empty()) {
          const uintlen_t b = work.back();
          work.pop_back();
          if (b == dom)
            continue;
          if (b == u)
            return false;
          for (uintlen_t s : g.succs[b])
            if (!seen[s]) {
              seen[s] = 1;
              work.push_back(s);
            }
        }
        return true;
      };
      for (uintlen_t u = 0; u < g.n; ++u) {
        if (!reach[u] || in_loop[u])
          continue;
        bool dominated = false;
        for (uintlen_t p : phis)
          if (dom_by(p, u)) {
            dominated = true;
            break;
          }
        if (!dominated)
          fail("lcssa-use-undominated", seed);
        g_checks++;
      }
    }
  }

  std::printf("  [s17]\n");
  // 17. the gcd dependence test + the loop distribution cuts .
  {
    for (uintlen_t round = 0; round < 16; ++round) {
      const uintlen_t depth = uintlen_t(1 + g_div.mod(rng(), 2, seed));
      int64_t gcd{};
      // the two accesses a . I + ca and b . I + cb : the dependence
      // equation is ( a − b ) . I = cb − ca , so the constant difference
      // is the offsets ' difference ( the model , not a free draw ) .
      const int64_t ca = int64_t(g_div.mod(rng(), 80, seed)) - 40;
      const int64_t cb = int64_t(g_div.mod(rng(), 80, seed)) - 40;
      std::vector<int64_t> a(depth), b(depth);
      for (uintlen_t d = 0; d < depth; ++d) {
        a[d] = int64_t(g_div.mod(rng(), 9, seed));
        b[d] = int64_t(g_div.mod(rng(), 9, seed));
        gcd = std::gcd(gcd, a[d] - b[d]);
      }
      const int64_t delta = cb - ca;
      const bool want = (!gcd && delta) || (gcd && (delta % gcd));
      const bool have = gcd_dependence_impossible<pi_version_v>(a, b, delta);
      if (want != have)
        fail("gcd-dependence", seed);
      // the box search : an impossible answer must have no solution in the
      // searched box ( the depth 1 case is the fully swept one ) .
      if (have && depth == 1) {
        for (int64_t i0 = -96; i0 <= 96; ++i0)
          if ((a[0] - b[0]) * i0 == delta)
            fail("gcd-dependence-box", seed);
      }
      g_checks++;
    }
    const uintlen_t stmt_count = uintlen_t(2 + g_div.mod(rng(), 7, seed));
    std::vector<std::vector<uintlen_t>> rows(stmt_count);
    for (uintlen_t s = 0; s < stmt_count; ++s)
      for (uintlen_t t = 0; t < stmt_count; ++t)
        if (t != s && g_div.mod(rng(), 100, seed) < 22)
          rows[s].push_back(t);
    auto depf = make_basic_forest<pi_version_v>(rows);
    auto seg =
        calculate_dependence_distribution<pi_version_v>(stmt_count, depf);
    for (uintlen_t s = 1; s < stmt_count; ++s) {
      if (seg[s] == seg[s - 1] + 1) {
        // the cut at s must be forced : a backward edge spans it .
        bool forced = false;
        for (uintlen_t st = 0; st < stmt_count && !forced; ++st)
          for (uintlen_t dep : rows[st])
            if (dep > st && st < s && s <= dep)
              forced = true;
        if (!forced)
          fail("distribution-unforced-cut", seed);
      } else if (seg[s] != seg[s - 1]) {
        fail("distribution-segment-order", seed);
      } else {
        // no cut at s : no backward edge may span it .
        for (uintlen_t st = 0; st < stmt_count; ++st)
          for (uintlen_t dep : rows[st])
            if (dep > st && st < s && s <= dep)
              fail("distribution-missing-cut", seed);
      }
      g_checks++;
    }
  }

  std::printf("  [s18]\n");
  // 18. the critical path list schedule + the recurrence mii .
  {
    fuzz_graph_t g = make_fuzz_graph(rng, seed, 2, 8, 2);
    const uintlen_t resource_classes = uintlen_t(1 + g_div.mod(rng(), 2, seed));
    std::vector<uintlen_t> lat(g.n), cap(resource_classes);
    std::vector<std::vector<uintlen_t>> use(g.n);
    for (uintlen_t b = 0; b < g.n; ++b) {
      lat[b] = uintlen_t(1 + g_div.mod(rng(), 4, seed));
      use[b].resize(resource_classes);
      for (uintlen_t r = 0; r < resource_classes; ++r)
        use[b][r] = uintlen_t(g_div.mod(rng(), 3, seed));
    }
    for (uintlen_t r = 0; r < resource_classes; ++r)
      cap[r] = uintlen_t(1 + g_div.mod(rng(), 3, seed));
    for (uintlen_t b = 0; b < g.n; ++b)
      for (uintlen_t r = 0; r < resource_classes; ++r)
        use[b][r] = uintlen_t(g_div.mod(rng(), cap[r] + 1, seed));
    // the dependence rows : every node waits for random others ( cycles
    // included ) .
    std::vector<std::vector<uintlen_t>> rows(g.n);
    for (uintlen_t b = 0; b < g.n; ++b) {
      const uintlen_t cnt = uintlen_t(g_div.mod(rng(), 3, seed));
      for (uintlen_t i = 0; i < cnt; ++i)
        rows[b].push_back(uintlen_t(g_div.mod(rng(), g.n, seed)));
    }
    auto depf = make_basic_forest<pi_version_v>(rows);
    std::vector<uintlen_t> order{}, starts{}, unsched{};
    auto [ord, strt, makespan] =
        calculate_critical_path_list_schedule<pi_version_v>(
            g.n, depf, [&](uintlen_t b) noexcept { return lat[b]; },
            resource_classes,
            [&](uintlen_t b, uintlen_t r) noexcept { return use[b][r]; },
            [&](uintlen_t r) noexcept { return cap[r]; },
            [&](uintlen_t b, uintlen_t s) noexcept {
              order.push_back(b);
              starts.push_back(s);
            },
            [&](uintlen_t b) noexcept { unsched.push_back(b); });
    // the brute scc filter : nontrivial or self depending nodes only .
    std::vector<uint8_t> want_sched(g.n, 1);
    for (uintlen_t u = 0; u < g.n; ++u)
      for (uintlen_t v = 0; v < g.n; ++v) {
        bool uv = false, vu = false;
        std::vector<uint8_t> seen(g.n, 0);
        std::vector<uintlen_t> stack{u};
        seen[u] = 1;
        while (!stack.empty()) {
          const uintlen_t x = stack.back();
          stack.pop_back();
          for (uintlen_t s : rows[x]) {
            if (s == v)
              uv = true;
            if (!seen[s]) {
              seen[s] = 1;
              stack.push_back(s);
            }
          }
        }
        std::ranges::fill(seen, 0);
        stack = {v};
        seen[v] = 1;
        while (!stack.empty()) {
          const uintlen_t x = stack.back();
          stack.pop_back();
          for (uintlen_t s : rows[x]) {
            if (s == u)
              vu = true;
            if (!seen[s]) {
              seen[s] = 1;
              stack.push_back(s);
            }
          }
        }
        if (u != v && uv && vu)
          want_sched[u] = want_sched[v] = 0;
      }
    for (uintlen_t b = 0; b < g.n; ++b)
      for (uintlen_t d : rows[b])
        if (d == b)
          want_sched[b] = 0;
    std::vector<uintlen_t> want_unsched{};
    for (uintlen_t b = 0; b < g.n; ++b)
      if (!want_sched[b])
        want_unsched.push_back(b);
    if (unsched != want_unsched)
      fail("schedule-unschedulable", seed);
    if (order.size() + unsched.size() != g.n)
      fail("schedule-count", seed);
    std::vector<uintlen_t> start_of(g.n, uintlen_t(-1));
    for (size_t i = 0; i < order.size(); ++i)
      start_of[order[i]] = starts[i];
    for (uintlen_t b = 0; b < g.n; ++b)
      for (uintlen_t d : rows[b])
        if (start_of[b] != uintlen_t(-1) && start_of[d] != uintlen_t(-1))
          if (start_of[b] < start_of[d] + lat[d])
            fail("schedule-dep-order", seed);
    for (uintlen_t r = 0; r < resource_classes; ++r)
      for (uintlen_t t = 0; t < makespan; ++t) {
        uintlen_t load{};
        for (size_t i = 0; i < order.size(); ++i)
          if (starts[i] <= t && t < starts[i] + lat[order[i]])
            load += use[order[i]][r];
        if (load > cap[r])
          fail("schedule-resource", seed);
      }
    g_checks++;
    // the recurrence mii : the exact max over simple cycles , by brute
    // enumeration on the small digraph .
    {
      const uintlen_t m = uintlen_t(2 + g_div.mod(rng(), 4, seed));
      std::vector<std::vector<uintlen_t>> mrows(m);
      for (uintlen_t b = 0; b < m; ++b) {
        const uintlen_t cnt = uintlen_t(g_div.mod(rng(), 3, seed));
        for (uintlen_t i = 0; i < cnt; ++i)
          mrows[b].push_back(uintlen_t(g_div.mod(rng(), m, seed)));
      }
      auto mf = make_basic_forest<pi_version_v>(mrows);
      std::vector<uintlen_t> elat(mf.edge_count()), edist(mf.edge_count());
      // the distances may be 0 now : the unbounded sentinel ( the zero
      // distance positive latency cycle ) and the 0 / 0 cycles ride the
      // same generator as the bounded ones — the deterministic pins in
      // opt_kernels_test are no longer the sentinel 's only exercise .
      uintlen_t max_latency{};
      for (uintlen_t i = 0; i < mf.edge_count(); ++i) {
        elat[i] = uintlen_t(g_div.mod(rng(), 6, seed));
        edist[i] = uintlen_t(g_div.mod(rng(), 3, seed));
        max_latency = std::max(max_latency, elat[i]);
      }
      const uintlen_t unbounded_cap = max_latency * m;
      const uintlen_t got = calculate_recurrence_mii<pi_version_v>(
          m, mf, [&](uintlen_t e) noexcept { return elat[e]; },
          [&](uintlen_t e) noexcept { return edist[e]; });
      uintlen_t want{};
      // enumerate cycles the plain way : walk every simple path once .
      for (uintlen_t start = 0; start < m; ++start) {
        std::vector<uintlen_t> stack_nodes{start};
        std::vector<uint64_t> lat_stack{}, dist_stack{};
        std::vector<uintlen_t> edge_stack{};
        auto walk = [&](auto &&self, uintlen_t node) noexcept -> void {
          for (uintlen_t e = mf.basic_index_range()[node].i;
               e < uintlen_t(mf.basic_index_range()[node].i) +
                       mf.index_range()[node].size();
               ++e) {
            const uintlen_t s = mf.edges[e];
            if (s == start) {
              uint64_t ls = uint64_t(elat[e]), ds = uint64_t(edist[e]);
              for (size_t i = 0; i < edge_stack.size(); ++i) {
                ls += elat[edge_stack[i]];
                ds += edist[edge_stack[i]];
              }
              // the zero distance cases : a positive latency cycle with
              // zero distance is unbounded ( the kernel 's latency cap )
              // , a 0 / 0 cycle carries no ratio at all .
              if (!ds) {
                if (ls)
                  want = std::max<uintlen_t>(want, unbounded_cap);
                continue;
              }
              want = std::max<uintlen_t>(want, uintlen_t((ls + ds - 1) / ds));
              continue;
            }
            if (std::ranges::find(stack_nodes, s) != stack_nodes.end())
              continue;
            stack_nodes.push_back(s);
            edge_stack.push_back(e);
            self(self, s);
            edge_stack.pop_back();
            stack_nodes.pop_back();
          }
        };
        walk(walk, start);
      }
      if (got != want)
        fail("recurrence-mii", seed);
      g_checks++;
    }
    // the degenerate domain : the zero node count answers of both
    // schedule faces ( the empty graph ) .
    {
      std::vector<std::vector<uintlen_t>> no_rows{};
      auto nf = make_basic_forest<pi_version_v>(no_rows);
      auto [o2, s2, mk2] = calculate_critical_path_list_schedule<pi_version_v>(
          0, nf, [](uintlen_t) noexcept { return uintlen_t(1); }, 1,
          [](uintlen_t, uintlen_t) noexcept { return uintlen_t(0); },
          [](uintlen_t) noexcept { return uintlen_t(1); },
          [&](uintlen_t, uintlen_t) noexcept {}, [&](uintlen_t) noexcept {});
      if (!(o2.empty() && mk2 == 0))
        fail("schedule-zero-nodes", seed);
      if (calculate_recurrence_mii<pi_version_v>(
              0, nf, [](uintlen_t) noexcept { return uintlen_t(1); },
              [](uintlen_t) noexcept { return uintlen_t(1); }))
        fail("mii-zero-nodes", seed);
      g_checks++;
    }
  }

  std::printf("  [s19]\n");
  // 19. the difference constraints vs the dense bellman ford + the witness
  // walk validity .
  {
    fuzz_graph_t g = make_fuzz_graph(rng, seed, 2, 8, 3);
    std::vector<int64_t> w(g.succs_f.edge_count());
    for (uintlen_t e = 0; e < g.succs_f.edge_count(); ++e)
      w[e] = int64_t(g_div.mod(rng(), 17, seed)) - 8;
    auto [bounds, witness] =
        calculate_difference_constraint_bounds<pi_version_v, int64_t>(
            g.n, g.succs_f, [&](uintlen_t e) noexcept { return w[e]; });
    // the dense reference : n full rounds , a change in the last round
    // means a negative cycle exists .
    std::vector<int64_t> dist(g.n, 0);
    bool neg = false;
    for (uintlen_t round = 0; round <= g.n; ++round) {
      bool changed = false;
      for (uintlen_t u = 0; u < g.n; ++u)
        for (uintlen_t e = g.succs_f.basic_index_range()[u].i;
             e < uintlen_t(g.succs_f.basic_index_range()[u].i) +
                     g.succs_f.index_range()[u].size();
             ++e) {
          const uintlen_t v = g.succs_f.edges[e];
          if (dist[u] + w[e] < dist[v]) {
            dist[v] = dist[u] + w[e];
            changed = true;
          }
        }
      if (round == g.n && changed)
        neg = true;
    }
    if (neg != !witness.empty())
      fail("constraints-feasibility", seed);
    if (witness.empty()) {
      for (uintlen_t u = 0; u < g.n; ++u)
        for (uintlen_t e = g.succs_f.basic_index_range()[u].i;
             e < uintlen_t(g.succs_f.basic_index_range()[u].i) +
                     g.succs_f.index_range()[u].size();
             ++e) {
          const uintlen_t v = g.succs_f.edges[e];
          if (bounds[v] > bounds[u] + w[e])
            fail("constraints-satisfaction", seed);
        }
      for (uintlen_t b = 0; b < g.n; ++b)
        if (bounds[b] > 0)
          fail("bounds-positive", seed);
      // maximality : every nonzero bound is tight on some in edge ( or 0 ) .
      for (uintlen_t b = 0; b < g.n; ++b) {
        if (bounds[b] == 0)
          continue;
        bool tight = false;
        for (uintlen_t u = 0; u < g.n && !tight; ++u)
          for (uintlen_t e = g.succs_f.basic_index_range()[u].i;
               e < uintlen_t(g.succs_f.basic_index_range()[u].i) +
                       g.succs_f.index_range()[u].size();
               ++e)
            if (g.succs_f.edges[e] == b && bounds[b] == bounds[u] + w[e])
              tight = true;
        if (!tight)
          fail("bounds-not-maximal", seed);
      }
    } else {
      // the witness : a real closed walk with a negative min weight sum .
      int64_t sum{};
      for (size_t i = 0; i < witness.size(); ++i) {
        const uintlen_t from = witness[i];
        const uintlen_t to = witness[(i + 1) % witness.size()];
        int64_t best = INT64_MAX;
        for (uintlen_t e = g.succs_f.basic_index_range()[from].i;
             e < uintlen_t(g.succs_f.basic_index_range()[from].i) +
                     g.succs_f.index_range()[from].size();
             ++e)
          if (g.succs_f.edges[e] == to)
            best = std::min(best, w[e]);
        if (best == INT64_MAX) {
          fail("witness-not-an-edge", seed);
          break;
        }
        sum += best;
      }
      if (sum >= 0)
        fail("witness-not-negative", seed);
    }
    // the checked face + the degenerate zero var count : the wrapper
    // carries the same bounds and the same witness out through the
    // pointer , and the empty system answers empty .
    {
      std::vector<uintlen_t> w2{};
      const auto b2 =
          calculate_difference_constraint_bounds_checked<pi_version_v, int64_t>(
              g.n, g.succs_f, [&](uintlen_t e) noexcept { return w[e]; }, &w2);
      if (b2 != bounds || w2 != witness)
        fail("constraints-checked-face", seed);
      const auto b3 =
          calculate_difference_constraint_bounds_checked<pi_version_v, int64_t>(
              0, g.succs_f, [&](uintlen_t e) noexcept { return w[e]; });
      if (!b3.empty())
        fail("constraints-zero-vars", seed);
      g_checks++;
    }
    g_checks++;
  }

  std::printf("  [s20]\n");
  // 20. block frequencies vs the dense reference + the chain layout .
  {
    fuzz_graph_t g = make_fuzz_graph(rng, seed, 2, 9, 3);
    std::vector<uintlen_t> mult(g.succs_f.edge_count());
    for (uintlen_t e = 0; e < g.succs_f.edge_count(); ++e)
      mult[e] = uintlen_t(g_div.mod(rng(), 3, seed));
    const uintlen_t entry_weight = uintlen_t(1 + g_div.mod(rng(), 20, seed));
    const uintlen_t cap = uintlen_t(60 + g_div.mod(rng(), 200, seed));
    auto freq = calculate_block_frequencies<pi_version_v>(
        g.n, g.entries, entry_weight, g.succs_f,
        [&](uintlen_t e) noexcept { return mult[e]; }, cap);
    // the dense reference ( jacobi over plain arrays ) .
    std::vector<uintlen_t> ref(g.n, 0);
    for (bool changed = true; changed;) {
      changed = false;
      std::vector<uintlen_t> next(g.n, 0);
      for (uintlen_t u = 0; u < g.n; ++u) {
        if (!ref[u])
          continue;
        for (uintlen_t e = g.succs_f.basic_index_range()[u].i;
             e < uintlen_t(g.succs_f.basic_index_range()[u].i) +
                     g.succs_f.index_range()[u].size();
             ++e) {
          uintlen_t share = ref[u] > cap ? cap : ref[u];
          if (share && mult[e])
            share = (share > cap / mult[e]) ? cap : share * mult[e];
          else
            share = 0;
          next[g.succs_f.edges[e]] = (cap - next[g.succs_f.edges[e]] < share)
                                         ? cap
                                         : next[g.succs_f.edges[e]] + share;
        }
      }
      for (uintlen_t b = 0; b < g.n; ++b)
        if (std::ranges::find(g.entries, b) != g.entries.end())
          next[b] =
              (cap - next[b] < entry_weight) ? cap : next[b] + entry_weight;
      for (uintlen_t b = 0; b < g.n; ++b)
        if (next[b] != ref[b]) {
          ref[b] = next[b];
          changed = true;
        }
    }
    if (freq != ref)
      fail("block-frequencies", seed);
    g_checks++;
    // the layout : a deterministic permutation , twice the same .
    std::vector<uintlen_t> bw(g.n);
    for (uintlen_t b = 0; b < g.n; ++b)
      bw[b] = uintlen_t(g_div.mod(rng(), 50, seed));
    auto edge_w = [&](uintlen_t e) noexcept {
      return uintlen_t(g_div.mod(uint64_t(e) + seed, 50, seed));
    };
    auto layout1 = calculate_block_layout<pi_version_v>(
        g.succs_f, edge_w, [&](uintlen_t b) noexcept { return bw[b]; });
    auto layout2 = calculate_block_layout<pi_version_v>(
        g.succs_f, edge_w, [&](uintlen_t b) noexcept { return bw[b]; });
    if (layout1 != layout2)
      fail("layout-nondeterministic", seed);
    std::vector<uint8_t> seen(g.n, 0);
    for (uintlen_t b : layout1)
      if (b >= g.n || seen[b])
        fail("layout-not-a-permutation", seed);
      else
        seen[b] = 1;
    g_checks++;
  }

  std::printf("  [s21]\n");
  // 21. the live range splitting : replay the emitted cuts and check the
  // final profile fits , the uses stay covered .
  {
    const uintlen_t point_count = uintlen_t(4 + g_div.mod(rng(), 16, seed));
    // the zero range count case rides the same section now : a small
    // slice of the instances ( the kernel 's trivial answer path ) .
    const uintlen_t range_count = uintlen_t(
        g_div.mod(rng(), 100, seed) < 5 ? 0 : 2 + g_div.mod(rng(), 5, seed));
    const uintlen_t reg_count = uintlen_t(1 + g_div.mod(rng(), 3, seed));
    std::vector<uintlen_t> begins(range_count), ends(range_count);
    std::vector<std::vector<uintlen_t>> uses(range_count);
    for (uintlen_t r = 0; r < range_count; ++r) {
      begins[r] = uintlen_t(g_div.mod(rng(), point_count, seed));
      // the degenerate domain the kernel contract carries ( the 42 000
      // instance differential drove it ) : the window may invert (
      // end < begin ) , sit empty ( end == begin ) or overshoot
      // point_count ( the kernel clips ) — the plain window is the rest .
      ends[r] =
          uintlen_t(g_div.mod(rng(), 100, seed) < 25
                        ? g_div.mod(rng(), point_count + 3, seed)
                        : begins[r] + 1 +
                              g_div.mod(rng(), point_count - begins[r], seed));
      const uintlen_t eff_end = std::min<uintlen_t>(ends[r], point_count);
      const bool live = begins[r] < eff_end;
      const uintlen_t use_count = uintlen_t(g_div.mod(rng(), 3, seed));
      for (uintlen_t i = 0; i < use_count; ++i)
        // a live range 's uses sit inside its effective window ; a
        // degenerate range 's uses sit anywhere ( outside the contract
        // , the range never joins the sweep ) .
        uses[r].push_back(
            live ? uintlen_t(begins[r] +
                             g_div.mod(rng(), eff_end - begins[r], seed))
                 : uintlen_t(g_div.mod(rng(), point_count, seed)));
      std::ranges::sort(uses[r]);
    }
    auto uses_f = make_basic_forest<pi_version_v>(uses);
    std::vector<std::tuple<uintlen_t, uintlen_t, uintlen_t>> splits{};
    const bool fits = calculate_live_range_splits<pi_version_v>(
        point_count, range_count, begins, ends, uses_f, reg_count,
        [&](uintlen_t r, uintlen_t cut, uintlen_t resume) noexcept {
          splits.push_back({r, cut, resume});
        });
    // replay : pieces per range , resident coverage only .
    std::vector<std::pair<uintlen_t, uintlen_t>> open(range_count);
    std::vector<std::vector<std::pair<uintlen_t, uintlen_t>>> pieces(
        range_count);
    for (uintlen_t r = 0; r < range_count; ++r) {
      // the replay mirrors the kernel 's clip : the effective window is
      // [ begin , min ( end , point_count ) ) .
      open[r] = {begins[r], std::min<uintlen_t>(ends[r], point_count)};
      pieces[r].push_back(open[r]);
    }
    for (auto &[r, cut, resume] : splits) {
      pieces[r].back().second = cut;
      if (resume != uintlen_t(-1)) {
        open[r] = {resume, open[r].second};
        pieces[r].push_back(open[r]);
      } else {
        open[r] = {1, 0}; // dead
      }
    }
    std::vector<uintlen_t> profile(point_count, 0);
    for (uintlen_t r = 0; r < range_count; ++r)
      for (auto [lo, hi] : pieces[r])
        for (uintlen_t p = lo; p < hi; ++p)
          profile[p]++;
    if (fits) {
      for (uintlen_t p = 0; p < point_count; ++p)
        if (profile[p] > reg_count)
          fail("pressure-over-budget", seed);
      for (uintlen_t r = 0; r < range_count; ++r) {
        if (begins[r] >= std::min<uintlen_t>(ends[r], point_count))
          continue; // the degenerate window : no piece can cover its uses
        for (uintlen_t u : uses[r]) {
          bool covered = false;
          for (auto [lo, hi] : pieces[r])
            if (lo <= u && u < hi)
              covered = true;
          if (!covered)
            fail("pressure-use-uncovered", seed);
        }
      }
    } else {
      bool over = false;
      for (uintlen_t p = 0; p < point_count; ++p)
        if (profile[p] > reg_count)
          over = true;
      if (!over)
        fail("pressure-false-negative", seed);
    }
    // the pressure profile itself : the difference array form vs the
    // brute per point count over the same windows ( the degenerate ones
    // included — the profile function had no oracle before ) .
    {
      const auto prof = calculate_pressure_profile<pi_version_v>(
          point_count, range_count, begins, ends);
      std::vector<uintlen_t> want_prof(point_count, 0);
      for (uintlen_t r = 0; r < range_count; ++r)
        for (uintlen_t p = begins[r];
             p < std::min<uintlen_t>(ends[r], point_count); ++p)
          want_prof[p]++;
      if (prof != want_prof)
        fail("pressure-profile", seed);
      g_checks++;
    }
    g_checks++;
  }

  std::printf("  [s22]\n");
  // 22. the shrink wrapping : every walked path saves , uses , restores and
  // clobbers in exactly that order ( the hold accounting ) .
  {
    fuzz_graph_t g = make_fuzz_graph(rng, seed, 2, 9, 3);
    const uintlen_t resource_count = uintlen_t(1 + g_div.mod(rng(), 3, seed));
    std::vector<std::vector<uint8_t>> used(g.n), clobbered(g.n);
    for (uintlen_t b = 0; b < g.n; ++b) {
      used[b].resize(resource_count);
      clobbered[b].resize(resource_count);
      for (uintlen_t r = 0; r < resource_count; ++r) {
        used[b][r] = uint8_t(g_div.mod(rng(), 100, seed) < 30);
        clobbered[b][r] = uint8_t(g_div.mod(rng(), 100, seed) < 15);
      }
    }
    std::vector<std::pair<uintlen_t, uintlen_t>> saves{}, restores{};
    std::vector<std::pair<uintlen_t, uintlen_t>> entry_restores{};
    std::ignore = calculate_shrink_wrapping<pi_version_v>(
        g.succs_f, g.preds_f, g.entries, resource_count,
        [&](uintlen_t b, uintlen_t r) noexcept { return !!used[b][r]; },
        [&](uintlen_t b, uintlen_t r) noexcept { return !!clobbered[b][r]; },
        [&](uintlen_t b, uintlen_t r) noexcept {
          saves.push_back({b, r});
        },
        [&](uintlen_t b, uintlen_t r, bool at_entry) noexcept {
          (at_entry ? entry_restores : restores).push_back({b, r});
        });
    auto save_of = [&](uintlen_t b, uintlen_t r) noexcept {
      return std::ranges::find(saves, std::pair{b, r}) != saves.end();
    };
    auto restore_of = [&](uintlen_t b, uintlen_t r) noexcept {
      return std::ranges::find(restores, std::pair{b, r}) != restores.end();
    };
    auto entry_restore_of = [&](uintlen_t b, uintlen_t r) noexcept {
      return std::ranges::find(entry_restores, std::pair{b, r}) !=
             entry_restores.end();
    };
    // the walk : the guards make saves and restores idempotent ; the two
    // hard rules are every use held and every clobber unheld , and no
    // block order at the exits ( the leak rule ) .
    for (uintlen_t walk = 0; walk < 24; ++walk) {
      std::vector<uint8_t> held(resource_count, 0);
      uintlen_t cur = g.entries[g_div.mod(rng(), g.entries.size(), seed)];
      for (uintlen_t step = 0; step < 48; ++step) {
        for (uintlen_t r = 0; r < resource_count; ++r) {
          if (entry_restore_of(cur, r))
            held[r] = 0; // guarded pop
          if (save_of(cur, r))
            held[r] = 1; // guarded push
          if (used[cur][r] && !held[r])
            fail("shrinkwrap-unheld-use", seed);
          if (restore_of(cur, r))
            held[r] = 0; // guarded pop
          if (clobbered[cur][r] && held[r])
            fail("shrinkwrap-clobber-while-held", seed);
        }
        if (g.succs[cur].empty()) {
          for (uintlen_t r = 0; r < resource_count; ++r)
            if (held[r])
              fail("shrinkwrap-leak", seed);
          break;
        }
        cur = g.succs[cur][g_div.mod(rng(), g.succs[cur].size(), seed)];
      }
      g_checks++;
    }
  }

  std::printf("  [s23]\n");
  // 23. the known / demanded bits engines over the same program : the
  // known bits must be observed on random concrete paths , and masking the
  // non demanded bits of every read must not change any print .
  {
    const uintlen_t total = f.source_count + f.phi_count();
    std::vector<basic_known_bits_t<pi_version_v, 64>> known(
        total, basic_known_bits_t<pi_version_v, 64>{});
    run_known_bits_analysis<pi_version_v>(
        f.preds_f, f.phis_f, f.events, f.source_count,
        [&](uintlen_t b, uintlen_t e) noexcept {
          return f.read_reach_of(b, e);
        },
        [&](uintlen_t b, uintlen_t e) noexcept {
          const pi_event_t &ev = f.events[b][e];
          return ev.writes ? uintlen_t(ev.source) : uintlen_t(-1);
        },
        [&](uintlen_t phi, uintlen_t pe) noexcept {
          return f.phi_operand_of(phi, pe);
        },
        [&](uintlen_t b, uintlen_t e,
            auto kb) noexcept -> basic_known_bits_t<pi_version_v, 64> {
          const pi_event_t &ev = f.events[b][e];
          if (ev.op == op_const_v)
            return {uintN_t<pi_version_v, 64>(~ev.k),
                    uintN_t<pi_version_v, 64>(ev.k)};
          if (ev.op == op_add_v) {
            const uint64_t unknown =
                ~(kb.zero.nth_word(0) | kb.one.nth_word(0));
            if (!unknown) {
              // fully known : the sum is fully known .
              const uint64_t v = kb.one.nth_word(0) + ev.k;
              return {uintN_t<pi_version_v, 64>(~v),
                      uintN_t<pi_version_v, 64>(v)};
            }
            const uintlen_t lowest_unknown =
                uintlen_t(std::countr_zero(unknown));
            const uint64_t mask = (uint64_t(1) << lowest_unknown) - 1;
            const uint64_t low =
                ((kb.one.nth_word(0) & mask) + (ev.k & mask)) & mask;
            return {uintN_t<pi_version_v, 64>(~low & mask),
                    uintN_t<pi_version_v, 64>(low)};
          }
          if (ev.op == op_copy_v)
            return kb;
          return {};
        },
        [&](uintlen_t s, auto kb) noexcept {
          if (s < total)
            known[s] = kb;
        });
    for (uintlen_t s = 0; s < total; ++s)
      if ((known[s].zero.nth_word(0) & known[s].one.nth_word(0)))
        fail("known-bits-conflict", seed);
    // the concrete paths : observed masks must contain the known masks . a
    // source only counts as observed when its defining block ran .
    std::vector<uint64_t> obs_one(total, 0);
    std::vector<uint8_t> seen_src(total, 0);
    std::vector<uint8_t> is_phi_src(total, 0);
    // the source ids are generation ordered ( the entries first ) , not
    // block ordered : the defining block comes from the events themselves .
    std::vector<uintlen_t> def_block_of(total, uintlen_t(-1));
    for (uintlen_t b = 0; b < f.node_count; ++b)
      for (const pi_event_t &ev : f.events[b])
        if (ev.source < total)
          def_block_of[ev.source] = b;
    for (uintlen_t b = 0; b < f.node_count; ++b)
      for (uintlen_t phi : f.phis_f.index_range()[b])
        if (f.source_count + phi < total) {
          def_block_of[f.source_count + phi] = b;
          is_phi_src[f.source_count + phi] = 1;
        }
    for (uintlen_t walk = 0; walk < 16; ++walk) {
      const uintlen_t entry =
          c.entries[g_div.mod(rng(), c.entries.size(), seed)];
      auto path = f.make_branching_path(
          entry,
          [&](uintlen_t, uintlen_t out) noexcept {
            return uintlen_t(g_div.mod(rng(), out, seed));
          },
          48);
      std::vector<std::pair<uintlen_t, uint64_t>> prints{};
      std::vector<uint64_t> values{};
      f.eval_ssa(path, prints, values);
      std::vector<uint8_t> ran(f.node_count, 0), entered(f.node_count, 0);
      for (uintlen_t i = 0; i < path.blocks.size(); ++i)
        if (path.blocks[i] < f.node_count) {
          ran[path.blocks[i]] = 1;
          if (path.in_edges[i] != uintlen_t(-1))
            entered[path.blocks[i]] = 1;
        }
      for (uintlen_t s = 0; s < total && s < values.size(); ++s) {
        const uintlen_t db = def_block_of[s];
        if (db == uintlen_t(-1))
          continue;
        if (is_phi_src[s] ? entered[db] : ran[db]) {
          seen_src[s] = 1;
          obs_one[s] |= values[s];
        }
      }
    }
    for (uintlen_t s = 0; s < total; ++s) {
      if (!seen_src[s])
        continue;
      // a claimed zero bit must never light up , a claimed one bit always .
      if ((known[s].zero.nth_word(0) & obs_one[s]) ||
          (known[s].one.nth_word(0) & ~obs_one[s]))
        fail("known-bits-unsound", seed);
      g_checks++;
    }
    // the demanded bits : masking the non demanded bits of every read must
    // not change any print .
    std::vector<uintN_t<pi_version_v, 64>> demanded(
        total, uintN_t<pi_version_v, 64>{});
    run_demanded_bits_analysis<pi_version_v>(
        f.preds_f, f.phis_f, f.events, f.source_count,
        [&](uintlen_t b, uintlen_t e) noexcept {
          return f.read_reach_of(b, e);
        },
        [&](uintlen_t b, uintlen_t e) noexcept {
          const pi_event_t &ev = f.events[b][e];
          return ev.writes ? uintlen_t(ev.source) : uintlen_t(-1);
        },
        [&](uintlen_t phi, uintlen_t pe) noexcept {
          return f.phi_operand_of(phi, pe);
        },
        [&](uintlen_t b, uintlen_t e, uintN_t<pi_version_v, 64> dr) noexcept
        -> uintN_t<pi_version_v, 64> {
          const pi_event_t &ev = f.events[b][e];
          if (!ev.writes)
            return uintN_t<pi_version_v, 64>(~uint64_t(0));
          if (ev.op == op_copy_v)
            return dr;
          if (ev.op == op_add_v) {
            const uint64_t raw = dr.nth_word(0) | ev.k;
            if (!raw)
              return uintN_t<pi_version_v, 64>{};
            // the carry chain : the result bit at the top demanded bit
            // depends on every read bit below it ( the low mask ) .
            const uint64_t mask = ~uint64_t(0) >> std::countl_zero(raw);
            return uintN_t<pi_version_v, 64>(dr.nth_word(0) | mask);
          }
          return uintN_t<pi_version_v, 64>{};
        },
        [&](uintlen_t s, uintN_t<pi_version_v, 64> dm) noexcept {
          if (s < total)
            demanded[s] = dm;
        });
    for (uintlen_t walk = 0; walk < 8; ++walk) {
      const uintlen_t entry =
          c.entries[g_div.mod(rng(), c.entries.size(), seed)];
      auto chooser = [&](uintlen_t, uintlen_t out) noexcept {
        return uintlen_t(g_div.mod(rng(), out, seed));
      };
      auto path = f.make_branching_path(entry, chooser, 48);
      std::vector<std::pair<uintlen_t, uint64_t>> prints{}, masked_prints{};
      std::vector<uint64_t> values{}, masked_values{};
      f.eval_ssa(path, prints, values);
      // the masked interpreter : reads keep only their demanded bits .
      masked_values.assign(values.size(), 0);
      const uint64_t pattern = rng();
      for (uintlen_t i = 0; i < path.blocks.size(); ++i) {
        const uintlen_t block = path.blocks[i];
        const uintlen_t in_edge = path.in_edges[i];
        if (in_edge != uintlen_t(-1)) {
          const uintlen_t pred_edge = f.succ_to_pred[in_edge];
          for (uintlen_t phi : f.phis_f.index_range()[block]) {
            const uintlen_t reach = f.phi_operand_of(phi, pred_edge);
            uint64_t v = (reach == uintlen_t(-1)) ? 0 : masked_values[reach];
            const uint64_t dm = (reach == uintlen_t(-1) || reach >= total)
                                    ? ~uint64_t(0)
                                    : demanded[reach].nth_word(0);
            v = (v & dm) | (pattern & ~dm);
            masked_values[f.phi_source(phi)] = v;
          }
        }
        for (uintlen_t e = 0; e < f.events[block].size(); ++e) {
          const pi_event_t &ev = f.events[block][e];
          uint64_t read = 0;
          if (ev.reads) {
            const uintlen_t reach = f.read_reach_of(block, e);
            read = (reach == uintlen_t(-1)) ? 0 : masked_values[reach];
            const uint64_t dm = (reach == uintlen_t(-1) || reach >= total)
                                    ? ~uint64_t(0)
                                    : demanded[reach].nth_word(0);
            read = (read & dm) | (pattern & ~dm);
          }
          if (ev.op == op_print_v) {
            masked_prints.emplace_back(f.event_id(block, e), read);
            continue;
          }
          masked_values[ev.source] = pi_eval_event(ev, read);
        }
      }
      if (prints != masked_prints)
        fail("demanded-bits-semantic", seed);
      g_checks++;
    }
  }

  std::printf("  [s24]\n");
  // 24. the fixed width and dynamic width unsigned integers vs their
  // independent references .
  {
    using u64 = uintN_t<pi_version_v, 64>;
    for (uintlen_t round = 0; round < 24; ++round) {
      const uint64_t x = rng(), y = rng() | 1;
      u64 a{}, b{}, q{}, m{}, s{}, t{}, o{}, n{}, e{}, r{};
      a.nth_word(0) = x;
      b.nth_word(0) = y;
      q.nth_word(0) = x / y;
      m.nth_word(0) = x % y;
      s.nth_word(0) = uint64_t(x) << (y & 63);
      t.nth_word(0) = x >> (y & 63);
      o.nth_word(0) = x | y;
      n.nth_word(0) = x & y;
      e.nth_word(0) = x ^ y;
      r.nth_word(0) = ~x;
      if (uint64_t(a + b) != x + y || uint64_t(a - b) != x - y ||
          uint64_t(a * b) != x * y || uint64_t(a / b) != x / y ||
          uint64_t(a % b) != x % y ||
          uint64_t(a << (y & 63)) != (x << (y & 63)) ||
          uint64_t(a >> (y & 63)) != (x >> (y & 63)) ||
          uint64_t(a | b) != (x | y) || uint64_t(a & b) != (x & y) ||
          uint64_t(a ^ b) != (x ^ y) || uint64_t(~a) != ~x ||
          ((a < b) != (x < y)) || ((a == b) != (x == y)) ||
          ((a > b) != (x > y)) || uint64_t(q) != x / y ||
          uint64_t(m) != x % y || uint64_t(s) != (x << (y & 63)) ||
          uint64_t(t) != (x >> (y & 63)) || uint64_t(o) != (x | y) ||
          uint64_t(n) != (x & y) || uint64_t(e) != (x ^ y) || uint64_t(r) != ~x)
        fail("uint64-arithmetic", seed);
      g_checks++;
    }
    for (uintlen_t round = 0; round < 12; ++round) {
      // the cast - free reference wiring ( no *( uint64_t * ) &__int128 ,
      // the strict aliasing hazard at - O2 ) .
      using u128 = uintN_t<pi_version_v, 128>;
      const uint64_t x0 = rng(), x1 = rng(), y0 = rng() | 1, y1 = rng() >> 32;
      const unsigned __int128 x = ((unsigned __int128)x1 << 64) | x0;
      const unsigned __int128 y = ((unsigned __int128)y1 << 64) | y0;
      u128 a{}, b{};
      a.nth_word(0) = x0;
      a.nth_word(1) = x1;
      b.nth_word(0) = y0;
      b.nth_word(1) = y1;
      const u128 sum = a + b, dif = a - b, prd = a * b, quo = a / b,
                 rem = a % b;
      const unsigned __int128 rs = x + y, rd = x - y, rp = x * y, rq = x / y,
                              rr = x % y;
      bool ok = true;
      ok &= sum.nth_word(0) == uint64_t(rs) &&
            sum.nth_word(1) == uint64_t(rs >> 64);
      ok &= dif.nth_word(0) == uint64_t(rd) &&
            dif.nth_word(1) == uint64_t(rd >> 64);
      ok &= prd.nth_word(0) == uint64_t(rp) &&
            prd.nth_word(1) == uint64_t(rp >> 64);
      ok &= quo.nth_word(0) == uint64_t(rq) &&
            quo.nth_word(1) == uint64_t(rq >> 64);
      ok &= rem.nth_word(0) == uint64_t(rr) &&
            rem.nth_word(1) == uint64_t(rr >> 64);
      if (!ok)
        fail("uint128-arithmetic", seed);
      g_checks++;
    }
    // the 256 bit battery vs the schoolbook reference .
    struct ref256_t {
      uint64_t w[4]{};
    };
    auto ref_add = [](const ref256_t &a, const ref256_t &b) noexcept {
      ref256_t r{};
      unsigned __int128 carry = 0;
      for (int i = 0; i < 4; ++i) {
        const unsigned __int128 s =
            (unsigned __int128)a.w[i] + b.w[i] + (uint64_t)carry;
        r.w[i] = (uint64_t)s;
        carry = s >> 64;
      }
      return r;
    };
    auto ref_mul = [](const ref256_t &a, const uint64_t c) noexcept {
      ref256_t r{};
      unsigned __int128 carry = 0;
      for (int i = 0; i < 4; ++i) {
        const unsigned __int128 s =
            (unsigned __int128)a.w[i] * c + (uint64_t)carry;
        r.w[i] = (uint64_t)s;
        carry = s >> 64;
      }
      return r;
    };
    auto ref_shl = [](const ref256_t &a, uintlen_t sh) noexcept {
      // the plain limb shift : whole words then the bit remainder .
      ref256_t r{};
      const uintlen_t limb = sh / 64, bit = sh % 64;
      for (int i = 3; i >= 0; --i) {
        const int src = i - int(limb);
        const uint64_t v = (src >= 0) ? a.w[src] : 0;
        const uint64_t hi = (src - 1 >= 0) ? a.w[src - 1] : 0;
        r.w[i] = bit ? ((v << bit) | (hi >> (64 - bit))) : v;
      }
      return r;
    };
    for (uintlen_t round = 0; round < 12; ++round) {
      using u256 = uintN_t<pi_version_v, 256>;
      ref256_t x{};
      u256 a{};
      for (int w = 0; w < 4; ++w) {
        x.w[w] = rng() >> 4; // keep the top small so sums never carry out
        a.nth_word(w) = x.w[w];
      }
      const uint64_t c = uint64_t(rng() >> 32) | 1;
      const uintlen_t sh = uintlen_t(g_div.mod(rng(), 200, seed));
      u256 cb{};
      cb.nth_word(0) = c;
      ref256_t rx = ref_add(x, x);
      u256 sum = a + a;
      ref256_t rm = ref_mul(x, c);
      u256 prd = a * cb;
      ref256_t rs = ref_shl(x, sh);
      u256 shf = a << sh;
      bool ok = true;
      for (int w = 0; w < 4; ++w) {
        ok &= sum.nth_word(w) == rx.w[w];
        ok &= prd.nth_word(w) == rm.w[w];
        ok &= shf.nth_word(w) == rs.w[w];
      }
      if (!ok)
        fail("uint256-arithmetic", seed);
      g_checks++;
    }
    // the dynamic widths : the span view type against the u128 reference .
    for (uintlen_t round = 0; round < 8; ++round) {
      uint64_t wa[2] = {rng() >> 6, rng() >> 40};
      uint64_t wb[2] = {rng() >> 6, 0};
      wb[0] &= wa[0] | (uint64_t(1) << 62);
      wb[1] = 0;
      const unsigned __int128 a = ((unsigned __int128)wa[1] << 64) | wa[0];
      const unsigned __int128 b = wb[0];
      uint64_t va[2] = {wa[0], wa[1]}, vb[2] = {wb[0], wb[1]};
      uint_dyn_t<pi_version_v, false> u(std::span<uint64_t>(va, 2));
      const uint_dyn_t<pi_version_v, true> v(std::span<const uint64_t>(vb, 2));
      u += v;
      unsigned __int128 want = a + b;
      if ((uint64_t)u.nth_word(0) != (uint64_t)want ||
          (uint64_t)u.nth_word(1) != (uint64_t)(want >> 64))
        fail("uintdyn-add", seed);
      u *= uint64_t(3);
      want *= 3;
      if ((uint64_t)u.nth_word(0) != (uint64_t)want ||
          (uint64_t)u.nth_word(1) != (uint64_t)(want >> 64))
        fail("uintdyn-mul", seed);
      // the division routine : the static quotient + remainder pair .
      {
        uint64_t dq[2] = {}, dmn[2] = {(uint64_t)want, (uint64_t)(want >> 64)};
        uint64_t drv[2] = {uint64_t(rng() >> 24) | 1, 0};
        uint_dyn_t<pi_version_v, false> dvq(std::span<uint64_t>(dq, 2));
        uint_dyn_t<pi_version_v, false> dvm(std::span<uint64_t>(dmn, 2));
        uint_dyn_t<pi_version_v, false> dvr(std::span<uint64_t>(drv, 2));
        std::ignore =
            uint_dyn_t<pi_version_v, false>::operator_modulo_and_devide(
                dvq, dvm, dvr);
        const unsigned __int128 q = want / drv[0];
        const unsigned __int128 m = want % drv[0];
        if (dq[0] != (uint64_t)q || dq[1] != (uint64_t)(q >> 64) ||
            dmn[0] != (uint64_t)m || dmn[1] != (uint64_t)(m >> 64))
          fail("uintdyn-division", seed);
      }
      // shifts , bit ops and comparisons on fresh values .
      uint64_t sa[2] = {rng() >> 6, rng() >> 50};
      uint64_t sb[2] = {rng() >> 6, rng() >> 50};
      const uintlen_t amount = uintlen_t(g_div.mod(rng(), 40, seed));
      const unsigned __int128 sref = ((unsigned __int128)sa[1] << 64) | sa[0];
      const unsigned __int128 tref = ((unsigned __int128)sb[1] << 64) | sb[0];
      uint64_t pva[2] = {sa[0], sa[1]}, pvb[2] = {sb[0], sb[1]};
      uint_dyn_t<pi_version_v, false> p(std::span<uint64_t>(pva, 2));
      const uint_dyn_t<pi_version_v, true> qv(
          std::span<const uint64_t>(pvb, 2));
      p <<= amount;
      const unsigned __int128 want_shl = sref << amount;
      if ((uint64_t)p.nth_word(0) != (uint64_t)want_shl ||
          (uint64_t)p.nth_word(1) != (uint64_t)(want_shl >> 64))
        fail("uintdyn-shl", seed);
      p >>= amount;
      if ((uint64_t)p.nth_word(0) != (uint64_t)sref ||
          (uint64_t)p.nth_word(1) != (uint64_t)(sref >> 64))
        fail("uintdyn-shr", seed);
      p &= qv;
      const unsigned __int128 want_and = sref & tref;
      if ((uint64_t)p.nth_word(0) != (uint64_t)want_and ||
          (uint64_t)p.nth_word(1) != (uint64_t)(want_and >> 64))
        fail("uintdyn-and", seed);
      p |= qv;
      const unsigned __int128 want_or = want_and | tref;
      if ((uint64_t)p.nth_word(0) != (uint64_t)want_or ||
          (uint64_t)p.nth_word(1) != (uint64_t)(want_or >> 64))
        fail("uintdyn-or", seed);
      p ^= qv;
      const unsigned __int128 want_xor = want_or ^ tref;
      if ((uint64_t)p.nth_word(0) != (uint64_t)want_xor ||
          (uint64_t)p.nth_word(1) != (uint64_t)(want_xor >> 64))
        fail("uintdyn-xor", seed);
      g_checks++;
    }
    // the ascii round trips .
    for (uintlen_t round = 0; round < 8; ++round) {
      const uint64_t x = rng();
      char buf1[32]{}, buf2[32]{};
      u64 a{};
      a.nth_word(0) = x;
      const uintlen_t len = a.to_ascii(buf1, sizeof(buf1));
      std::snprintf(buf2, sizeof(buf2), "%llu", (unsigned long long)x);
      if (std::string(buf1, len) != std::string(buf2))
        fail("uint64-to-ascii", seed);
      u64 back{};
      back.unchecked_from_ascii(std::span<const char>(buf1, len));
      if (back.nth_word(0) != x)
        fail("uint64-from-ascii", seed);
      using u128 = uintN_t<pi_version_v, 128>;
      u128 big{}, big2{};
      const unsigned __int128 v =
          ((unsigned __int128)(uint64_t)rng() << 64) | (uint64_t)rng();
      for (int w = 0; w < 2; ++w)
        big.nth_word(w) = ((const uint64_t *)&v)[w];
      char b3[48]{};
      const uintlen_t l3 = big.to_ascii(b3, sizeof(b3));
      big2.unchecked_from_ascii(std::span<const char>(b3, l3));
      if (big2.nth_word(0) != (uint64_t)v ||
          big2.nth_word(1) != (uint64_t)(v >> 64))
        fail("uint128-ascii-roundtrip", seed);
      g_checks++;
    }
  }

  std::printf("  [s25]\n");
  // 25. the scc ORDER contract + its consumers . the tarjan row emission
  //     sequence is a REVERSE topological order of the condensation and
  //     the partition is invariant under the entry order ; the reversed
  //     row sequence is a topological order ; in the unique destination
  //     copy graph every multi node row is one simple cycle walked in
  //     discovery order ; resolve_parallel_copies serializes the parallel
  //     semantics whatever the input pair order ; the topo scc kernel
  //     rows are topological ; calculate_too_much_t 's immediate
  //     dominators match the multi entry kernel over the condensation 's
  //     source components and its wave numbers strictly increase along
  //     the condensation ; the reachability checker answers can_reach
  //     exactly as the brute condensation reachability .
  {
    fuzz_graph_t g = make_fuzz_graph(rng, seed, 1, 32, 5);
    const uintlen_t n = g.n;
    auto canon = [&](const treversal_result_t<pi_version_v> &sccs) noexcept {
      std::vector<std::vector<uintlen_t>> rows{};
      for (auto &&row : sccs.range()) {
        if (std::ranges::empty(row))
          continue;
        std::vector<uintlen_t> members(std::ranges::begin(row),
                                       std::ranges::end(row));
        std::ranges::sort(members);
        rows.push_back(std::move(members));
      }
      std::ranges::sort(rows);
      return rows;
    };
    auto rows_of = [&](const treversal_result_t<pi_version_v> &sccs) noexcept {
      std::vector<std::vector<uintlen_t>> rows{};
      for (auto &&row : sccs.range())
        rows.emplace_back(std::ranges::begin(row), std::ranges::end(row));
      return rows;
    };
    auto index_of =
        [&](const std::vector<std::vector<uintlen_t>> &rows) noexcept {
          std::vector<uintlen_t> row_of(n, uintlen_t(-1));
          for (uintlen_t k = 0; k < rows.size(); ++k)
            for (uintlen_t node : rows[k])
              row_of[node] = k;
          return row_of;
        };
    // three entry orders : the identity , the reversed , a permutation
    std::vector<uintlen_t> ident(n), rev(n), shuf(n);
    for (uintlen_t i = 0; i < n; ++i) {
      ident[i] = i;
      rev[i] = n - 1 - i;
    }
    shuf = ident;
    for (uintlen_t i = n; i-- > 1;) {
      const uintlen_t j = uintlen_t(g_div.mod(rng(), i + 1, seed));
      std::swap(shuf[i], shuf[j]);
    }
    auto order_of = [&](const std::vector<uintlen_t> &entry) noexcept {
      return calculate_strongly_connected_components_with_order<pi_version_v>(
          g.succs_f, entry);
    };
    // the partition is invariant under the entry order
    const auto part_ident = canon(order_of(ident));
    if (canon(order_of(rev)) != part_ident ||
        canon(order_of(shuf)) != part_ident)
      fail("scc-entry-order-partition", seed);
    g_checks++;
    // the emission order is reverse topological ( every edge crosses
    // backward ) and the reversed row sequence is a topological processing
    // order ( walking the rows backward every cross row edge points
    // forward , at a not yet walked row )
    const std::vector<uintlen_t> *entries[] = {&ident, &rev, &shuf};
    for (const auto *entry : entries) {
      const auto rows = rows_of(order_of(*entry));
      const auto row_of = index_of(rows);
      for (uintlen_t u = 0; u < n; ++u)
        for (uintlen_t v : g.succs[u])
          if (row_of[v] > row_of[u])
            fail("scc-emission-not-reverse-topological", seed);
      std::vector<uint8_t> seen(n, 0);
      bool topo = true;
      for (uintlen_t k = uintlen_t(rows.size()); k-- > 0;) {
        for (uintlen_t u : rows[k])
          for (uintlen_t v : g.succs[u]) {
            bool same_row = false;
            for (uintlen_t m : rows[k])
              same_row = same_row || m == v;
            if (!same_row && seen[v])
              topo = false;
          }
        for (uintlen_t u : rows[k])
          seen[u] = 1;
      }
      if (!topo)
        fail("scc-reversed-not-topological", seed);
      g_checks++;
    }
    // the unique destination copy graph : every multi node row is one
    // simple cycle walked in discovery order ( member[i] -> member[i+1] ,
    // the last -> the first ) , and every member has exactly one in scc
    // out edge — the shape resolve_parallel_copies 's cycle walk relies on
    {
      std::vector<std::vector<uintlen_t>> copy_succs(n);
      std::vector<uintlen_t> src_of(n, uintlen_t(-1));
      for (uintlen_t dst = 0; dst < n; ++dst) {
        if (g_div.mod(rng(), 4, seed) == 0)
          continue; // never written
        const uintlen_t src = uintlen_t(g_div.mod(rng(), n, seed));
        if (src != dst)
          src_of[dst] = src; // the identity pairs are dropped
      }
      for (uintlen_t dst = 0; dst < n; ++dst)
        if (src_of[dst] != uintlen_t(-1))
          copy_succs[src_of[dst]].push_back(dst);
      const auto rows =
          rows_of(calculate_strongly_connected_components<pi_version_v>(
              make_basic_forest<pi_version_v>(copy_succs)));
      for (auto &&row : rows) {
        const uintlen_t k = uintlen_t(row.size());
        if (k < 2)
          continue;
        for (uintlen_t i = 0; i < k; ++i) {
          const uintlen_t next = row[(i + 1) % k];
          bool found = false;
          uintlen_t in_scc_out = 0;
          for (uintlen_t v : copy_succs[row[i]]) {
            found = found || v == next;
            bool in_scc = false;
            for (uintlen_t m : row)
              in_scc = in_scc || m == v;
            in_scc_out += in_scc;
          }
          if (!found || in_scc_out != 1)
            fail("scc-copy-row-not-a-cycle-walk", seed);
          g_checks++;
        }
      }
      // resolve_parallel_copies over the same program : the emitted
      // moves serialize the parallel semantics — every var read is still
      // fresh ( or a saved temp ) and the final state equals the parallel
      // reference — under the original and the shuffled input pair order
      {
        std::vector<std::pair<uintlen_t, uintlen_t>> pairs{};
        for (uintlen_t dst = 0; dst < n; ++dst)
          if (src_of[dst] != uintlen_t(-1))
            pairs.emplace_back(src_of[dst], dst);
        std::vector<std::pair<uintlen_t, uintlen_t>> shuffled = pairs;
        for (uintlen_t i = uintlen_t(shuffled.size()); i-- > 1;) {
          const uintlen_t j = uintlen_t(g_div.mod(rng(), i + 1, seed));
          std::swap(shuffled[i], shuffled[j]);
        }
        for (uintlen_t variant = 0; variant < 2 && !pairs.empty(); ++variant) {
          const auto &prog = variant ? shuffled : pairs;
          std::vector<uint64_t> orig(n), mem(n);
          std::vector<uint8_t> fresh(n, 1);
          std::vector<uint64_t> temp_mem{};
          for (uintlen_t v = 0; v < n; ++v) {
            orig[v] = rng();
            mem[v] = orig[v];
          }
          resolve_parallel_copies<pi_version_v>(
              uintlen_t(prog.size()),
              [&](uintlen_t i) noexcept { return prog[i].second; },
              [&](uintlen_t i) noexcept { return prog[i].first; },
              [&]() noexcept {
                temp_mem.push_back(0);
                return uintlen_t(n + temp_mem.size() - 1);
              },
              [&](uintlen_t dst, uintlen_t src, uintlen_t, uintlen_t) noexcept {
                if (src < n && !fresh[src])
                  fail("par-copy-read-stale", seed);
                g_checks++;
                const uint64_t value = src < n ? mem[src] : temp_mem[src - n];
                if (dst < n) {
                  mem[dst] = value;
                  fresh[dst] = 0;
                } else {
                  temp_mem[dst - n] = value;
                }
              });
          for (uintlen_t dst = 0; dst < n; ++dst) {
            const uintlen_t src = src_of[dst];
            const uint64_t want =
                (src == uintlen_t(-1) || src == dst) ? orig[dst] : orig[src];
            if (mem[dst] != want)
              fail("par-copy-final-state", seed);
            g_checks++;
          }
        }
      }
    }
    // the topo scc kernel : topological rows , the same partition
    {
      const auto sccs =
          calculate_strongly_connected_components<pi_version_v>(g.succs_f);
      const auto topo_rows = rows_of(
          calculate_graph_topo_scc_order<pi_version_v>(sccs, g.succs_f));
      const auto topo_of = index_of(topo_rows);
      bool is_topo = true;
      for (uintlen_t u = 0; u < n; ++u)
        for (uintlen_t v : g.succs[u])
          if (topo_of[v] < topo_of[u])
            is_topo = false;
      if (!is_topo)
        fail("topo-scc-order-not-topological", seed);
      g_checks++;
      if (canon(calculate_strongly_connected_components<pi_version_v>(
              g.succs_f)) != canon(sccs))
        fail("topo-scc-partition", seed);
      g_checks++;
    }
    // calculate_too_much_t : the wave numbers strictly increase along
    // every condensation path , and the immediate dominators match the
    // multi entry kernel over the condensation 's source components
    {
      auto too_much = calculate_too_much_t<pi_version_v>::make(g.succs);
      const auto rows = rows_of(
          calculate_strongly_connected_components<pi_version_v>(g.succs_f));
      const auto row_of = index_of(rows);
      const auto &waves = too_much.sequenced_components.first;
      for (uintlen_t s = 0; s < n; ++s) {
        std::vector<uint8_t> done(n, 0);
        std::vector<uintlen_t> stack(g.succs[s].begin(), g.succs[s].end());
        while (!stack.empty()) {
          const uintlen_t v = stack.back();
          stack.pop_back();
          if (done[v])
            continue;
          done[v] = 1;
          if (row_of[v] != row_of[s]) {
            const intlen_t wu = waves[s];
            const intlen_t wv = waves[v];
            if ((wu < 0 ? -wu : wu) >= (wv < 0 ? -wv : wv))
              fail("wave-not-monotone", seed);
            g_checks++;
          }
          for (uintlen_t t : g.succs[v])
            if (!done[t])
              stack.push_back(t);
        }
      }
      std::vector<uintlen_t> structural_roots{};
      for (auto &&row : rows)
        if (!row.empty() && (waves[row[0]] == 1 || waves[row[0]] == -1))
          for (uintlen_t node : row)
            structural_roots.push_back(node);
      auto ref_idoms = calculate_dominators_from_entries<pi_version_v>(
          structural_roots, g.succs_f);
      if (ref_idoms.size() != n)
        fail("too-much-idom-size", seed);
      for (uintlen_t v = 0; v < n; ++v) {
        if (too_much.immidiate_dominators[v] != ref_idoms[v])
          fail("too-much-idoms", seed);
        g_checks++;
      }
    }
    // the reachability checker : can_reach exactly as the brute
    // condensation reachability ( its two hll sweeps — forward over the
    // emission , backward over the reversed emission — are the order
    // consumers under test )
    {
      fuzz_graph_t small = make_fuzz_graph(rng, seed, 1, 12, 4);
      std::vector<std::vector<uint8_t>> reach(small.n,
                                              std::vector<uint8_t>(small.n, 0));
      for (uintlen_t s = 0; s < small.n; ++s) {
        reach[s][s] = 1;
        std::vector<uintlen_t> stack{s};
        while (!stack.empty()) {
          const uintlen_t u = stack.back();
          stack.pop_back();
          for (uintlen_t v : small.succs[u])
            if (!reach[s][v]) {
              reach[s][v] = 1;
              stack.push_back(v);
            }
        }
      }
      reachability_checker_t<pi_version_v> checker(small.succs);
      for (uintlen_t u = 0; u < small.n; ++u)
        for (uintlen_t v = 0; v < small.n; ++v)
          if (checker.can_reach(u, v) != bool(reach[u][v]))
            fail("reach-can-reach", seed);
      g_checks++;
    }
  }

  std::printf("  [s26]\n");
  // 26. the dijkstra family : the parent returning variants against the
  //     Bellman Ford reference , the events kernel 's settle / drop /
  //     select / stale / hit stream against the reference distances , the
  //     early exit contract , the reweight wrapper ( a zero and a {0,1}
  //     potential keep the reduced weights positive , and the reduced
  //     distances telescope : d' = d + p(to) - p(from) ) , and the A star
  //     path ( the walked path length equals the reference shortest
  //     distance , potentials {0,1} with weights >= 2 keep it positive ) .
  {
    fuzz_graph_t g = make_fuzz_graph(rng, seed, 2, 12, 4);
    const uintlen_t n = g.n;
    const uintlen_t entry = g.entries[0];
    const uintlen_t ec = g.succs_f.edge_count();
    std::vector<uint64_t> w(ec);
    for (uintlen_t se = 0; se < ec; ++se)
      w[se] = 2 + rng() % 48;
    const uint64_t inf = distance_inf<pi_version_v, uint64_t>();
    std::vector<uint64_t> dist(n, inf);
    dist[entry] = 0;
    for (bool bf = true; bf;) {
      bf = false;
      for (uintlen_t u = 0; u < n; ++u) {
        if (dist[u] == inf)
          continue;
        for (uintlen_t se : g.succs_f.index_range()[u]) {
          const uintlen_t v = g.succs_f.edges[se];
          if (dist[u] + w[se] < dist[v]) {
            dist[v] = dist[u] + w[se];
            bf = true;
          }
        }
      }
    }
    // the parents returning variant : distances match and every parent
    // edge is tight ( a shortest path tree edge )
    std::vector<uintlen_t> parents{};
    {
      auto [pars, ds] =
          calculate_shortest_positive_path_distanced<pi_version_v>(
              entry, g.succs_f, w);
      parents = std::move(pars);
      for (uintlen_t v = 0; v < n; ++v)
        if (ds[v] != dist[v])
          fail("dijkstra-distanced-distance", seed);
      g_checks++;
      for (uintlen_t v = 0; v < n; ++v) {
        if (v == entry || dist[v] == inf) {
          if (parents[v] != uintlen_t(-1))
            fail("dijkstra-parent-of-unreached", seed);
          g_checks++;
          continue;
        }
        bool tight = false;
        for (uintlen_t u = 0; u < n && !tight; ++u)
          if (dist[u] != inf && parents[v] == u)
            for (uintlen_t se : g.succs_f.index_range()[u])
              if (g.succs_f.edges[se] == v && dist[u] + w[se] == dist[v])
                tight = true;
        if (!tight)
          fail("dijkstra-parent-not-tight", seed);
        g_checks++;
      }
      // the parents only variant is the same kernel : identical parents
      auto pars2 =
          calculate_shortest_positive_path<pi_version_v>(entry, g.succs_f, w);
      for (uintlen_t v = 0; v < n; ++v)
        if (pars2[v] != parents[v])
          fail("dijkstra-parents-variants-differ", seed);
      g_checks++;
    }
    // the events kernel : the settle order is non decreasing in the final
    // distance , every reachable non entry node is hit exactly once and
    // the hit edge is tight , drops and selects never violate the
    // distance invariant , stale + hit = the pop count
    {
      std::vector<uint64_t> buf(ec + n, inf);
      std::vector<uintlen_t> settle_order{};
      std::vector<uintlen_t> hit_of(n, uintlen_t(-1));
      std::vector<uintlen_t> drop_count(n, 0), select_count(n, 0);
      uintlen_t pops = 0, stales = 0;
      auto entry_ev = [&](uintlen_t i) noexcept {
        settle_order.push_back(i);
        return false;
      };
      auto exit_ev = [](auto &&...) noexcept { return false; };
      auto drop_ev = [&](uintlen_t se, uintlen_t u, uintlen_t v) noexcept {
        if (dist[u] + w[se] < dist[v])
          fail("dijkstra-drop-violates-distance", seed);
        drop_count[v]++;
        return false;
      };
      auto select_ev = [&](uintlen_t se, uintlen_t u, uintlen_t v) noexcept {
        if (dist[v] > dist[u] + w[se])
          fail("dijkstra-select-violates-distance", seed);
        select_count[v]++;
        return false;
      };
      auto stale_ev = [&](uintlen_t) noexcept {
        stales++;
        return false;
      };
      auto hit_ev = [&](uintlen_t se) noexcept {
        pops++;
        const auto [u, v] = g.succs_f.get_edge_from_to(se);
        if (hit_of[v] != uintlen_t(-1))
          fail("dijkstra-double-hit", seed);
        hit_of[v] = se;
        if (dist[u] + w[se] != dist[v])
          fail("dijkstra-hit-not-tight", seed);
        return false;
      };
      calculate_shortest_positive_path_entry_edge_distance_events<pi_version_v>(
          std::span<uint64_t>(buf), entry, g.succs_f,
          [&](uintlen_t se, uintlen_t, uintlen_t) noexcept { return w[se]; },
          entry_ev, exit_ev, drop_ev, select_ev, stale_ev, hit_ev);
      for (uintlen_t k = 0; k < settle_order.size(); ++k) {
        const uintlen_t i = settle_order[k];
        if (buf[i] != dist[i])
          fail("dijkstra-events-distance", seed);
        if (dist[i] == inf)
          fail("dijkstra-settles-unreached", seed);
        if (k && dist[settle_order[k - 1]] > dist[i])
          fail("dijkstra-settle-not-monotone", seed);
        g_checks++;
      }
      // the queue accounting : every select is one push and the drained
      // heap pops every push exactly once ( a hit or a stale ) , so the
      // pop events and the select events must balance .
      uintlen_t selects{};
      for (uintlen_t v = 0; v < n; ++v)
        selects += select_count[v];
      if (stales + pops != selects)
        fail("dijkstra-pop-accounting", seed);
      for (uintlen_t v = 0; v < n; ++v) {
        const bool expect_hit = v != entry && dist[v] != inf;
        if (expect_hit != (hit_of[v] != uintlen_t(-1)))
          fail("dijkstra-hit-set", seed);
        g_checks++;
      }
      // the early exit at the first entry event : nothing settles but the
      // entry itself stays at zero
      {
        std::vector<uint64_t> buf2(ec + n, inf);
        uintlen_t entries_ev = 0;
        calculate_shortest_positive_path_entry_edge_distance_events<
            pi_version_v>(
            std::span<uint64_t>(buf2), entry, g.succs_f,
            [&](uintlen_t se, uintlen_t, uintlen_t) noexcept { return w[se]; },
            [&](uintlen_t) noexcept {
              entries_ev++;
              return true;
            },
            [](auto &&...) noexcept { return false; },
            [](auto &&...) noexcept { return false; },
            [](auto &&...) noexcept { return false; },
            [](auto &&...) noexcept { return false; },
            [](auto &&...) noexcept { return false; });
        if (entries_ev != 1 || buf2[entry] != 0)
          fail("dijkstra-early-exit-first", seed);
        for (uintlen_t v = 0; v < n; ++v)
          if (v != entry && buf2[v] != inf)
            fail("dijkstra-early-exit-untouched", seed);
        g_checks++;
      }
    }
    // the reweight wrapper : zero potentials give the plain distances ,
    // {0,1} potentials telescope ( d'[v] == d[v] + p[v] - p[entry] )
    {
      std::vector<uint64_t> p(n);
      for (uintlen_t v = 0; v < n; ++v)
        p[v] = rng() % 2;
      std::vector<uint64_t> buf(ec + n, inf);
      calculate_shortest_positive_path_entry_edge_distance_reweight<
          pi_version_v>(
          std::span<uint64_t>(buf), entry, g.succs_f, w, p,
          [](auto &&...) noexcept { return false; },
          [](auto &&...) noexcept { return false; },
          [](auto &&...) noexcept { return false; },
          [](auto &&...) noexcept { return false; },
          [](auto &&...) noexcept { return false; },
          [](auto &&...) noexcept { return false; });
      for (uintlen_t v = 0; v < n; ++v) {
        const uint64_t want = dist[v] == inf ? inf : dist[v] + p[v] - p[entry];
        if (buf[v] != want)
          fail("dijkstra-reweight-telescoping", seed);
        g_checks++;
      }
      std::vector<uint64_t> zeros(n, 0);
      std::vector<uint64_t> buf2(ec + n, inf);
      calculate_shortest_positive_path_entry_edge_distance_reweight<
          pi_version_v>(
          std::span<uint64_t>(buf2), entry, g.succs_f, w, zeros,
          [](auto &&...) noexcept { return false; },
          [](auto &&...) noexcept { return false; },
          [](auto &&...) noexcept { return false; },
          [](auto &&...) noexcept { return false; },
          [](auto &&...) noexcept { return false; },
          [](auto &&...) noexcept { return false; });
      for (uintlen_t v = 0; v < n; ++v)
        if (buf2[v] != dist[v])
          fail("dijkstra-reweight-zero-potential", seed);
      g_checks++;
    }
    // the A star path : the walked path length equals the reference
    // shortest distance ( {0,1} potentials keep the reduced weights
    // positive because every weight is >= 2 ) ; an unreachable exit
    // yields the empty path
    {
      const uintlen_t exit_i = uintlen_t(g_div.mod(rng(), n, seed));
      std::vector<uint64_t> p(n);
      for (uintlen_t v = 0; v < n; ++v)
        p[v] = rng() % 2;
      auto path =
          calculate_A_start_path<pi_version_v>(entry, exit_i, g.succs_f, w, p);
      if (dist[exit_i] == inf) {
        if (!path.empty())
          fail("dijkstra-astar-unreachable-path", seed);
        g_checks++;
      } else if (exit_i == entry) {
        if (!path.empty())
          fail("dijkstra-astar-self-path", seed);
        g_checks++;
      } else {
        uint64_t len = 0;
        uintlen_t at = entry;
        for (uintlen_t k = 0; k < path.size(); ++k) {
          const uintlen_t se = path[k];
          const auto [u, v] = g.succs_f.get_edge_from_to(se);
          if (u != at)
            fail("dijkstra-astar-path-not-walkable", seed);
          len += w[se];
          at = v;
        }
        if (at != exit_i)
          fail("dijkstra-astar-path-not-to-exit", seed);
        if (len != dist[exit_i])
          fail("dijkstra-astar-not-shortest", seed);
        g_checks++;
      }
    }
  }

  std::printf("  [s27]\n");
  // 27. the dependency graph family ( deps.hpp , udeps.hpp , rdeps.hpp ,
  //     stated.hpp , bdeps.hpp ) : the uni graph 's Kahn waves ( the wave
  //     count is the DAG height + 1 , everything completes ) , the cycle
  //     taint set stays incomplete with no unrecoverables , the three
  //     dynamic make_edge cases , the unsafe variant 's free list
  //     recycling rounds , the bidirectional signal graph 's seed set +
  //     convergence , and the event driven graph 's per wave event
  //     accounting ( every passively triggered id makes one event , every
  //     event ignites joins and defuses exactly once ) .
  {
    // (a) the uni graph : a random DAG ( edges only u -> v with u < v ,
    // duplicates allowed ) resolved by the all at once completion driver
    const uintlen_t n_a = uintlen_t(2 + g_div.mod(rng(), 9, seed));
    std::vector<std::vector<uintlen_t>> succs_a(n_a);
    for (uintlen_t u = 0; u + 1 < n_a; ++u) {
      const uintlen_t outs = uintlen_t(g_div.mod(rng(), 3, seed));
      for (uintlen_t k = 0; k < outs; ++k)
        succs_a[u].push_back(
            uintlen_t(1 + u + g_div.mod(rng(), n_a - 1 - u, seed)));
      if (g_div.mod(rng(), 8, seed) == 0 && !succs_a[u].empty())
        succs_a[u].push_back(succs_a[u][0]); // a duplicate edge
    }
    uintlen_t height_a = 0;
    {
      std::vector<uintlen_t> deg(n_a, 0), level(n_a, 0), stack{};
      for (uintlen_t u = 0; u < n_a; ++u)
        for (uintlen_t v : succs_a[u])
          deg[v]++;
      for (uintlen_t v = 0; v < n_a; ++v)
        if (!deg[v])
          stack.push_back(v);
      while (!stack.empty()) {
        const uintlen_t u = stack.back();
        stack.pop_back();
        height_a = std::max(height_a, level[u]);
        for (uintlen_t v : succs_a[u]) {
          level[v] = std::max(level[v], level[u] + 1);
          if (!--deg[v])
            stack.push_back(v);
        }
      }
    }
    {
      signal_uni_dependency_graph_t<pi_version_v> gr{};
      std::vector<base_node_id_t<pi_version_v>> ids(n_a);
      gr.make_nodes(std::span(ids));
      for (uintlen_t u = 0; u < n_a; ++u)
        for (uintlen_t v : succs_a[u])
          if (!gr.make_edge(ids[u], ids[v]))
            fail("uni-make-edge", seed);
      gr.seed_all_nodes();
      const uintlen_t limit = n_a + 5;
      const uintlen_t rest =
          gr.run_all(limit, [&gr](auto &&, auto id) noexcept {
            gr.defuse(id, true, false, true);
          });
      if (limit - rest != height_a + 1)
        fail("uni-wave-count", seed);
      g_checks++;
      for (uintlen_t v = 0; v < n_a; ++v) {
        if (!gr.is_complete(ids[v]))
          fail("uni-not-complete", seed);
        g_checks++;
      }
      // a re run has nothing left to do
      if (gr.run_all(limit, [&gr](auto &&, auto id) noexcept {
            gr.defuse(id, true, false, true);
          }) != limit)
        fail("uni-re-run-not-quiescent", seed);
      g_checks++;
    }
    // (b) the uni graph : a cycle taints everything downstream
    {
      const uintlen_t n_b = 7;
      std::vector<std::vector<uintlen_t>> succs_b(n_b);
      const uintlen_t clen = uintlen_t(2 + g_div.mod(rng(), 3, seed));
      for (uintlen_t k = 0; k + 1 < clen; ++k)
        succs_b[k] = {k + 1};       // 0 -> 1 -> ... -> clen-1
      succs_b[clen - 1] = {0};      // ... -> 0 ( the cycle )
      succs_b[1].push_back(3);      // the cycle reaches 3
      succs_b[n_b - 2] = {n_b - 1}; // an independent pair
      signal_uni_dependency_graph_t<pi_version_v> gr{};
      std::vector<base_node_id_t<pi_version_v>> ids(n_b);
      gr.make_nodes(std::span(ids));
      for (uintlen_t u = 0; u < n_b; ++u)
        for (uintlen_t v : succs_b[u])
          (void)gr.make_edge(ids[u], ids[v]);
      gr.seed_all_nodes();
      gr.run_all(n_b + 5, [&gr](auto &&, auto id) noexcept {
        gr.defuse(id, true, false, true);
      });
      std::vector<uint8_t> tainted(n_b, 0);
      std::vector<uintlen_t> stack{0, 1}; // the cycle members 0 and 1
      while (!stack.empty()) {
        const uintlen_t u = stack.back();
        stack.pop_back();
        if (tainted[u])
          continue;
        tainted[u] = 1;
        for (uintlen_t v : succs_b[u])
          stack.push_back(v);
      }
      for (uintlen_t v = 0; v < n_b; ++v) {
        if (gr.is_complete(ids[v]) == bool(tainted[v]))
          fail("uni-cycle-taint-set", seed);
        if (gr.is_unrecoverable(ids[v]))
          fail("uni-cycle-unrecoverable", seed);
        g_checks++;
      }
    }
    // (c) the uni graph : the three dynamic make_edge cases
    {// a completed dependency takes a fresh dependant with no wait
     {signal_uni_dependency_graph_t<pi_version_v> gr{};
    std::vector<base_node_id_t<pi_version_v>> ids(2);
    gr.make_nodes(std::span(ids));
    (void)gr.make_edge(ids[0], ids[1]);
    (void)gr.query(ids[0]);
    (void)gr.query(ids[1]);
    gr.run_all(9, [&gr](auto &&, auto id) noexcept {
      gr.defuse(id, true, false, true);
    });
    if (!gr.is_complete(ids[0]) || !gr.is_complete(ids[1]))
      fail("uni-dyn-pre", seed);
    const auto fresh = gr.make_node();
    if (!gr.make_edge(ids[0], fresh))
      fail("uni-dyn-case1-edge", seed);
    if (!gr.query(fresh))
      fail("uni-dyn-case1-query", seed);
    gr.run_all(9, [&gr](auto &&, auto id) noexcept {
      gr.defuse(id, true, false, true);
    });
    if (!gr.is_complete(fresh) || gr.is_unrecoverable(fresh))
      fail("uni-dyn-case1-complete", seed);
    g_checks++;
  }
  // an incomplete dependency to an incomplete ready dependant grows
  // the wait and still converges ( the dep is created after the first
  // wave so it is incomplete at edge time )
  {
    signal_uni_dependency_graph_t<pi_version_v> gr{};
    std::vector<base_node_id_t<pi_version_v>> ids(3);
    gr.make_nodes(std::span(ids));
    (void)gr.make_edge(ids[0], ids[1]); // a1 -> a2 -> b
    (void)gr.make_edge(ids[1], ids[2]);
    (void)gr.query(ids[0]);
    (void)gr.query(ids[1]);
    (void)gr.query(ids[2]);
    gr.run_all(1, [&gr](auto &&, auto id) noexcept {
      gr.defuse(id, true, false, true);
    }); // wave 1 : a1 completes
    if (!gr.is_complete(ids[0]))
      fail("uni-dyn-case2-wave1", seed);
    if (gr.is_complete(ids[2]))
      fail("uni-dyn-case2-pending", seed);
    const auto d = gr.make_node();
    if (!gr.make_edge(d, ids[2]))
      fail("uni-dyn-case2-edge", seed);
    if (!gr.query(d))
      fail("uni-dyn-case2-query", seed);
    gr.run_all(9, [&gr](auto &&, auto id) noexcept {
      gr.defuse(id, true, false, true);
    });
    if (!gr.is_complete(d) || !gr.is_complete(ids[2]))
      fail("uni-dyn-case2-complete", seed);
    if (gr.is_unrecoverable(ids[2]))
      fail("uni-dyn-case2-clean", seed);
    g_checks++;
  }
  // an incomplete dependency to a completed dependant fails the edge
  // and the dependant goes unrecoverable ; a self edge fails ; a
  // completed dependency to the completed dependant is inert
  {
    signal_uni_dependency_graph_t<pi_version_v> gr{};
    std::vector<base_node_id_t<pi_version_v>> ids(2);
    gr.make_nodes(std::span(ids));
    (void)gr.query(ids[0]);
    (void)gr.query(ids[1]);
    gr.run_all(9, [&gr](auto &&, auto id) noexcept {
      gr.defuse(id, true, false, true);
    });
    if (!gr.is_complete(ids[0]) || !gr.is_complete(ids[1]))
      fail("uni-dyn-pre3", seed);
    const auto fresh_dep = gr.make_node();
    if (gr.make_edge(fresh_dep, ids[0]))
      fail("uni-dyn-case3-edge-fails", seed);
    if (!gr.is_unrecoverable(ids[0]))
      fail("uni-dyn-case3-unrecoverable", seed);
    if (gr.make_edge(ids[1], ids[1]))
      fail("uni-self-edge-fails", seed);
    g_checks++;
  }
}
// (d) the unsafe variant : the free list recycling rounds
{
  const uintlen_t n_d = uintlen_t(3 + g_div.mod(rng(), 8, seed));
  std::vector<std::vector<uintlen_t>> succs_d(n_d);
  for (uintlen_t u = 0; u + 1 < n_d; ++u) {
    const uintlen_t outs = uintlen_t(g_div.mod(rng(), 3, seed));
    for (uintlen_t k = 0; k < outs; ++k)
      succs_d[u].push_back(
          uintlen_t(1 + u + g_div.mod(rng(), n_d - 1 - u, seed)));
  }
  signal_unsafe_uni_dependency_graph_t<pi_version_v> gr{};
  std::vector<base_node_id_t<pi_version_v>> ids(n_d);
  gr.make_nodes(std::span(ids));
  for (uintlen_t u = 0; u < n_d; ++u)
    for (uintlen_t v : succs_d[u])
      gr.make_edge(ids[u], ids[v]);
  gr.seed_all_nodes();
  gr.run_all(n_d + 5,
             [&gr](auto &&, auto id) noexcept { gr.defuse_and_free(id); });
  if (gr.node_count() != 0)
    fail("unsafe-round1-not-freed", seed);
  g_checks++;
  // round 2 : a fresh random DAG over the recycled pool
  std::vector<std::vector<uintlen_t>> succs_e(n_d);
  for (uintlen_t u = 0; u + 1 < n_d; ++u) {
    const uintlen_t outs = uintlen_t(g_div.mod(rng(), 3, seed));
    for (uintlen_t k = 0; k < outs; ++k)
      succs_e[u].push_back(
          uintlen_t(1 + u + g_div.mod(rng(), n_d - 1 - u, seed)));
  }
  std::vector<base_node_id_t<pi_version_v>> ids2(n_d);
  gr.make_nodes(std::span(ids2));
  for (uintlen_t u = 0; u < n_d; ++u)
    for (uintlen_t v : succs_e[u])
      gr.make_edge(ids2[u], ids2[v]);
  gr.seed_all_nodes();
  gr.run_all(n_d + 5,
             [&gr](auto &&, auto id) noexcept { gr.defuse_and_free(id); });
  if (gr.node_count() != 0)
    fail("unsafe-round2-not-freed", seed);
  g_checks++;
}
// (e) the bidirectional signal graph ( scheduler.md 's protocol ) :
// born asleep nodes , the all at once completion driver . the seed
// wave is exactly the no parent or no child nodes , the machine
// converges , nothing goes unrecoverable
{
  const uintlen_t n_e = uintlen_t(2 + g_div.mod(rng(), 9, seed));
  std::vector<std::vector<uintlen_t>> succs_f(n_e);
  for (uintlen_t u = 0; u + 1 < n_e; ++u) {
    const uintlen_t outs = uintlen_t(g_div.mod(rng(), 3, seed));
    for (uintlen_t k = 0; k < outs; ++k)
      succs_f[u].push_back(
          uintlen_t(1 + u + g_div.mod(rng(), n_e - 1 - u, seed)));
  }
  signal_dependency_graph_t<pi_version_v, states_ns::states_e::max_invalid_v>
      gr{};
  using bidir_id_t = base_node_id_t<pi_version_v>;
  using bidir_space_t =
      base_state_space_t<pi_version_v, states_ns::states_e::max_invalid_v>;
  std::vector<bidir_id_t> ids(n_e);
  for (uintlen_t v = 0; v < n_e; ++v) {
    const auto trig =
        states_ns::states_e(uint32_t(1 + g_div.mod(rng(), 4, seed)));
    ids[v] = gr.make_node(bidir_space_t{states_ns::states_e::none, trig},
                          bidir_space_t{states_ns::states_e::none, trig});
  }
  for (uintlen_t u = 0; u < n_e; ++u)
    for (uintlen_t v : succs_f[u])
      if (!gr.make_edge(ids[u], ids[v]))
        fail("bidir-make-edge", seed);
  for (uintlen_t v = 0; v < n_e; ++v)
    (void)gr.query(ids[v], basic_dependency_graph_flags_e::bidirectional);
  const uintlen_t limit = n_e + 5;
  const uintlen_t rest = gr.run_all(
      limit,
      [&gr](auto &&, const previous_states_t<pi_version_v,
                                             states_ns::states_e::max_invalid_v>
                         &sig) noexcept {
        gr.defuse(sig.id, gr.resolved_state_v,
                  basic_dependency_graph_flags_e::bidirectional);
      });
  if (limit - rest > limit)
    fail("bidir-wave-limit", seed);
  for (uintlen_t v = 0; v < n_e; ++v) {
    if (gr.is_unrecoverable(ids[v]))
      fail("bidir-unrecoverable", seed);
    if (gr.is_unresolved(ids[v], basic_dependency_graph_flags_e::bidirectional))
      fail("bidir-not-complete", seed);
    g_checks++;
  }
  // the seed wave : a fresh graph run one wave at a time , the first
  // wave is exactly the no parent or no child nodes
  {
    signal_dependency_graph_t<pi_version_v, states_ns::states_e::max_invalid_v>
        gr2{};
    std::vector<bidir_id_t> ids2(n_e);
    for (uintlen_t v = 0; v < n_e; ++v) {
      const auto trig =
          states_ns::states_e(uint32_t(1 + g_div.mod(rng(), 4, seed)));
      ids2[v] = gr2.make_node(bidir_space_t{states_ns::states_e::none, trig},
                              bidir_space_t{states_ns::states_e::none, trig});
    }
    for (uintlen_t u = 0; u < n_e; ++u)
      for (uintlen_t v : succs_f[u])
        (void)gr2.make_edge(ids2[u], ids2[v]);
    std::vector<uint8_t> is_seed(n_e, 0);
    for (uintlen_t v = 0; v < n_e; ++v) {
      bool has_parent = false, has_child = false;
      for (uintlen_t u = 0; u < n_e; ++u)
        for (uintlen_t c : succs_f[u])
          if (c == v)
            has_parent = true;
      has_child = !succs_f[v].empty();
      is_seed[v] = uint8_t(!has_parent || !has_child);
    }
    for (uintlen_t v = 0; v < n_e; ++v)
      (void)gr2.query(ids2[v], basic_dependency_graph_flags_e::bidirectional);
    std::vector<bidir_id_t> first_wave{};
    (void)gr2.run_one(
        [&](auto &&, const previous_states_t<pi_version_v,
                                             states_ns::states_e::max_invalid_v>
                         &sig) noexcept {
          first_wave.push_back(sig.id);
          gr2.defuse(sig.id, gr2.resolved_state_v,
                     basic_dependency_graph_flags_e::bidirectional);
        });
    std::vector<uint8_t> fired(n_e, 0);
    for (auto id : first_wave)
      fired[id.index()] = 1;
    for (uintlen_t v = 0; v < n_e; ++v)
      if (fired[v] != is_seed[v])
        fail("bidir-seed-set", seed);
    g_checks++;
  }
}
// (f) the event driven graph : every passively triggered id makes one
// event , every event ignites , joins and defuses exactly once , and
// the completing events converge the graph
{
  const uintlen_t n_f = uintlen_t(2 + g_div.mod(rng(), 8, seed));
  std::vector<std::vector<uintlen_t>> succs_g(n_f);
  for (uintlen_t u = 0; u + 1 < n_f; ++u) {
    const uintlen_t outs = uintlen_t(g_div.mod(rng(), 3, seed));
    for (uintlen_t k = 0; k < outs; ++k)
      succs_g[u].push_back(
          uintlen_t(1 + u + g_div.mod(rng(), n_f - 1 - u, seed)));
  }
  states_ns::stated_dependency_graph_t<pi_version_v, counted_event_t> gr{};
  using bidir_id_t = base_node_id_t<pi_version_v>;
  using bidir_space_t =
      base_state_space_t<pi_version_v, states_ns::states_e::max_invalid_v>;
  std::vector<bidir_id_t> ids(n_f);
  for (uintlen_t v = 0; v < n_f; ++v) {
    const auto trig =
        states_ns::states_e(uint32_t(1 + g_div.mod(rng(), 4, seed)));
    ids[v] = gr.make_node(bidir_space_t{states_ns::states_e::none, trig},
                          bidir_space_t{states_ns::states_e::none, trig});
  }
  for (uintlen_t u = 0; u < n_f; ++u)
    for (uintlen_t v : succs_g[u])
      if (!gr.make_edge(ids[u], ids[v]))
        fail("event-make-edge", seed);
  for (uintlen_t v = 0; v < n_f; ++v)
    (void)gr.query(ids[v], basic_dependency_graph_flags_e::bidirectional);
  counted_event_t::created = counted_event_t::ignites = counted_event_t::joins =
      counted_event_t::defuses = 0;
  const uintlen_t limit = n_f + 5;
  const uintlen_t rest = gr.run_all(limit, uintlen_t(7));
  if (counted_event_t::created != counted_event_t::ignites ||
      counted_event_t::created != counted_event_t::joins ||
      counted_event_t::created != counted_event_t::defuses)
    fail("event-counting-mismatch", seed);
  if (counted_event_t::created < n_f)
    fail("event-not-every-node-fired", seed);
  if (limit - rest > limit)
    fail("event-wave-limit", seed);
  for (uintlen_t v = 0; v < n_f; ++v) {
    if (gr.is_unrecoverable(ids[v]))
      fail("event-unrecoverable", seed);
    if (gr.is_unresolved(ids[v], basic_dependency_graph_flags_e::bidirectional))
      fail("event-not-complete", seed);
    g_checks++;
  }
}
} // namespace fuzz_ns

std::printf("  [s28]\n");
#if MJZ_FUZZ_UBSAN_
std::printf("    ( skipped under ubsan : the lib 's constexpr format\n"
            "      machinery does not compile under gcc 's ubsan )\n");
#else
// 28. the dot printer : the styled and the plain variants print every
//     node declaration and every edge exactly once , and the printed
//     edge multiset round trips back to the graph 's edge multiset .
{
  fuzz_graph_t g = make_fuzz_graph(rng, seed, 1, 10, 3);
  const uintlen_t n = g.n;
  // the styled variant with explicit names
  std::vector<uintlen_t> names(n);
  for (uintlen_t v = 0; v < n; ++v)
    names[v] = v;
  auto parse_dot = [&](const auto &str,
                       std::vector<std::pair<uintlen_t, uintlen_t>> &edges,
                       std::vector<uintlen_t> &nodes) noexcept {
    const char *p = str.data();
    const char *const e = p + str.size();
    while (p < e) {
      // a line of the shape  "A -> B;"  or  "A;"
      const char *semi = p;
      while (semi < e && *semi != ';' && *semi != '\n')
        semi++;
      if (semi >= e)
        break;
      const char *arrow = p;
      while (arrow < semi && !(arrow[0] == ' ' && arrow[1] == '-' &&
                               arrow[2] == '>' && arrow[3] == ' '))
        arrow++;
      auto is_numeric = [](const char *b, const char *be) noexcept {
        bool any = false;
        for (; b < be; ++b) {
          if (*b >= '0' && *b <= '9')
            any = true;
          else if (*b == ' ' || *b == '\t' || *b == '\r')
            continue;
          else
            return false;
        }
        return any;
      };
      auto parse_upto = [](const char *b, const char *be) -> uintlen_t {
        uintlen_t r = 0;
        for (; b < be; ++b)
          if (*b >= '0' && *b <= '9')
            r = r * 10u + uintlen_t(*b - '0');
        return r;
      };
      if (arrow < semi) {
        if (is_numeric(p, arrow) && is_numeric(arrow + 4, semi))
          edges.emplace_back(parse_upto(p, arrow), parse_upto(arrow + 4, semi));
      } else if (semi > p && is_numeric(p, semi)) {
        const uintlen_t v = parse_upto(p, semi);
        if (v < n)
          nodes.push_back(v);
      }
      p = semi + 1;
    }
  };
  {
    auto s = directed_graph_to_dot_styled<pi_version_v>(g.succs_f, names);
    std::vector<std::pair<uintlen_t, uintlen_t>> edges{};
    std::vector<uintlen_t> nodes{};
    parse_dot(s, edges, nodes);
    std::vector<std::pair<uintlen_t, uintlen_t>> want{};
    std::vector<uintlen_t> want_nodes(n);
    for (uintlen_t v = 0; v < n; ++v) {
      want_nodes[v] = v;
      for (uintlen_t c : g.succs[v])
        want.emplace_back(v, c);
    }
    std::ranges::sort(edges);
    std::ranges::sort(want);
    if (edges != want)
      fail("dot-styled-edge-roundtrip", seed);
    std::ranges::sort(nodes);
    if (nodes != want_nodes)
      fail("dot-styled-node-roundtrip", seed);
    g_checks++;
  }
  {
    auto s = directed_graph_to_dot<pi_version_v>(g.succs_f);
    std::vector<std::pair<uintlen_t, uintlen_t>> edges{};
    std::vector<uintlen_t> nodes{};
    parse_dot(s, edges, nodes);
    std::vector<std::pair<uintlen_t, uintlen_t>> want{};
    for (uintlen_t v = 0; v < n; ++v)
      for (uintlen_t c : g.succs[v])
        want.emplace_back(v, c);
    std::ranges::sort(edges);
    std::ranges::sort(want);
    if (edges != want)
      fail("dot-plain-edge-roundtrip", seed);
    g_checks++;
  }
}
#endif // !MJZ_FUZZ_UBSAN_

std::printf("  [s29]\n");
// 29. the disjoint set union : random find / unite sequences against
//     the naive reference partition ( the ranked and the rankless
//     variants ) .
{
  const uintlen_t n = uintlen_t(2 + g_div.mod(rng(), 11, seed));
  const uintlen_t ops = uintlen_t(8 + g_div.mod(rng(), 40, seed));
  std::vector<uintlen_t> ref(n);
  for (uintlen_t v = 0; v < n; ++v)
    ref[v] = v;
  auto ref_find = [&](uintlen_t x) noexcept {
    while (ref[x] != x)
      x = ref[x];
    return x;
  };
  // the ranked variant
  {
    std::vector<uintlen_t> store(2 * n);
    disjoint_set_union_t<pi_version_v, std::span<uintlen_t>> dsu{
        std::span<uintlen_t>(store)};
    dsu.init(n);
    if (dsu.get_range_size() != n || !dsu.has_ranks())
      fail("dsu-init", seed);
    for (uintlen_t k = 0; k < ops; ++k) {
      const uintlen_t a = uintlen_t(g_div.mod(rng(), n, seed));
      const uintlen_t b = uintlen_t(g_div.mod(rng(), n, seed));
      const bool merged_ref = ref_find(a) != ref_find(b);
      if (dsu.find_and_unite_root(a, b) != merged_ref)
        fail("dsu-unite-return", seed);
      if (merged_ref)
        ref[ref_find(b)] = ref_find(a);
      // the partition matches ( the root identity may differ , union by
      // rank picks its own root )
      for (uintlen_t v = 0; v < n; ++v)
        if (dsu.is_united(a, v) != (ref_find(a) == ref_find(v))) {
          fail("dsu-partition", seed);
          break;
        }
      g_checks++;
    }
  }
  // the rankless variant
  for (uintlen_t v = 0; v < n; ++v)
    ref[v] = v;
  {
    std::vector<uintlen_t> store(n);
    disjoint_set_union_t<pi_version_v, std::span<uintlen_t>> dsu{
        std::span<uintlen_t>(store)};
    dsu.init(n);
    if (dsu.has_ranks())
      fail("dsu-rankless-init", seed);
    for (uintlen_t k = 0; k < ops; ++k) {
      const uintlen_t a = uintlen_t(g_div.mod(rng(), n, seed));
      const uintlen_t b = uintlen_t(g_div.mod(rng(), n, seed));
      const bool merged_ref = ref_find(a) != ref_find(b);
      if (dsu.rankless_find_and_unite_root(a, b) != merged_ref)
        fail("dsu-rankless-unite-return", seed);
      if (merged_ref)
        ref[ref_find(b)] = ref_find(a);
      for (uintlen_t v = 0; v < n; ++v)
        if (dsu.is_united(a, v) != (ref_find(a) == ref_find(v))) {
          fail("dsu-rankless-partition", seed);
          break;
        }
      g_checks++;
    }
  }
}

std::printf("  [s30]\n");
// 30. the graph edge ordering kernels : trim_to_directed_graph_edges
//     keeps exactly the comp satisfied edges in row order for the
//     less / greater / a key projection comparator , and
//     organize_graph_edges sorts each row per the comparator with the
//     edge multiset preserved . plus the regalloc compact linear scan :
//     every live range is assigned once , register locations stay under
//     the register count and no two overlapping ranges share a location .
{
  fuzz_graph_t g = make_fuzz_graph(rng, seed, 1, 10, 4);
  const uintlen_t n = g.n;
  const uintlen_t key_mod = uintlen_t(1 + g_div.mod(rng(), 3, seed));
  auto key_comp = [key_mod](uintlen_t a, uintlen_t b) noexcept {
    return (a % key_mod) < (b % key_mod);
  };
  {
    auto trimmed = trim_to_directed_graph_edges<pi_version_v>(
        g.succs_f, std::ranges::less{});
    uintlen_t idx = 0;
    bool ok = true;
    for (uintlen_t v = 0; v < n && ok; ++v) {
      if (trimmed.nodes_index[v] != idx) {
        ok = false;
        break;
      }
      for (uintlen_t c : g.succs[v]) {
        if (!(v < c))
          continue;
        if (idx >= trimmed.edges.size() || trimmed.edges[idx] != c) {
          ok = false;
          break;
        }
        idx++;
      }
    }
    if (!ok || idx != trimmed.edges.size())
      fail("trim-less-keep-set", seed);
    g_checks++;
  }
  {
    auto trimmed = trim_to_directed_graph_edges<pi_version_v>(
        g.succs_f, std::ranges::greater{});
    uintlen_t idx = 0;
    bool ok = true;
    for (uintlen_t v = 0; v < n && ok; ++v) {
      if (trimmed.nodes_index[v] != idx) {
        ok = false;
        break;
      }
      for (uintlen_t c : g.succs[v]) {
        if (!(v > c))
          continue;
        if (idx >= trimmed.edges.size() || trimmed.edges[idx] != c) {
          ok = false;
          break;
        }
        idx++;
      }
    }
    if (!ok || idx != trimmed.edges.size())
      fail("trim-greater-keep-set", seed);
    g_checks++;
  }
  {
    auto trimmed =
        trim_to_directed_graph_edges<pi_version_v>(g.succs_f, key_comp);
    for (uintlen_t v = 0; v < n; ++v) {
      std::vector<uintlen_t> want{};
      for (uintlen_t c : g.succs[v])
        if (key_comp(v, c))
          want.push_back(c);
      const auto row = trimmed.range()[v];
      if (std::ranges::size(row) != want.size()) {
        fail("trim-key-row-size", seed);
        break;
      }
      for (uintlen_t k = 0; k < want.size(); ++k)
        if (row[k] != want[k]) {
          fail("trim-key-row-order", seed);
          break;
        }
      g_checks++;
    }
  }
  {
    auto organized =
        organize_graph_edges<pi_version_v>(g.succs_f, std::ranges::less{});
    for (uintlen_t v = 0; v < n; ++v) {
      std::vector<uintlen_t> want(g.succs[v]);
      std::ranges::sort(want);
      const auto row = organized.range()[v];
      if (std::ranges::size(row) != want.size()) {
        fail("organize-less-row-size", seed);
        break;
      }
      for (uintlen_t k = 0; k < want.size(); ++k)
        if (row[k] != want[k]) {
          fail("organize-less-row-sorted", seed);
          break;
        }
      g_checks++;
    }
  }
  {
    auto organized = organize_graph_edges<pi_version_v>(g.succs_f, key_comp);
    for (uintlen_t v = 0; v < n; ++v) {
      std::vector<uintlen_t> want(g.succs[v]);
      std::ranges::sort(want, key_comp);
      const auto row = organized.range()[v];
      if (std::ranges::size(row) != want.size()) {
        fail("organize-key-row-size", seed);
        break;
      }
      if (!std::ranges::is_sorted(row, key_comp)) {
        fail("organize-key-row-sorted", seed);
        break;
      }
      std::vector<uintlen_t> got(std::ranges::begin(row),
                                 std::ranges::end(row));
      std::ranges::sort(got);
      std::vector<uintlen_t> have(want);
      std::ranges::sort(have);
      if (got != have) {
        fail("organize-key-row-multiset", seed);
        break;
      }
      g_checks++;
    }
  }
  // the regalloc compact linear scan : the assignment is valid
  {
    const uintlen_t rcount = uintlen_t(1 + g_div.mod(rng(), 4, seed));
    const uintlen_t ranges = uintlen_t(1 + g_div.mod(rng(), 8, seed));
    std::vector<std::array<uintlen_t, 3>> live(ranges);
    for (uintlen_t k = 0; k < ranges; ++k) {
      live[k][0] = k; // the source
      const uintlen_t lo = uintlen_t(g_div.mod(rng(), 12, seed));
      const uintlen_t ln = uintlen_t(g_div.mod(rng(), 6, seed));
      live[k][1] = lo;
      live[k][2] = ln;
    }
    std::map<uintlen_t, std::pair<uint8_t, uintlen_t>> assigned{};
    uintlen_t assigned_count = 0;
    auto [used, spilled] = assign_locations_linear_scan_compact<pi_version_v>(
        live, rcount,
        [&](uintlen_t, uintlen_t, uintlen_t source, bool is_reg,
            uintlen_t loc) noexcept {
          assigned[source] = {uint8_t(is_reg ? 1 : 0), loc};
          assigned_count++;
        });
    if (assigned_count != ranges)
      fail("regalloc-compact-count", seed);
    for (uintlen_t i = 0; i < ranges; ++i)
      for (uintlen_t j = i + 1; j < ranges; ++j) {
        const basic_index_range_t<pi_version_v> ri{.i = live[i][1],
                                                   .n = live[i][2]};
        const basic_index_range_t<pi_version_v> rj{.i = live[j][1],
                                                   .n = live[j][2]};
        if (!ri.overlaps(rj) || ri.n == 0 || rj.n == 0)
          continue;
        const auto &ai = assigned[live[i][0]];
        const auto &aj = assigned[live[j][0]];
        if (ai.first == aj.first && ai.second == aj.second)
          fail("regalloc-compact-conflict", seed);
        g_checks++;
      }
    for (uintlen_t k = 0; k < ranges; ++k) {
      const auto &a = assigned[live[k][0]];
      if (a.first && a.second >= rcount)
        fail("regalloc-compact-reg-overflow", seed);
      g_checks++;
    }
    (void)used;
    (void)spilled;
  }

  std::printf("  [s31]\n");
  // 31. the named edges graph : random named pairs against the brute
  //     CSR — the kept edges sort ( src , dest , pair index ) , the vars
  //     renumber sorted unique ( a dropped edge 's endpoints still keep
  //     their empty rows ) , the index queries round trip and the absent
  //     vars answer - 1 .
  {
    const uintlen_t pair_count = uintlen_t(g_div.mod(rng(), 12, seed));
    const uintlen_t var_space = uintlen_t(1 + g_div.mod(rng(), 12, seed));
    std::vector<pair_t<uintlen_t, uintlen_t>> pairs(pair_count);
    std::vector<uint8_t> keep(pair_count);
    for (uintlen_t k = 0; k < pair_count; ++k) {
      pairs[k] = {uintlen_t(g_div.mod(rng(), var_space, seed)),
                  uintlen_t(g_div.mod(rng(), var_space, seed))};
      keep[k] = uint8_t(g_div.mod(rng(), 100, seed) < 70);
    }
    std::map<uintlen_t, std::array<uintlen_t, 5>> edge_map{};
    std::map<uintlen_t, uintlen_t> node_map{};
    graph_from_named_edges_t<pi_version_v> ng(
        pairs,
        [&](uintlen_t, uintlen_t, uintlen_t pair_index) noexcept {
          return !!keep[pair_index];
        },
        [&](uintlen_t pair_index, uintlen_t new_edge_i, uintlen_t src_var,
            uintlen_t src_index, uintlen_t dest_var,
            uintlen_t dest_index) noexcept {
          edge_map[pair_index] = {new_edge_i, src_var, src_index, dest_var,
                                  dest_index};
        },
        [&](uintlen_t var, uintlen_t new_index) noexcept {
          node_map[var] = new_index;
        });
    // the brute : all endpoints renumber sorted unique , the kept rows
    // are ( src , dest , pair index ) ordered .
    std::vector<uintlen_t> want_vars{};
    for (auto &&[src, dest] : pairs) {
      want_vars.push_back(src);
      want_vars.push_back(dest);
    }
    std::ranges::sort(want_vars);
    want_vars.erase(std::unique(want_vars.begin(), want_vars.end()),
                    want_vars.end());
    if (ng.sorted_var_of_index != want_vars)
      fail("named-edges-vars", seed);
    std::vector<tuple_t<uintlen_t, uintlen_t, uintlen_t>> want_pairs{};
    for (uintlen_t k = 0; k < pair_count; ++k)
      if (keep[k])
        want_pairs.push_back(tuple_t<uintlen_t, uintlen_t, uintlen_t>{
            pairs[k].first, pairs[k].second, k});
    std::ranges::sort(want_pairs);
    std::vector<uintlen_t> want_nodes_index{}, want_edges{};
    {
      uintlen_t j = 0;
      uintlen_t edge_ordinal = 0;
      for (auto &&[src, dest, k] : want_pairs) {
        while (j < want_vars.size() && want_vars[j] <= src) {
          if (node_map[want_vars[j]] != j)
            fail("named-edges-node-map", seed);
          want_nodes_index.push_back(want_edges.size());
          j++;
        }
        const uintlen_t dest_id = uintlen_t(
            std::ranges::lower_bound(want_vars, dest) - want_vars.begin());
        const uintlen_t src_id = j - 1;
        const auto found = edge_map.find(uintlen_t(k));
        if (found == edge_map.end() ||
            found->second != std::array<uintlen_t, 5>{edge_ordinal, src, src_id,
                                                      dest, dest_id})
          fail("named-edges-edge-map", seed);
        edge_ordinal++;
        want_edges.push_back(dest_id);
      }
      while (j < want_vars.size()) {
        if (node_map[want_vars[j]] != j)
          fail("named-edges-node-map", seed);
        want_nodes_index.push_back(want_edges.size());
        j++;
      }
    }
    if (ng.graph.nodes_index != want_nodes_index ||
        ng.graph.edges != want_edges)
      fail("named-edges-csr", seed);
    // the queries : present vars round trip , absent vars answer - 1 .
    for (uintlen_t var = 0; var < var_space + 3; ++var) {
      const bool present =
          !want_vars.empty() && std::ranges::binary_search(want_vars, var);
      const uintlen_t idx = ng.get_index_of(var);
      const uintlen_t checked = ng.checked_get_index_of(var);
      const uintlen_t lower = uintlen_t(
          std::ranges::lower_bound(want_vars, var) - want_vars.begin());
      if (idx != lower)
        fail("named-edges-lower-bound", seed);
      if (present) {
        if (checked != idx || idx == uintlen_t(-1) || ng.get_var_of(idx) != var)
          fail("named-edges-roundtrip", seed);
      } else if (checked != uintlen_t(-1)) {
        fail("named-edges-absent", seed);
      }
      g_checks++;
    }
    // the degenerate : zero pairs answer an empty graph .
    {
      std::vector<pair_t<uintlen_t, uintlen_t>> no_pairs{};
      graph_from_named_edges_t<pi_version_v> empty_g(
          no_pairs,
          [](uintlen_t, uintlen_t, uintlen_t) noexcept { return true; },
          [](uintlen_t, uintlen_t, uintlen_t, uintlen_t, uintlen_t,
             uintlen_t) noexcept {},
          [](uintlen_t, uintlen_t) noexcept {});
      if (!(empty_g.graph.nodes_index.empty() && empty_g.graph.edges.empty() &&
            empty_g.sorted_var_of_index.empty()))
        fail("named-edges-empty", seed);
      if (empty_g.checked_get_index_of(0) != uintlen_t(-1))
        fail("named-edges-empty-absent", seed);
      g_checks++;
    }
  }

  std::printf("  [s32]\n");
  // 32. the csr transform + bijective round : the inverse of a partial
  //     remap ( the - 1 holes are the unmapped ids ) , the index vector
  //     of a non vector range , the transformer ordering graph face ,
  //     and the transform remap with a dropped node .
  {
    fuzz_graph_t g = make_fuzz_graph(rng, seed, 2, 9, 3);
    const uintlen_t n = g.n;
    std::vector<uintlen_t> map(n);
    for (uintlen_t v = 0; v < n; ++v)
      map[v] = v;
    const uintlen_t dropped = uintlen_t(g_div.mod(rng(), n, seed));
    map[dropped] = uintlen_t(-1);
    // the inverse of the partial map : the - 1 entries are skipped (
    // the dropped id keeps its unmapped hole ) .
    auto inv = range_bijective_inv<pi_version_v>(map);
    if (inv.size() != n)
      fail("bijective-inv-size", seed);
    for (uintlen_t v = 0; v < n; ++v)
      if (v != dropped && inv[v] != v)
        fail("bijective-inv-passthrough", seed);
    g_checks++;
    // the inv_transform_edge_only of a partial inverse .
    {
      std::vector<uintlen_t> partial_inv(n, uintlen_t(-1));
      uintlen_t kept = 0;
      for (uintlen_t v = 0; v < n; ++v)
        if (v != dropped)
          partial_inv[v] = kept++;
      auto tf = g.succs_f.inv_transform_edge_only(partial_inv);
      if (tf.node_count() != n)
        fail("inv-transform-node-count", seed);
      g_checks++;
    }
    // the index vector over a non - vector range ( the iota view walks
    // the reserve + push branch of the view vector helper ) .
    {
      const auto iv = make_index_vector_range<pi_version_v>(n);
      if (iv.size() != n)
        fail("index-vector-size", seed);
      for (uintlen_t v = 0; v < n; ++v)
        if (iv[v] != v)
          fail("index-vector-values", seed);
      g_checks++;
    }
    // the view vector over a sentinel - typed range : a counted
    // iterator + the default sentinel is sized + random access but NOT
    // common — the vector ( begin , end ) ctor refuses the sentinel pair
    // , the reserve + push branch of the view vector helper runs ( its
    // only exercise ) .
    {
      auto ci = std::counted_iterator(
          std::ranges::begin(std::views::iota(uintlen_t{})), std::ptrdiff_t(n));
      auto sub = std::ranges::subrange(ci, std::default_sentinel);
      const auto vec = make_view_vector_range<pi_version_v>(sub);
      if (vec.size() != n)
        fail("counted-vector-size", seed);
      for (uintlen_t v = 0; v < n; ++v)
        if (vec[v] != v)
          fail("counted-vector-values", seed);
      g_checks++;
    }
    // the transformer ordering graph : the organize + relabel face ( the
    // comparator lambda is its only exercise ) .
    {
      const auto key = [&](uintlen_t v) noexcept { return (v * 7 + 3) % n; };
      auto [order, forest] =
          optimize_transformer_ordering_graph<pi_version_v>(g.succs_f, key);
      if (order.size() != n || forest.node_count() != n ||
          forest.edge_count() != g.succs_f.edge_count())
        fail("transformer-ordering-shape", seed);
      std::vector<uint8_t> seen(n, 0);
      for (uintlen_t v : order) {
        if (v >= n || seen[v])
          fail("transformer-ordering-perm", seed);
        seen[v] = 1;
      }
      g_checks++;
    }
    // transform_remap with a dropped node : the edge mapping callback
    // and the - 1 skip ride together .
    {
      std::vector<uintlen_t> old_to_new(n, uintlen_t(-1));
      uintlen_t new_count = 0;
      for (uintlen_t v = 0; v < n; ++v)
        if (v != dropped)
          old_to_new[v] = new_count++;
      uintlen_t map_calls = 0;
      auto [tf, new_to_old] = g.succs_f.transform_remap(
          old_to_new, [&](uintlen_t, uintlen_t, uintlen_t, uintlen_t, uintlen_t,
                          uintlen_t) noexcept { map_calls++; });
      if (tf.node_count() != new_count)
        fail("transform-remap-node-count", seed);
      if (new_to_old.size() != new_count)
        fail("transform-remap-inv-size", seed);
      g_checks++;
    }
  }

  std::printf("  [s33]\n");
  // 33. the dijkstra early exit round : the events kernel stopped at the
  //     k - th event — every event kind shares the counter , the stopped
  //     run must count exactly k events and keep the entry at zero .
  {
    fuzz_graph_t g = make_fuzz_graph(rng, seed, 2, 10, 4);
    const uintlen_t n = g.n;
    const uintlen_t entry = g.entries[0];
    const uintlen_t ec = g.succs_f.edge_count();
    std::vector<uint64_t> w(ec);
    for (uintlen_t se = 0; se < ec; ++se)
      w[se] = 1 + g_div.mod(rng(), 40, seed);
    const uint64_t inf = distance_inf<pi_version_v, uint64_t>();
    // the full stream first : every event kind appends its kind tag .
    uintlen_t full_count = 0;
    {
      std::vector<uint64_t> buf(ec + n, inf);
      auto ev = [&](auto &&...) noexcept {
        full_count++;
        return false;
      };
      calculate_shortest_positive_path_entry_edge_distance_events<pi_version_v>(
          std::span<uint64_t>(buf), entry, g.succs_f,
          [&](uintlen_t se, uintlen_t, uintlen_t) noexcept { return w[se]; },
          ev, ev, ev, ev, ev, ev);
    }
    if (full_count == 0)
      fail("dijkstra-early-exit-no-stream", seed);
    // the early exits : stop at the k - th event , k spread over the
    // stream ( the exit fires from every event kind the stream reaches ) .
    for (uintlen_t k = 1; k <= full_count; k += 1 + full_count / 6) {
      std::vector<uint64_t> buf2(ec + n, inf);
      uintlen_t count = 0;
      auto ev = [&](auto &&...) noexcept { return ++count == k; };
      // the node exit event carries the early exit flag and must echo
      // it back ( the contract ) — an exit at an inner event fires the
      // node exit once more with the flag set , the echo breaks the walk .
      auto ev_exit = [&](uintlen_t, bool was_early) noexcept {
        ++count;
        return was_early || count == k;
      };
      calculate_shortest_positive_path_entry_edge_distance_events<pi_version_v>(
          std::span<uint64_t>(buf2), entry, g.succs_f,
          [&](uintlen_t se, uintlen_t, uintlen_t) noexcept { return w[se]; },
          ev, ev_exit, ev, ev, ev, ev);
      // the stopped stream : at most one extra event ( the exit carrying
      // node exit ) , and the early exits really stop early .
      if (count < k || count > k + 1)
        fail("dijkstra-early-exit-count", seed);
      if (k * 2 < full_count && count > 1 + full_count / 2)
        fail("dijkstra-early-exit-not-early", seed);
      if (count < full_count && buf2[entry] != 0)
        fail("dijkstra-early-exit-entry", seed);
      g_checks++;
    }
  }

  std::printf("  [s34]\n");
  // 34. the scc sequence events round : the null - scc events ( a partial
  //     scc forest leaves member nodes uncovered ) and the early exit
  //     from every event kind ( the stream stops exactly at the k - th
  //     event ) .
  {
    fuzz_graph_t g = make_fuzz_graph(rng, seed, 2, 9, 3);
    auto full_scc =
        calculate_strongly_connected_components<pi_version_v>(g.succs_f);
    const uintlen_t scc_count = full_scc.node_count();
    const uintlen_t drop = uintlen_t(g_div.mod(rng(), scc_count + 1, seed));
    const uintlen_t kept_scc = scc_count - drop;
    std::vector<std::vector<uintlen_t>> rows(kept_scc);
    uintlen_t null_nodes = 0;
    {
      const auto comps = full_scc.range();
      for (uintlen_t s = 0; s < kept_scc; ++s)
        rows[s].assign(comps[s].begin(), comps[s].end());
      for (uintlen_t s = kept_scc; s < scc_count; ++s)
        null_nodes += uintlen_t(comps[s].size());
    }
    auto partial = make_basic_forest<pi_version_v>(rows);
    uintlen_t null_node_events = 0, null_edge_events = 0;
    uintlen_t total_events = 0;
    calculate_graph_sequenced_components_events<pi_version_v>(
        partial, g.succs_f,
        [&](uintlen_t, std::span<const intlen_t>, bool) noexcept {
          total_events++;
          return false;
        },
        [&](uintlen_t, std::span<const intlen_t>) noexcept {
          total_events++;
          return false;
        },
        [&](uintlen_t, uintlen_t) noexcept {
          total_events++;
          return false;
        },
        [&](uintlen_t, uintlen_t, bool, bool) noexcept {
          total_events++;
          return false;
        },
        [&](uintlen_t, uintlen_t) noexcept {
          total_events++;
          return false;
        },
        [&](uintlen_t) noexcept {
          total_events++;
          return false;
        },
        [&](uintlen_t, bool) noexcept {
          total_events++;
          return false;
        },
        [&](uintlen_t, uintlen_t, uintlen_t, uintlen_t, uintlen_t,
            uintlen_t) noexcept {
          total_events++;
          return false;
        },
        [&](uintlen_t, uintlen_t, uintlen_t, uintlen_t) noexcept {
          total_events++;
          return false;
        },
        [&](uintlen_t, uintlen_t, uintlen_t, uintlen_t) noexcept {
          null_edge_events++;
          total_events++;
          return false;
        },
        [&](uintlen_t, uintlen_t, uintlen_t, uintlen_t, uintlen_t,
            uintlen_t) noexcept {
          total_events++;
          return false;
        },
        [&](uintlen_t, uintlen_t, uintlen_t, uintlen_t) noexcept {
          total_events++;
          return false;
        },
        [&](uintlen_t, uintlen_t, uintlen_t, uintlen_t) noexcept {
          null_edge_events++;
          total_events++;
          return false;
        },
        [&](uintlen_t) noexcept {
          null_node_events++;
          total_events++;
          return false;
        },
        [&](uintlen_t, uintlen_t) noexcept {
          total_events++;
          return false;
        },
        [&](uintlen_t, uintlen_t, bool) noexcept {
          total_events++;
          return false;
        });
    if (null_node_events != null_nodes)
      fail("sequence-null-node-count", seed);
    {
      // the null edge events : every edge of a null - src node ( the
      // first walk ) plus every kept - src edge into a null dst ( the
      // wave walk ) .
      std::vector<uint8_t> is_null(g.n, 0);
      for (uintlen_t s = kept_scc; s < scc_count; ++s)
        for (uintlen_t node : full_scc.range()[s])
          is_null[node] = 1;
      // a kept - src edge into a null dst fires TWICE : the found family
      // in the discovery walk and the remove family in the wave walk .
      // the null - src nodes ' own edges are never iterated at all .
      uintlen_t kept_to_null = 0;
      for (uintlen_t v = 0; v < g.n; ++v) {
        if (is_null[v])
          continue;
        for (uintlen_t dst : g.succs[v])
          if (is_null[dst])
            kept_to_null++;
      }
      if (null_edge_events != 2 * kept_to_null)
        fail("sequence-null-edge-count", seed);
    }
    g_checks++;
    // the early exit : stop at the k - th event , the total must freeze
    // at k ( every event kind shares the counter ) .
    for (uint32_t k = 1; uint32_t(k) < total_events && k < 9;
         k += 1 + total_events / 16) {
      uint32_t count = 0;
      auto ev = [&](auto &&...) noexcept -> bool { return ++count == k; };
      // the wave exit event 's return is informational — the kernel
      // ignores it ( the walk exits through the other fifteen ) .
      auto ev_info = [&](auto &&...) noexcept -> bool {
        count++;
        return false;
      };
      // the three flag carrying events ( the wave node exit , the scc
      // exit and the discovery node exit ) echo the flag back — the
      // contract the kernel re reads after every inner break .
      auto ev_node_exit = [&](uintlen_t, uintlen_t, bool was_early,
                              bool) noexcept -> bool {
        count++;
        return was_early || count == k;
      };
      auto ev_scc_exit = [&](uintlen_t, bool was_early) noexcept -> bool {
        count++;
        return was_early || count == k;
      };
      auto ev_disc_exit = [&](uintlen_t, uintlen_t,
                              bool was_early) noexcept -> bool {
        count++;
        return was_early || count == k;
      };
      calculate_graph_sequenced_components_events<pi_version_v>(
          partial, g.succs_f, ev_info, ev, ev, ev_node_exit, ev, ev,
          ev_scc_exit, ev, ev, ev, ev, ev, ev, ev, ev, ev_disc_exit);
      // the implemented contract : an exit inside the wave phase stops
      // the walk within the two enclosing echo events , but an exit in
      // the discovery phase is re read by the in - degree loop ( it has
      // no incoming flag guard ) — the wave phase still fires its
      // events over the partial discovery . the bounds encode that :
      // never fewer than k , never more than the full stream .
      if (uint32_t(count) < k || count > total_events)
        fail("sequence-early-exit-count", seed);
      g_checks++;
    }
  }

  std::printf("  [s35]\n");
  // 35. the deps family error faces : the directed node states ( the
  //     make_dependency contract paths ) , the directed graph 's self /
  //     out - of - bounds / reserved edges , the uni graph 's complete
  //     nodes and out - of - bounds guards , and the unsafe graph 's
  //     yield defuse .
  {
    using dst_e = fuzz_dst_e;
    using dstate_t = directed_state_space_t<pi_version_v, dst_e::max_invalid_v>;
    using bstate_t = dstate_t::base;
    // the make_dependency paths over crafted ( current , trigger ) .
    {
      dstate_t me{};
      bstate_t fresh{dst_e::max_invalid_v, dst_e::s0};
      if (me.make_dependency(fresh))
        fail("deps-fresh-unrecoverable", seed);
      dstate_t me2{};
      bstate_t done{dst_e::max_invalid_v, dst_e::max_invalid_v};
      if (!me2.make_dependency(done))
        fail("deps-fresh-complete", seed);
      dstate_t me3{};
      me3.current = dst_e::s2;
      bstate_t late{dst_e::s1, dst_e::s1};
      if (me3.make_dependency(late))
        fail("deps-premature-current", seed);
      dstate_t me4{};
      bstate_t ahead{dst_e::s1, dst_e::s1};
      if (!me4.make_dependency(ahead))
        fail("deps-fall-through", seed);
      g_checks++;
    }
    // the directed graph : the self edge , the out - of - bounds edges ,
    // the reserved ( extra later ) edge and the plain edge .
    {
      signal_dependency_graph_t<pi_version_v, dst_e::max_invalid_v> dg{};
      std::vector<base_node_id_t<pi_version_v>> ids(4);
      // the waiting state ( current < trigger ) : the node temp defuse
      // refuses a triggered fresh ( the make node contract ) .
      dg.make_nodes(std::span(ids), bstate_t{dst_e::s0, dst_e::s1},
                    bstate_t{dst_e::s0, dst_e::s1});
      if (dg.make_edge(ids[1], ids[1]))
        fail("deps-self-edge", seed);
      if (dg.make_edge(ids[0], base_node_id_t<pi_version_v>(99)))
        fail("deps-oob-child", seed);
      if (dg.make_edge(base_node_id_t<pi_version_v>(99), ids[0]))
        fail("deps-oob-parent", seed);
      if (!dg.make_edges(ids[0], std::span<const base_node_id_t<pi_version_v>>(
                                     &ids[1], 2)))
        fail("deps-reserved-edge", seed);
      if (!dg.make_edge(ids[0], ids[2]))
        fail("deps-plain-edge", seed);
      g_checks++;
    }
    // the uni graph : the complete node ( the sentinel temp ) , the out
    // - of - bounds guards and the incomplete mode defuse .
    {
      signal_uni_dependency_graph_t<pi_version_v> ug{};
      std::vector<base_node_id_t<pi_version_v>> ids(4);
      ug.make_nodes(std::span(ids));
      const auto done = ug.make_node(true);
      if (!ug.is_complete(done))
        fail("uni-complete-node", seed);
      const base_node_id_t<pi_version_v> bad(99);
      if (ug.query(bad))
        fail("uni-oob-query", seed);
      if (ug.defuse(bad))
        fail("uni-oob-defuse", seed);
      if (!ug.is_unrecoverable(bad))
        fail("uni-oob-unrecoverable", seed);
      if (ug.is_complete(bad))
        fail("uni-oob-complete", seed);
      ug.make_edge(ids[0], ids[1]);
      (void)ug.query(ids[0]);
      (void)ug.query(ids[1]);
      (void)ug.query(ids[2]);
      // the incomplete mode defuse fires inside the wave : the machinery
      // makes the node passive before the callback , the as_complete =
      // false defuse rides the early return .
      bool incomplete_defuse_ok = false;
      ug.run_all(1, [&](auto &&gg, auto id) noexcept {
        incomplete_defuse_ok |= bool(gg.defuse(id, false, false, true));
      });
      if (!incomplete_defuse_ok)
        fail("uni-defuse-incomplete-mode", seed);
      g_checks++;
    }
    // the unsafe graph : the yield defuse ( as_complete = false ) rides
    // the reversed base 's early return — the seed makes the nodes
    // passive , the wave callback yields one instead of freeing it ( the
    // contract : only passive nodes defuse ) .
    {
      signal_unsafe_uni_dependency_graph_t<pi_version_v> xg{};
      std::vector<base_node_id_t<pi_version_v>> ids(3);
      xg.make_nodes(std::span(ids));
      xg.make_edge(ids[0], ids[1]);
      xg.seed_all_nodes();
      xg.run_all(1, [&](auto &&gg, auto id) noexcept {
        gg.defuse_and_yeild(id); // the ! as_complete branch
      });
      g_checks++;
    }
  }

  std::printf("  [s36]\n");
  // 36. the degenerate + little things round : the zero count answers ,
  //     the zero sized loop headers , the unreachable loop preds , the
  //     out degree mask cap , the trivial phi chain and cycle , the
  //     merge self loop + veto , and the duplicate visit order .
  {
    // the empty graph faces : dominators , the dataflow engine , the
    // linear scan , the orderings .
    {
      std::vector<uintlen_t> dom_ret{};
      treversal_result_t<pi_version_v> empty{};
      empty.nodes_index = {0};
      empty.nodes_index.clear();
      calculate_dominators_from_entry<pi_version_v>(dom_ret, 0, empty, empty);
      if (!dom_ret.empty())
        fail("dom-zero-nodes", seed);
      run_monotone_block_dataflow<pi_version_v>(
          empty, empty, false, [](uintlen_t) noexcept { return false; });
      auto scan = assign_locations_linear_scan_compact<pi_version_v>(
          std::vector<std::array<uintlen_t, 3>>{}, 2,
          [](uintlen_t, uintlen_t, uintlen_t, bool, uintlen_t) noexcept {});
      if (scan.first || scan.second)
        fail("scan-zero-ranges", seed);
      auto greedy = assign_locations_greedy_coloring<pi_version_v>(
          std::vector<std::array<uintlen_t, 3>>{}, 2,
          [](uintlen_t, uintlen_t, uintlen_t, bool, uintlen_t) noexcept {});
      if (greedy.first || greedy.second)
        fail("greedy-zero-ranges", seed);
      auto o =
          optimize_maximum_cardinality_search_ordering<pi_version_v>(empty);
      if (!o.empty())
        fail("mcs-zero-nodes", seed);
      // the isolated + self loop shapes : the complement skips and the
      // empty priority walk ( the MCS edge cases ) .
      {
        std::vector<std::vector<uintlen_t>> iso(4);
        const auto oi =
            optimize_maximum_cardinality_search_ordering<pi_version_v>(
                make_basic_forest<pi_version_v>(iso));
        if (oi.size() != 4)
          fail("mcs-isolated-size", seed);
        iso[2].push_back(2); // the self loop
        const auto os =
            optimize_maximum_cardinality_search_ordering<pi_version_v>(
                make_basic_forest<pi_version_v>(iso));
        if (os.size() != 4)
          fail("mcs-self-loop-size", seed);
        const auto ob = optimize_maximum_bucket_ordering<pi_version_v>(
            make_basic_forest<pi_version_v>(iso),
            std::views::iota(uintlen_t(), uintlen_t(4)),
            [&](uintlen_t v) noexcept { return v % 3; }, 3);
        if (ob.size() != 4)
          fail("bucket-self-loop-size", seed);
      }
      auto b = optimize_maximum_bucket_ordering<pi_version_v>(
          empty, std::views::iota(uintlen_t(), uintlen_t()),
          [](uintlen_t) noexcept { return uintlen_t(0); }, 4);
      // the zero answer is the padded layout : 1 + bucket_max cells .
      if (b.size() != uintlen_t(1) + 4)
        fail("bucket-zero-nodes", seed);
      g_checks++;
    }
    // the zero sized loop headers : the flag grows an empty row for
    // every non header node , so the row count is exactly the node
    // count with it and the plain header count without it .
    {
      fuzz_graph_t g = make_fuzz_graph(rng, seed, 2, 8, 3);
      auto dom =
          calculate_dominators_from_entries<pi_version_v>(g.entries, g.succs_f);
      auto forest = make_dominator_forest_given_dominators<pi_version_v>(dom);
      auto [db, de] = calculate_dominance_intervals_given_dominators_and_forest<
          pi_version_v>(forest, dom);
      auto loops0 =
          calculate_natural_loops_with_header_given_dominance_intervals<
              pi_version_v>(db, de, g.preds_f, false);
      auto loops1 =
          calculate_natural_loops_with_header_given_dominance_intervals<
              pi_version_v>(db, de, g.preds_f, true);
      if (loops1.nodes_index.size() != g.n || loops0.nodes_index.size() > g.n)
        fail("loops-zero-headers-count", seed);
      g_checks++;
    }
    // the unreachable loop pred : an unreachable block pointing into a
    // reachable header — the dominance guard answers false , the pred
    // never joins the loop .
    {
      std::vector<std::vector<uintlen_t>> succs{{1}, {2}, {1}, {1}};
      auto sf = make_basic_forest<pi_version_v>(succs);
      auto pf = sf.make_inv(4);
      auto dom = calculate_dominators_from_entries<pi_version_v>(
          std::vector<uintlen_t>{0}, sf);
      auto forest = make_dominator_forest_given_dominators<pi_version_v>(dom);
      auto [db, de] = calculate_dominance_intervals_given_dominators_and_forest<
          pi_version_v>(forest, dom);
      auto loops =
          calculate_natural_loops_with_header_given_dominance_intervals<
              pi_version_v>(db, de, pf, true);
      bool found = false;
      for (auto row : loops.range()) {
        if (row.empty() || row[0] != 1)
          continue;
        found = true;
        for (uintlen_t m = 1; m < row.size(); ++m)
          if (row[m] != 2 && row[m] != 1)
            fail("loops-unreachable-pred-members", seed);
      }
      if (!found)
        fail("loops-unreachable-pred-header", seed);
      g_checks++;
    }
    // the out degree mask cap : 64 + successors keep the mask whole .
    {
      const uintlen_t wide = 70;
      std::vector<std::vector<uintlen_t>> star(wide);
      for (uintlen_t v = 1; v < wide; ++v)
        star[0].push_back(v);
      auto sf = make_basic_forest<pi_version_v>(star);
      if (out_degree_mask_truncated_<pi_version_v>(sf, 0, uintlen_t(-1)) !=
          uintlen_t(-1))
        fail("mask-cap-wide", seed);
      if (out_degree_mask_truncated_<pi_version_v>(sf, 1, uintlen_t(-1)) != 0)
        fail("mask-cap-narrow", seed);
      g_checks++;
    }
    // the trivial phi chain and the cycle : the walker extends through
    // the chain and breaks on the cycle .
    {
      std::vector<std::vector<uintlen_t>> preds{{}, {0}};
      std::vector<std::vector<uintlen_t>> phis{{}, {0, 1}};
      auto pf = make_basic_forest<pi_version_v>(preds);
      auto phf = make_basic_forest<pi_version_v>(phis);
      const uintlen_t source_count = 1;
      std::vector<uintlen_t> chain_calls{}, cycle_calls{};
      eliminate_trivial_phis<pi_version_v>(
          pf, phf, source_count,
          [&](uintlen_t phi, uintlen_t) noexcept {
            return phi == 0 ? source_count - 1 : source_count + 0;
          },
          [&](uintlen_t, uintlen_t, uintlen_t, uintlen_t repl) noexcept {
            chain_calls.push_back(repl);
          });
      eliminate_trivial_phis<pi_version_v>(
          pf, phf, source_count,
          [&](uintlen_t phi, uintlen_t) noexcept {
            return source_count + (phi == 0 ? 1 : 0);
          },
          [&](uintlen_t, uintlen_t, uintlen_t, uintlen_t repl) noexcept {
            cycle_calls.push_back(repl);
          });
      for (uintlen_t repl : chain_calls)
        if (repl != source_count - 1)
          fail("trivial-phi-chain", seed);
      for (uintlen_t repl : cycle_calls)
        if (repl != uintlen_t(-1))
          fail("trivial-phi-cycle", seed);
      g_checks++;
    }
    // the merge self loop + the merge veto .
    {{// node 1 ( not the entry ) has exactly one pred : itself ( the
      // self loop ) — the walk ' s parent == child skip fires , no
      // merge happens .
      treversal_result_t<pi_version_v> m{};
    m.nodes_index = {0, 0}; // node 0 empty , node 1 ' s row [ 0 , 1 )
    m.edges = {1};
    uintlen_t merge_count = 0;
    auto merged = merge_straight_line_blocks<pi_version_v>(
        m, std::vector<uintlen_t>{0},
        [](uintlen_t, uintlen_t) noexcept { return true; },
        [&](uintlen_t, uintlen_t) noexcept { merge_count++; },
        [](uintlen_t, uintlen_t) noexcept {});
    if (merge_count != 0 || merged.node_count() != 2)
      fail("merge-self-loop", seed);
    g_checks++;
  }
  {
    treversal_result_t<pi_version_v> m{};
    m.nodes_index = {0, 1, 2};
    m.edges = {1, 2};
    uintlen_t merge_count = 0;
    auto merged = merge_straight_line_blocks<pi_version_v>(
        m, std::vector<uintlen_t>{0},
        [](uintlen_t, uintlen_t) noexcept { return false; },
        [&](uintlen_t, uintlen_t) noexcept { merge_count++; },
        [](uintlen_t, uintlen_t) noexcept {});
    if (merge_count != 0 || merged.node_count() != 3)
      fail("merge-veto", seed);
    g_checks++;
  }
}
// the hand-crafted intervals : the natural loop guard answers false
// for a zero interval entry ( the client 's own arrays may carry
// unnumbered nodes — the zero - init contract ) .
{
  fuzz_graph_t g = make_fuzz_graph(rng, seed, 2, 8, 3);
  std::vector<uintlen_t> zb(g.n, 0), ze(g.n, 0);
  for (uintlen_t v = 0; v < g.n; ++v) {
    zb[v] = v + 1;
    ze[v] = g.n;
  }
  if (g.n > 2)
    zb[2] = 0; // the unnumbered entry
  auto loops = calculate_natural_loops_with_header_given_dominance_intervals<
      pi_version_v>(zb, ze, g.preds_f, false);
  for (auto row : loops.range())
    for (uintlen_t m = 1; m < row.size(); ++m)
      if (row[m] == 2 && g.n > 2)
        fail("loops-zero-interval-joins", seed);
  g_checks++;
}
// the duplicate visit order : the dominance interval walk skips the
// second visit of an already numbered tree node .
{
  fuzz_graph_t g = make_fuzz_graph(rng, seed, 2, 8, 3);
  auto dom =
      calculate_dominators_from_entries<pi_version_v>(g.entries, g.succs_f);
  auto forest = make_dominator_forest_given_dominators<pi_version_v>(dom);
  std::vector<uintlen_t> visit{};
  for (uintlen_t v = 0; v < g.n; ++v)
    if (dom[v] == v || dom[v] == uintlen_t(-1))
      visit.push_back(v);
  if (!visit.empty())
    visit.push_back(visit.front()); // the duplicate
  std::vector<uintlen_t> b(g.n, 0), e(g.n, 0);
  calculate_dominance_intervals_given_dominators_and_forest<pi_version_v>(
      b, e, forest, dom, visit);
  for (uintlen_t v = 0; v < g.n; ++v)
    if (dom[v] == v && (b[v] == 0 || e[v] == 0))
      fail("intervals-duplicate-visit", seed);
  g_checks++;
}
} // namespace graph_fuzz_detail_ns

std::printf("  [s37]\n");
// 37. the deps family completion round : the directed graph 's crafted
//     state edges ( the premature completion through the graph , the
//     out - of - bounds faces , the unrecoverable defuse ) , the uni
//     graph 's unrecoverable defuse + edge guards , and the connection
//     allocator 's explicit capacity round ( the stored - capacity pop
//     and the list growth ) .
{
  using dst_e = fuzz_dst_e;
  using dstate_t = directed_state_space_t<pi_version_v, dst_e::max_invalid_v>;
  using bstate_t = dstate_t::base;
  using id_t = base_node_id_t<pi_version_v>;
  // the directed graph : per - node crafted states .
  {
    signal_dependency_graph_t<pi_version_v, dst_e::max_invalid_v> dg{};
    // a ( waiting ) , b ( ahead ) : the premature edge a -> b is
    // refused through the graph face ( the impl2 false propagation ) .
    const id_t a = dg.make_node(bstate_t{dst_e::s0, dst_e::s1},
                                bstate_t{dst_e::s0, dst_e::s1});
    const id_t b = dg.make_node(bstate_t{dst_e::s2, dst_e::s2},
                                bstate_t{dst_e::s2, dst_e::s2});
    if (dg.make_edge(a, b))
      fail("deps-graph-premature-edge", seed);
    // the batch with a bad child mid - way is refused whole .
    const id_t c[2] = {b, id_t(99)};
    if (dg.make_edges(a, std::span<const id_t>(c, 2)))
      fail("deps-graph-batch-oob", seed);
    // the out - of - bounds faces : query , defuse , is_unrecoverable ,
    // is_failed and the batch parent all answer the contract .
    const id_t bad(99);
    if (dg.query(bad, basic_dependency_graph_flags_e::forward))
      fail("deps-query-oob", seed);
    if (dg.defuse(bad, bstate_t{}, basic_dependency_graph_flags_e::forward))
      fail("deps-defuse-oob", seed);
    if (!dg.is_unrecoverable(bad))
      fail("deps-unrecoverable-oob", seed);
    if (!dg.is_failed(bad))
      fail("deps-failed-oob", seed);
    {
      // the batch with an out - of - bounds PARENT is refused whole .
      const id_t ok[1] = {b};
      if (dg.make_edges(bad, std::span<const id_t>(ok, 1)))
        fail("deps-batch-oob-parent", seed);
    }
    // the failed / unresolved faces on the tainted node : the impl
    // bodies walk both directions of the node state .
    if (!dg.is_failed(b))
      fail("deps-tainted-failed", seed);
    (void)dg.is_unresolved(b);
    // the defuse of the tainted node : the resolution impl sees the
    // unrecoverable node state , the poisoned fresh state , both
    // directions of the face .
    if (dg.defuse(b, bstate_t{dst_e::max_invalid_v, dst_e::s0},
                  basic_dependency_graph_flags_e::forward))
      fail("deps-tainted-defuse", seed);
    (void)dg.defuse(a, bstate_t{dst_e::max_invalid_v, dst_e::s0},
                    basic_dependency_graph_flags_e::forward);
    g_checks++;
  }
  // the uni graph : the unrecoverable defuse + the edge guards .
  {
    signal_uni_dependency_graph_t<pi_version_v> ug{};
    std::vector<id_t> ids(3);
    ug.make_nodes(std::span(ids));
    const id_t bad(99);
    if (ug.make_edge(ids[0], bad) || ug.make_edge(bad, ids[0]))
      fail("uni-edge-oob", seed);
    // the premature completion : the incomplete dep into the completed
    // dependant taints it unrecoverable ( the probe ' s dyn case 3 ) .
    (void)ug.query(ids[0]);
    (void)ug.query(ids[1]);
    ug.run_all(9, [&](auto &&gg, auto id) noexcept {
      (void)gg.defuse(id, true, false, true);
    });
    const id_t fresh = ug.make_node();
    if (ug.make_edge(fresh, ids[0]))
      fail("uni-premature", seed);
    if (!ug.is_unrecoverable(ids[0]))
      fail("uni-premature-taint", seed);
    // the defuse of an unrecoverable node is refused .
    if (ug.defuse(ids[0], true, false, true))
      fail("uni-unrecoverable-defuse", seed);
    g_checks++;
  }
  // the connection allocator ' s explicit capacity round : the white
  // box drive — the explicit - field slots answer negative indices ,
  // the deallocation recycles them ( the stored - capacity pop ) and
  // the list growth fires the reserve path .
  {
    base_edge_connections_list_t<pi_version_v> list{};
    std::vector<intlen_t> slots{};
    std::vector<uintlen_t> caps{};
    // allocate explicit - capacity slots ( the capacity is an in / out
    // argument — the non power of two sizes store their field ) .
    for (uintlen_t round = 0; round < 4; round++) {
      uintlen_t capacity = uintlen_t(3 + round);
      const intlen_t index = list.allocate_connections(capacity, false);
      if (index >= 0)
        fail("bdeps-explicit-cap-negative-index", seed);
      // the field cell sits inside the list ( the explicit capacity
      // query reads it ) .
      if (uintlen_t(~index) >= list.connections_list.size())
        fail("bdeps-explicit-cap-field-inbounds", seed);
      base_edges_ids_t<pi_version_v> ids{};
      ids.m_connections_begin_index = ~index;
      ids.m_connections_length = intlen_t(capacity);
      const uintlen_t got_cap = ids.get_capacity(list.connections_list);
      if (got_cap + 1 < capacity) // the field carries cap or cap - 1
        fail("bdeps-get-capacity-field", seed);
      slots.push_back(index);
      caps.push_back(capacity);
      g_checks++;
    }
    // the deallocation : the slots with their capacities go to the
    // free list ( the push side of the recycle ) .
    for (uintlen_t round = 0; round < 4; round++)
      list.deallocate_connections(slots[round], caps[round] + 1);
    // the growth : the reserve walks the list growth path .
    list.reserve_edge_list(64);
    // the recycle : a non power of two capacity slot is pushed to the
    // LOWER bucket , a smaller allocation pops it back ( the stored
    // capacity pop — the negative index with the capacity field ) .
    {
      uintlen_t big = 5;
      const intlen_t pushed = list.allocate_connections(big, false);
      if (pushed >= 0)
        fail("bdeps-big-alloc-negative", seed);
      list.deallocate_connections(pushed, big);
      uintlen_t small = 2;
      const intlen_t popped = list.allocate_connections(small, false);
      if (popped >= 0)
        fail("bdeps-pop-negative-index", seed);
      list.deallocate_connections(popped, small);
    }
    g_checks++;
  }
}

std::printf("  [s38]\n");
// 38. the reach hard round : bigger sparser graphs over the
//     reachability checker — all pairs can_reach against the brute
//     transitive closure ( the deep may_reach chains fire on the
//     larger condensations ) .
{
  const uintlen_t n = uintlen_t(12 + g_div.mod(rng(), 13, seed));
  std::vector<std::vector<uintlen_t>> succs(n);
  const uintlen_t out_max = uintlen_t(1 + g_div.mod(rng(), 3, seed));
  for (uintlen_t from = 0; from < n; ++from) {
    const uintlen_t out = uintlen_t(g_div.mod(rng(), out_max + 1, seed));
    for (uintlen_t i = 0; i < out; ++i)
      succs[from].push_back(uintlen_t(g_div.mod(rng(), n, seed)));
  }
  std::vector<std::vector<uint8_t>> reach(n, std::vector<uint8_t>(n, 0));
  for (uintlen_t s = 0; s < n; ++s) {
    reach[s][s] = 1;
    std::vector<uintlen_t> stack{s};
    while (!stack.empty()) {
      const uintlen_t u = stack.back();
      stack.pop_back();
      for (uintlen_t v : succs[u])
        if (!reach[s][v]) {
          reach[s][v] = 1;
          stack.push_back(v);
        }
    }
  }
  reachability_checker_t<pi_version_v> checker(succs);
  for (uintlen_t u = 0; u < n; ++u)
    for (uintlen_t v = 0; v < n; ++v)
      if (checker.can_reach(u, v) != bool(reach[u][v]))
        fail("reach-hard-can-reach", seed);
  g_checks++;
}

} // namespace mjz::graph_ns::test_ns
} // namespace graph_fuzz_detail_ns

} // namespace mjz::graph_ns::test_ns

inline int run_graph_fuzz_impl(const ::mjz::cmdline_ns::main_args_t &args) {
  fuzz_ns::g_checks = 0;
  fuzz_ns::g_fails = 0;
  fuzz_ns::g_quiet = false;
  fuzz_ns::g_div = fuzz_ns::div_magic_fuzzer_t{};
  using namespace fuzz_ns;
  // the typed option spec ( parsed with mjz_lib/cmdline.hpp -- the
  // same constexpr machinery the test mains use ) :
  //   --iters <u64> ( default 200 ) , --seconds <u64> ( default 0 ) ,
  //   --seed <u64> ( 0 = time based ) , --quiet
  constexpr auto spec =
      ::mjz::tuple_t{::mjz::cmdline_ns::val_opt_t{"--iters", uint64_t(200)},
                     ::mjz::cmdline_ns::val_opt_t{"--seconds", uint64_t(0)},
                     ::mjz::cmdline_ns::val_opt_t{"--seed", uint64_t(0)},
                     ::mjz::cmdline_ns::flag_opt_t{"--quiet"}};
  const auto parsed = args.parse(spec);
  if (!parsed) {
    std::printf("graph fuzz : bad command line ( token %llu : '%.*s' : %s )\n",
                (unsigned long long)parsed.bad_token_,
                int(parsed.bad_name_.size()), parsed.bad_name_.data(),
                ::mjz::cmdline_ns::errc_message(parsed.errc()).data());
    ::mjz::cmdline_ns::print_usage("graph_fuzz", spec);
    return 2;
  }
  const auto [iters, seconds, seed_opt, quiet] = parsed.values_;
  g_quiet = quiet;
  uint64_t seed = seed_opt;
  if (!seed)
    seed =
        uint64_t(std::chrono::steady_clock::now().time_since_epoch().count()) &
        ~uint64_t(0xf);
  std::printf("graph fuzz : seed %llu , iters %llu%s\n",
              (unsigned long long)seed, (unsigned long long)iters,
              seconds ? " ( or time limit )" : "");
  const auto t0 = std::chrono::steady_clock::now();
  uint64_t done = 0;
  std::mt19937_64 rng(seed);
  for (uint64_t i = 0; i < iters; ++i) {
    fuzz_iteration(rng, seed * 1000003ull + i);
    done++;
    if (seconds && std::chrono::duration_cast<std::chrono::seconds>(
                       std::chrono::steady_clock::now() - t0)
                           .count() >= int64_t(seconds))
      break;
    if (!g_quiet && (done % 50) == 0)
      std::printf("  iter %llu : %llu checks , %llu fails\n",
                  (unsigned long long)done, (unsigned long long)g_checks,
                  (unsigned long long)g_fails);
  }
  std::printf("graph fuzz done : %llu iterations , %llu checks , %llu "
              "fails , div magic %llu checks / %llu fails\n",
              (unsigned long long)done, (unsigned long long)g_checks,
              (unsigned long long)g_fails, (unsigned long long)g_div.checked,
              (unsigned long long)g_div.failed);
  return g_fails ? 1 : 0;
}

} // namespace graph_fuzz_detail_ns

inline int run_graph_fuzz(int argc, char **argv) {
  return graph_fuzz_detail_ns::run_graph_fuzz_impl(
      ::mjz::cmdline_ns::main_args_t::from_argc_argv(argc, argv));
}
// the plain-call form : zero / omitted arguments keep the harness
// defaults ( 200 iterations , the time-based seed ) . the typed values
// are formatted into a command-line string and parsed by the same
// typed spec as the real argv ( no more char** plumbing ) .
inline int run_graph_fuzz(uint64_t iters_ = 0, uint64_t seed_ = 0,
                          bool quiet_ = false, uint64_t seconds_ = 0) {
  std::string cmdline = "graph_fuzz";
  if (iters_) {
    cmdline += " --iters ";
    cmdline += std::to_string(iters_);
  }
  if (seed_) {
    cmdline += " --seed ";
    cmdline += std::to_string(seed_);
  }
  if (seconds_) {
    cmdline += " --seconds ";
    cmdline += std::to_string(seconds_);
  }
  if (quiet_)
    cmdline += " --quiet";
  return graph_fuzz_detail_ns::run_graph_fuzz_impl(
      ::mjz::cmdline_ns::main_args_t::from_string(cmdline));
}

} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_fuzz_FILE_
