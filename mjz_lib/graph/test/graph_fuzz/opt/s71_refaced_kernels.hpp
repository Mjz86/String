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

// the s71 round of the graph fuzz campaign : the session 's refaced
// kernels -- for_each_exit_edge ( shape.hpp 's CSR edge-index identity ,
// the retired {from,to} struct was lossy on parallel arcs ) and
// refine_by_keys ( equi.hpp 's canonical sort face , differentially
// against the retired pairwise engine kept here as the reference ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_s71_refaced_kernels_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_s71_refaced_kernels_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

// ---------------------------------------------------------------------------
// s71a : for_each_exit_edge -- the CSR face . the oracle is the
// CONTRACT walk over the raw succ rows ( slot order ) , written from
// the spec : every in-loop row , the both-arms-on-one-outside-target
// degeneracy bail BEFORE the row 's emissions , per-slot emission (
// junk / in-loop / the skipped primary ) , the forbid bail AFTER each
// emission . the edge-id identity is checked per emission : the id
// rides the row ( the CSR discipline ) and answers the same target .
// ---------------------------------------------------------------------------
static void s71a_exit_edges(const fuzz_state_t &st) {
  std::printf("  [s71a]\n");
  std::mt19937_64 rng(st.seed * 31 + 111);
  const uintlen_t trials = 1 + uintlen_t(g_div.mod(rng(), 8, st.seed));
  for (uintlen_t t = 0; t < trials; ++t) {
    const uintlen_t n = 1 + uintlen_t(g_div.mod(rng(), 7, st.seed));
    // the loop mask : at least one member , the rest random
    std::vector<char> in_loop(n, 0);
    in_loop[uintlen_t(g_div.mod(rng(), uint64_t(n), st.seed))] = 1;
    for (auto &&f : in_loop)
      f = f || (g_div.mod(rng(), 2, st.seed) == 0);
    // the succ rows : self loops , parallel arcs , junk ( none_v and
    // past-the-end ) -- every face the guards own
    std::vector<std::vector<uintlen_t>> succs(n);
    for (uintlen_t b = 0; b < n; ++b) {
      const uintlen_t arity = uintlen_t(g_div.mod(rng(), 5, st.seed));
      for (uintlen_t k = 0; k < arity; ++k) {
        const uintlen_t r = uintlen_t(g_div.mod(rng(), 10, st.seed));
        if (r < 7)
          succs[b].push_back(uintlen_t(g_div.mod(rng(), uint64_t(n), st.seed)));
        else if (r == 7)
          succs[b].push_back(n + 2); // past-the-end junk target
        else
          succs[b].push_back(uintlen_t(-1)); // the none_v junk target
      }
    }
    const auto g = make_basic_forest<pi_version_v>(succs);
    // the parameters : the primary edge ( none_v = skip nothing ) and
    // the forbidden targets ( none_v = none )
    uintlen_t skip_edge = mjz::graph_ns::opt_ns::none_v;
    {
      const uintlen_t b0 = uintlen_t(g_div.mod(rng(), uint64_t(n), st.seed));
      if (!succs[b0].empty()) {
        const uintlen_t k =
            uintlen_t(g_div.mod(rng(), uint64_t(succs[b0].size()), st.seed));
        uintlen_t at = 0;
        for (uintlen_t e : g.index_range()[b0]) {
          if (at == k) {
            skip_edge = e;
            break;
          }
          ++at;
        }
      }
    }
    const uintlen_t forbid0 =
        g_div.mod(rng(), 2, st.seed)
            ? mjz::graph_ns::opt_ns::none_v
            : uintlen_t(g_div.mod(rng(), uint64_t(n), st.seed));
    const uintlen_t forbid1 =
        g_div.mod(rng(), 2, st.seed)
            ? mjz::graph_ns::opt_ns::none_v
            : uintlen_t(g_div.mod(rng(), uint64_t(n), st.seed));
    // the kernel walk : the emitted full edge ids
    std::vector<edge_id_t<pi_version_v>> got{};
    const bool ok = mjz::graph_ns::opt_ns::for_each_exit_edge<pi_version_v>(
        g, in_loop, skip_edge, forbid0, forbid1,
        [&](edge_id_t<pi_version_v> edge_id) noexcept {
          got.push_back(edge_id);
        });
    // the oracle : the CONTRACT walk over the raw rows ( slot order )
    std::vector<edge_id_t<pi_version_v>> want{};
    bool want_ok = true;
    {
      const auto in_l = [&](uintlen_t i) noexcept {
        return i < in_loop.size() && in_loop[i];
      };
      uintlen_t edge_run = 0; // the slot cursor , the CSR row order
      for (uintlen_t b = 0; b < n; ++b) {
        const uintlen_t row_begin = edge_run;
        edge_run += uintlen_t(succs[b].size());
        if (!in_l(b))
          continue;
        uintlen_t valid = 0, distinct = 0;
        uintlen_t first = mjz::graph_ns::opt_ns::none_v;
        for (uintlen_t s : succs[b]) {
          if (s == uintlen_t(-1) || s >= n)
            continue;
          ++valid;
          if (first == mjz::graph_ns::opt_ns::none_v) {
            first = s;
            distinct = 1;
          } else if (s != first)
            distinct = 2;
        }
        if (valid >= 2 && distinct == 1 && !in_l(first)) {
          want_ok = false; // the degeneracy bail : nothing from this row
          break;
        }
        for (uintlen_t k = 0; k < succs[b].size(); ++k) {
          const uintlen_t s = succs[b][k];
          if (s == uintlen_t(-1) || s >= n || in_l(s))
            continue;
          const uintlen_t edge = row_begin + k; // the flat slot id
          if (edge == skip_edge)
            continue;
          want.push_back(edge_id_t<pi_version_v>{edge, b, s});
          if (s == forbid0 || s == forbid1) {
            want_ok = false; // the forbid bail : AFTER the emission
            break;
          }
        }
        if (!want_ok)
          break;
      }
    }
    if (ok != want_ok || got != want)
      fail("s71a-exit-edges", st.seed);
    // the identity : every emitted edge id answers its own from / to
    // ( the row owns the from , the slot the target -- the lossy
    // {from,to} struct is gone , parallel arcs answer DISTINCT ids )
    for (auto e : got) {
      if (g.get_edge_from(e.index) != e.from || g.get_edge_to(e.index) != e.to)
        fail("s71a-exit-identity", st.seed);
    }
    g_checks++;
  }
  // THE ARITY-3 FACE : a row [A,B,A] with both A targets OUTSIDE and
  // the B between them -- the retired struct answered two
  // indistinguishable {b,A} entries , the edge ids tell the slots
  // apart ( two DISTINCT ids for the two A arcs )
  {
    std::vector<std::vector<uintlen_t>> succs{{}, {0, 2, 0}, {}, {}};
    std::vector<char> in_loop{0, 1, 0, 0}; // node 1 in the loop
    const auto g = make_basic_forest<pi_version_v>(succs);
    std::vector<edge_id_t<pi_version_v>> got{};
    const bool ok = mjz::graph_ns::opt_ns::for_each_exit_edge<pi_version_v>(
        g, in_loop, mjz::graph_ns::opt_ns::none_v,
        mjz::graph_ns::opt_ns::none_v, mjz::graph_ns::opt_ns::none_v,
        [&](edge_id_t<pi_version_v> edge_id) noexcept {
          got.push_back(edge_id);
        });
    if (!ok || got.size() != 3)
      fail("s71a-arity3-count", st.seed);
    if (got.size() == 3) {
      // slot order : A ( id 0 ) , B ( id 1 ) , A ( id 2 )
      if (got[0].index == got[2].index || got[0].to != 0 || got[1].to != 2 ||
          got[2].to != 0)
        fail("s71a-arity3-identity", st.seed);
      // the full ids : both A arcs ride row 1 , the B arc too
      for (auto e : got)
        if (e.from != 1)
          fail("s71a-arity3-row", st.seed);
    }
    g_checks++;
  }
}

