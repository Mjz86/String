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
// the s74 round : the ipa interprocedural liveness fixpoint ( opt/
// ipa.hpp calculate_live_params ) and the supplier-routing fixpoint (
// opt/route.hpp calculate_supplier_routes + calculate_route_needs )
// go under the fuzzer -- both differentially against the OLD
// round-robin engines ( the very algorithms the worklist faces
// replaced , the honest oracles ) , plus the born-site semantic
// checks ( the arity bound , the birth snapshot , the dead rules )
// and the chain shapes the round robins paid a sweep per link for .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_kernels_7_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_kernels_7_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

// ipa.hpp : calculate_live_params -- the worklist face vs the old
// round robin verbatim ( the whole space rescans , the least
// fixpoint both must reach ) .
static void s74a_ipa_live_params(fuzz_state_t &st) {
  std::printf("  [s74a]\n");
  std::mt19937_64 rng(st.seed * 31 + 74);
  const uintlen_t n_fns = 1 + uintlen_t(g_div.mod(rng(), 8, st.seed));
  std::vector<uintlen_t> n_params(n_fns);
  for (uintlen_t g = 0; g < n_fns; ++g)
    n_params[g] = g_div.mod(rng(), 5, st.seed);
  std::vector<char> eligible(n_fns); // bool per FN ( the kernel 's face )
  std::vector<std::vector<std::vector<mjz::graph_ns::opt_ns::soft_edge_t>>>
      softs(n_fns);
  std::vector<std::vector<char>> alive_a, alive_b;
  for (uintlen_t g = 0; g < n_fns; ++g) {
    eligible[g] = char(g_div.mod(rng(), 4, st.seed) != 0);
    alive_a.emplace_back(n_params[g], 0);
    alive_b.emplace_back(n_params[g], 0);
    softs[g].resize(n_params[g]);
    for (uintlen_t p = 0; p < n_params[g]; ++p) {
      // hard roots ( client policy ) ride in : some params start
      // alive even in ineligible fns
      alive_a.back()[p] = alive_b.back()[p] =
          char(g_div.mod(rng(), 6, st.seed) == 0);
      const uintlen_t n_soft = g_div.mod(rng(), 4, st.seed);
      for (uintlen_t k = 0; k < n_soft; ++k) {
        // junk callees ( h past the window ) and junk q args ride in
        // : the hard-alive / never-fires rules
        const uintlen_t h = g_div.mod(rng(), n_fns + 2, st.seed);
        const uintlen_t q = g_div.mod(rng(), 7, st.seed);
        softs[g][p].push_back({h, q});
      }
    }
  }
  // the new face
  mjz::graph_ns::opt_ns::calculate_live_params<pi_version_v>(eligible, softs,
                                                             alive_a);
  // the old round robin verbatim ( the replaced engine , the oracle )
  {
    const uintlen_t n = uintlen_t(eligible.size());
    for (bool ch = true; ch;) {
      ch = false;
      for (uintlen_t g = 0; g < n; ++g) {
        if (!(g < eligible.size() && eligible[g]))
          continue;
        for (uintlen_t p = 0; p < alive_b[g].size(); ++p) {
          if (alive_b[g][p])
            continue;
          for (const auto &s : softs[g][p]) {
            if (!(s.h < eligible.size() && eligible[s.h]) ||
                (s.q < alive_b[s.h].size() && alive_b[s.h][s.q])) {
              alive_b[g][p] = 1;
              ch = true;
              break;
            }
          }
        }
      }
    }
  }
  for (uintlen_t g = 0; g < n_fns; ++g)
    for (uintlen_t p = 0; p < n_params[g]; ++p)
      if (bool(alive_a[g][p]) != bool(alive_b[g][p]))
        fail("s74a-live-params-diff", st.seed);
  // the chain shape the round robin paid a round per link for : a
  // call chain in REVERSE fn order ( fn 0 calls fn 1 calls ... ) with
  // the root aliveness at the TOP caller -- one seeded flip at the
  // deepest callee must flood the whole chain
  {
    const uintlen_t chain = 2 + uintlen_t(g_div.mod(rng(), 8, st.seed));
    std::vector<char> el(chain, 1); // bool per fn
    std::vector<std::vector<std::vector<mjz::graph_ns::opt_ns::soft_edge_t>>>
        so(chain, std::vector<std::vector<mjz::graph_ns::opt_ns::soft_edge_t>>{
                      std::vector<mjz::graph_ns::opt_ns::soft_edge_t>{}});
    std::vector<std::vector<char>> av(chain, std::vector<char>{0});
    for (uintlen_t g = 0; g + 1 < chain; ++g)
      so[g][0].push_back({g + 1, 0});
    av[chain - 1][0] = 1; // the deepest callee 's param is a root
    mjz::graph_ns::opt_ns::calculate_live_params<pi_version_v>(el, so, av);
    for (uintlen_t g = 0; g < chain; ++g)
      if (!av[g][0])
        fail("s74a-chain-flip", st.seed);
  }
}

