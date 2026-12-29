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

// the common generators of the campaign : the random CFG / event
// program ( make_random_cfg ) and the plain random graph
// ( make_fuzz_graph ) . the knob structs name the drawn shape
// parameters -- the node count , the edge density ( the out degree
// cap ) , the duplicate edge rate , the self loop face , the entry
// count , the exceptional edge classes -- and the acyclic family
// ( make_acyclic_graph ) serves the dependency rounds .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_gen_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_gen_FILE_

#include "../ssa_pipeline.hpp"
#include "fuzz_common.hpp"

namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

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
  traversal_result_t<pi_version_v> succs_f{}, preds_f{};
  uintlen_t n{};
};

MJZ_MAYBE_UNUSED static fuzz_graph_t
make_fuzz_graph(std::mt19937_64 &rng, uint64_t seed, uintlen_t n_min,
                uintlen_t n_max, uintlen_t max_out) {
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

// the knobs of the plain graph generator , named : the draw order
// is exactly make_fuzz_graph 's ( the same seed answers the same
// graphs ) .
struct graph_knobs_t {
  uintlen_t node_count{};     // the n of the shape
  uintlen_t out_degree_cap{}; // the edge density ceiling per row
  bool multi_entry{};         // the second entry face
  uintlen_t second_entry{};
};

// the acyclic generator of the dependency family rounds : edges
// only u -> v with u < v ( the DAG face ) , the duplicate knob ( 0 =
// never , 8 = the s27 ( a ) face : one draw per row , a copy of the
// row 's first edge at 1/8 ) . the draw order is the four inline
// builders of the s27 round verbatim .
// MJZ_MAYBE_UNUSED : the per-seat TUs ( the 1b49d0d ask ) each include
// the whole harness but use only their own draws -- the shared statics
// would warn -Wunused-function in every other seat 's TU .
MJZ_MAYBE_UNUSED static std::vector<std::vector<uintlen_t>>
make_acyclic_graph(std::mt19937_64 &rng, uint64_t seed, uintlen_t n,
                   uintlen_t out_cap, uintlen_t dup_one_in = 0) {
  std::vector<std::vector<uintlen_t>> succs(n);
  for (uintlen_t u = 0; u + 1 < n; ++u) {
    const uintlen_t outs = uintlen_t(g_div.mod(rng(), out_cap, seed));
    for (uintlen_t k = 0; k < outs; ++k)
      succs[u].push_back(uintlen_t(1 + u + g_div.mod(rng(), n - 1 - u, seed)));
    if (dup_one_in && g_div.mod(rng(), dup_one_in, seed) == 0 &&
        !succs[u].empty())
      succs[u].push_back(succs[u][0]); // a duplicate edge
  }
  return succs;
}

// ---------- the fully parametric generator ( the controlled shape ) ----------
// the knob surface the rounds can pin : the node count , the edge
// density ( the share of the possible forward edges ) , the cycle
// probability ( 0 = the DAG face , a back edge per node at 1 ) , the
// path exponent ( the forward target bias : e < 1 the long path-heavy
// spans , e > 1 the short bushy ones ) , the dominance density ( the
// share of rows whose forward edge is the chain successor -- the edge
// that deepens the dominator tree ) , the reducible flag ( the back
// edges target the segment heads -- a dominator with high probability --
// or a uniform earlier node : the cross edge into the middle of a
// region , the irreducible face ) , the entry count , the duplicate
// edge rate ( the multigraph face ) and the self loop rate .
struct controlled_knobs_t {
  uintlen_t node_count = 0; // 0 : the caller draws it
  double edge_density = 0.5;
  double cycle_probability = 0.25;
  double path_exponent = 1.0;
  double dominance_density = 0.5;
  bool reducible = true;
  uintlen_t entry_count = 1;
  double duplicate_rate = 0.0;
  double self_loop_rate = 0.0;
};

MJZ_MAYBE_UNUSED static fuzz_graph_t
make_controlled_graph(std::mt19937_64 &rng, uint64_t seed,
                      const controlled_knobs_t &kn) {
  fuzz_graph_t g{};
  g.n =
      kn.node_count ? kn.node_count : uintlen_t(2 + g_div.mod(rng(), 11, seed));
  const uintlen_t n = g.n;
  const auto chance = [&](double p) noexcept {
    return g_div.mod(rng(), 1000, seed) < uintlen_t(p * 1000.0);
  };
  g.succs.assign(n, {});
  std::vector<uint8_t> chain_in(n, 0); // the rows reached by a chain edge
  for (uintlen_t u = 0; u + 1 < n; ++u) {
    const uintlen_t possible = n - 1 - u;
    // the forward out count : the density share of the possible targets
    const uintlen_t want =
        uintlen_t((uintlen_t(g_div.mod(rng(), 1000, seed)) *
                       uintlen_t(kn.edge_density * 1000.0) * possible +
                   500) /
                  1000000);
    bool chain_taken = false;
    for (uintlen_t k = 0; k < want && possible; ++k) {
      uintlen_t v{};
      if (!chain_taken && chance(kn.dominance_density)) {
        v = u + 1; // the chain successor : the deep dominator edge
        chain_taken = true;
        chain_in[v] = 1;
      } else {
        // the exponent-biased span over ( 0 , possible ] : U^e with e > 1
        // lands near 0 ( the short bushy spans ) , e < 1 near 1 ( the
        // long path-heavy ones ) .
        const uintlen_t U = uintlen_t(1 + g_div.mod(rng(), 1000, seed));
        const double biased = std::pow(double(U) / 1000.0, kn.path_exponent);
        uintlen_t span = 1 + uintlen_t(biased * double(possible));
        if (span > possible)
          span = possible;
        v = u + span;
      }
      g.succs[u].push_back(v);
      if (chance(kn.duplicate_rate))
        g.succs[u].push_back(v); // the multigraph face
    }
  }
  // the segment heads : a row no chain edge reaches starts a segment ,
  // the back edges of the reducible face target the head of the row 's
  // own segment ( a dominator of the row with high probability -- the
  // oracle decides , the knob only shapes the draw ) .
  std::vector<uintlen_t> seg_head(n, 0);
  for (uintlen_t u = 1; u < n; ++u)
    seg_head[u] = chain_in[u] ? seg_head[u - 1] : u;
  for (uintlen_t u = 1; u < n; ++u)
    if (chance(kn.cycle_probability)) {
      const uintlen_t v =
          kn.reducible ? seg_head[u] : uintlen_t(g_div.mod(rng(), u, seed));
      g.succs[u].push_back(v);
      if (chance(kn.duplicate_rate))
        g.succs[u].push_back(v);
    }
  for (uintlen_t u = 0; u < n; ++u)
    if (chance(kn.self_loop_rate))
      g.succs[u].push_back(u);
  g.entries.push_back(0);
  for (uintlen_t e = 1; e < kn.entry_count && n > 1; ++e)
    g.entries.push_back(uintlen_t(1 + g_div.mod(rng(), n - 1, seed)));
  g.succs_f = make_basic_forest<pi_version_v>(g.succs);
  g.preds_f = g.succs_f.make_inv(g.n);
  return g;
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

#endif
