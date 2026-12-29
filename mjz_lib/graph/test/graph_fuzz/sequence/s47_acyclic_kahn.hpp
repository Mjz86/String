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

// the s47 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_sequence_s47_acyclic_kahn_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_sequence_s47_acyclic_kahn_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s47_acyclic_kahn(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s47]\n");
  {
    // 47. the acyclic sequence round : the five Kahn kernels (
    //     sequenced_components , topological_sort_sequenced_components ,
    //     topological_sort_components , topological_sort_waves and the
    //     events variant with the seven callbacks and the early exits )
    //     against the brute wave schedule — on DAGs ( the full schedule )
    //     and on cyclic inputs ( the dequeued prefix , the -1 padding ,
    //     the wave numbers of the dequeued only ) .
    {
      const bool is_dag = g_div.mod(rng(), 2, seed) == 0;
      const uintlen_t sn = uintlen_t(2 + g_div.mod(rng(), 11, seed));
      std::vector<std::vector<uintlen_t>> ssuccs(sn);
      if (is_dag) {
        for (uintlen_t u = 0; u + 1 < sn; ++u) {
          const uintlen_t out = uintlen_t(g_div.mod(rng(), 4, seed));
          for (uintlen_t k = 0; k < out; ++k) {
            const uintlen_t span = sn - u - 1;
            const uintlen_t v = uintlen_t(u + 1 + g_div.mod(rng(), span, seed));
            ssuccs[u].push_back(v);
            if (g_div.mod(rng(), 5, seed) == 0)
              ssuccs[u].push_back(v); // a duplicate edge
          }
        }
      } else {
        for (uintlen_t u = 0; u < sn; ++u) {
          const uintlen_t out = uintlen_t(g_div.mod(rng(), 4, seed));
          for (uintlen_t k = 0; k < out; ++k)
            ssuccs[u].push_back(uintlen_t(g_div.mod(rng(), sn, seed)));
        }
      }
      const auto sf = make_basic_forest<pi_version_v>(ssuccs);
      // the brute Kahn schedule ( the seeds in ascending id order )
      std::vector<uintlen_t> in_deg(sn, 0);
      for (uintlen_t u = 0; u < sn; ++u)
        for (uintlen_t v : ssuccs[u])
          in_deg[v]++;
      std::vector<uintlen_t> bque(sn + 1, 0);
      uintlen_t bhead{};
      uintlen_t btail{};
      for (uintlen_t i = 0; i < sn; ++i) {
        bque[bhead] = i;
        bhead += !in_deg[i];
      }
      std::vector<uintlen_t> wave_of(sn, 0);
      std::vector<uintlen_t> bstarts{};
      uintlen_t bwaves{};
      while (bhead != btail) {
        bwaves++;
        bstarts.push_back(btail);
        const uintlen_t stop = bhead;
        for (uintlen_t qi = btail; qi < stop; ++qi) {
          const uintlen_t u = bque[qi];
          wave_of[u] = bwaves;
          for (uintlen_t v : ssuccs[u])
            if (!--in_deg[v])
              bque[bhead++] = v;
        }
        btail = stop;
      }
      std::vector<uintlen_t> border(bque.begin(),
                                    bque.begin() + intlen_t(btail));
      // sequenced_components : [ wave_of ( n ) , order + -1 pad ]
      {
        const auto [sq, wc] =
            calculate_acyclic_graph_sequenced_components<pi_version_v>(sf);
        if (wc != intlen_t(bwaves))
          fail("acyclic-seq-waves", seed);
        for (uintlen_t i = 0; i < sn; ++i) {
          if (sq[i] != intlen_t(wave_of[i]))
            fail("acyclic-seq-numbers", seed);
          const uintlen_t want = (i < btail) ? bque[i] : uintlen_t(-1);
          if (sq[sn + i] != intlen_t(want))
            fail("acyclic-seq-order", seed);
        }
        g_checks++;
      }
      // topological_sort_sequenced_components : [ wave_of ( n ) , order +
      //     -1 pad ] ( the uintlen_t twin of the sequenced kernel )
      {
        const auto [sq, wc] =
            calculate_acyclic_graph_topological_sort_sequenced_components<
                pi_version_v>(sf);
        if (wc != bwaves)
          fail("acyclic-topo-seq-waves", seed);
        for (uintlen_t i = 0; i < sn; ++i) {
          if (sq[i] != wave_of[i])
            fail("acyclic-topo-seq-numbers", seed);
          const uintlen_t want = (i < btail) ? bque[i] : uintlen_t(-1);
          if (sq[sn + i] != want)
            fail("acyclic-topo-seq-order", seed);
        }
        g_checks++;
      }
      // topological_sort_components : ( order + -1 pad , waves )
      {
        const auto [tq, wc] =
            calculate_acyclic_graph_topological_sort_components<pi_version_v>(
                sf);
        if (wc != bwaves)
          fail("acyclic-topo-waves", seed);
        for (uintlen_t i = 0; i < sn; ++i) {
          const uintlen_t want = (i < btail) ? bque[i] : uintlen_t(-1);
          if (tq[i] != want)
            fail("acyclic-topo-order", seed);
        }
        g_checks++;
      }
      // topological_sort_waves : the forest ( edges = the order , row
      // starts = the wave boundaries )
      {
        const auto wf =
            calculate_acyclic_graph_topological_sort_waves<pi_version_v>(sf);
        if (wf.edge_count() != btail)
          fail("acyclic-waves-edge-count", seed);
        for (uintlen_t i = 0; i < btail; ++i)
          if (wf.edges[i] != border[i])
            fail("acyclic-waves-order", seed);
        if (wf.nodes_index.size() != bstarts.size())
          fail("acyclic-waves-count", seed);
        for (uintlen_t k = 0; k < bstarts.size(); ++k)
          if (wf.nodes_index[k] != bstarts[k])
            fail("acyclic-waves-starts", seed);
        // the rows partition the order
        for (uintlen_t k = 0; k < bstarts.size(); ++k) {
          const uintlen_t beg = bstarts[k];
          const uintlen_t end =
              (k + 1 < bstarts.size()) ? bstarts[k + 1] : btail;
          for (uintlen_t qi = beg; qi < end; ++qi)
            if (wave_of[border[qi]] != k + 1)
              fail("acyclic-waves-row", seed);
        }
        g_checks++;
      }
      // the events variant : the seven callbacks + the early exits
      {
        // the exit plan : exit at the k-th firing of a chosen kind (
        // kind 7 : never ) — the plan counts each kind separately
        const uintlen_t exit_kind = uintlen_t(g_div.mod(rng(), 8, seed));
        const uintlen_t exit_at = uintlen_t(1 + g_div.mod(rng(), 9, seed));
        std::vector<uintlen_t> fired(8, 0);
        auto maybe_exit = [&](uintlen_t kind) noexcept -> bool {
          return kind == exit_kind && ++fired[kind] == exit_at;
        };
        std::vector<uintlen_t> estream{};
        auto rec = [&](uintlen_t tag, uintlen_t a, uintlen_t b, uintlen_t c,
                       uintlen_t d) noexcept {
          estream.push_back(tag);
          estream.push_back(a);
          estream.push_back(b);
          estream.push_back(c);
          estream.push_back(d);
        };
        const auto [eq, ewc] =
            calculate_acyclic_graph_topological_sort_events<pi_version_v>(
                sf,
                [&](edge_id_t<pi_version_v> e, uintlen_t dg) noexcept {
                  rec(0, e.index, e.from, e.to, dg);
                  return maybe_exit(0);
                },
                [&](uintlen_t nd, uintlen_t dg) noexcept {
                  rec(1, nd, dg, 0, 0);
                  return maybe_exit(1);
                },
                [&](uintlen_t nd) noexcept {
                  rec(2, nd, 0, 0, 0);
                  return maybe_exit(2);
                },
                [&](uintlen_t nd, bool early) noexcept {
                  rec(3, nd, early ? uintlen_t(1) : 0, 0, 0);
                  return maybe_exit(3);
                },
                [&](edge_id_t<pi_version_v> e, uintlen_t dg) noexcept {
                  rec(4, e.index, e.from, e.to, dg);
                  return maybe_exit(4);
                },
                [&](uintlen_t w, std::span<const uintlen_t> q) noexcept {
                  rec(5, w, uintlen_t(q.size()), q.front(), q.back());
                  return maybe_exit(5);
                },
                [&](uintlen_t w, std::span<const uintlen_t> q,
                    bool early) noexcept {
                  (void)early;
                  rec(6, w, uintlen_t(q.size()), q.front(), q.back());
                  return maybe_exit(6);
                });
        // the reference walk : the same Kahn schedule with the same
        // callback discipline and the same exit plan . the event encoding
        // is ( tag , a , b , c , d ) — 0 edge_found ( e , from , to ,
        // degree ) , 1 node_found ( node , degree ) , 2 node_entry ,
        // 3 node_exit ( node , early ) , 4 edge_remove ( e , from , to ,
        // degree ) , 5 wave_entry ( w , size , first , last ) ,
        // 6 wave_exit ( w , size , first , last ) .
        std::vector<uintlen_t> wstream{};
        auto wrec = [&](uintlen_t tag, uintlen_t a, uintlen_t b, uintlen_t c,
                        uintlen_t d) noexcept {
          wstream.push_back(tag);
          wstream.push_back(a);
          wstream.push_back(b);
          wstream.push_back(c);
          wstream.push_back(d);
        };
        std::vector<uintlen_t> fired2(8, 0);
        auto wexit = [&](uintlen_t kind) noexcept -> bool {
          return kind == exit_kind && ++fired2[kind] == exit_at;
        };
        uintlen_t rwaves{};
        {
          // the reference starts the degrees at zero : the edge_found
          // phase does the counting ( passing the pre-increment value )
          std::vector<uintlen_t> ideg(sn, 0);
          bool early = false;
          for (uintlen_t u = 0; !early && u < sn; ++u)
            for (uintlen_t ei = 0; !early && ei < ssuccs[u].size(); ++ei) {
              const uintlen_t v = ssuccs[u][ei];
              const uintlen_t dg = ideg[v]++;
              wrec(0, uintlen_t(sf.basic_index_range()[u].i + ei), u, v, dg);
              early = wexit(0);
            }
          std::vector<uintlen_t> que(sn + 1, 0);
          uintlen_t head{};
          uintlen_t tail{};
          for (uintlen_t i = 0; !early && i < sn; ++i) {
            que[head] = i;
            head += !ideg[i];
            wrec(1, i, ideg[i], 0, 0);
            early = wexit(1);
          }
          while (!early && head != tail) {
            rwaves++;
            const uintlen_t beg = tail;
            const uintlen_t stop = head;
            wrec(5, rwaves, stop - beg, que[beg], que[stop - 1]);
            early = wexit(5);
            if (early)
              break;
            tail = stop;
            for (uintlen_t qi = beg; qi < stop; ++qi) {
              const uintlen_t u = que[qi];
              wrec(2, u, 0, 0, 0);
              early = wexit(2);
              if (early)
                break;
              for (uintlen_t ei = 0; !early && ei < ssuccs[u].size(); ++ei) {
                const uintlen_t v = ssuccs[u][ei];
                que[head] = v;
                head += !--ideg[v];
                wrec(4, uintlen_t(sf.basic_index_range()[u].i + ei), u, v,
                     ideg[v]);
                early = wexit(4);
              }
              wrec(3, u, early ? uintlen_t(1) : 0, 0, 0);
              early = wexit(3);
              if (early)
                break;
            }
            wrec(6, rwaves, stop - beg, que[beg], que[stop - 1]);
            early = wexit(6);
            if (early)
              break;
          }
          // the returned order : the dequeued prefix + the -1 padding
          for (uintlen_t i = 0; i < sn; ++i) {
            const uintlen_t want = (i < tail) ? que[i] : uintlen_t(-1);
            if (eq[i] != want)
              fail("acyclic-events-order", seed);
          }
          if (ewc != rwaves)
            fail("acyclic-events-waves", seed);
        }
        if (estream != wstream)
          fail("acyclic-events-stream", seed);
        g_checks++;
      }
      // the degenerate rounds : the empty and the single node graphs
      {
        std::vector<std::vector<uintlen_t>> zero{};
        const auto zf = make_basic_forest<pi_version_v>(zero);
        const auto [zsq, zwc] =
            calculate_acyclic_graph_sequenced_components<pi_version_v>(zf);
        if (!zsq.empty() || zwc)
          fail("acyclic-zero-seq", seed);
        const auto [zq, zwc2] =
            calculate_acyclic_graph_topological_sort_components<pi_version_v>(
                zf);
        if (!zq.empty() || zwc2)
          fail("acyclic-zero-topo", seed);
        const auto zwf =
            calculate_acyclic_graph_topological_sort_waves<pi_version_v>(zf);
        if (zwf.edge_count() || !zwf.nodes_index.empty())
          fail("acyclic-zero-waves", seed);
        // a single node with a self loop : nothing dequeues
        std::vector<std::vector<uintlen_t>> one{{0}};
        const auto of_ = make_basic_forest<pi_version_v>(one);
        const auto [osq, owc] =
            calculate_acyclic_graph_sequenced_components<pi_version_v>(of_);
        if (osq.size() != 2 || osq[0] != 0 || osq[1] != intlen_t(-1) ||
            owc != 0)
          fail("acyclic-one-self-loop", seed);
        // a single isolated node : one wave
        std::vector<std::vector<uintlen_t>> lone{std::vector<uintlen_t>{}};
        const auto lf = make_basic_forest<pi_version_v>(lone);
        const auto [lsq, lwc] =
            calculate_acyclic_graph_sequenced_components<pi_version_v>(lf);
        if (lsq.size() != 2 || lsq[0] != 1 || lsq[1] != 0 || lwc != 1)
          fail("acyclic-one-isolated", seed);
        g_checks++;
      }
    }
  }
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
inline int run_test_graph_fuzz_sequence_s47_acyclic_kahn(int argc,
                                                         char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s47_acyclic_kahn",
      [](fn::fuzz_state_t &st) { fn::s47_acyclic_kahn(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