// route.hpp : calculate_supplier_routes -- the worklist face vs the
// old round robin verbatim , compared STRUCTURALLY ( the born site
// IDS may number differently -- the order is the resolution order
// now -- so the oracle compares block by block : dead / 0 / 1 / the
// birth pred-routes tuple ) .
static void s74b_supplier_routes(fuzz_state_t &st) {
  std::printf("  [s74b]\n");
  std::mt19937_64 rng(st.seed * 31 + 75);
  const uintlen_t nb = 1 + uintlen_t(g_div.mod(rng(), 9, st.seed));
  std::vector<std::vector<uintlen_t>> preds(nb);
  std::vector<char> dead_blocks(nb, 0), dom0(nb, 0), dom1(nb, 0);
  for (uintlen_t b = 0; b < nb; ++b) {
    const uintlen_t arity = g_div.mod(rng(), 4, st.seed);
    for (uintlen_t k = 0; k < arity; ++k) {
      // junk preds ride in ( past the end ) : they are dead to the
      // routing
      preds[b].push_back(g_div.mod(rng(), nb + 2, st.seed));
    }
    dead_blocks[b] = char(g_div.mod(rng(), 6, st.seed) == 0);
    dom0[b] = char(g_div.mod(rng(), 3, st.seed) == 0);
    dom1[b] = char(g_div.mod(rng(), 3, st.seed) == 0);
  }
  const uintlen_t max_arity = 1 + uintlen_t(g_div.mod(rng(), 3, st.seed));
  const auto got =
      mjz::graph_ns::opt_ns::calculate_supplier_routes<pi_version_v>(
          preds, dead_blocks, dom0, dom1, max_arity);
  // the old round robin verbatim ( the replaced engine , the oracle )
  const uintlen_t route_pending_v = uintlen_t(-2);
  const uintlen_t route_dead_v = uintlen_t(-1);
  const uintlen_t route_born_base_v = 2;
  std::vector<uintlen_t> old_route(nb, route_pending_v);
  std::vector<std::vector<uintlen_t>> old_proutes{};
  {
    for (uintlen_t b = 0; b < nb; ++b) {
      if (dead_blocks[b]) {
        old_route[b] = route_dead_v;
        continue;
      }
      const bool d0 = dom0[b];
      const bool d1 = dom1[b];
      if (d0 && !d1)
        old_route[b] = 0;
      else if (d1 && !d0)
        old_route[b] = 1;
    }
    auto step = [&](uintlen_t b) noexcept {
      if (old_route[b] != route_pending_v)
        return false;
      const auto &ps = preds[b];
      bool any_pending = false, any_dead = false;
      for (const auto &pp : ps) {
        const uintlen_t p = uintlen_t(pp);
        if (p >= nb || old_route[p] == route_dead_v)
          any_dead = true;
        else if (old_route[p] == route_pending_v)
          any_pending = true;
      }
      if (any_pending)
        return false;
      if (ps.empty() || any_dead || ps.size() > max_arity) {
        old_route[b] = route_dead_v;
        return true;
      }
      bool all_same = true;
      for (uintlen_t k = 1; k < uintlen_t(ps.size()); ++k)
        all_same &= old_route[uintlen_t(ps[0])] == old_route[uintlen_t(ps[k])];
      if (uintlen_t(ps.size()) == 1 || all_same) {
        old_route[b] = old_route[uintlen_t(ps[0])];
        return true;
      }
      std::vector<uintlen_t> pr{};
      for (const auto &pp : ps)
        pr.push_back(old_route[uintlen_t(pp)]);
      old_proutes.push_back(pr);
      old_route[b] = route_born_base_v + uintlen_t(old_proutes.size() - 1);
      return true;
    };
    for (uintlen_t round = 0; round <= nb; ++round) {
      bool progressed = false;
      for (uintlen_t b = 0; b < nb; ++b)
        progressed |= step(b);
      if (!progressed)
        break;
    }
    for (uintlen_t b = 0; b < nb; ++b)
      if (old_route[b] == route_pending_v)
        old_route[b] = route_dead_v;
  }
  if (got.route.size() != nb)
    fail("s74b-plan-size", st.seed);
  // THE STRUCTURAL TOKENS: a route value alone cannot tell a BORN
  // block ( its own site id ) from an INHERITED one ( a pred 's born
  // id rides the inherit face -- both engines do it , the ids may
  // number differently between them ) . the canonical identity of a
  // route value is its recursion : dead / src0 / src1 / the birth '
  // s pred-route tuple , recursively ( the birth DAG IS the plan ) .
  // the tokens make the comparison order independent : two engines
  // agree iff every block 's token agrees .
  const auto old_rows_of = [&](uintlen_t k) noexcept { return old_proutes[k]; };
  std::vector<std::string> old_tok(old_proutes.size());
  std::vector<bool> old_tok_done(old_proutes.size(), false);
  const std::function<std::string(uintlen_t)> old_tok_of = [&](uintlen_t v) {
    if (v == uintlen_t(-1))
      return std::string{"D"};
    if (v == 0)
      return std::string{"0"};
    if (v == 1)
      return std::string{"1"};
    const uintlen_t k = v - route_born_base_v;
    if (k >= old_proutes.size())
      return std::string{"?"};
    if (old_tok_done[k])
      return old_tok[k];
    old_tok[k] = "#"; // in progress ( the DAG may not recurse , but guard )
    old_tok_done[k] = true;
    std::string t = "B(";
    for (const auto &pr : old_rows_of(k))
      t += old_tok_of(pr) + ",";
    return old_tok[k] = t + ")";
  };
  const auto got_rows = got.site_proutes.range();
  std::vector<std::string> got_tok(got.site_block.size());
  std::vector<bool> got_tok_done(got.site_block.size(), false);
  const std::function<std::string(uintlen_t)> got_tok_of = [&](uintlen_t v) {
    if (v == uintlen_t(-1))
      return std::string{"D"};
    if (v == 0)
      return std::string{"0"};
    if (v == 1)
      return std::string{"1"};
    const uintlen_t k = v - route_born_base_v;
    if (k >= got.site_block.size())
      return std::string{"?"};
    if (got_tok_done[k])
      return got_tok[k];
    got_tok[k] = "#";
    got_tok_done[k] = true;
    std::string t = "B(";
    for (const auto &pr : got_rows[k])
      t += got_tok_of(uintlen_t(pr)) + ",";
    return got_tok[k] = t + ")";
  };
  for (uintlen_t b = 0; b < nb; ++b)
    if (got_tok_of(got.route[b]) != old_tok_of(old_route[b]))
      fail("s74b-structure-diff", st.seed);
  // every site 's block is its own birth ( the block list IS the
  // id space ) , each site id unique per block
  {
    std::vector<char> born_here(nb, 0);
    for (uintlen_t k = 0; k < got.site_block.size(); ++k) {
      const uintlen_t b = got.site_block[k];
      if (b >= nb || born_here[b])
        fail("s74b-double-birth", st.seed);
      born_here[b] = 1;
      if (got.route[b] != route_born_base_v + k)
        fail("s74b-site-id", st.seed);
      // the arity bound and the >= 2 distinct routes are the born
      // contract
      if (uintlen_t(preds[b].size()) > max_arity)
        fail("s74b-arity", st.seed);
      const auto &t_got = got_rows[k];
      if (uintlen_t(std::ranges::size(t_got)) != uintlen_t(preds[b].size()))
        fail("s74b-proutes-size", st.seed);
      bool any_diff = false;
      uintlen_t i = 0;
      for (const auto &pr : t_got) {
        any_diff |= uintlen_t(pr) != uintlen_t(t_got.front());
        // the snapshot is the pred 's FINAL route ( a route never
        // changes after its resolution ) -- in range at birth by
        // the born branch 's own guard
        const uintlen_t p = preds[b][i++];
        if (p >= nb || got.route[p] != uintlen_t(pr))
          fail("s74b-snapshot", st.seed);
      }
      if (!any_diff)
        fail("s74b-trivial-birth", st.seed);
    }
    // the born sets agree . the OLD side cannot ask its route value
    // ( an inherited born id is >= 2 too ) -- the classification
    // reads the final state : born iff NOT dead / 0 / 1 / single
    // pred / all same , exactly the step 's own rules
    std::vector<char> born_old(nb, 0);
    for (uintlen_t b = 0; b < nb; ++b) {
      if (old_route[b] == uintlen_t(-1) || old_route[b] < route_born_base_v)
        continue;
      const auto &ps = preds[b];
      if (uintlen_t(ps.size()) < 2 || uintlen_t(ps.size()) > max_arity)
        continue;
      bool any_bad = false, any_diff = false;
      for (const auto &pp : ps) {
        const uintlen_t p = uintlen_t(pp);
        if (p >= nb || old_route[p] == uintlen_t(-1))
          any_bad = true;
        else if (old_route[p] != old_route[uintlen_t(ps[0])])
          any_diff = true;
      }
      born_old[b] = char(!any_bad && any_diff);
    }
    for (uintlen_t b = 0; b < nb; ++b)
      if (bool(born_old[b]) != bool(born_here[b]))
        fail("s74b-born-set", st.seed);
  }
}

