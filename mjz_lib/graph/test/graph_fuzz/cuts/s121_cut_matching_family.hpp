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
SOFTWARE.*/

// s121_cut_matching_family.hpp -- THE CUT+MATCHING FAMILY ROUND ( the s121
// worklist ) : the opt trio driven face by face over tiny random boards --
// opt/cut.hpp ( the stoer-wagner global undirected min cut , the directed
// sweep , the max-cut pair : the exact 2^n face + the greedy witness , the
// gusfield gomory-hu tree + its query , the picard maximum-weight closure ,
// events faces + their plain range twins ) , opt/matching.hpp ( the shared
// alternating walk bipartite_augmenting_walk_ driven directly under my own
// kuhn policy , the hopcroft-karp + kuhn engines , konig 's cover , the
// blossom kernel blossom_solve_ driven directly + its events + plain faces ,
// the dag path cover ) , opt/biconnect.hpp ( the low-link kernel
// biconnect_dfs_ driven directly + my own twin mirror + touch sweep , the
// events kernel + the plain / bridges / articulation faces , the k-core
// peel pair ) -- every answer against a plain-C++ brute mirror :
// ( s121a ) the undirected global min cut -- events + plain vs the brute
//   split enumeration ( each u < v arc once ) , the phase stream ( n-1
//   phases , the stream 's minimum == the answer ) , the side realizes ;
// ( s121b ) the directed global min cut -- events + plain vs the brute
//   partition enumeration , the candidate stream ( 2 ( n-1 ) ) , the side
//   realizes ;
// ( s121c ) the max-cut pair -- the exact face vs my own pinned-node
//   enumeration , the greedy events + plain vs the local-optimality +
//   half-optimum witnesses , the junk-arc face ( both faces skip ) ;
// ( s121d ) the gomory-hu pair -- events + plain twins , the tree-edge
//   stream ( n-1 triples , each the final tree 's own row ) , every pair
//   query vs the brute pair cut , the junk-arc face ;
// ( s121e ) the closure -- events + plain vs the subset enumeration over
//   the st cfg rows , the closure + weight-sum validity , the junk-arc +
//   the all-negative faces ;
// ( s121f ) the bipartite engines -- hopcroft-karp + kuhn ( events + plain
//   twins ) vs the exact recursive oracle , the augment-stream legality ,
//   the junk-slot face ;
// ( s121g ) the shared walk driven directly -- my own kuhn driver ( my
//   once-visited policy , my scratch buffers ) vs the same oracle , the
//   junk-slot face ;
// ( s121h ) konig 's cover -- the duality ( the cover size == the matching
//   ) , every edge covered , the brute subset minimum , the junk-slot face ;
// ( s121i ) the blossoms -- events + plain + the detail kernel vs the
//   exact recursive oracle ( the <= 10 node boards ) , the mate validity ,
//   the junk-arc face ;
// ( s121j ) the dag path cover -- the count vs n - ( the brute split
//   matching ) , the partition + arc-membership validity , the self-loop +
//   junk-slot face ;
// ( s121k ) the biconnect round -- the detail dfs + my own twin mirror +
//   touch sweep , the events + plain + bridges + articulation + k-core
//   faces : bridges vs the removal definition , articulation vs the
//   removal definition , the bcc partition vs the simple-cycle oracle (
//   the parallel-edge 2-cycle rule included ) , the k-cores vs my own
//   definitional peel -- the parallel-edge + self-loop + junk-arc faces ;
// ( s121l ) the degenerate boards -- the empty board , the lone node with
//   its self loop , the tree , the complete graph , the disconnected pair
//   of islands -- the three families rerun over each shape .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_cuts_s121_cut_matching_family_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_cuts_s121_cut_matching_family_FILE_

#include "../../../opt/biconnect.hpp"
#include "../../../opt/cut.hpp"
#include "../../../opt/matching.hpp"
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
using namespace mjz::graph_ns::opt_ns;

