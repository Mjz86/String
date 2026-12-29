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

// the s84 round of the graph fuzz campaign : the SDP coloring family .
// part of the split of the graph_fuzz monolith ; a standalone header
// carrying its own includes -- ../graph_fuzz.hpp pulls it in the monolith
// order .
//
// the section rides ONE instantiation of every face ( the EMPTY-DEAD
// INSTANTIATION discipline : the hoisted named callback locals serve the
// degenerate AND the live shapes alike -- a fresh lambda at a fresh line
// lights nothing ) :
//   * the degenerate faces : the empty graph , the isolated vertices ,
//     the single edge pair -- colors stay legal , counts stay honest ;
//   * the live faces : random symmetric graphs ( 2 .. 12 nodes , the
//     sparse and the dense draws ) , the C5 / K4 / K33 / Petersen
//     shapes -- legality ( no monochromatic edge , both pipelines ) , the
//     count bounds ( 1 .. n ) , the color range ;
//   * the determinism gate : the same seed answers the same bits (
//     the self-computed math + the splitmix stream -- no libm anywhere ) ;
//   * the events face : the phase stream fires for both pipelines (
//     the pocs rounds AND the exponential rounds ) ;
//   * the junk-target tolerance : a row carrying an out-of-range target
//     is skipped per the family 's CSR contract ( no hang , the answer
//     stays legal on the clean arcs ) ;
//   * the exponential knobs : the explicit k ( 1 / 2 / n ) and the
//     sharp alpha sweep ( 1 / 5 / 20 ) all round legally ;
//   * the seeded-ramped knobs ( the low_to_high ask ) : the DSATUR
//     one-hot seed x the three alpha schedules x the noise face , the
//     one-hot F0 == | E | pin , the ramp 's full-cap + end-alpha pins ,
//     the k_g dimension , the seed kernel face directly ( the labels
//     legal on the clean arcs ) , the junk rows on the seeded face .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_color_s84_semicolor_round_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_color_s84_semicolor_round_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"
// the answer pins compare doubles EXACTLY on purpose ( the one-hot
// F0 == | E | identity , the ramp 's last-alpha blend , the same-seed
// bit equality ) -- the float-equal face stays off for the section .
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wfloat-equal"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns;

