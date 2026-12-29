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

// the s59 round of the graph fuzz campaign : the degenerate family
// faces -- the ported families ( s48 - s55 ) meet the shapes their
// random generators never draw : the empty graph ( n == 0 ) , the
// lone node ( n == 1 ) , the junk rows ( targets >= n ride the csr --
// make_basic_forest round trips them and every kernel with a junk
// guard skips them ) and the self loops ( the u -> u arcs the
// undirected contracts must not fold into connectivity ) . the junk
// rows only ever feed the kernels whose own guards exist ( the exact
// sweep , the reducible engine , the transitive reduction , the
// minimum equivalent , the cut brute force + greedy , the prim +
// boruvka forests , the distances family , the euler family , the
// biconnect engine , the blossom and the path cover ) -- kruskal ,
// the stoer-wagner fold , the gomory-hu tree and the flow pair hold
// a clean-rows contract and only ever meet the empty / lone shapes .
// the undirected rows stay symmetric on their real arcs ( the twin
// contract -- euler 's consume says so ) and the dag-contract rows
// stay acyclic ( no self loops beside the junk ) . every face here is
// a hand built shape with an invariant to check -- the shapes
// themselves are the point .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_degenerate_s59_degenerate_family_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_degenerate_s59_degenerate_family_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s59_degenerate_family(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  std::printf("  [s59]\n");
  {
    // the shared shapes : empty , the lone node , the junk / self rows
    // ( every row carries a junk target ( >= n ) , a self loop and at
    // least one real arc -- the ring 0 -> 1 -> 2 -> 3 -> 0 keeps a real
    // cycle in the fold )
    const std::vector<std::vector<uintlen_t>> empty_rows{};
    const std::vector<std::vector<uintlen_t>> lone_rows{{}};
    std::vector<std::vector<uintlen_t>> junk_rows(4);
    junk_rows[0] = {4, 6, 0, 1, 1}; // junk , junk , self , real x2
    junk_rows[1] = {2, 9, 1};       // real , junk , self
    junk_rows[2] = {3, 3};          // real , self
    junk_rows[3] = {0, 5, 3};       // real ( the back arc ) , junk , self
    const auto empty_g = make_basic_forest<pi_version_v>(empty_rows);
    const auto lone_g = make_basic_forest<pi_version_v>(lone_rows);
    const auto junk_g = make_basic_forest<pi_version_v>(junk_rows);
    if (empty_g.node_count() != 0 || empty_g.edge_count() != 0 ||
        lone_g.node_count() != 1 || lone_g.edge_count() != 0)
      fail("degenerate-shapes", seed);

    // ---- the cut family : the empty and lone faces of every entry
    // ( the junk / self rows ride only the brute force + greedy pair
    // -- their own guards skip them ; the stoer-wagner fold and the
    // gomory-hu tree hold the clean-rows contract )
    {
      const std::vector<uint32_t> no_w{};
      if (calculate_global_min_cut_undirected<pi_version_v>(empty_g, no_w)
                  .weight != 0 ||
          calculate_global_min_cut_undirected<pi_version_v>(lone_g, no_w)
                  .weight != 0)
        fail("cut-undirected-degenerate", seed);
      if (calculate_global_min_cut_directed<pi_version_v>(empty_g, no_w)
                  .weight != 0 ||
          calculate_global_min_cut_directed<pi_version_v>(lone_g, no_w)
                  .weight != 0)
        fail("cut-directed-degenerate", seed);
      const auto mc0 =
          calculate_max_cut_bruteforce<pi_version_v>(empty_g, no_w);
      const auto mc1 = calculate_max_cut_bruteforce<pi_version_v>(lone_g, no_w);
      if (mc0.weight != 0 || mc0.side.size() || mc1.weight != 0 ||
          mc1.side.size() != 1)
        fail("cut-brute-degenerate", seed);
      const auto gc0 = calculate_max_cut_greedy<pi_version_v>(empty_g, no_w);
      const auto gc1 = calculate_max_cut_greedy<pi_version_v>(lone_g, no_w);
      if (gc0.weight != 0 || gc0.side.size() || gc1.weight != 0)
        fail("cut-greedy-degenerate", seed);
      const auto gh0 = calculate_gomory_hu_tree<pi_version_v>(empty_g, no_w);
      const auto gh1 = calculate_gomory_hu_tree<pi_version_v>(lone_g, no_w);
      if (gh0.parent.size() || gh1.parent.size() != 1)
        fail("gomory-hu-degenerate", seed);
      // the tree query on the diagonal : u == v answers the identity
      // cut ( zero ) without walking anywhere
      if (gomory_hu_query<pi_version_v>(gh1, 0, 0) != 0)
        fail("gomory-hu-self-query", seed);
      // the brute force + greedy on the junk / self rows : the guards
      // skip them and the real fold answers -- the six real arcs ( the
      // duplicates included ) all cross the 0-2 / 1-3 line
      const std::vector<uint32_t> jw(junk_g.edge_count(), 1);
      const auto jbrute =
          calculate_max_cut_bruteforce<pi_version_v>(junk_g, jw);
      const auto jgreedy = calculate_max_cut_greedy<pi_version_v>(junk_g, jw);
      if (jbrute.weight != 6 || jgreedy.weight < 2 || jgreedy.weight > 6)
        fail("cut-junk-fold", seed);
      // the SIGNED greedy : the negative arc to the placed lower-id
      // node puts a node on side one , the next node 's placed
      // side-one neighbor feeds the w0 arm ( the unsigned faces never
      // grow a side-one neighbor )
      std::vector<std::vector<uintlen_t>> sg_rows(3);
      sg_rows[0] = {};
      sg_rows[1] = {0}; // 1 -> 0 ( w -5 ) : node 0 is placed
      sg_rows[2] = {1}; // 2 -> 1 ( w +3 ) : node 1 is side one
      const auto sg_g = make_basic_forest<pi_version_v>(sg_rows);
      const auto sgreedy = calculate_max_cut_greedy<pi_version_v>(
          sg_g, std::vector<int64_t>{-5, 3});
      if (!sgreedy.side[1])
        fail("cut-signed-greedy-side", seed);
      g_checks++;
    }

    // ---- the mst family : the self loop ( kruskal + prim ) , the
    // empty graph ( prim + boruvka ) and the junk / self guards
    // ( prim + boruvka -- kruskal holds the clean-rows contract )
    {
      const std::vector<uint32_t> no_w{};
      if (calculate_minimum_spanning_forest_prim<pi_version_v>(empty_g, no_w)
                  .edges.size() != 0 ||
          calculate_minimum_spanning_forest_boruvka<pi_version_v>(empty_g, no_w)
                  .edges.size() != 0)
        fail("mst-empty", seed);
      // prim + boruvka : a chain plus a self loop and junk targets --
      // the forest is the chain alone ( their own guards skip the rest )
      std::vector<std::vector<uintlen_t>> chain_rows(3);
      chain_rows[0] = {1, 0, 7};
      chain_rows[1] = {2, 1};
      chain_rows[2] = {2, 8};
      const auto chain_g = make_basic_forest<pi_version_v>(chain_rows);
      // the arc order : [0] 0->1 , [1] self0 , [2] junk , [3] 1->2 ,
      // [4] self1 , [5] self2 , [6] junk
      const std::vector<uint32_t> cw{1, 5, 5, 1, 5, 5, 5};
      if (chain_g.edge_count() != cw.size())
        fail("mst-shape", seed);
      const auto pp =
          calculate_minimum_spanning_forest_prim<pi_version_v>(chain_g, cw);
      const auto bb =
          calculate_minimum_spanning_forest_boruvka<pi_version_v>(chain_g, cw);
      // kruskal holds the clean-rows contract : the same chain with
      // the self loops only ( no junk rides its dsu )
      std::vector<std::vector<uintlen_t>> k_rows(3);
      k_rows[0] = {1, 0};
      k_rows[1] = {2, 1};
      k_rows[2] = {2};
      const auto k_g = make_basic_forest<pi_version_v>(k_rows);
      // the arc order : [0] 0->1 , [1] self0 , [2] 1->2 , [3] self1 ,
      // [4] self2
      const std::vector<uint32_t> kw{1, 5, 3, 5, 5};
      const auto kk =
          calculate_minimum_spanning_forest_kruskal<pi_version_v>(k_g, kw);
      // the prim tie face : the cheaper arc id of an equal weight .
      // the pick order runs 2 ( the 0 -> 2 arc weighs 1 ) then 1 (
      // the 0 -> 1 arc ties 5 with best [ 3 ] ) -- node 2 's 2 -> 3
      // arc ( the LARGER id ) already set best [ 3 ] , node 1 's 1 ->
      // 3 arc ties the weight with the smaller id and takes it -- the
      // symmetric rows ( the undirected contract )
      std::vector<std::vector<uintlen_t>> tie_rows(4);
      tie_rows[0] = {2, 1};
      tie_rows[1] = {0, 3};
      tie_rows[2] = {0, 3};
      tie_rows[3] = {1, 2};
      const auto tie_g = make_basic_forest<pi_version_v>(tie_rows);
      // the arc order : [0] 0->2 , [1] 0->1 , [2] 1->0 , [3] 1->3 ,
      // [4] 2->0 , [5] 2->3 , [6] 3->1 , [7] 3->2 -- the weights
      // [1, 5, 1, 5, 1, 5, 5, 5]
      const auto tt = calculate_minimum_spanning_forest_prim<pi_version_v>(
          tie_g, std::vector<uint32_t>{1, 5, 1, 5, 1, 5, 5, 5});
      if (tt.edges.size() != 3 || tt.total != 11)
        fail("mst-prim-tie", seed);
      if (pp.edges.size() != 2 || pp.total != 2 || bb.edges.size() != 2 ||
          bb.total != 2 || kk.edges.size() != 2 || kk.total != 4)
        fail("mst-chain-self-junk", seed);
      g_checks++;
    }

    // ---- the distances family : the junk entry ( >= n : the dag
    // sweep settles every node unreached ) and the junk row targets
    // ( every guard skips them , the real chain answers )
    {
      uintlen_t settles = 0;
      // the callbacks ride named closures : the SAME instantiation
      // walks the junk face AND a live entry ( the junk-only face
      // keeps the kernel 's whole relax walk dark ) .
      auto unit_w = [](edge_id_t<pi_version_v>) noexcept { return int64_t(1); };
      auto on_settle = [&](uintlen_t, int64_t) noexcept { settles++; };
      calculate_dag_shortest_paths_events<pi_version_v>(4, junk_g, unit_w,
                                                        on_settle);
      if (settles != 4)
        fail("distances-junk-entry-settles-all", seed);
      // the live chain on the same closures : every node settles at
      // its chain distance ( the relax arms of this instantiation ;
      // the rows stay CLEAN -- the dag kernel 's kahn face holds the
      // clean-rows contract , the junk targets ride the other
      // distances faces below ) .
      {
        std::vector<std::vector<uintlen_t>> r_rows(4);
        r_rows[0] = {1};
        r_rows[1] = {2};
        r_rows[2] = {3};
        r_rows[3] = {};
        const auto r_g = make_basic_forest<pi_version_v>(r_rows);
        settles = 0;
        const auto rdd = calculate_dag_shortest_paths_events<pi_version_v>(
            0, r_g, unit_w, on_settle);
        if (rdd.size() != 4 || rdd[1] != 1 || rdd[2] != 2 || rdd[3] != 3 ||
            settles != 4)
          fail("distances-dag-live-relax", seed);
        g_checks++;
      }
      std::vector<std::vector<uintlen_t>> d_rows(4);
      d_rows[0] = {1, 4};
      d_rows[1] = {2, 9};
      d_rows[2] = {3};
      d_rows[3] = {};
      const auto d_g = make_basic_forest<pi_version_v>(d_rows);
      // the dag kernel walks the acyclic sequenced components ( the
      // shared kahn face holds the clean-rows contract ) -- its row
      // gets the plain chain
      std::vector<std::vector<uintlen_t>> c_rows(4);
      c_rows[0] = {1};
      c_rows[1] = {2};
      c_rows[2] = {3};
      c_rows[3] = {};
      const auto c_g = make_basic_forest<pi_version_v>(c_rows);
      const auto dd = calculate_dag_shortest_paths<pi_version_v>(
          0, c_g, std::vector<int64_t>(c_g.edge_count(), 1));
      if (dd.size() != 4 || dd[1] != 1 || dd[2] != 2 || dd[3] != 3)
        fail("distances-dag-chain", seed);
      const auto ap = calculate_all_pairs_shortest_paths<pi_version_v>(
          d_g, std::vector<int64_t>(d_g.edge_count(), 1));
      if (ap.dist.size() != 16 || ap.dist[0 * 4 + 3] != 3)
        fail("all-pairs-junk-targets", seed);
      const auto ec = calculate_eccentricities_unweighted<pi_version_v>(d_g);
      if (ec.eccentricity.size() != 4 || ec.eccentricity[0] != 3)
        fail("eccentricities-junk-targets", seed);
      // the maybe-negative face on the same rows ( the plain rounds
      // and the poison sweep walk the same guards )
      const auto bf = calculate_shortest_path_maybe_negative<pi_version_v>(
          0, d_g, std::vector<int64_t>(d_g.edge_count(), 1));
      if (bf.dist.size() != 4 || bf.dist[3] != 3 || bf.has_negative_cycle)
        fail("bellman-junk-targets", seed);
      // the junk entry ( >= n ) : every node answers unreached , the
      // negative witness stays empty
      const auto bf_bad = calculate_shortest_path_maybe_negative<pi_version_v>(
          4, d_g, std::vector<int64_t>(d_g.edge_count(), 1));
      if (bf_bad.has_negative_cycle)
        fail("bellman-junk-entry-negative", seed);
      for (uintlen_t u = 0; u < 4; ++u)
        if (bf_bad.dist[u] <= -int64_t(0x3f3f3f3f))
          fail("bellman-junk-entry-poisoned", seed);
      g_checks++;
      g_checks++;
    }

    // ---- the euler family : the undirected rows stay symmetric on
    // the real arcs ( the twin contract ) and carry the junk beside
    // them ( the guards skip junk without eating a twin ) ; the
    // directed rows take junk AND self loops ( the degree sweep
    // walks them , the cursor walk follows them ) . the odd degree
    // answers nothing ( the circuit bail )
    {
      std::vector<std::vector<uintlen_t>> u_rows(4);
      u_rows[0] = {1, 3, 5};
      u_rows[1] = {2, 0};
      u_rows[2] = {1, 3, 8};
      u_rows[3] = {0, 2};
      const auto u_g = make_basic_forest<pi_version_v>(u_rows);
      const auto circ =
          calculate_eulerian_circuit_undirected<pi_version_v>(u_g);
      if (!circ.ok || circ.edges.size() != 4)
        fail("euler-undirected-junk-walk", seed);
      // the odd degree bail : both ends of the 3-0 pair lose their
      // arcs ( the symmetric path ) , the circuit answers nothing
      u_rows[0] = {1, 5};
      u_rows[3] = {2};
      const auto u2_g = make_basic_forest<pi_version_v>(u_rows);
      if (calculate_eulerian_circuit_undirected<pi_version_v>(u2_g).ok)
        fail("euler-odd-degree-bail", seed);
      // the directed faces on the junk / self rows ( the degree sweep
      // and the cursor walk carry their own guards ) : the ring 0 -> 1
      // -> 2 -> 0 with one self loop each rides beside the junk
      std::vector<std::vector<uintlen_t>> dr_rows(3);
      dr_rows[0] = {1, 0, 4};
      dr_rows[1] = {2, 1};
      dr_rows[2] = {0, 2, 9};
      const auto dr_g = make_basic_forest<pi_version_v>(dr_rows);
      const auto dc = calculate_eulerian_circuit_directed<pi_version_v>(dr_g);
      if (!dc.ok || dc.edges.size() != 6)
        fail("euler-directed-junk-walk", seed);
      const auto dp = calculate_eulerian_path_directed<pi_version_v>(dr_g);
      if (!dp.ok || dp.edges.size() != 6)
        fail("euler-directed-path-junk", seed);
      const auto up = calculate_eulerian_path_undirected<pi_version_v>(u_g);
      (void)up;
      // the directed path family : the real start ( out = in + 1 )
      // and end ( in = out + 1 ) beside the junk and the self loops
      std::vector<std::vector<uintlen_t>> p_rows(3);
      p_rows[0] = {1, 0, 5};
      p_rows[1] = {2, 1};
      p_rows[2] = {4, 2};
      const auto p_g = make_basic_forest<pi_version_v>(p_rows);
      const auto rp = calculate_eulerian_path_directed<pi_version_v>(p_g);
      if (!rp.ok || rp.edges.size() != 5)
        fail("euler-directed-real-path", seed);
      // the two starts bail ( two chains , two heads )
      std::vector<std::vector<uintlen_t>> q_rows(4);
      q_rows[0] = {1};
      q_rows[1] = {};
      q_rows[2] = {3};
      q_rows[3] = {};
      if (calculate_eulerian_path_directed<pi_version_v>(
              make_basic_forest<pi_version_v>(q_rows))
              .ok)
        fail("euler-path-two-starts", seed);
      // the two ends bail ( a second node with in = out + 1 )
      std::vector<std::vector<uintlen_t>> r_rows(3);
      r_rows[0] = {1, 2};
      r_rows[1] = {};
      r_rows[2] = {};
      if (calculate_eulerian_path_directed<pi_version_v>(
              make_basic_forest<pi_version_v>(r_rows))
              .ok)
        fail("euler-path-two-ends", seed);
      // the too-far imbalance bail ( the difference is 2 , not 1 )
      std::vector<std::vector<uintlen_t>> t_rows(2);
      t_rows[0] = {1, 1};
      t_rows[1] = {};
      if (calculate_eulerian_path_directed<pi_version_v>(
              make_basic_forest<pi_version_v>(t_rows))
              .ok)
        fail("euler-path-far-imbalance", seed);
      // the two-piece circuit bail ( balanced degrees , two pieces )
      std::vector<std::vector<uintlen_t>> u2_rows(4);
      u2_rows[0] = {1, 4};
      u2_rows[1] = {0, 5};
      u2_rows[2] = {3, 8};
      u2_rows[3] = {2, 7};
      if (calculate_eulerian_circuit_directed<pi_version_v>(
              make_basic_forest<pi_version_v>(u2_rows))
              .ok)
        fail("euler-circuit-two-pieces", seed);
      // the edgeless undirected circuit ( the canonical start 0 )
      std::vector<std::vector<uintlen_t>> e2_rows(2);
      e2_rows[0] = {6};
      e2_rows[1] = {9};
      const auto edgeless = calculate_eulerian_circuit_undirected<pi_version_v>(
          make_basic_forest<pi_version_v>(e2_rows));
      if (!edgeless.ok || edgeless.edges.size())
        fail("euler-edgeless-circuit", seed);
      // the directed path one-piece bail : the balanced cycle beside
      // the real start-end chain ( one start , one end , two pieces )
      std::vector<std::vector<uintlen_t>> p2_rows(4);
      p2_rows[0] = {1};
      p2_rows[1] = {0};
      p2_rows[2] = {3};
      p2_rows[3] = {};
      if (calculate_eulerian_path_directed<pi_version_v>(
              make_basic_forest<pi_version_v>(p2_rows))
              .ok)
        fail("euler-path-two-pieces", seed);
      // the undirected path one-piece bail : the odd pair beside the
      // even triangle ( exactly two odd degrees , two pieces )
      std::vector<std::vector<uintlen_t>> p3_rows(5);
      p3_rows[0] = {1};
      p3_rows[1] = {0};
      p3_rows[2] = {3, 4};
      p3_rows[3] = {2, 4};
      p3_rows[4] = {2, 3};
      if (calculate_eulerian_path_undirected<pi_version_v>(
              make_basic_forest<pi_version_v>(p3_rows))
              .ok)
        fail("euler-undirected-path-two-pieces", seed);
      // the odd undirected path ( exactly two odd degrees )
      std::vector<std::vector<uintlen_t>> v_rows(4);
      v_rows[0] = {1, 6};
      v_rows[1] = {0, 2};
      v_rows[2] = {1, 3, 8};
      v_rows[3] = {2};
      const auto op = calculate_eulerian_path_undirected<pi_version_v>(
          make_basic_forest<pi_version_v>(v_rows));
      if (!op.ok || op.edges.size() != 3)
        fail("euler-odd-path", seed);
      // the three-plus odd bail
      std::vector<std::vector<uintlen_t>> w_rows(4);
      w_rows[0] = {1, 2, 3, 9};
      w_rows[1] = {0};
      w_rows[2] = {0};
      w_rows[3] = {0};
      if (calculate_eulerian_path_undirected<pi_version_v>(
              make_basic_forest<pi_version_v>(w_rows))
              .ok)
        fail("euler-many-odd", seed);
      g_checks++;
    }

    // ---- the biconnect family : the symmetric rows plus the junk /
    // self arcs through the full engine ( the dfs guard , the twin
    // mirror and the touch counter all skip them ) and the empty
    // k-cores face
    {
      std::vector<std::vector<uintlen_t>> b_rows(4);
      b_rows[0] = {1, 2, 0, 6};
      b_rows[1] = {0, 2, 1};
      b_rows[2] = {1, 0, 3, 2};
      b_rows[3] = {2, 3, 8};
      const auto b_g = make_basic_forest<pi_version_v>(b_rows);
      const auto bcc = calculate_biconnectivity<pi_version_v>(b_g);
      // the real fold : the triangle 0-1-2 is one piece , the pair
      // 2 -> 3 is a bridge ( both its arcs )
      if (bcc.bcc_count != 2)
        fail("biconnect-junk-fold", seed);
      uintlen_t bridges = 0;
      for (uintlen_t e = 0; e < b_g.edge_count(); ++e)
        bridges += bcc.is_bridge_edge[e] ? 1 : 0;
      if (bridges != 2)
        fail("biconnect-junk-bridges", seed);
      if (calculate_k_cores<pi_version_v>(b_g).size() != 4)
        fail("k-cores-shape", seed);
      if (calculate_k_cores<pi_version_v>(empty_g).size())
        fail("k-cores-empty", seed);
      // the one-way arc : 0 -> 2 is a forward arc whose twin is
      // missing -- the mirror leaves it unassigned and the touch
      // counter skips it ( the c == none face )
      std::vector<std::vector<uintlen_t>> ow_rows(3);
      ow_rows[0] = {1, 2};
      ow_rows[1] = {2};
      ow_rows[2] = {};
      const auto ow_g = make_basic_forest<pi_version_v>(ow_rows);
      const auto ow = calculate_biconnectivity<pi_version_v>(ow_g);
      if (ow.bcc_count != 2 || ow.bcc_of_edge[1] != uintlen_t(-1))
        fail("biconnect-one-way-arc", seed);
      g_checks++;
    }

    // ---- the matching family : the empty bipartite spaces ( the
    // layered kernel answers the empty matching ) , the empty general
    // graph , the junk slots ( the path cover feeds the none_v rows )
    // and the min path cover itself ( a runtime caller at last -- the
    // instantiate gate is consteval and counts for nothing here )
    {
      uintlen_t aug_fired = 0;
      // the named closures : the empty spaces AND a live 2x2 board
      // ride ONE instantiation ( the empty-only faces keep the whole
      // augmenting walk dark ) .
      auto no_edge = [](uintlen_t, uintlen_t) noexcept { return uintlen_t(0); };
      auto no_cap = [](uintlen_t) noexcept { return uintlen_t(0); };
      auto on_aug = [&](uintlen_t, uintlen_t) noexcept { aug_fired++; };
      if (calculate_maximum_bipartite_matching_events<pi_version_v>(
              0, 3, no_edge, no_cap, on_aug)
              .size ||
          calculate_maximum_bipartite_matching_events<pi_version_v>(
              3, 0, no_edge, no_cap, on_aug)
              .size)
        fail("bipartite-empty", seed);
      // the empty spaces never augment : the stream must stay silent
      if (aug_fired)
        fail("bipartite-empty-silent-augment", seed);
      {
        // the live board on the same closures : left 0 's slot 0 ->
        // right 0 , left 1 's slot 0 -> right 1 -- two augmenting
        // walks , both matched .
        auto slot_to = [](uintlen_t l, uintlen_t) noexcept -> uintlen_t {
          return l;
        };
        auto one_slot = [](uintlen_t) noexcept { return uintlen_t(1); };
        const auto live =
            calculate_maximum_bipartite_matching_events<pi_version_v>(
                2, 2, slot_to, one_slot, on_aug);
        if (live.size != 2 || aug_fired != 2)
          fail("bipartite-live-augments", seed);
        if (live.right_of_left[0] != 0 || live.right_of_left[1] != 1)
          fail("bipartite-live-pairs", seed);
        g_checks++;
      }
      if (calculate_maximum_matching<pi_version_v>(empty_g).size != 0 ||
          calculate_maximum_matching<pi_version_v>(empty_g).mate.size() != 0)
        fail("general-matching-empty", seed);
      // the blossom on the junk / self rows : the guards skip them ,
      // the real ring 's fold answers the 2 pairs
      std::vector<std::vector<uintlen_t>> m_rows(4);
      m_rows[0] = {1, 3, 0, 7};
      m_rows[1] = {9, 0, 2, 1};
      m_rows[2] = {7, 1, 3, 2};
      m_rows[3] = {2, 0, 3};
      const auto m_g = make_basic_forest<pi_version_v>(m_rows);
      if (calculate_maximum_matching<pi_version_v>(m_g).size != 2)
        fail("general-matching-junk-fold", seed);
      // the min path cover on the junk / self rows : the kernel 's
      // own callback drops the junk / self slots ( the none_v face of
      // the layered walk ) and the cover stays the chain 's
      std::vector<std::vector<uintlen_t>> c_rows(4);
      c_rows[0] = {1, 0, 5};
      c_rows[1] = {2, 1};
      c_rows[2] = {3, 2};
      c_rows[3] = {6, 3};
      const auto c_g = make_basic_forest<pi_version_v>(c_rows);
      const auto cov = calculate_minimum_path_cover_dag<pi_version_v>(c_g);
      if (cov.paths.node_count() != 1 || cov.succ_of[0] != 1 ||
          cov.succ_of[1] != 2 || cov.succ_of[2] != 3 ||
          cov.succ_of[3] != uintlen_t(-1))
        fail("path-cover-junk-self", seed);
      g_checks++;
    }

    // ---- the flow family : the degenerate endpoints ( the source is
    // the sink , the junk node is either end -- dinic answers the
    // empty flow before any arc is walked ) and the caller 's limit
    // met at once ( the zero limit on a live path : the bottleneck
    // dies before any push ) . the flow pair holds the clean-rows
    // contract -- only the arcs-free degenerate shapes ever meet it
    {
      const std::vector<uint32_t> no_c{};
      if (calculate_maximum_flow<pi_version_v>(0, 0, lone_g, no_c).flow != 0 ||
          calculate_maximum_flow<pi_version_v>(0, 5, lone_g, no_c).flow != 0)
        fail("max-flow-degenerate", seed);
      if (calculate_st_min_cut<pi_version_v>(0, 0, lone_g, no_c).weight != 0)
        fail("st-cut-degenerate", seed);
      std::vector<std::vector<uintlen_t>> f_rows(3);
      f_rows[0] = {1};
      f_rows[1] = {2};
      f_rows[2] = {};
      const auto f_g = make_basic_forest<pi_version_v>(f_rows);
      const std::vector<uint32_t> fc{5, 5};
      const std::vector<int64_t> fo{1, 1};
      const auto mcf0 =
          calculate_min_cost_flow<pi_version_v>(0, 2, f_g, fc, fo, 0);
      if (mcf0.flow != 0 || mcf0.cost != 0)
        fail("min-cost-zero-limit", seed);
      const auto mcf1 =
          calculate_min_cost_flow<pi_version_v>(0, 2, f_g, fc, fo);
      if (mcf1.flow != 5 || mcf1.cost != 10)
        fail("min-cost-path-answer", seed);
      g_checks++;
    }

    // ---- the rmas family : the empty graph ( every kernel answers
    // nothing ) , the junk targets ( the exact sweep , the reducible
    // engine , the transitive reduction and the minimum equivalent
    // all skip them ) and the self loops ( the reducible engine marks
    // them globally and the kahn emit says so )
    {
      const std::vector<uint32_t> no_w{};
      if (calculate_minimum_feedback_arc_set<pi_version_v>(empty_g, no_w)
                  .total_weight != 0 ||
          calculate_transitive_reduction_dag<pi_version_v>(empty_g)
              .keep_edges.size() ||
          calculate_minimum_equivalent_arc_set<pi_version_v>(empty_g)
              .keep_edges.size())
        fail("rmas-empty", seed);
      const auto rstd0 =
          calculate_minimum_feedback_arc_set_reducible<pi_version_v>(0, empty_g,
                                                                     no_w);
      if (!rstd0.reducible || rstd0.removed_arcs.size() || rstd0.order.size())
        fail("rmas-reducible-empty", seed);
      // the exact sweep on the junk / self rows : every self loop is
      // its own cycle ( one arc of it must go ) and the big ring
      // breaks at its cheapest shared arc -- the three loops ( 1
      // each ) plus the 7 break . the 13 arcs : [ junk , junk ,
      // self , 0->1 , 0->1 , 1->2 , junk , self , 2->3 , 2->3 ,
      // 3->0 , junk , self ]
      const std::vector<uint32_t> rw{1, 1, 1, 3, 7, 7, 1, 1, 7, 7, 7, 1, 1};
      if (rw.size() != junk_g.edge_count())
        fail("rmas-shape", seed);
      const auto exact =
          calculate_minimum_feedback_arc_set<pi_version_v>(junk_g, rw);
      if (exact.total_weight != 10 || exact.removed_arcs.size() != 4)
        fail("rmas-exact-junk-fold", seed);
      // the transitive reduction + the minimum equivalent : both
      // walk the acyclic sequenced components / the condensation ( the
      // clean-rows contracts ) -- the chain alone
      std::vector<std::vector<uintlen_t>> t_rows(4);
      t_rows[0] = {1};
      t_rows[1] = {2};
      t_rows[2] = {3};
      t_rows[3] = {};
      const auto t_g = make_basic_forest<pi_version_v>(t_rows);
      if (calculate_transitive_reduction_dag<pi_version_v>(t_g)
              .keep_edges.size() != 3)
        fail("transitive-reduction-junk-fold", seed);
      if (calculate_minimum_equivalent_arc_set<pi_version_v>(t_g)
              .keep_edges.size() != 3)
        fail("min-equivalent-junk-fold", seed);
      // the reducible engine on the chain + self loops + junk : the
      // self loops ride the global answer ( rm marks them , the
      // no-header kahn emit walks them out ) and the junk never joins
      // a region
      std::vector<std::vector<uintlen_t>> s_rows(4);
      s_rows[0] = {1, 0, 5};
      s_rows[1] = {2, 1};
      s_rows[2] = {3, 2};
      s_rows[3] = {3};
      const auto s_g = make_basic_forest<pi_version_v>(s_rows);
      const auto rstd =
          calculate_minimum_feedback_arc_set_reducible<pi_version_v>(
              0, s_g, std::vector<uint32_t>(s_g.edge_count(), 1));
      // the removed set : the four self loops ( the chain holds no
      // header -- the no-region kahn path emits the global answer )
      if (!rstd.reducible || rstd.order.size() != 4 ||
          rstd.removed_arcs.size() != 4 || rstd.total_weight != 4)
        fail("rmas-reducible-self-junk", seed);
      g_checks++;
    }

    // ---- the bdeps arena discipline : the direct drive . seven
    // unforced pushes grow the implicit 8-cap block , the forced
    // push ( the reserved extra-later face of make_edges ) meets the
    // standing capacity -- the shrink guard answers ( the same
    // machinery every driver rides , driven the way the drivers do )
    {
      base_edge_connections_list_t<pi_version_v> arena{};
      typename base_edge_connections_list_t<pi_version_v>::edges_ids_t node{};
      for (uintlen_t i = 0; i < 7; ++i)
        arena.edge_list_push_back(node, i, false);
      if (node.connection_count() != 7)
        fail("bdeps-arena-count", seed);
      arena.edge_list_push_back(node, 7, true);
      if (node.connection_count() != 8)
        fail("bdeps-arena-forced-count", seed);
      arena.edge_reserve_all(7);
      typename base_edge_connections_list_t<pi_version_v>::edges_ids_t node2{};
      for (uintlen_t i = 0; i < 9; ++i)
        arena.edge_list_push_back(node2, i, false);
      if (node2.connection_count() != 9)
        fail("bdeps-arena-flip-count", seed);
      g_checks++;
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
inline int run_test_graph_fuzz_degenerate_s59_degenerate_family(int argc,
                                                                char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s59_degenerate_family",
      [](fn::fuzz_state_t &st) { fn::s59_degenerate_family(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