static void s121_cut_matching_family(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  std::printf("  [s121]\n");

  // ---- the shared exact oracles ( the plain-C++ brute mirrors ) ----
  // the bipartite maximum matching : the first unmatched left either
  // skips or pairs each candidate right in its row ( junk slots never
  // match -- r >= right_count is the caller 's own skip )
  auto bip_brute = [](uintlen_t nl, uintlen_t nr,
                      const std::vector<std::vector<uintlen_t>> &rows) {
    std::vector<uint8_t> rused((size_t)(nr), 0);
    std::function<uintlen_t(uintlen_t)> rec = [&](uintlen_t li) -> uintlen_t {
      if (li >= nl)
        return 0;
      uintlen_t best = rec(li + 1);
      for (uintlen_t r : rows[li]) {
        if (r >= nr || rused[r])
          continue;
        rused[r] = 1;
        const uintlen_t sub = 1 + rec(li + 1);
        rused[r] = 0;
        if (sub > best)
          best = sub;
      }
      return best;
    };
    return rec(0);
  };
  // the general maximum matching : the lowest unmatched vertex either
  // stays unmatched or pairs each unmatched neighbor
  auto match_brute = [](uintlen_t nn,
                        const std::vector<std::vector<uintlen_t>> &und) {
    std::vector<uint8_t> mated((size_t)(nn), 0);
    std::function<uintlen_t()> rec = [&]() -> uintlen_t {
      uintlen_t v = 0;
      while (v < nn && mated[v])
        ++v;
      if (v == nn)
        return 0;
      mated[v] = 1;
      const uintlen_t best = rec();
      mated[v] = 0;
      uintlen_t with_pair = 0;
      for (uintlen_t u : und[v]) {
        if (u >= nn || u == v || mated[u])
          continue;
        mated[u] = 1;
        mated[v] = 1;
        const uintlen_t sub = 1 + rec();
        mated[u] = 0;
        mated[v] = 0;
        if (sub > with_pair)
          with_pair = sub;
      }
      return best > with_pair ? best : with_pair;
    };
    return rec();
  };

  // ---- the blossom round ( shared by the main draw + the degenerate
  // boards ) : the events face + the plain twin + the detail kernel
  // blossom_solve_ driven directly vs the exact oracle ----
  auto blossom_round = [&](const std::vector<std::vector<uintlen_t>> &rows) {
    const uintlen_t gn = uintlen_t(rows.size());
    const uintlen_t brute_g = match_brute(gn, rows);
    const auto gg = make_basic_forest<pi_version_v>(rows);
    // the legality board : the arcs that exist ( junk + self loops off )
    std::vector<std::vector<uint8_t>> adjm((size_t)(gn),
                                           std::vector<uint8_t>(size_t(gn), 0));
    for (uintlen_t u = 0; u < gn; ++u)
      for (uintlen_t v : rows[u])
        if (v < gn && v != u)
          adjm[u][v] = 1;
    uintlen_t evts = 0, bad = 0;
    const auto bm = calculate_maximum_matching_events<pi_version_v>(
        gg, [&](uintlen_t a, uintlen_t b) noexcept {
          ++evts;
          if (a >= gn || b >= gn || a == b || !adjm[a][b])
            ++bad;
        });
    const auto bmp = calculate_maximum_matching<pi_version_v>(gg);
    std::vector<uintlen_t> mate{};
    opt_ns::detail::blossom_solve_<pi_version_v>(
        gg, mate, [](uintlen_t, uintlen_t) noexcept {});
    if (bm.size != brute_g || bmp.size != brute_g)
      fail("blossom-size-vs-brute", seed);
    if (bmp.mate != bm.mate || mate != bm.mate)
      fail("blossom-twins", seed);
    if (bad || evts < bm.size)
      fail("blossom-augment-stream", seed);
    {
      uintlen_t paired = 0;
      bool ok = bm.mate.size() == gn;
      for (uintlen_t u = 0; u < gn && ok; ++u) {
        const uintlen_t m = bm.mate[u];
        if (m == none_v)
          continue;
        ++paired;
        ok = m < gn && m != u && bm.mate[m] == u && adjm[u][m];
      }
      if (!ok || paired != 2 * bm.size)
        fail("blossom-mate-valid", seed);
    }
    g_checks += 5;
    // the junk-arc face : one-sided out-of-range targets skip , the
    // cardinality unmoved
    if (gn) {
      std::vector<std::vector<uintlen_t>> jrows = rows;
      for (uintlen_t u = 0; u < gn; ++u)
        if (g_div.mod(rng(), 3, seed) == 0)
          jrows[u].push_back(gn + 1 + g_div.mod(rng(), 3, seed));
      const auto jg = make_basic_forest<pi_version_v>(jrows);
      const auto jbm = calculate_maximum_matching_events<pi_version_v>(
          jg, [](uintlen_t, uintlen_t) noexcept {});
      if (jbm.size != brute_g)
        fail("blossom-junk-arcs", seed);
      g_checks++;
    }
  };

  // ---- the biconnect round ( shared by the main draw + the degenerate
  // boards ) : the detail dfs biconnect_dfs_ driven directly + my own
  // twin mirror + touch sweep , the events + plain + bridges +
  // articulation + k-core faces , the removal / cycle / peel oracles ,
  // the junk-arc face ----
  auto bicon_round = [&](const std::vector<std::vector<uintlen_t>> &rows,
                         const std::vector<std::vector<uintlen_t>> &por,
                         const std::vector<pair_t<uintlen_t, uintlen_t>>
                             &pairs) {
    const uintlen_t bn = uintlen_t(rows.size());
    const uintlen_t ins = uintlen_t(pairs.size());
    const auto g = make_basic_forest<pi_version_v>(rows);
    const uintlen_t arcs = g.edge_count();
    auto eids = g.edge_range();
    // the key table : every instance of one unordered pair shares a key
    // ( the 2-cycle rule ) ; madj is the merged unique adjacency
    std::vector<pair_t<uintlen_t, uintlen_t>> keys{};
    std::vector<uintlen_t> key_of_ins(ins, uintlen_t(-1)), first_of_key{};
    std::vector<std::vector<uintlen_t>> madj(bn);
    for (uintlen_t i = 0; i < ins; ++i) {
      const uintlen_t lo =
          pairs[i].first < pairs[i].second ? pairs[i].first : pairs[i].second;
      const uintlen_t hi =
          pairs[i].first < pairs[i].second ? pairs[i].second : pairs[i].first;
      const pair_t<uintlen_t, uintlen_t> key{lo, hi};
      uintlen_t kid = 0;
      while (kid < keys.size() && !(keys[kid] == key))
        ++kid;
      if (kid == keys.size()) {
        keys.push_back(key);
        first_of_key.push_back(i);
        madj[lo].push_back(hi);
        madj[hi].push_back(lo);
      }
      key_of_ins[i] = kid;
    }
    // the instance adjacency + the component counter ( one instance off )
    std::vector<std::vector<uintlen_t>> iadj(bn);
    for (uintlen_t i = 0; i < ins; ++i) {
      iadj[pairs[i].first].push_back(i);
      iadj[pairs[i].second].push_back(i);
    }
    const auto comps_skip = [&](uintlen_t skip) {
      std::vector<uint8_t> vis((size_t)(bn), 0);
      uintlen_t cc = 0;
      for (uintlen_t s = 0; s < bn; ++s) {
        if (vis[s])
          continue;
        ++cc;
        vis[s] = 1;
        std::vector<uintlen_t> work{s};
        while (!work.empty()) {
          const uintlen_t u = work.back();
          work.pop_back();
          for (uintlen_t ii : iadj[u]) {
            if (ii == skip)
              continue;
            const uintlen_t v =
                pairs[ii].first == u ? pairs[ii].second : pairs[ii].first;
            if (!vis[v]) {
              vis[v] = 1;
              work.push_back(v);
            }
          }
        }
      }
      return cc;
    };
    const uintlen_t base_cc = comps_skip(uintlen_t(-1));
    // the bridge oracle : deleting the instance grows the component count
    std::vector<char> want_bridge(ins, 0);
    for (uintlen_t i = 0; i < ins; ++i)
      want_bridge[i] = char(comps_skip(i) > base_cc);
    // the articulation oracle : deleting the node , the REST 's count
    // grows ( the isolated vertices ride along -- nobody 's glue )
    std::vector<char> want_art(bn, 0);
    for (uintlen_t x = 0; x < bn; ++x) {
      std::vector<uint8_t> vis((size_t)(bn), 0);
      vis[x] = 1;
      uintlen_t cc = 0;
      for (uintlen_t s = 0; s < bn; ++s) {
        if (vis[s])
          continue;
        ++cc;
        vis[s] = 1;
        std::vector<uintlen_t> work{s};
        while (!work.empty()) {
          const uintlen_t u = work.back();
          work.pop_back();
          for (uintlen_t v : madj[u])
            if (!vis[v]) {
              vis[v] = 1;
              work.push_back(v);
            }
        }
      }
      want_art[x] = char(cc > base_cc);
    }
    // the bcc oracle : the union-find over instances -- every instance of
    // one key ( the 2-cycle rule ) + every >= 3-edge simple cycle (
    // enumerated over the merged adjacency , the start each cycle 's
    // smallest vertex )
    std::vector<uintlen_t> uf(ins);
    for (uintlen_t i = 0; i < ins; ++i)
      uf[i] = i;
    const auto find_ = [&](uintlen_t x) {
      while (uf[x] != x)
        x = std::exchange(uf[x], uf[uf[x]]);
      return x;
    };
    const auto unite_ = [&](uintlen_t a, uintlen_t b) {
      a = find_(a);
      b = find_(b);
      if (a != b)
        uf[a] = b;
    };
    for (uintlen_t i = 0; i < ins; ++i)
      unite_(i, first_of_key[key_of_ins[i]]);
    {
      std::vector<std::vector<pair_t<uintlen_t, uintlen_t>>> kad(bn);
      for (uintlen_t kid = 0; kid < keys.size(); ++kid) {
        kad[keys[kid].first].push_back({keys[kid].second, kid});
        kad[keys[kid].second].push_back({keys[kid].first, kid});
      }
      std::function<void(uintlen_t, uintlen_t, std::vector<uintlen_t> &)> cyc =
          [&](uintlen_t start, uintlen_t v, std::vector<uintlen_t> &path_kids) {
            for (const auto [w, kid] : kad[v]) {
              if (w == start && path_kids.size() >= 2) {
                // closed : every key on the cycle shares one piece
                for (uintlen_t q = 0; q < path_kids.size(); ++q)
                  unite_(first_of_key[path_kids[q]], first_of_key[kid]);
                continue;
              }
              if (w <= start)
                continue; // the start is the cycle 's smallest vertex
              // simple : the step 's head must be off the path
              std::vector<uintlen_t> verts{start};
              {
                uintlen_t at = start;
                for (uintlen_t p : path_kids) {
                  const uintlen_t nxt =
                      keys[p].first == at ? keys[p].second : keys[p].first;
                  verts.push_back(nxt);
                  at = nxt;
                }
              }
              if (std::find(verts.begin(), verts.end(), w) != verts.end())
                continue;
              path_kids.push_back(kid);
              cyc(start, w, path_kids);
              path_kids.pop_back();
            }
          };
      for (uintlen_t sv = 0; sv < bn; ++sv) {
        std::vector<uintlen_t> pk{};
        cyc(sv, sv, pk);
      }
    }
    // the k-core oracle : the definitional level peel , my own code
    const auto peel = [&]() {
      std::vector<uintlen_t> core((size_t)(bn), 0);
      if (!bn)
        return core;
      std::vector<uintlen_t> deg((size_t)(bn), 0);
      for (uintlen_t u = 0; u < bn; ++u)
        for (uintlen_t v : rows[u])
          if (v < bn && v != u)
            deg[u]++;
      std::vector<uint8_t> alive((size_t)(bn), 1);
      std::vector<uintlen_t> stk{};
      uintlen_t alive_count = bn;
      for (uintlen_t k = 0; alive_count; ++k) {
        stk.clear();
        for (uintlen_t v = 0; v < bn; ++v)
          if (alive[v] && deg[v] <= k)
            stk.push_back(v);
        while (!stk.empty()) {
          const uintlen_t v = stk.back();
          stk.pop_back();
          if (!alive[v])
            continue;
          core[v] = k;
          alive[v] = 0;
          --alive_count;
          for (uintlen_t u2 : rows[v]) {
            if (u2 >= bn || u2 == v || !alive[u2])
              continue;
            if (deg[u2] > 0)
              --deg[u2];
            if (deg[u2] <= k)
              stk.push_back(u2);
          }
        }
      }
      return core;
    };
    const std::vector<uintlen_t> want_core = peel();
    // ---- the faces ----
    std::vector<uintlen_t> art_stream{}, br_stream{};
    const auto bi = calculate_biconnectivity_events<pi_version_v>(
        g, [&](uintlen_t e) noexcept { br_stream.push_back(e); },
        [&](uintlen_t v) noexcept { art_stream.push_back(v); });
    const auto bip = calculate_biconnectivity<pi_version_v>(g);
    const auto bridges = calculate_bridges<pi_version_v>(g);
    const auto arts = calculate_articulation_points<pi_version_v>(g);
    std::vector<uintlen_t> ce_node{}, ce_k{};
    const auto cores = calculate_k_cores_events<pi_version_v>(
        g, [&](uintlen_t v, uintlen_t k) noexcept {
          ce_node.push_back(v);
          ce_k.push_back(k);
        });
    const auto cores_p = calculate_k_cores<pi_version_v>(g);
    // the detail dfs + MY OWN twin mirror ( the public face 's postlude ,
    // re-implemented here ) + my own touch sweep
    auto raw = opt_ns::detail::biconnect_dfs_<pi_version_v>(g);
    for (uintlen_t u = 0; u < bn; ++u)
      for (uintlen_t k = 0; k < rows[u].size(); ++k) {
        const uintlen_t e = eids[u][intlen_t(k)].index;
        if (raw.bcc_of_edge[e] != uintlen_t(-1) || raw.is_bridge_edge[e])
          continue;
        const uintlen_t v = rows[u][k];
        if (v >= bn || v == u)
          continue;
        for (uintlen_t k2 = 0; k2 < rows[v].size(); ++k2) {
          if (rows[v][k2] != u)
            continue;
          const uintlen_t e2 = eids[v][intlen_t(k2)].index;
          if (raw.is_bridge_edge[e2]) {
            raw.is_bridge_edge[e] = 1;
            if (raw.bcc_of_edge[e2] != uintlen_t(-1))
              raw.bcc_of_edge[e] = raw.bcc_of_edge[e2];
            break;
          }
          if (raw.bcc_of_edge[e2] != uintlen_t(-1)) {
            raw.bcc_of_edge[e] = raw.bcc_of_edge[e2];
            break;
          }
        }
      }
    {
      // my touch sweep over the mirrored raw : two-plus distinct pieces
      std::vector<uintlen_t> seen((size_t)(raw.bcc_count), uintlen_t(-1));
      std::vector<uintlen_t> touch((size_t)(bn), 0);
      for (uintlen_t u = 0; u < bn; ++u)
        for (uintlen_t k = 0; k < rows[u].size(); ++k) {
          const uintlen_t v = rows[u][k];
          if (v >= bn || v == u)
            continue;
          const uintlen_t cc = raw.bcc_of_edge[eids[u][intlen_t(k)].index];
          if (cc == uintlen_t(-1))
            continue;
          if (seen[cc] != u) {
            seen[cc] = u;
            touch[u]++;
          }
        }
      for (uintlen_t u = 0; u < bn; ++u)
        if (char(touch[u] >= 2) != want_art[u])
          fail("bicon-my-touch-sweep", seed);
      g_checks++;
    }
    // ---- the checks ----
    if (bi.is_bridge_edge.size() != arcs || bi.bcc_of_edge.size() != arcs ||
        bi.is_articulation.size() != bn)
      fail("bicon-shape", seed);
    if (bip.is_bridge_edge != bi.is_bridge_edge ||
        bip.bcc_of_edge != bi.bcc_of_edge ||
        bip.is_articulation != bi.is_articulation ||
        bip.bcc_count != bi.bcc_count)
      fail("bicon-twin", seed);
    {
      std::vector<uintlen_t> want_ids{};
      for (uintlen_t e = 0; e < arcs; ++e)
        if (bi.is_bridge_edge[e])
          want_ids.push_back(e);
      if (bridges != want_ids)
        fail("bridges-face", seed);
    }
    if (arts != bi.is_articulation)
      fail("articulation-face", seed);
    g_checks += 4;
    // the streams : the articulation nodes ascending , the bridge arcs
    // ascending , every core node exactly once at its k
    {
      std::vector<uintlen_t> want_arts{};
      for (uintlen_t u = 0; u < bn; ++u)
        if (bi.is_articulation[u])
          want_arts.push_back(u);
      if (art_stream != want_arts)
        fail("bicon-art-stream", seed);
      std::vector<uintlen_t> want_br{};
      for (uintlen_t e = 0; e < arcs; ++e)
        if (bi.is_bridge_edge[e])
          want_br.push_back(e);
      if (br_stream != want_br)
        fail("bicon-bridge-stream", seed);
      g_checks += 2;
    }
    {
      if (ce_node.size() != bn)
        fail("kcores-stream-count", seed);
      std::vector<uintlen_t> got((size_t)(bn), uintlen_t(-1));
      for (uintlen_t q = 0; q < ce_node.size(); ++q) {
        if (ce_node[q] >= bn || got[ce_node[q]] != uintlen_t(-1))
          fail("kcores-stream-node", seed);
        got[ce_node[q]] = ce_k[q];
      }
      if (got != cores)
        fail("kcores-stream-values", seed);
      g_checks += 2;
    }
    // the per-arc verdicts vs the removal oracles + the bcc partition
    {
      std::vector<pair_t<uintlen_t, uintlen_t>> real_ia{};
      for (uintlen_t u = 0; u < bn; ++u)
        for (uintlen_t k = 0; k < rows[u].size(); ++k) {
          const uintlen_t ii = por[u][k];
          const uintlen_t e = eids[u][intlen_t(k)].index;
          if (ii == uintlen_t(-1)) {
            // self loop / junk : nobody 's bridge , no piece
            if (bi.is_bridge_edge[e] || bi.bcc_of_edge[e] != uintlen_t(-1))
              fail("bicon-selfloop-unassigned", seed);
            continue;
          }
          if (bool(bi.is_bridge_edge[e]) != bool(want_bridge[ii]))
            fail("bridge-vs-removal", seed);
          real_ia.push_back({ii, e});
        }
      if (bi.is_articulation != want_art)
        fail("articulation-vs-removal", seed);
      g_checks += 2;
      for (uintlen_t x = 0; x < real_ia.size(); ++x)
        for (uintlen_t y = 0; y < real_ia.size(); ++y) {
          const bool same_want =
              find_(real_ia[x].first) == find_(real_ia[y].first);
          const bool same_got = bi.bcc_of_edge[real_ia[x].second] ==
                                bi.bcc_of_edge[real_ia[y].second];
          if (same_got != same_want)
            fail("bcc-partition", seed);
        }
      std::vector<uintlen_t> used{};
      for (const auto &ia : real_ia)
        if (std::find(used.begin(), used.end(), bi.bcc_of_edge[ia.second]) ==
            used.end())
          used.push_back(bi.bcc_of_edge[ia.second]);
      std::vector<uintlen_t> roots{};
      for (uintlen_t i = 0; i < ins; ++i) {
        const uintlen_t r = find_(i);
        if (std::find(roots.begin(), roots.end(), r) == roots.end())
          roots.push_back(r);
      }
      if (bi.bcc_count != used.size() || roots.size() != used.size())
        fail("bcc-count", seed);
      g_checks += 2;
    }
    // the k-cores + the plain twin vs the peel mirror
    if (cores != want_core || cores_p != want_core)
      fail("kcores-vs-peel-mirror", seed);
    g_checks++;
    // the detail dfs + my mirror == the public face ( the per-arc twins )
    {
      bool ok =
          raw.is_bridge_edge.size() == arcs && raw.bcc_of_edge.size() == arcs;
      for (uintlen_t e = 0; e < arcs && ok; ++e)
        ok = raw.is_bridge_edge[e] == bi.is_bridge_edge[e] &&
             raw.bcc_of_edge[e] == bi.bcc_of_edge[e];
      if (!ok || raw.bcc_count != bi.bcc_count)
        fail("bicon-raw-vs-my-mirror", seed);
      g_checks++;
    }
    // the junk-arc face : one-sided out-of-range targets appended , the
    // verdicts per real arc unmoved , the junk arcs assigned nothing
    if (bn) {
      std::vector<std::vector<uintlen_t>> jrows = rows;
      std::vector<std::vector<uintlen_t>> jpor = por;
      for (uintlen_t u = 0; u < bn; ++u)
        if (g_div.mod(rng(), 3, seed) == 0) {
          const uintlen_t menu = uintlen_t(g_div.mod(rng(), 4, seed));
          const uintlen_t jv = menu == 0   ? uintlen_t(bn + 1)
                               : menu == 1 ? uintlen_t(bn + 2)
                               : menu == 2 ? none_v
                                           : uintlen_t(1)
                                                 << (sizeof(uintlen_t) * 8 - 1);
          jrows[u].push_back(jv);
          jpor[u].push_back(uintlen_t(-1));
        }
      const auto jg = make_basic_forest<pi_version_v>(jrows);
      auto jeids = jg.edge_range();
      const auto jbi = calculate_biconnectivity_events<pi_version_v>(
          jg, [](uintlen_t) noexcept {}, [](uintlen_t) noexcept {});
      const auto jcores = calculate_k_cores_events<pi_version_v>(
          jg, [](uintlen_t, uintlen_t) noexcept {});
      for (uintlen_t u = 0; u < bn; ++u)
        for (uintlen_t k = 0; k < rows[u].size(); ++k) {
          const uintlen_t je = jeids[u][intlen_t(k)].index;
          if (por[u][k] == uintlen_t(-1)) {
            if (jbi.bcc_of_edge[je] != uintlen_t(-1) || jbi.is_bridge_edge[je])
              fail("bicon-junk-selfloop", seed);
            continue;
          }
          if (jbi.is_bridge_edge[je] !=
                  bi.is_bridge_edge[eids[u][intlen_t(k)].index] ||
              jbi.bcc_of_edge[je] != bi.bcc_of_edge[eids[u][intlen_t(k)].index])
            fail("bicon-junk-verdicts", seed);
        }
      for (uintlen_t u = 0; u < bn; ++u)
        for (uintlen_t k = rows[u].size(); k < jrows[u].size(); ++k)
          if (jbi.bcc_of_edge[jeids[u][intlen_t(k)].index] != uintlen_t(-1) ||
              jbi.is_bridge_edge[jeids[u][intlen_t(k)].index])
            fail("bicon-junk-unassigned", seed);
      if (jbi.bcc_count != bi.bcc_count)
        fail("bicon-junk-count", seed);
      for (uintlen_t u = 0; u < bn; ++u)
        if (jbi.is_articulation[u] != bi.is_articulation[u])
          fail("bicon-junk-art", seed);
      if (jcores != want_core)
        fail("kcores-junk", seed);
      g_checks += 3;
    }
  };

  // ---- the undirected cut round ( shared by the degenerate boards ) :
  // the stoer-wagner pair + the gomory-hu pair vs the brute sweeps ----
  auto ucut_round = [&](const std::vector<std::vector<uintlen_t>> &rows,
                        const std::vector<uint32_t> &aw) {
    const uintlen_t un = uintlen_t(rows.size());
    const auto ug = make_basic_forest<pi_version_v>(rows);
    auto edge_ids = ug.index_range();
    auto wcb = [&](uintlen_t e) noexcept { return aw[e]; };
    const auto ucut_of = [&](const std::vector<char> &side) {
      uint32_t cut = 0;
      for (uintlen_t u = 0; u < un; ++u)
        for (uintlen_t ei : edge_ids[u]) {
          const uintlen_t to = ug.get_edge_to(ei);
          if (u < to && side[u] != side[to])
            cut += aw[ei];
        }
      return cut;
    };
    uint32_t brute = 0;
    if (un >= 2) {
      brute = ~uint32_t(0);
      for (uintlen_t bits = 1; bits + 1 < (uintlen_t(1) << un); ++bits) {
        std::vector<char> in_a(un, 0);
        for (uintlen_t u = 0; u < un; ++u)
          in_a[u] = char((bits >> u) & 1);
        const uint32_t cut = ucut_of(in_a);
        brute = cut < brute ? cut : brute;
      }
    }
    uintlen_t phases = 0;
    uint32_t min_phase = ~uint32_t(0);
    const auto gc = calculate_global_min_cut_undirected_events<pi_version_v>(
        ug, wcb, [&](uint32_t w) noexcept {
          ++phases;
          if (w < min_phase)
            min_phase = w;
        });
    const auto gp = calculate_global_min_cut_undirected<pi_version_v>(ug, aw);
    if (gc.weight != brute || gp.weight != brute)
      fail("stoer-shape-vs-brute", seed);
    if (gp.weight != gc.weight || gp.side != gc.side || gc.side.size() != un)
      fail("stoer-shape-twin", seed);
    if (phases != (un ? un - 1 : 0))
      fail("stoer-shape-phases", seed);
    if (un >= 2) {
      if (min_phase != gc.weight)
        fail("stoer-shape-stream", seed);
      uintlen_t side_n = 0;
      for (uintlen_t u = 0; u < un; ++u)
        side_n += gc.side[u] ? 1 : 0;
      if (side_n == 0 || side_n == un || ucut_of(gc.side) != brute)
        fail("stoer-shape-side", seed);
    }
    g_checks += 4;
    {
      std::vector<pair_t<uintlen_t, uintlen_t>> tstream{};
      std::vector<uint32_t> tsweights{};
      const auto gh = calculate_gomory_hu_tree_events<pi_version_v>(
          ug, wcb, [&](uintlen_t i, uintlen_t p, uint32_t w) noexcept {
            tstream.push_back({i, p});
            tsweights.push_back(w);
          });
      const auto ghp = calculate_gomory_hu_tree<pi_version_v>(ug, aw);
      if (gh.parent.size() != un || gh.weight.size() != un)
        fail("gh-shape-shape", seed);
      if (ghp.parent != gh.parent || ghp.weight != gh.weight)
        fail("gh-shape-twin", seed);
      if (tstream.size() != (un ? un - 1 : 0))
        fail("gh-shape-stream", seed);
      if (un) {
        if (gh.parent[0] != 0 || gh.weight[0] != 0)
          fail("gh-shape-root", seed);
        if (gomory_hu_query<pi_version_v>(gh, 0, 0) != 0)
          fail("gh-shape-self-query", seed);
      }
      for (uintlen_t v = 1; v < un; ++v)
        if (gh.parent[v] >= v)
          fail("gh-shape-parent-order", seed);
      for (uintlen_t q = 0; q < tstream.size(); ++q)
        if (tstream[q].first != q + 1 ||
            gh.parent[q + 1] != tstream[q].second ||
            gh.weight[q + 1] != tsweights[q])
          fail("gh-shape-stream-triple", seed);
      g_checks += 5;
      for (uintlen_t a = 0; a < un; ++a)
        for (uintlen_t b = a + 1; b < un; ++b) {
          uint32_t pc = ~uint32_t(0);
          for (uintlen_t bits = 0; bits < (uintlen_t(1) << un); ++bits) {
            if (((bits >> a) & 1) == ((bits >> b) & 1))
              continue;
            std::vector<char> in_a(un, 0);
            for (uintlen_t u = 0; u < un; ++u)
              in_a[u] = char((bits >> u) & 1);
            const uint32_t cut = ucut_of(in_a);
            pc = cut < pc ? cut : pc;
          }
          if (gomory_hu_query<pi_version_v>(gh, a, b) != pc)
            fail("gh-shape-query-vs-brute", seed);
          g_checks++;
        }
    }
  };

  // ---- the undirected cut board : n 3..6 , symmetric rows , parallel
  // arcs + self loops legal ( every arc carries its own weight ) ----
  const uintlen_t un = uintlen_t(3 + g_div.mod(rng(), 4, seed));
  std::vector<std::vector<uintlen_t>> urows(un);
  {
    for (uintlen_t u = 0; u + 1 < un; ++u)
      for (uintlen_t v = u + 1; v < un; ++v) {
        if (g_div.mod(rng(), 3, seed) == 0)
          continue; // the sparse face
        urows[u].push_back(v);
        urows[v].push_back(u);
        if (g_div.mod(rng(), 5, seed) == 0) { // the parallel-arc face
          urows[u].push_back(v);
          urows[v].push_back(u);
        }
      }
    if (g_div.mod(rng(), 4, seed) == 0) { // the self-loop face
      const uintlen_t w = uintlen_t(g_div.mod(rng(), un, seed));
      urows[w].push_back(w);
    }
  }
  const auto ug = make_basic_forest<pi_version_v>(urows);
  std::vector<uint32_t> aw(ug.edge_count());
  for (auto &w : aw)
    w = uint32_t(1 + g_div.mod(rng(), 9, seed));
  auto wcb = [&](uintlen_t e) noexcept { return aw[e]; };
  auto edge_ids = ug.index_range();
  const auto ucut_of = [&](const std::vector<char> &side) {
    uint32_t cut = 0;
    for (uintlen_t u = 0; u < un; ++u)
      for (uintlen_t ei : edge_ids[u]) {
        const uintlen_t to = ug.get_edge_to(ei);
        if (u < to && side[u] != side[to])
          cut += aw[ei];
      }
    return cut;
  };
  const auto dcut_of = [&](const std::vector<char> &side) {
    uint32_t cut = 0;
    for (uintlen_t u = 0; u < un; ++u)
      for (uintlen_t ei : edge_ids[u]) {
        const uintlen_t to = ug.get_edge_to(ei);
        if (to != u && side[u] != side[to])
          cut += aw[ei]; // the directed view : every crossing arc
      }
    return cut;
  };

  // ( s121a ) the undirected global min cut : the events + plain faces vs
  // the brute split enumeration , the phase stream , the side realizes
  {
    uint32_t brute = ~uint32_t(0);
    for (uintlen_t bits = 1; bits + 1 < (uintlen_t(1) << un); ++bits) {
      std::vector<char> in_a(un, 0);
      for (uintlen_t u = 0; u < un; ++u)
        in_a[u] = char((bits >> u) & 1);
      const uint32_t cut = ucut_of(in_a);
      brute = cut < brute ? cut : brute;
    }
    uintlen_t phases = 0;
    uint32_t min_phase = ~uint32_t(0);
    const auto gc = calculate_global_min_cut_undirected_events<pi_version_v>(
        ug, wcb, [&](uint32_t w) noexcept {
          ++phases;
          if (w < min_phase)
            min_phase = w;
        });
    const auto gp = calculate_global_min_cut_undirected<pi_version_v>(ug, aw);
    if (gc.weight != brute || gp.weight != brute)
      fail("stoer-vs-brute", seed);
    if (gp.weight != gc.weight || gp.side != gc.side)
      fail("stoer-twin", seed);
    if (phases != un - 1 || min_phase != gc.weight)
      fail("stoer-phase-stream", seed);
    uintlen_t side_n = 0;
    for (uintlen_t u = 0; u < un; ++u)
      side_n += gc.side[u] ? 1 : 0;
    if (side_n == 0 || side_n == un || ucut_of(gc.side) != brute)
      fail("stoer-side-realizes", seed);
    g_checks += 5;
  }

  // ( s121b ) the directed global min cut : the events + plain faces vs
  // the brute partition enumeration , the candidate stream
  {
    const uintlen_t dn = uintlen_t(3 + g_div.mod(rng(), 3, seed));
    std::vector<std::vector<uintlen_t>> drows(dn);
    std::vector<pair_t<uintlen_t, uintlen_t>> darcs{};
    for (uintlen_t u = 0; u < dn; ++u) {
      const uintlen_t out = uintlen_t(g_div.mod(rng(), 3, seed));
      for (uintlen_t k = 0; k < out; ++k) {
        const uintlen_t v = uintlen_t(g_div.mod(rng(), dn, seed));
        if (v == u)
          continue; // the self-loop face : never crosses
        drows[u].push_back(v);
        darcs.push_back({u, v});
      }
    }
    std::vector<uint32_t> dcaps(darcs.size());
    for (uintlen_t e = 0; e < darcs.size(); ++e)
      dcaps[e] = uint32_t(1 + g_div.mod(rng(), 8, seed));
    const auto dg = make_basic_forest<pi_version_v>(drows);
    auto dcb = [&](uintlen_t e) noexcept { return dcaps[e]; };
    uint32_t brute = ~uint32_t(0);
    for (uintlen_t bits = 1; bits + 1 < (uintlen_t(1) << dn); ++bits) {
      std::vector<char> in_a(dn, 0);
      for (uintlen_t u = 0; u < dn; ++u)
        in_a[u] = char((bits >> u) & 1);
      uint32_t cut = 0;
      for (uintlen_t e = 0; e < darcs.size(); ++e)
        if (in_a[darcs[e].first] && !in_a[darcs[e].second])
          cut += dcaps[e];
      brute = cut < brute ? cut : brute;
    }
    uintlen_t cand = 0;
    const auto dge = calculate_global_min_cut_directed_events<pi_version_v>(
        dg, dcb, [&](uint32_t) noexcept { ++cand; });
    const auto dgp = calculate_global_min_cut_directed<pi_version_v>(dg, dcaps);
    if (dge.weight != brute || dgp.weight != brute)
      fail("dircut-vs-brute", seed);
    if (dge.weight != dgp.weight || dge.side != dgp.side)
      fail("dircut-twin", seed);
    if (cand != 2 * (dn - 1))
      fail("dircut-candidate-stream", seed);
    uint32_t side_cut = 0;
    for (uintlen_t e = 0; e < darcs.size(); ++e)
      if (dge.side[darcs[e].first] && !dge.side[darcs[e].second])
        side_cut += dcaps[e];
    if (side_cut != dge.weight)
      fail("dircut-side-realizes", seed);
    g_checks += 4;
  }

  // ( s121c ) the max-cut pair : the exact 2^n face vs my own pinned-node
  // enumeration , the greedy events + plain witnesses , the junk face
  {
    const auto mx = calculate_max_cut_bruteforce<pi_version_v>(ug, aw);
    uint32_t brute = 0;
    for (uintlen_t bits = 0; bits < (uintlen_t(1) << (un - 1)); ++bits) {
      std::vector<char> side(un, 0);
      for (uintlen_t u = 1; u < un; ++u)
        side[u] = char((bits >> (u - 1)) & 1);
      const uint32_t cut = dcut_of(side);
      brute = cut > brute ? cut : brute;
    }
    if (mx.weight != brute || dcut_of(mx.side) != mx.weight || mx.side[0])
      fail("maxcut-brute-vs-own-enumeration", seed);
    uintlen_t flips = 0, bad_flip = 0;
    const auto mg = calculate_max_cut_greedy_events<pi_version_v>(
        ug, wcb, [&](uintlen_t v) noexcept {
          if (v >= un)
            ++bad_flip;
          ++flips;
        });
    const auto mgp = calculate_max_cut_greedy<pi_version_v>(ug, aw);
    if (mgp.weight != mg.weight || mgp.side != mg.side)
      fail("maxcut-greedy-twin", seed);
    if (dcut_of(mg.side) != mg.weight)
      fail("maxcut-greedy-self-consistent", seed);
    if (mg.weight > mx.weight)
      fail("maxcut-greedy-exceeds-optimum", seed);
    if (bad_flip)
      fail("maxcut-flip-stream", seed);
    {
      std::vector<char> side = mg.side;
      const uint32_t before = dcut_of(side);
      for (uintlen_t v = 0; v < un; ++v) {
        side[v] = !side[v];
        if (dcut_of(side) > before)
          fail("maxcut-greedy-not-locally-optimal", seed);
        side[v] = !side[v];
      }
    }
    if (uint64_t(mg.weight) * 2 < uint64_t(mx.weight))
      fail("maxcut-greedy-half-bound", seed);
    g_checks += 7;
    // the junk-arc face : both faces skip the out-of-range targets --
    // the junk arcs still occupy FLAT CSR ids ( the later rows ' arcs
    // shift ) , so the weight table is INTERLEAVED to the junk flat
    // order : each row 's real weights in place , the junk weight right
    // after its row 's real arcs ( the junk arc is row u 's last slot )
    {
      std::vector<std::vector<uintlen_t>> jrows = urows;
      std::vector<uint32_t> jw{};
      {
        uintlen_t cur = 0;
        for (uintlen_t u = 0; u < un; ++u) {
          for (uintlen_t k = 0; k < urows[size_t(u)].size(); ++k)
            jw.push_back(aw[cur++]);
          if (g_div.mod(rng(), 3, seed) == 0) {
            jrows[u].push_back(un + 1 + g_div.mod(rng(), 3, seed));
            jw.push_back(uint32_t(1 + g_div.mod(rng(), 9, seed)));
          }
        }
      }
      const auto jg = make_basic_forest<pi_version_v>(jrows);
      const auto jmx = calculate_max_cut_bruteforce<pi_version_v>(jg, jw);
      const auto jmg = calculate_max_cut_greedy_events<pi_version_v>(
          jg, [&](uintlen_t e) noexcept { return jw[e]; },
          [](uintlen_t) noexcept {});
      if (jmx.weight != brute || jmg.weight != mg.weight || jmg.side != mg.side)
        fail("maxcut-junk-face", seed);
      g_checks++;
    }
  }

  // ( s121d ) the gomory-hu pair : events + plain twins , the tree-edge
  // stream , every pair query vs the brute pair cut , the junk face
  {
    uintlen_t tedges = 0;
    std::vector<pair_t<uintlen_t, uintlen_t>> tstream{};
    std::vector<uint32_t> tsweights{};
    const auto gh = calculate_gomory_hu_tree_events<pi_version_v>(
        ug, wcb, [&](uintlen_t i, uintlen_t p, uint32_t w) noexcept {
          ++tedges;
          tstream.push_back({i, p});
          tsweights.push_back(w);
        });
    const auto ghp = calculate_gomory_hu_tree<pi_version_v>(ug, aw);
    if (gh.parent.size() != un || gh.weight.size() != un)
      fail("gh-shape", seed);
    if (gh.parent[0] != 0 || gh.weight[0] != 0)
      fail("gh-root", seed);
    for (uintlen_t v = 1; v < un; ++v)
      if (gh.parent[v] >= v)
        fail("gh-parent-order", seed);
    if (ghp.parent != gh.parent || ghp.weight != gh.weight)
      fail("gh-twin", seed);
    if (tedges != un - 1 || tstream.size() != un - 1)
      fail("gh-tree-edge-stream", seed);
    for (uintlen_t q = 0; q < tstream.size(); ++q)
      if (tstream[q].first != q + 1 || gh.parent[q + 1] != tstream[q].second ||
          gh.weight[q + 1] != tsweights[q])
        fail("gh-tree-edge-triple", seed);
    g_checks += 6;
    for (uintlen_t a = 0; a < un; ++a)
      for (uintlen_t b = a + 1; b < un; ++b) {
        uint32_t brute = ~uint32_t(0);
        for (uintlen_t bits = 0; bits < (uintlen_t(1) << un); ++bits) {
          if (((bits >> a) & 1) == ((bits >> b) & 1))
            continue;
          std::vector<char> in_a(un, 0);
          for (uintlen_t u = 0; u < un; ++u)
            in_a[u] = char((bits >> u) & 1);
          const uint32_t cut = ucut_of(in_a);
          brute = cut < brute ? cut : brute;
        }
        if (gomory_hu_query<pi_version_v>(gh, a, b) != brute)
          fail("gh-query-vs-brute", seed);
        g_checks++;
      }
    if (gomory_hu_query<pi_version_v>(gh, 0, 0) != 0)
      fail("gh-query-self", seed);
    // the junk-arc face : the symmetrizer skips the out-of-range
    // targets -- the weight table INTERLEAVED to the junk flat order
    // ( the junk arcs shift the later rows ' flat ids )
    {
      std::vector<std::vector<uintlen_t>> jrows = urows;
      std::vector<uint32_t> jw{};
      {
        uintlen_t cur = 0;
        for (uintlen_t u = 0; u < un; ++u) {
          for (uintlen_t k = 0; k < urows[size_t(u)].size(); ++k)
            jw.push_back(aw[cur++]);
          if (g_div.mod(rng(), 3, seed) == 0) {
            jrows[u].push_back(un + 1 + g_div.mod(rng(), 3, seed));
            jw.push_back(uint32_t(1 + g_div.mod(rng(), 9, seed)));
          }
        }
      }
      const auto jg = make_basic_forest<pi_version_v>(jrows);
      const auto jgh = calculate_gomory_hu_tree_events<pi_version_v>(
          jg, [&](uintlen_t e) noexcept { return jw[e]; },
          [](uintlen_t, uintlen_t, uint32_t) noexcept {});
      if (jgh.parent != gh.parent || jgh.weight != gh.weight)
        fail("gh-junk-face", seed);
      g_checks++;
    }
  }

  // ( s121e ) the closure : the cfg rows of the draw ( self loops + junk
  // targets impose nothing -- the requirement arcs skip them ) , signed
  // node weights , the subset enumeration as the oracle
  {
    const auto cg = make_basic_forest<pi_version_v>(c.raw_succs);
    const uintlen_t cn = n;
    std::vector<int64_t> cws((size_t)(cn));
    for (uintlen_t u = 0; u < cn; ++u)
      cws[u] = int64_t(g_div.mod(rng(), 19, seed)) - 9;
    auto nwcb = [&](uintlen_t u) noexcept { return cws[u]; };
    const auto is_closed = [&](uintlen_t bits) {
      for (uintlen_t u = 0; u < cn; ++u) {
        if (!((bits >> u) & 1))
          continue;
        for (uintlen_t v : c.raw_succs[u])
          if (v < cn && v != u && !((bits >> v) & 1))
            return false;
      }
      return true;
    };
    int64_t brute = 0;
    for (uintlen_t bits = 0; bits < (uintlen_t(1) << cn); ++bits) {
      if (!is_closed(bits))
        continue;
      int64_t wsum = 0;
      for (uintlen_t u = 0; u < cn; ++u)
        if ((bits >> u) & 1)
          wsum += cws[u];
      if (wsum > brute)
        brute = wsum;
    }
    const auto cl =
        calculate_maximum_weight_closure_events<pi_version_v>(cg, nwcb);
    const auto clp = calculate_maximum_weight_closure<pi_version_v>(cg, cws);
    if (cl.weight != brute || clp.weight != brute)
      fail("closure-vs-brute", seed);
    if (clp.weight != cl.weight || clp.in_closure != cl.in_closure)
      fail("closure-twin", seed);
    {
      // the reported closure : closed , and its own weight sum
      int64_t wsum = 0;
      bool closed = true;
      for (uintlen_t u = 0; u < cn; ++u) {
        if (!cl.in_closure[u])
          continue;
        wsum += cws[u];
        for (uintlen_t v : c.raw_succs[u])
          if (v < cn && v != u && !cl.in_closure[v])
            closed = false;
      }
      if (!closed || wsum != cl.weight)
        fail("closure-validity", seed);
    }
    g_checks += 3;
    // the all-negative face : the empty closure , weight zero
    {
      std::vector<int64_t> negs((size_t)(cn));
      for (uintlen_t u = 0; u < cn; ++u)
        negs[u] = -int64_t(1 + g_div.mod(rng(), 9, seed));
      const auto cln = calculate_maximum_weight_closure_events<pi_version_v>(
          cg, [&](uintlen_t u) noexcept { return negs[u]; });
      if (cln.weight != 0)
        fail("closure-all-negative-weight", seed);
      for (uintlen_t u = 0; u < cn; ++u)
        if (cln.in_closure[u])
          fail("closure-all-negative-empty", seed);
      g_checks += 2;
    }
    // the junk-arc face : appended out-of-range targets , no constraint
    {
      std::vector<std::vector<uintlen_t>> jrows = c.raw_succs;
      for (uintlen_t u = 0; u < cn; ++u)
        if (g_div.mod(rng(), 3, seed) == 0)
          jrows[u].push_back(cn + 1 + g_div.mod(rng(), 3, seed));
      const auto jg = make_basic_forest<pi_version_v>(jrows);
      const auto jcl =
          calculate_maximum_weight_closure_events<pi_version_v>(jg, nwcb);
      if (jcl.weight != cl.weight || jcl.in_closure != cl.in_closure)
        fail("closure-junk-face", seed);
      g_checks++;
    }
  }

  // ---- the bipartite board ( shared by the engines , the walk driver
  // and the cover ) ----
  const uintlen_t nl = uintlen_t(1 + g_div.mod(rng(), 6, seed));
  const uintlen_t nr = uintlen_t(1 + g_div.mod(rng(), 6, seed));
  std::vector<std::vector<uintlen_t>> lrows(nl);
  for (uintlen_t l = 0; l < nl; ++l) {
    const uintlen_t deg = uintlen_t(g_div.mod(rng(), 4, seed));
    for (uintlen_t k = 0; k < deg; ++k)
      lrows[l].push_back(uintlen_t(g_div.mod(rng(), nr, seed)));
  }
  const uintlen_t bip_want = bip_brute(nl, nr, lrows);
  auto ros_cb = [&](uintlen_t l, uintlen_t k) noexcept -> uintlen_t {
    return lrows[l][k];
  };
  auto slot_cb = [&](uintlen_t l) noexcept -> uintlen_t {
    return uintlen_t(lrows[l].size());
  };

  // ( s121f ) the bipartite engines : hopcroft-karp + kuhn ( events +
  // plain twins ) vs the exact recursive oracle , the junk-slot face
  {
    uintlen_t hk_evts = 0, hk_bad = 0, ku_evts = 0, ku_bad = 0;
    auto hk_aug = [&](uintlen_t l, uintlen_t r) noexcept {
      ++hk_evts;
      if (r >= nr ||
          std::find(lrows[l].begin(), lrows[l].end(), r) == lrows[l].end())
        ++hk_bad;
    };
    auto ku_aug = [&](uintlen_t l, uintlen_t r) noexcept {
      ++ku_evts;
      if (r >= nr ||
          std::find(lrows[l].begin(), lrows[l].end(), r) == lrows[l].end())
        ++ku_bad;
    };
    const auto hk = calculate_maximum_bipartite_matching_events<pi_version_v>(
        nl, nr, ros_cb, slot_cb, hk_aug);
    const auto ku =
        calculate_maximum_bipartite_matching_kuhn_events<pi_version_v>(
            nl, nr, ros_cb, slot_cb, ku_aug);
    const auto hkp =
        calculate_maximum_bipartite_matching<pi_version_v>(lrows, nr);
    const auto kup =
        calculate_maximum_bipartite_matching_kuhn<pi_version_v>(lrows, nr);
    if (hk.size != bip_want || ku.size != bip_want || hkp.size != bip_want ||
        kup.size != bip_want)
      fail("bipartite-size-vs-brute", seed);
    if (hkp.right_of_left != hk.right_of_left ||
        hkp.left_of_right != hk.left_of_right ||
        kup.right_of_left != ku.right_of_left ||
        kup.left_of_right != ku.left_of_right)
      fail("bipartite-twins", seed);
    if (hk_bad || ku_bad)
      fail("bipartite-augment-stream", seed);
    if (hk_evts < hk.size || ku_evts < ku.size)
      fail("bipartite-augment-count", seed);
    g_checks += 4;
    {
      std::vector<uint8_t> seen((size_t)(nr), 0);
      bool ok = true;
      for (uintlen_t l = 0; l < nl && ok; ++l) {
        const uintlen_t r = hk.right_of_left[l];
        if (r == none_v)
          continue;
        if (r >= nr || seen[r])
          ok = false;
        else {
          seen[r] = 1;
          ok = std::find(lrows[l].begin(), lrows[l].end(), r) !=
                   lrows[l].end() &&
               hk.left_of_right[r] == l;
        }
      }
      if (!ok)
        fail("bipartite-matching-valid", seed);
      g_checks++;
    }
    // the junk-slot face : none_v + out-of-range slots ride the skip rule
    {
      std::vector<std::vector<uintlen_t>> jrows = lrows;
      for (uintlen_t l = 0; l < nl; ++l)
        if (g_div.mod(rng(), 2, seed) == 0) {
          jrows[l].push_back(nr + 1 + g_div.mod(rng(), 3, seed));
          jrows[l].push_back(none_v);
        }
      const auto jhk =
          calculate_maximum_bipartite_matching_events<pi_version_v>(
              nl, nr,
              [&](uintlen_t l, uintlen_t k) noexcept -> uintlen_t {
                return jrows[l][k];
              },
              [&](uintlen_t l) noexcept -> uintlen_t {
                return uintlen_t(jrows[l].size());
              },
              hk_aug);
      const auto jku =
          calculate_maximum_bipartite_matching_kuhn_events<pi_version_v>(
              nl, nr,
              [&](uintlen_t l, uintlen_t k) noexcept -> uintlen_t {
                return jrows[l][k];
              },
              [&](uintlen_t l) noexcept -> uintlen_t {
                return uintlen_t(jrows[l].size());
              },
              ku_aug);
      if (jhk.size != bip_want || jku.size != bip_want)
        fail("bipartite-junk-slots", seed);
      g_checks++;
    }
  }

  // ( s121g ) the shared walk driven directly : my own kuhn driver ( my
  // once-visited policy , my scratch buffers ) vs the same oracle
  {
    bipartite_matching_result_t<pi_version_v> ret{};
    ret.right_of_left.assign(nl, none_v);
    ret.left_of_right.assign(nr, none_v);
    ret.size = 0;
    std::vector<uintlen_t> frame_node{}, frame_cursor{};
    std::vector<pair_t<uintlen_t, uintlen_t>> trail{};
    std::vector<uint8_t> visited((size_t)(nr), 0);
    uintlen_t trues = 0, evts = 0, bad = 0;
    for (uintlen_t root = 0; root < nl; ++root) {
      std::ranges::fill(visited, 0);
      auto once_descend = [&](uintlen_t, uintlen_t r, uintlen_t) noexcept {
        if (visited[r])
          return false;
        visited[r] = 1;
        return true;
      };
      auto on_aug = [&](uintlen_t l, uintlen_t r) noexcept {
        ++evts;
        if (r >= nr ||
            std::find(lrows[l].begin(), lrows[l].end(), r) == lrows[l].end())
          ++bad;
      };
      if (bipartite_augmenting_walk_<pi_version_v>(
              ret, root, nr, ros_cb, slot_cb, once_descend, on_aug, frame_node,
              frame_cursor, trail))
        ++trues;
    }
    if (ret.size != trues || trues != bip_want)
      fail("walk-driver-size", seed);
    if (bad || evts < ret.size)
      fail("walk-driver-stream", seed);
    {
      std::vector<uint8_t> seen((size_t)(nr), 0);
      bool ok = true;
      for (uintlen_t l = 0; l < nl && ok; ++l) {
        const uintlen_t r = ret.right_of_left[l];
        if (r == none_v)
          continue;
        if (r >= nr || seen[r])
          ok = false;
        else {
          seen[r] = 1;
          ok = std::find(lrows[l].begin(), lrows[l].end(), r) !=
                   lrows[l].end() &&
               ret.left_of_right[r] == l;
        }
      }
      if (!ok)
        fail("walk-driver-valid", seed);
    }
    g_checks += 3;
    // the junk-slot face : the walk 's own skip rule
    {
      bipartite_matching_result_t<pi_version_v> jr{};
      jr.right_of_left.assign(nl, none_v);
      jr.left_of_right.assign(nr, none_v);
      jr.size = 0;
      std::vector<std::vector<uintlen_t>> jrows = lrows;
      for (uintlen_t l = 0; l < nl; ++l)
        if (g_div.mod(rng(), 2, seed) == 0)
          jrows[l].push_back(nr + 1 + g_div.mod(rng(), 3, seed));
      std::vector<uint8_t> jvis((size_t)(nr), 0);
      for (uintlen_t root = 0; root < nl; ++root) {
        std::ranges::fill(jvis, 0);
        auto once = [&](uintlen_t, uintlen_t r, uintlen_t) noexcept {
          if (jvis[r])
            return false;
          jvis[r] = 1;
          return true;
        };
        bipartite_augmenting_walk_<pi_version_v>(
            jr, root, nr,
            [&](uintlen_t l, uintlen_t k) noexcept -> uintlen_t {
              return jrows[l][k];
            },
            [&](uintlen_t l) noexcept -> uintlen_t {
              return uintlen_t(jrows[l].size());
            },
            once, [](uintlen_t, uintlen_t) noexcept {}, frame_node,
            frame_cursor, trail);
      }
      if (jr.size != bip_want)
        fail("walk-junk-slots", seed);
      g_checks++;
    }
  }

  // ( s121h ) konig 's cover : the duality , every edge covered , the
  // brute subset minimum , the junk-slot face
  {
    const auto mk = calculate_maximum_bipartite_matching_events<pi_version_v>(
        nl, nr, ros_cb, slot_cb, [](uintlen_t, uintlen_t) noexcept {});
    const auto cov =
        calculate_bipartite_minimum_vertex_cover<pi_version_v>(lrows, nr, mk);
    uintlen_t csize = 0;
    for (uintlen_t l = 0; l < nl; ++l)
      csize += cov[l] ? 1 : 0;
    for (uintlen_t r = 0; r < nr; ++r)
      csize += cov[nl + r] ? 1 : 0;
    if (csize != mk.size)
      fail("konig-size", seed);
    for (uintlen_t l = 0; l < nl; ++l)
      for (uintlen_t r : lrows[l])
        if (r < nr && !cov[l] && !cov[nl + r])
          fail("konig-cover-misses-edge", seed);
    {
      uintlen_t best = ~uintlen_t(0);
      for (uintlen_t bits = 0; bits < (uintlen_t(1) << (nl + nr)); ++bits) {
        uintlen_t sz = 0;
        for (uintlen_t b = 0; b < nl + nr; ++b)
          sz += (bits >> b) & 1;
        if (sz >= best)
          continue;
        bool covers = true;
        for (uintlen_t l = 0; l < nl && covers; ++l)
          for (uintlen_t r : lrows[l])
            if (r < nr && !((bits >> l) & 1) && !((bits >> (nl + r)) & 1))
              covers = false;
        if (covers)
          best = sz;
      }
      if (csize != best)
        fail("konig-vs-brute", seed);
    }
    g_checks += 3;
    // the junk-slot face : the sweep skips them , the duality holds
    {
      std::vector<std::vector<uintlen_t>> jrows = lrows;
      for (uintlen_t l = 0; l < nl; ++l)
        if (g_div.mod(rng(), 2, seed) == 0)
          jrows[l].push_back(nr + 2);
      const auto jmk =
          calculate_maximum_bipartite_matching_events<pi_version_v>(
              nl, nr,
              [&](uintlen_t l, uintlen_t k) noexcept -> uintlen_t {
                return jrows[l][k];
              },
              [&](uintlen_t l) noexcept -> uintlen_t {
                return uintlen_t(jrows[l].size());
              },
              [](uintlen_t, uintlen_t) noexcept {});
      const auto jcov = calculate_bipartite_minimum_vertex_cover<pi_version_v>(
          jrows, nr, jmk);
      uintlen_t jsz = 0;
      for (uintlen_t l = 0; l < nl; ++l)
        jsz += jcov[l] ? 1 : 0;
      for (uintlen_t r = 0; r < nr; ++r)
        jsz += jcov[nl + r] ? 1 : 0;
      if (jsz != jmk.size)
        fail("konig-junk-size", seed);
      for (uintlen_t l = 0; l < nl; ++l)
        for (uintlen_t r : jrows[l])
          if (r < nr && !jcov[l] && !jcov[nl + r])
            fail("konig-junk-covers", seed);
      g_checks += 2;
    }
  }

  // ( s121i ) the blossoms : the general board ( a symmetric multigraph
  // with parallels + self loops , n <= 9 ) over the blossom round
  {
    const uintlen_t gn = uintlen_t(2 + g_div.mod(rng(), 8, seed));
    std::vector<std::vector<uintlen_t>> grows(gn);
    for (uintlen_t u = 0; u + 1 < gn; ++u)
      for (uintlen_t v = u + 1; v < gn; ++v) {
        if (g_div.mod(rng(), 2, seed) != 0)
          continue;
        grows[u].push_back(v);
        grows[v].push_back(u);
        if (g_div.mod(rng(), 6, seed) == 0) { // the parallel face
          grows[u].push_back(v);
          grows[v].push_back(u);
        }
      }
    for (uintlen_t u = 0; u < gn; ++u)
      if (g_div.mod(rng(), 8, seed) == 0)
        grows[u].push_back(u); // the self-loop face : never matches
    blossom_round(grows);
  }

  // ( s121j ) the dag path cover : the count vs n - ( the brute split
  // matching ) , the partition + arc-membership validity , the
  // self-loop + junk-slot face
  {
    const uintlen_t pn = uintlen_t(2 + g_div.mod(rng(), 5, seed));
    std::vector<std::vector<uintlen_t>> prows(pn);
    for (uintlen_t u = 0; u + 1 < pn; ++u)
      for (uintlen_t v = u + 1; v < pn; ++v) {
        if (g_div.mod(rng(), 3, seed) != 0)
          continue;
        prows[u].push_back(v);
        if (g_div.mod(rng(), 8, seed) == 0)
          prows[u].push_back(v); // the duplicate-slot face
      }
    const uintlen_t mm = bip_brute(pn, pn, prows);
    const uintlen_t want_paths = pn - mm;
    const auto pg = make_basic_forest<pi_version_v>(prows);
    const auto pc = calculate_minimum_path_cover_dag<pi_version_v>(pg);
    if (pc.succ_of.size() != pn || pc.paths.node_count() != want_paths)
      fail("pathcover-count", seed);
    g_checks++;
    {
      std::vector<uint8_t> seen((size_t)(pn), 0);
      uintlen_t total = 0;
      bool ok = true;
      for (auto &&row : pc.paths.range()) {
        uintlen_t prev = uintlen_t(-1);
        for (uintlen_t v : row) {
          if (v >= pn || seen[v])
            ok = false;
          else {
            seen[v] = 1;
            ++total;
          }
          if (prev != uintlen_t(-1) && pc.succ_of[prev] != v)
            ok = false;
          prev = v;
        }
        if (prev != uintlen_t(-1) && pc.succ_of[prev] != none_v)
          ok = false; // the path 's last node ends its chain
      }
      if (!ok || total != pn)
        fail("pathcover-partition", seed);
      for (uintlen_t u = 0; u < pn; ++u) {
        const uintlen_t v = pc.succ_of[u];
        if (v == none_v)
          continue;
        if (v >= pn ||
            std::find(prows[u].begin(), prows[u].end(), v) == prows[u].end())
          fail("pathcover-succ-is-arc", seed);
      }
      g_checks += 2;
    }
    {
      std::vector<std::vector<uintlen_t>> jrows = prows;
      for (uintlen_t u = 0; u < pn; ++u)
        if (g_div.mod(rng(), 2, seed) == 0) {
          jrows[u].push_back(u);      // the self loop
          jrows[u].push_back(pn + 2); // the junk target
        }
      const auto jg = make_basic_forest<pi_version_v>(jrows);
      const auto jpc = calculate_minimum_path_cover_dag<pi_version_v>(jg);
      if (jpc.paths.node_count() != want_paths)
        fail("pathcover-junk-slots", seed);
      g_checks++;
    }
  }

  // ( s121k ) the biconnect round : the main draw ( parallel edges as
  // their own instances + self loops ) over the removal / cycle / peel
  // oracles
  {
    const uintlen_t bn = uintlen_t(3 + g_div.mod(rng(), 5, seed));
    std::vector<std::vector<uintlen_t>> rows(bn);
    std::vector<std::vector<uintlen_t>> por(bn);
    std::vector<pair_t<uintlen_t, uintlen_t>> pairs{};
    for (uintlen_t u = 0; u + 1 < bn; ++u)
      for (uintlen_t v = u + 1; v < bn; ++v) {
        if (g_div.mod(rng(), 3, seed) == 0)
          continue; // the sparse face
        const uintlen_t id = uintlen_t(pairs.size());
        pairs.push_back({u, v});
        rows[u].push_back(v);
        por[u].push_back(id);
        rows[v].push_back(u);
        por[v].push_back(id);
        if (g_div.mod(rng(), 6, seed) == 0) {
          // the parallel copy : its own instance ( correctly NOT a
          // bridge -- the 2-cycle rule )
          const uintlen_t id2 = uintlen_t(pairs.size());
          pairs.push_back({u, v});
          rows[u].push_back(v);
          por[u].push_back(id2);
          rows[v].push_back(u);
          por[v].push_back(id2);
        }
      }
    for (uintlen_t u = 0; u < bn; ++u)
      if (g_div.mod(rng(), 8, seed) == 0) {
        rows[u].push_back(u); // the self-loop face : ignored outright
        por[u].push_back(uintlen_t(-1));
      }
    bicon_round(rows, por, pairs);
  }

  // ( s121l ) the degenerate boards : the empty board , the lone node
  // with its self loop , the tree , the complete graph , the
  // disconnected pair of islands
  {
    // the empty board : every family 's n == 0 face
    {
      const std::vector<std::vector<uintlen_t>> erows{};
      const std::vector<std::vector<uintlen_t>> epor{};
      const std::vector<pair_t<uintlen_t, uintlen_t>> epairs{};
      bicon_round(erows, epor, epairs);
      blossom_round(erows);
      ucut_round(erows, {});
      const auto eg = make_basic_forest<pi_version_v>(erows);
      if (calculate_maximum_bipartite_matching_events<pi_version_v>(
              0, 2,
              [](uintlen_t, uintlen_t) noexcept -> uintlen_t { return 0; },
              [](uintlen_t) noexcept -> uintlen_t { return 0; },
              [](uintlen_t, uintlen_t) noexcept {})
              .size != 0)
        fail("bipartite-empty", seed);
      if (calculate_maximum_bipartite_matching_kuhn_events<pi_version_v>(
              0, 2,
              [](uintlen_t, uintlen_t) noexcept -> uintlen_t { return 0; },
              [](uintlen_t) noexcept -> uintlen_t { return 0; },
              [](uintlen_t, uintlen_t) noexcept {})
              .size != 0)
        fail("kuhn-empty", seed);
      if (calculate_maximum_bipartite_matching<pi_version_v>(erows, 2).size !=
              0 ||
          calculate_maximum_bipartite_matching_kuhn<pi_version_v>(erows, 2)
                  .size != 0)
        fail("bipartite-empty-plain", seed);
      const auto pc0 = calculate_minimum_path_cover_dag<pi_version_v>(eg);
      if (!pc0.succ_of.empty() || pc0.paths.node_count() != 0)
        fail("pathcover-empty", seed);
      const auto cl0 = calculate_maximum_weight_closure_events<pi_version_v>(
          eg, [](uintlen_t) noexcept { return int64_t(0); });
      if (cl0.weight != 0 || !cl0.in_closure.empty())
        fail("closure-empty", seed);
      if (calculate_maximum_weight_closure<pi_version_v>(eg,
                                                         std::vector<int64_t>{})
              .weight != 0)
        fail("closure-empty-plain", seed);
      const auto dg0 = calculate_global_min_cut_directed_events<pi_version_v>(
          eg, [](uintlen_t) noexcept { return uint32_t(0); },
          [](uint32_t) noexcept {});
      if (dg0.weight != 0 || !dg0.side.empty())
        fail("dircut-empty", seed);
      if (calculate_global_min_cut_directed<pi_version_v>(
              eg, std::vector<uint32_t>{})
              .weight != 0)
        fail("dircut-empty-plain", seed);
      const auto mx0 = calculate_max_cut_bruteforce<pi_version_v>(
          eg, std::vector<uint32_t>{});
      if (mx0.weight != 0 || !mx0.side.empty())
        fail("maxcut-empty", seed);
      const auto mg0 = calculate_max_cut_greedy_events<pi_version_v>(
          eg, [](uintlen_t) noexcept { return uint32_t(0); },
          [](uintlen_t) noexcept {});
      if (mg0.weight != 0 || !mg0.side.empty())
        fail("maxcut-greedy-empty", seed);
      if (calculate_max_cut_greedy<pi_version_v>(eg, std::vector<uint32_t>{})
              .weight != 0)
        fail("maxcut-greedy-empty-plain", seed);
      g_checks += 11;
    }
    // the lone node + its self loop
    {
      const std::vector<std::vector<uintlen_t>> lrows_one{{0}};
      const std::vector<std::vector<uintlen_t>> lpor{{uintlen_t(-1)}};
      const std::vector<pair_t<uintlen_t, uintlen_t>> lpairs{};
      bicon_round(lrows_one, lpor, lpairs);
      blossom_round(lrows_one);
      ucut_round(lrows_one, {uint32_t(1 + g_div.mod(rng(), 9, seed))});
      const auto lg = make_basic_forest<pi_version_v>(lrows_one);
      const int64_t w = int64_t(g_div.mod(rng(), 19, seed)) - 9;
      const auto cl = calculate_maximum_weight_closure_events<pi_version_v>(
          lg, [&](uintlen_t) noexcept { return w; });
      if (cl.weight != (w > 0 ? w : 0) || cl.in_closure.size() != 1 ||
          cl.in_closure[0] != (w > 0 ? 1 : 0))
        fail("closure-lone", seed);
      const auto pc = calculate_minimum_path_cover_dag<pi_version_v>(lg);
      if (pc.succ_of.size() != 1 || pc.succ_of[0] != none_v ||
          pc.paths.node_count() != 1)
        fail("pathcover-lone", seed);
      const auto dg = calculate_global_min_cut_directed_events<pi_version_v>(
          lg, [](uintlen_t) noexcept { return uint32_t(3); },
          [](uint32_t) noexcept {});
      if (dg.weight != 0 || !dg.side.empty())
        fail("dircut-lone", seed);
      g_checks += 3;
    }
    // the tree : a path -- every edge a bridge , the inner nodes the
    // articulation points , the bccs the singleton edges
    {
      const uintlen_t tn = uintlen_t(3 + g_div.mod(rng(), 4, seed));
      std::vector<std::vector<uintlen_t>> trows(tn);
      std::vector<std::vector<uintlen_t>> tpor(tn);
      std::vector<pair_t<uintlen_t, uintlen_t>> tpairs{};
      for (uintlen_t u = 0; u + 1 < tn; ++u) {
        const uintlen_t id = uintlen_t(tpairs.size());
        tpairs.push_back({u, u + 1});
        trows[u].push_back(u + 1);
        tpor[u].push_back(id);
        trows[u + 1].push_back(u);
        tpor[u + 1].push_back(id);
      }
      bicon_round(trows, tpor, tpairs);
      blossom_round(trows);
      std::vector<uint32_t> taw{};
      {
        const auto tg = make_basic_forest<pi_version_v>(trows);
        taw.resize(tg.edge_count());
        for (auto &w : taw)
          w = uint32_t(1 + g_div.mod(rng(), 9, seed));
      }
      ucut_round(trows, taw);
    }
    // the complete graph : no bridges , no articulation , one piece ,
    // the blossoms at floor ( k / 2 )
    {
      const uintlen_t kn = uintlen_t(3 + g_div.mod(rng(), 4, seed));
      std::vector<std::vector<uintlen_t>> krows(kn);
      std::vector<std::vector<uintlen_t>> kpor(kn);
      std::vector<pair_t<uintlen_t, uintlen_t>> kpairs{};
      for (uintlen_t u = 0; u + 1 < kn; ++u)
        for (uintlen_t v = u + 1; v < kn; ++v) {
          const uintlen_t id = uintlen_t(kpairs.size());
          kpairs.push_back({u, v});
          krows[u].push_back(v);
          kpor[u].push_back(id);
          krows[v].push_back(u);
          kpor[v].push_back(id);
        }
      bicon_round(krows, kpor, kpairs);
      blossom_round(krows);
      std::vector<uint32_t> kaw{};
      {
        const auto kg = make_basic_forest<pi_version_v>(krows);
        kaw.resize(kg.edge_count());
        for (auto &w : kaw)
          w = uint32_t(1 + g_div.mod(rng(), 9, seed));
      }
      ucut_round(krows, kaw);
    }
    // the disconnected board : two islands -- the global min cut is 0
    // ( the brute sweep agrees ) , the families over each shape
    {
      const uintlen_t dn = uintlen_t(4 + g_div.mod(rng(), 5, seed));
      const uintlen_t split = uintlen_t(2 + g_div.mod(rng(), dn - 3, seed));
      std::vector<std::vector<uintlen_t>> drows(dn);
      std::vector<std::vector<uintlen_t>> dpor(dn);
      std::vector<pair_t<uintlen_t, uintlen_t>> dpairs{};
      for (uintlen_t u = 0; u + 1 < dn; ++u)
        for (uintlen_t v = u + 1; v < dn; ++v)
          if ((u < split) == (v < split) && g_div.mod(rng(), 3, seed) != 0) {
            const uintlen_t id = uintlen_t(dpairs.size());
            dpairs.push_back({u, v});
            drows[u].push_back(v);
            dpor[u].push_back(id);
            drows[v].push_back(u);
            dpor[v].push_back(id);
          }
      bicon_round(drows, dpor, dpairs);
      blossom_round(drows);
      std::vector<uint32_t> daw{};
      {
        const auto dg = make_basic_forest<pi_version_v>(drows);
        daw.resize(dg.edge_count());
        for (auto &w : daw)
          w = uint32_t(1 + g_div.mod(rng(), 9, seed));
      }
      ucut_round(drows, daw);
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
inline int run_test_graph_fuzz_cuts_s121_cut_matching_family(int argc,
                                                             char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s121_cut_matching_family",
      [](fn::fuzz_state_t &st) { fn::s121_cut_matching_family(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