static void s84_semicolor_round(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.n;
  std::printf("  [s84]\n");
  {
    // 84. the SDP coloring round : the KMS pipeline + the exponential
    //     relaxation , the legality / bounds / determinism / events /
    //     junk-tolerance / knob faces , the degenerate shapes on the SAME
    //     instantiation as the live ones .
    const uint64_t sdp_seed = rng();
    // the legality oracle : no monochromatic edge , every color in range .
    auto check_legal = [](const char *what, const std::vector<uintlen_t> &cols,
                          uintlen_t count,
                          const std::vector<std::vector<uintlen_t>> &adj,
                          uint64_t sd) noexcept {
      const uintlen_t cn = uintlen_t(adj.size());
      if (cols.size() != cn) {
        fail(what, sd);
        return;
      }
      for (uintlen_t u = 0; u < cn; ++u) {
        if (cn && cols[u] >= count) {
          fail("semicolor-range", sd);
          return;
        }
        for (uintlen_t v : adj[u])
          if (v < cn && cols[u] == cols[v]) {
            fail(what, sd);
            return;
          }
      }
    };
    // the events callback : ONE named local , the degenerate and the live
    // shapes ride the same instantiation ( the empty-dead discipline ) .
    uintlen_t pocs_events = 0, exp_events = 0, other_events = 0;
    auto on_progress = [&](semicolor_phase_e ph, uintlen_t, double) noexcept {
      if (ph == semicolor_phase_e::pocs_round_v)
        ++pocs_events;
      else if (ph == semicolor_phase_e::exp_round_v)
        ++exp_events;
      else
        ++other_events;
    };
    // ---- the degenerate faces ( the SAME instantiation as the live ) ----
    {
      const auto empty = make_basic_forest<pi_version_v>(
          std::vector<std::vector<uintlen_t>>{});
      auto [c0, n0] = color_graph_sdp<pi_version_v>(empty, sdp_seed);
      auto [e0, en0] =
          color_graph_sdp_exponential<pi_version_v>(empty, 0, sdp_seed);
      if (!(n0 == 0 && c0.empty() && en0 == 0 && e0.empty()))
        fail("semicolor-empty", seed);
      g_checks++;
    }
    {
      std::vector<std::vector<uintlen_t>> isolated(
          uintlen_t(1 + g_div.mod(rng(), 5, seed)), std::vector<uintlen_t>{});
      const auto g = make_basic_forest<pi_version_v>(isolated);
      auto [c1, n1] = color_graph_sdp<pi_version_v>(g, sdp_seed);
      auto [e1, en1] =
          color_graph_sdp_exponential<pi_version_v>(g, 0, sdp_seed);
      if (n1 != 1 || en1 != 1)
        fail("semicolor-isolated", seed);
      check_legal("semicolor-isolated-legal", c1, n1, isolated, seed);
      check_legal("semicolor-isolated-legal", e1, en1, isolated, seed);
      g_checks++;
    }
    { // the single edge : both faces 2-color it
      std::vector<std::vector<uintlen_t>> rows{{1}, {0}};
      const auto g = make_basic_forest<pi_version_v>(rows);
      auto [c1, n1] = color_graph_sdp<pi_version_v>(g, sdp_seed);
      auto [e1, en1] =
          color_graph_sdp_exponential<pi_version_v>(g, 0, sdp_seed);
      if (n1 != 2 || en1 != 2)
        fail("semicolor-single-edge", seed);
      check_legal("semicolor-single-edge", c1, n1, rows, seed);
      check_legal("semicolor-single-edge", e1, en1, rows, seed);
      g_checks++;
    }
    // ---- the live faces : the random symmetric graphs ----
    {
      const uintlen_t cn = uintlen_t(2 + g_div.mod(rng(), 11, seed));
      std::vector<std::vector<uintlen_t>> adj(cn);
      const uintlen_t draws = uintlen_t(g_div.mod(rng(), 2 * cn + 2, seed));
      uintlen_t pairs{}; // the real edges ( self-loop draws never land )
      for (uintlen_t k = 0; k < draws; ++k) {
        const uintlen_t u = uintlen_t(g_div.mod(rng(), cn, seed));
        const uintlen_t v = uintlen_t(g_div.mod(rng(), cn, seed));
        if (u == v)
          continue;
        ++pairs;
        adj[u].push_back(v);
        adj[v].push_back(u);
      }
      const auto g = make_basic_forest<pi_version_v>(adj);
      auto [cols, cnt] = color_graph_sdp<pi_version_v>(g, sdp_seed);
      auto [ecols, ecnt] =
          color_graph_sdp_exponential<pi_version_v>(g, 0, sdp_seed);
      check_legal("semicolor-kms", cols, cnt, adj, seed);
      check_legal("semicolor-exp", ecols, ecnt, adj, seed);
      if (!(cnt >= 1 && cnt <= cn && ecnt >= 1 && ecnt <= cn))
        fail("semicolor-count-bounds", seed);
      // the determinism gate : the same seed , the same bits
      auto [cols2, cnt2] = color_graph_sdp<pi_version_v>(g, sdp_seed);
      auto [ecols2, ecnt2] =
          color_graph_sdp_exponential<pi_version_v>(g, 0, sdp_seed);
      if (cols2 != cols || cnt2 != cnt || ecols2 != ecols || ecnt2 != ecnt)
        fail("semicolor-determinism", seed);
      g_checks++;
      // the events face ( the named local above ) : both phase streams
      // fire , the report matches the plain pair
      auto rep = color_graph_sdp_events<pi_version_v>(g, on_progress, sdp_seed);
      auto erep = color_graph_sdp_exponential_events<pi_version_v>(
          g, 0, on_progress, sdp_seed);
      if (pairs && (!pocs_events || !exp_events))
        fail("semicolor-events", seed);
      if (rep.colors != cols || rep.count != cnt || erep.colors != ecols ||
          erep.count != ecnt)
        fail("semicolor-events-report", seed);
      // a graph with edges runs the wigderson / level / singleton / repair
      // machinery -- at least one non-round phase must have fired
      if (!other_events && pairs)
        fail("semicolor-other-events", seed);
      g_checks++;
      // the knob faces : the explicit k and the alpha sweep , the eta /
      // rounds / tol variants -- every face rounds legally
      for (uintlen_t k_case : {uintlen_t(1), uintlen_t(2), uintlen_t(cn)}) {
        auto [kcols, kcnt] =
            color_graph_sdp_exponential<pi_version_v>(g, k_case, sdp_seed);
        check_legal("semicolor-exp-k", kcols, kcnt, adj, seed);
        if (!(kcnt >= 1 && kcnt <= cn))
          fail("semicolor-exp-k-count", seed);
      }
      for (double alpha_case : {1.0, 5.0, 20.0}) {
        auto arep = color_graph_sdp_exponential_events<pi_version_v>(
            g, 0, dummy_lambda_t{}, sdp_seed, alpha_case, 0.05, 24, 1e-6);
        check_legal("semicolor-exp-alpha", arep.colors, arep.count, adj, seed);
      }
      // the exp descent itself : the potential never rises past its start
      auto erep2 = color_graph_sdp_exponential_events<pi_version_v>(
          g, 0, dummy_lambda_t{}, sdp_seed, 5.0, 0.05, 24, 1e-6);
      if (pairs && !(erep2.potential <= erep2.initial_potential))
        fail("semicolor-exp-monotone", seed);
      if (pairs && !erep2.rounds)
        fail("semicolor-exp-rounds", seed);
      g_checks++;
      // ---- the seeded-ramped knobs ( the low_to_high ask ) : the DSATUR
      // one-hot seed x the schedules x the noise face -- every face
      // rounds legally , the one-hot F0 pin rides the noiseless greedy
      // faces ( every edge dot starts EXACTLY zero ) , the ramps ride the
      // full cap and end at their own last alpha , the seeded dimension
      // is the DSATUR count ( the kernel face 's own answer ) .
      {
        const auto [glabels, gcount] =
            semicolor_detail_ns::greedy_saturation_color_<pi_version_v>(g);
        // the seed kernel 's own oracle : the labels legal on the clean arcs
        // , the count in [ 1 , n ]
        for (uintlen_t u = 0; u < cn; ++u)
          for (uintlen_t v : adj[u])
            if (v < cn && v != u && glabels[u] == glabels[v])
              fail("semicolor-dsatur-legal", seed);
        if (!(gcount >= 1 && gcount <= cn))
          fail("semicolor-dsatur-count", seed);
        g_checks++;
        for (exp_init_e init_case :
             {exp_init_e::sphere_v, exp_init_e::greedy_one_hot_v})
          for (exp_alpha_schedule_e sched_case :
               {exp_alpha_schedule_e::fixed_v,
                exp_alpha_schedule_e::high_to_low_v,
                exp_alpha_schedule_e::low_to_high_v}) {
            auto rrep = color_graph_sdp_exponential_events<pi_version_v>(
                g, 0, dummy_lambda_t{}, sdp_seed, 5.0, 0.05, 24, 1e-6,
                init_case, sched_case);
            check_legal("semicolor-exp-seed-ramp", rrep.colors, rrep.count, adj,
                        seed);
            // the pins ride the LIVE graphs only -- an edgeless draw
            // early-returns the descent ( no vectors , the trivial story )
            if (pairs) {
              if (sched_case == exp_alpha_schedule_e::fixed_v) {
                // the fixed face : the quiet gate is live ( the monotone
                // story holds , the round count is whatever it is )
                if (!(rrep.potential <= rrep.initial_potential))
                  fail("semicolor-exp-monotone-2", seed);
              } else {
                // the ramped face : the full cap runs ( the objective is
                // time-varying , the quiet gate is off ) , the last alpha
                // lands exactly ( the linear blend on the integral fracs )
                if (rrep.converged)
                  fail("semicolor-exp-ramp-quiet", seed);
                if (rrep.rounds != 24)
                  fail("semicolor-exp-ramp-cap", seed);
                const double want_end =
                    sched_case == exp_alpha_schedule_e::low_to_high_v ? 20.0
                                                                      : 2.0;
                if (!(rrep.alpha == want_end))
                  fail("semicolor-exp-ramp-end", seed);
              }
              if (init_case == exp_init_e::greedy_one_hot_v) {
                if (rrep.d != gcount) // the k_g dimension
                  fail("semicolor-exp-seed-dim", seed);
                if (rrep.initial_potential != double(pairs))
                  fail("semicolor-exp-seed-f0", seed);
              }
            }
            g_checks++;
          }
        // the noise face : the dispersed seed rounds legal ( the stream
        // draws , the legality not ) -- rides the NAMED on_progress
        // closure so the greedy seed lights under this instantiation too
        // ( the empty-dead discipline : the dummy calls alone leave this
        // closure 's seeded branch dark )
        auto nrep = color_graph_sdp_exponential_events<pi_version_v>(
            g, 0, on_progress, sdp_seed, 5.0, 0.05, 24, 1e-6,
            exp_init_e::greedy_one_hot_v, exp_alpha_schedule_e::low_to_high_v,
            0.1);
        check_legal("semicolor-exp-seed-noise", nrep.colors, nrep.count, adj,
                    seed);
        g_checks++;
        // determinism : the same seed answers the same bits on the ask 's
        // own face ( the greedy seed + the low_to_high ramp + the noise
        // draws -- the stream 's every bit decides the answer )
        auto r1 = color_graph_sdp_exponential_events<pi_version_v>(
            g, 0, dummy_lambda_t{}, sdp_seed, 5.0, 0.05, 24, 1e-6,
            exp_init_e::greedy_one_hot_v, exp_alpha_schedule_e::low_to_high_v,
            0.1);
        auto r2 = color_graph_sdp_exponential_events<pi_version_v>(
            g, 0, dummy_lambda_t{}, sdp_seed, 5.0, 0.05, 24, 1e-6,
            exp_init_e::greedy_one_hot_v, exp_alpha_schedule_e::low_to_high_v,
            0.1);
        if (r1.colors != r2.colors || r1.count != r2.count ||
            r1.potential != r2.potential)
          fail("semicolor-exp-seed-determinism", seed);
        g_checks++;
      }
    }
    // ---- the named shapes : C5 / K4 / K33 / Petersen ----
    {
      // the K8 fires the unaccepted-capture singleton fallback ( a clique
      // cannot separate at t = -1/2 + eps -- the paper 's safety path ) ,
      // the K16 walks the wide-set t_cap branch ( 2 * |S| past 32 ) , the
      // C20 reaches the capture with the whole set alive ( low degree ,
      // no Wigderson split , the wide branch taken for real ) .
      const uintlen_t k8 = 8, k16 = 16;
      std::vector<std::vector<uintlen_t>> clique8(k8), clique16(k16);
      for (uintlen_t a{}; a < k16; ++a)
        for (uintlen_t b{}; b < k16; ++b)
          if (a != b) {
            if (a < k8 && b < k8)
              clique8[a].push_back(b);
            clique16[a].push_back(b);
          }
      // the even 20-cycle ( bipartite , max degree 2 )
      std::vector<std::vector<uintlen_t>> cycle20(20);
      for (uintlen_t a{}; a < 20; ++a) {
        cycle20[a].push_back((a + 19) % 20);
        cycle20[a].push_back((a + 1) % 20);
      }
      const std::vector<std::vector<uintlen_t>> shapes[7] = {
          {{1, 4}, {0, 2}, {1, 3}, {2, 4}, {3, 0}},
          {{1, 2, 3}, {0, 2, 3}, {0, 1, 3}, {0, 1, 2}},
          {{3, 4, 5}, {3, 4, 5}, {3, 4, 5}, {0, 1, 2}, {0, 1, 2}, {0, 1, 2}},
          {{1, 4, 5},
           {0, 2, 6},
           {1, 3, 7},
           {2, 4, 8},
           {3, 0, 9},
           {0, 7, 8},
           {1, 8, 9},
           {2, 5, 9},
           {3, 5, 6},
           {4, 6, 7}},
          clique8,
          clique16,
          cycle20,
      };
      const uintlen_t sizes[7] = {5, 4, 6, 10, k8, k16, 20};
      for (uintlen_t s{}; s < 7; ++s) {
        const auto g = make_basic_forest<pi_version_v>(shapes[s]);
        auto [cols, cnt] = color_graph_sdp<pi_version_v>(g, sdp_seed);
        auto [ecols, ecnt] =
            color_graph_sdp_exponential<pi_version_v>(g, 0, sdp_seed);
        check_legal("semicolor-shape-kms", cols, cnt, shapes[s], seed);
        check_legal("semicolor-shape-exp", ecols, ecnt, shapes[s], seed);
        if (!(cnt >= 1 && cnt <= sizes[s] && ecnt >= 1 && ecnt <= sizes[s]))
          fail("semicolor-shape-count", seed);
        g_checks++;
      }
    }
    // ---- the kernel faces directly : the SDP kernel 's empty guard and
    // tau contract , the repair face 's broken-coloring oracle ----
    {
      dummy_lambda_t dum{};
      const auto empty = make_basic_forest<pi_version_v>(
          std::vector<std::vector<uintlen_t>>{});
      auto vc0 = find_vector_coloring<pi_version_v>(empty, -0.49, 4, dum);
      if (vc0.iters || vc0.d)
        fail("semicolor-kernel-empty", seed);
      // the DSATUR kernel 's own empty guard ( the labels empty , count 0 )
      const auto [gl0, gc0] =
          semicolor_detail_ns::greedy_saturation_color_<pi_version_v>(empty);
      if (!gl0.empty() || gc0)
        fail("semicolor-dsatur-empty", seed);
      g_checks++;
      // the C5 kernel : the Gram round count and the tau contract ( C5 is
      // 3-colorable hence vector 3-colorable -- a clique is NOT : the
      // 4-simplex bound is -1/3 , above the -1/2 + eps target , and the
      // SDP is honestly infeasible there )
      std::vector<std::vector<uintlen_t>> c5{
          {1, 4}, {0, 2}, {1, 3}, {2, 4}, {3, 0}};
      const auto g5 = make_basic_forest<pi_version_v>(c5);
      auto vc5 = find_vector_coloring<pi_version_v>(g5, -0.49, 4, dum);
      if (!vc5.iters || !vc5.d)
        fail("semicolor-kernel-live", seed);
      if (!(vc5.tau <= -0.5 + 0.01 + 1e-6))
        fail("semicolor-kernel-tau", seed);
      g_checks++;
      // the repair face : a deliberately broken coloring is made legal
      std::vector<std::vector<uintlen_t>> rows{{1}, {0, 2}, {1, 3}, {2}};
      const auto rp = make_basic_forest<pi_version_v>(rows);
      std::vector<uintlen_t> broken{0, 0, 1, 1}; // both edges monochromatic
      uintlen_t broken_count = 2;
      const uintlen_t repaired = repair_monochromatic_edges<pi_version_v>(
          rp, broken, broken_count, dum);
      if (!repaired)
        fail("semicolor-repair-count", seed);
      for (uintlen_t u{}; u < 4; ++u)
        for (uintlen_t v : rows[u])
          if (broken[u] == broken[v])
            fail("semicolor-repair-legal", seed);
      for (uintlen_t c_ : broken)
        if (c_ >= broken_count)
          fail("semicolor-repair-range", seed);
      g_checks++;
    }
    // ---- the junk-target tolerance : a row carrying v >= n is skipped ----
    {
      const uintlen_t cn = 4;
      std::vector<std::vector<uintlen_t>> adj(cn);
      adj[0] = {1, cn + 9}; // the junk target rides the row
      adj[1] = {0, 2};
      adj[2] = {1, 3};
      adj[3] = {2};
      const auto g = make_basic_forest<pi_version_v>(adj);
      auto [cols, cnt] = color_graph_sdp<pi_version_v>(g, sdp_seed);
      auto [ecols, ecnt] =
          color_graph_sdp_exponential<pi_version_v>(g, 0, sdp_seed);
      // the seeded face on the same junk rows : the DSATUR kernel skips
      // the junk target outright ( the labels legal on the clean arcs ) ,
      // the seeded descent + rounding ride the clean pairs only
      auto [glabels, gcount] =
          semicolor_detail_ns::greedy_saturation_color_<pi_version_v>(g);
      auto jrep = color_graph_sdp_exponential_events<pi_version_v>(
          g, 0, dummy_lambda_t{}, sdp_seed, 5.0, 0.05, 24, 1e-6,
          exp_init_e::greedy_one_hot_v, exp_alpha_schedule_e::low_to_high_v);
      // the clean arcs stay legal ; the junk arc never colors anything
      if (cols[0] == cols[1] || cols[1] == cols[2] || cols[2] == cols[3] ||
          ecols[0] == ecols[1] || ecols[1] == ecols[2] || ecols[2] == ecols[3])
        fail("semicolor-junk", seed);
      if (jrep.colors[0] == jrep.colors[1] ||
          jrep.colors[1] == jrep.colors[2] || jrep.colors[2] == jrep.colors[3])
        fail("semicolor-junk-seed", seed);
      if (glabels[0] == glabels[1] || glabels[1] == glabels[2] ||
          glabels[2] == glabels[3])
        fail("semicolor-junk-dsatur", seed);
      if (!(cnt >= 1 && cnt <= cn && ecnt >= 1 && ecnt <= cn &&
            jrep.count >= 1 && jrep.count <= cn && gcount >= 1 && gcount <= cn))
        fail("semicolor-junk-count", seed);
      g_checks++;
    }
  }
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

#pragma GCC diagnostic pop

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : a TU per fuzz
// file , every main = int run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv)
// with _ being / . the cmake wrapper ( the generated tus/<slug>.cpp )
// calls this face ; the driver rides fuzz_seat_main.hpp . the
// monolith graph_fuzz.hpp keeps the byte-identical campaign .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_fuzz_color_s84_semicolor_round(int argc,
                                                         char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s84_semicolor_round",
      [](fn::fuzz_state_t &st) { fn::s84_semicolor_round(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