// route.hpp : calculate_route_needs -- the closure walk over the
// plan 's own CSR , vs a plain reference walk over the same plan .
static void s74c_route_needs(fuzz_state_t &st) {
  std::printf("  [s74c]\n");
  std::mt19937_64 rng(st.seed * 31 + 76);
  // a plan built by hand : sources 0/1 + a few born sites , the
  // born DAG a random function over earlier sites
  const uintlen_t n_sites = g_div.mod(rng(), 5, st.seed);
  const uintlen_t n_vals = 1 + uintlen_t(g_div.mod(rng(), 4, st.seed));
  std::vector<std::vector<uintlen_t>> site_preds(n_sites);
  for (uintlen_t k = 0; k < n_sites; ++k) {
    const uintlen_t arity = 2 + uintlen_t(g_div.mod(rng(), 3, st.seed));
    for (uintlen_t j = 0; j < arity; ++j) {
      // each pred : a source or an EARLIER site ( the DAG shape ) ,
      // junk ids ride in
      const uintlen_t pick = g_div.mod(rng(), 2 + k, st.seed);
      site_preds[k].push_back(pick);
    }
  }
  mjz::graph_ns::opt_ns::route_plan_t<pi_version_v> plan{};
  plan.route.assign(2 + n_sites, uintlen_t(-1));
  for (uintlen_t k = 0; k < n_sites; ++k) {
    plan.site_block.push_back(k);
    plan.site_proutes.nodes_index.push_back(
        uintlen_t(plan.site_proutes.edges.size()));
    for (const auto &p : site_preds[k])
      plan.site_proutes.edges.push_back(p);
  }
  std::vector<std::pair<uintlen_t, uintlen_t>> reads{};
  const uintlen_t n_reads = g_div.mod(rng(), 8, st.seed);
  for (uintlen_t i = 0; i < n_reads; ++i) {
    // the read route : a source or a site ( junk rides in ) , the
    // value in range
    const uintlen_t r = g_div.mod(rng(), 2 + n_sites + 1, st.seed);
    const uintlen_t v = g_div.mod(rng(), n_vals, st.seed);
    reads.emplace_back(r, v);
  }
  std::vector<std::vector<char>> need{};
  traversal_result_t<pi_version_v> bvals{};
  mjz::graph_ns::opt_ns::calculate_route_needs<pi_version_v>(
      2, n_vals, plan, reads, need, bvals);
  auto bval_rows = bvals.range();
  // the reference : the same walk , spelled as a plain recursion
  // ( the stack discipline the kernel iterates )
  std::vector<std::vector<char>> rneed(2, std::vector<char>(n_vals, 0));
  std::vector<std::vector<uintlen_t>> rbvals(n_sites);
  const auto rows2 = plan.site_proutes.range();
  for (const auto &rr : reads) {
    const uintlen_t r = rr.first;
    const uintlen_t di = rr.second;
    std::vector<uintlen_t> stack{r};
    while (!stack.empty()) {
      const uintlen_t x = stack.back();
      stack.pop_back();
      if (x < 2) {
        rneed[x][di] = 1;
        continue;
      }
      const uintlen_t k = x - 2;
      if (k >= n_sites)
        continue;
      bool have = false;
      for (const auto &vv : rbvals[k])
        have |= (vv == di);
      if (!have)
        rbvals[k].push_back(di);
      for (const auto &pr : rows2[k])
        stack.push_back(uintlen_t(pr));
    }
  }
  for (uintlen_t s = 0; s < 2; ++s)
    for (uintlen_t v = 0; v < n_vals; ++v)
      if (bool(need[s][v]) != bool(rneed[s][v]))
        fail("s74c-need-diff", st.seed);
  for (uintlen_t k = 0; k < n_sites; ++k) {
    if (std::ranges::size(bval_rows[k]) != rbvals[k].size())
      fail("s74c-bvals-size", st.seed);
    uintlen_t i = 0;
    for (const auto &bv : bval_rows[k]) {
      if (uintlen_t(bv) != rbvals[k][i])
        fail("s74c-bvals-order", st.seed);
      ++i;
    }
  }
}

static void s74_ipa_route_kernels(fuzz_state_t &st) {
  s74a_ipa_live_params(st);
  s74b_supplier_routes(st);
  s74c_route_needs(st);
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
inline int run_test_graph_fuzz_opt_s74_ipa_route_kernels(int argc,
                                                         char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s74_ipa_route_kernels",
      [](fn::fuzz_state_t &st) { fn::s74_ipa_route_kernels(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_kernels_7_FILE_