// ---------------------------------------------------------------------------
// s71b : refine_by_keys -- the canonical sort face vs the RETIRED
// pairwise engine ( kept here as the reference , verbatim ) . plus the
// idempotence face : a second round over the fresh map answers quiet .
// ---------------------------------------------------------------------------
static bool s71b_oracle_(std::span<const uint64_t> keys, const auto &cand,
                         std::vector<uintlen_t> &rep) {
  const uintlen_t n = uintlen_t(rep.size());
  std::vector<uintlen_t> nrep(n);
  for (uintlen_t f = 0; f < n; ++f)
    nrep[f] = f;
  bool changed = false;
  for (uintlen_t f = 0; f < n; ++f) {
    if (!(f < cand.size() && cand[f]))
      continue;
    for (uintlen_t g = 0; g < f; ++g) {
      if (!(g < cand.size() && cand[g]))
        continue;
      if (keys[g] == keys[f]) {
        nrep[f] = nrep[g];
        break;
      }
    }
    changed |= (nrep[f] != rep[f]);
  }
  rep = std::move(nrep);
  return changed;
}

static void s71b_refine_by_keys(const fuzz_state_t &st) {
  std::printf("  [s71b]\n");
  std::mt19937_64 rng(st.seed * 31 + 113);
  const uintlen_t trials = 1 + uintlen_t(g_div.mod(rng(), 8, st.seed));
  for (uintlen_t t = 0; t < trials; ++t) {
    const uintlen_t n = 1 + uintlen_t(g_div.mod(rng(), 8, st.seed));
    // the tiny key space : collisions are the round 's face
    std::vector<uint64_t> keys(n);
    for (auto &&k : keys)
      k = g_div.mod(rng(), 4, st.seed);
    std::vector<char> cand(n);
    for (auto &&c : cand)
      c = (g_div.mod(rng(), 3, st.seed) != 0);
    // sometimes a stale / out-of-range map : the changed flag must
    // answer against whatever was there
    std::vector<uintlen_t> rep1(n);
    for (auto &&r : rep1)
      r = uintlen_t(g_div.mod(rng(), uint64_t(n + 2), st.seed));
    std::vector<uintlen_t> rep2 = rep1;
    const bool ch1 = mjz::graph_ns::opt_ns::refine_by_keys<pi_version_v>(
        std::span<const uint64_t>(keys), cand, rep1);
    const bool ch2 = s71b_oracle_(std::span<const uint64_t>(keys), cand, rep2);
    if (ch1 != ch2 || rep1 != rep2)
      fail("s71b-refine-by-keys", st.seed);
    g_checks++;
    // idempotence : the fresh map is a fixpoint of its own round
    std::vector<uintlen_t> rep3 = rep1;
    const bool ch3 = mjz::graph_ns::opt_ns::refine_by_keys<pi_version_v>(
        std::span<const uint64_t>(keys), cand, rep3);
    if (ch3 || rep3 != rep1)
      fail("s71b-not-idempotent", st.seed);
    g_checks++;
  }
}

static void s71_refaced_kernels(const fuzz_state_t &st) {
  s71a_exit_edges(st);
  s71b_refine_by_keys(st);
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
inline int run_test_graph_fuzz_opt_s71_refaced_kernels(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s71_refaced_kernels",
      [](fn::fuzz_state_t &st) { fn::s71_refaced_kernels(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
