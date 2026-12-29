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

// s122_dsu_scc_order_bits.hpp -- THE SMALL-KERNEL LEFTOVERS ROUND : the
// worklist dregs the big family rounds left behind -- every one of the 35
// listed faces is a public member or a free function , so EVERY one is called
// directly in its own differential arm : dsu.hpp 's union/find faces ( the
// raw storage get/set pairs , find_no_cache_root -- the compression-free
// walk -- , the cache predicate + cache_root_of_found -- the flatten -- ,
// then the ranked + the rankless boards vs the plain union-find mirror with
// connectivity spot checks ) ; scc_components.hpp 's four faces ( the packed
// ret kernel with its prefix-append contract , the iota view , the order
// face , the entry face -- the partition vs the brute mutual-reachability
// oracle , the emission vs the condensation reverse-topological mirror ) ;
// scc_analysis.hpp 's ordering members ( partial_node_order + the three
// compare faces vs the condensation topological mirror + the member web ) ;
// fold.hpp 's group kernel vs the manual reduce ( the stable-sort run walk ) ;
// cd.hpp 's control dependence pair vs the brute pdom-chain definition and
// the adce flood fixpoint ( my own post-dominator oracle over the transposed
// rows ) ; loop.hpp 's natural loops ( MY dominance intervals off the
// reference dominator tree vs the brute back-edge closure ) + the nesting
// kernel vs the laminar containment oracle ; dom_forest.hpp 's builder vs
// the brute transpose ; bijective.hpp 's five round-trip faces ; color.hpp 's
// five coloring faces ( greedy vs my first-fit , the timeline sweep vs the
// peak clique , both linear scans vs the split + conflict invariants , the
// interference builder vs my neighbor sets ) ; dot.hpp 's two printers vs
// the needle + statement round trip . the degenerate boards ride every
// family : the empty store/board , the lone node , the chain , the self
// loop , the 3-cycle , the empty-exits draw .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_dsu_s122_dsu_scc_order_bits_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_dsu_s122_dsu_scc_order_bits_FILE_

#include "../../../bijective.hpp"
#include "../../../cd.hpp"
#include "../../../color.hpp"
#include "../../../dom_forest.hpp"
#include "../../../dot.hpp"
#include "../../../dsu.hpp"
#include "../../../fold.hpp"
#include "../../../loop.hpp"
#include "../../../scc_analysis.hpp"
#include "../../../scc_components.hpp"
#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_oracles.hpp"
#include "../fuzz_state.hpp"

#include "../dom/s01_dominators_from_entries.hpp"
#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s122_dsu_scc_order_bits(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  std::printf("  [s122]\n");

  // ( s122a ) the dsu faces -- every listed member directly
  {
    // the primitive board : a hand-built chain 3 -> 2 -> 1 -> 0 with ranks ,
    // the raw accessors + the two find walks + the cache pair
    {
      std::vector<uintlen_t> store(8, 0);
      disjoint_set_union_t<pi_version_v, std::span<uintlen_t>> dsu{
          std::span<uintlen_t>(store)};
      dsu.init(4);
      if (dsu.get_range_size() != 4 || !dsu.has_ranks())
        fail("s122-dsu-init", seed);
      g_checks++;
      for (uintlen_t i = 0; i < 4; ++i) {
        if (dsu.get_impl(i) != i || dsu.get_parent(i) != i ||
            dsu.get_rank(i) != 0)
          fail("s122-dsu-pristine", seed);
        g_checks++;
      }
      dsu.set_parent(1, 0);
      dsu.set_parent(2, 1);
      dsu.set_parent(3, 2);
      dsu.set_rank(0, 2);
      dsu.set_rank(1, 1);
      if (dsu.get_rank(0) != 2 || dsu.get_rank(1) != 1 || dsu.get_rank(2) != 0)
        fail("s122-dsu-rank-readback", seed);
      g_checks++;
      // the compression-free walk : the chain stays put
      if (dsu.find_no_cache_root(3) != 0)
        fail("s122-dsu-find-no-cache", seed);
      if (dsu.get_parent(3) != 2 || dsu.get_parent(2) != 1 ||
          dsu.get_parent(1) != 0)
        fail("s122-dsu-no-compress", seed);
      g_checks++;
      // the cache predicate : the flattened-root validity test
      if (dsu.is_cache_root_of_found_valid(0, 3))
        fail("s122-dsu-cache-pre", seed);
      if (!dsu.is_cache_root_of_found_valid(0, 0))
        fail("s122-dsu-cache-self", seed);
      g_checks += 2;
      // the flatten : every chain node lands under the root
      if (dsu.cache_root_of_found(0, 3) != 0)
        fail("s122-dsu-cache-return", seed);
      if (dsu.get_parent(1) != 0 || dsu.get_parent(2) != 0 ||
          dsu.get_parent(3) != 0)
        fail("s122-dsu-flatten", seed);
      if (!dsu.is_cache_root_of_found_valid(0, 3))
        fail("s122-dsu-cache-post", seed);
      if (dsu.find_no_cache_root(3) != 0)
        fail("s122-dsu-flatten-root", seed);
      g_checks += 3;
      // the raw storage face : set_impl/get_impl alias the parent slots
      dsu.set_impl(0, 7);
      if (dsu.get_impl(0) != 7 || dsu.get_parent(0) != 7)
        fail("s122-dsu-impl-alias", seed);
      dsu.set_impl(0, 0);
      if (dsu.get_impl(0) != 0)
        fail("s122-dsu-impl-restore", seed);
      g_checks += 2;
    }
    // the ranked differential : random find_and_unite sequences vs the
    // plain mirror + the connectivity spot checks
    {
      const uintlen_t sz = uintlen_t(2 + g_div.mod(rng(), 11, seed));
      const uintlen_t ops = uintlen_t(8 + g_div.mod(rng(), 40, seed));
      std::vector<uintlen_t> mirror(sz);
      for (uintlen_t v = 0; v < sz; ++v)
        mirror[v] = v;
      auto mfind = [&](uintlen_t x) noexcept {
        while (mirror[x] != x)
          x = mirror[x];
        return x;
      };
      std::vector<uintlen_t> store(2 * sz, 0);
      disjoint_set_union_t<pi_version_v, std::span<uintlen_t>> dsu{
          std::span<uintlen_t>(store)};
      dsu.init(sz);
      for (uintlen_t k = 0; k < ops; ++k) {
        const uintlen_t a = uintlen_t(g_div.mod(rng(), sz, seed));
        const uintlen_t b = uintlen_t(g_div.mod(rng(), sz, seed));
        const bool merged_ref = mfind(a) != mfind(b);
        if (dsu.find_and_unite_root(a, b) != merged_ref)
          fail("s122-dsu-rank-unite-return", seed);
        if (merged_ref)
          mirror[mfind(b)] = mfind(a);
        const uintlen_t ra = dsu.find_and_cache_root(a);
        if (dsu.get_parent(ra) != ra ||
            !dsu.is_cache_root_of_found_valid(ra, a))
          fail("s122-dsu-rank-cache", seed);
        if ((ra == dsu.find_and_cache_root(b)) != (mfind(a) == mfind(b)))
          fail("s122-dsu-rank-pair", seed);
        g_checks++;
        if (k % 8 == 7) {
          for (uintlen_t v = 0; v < sz; ++v)
            if (dsu.is_united(a, v) != (mfind(a) == mfind(v))) {
              fail("s122-dsu-rank-sweep", seed);
              break;
            }
          g_checks++;
        }
      }
    }
    // the rankless differential : the same mirror over the flat board
    {
      const uintlen_t sz = uintlen_t(2 + g_div.mod(rng(), 11, seed));
      const uintlen_t ops = uintlen_t(8 + g_div.mod(rng(), 40, seed));
      std::vector<uintlen_t> mirror(sz);
      for (uintlen_t v = 0; v < sz; ++v)
        mirror[v] = v;
      auto mfind = [&](uintlen_t x) noexcept {
        while (mirror[x] != x)
          x = mirror[x];
        return x;
      };
      std::vector<uintlen_t> store(sz, 0);
      disjoint_set_union_t<pi_version_v, std::span<uintlen_t>> dsu{
          std::span<uintlen_t>(store)};
      dsu.init(sz);
      if (dsu.has_ranks())
        fail("s122-dsu-rankless-board", seed);
      for (uintlen_t k = 0; k < ops; ++k) {
        const uintlen_t a = uintlen_t(g_div.mod(rng(), sz, seed));
        const uintlen_t b = uintlen_t(g_div.mod(rng(), sz, seed));
        const bool merged_ref = mfind(a) != mfind(b);
        if (dsu.rankless_find_and_unite_root(a, b) != merged_ref)
          fail("s122-dsu-rankless-unite-return", seed);
        if (merged_ref)
          mirror[mfind(b)] = mfind(a);
        if ((dsu.find_and_cache_root(a) == dsu.find_and_cache_root(b)) !=
            (mfind(a) == mfind(b)))
          fail("s122-dsu-rankless-pair", seed);
        g_checks++;
      }
      // the full sweep at the end
      for (uintlen_t a = 0; a < sz; ++a)
        for (uintlen_t v = 0; v < sz; ++v)
          if (dsu.is_united(a, v) != (mfind(a) == mfind(v)))
            fail("s122-dsu-rankless-sweep", seed);
      g_checks++;
    }
    // the degenerate boards : the lone node + the empty store
    {
      std::vector<uintlen_t> store1(2, 0);
      disjoint_set_union_t<pi_version_v, std::span<uintlen_t>> d1{
          std::span<uintlen_t>(store1)};
      d1.init(1);
      if (d1.find_and_unite_root(0, 0) || d1.get_parent(0) != 0 ||
          d1.is_united(0, 0) != true)
        fail("s122-dsu-lone", seed);
      g_checks++;
      std::vector<uintlen_t> store0{};
      disjoint_set_union_t<pi_version_v, std::span<uintlen_t>> d0{
          std::span<uintlen_t>(store0)};
      d0.init(0);
      if (d0.get_range_size() != 0 || d0.has_ranks())
        fail("s122-dsu-empty", seed);
      g_checks++;
    }
  }

  // ( s122b ) the scc component faces -- the packed kernel , the iota view ,
  // the order face , the entry face , all vs the brute partition
  {
    fuzz_graph_t sg = make_fuzz_graph(rng, seed, 1, 14, 4);
    const uintlen_t sn = sg.n;
    // the brute mutual-reachability partition ( the first-seen labeling )
    std::vector<uintlen_t> cls(sn, uintlen_t(-1));
    uintlen_t brute_cnt{};
    {
      std::vector<std::vector<uint8_t>> reach(sn, std::vector<uint8_t>(sn, 0));
      for (uintlen_t s = 0; s < sn; ++s) {
        reach[s][s] = 1;
        std::vector<uintlen_t> stack{s};
        while (!stack.empty()) {
          const uintlen_t u = stack.back();
          stack.pop_back();
          for (uintlen_t v : sg.succs[u])
            if (!reach[s][v]) {
              reach[s][v] = 1;
              stack.push_back(v);
            }
        }
      }
      for (uintlen_t v = 0; v < sn; ++v) {
        if (cls[v] != uintlen_t(-1))
          continue;
        for (uintlen_t u = v; u < sn; ++u)
          if (cls[u] == uintlen_t(-1) && reach[v][u] && reach[u][v])
            cls[u] = brute_cnt;
        ++brute_cnt;
      }
    }
    // the canonical brute rows : members sorted in the row , rows sorted
    std::vector<std::vector<uintlen_t>> brute_rows(brute_cnt);
    for (uintlen_t v = 0; v < sn; ++v)
      brute_rows[cls[v]].push_back(v);
    for (auto &&r : brute_rows)
      std::ranges::sort(r);
    std::ranges::sort(brute_rows);
    auto canon = [&](const traversal_result_t<pi_version_v> &sccs) noexcept {
      std::vector<std::vector<uintlen_t>> rows{};
      for (auto &&row : sccs.range())
        rows.emplace_back(row.begin(), row.end());
      for (auto &&r : rows)
        std::ranges::sort(r);
      std::ranges::sort(rows);
      return rows;
    };
    // the entry orders : identity + a drawn shuffle
    std::vector<uintlen_t> ident(sn), shuf(sn);
    for (uintlen_t i = 0; i < sn; ++i) {
      ident[i] = i;
      shuf[i] = i;
    }
    for (uintlen_t i = sn; i-- > 1;) {
      const uintlen_t j = uintlen_t(g_div.mod(rng(), i + 1, seed));
      std::swap(shuf[i], shuf[j]);
    }
    // the raw packed kernel : the prefix-append contract + the layout
    {
      std::vector<uintlen_t> ret{0xabc, 0xabd};
      const uintlen_t k =
          calculate_strongly_connected_components_with_order_get_scc_count<
              pi_version_v>(ret, sg.succs_f, ident);
      if (k != brute_cnt)
        fail("s122-scc-count", seed);
      if (ret.size() != 2 + k + sn)
        fail("s122-scc-layout-size", seed);
      if (ret[0] != 0xabc || ret[1] != 0xabd)
        fail("s122-scc-prefix", seed);
      // the row starts : ascending from 0
      if (k && ret[2] != 0)
        fail("s122-scc-first-start", seed);
      for (uintlen_t s = 0; s + 1 < k; ++s)
        if (ret[2 + s] >= ret[2 + s + 1])
          fail("s122-scc-starts", seed);
      // the members region : a permutation of [ 0 , sn )
      {
        std::vector<uint8_t> seen(sn, 0);
        for (uintlen_t m = 0; m < sn; ++m) {
          const uintlen_t node = ret[2 + k + m];
          if (node >= sn || seen[node])
            fail("s122-scc-members-perm", seed);
          seen[node] = 1;
        }
      }
      // the rows out of the packed ret : the reverse-topological mirror first
      std::vector<std::vector<uintlen_t>> rows(k);
      std::vector<uintlen_t> row_of(sn, uintlen_t(-1));
      for (uintlen_t s = 0; s < k; ++s) {
        const uintlen_t b0 = ret[2 + s];
        const uintlen_t e0 = (s + 1 < k) ? ret[2 + s + 1] : sn;
        for (uintlen_t m = b0; m < e0; ++m) {
          rows[s].push_back(ret[2 + k + m]);
          row_of[ret[2 + k + m]] = s;
        }
      }
      for (uintlen_t u = 0; u < sn; ++u)
        for (uintlen_t v : sg.succs[u])
          if (row_of[v] > row_of[u])
            fail("s122-scc-emission-not-reverse-topological", seed);
      g_checks++;
      for (auto &&r : rows)
        std::ranges::sort(r);
      std::ranges::sort(rows);
      if (rows != brute_rows)
        fail("s122-scc-packed-partition", seed);
      g_checks++;
    }
    // the iota face : the view bounds over the caller 's ret + the rows
    {
      std::vector<uintlen_t> iret{};
      const basic_iota_forest_t<pi_version_v> iota_f =
          calculate_strongly_connected_components_with_order_iota<pi_version_v>(
              iret, sg.succs_f, shuf);
      if (iota_f.edges_index.i != 0 || iota_f.edges_index.n != brute_cnt)
        fail("s122-scc-iota-starts-bounds", seed);
      if (iota_f.nodes_index_index.i != brute_cnt ||
          iota_f.nodes_index_index.n != sn)
        fail("s122-scc-iota-members-bounds", seed);
      // the rows read through the view : the same partition , the shuffled
      // entry order changes nothing . the layout over the caller 's ret :
      // starts at [ 0 , cnt ) , members at [ cnt , cnt + sn )
      std::vector<std::vector<uintlen_t>> rows(brute_cnt);
      for (uintlen_t s = 0; s < brute_cnt; ++s) {
        const uintlen_t b0 = iret[s];
        const uintlen_t e0 = (s + 1 < brute_cnt) ? iret[s + 1] : sn;
        for (uintlen_t m = b0; m < e0; ++m)
          rows[s].push_back(iret[brute_cnt + m]);
        std::ranges::sort(rows[s]);
      }
      std::ranges::sort(rows);
      if (rows != brute_rows)
        fail("s122-scc-iota-partition", seed);
      g_checks++;
      // the prefixed face : the view rides after the caller 's prefix
      std::vector<uintlen_t> iret2{9, 8};
      const basic_iota_forest_t<pi_version_v> iota2 =
          calculate_strongly_connected_components_with_order_iota<pi_version_v>(
              iret2, sg.succs_f, ident);
      if (iota2.edges_index.i != 2 || iret2[0] != 9 || iret2[1] != 8)
        fail("s122-scc-iota-prefix", seed);
      if (iota2.nodes_index_index.i != 2 + brute_cnt ||
          iota2.nodes_index_index.n != sn)
        fail("s122-scc-iota-prefix-bounds", seed);
      g_checks++;
    }
    // the order face : the partition is invariant under the entry order
    {
      const auto a =
          calculate_strongly_connected_components_with_order<pi_version_v>(
              sg.succs_f, ident);
      const auto b =
          calculate_strongly_connected_components_with_order<pi_version_v>(
              sg.succs_f, shuf);
      if (canon(a) != brute_rows || canon(b) != brute_rows)
        fail("s122-scc-order-partition", seed);
      g_checks++;
      // the emission : reverse topological ( every edge crosses backward )
      std::vector<uintlen_t> row_of(sn, uintlen_t(-1));
      {
        uintlen_t r{};
        for (auto &&row : a.range()) {
          for (uintlen_t v : row)
            row_of[v] = r;
          ++r;
        }
      }
      for (uintlen_t u = 0; u < sn; ++u)
        for (uintlen_t v : sg.succs[u])
          if (row_of[v] > row_of[u])
            fail("s122-scc-order-not-reverse-topological", seed);
      g_checks++;
    }
    // the entry face : any entry answers the same partition
    {
      const auto e0 =
          calculate_strongly_connected_components_with_entry<pi_version_v>(
              uintlen_t(0), sg.succs_f);
      if (canon(e0) != brute_rows)
        fail("s122-scc-entry-0", seed);
      const uintlen_t e = uintlen_t(g_div.mod(rng(), sn ? sn : 1, seed));
      const auto ex =
          calculate_strongly_connected_components_with_entry<pi_version_v>(
              e, sg.succs_f);
      if (canon(ex) != brute_rows)
        fail("s122-scc-entry-drawn", seed);
      g_checks++;
    }
    // the degenerate shapes : the empty board , the lone node with and
    // without the self loop , the chain , the 3-cycle
    {
      const std::vector<std::vector<uintlen_t>> shapes[] = {
          std::vector<std::vector<uintlen_t>>{},
          std::vector<std::vector<uintlen_t>>{{}},
          std::vector<std::vector<uintlen_t>>{{0}},
          std::vector<std::vector<uintlen_t>>{{1}, {2}, {}, {}},
          std::vector<std::vector<uintlen_t>>{{1}, {2}, {0}},
      };
      for (const auto &shape : shapes) {
        const uintlen_t nn = uintlen_t(shape.size());
        // the brute partition of the shape
        std::vector<uintlen_t> scls(nn, uintlen_t(-1));
        uintlen_t scnt{};
        {
          std::vector<std::vector<uint8_t>> reach(nn,
                                                  std::vector<uint8_t>(nn, 0));
          for (uintlen_t s = 0; s < nn; ++s) {
            reach[s][s] = 1;
            std::vector<uintlen_t> stack{s};
            while (!stack.empty()) {
              const uintlen_t u = stack.back();
              stack.pop_back();
              for (uintlen_t v : shape[u])
                if (!reach[s][v]) {
                  reach[s][v] = 1;
                  stack.push_back(v);
                }
            }
          }
          for (uintlen_t v = 0; v < nn; ++v) {
            if (scls[v] != uintlen_t(-1))
              continue;
            for (uintlen_t u = v; u < nn; ++u)
              if (scls[u] == uintlen_t(-1) && reach[v][u] && reach[u][v])
                scls[u] = scnt;
            ++scnt;
          }
        }
        std::vector<std::vector<uintlen_t>> want_rows(scnt);
        for (uintlen_t v = 0; v < nn; ++v)
          want_rows[scls[v]].push_back(v);
        for (auto &&r : want_rows)
          std::ranges::sort(r);
        std::ranges::sort(want_rows);
        const auto forest = make_basic_forest<pi_version_v>(shape);
        std::vector<uintlen_t> order(nn);
        for (uintlen_t i = 0; i < nn; ++i)
          order[i] = i;
        std::vector<uintlen_t> ret{};
        const uintlen_t k =
            calculate_strongly_connected_components_with_order_get_scc_count<
                pi_version_v>(ret, forest, order);
        if (k != scnt || ret.size() != k + nn)
          fail("s122-scc-shape-count", seed);
        const auto ord =
            calculate_strongly_connected_components_with_order<pi_version_v>(
                forest, order);
        if (canon(ord) != want_rows)
          fail("s122-scc-shape-order", seed);
        const auto ent =
            calculate_strongly_connected_components_with_entry<pi_version_v>(
                uintlen_t(0), forest);
        if (canon(ent) != want_rows)
          fail("s122-scc-shape-entry", seed);
        std::vector<uintlen_t> iret{};
        const basic_iota_forest_t<pi_version_v> iota_f =
            calculate_strongly_connected_components_with_order_iota<
                pi_version_v>(iret, forest, order);
        if (iota_f.edges_index.n != scnt || iota_f.nodes_index_index.n != nn)
          fail("s122-scc-shape-iota", seed);
        g_checks++;
      }
    }
  }

  // ( s122c ) the scc analysis order bits -- the four ordering members vs
  // the condensation topological mirror + the member consistency web
  {
    fuzz_graph_t sg = make_fuzz_graph(rng, seed, 1, 14, 4);
    const uintlen_t sn = sg.n;
    // the brute partition + the condensation closure
    std::vector<uintlen_t> cls(sn, uintlen_t(-1));
    uintlen_t brute_cnt{};
    {
      std::vector<std::vector<uint8_t>> reach(sn, std::vector<uint8_t>(sn, 0));
      for (uintlen_t s = 0; s < sn; ++s) {
        reach[s][s] = 1;
        std::vector<uintlen_t> stack{s};
        while (!stack.empty()) {
          const uintlen_t u = stack.back();
          stack.pop_back();
          for (uintlen_t v : sg.succs[u])
            if (!reach[s][v]) {
              reach[s][v] = 1;
              stack.push_back(v);
            }
        }
      }
      for (uintlen_t v = 0; v < sn; ++v) {
        if (cls[v] != uintlen_t(-1))
          continue;
        for (uintlen_t u = v; u < sn; ++u)
          if (cls[u] == uintlen_t(-1) && reach[v][u] && reach[u][v])
            cls[u] = brute_cnt;
        ++brute_cnt;
      }
    }
    std::vector<std::vector<uintlen_t>> comp_adj(brute_cnt);
    for (uintlen_t u = 0; u < sn; ++u)
      for (uintlen_t v : sg.succs[u])
        if (cls[u] != cls[v])
          comp_adj[cls[u]].push_back(cls[v]);
    std::vector<std::vector<uint8_t>> creach(
        brute_cnt, std::vector<uint8_t>(brute_cnt, 0));
    for (uintlen_t a = 0; a < brute_cnt; ++a) {
      std::vector<uintlen_t> stack{a};
      std::vector<uint8_t> seen(brute_cnt, 0);
      while (!stack.empty()) {
        const uintlen_t u = stack.back();
        stack.pop_back();
        for (uintlen_t v : comp_adj[u])
          if (!seen[v]) {
            seen[v] = 1;
            creach[a][v] = 1;
            stack.push_back(v);
          }
      }
    }
    const auto an =
        calculate_strongly_connected_components_analysis<pi_version_v>(
            sg.succs_f);
    if (an.sccs.node_count() != brute_cnt ||
        an.dag_of_sccs.node_count() != brute_cnt)
      fail("s122-analysis-count", seed);
    g_checks++;
    // the partition the order bits ride on
    for (uintlen_t u = 0; u < sn; ++u)
      for (uintlen_t v = 0; v < sn; ++v)
        if ((an.scc_indices_of_node[u] == an.scc_indices_of_node[v]) !=
            (cls[u] == cls[v]))
          fail("s122-analysis-partition", seed);
    g_checks++;
    const auto pno = [&](uintlen_t x) noexcept {
      return an.partial_node_order(x);
    };
    // the topological mirror : every cross edge walks pno non-decreasing ,
    // every condensation-reachable pair walks it strictly
    for (uintlen_t u = 0; u < sn; ++u)
      for (uintlen_t v : sg.succs[u])
        if (cls[u] != cls[v] && pno(u) > pno(v))
          fail("s122-order-monotone", seed);
    g_checks++;
    for (uintlen_t u = 0; u < sn; ++u)
      for (uintlen_t v = 0; v < sn; ++v)
        if (u != v && creach[cls[u]][cls[v]] && pno(u) >= pno(v))
          fail("s122-order-strict", seed);
    g_checks++;
    // the member web : the two compare faces answer partial_node_order
    auto twfn = an.three_way_compare_fn();
    auto cmpfn = an.compare_fn();
    for (uintlen_t u = 0; u < sn; ++u)
      for (uintlen_t v = 0; v < sn; ++v) {
        if (an.three_way_compare_order(u, v) != (pno(u) <=> pno(v)))
          fail("s122-tw-order", seed);
        if (twfn(u, v) != an.three_way_compare_order(u, v))
          fail("s122-tw-fn", seed);
        if (cmpfn(u, v) != (pno(u) < pno(v)))
          fail("s122-cmp-fn", seed);
        if ((an.three_way_compare_order(u, v) ==
             std::partial_ordering::equivalent) != (cls[u] == cls[v]))
          fail("s122-equiv", seed);
      }
    g_checks++;
  }

  // ( s122d ) the fold -- the group kernel vs the manual reduce
  {
    const uintlen_t fn = uintlen_t(1 + g_div.mod(rng(), 14, seed));
    std::vector<uintlen_t> klass(fn);
    for (auto &&k : klass)
      k = uintlen_t(g_div.mod(rng(), 1 + g_div.mod(rng(), 6, seed), seed));
    const auto cmp = [&klass](uintlen_t a,
                              uintlen_t b) noexcept -> std::strong_ordering {
      return klass[a] <=> klass[b];
    };
    const auto groups =
        calculate_equal_expression_gropus<pi_version_v>(fn, cmp);
    // the manual reduce : the stable sort by class then the run walk
    std::vector<uintlen_t> want_edges(fn);
    for (uintlen_t i = 0; i < fn; ++i)
      want_edges[i] = i;
    std::stable_sort(
        want_edges.begin(), want_edges.end(),
        [&](uintlen_t a, uintlen_t b) noexcept { return klass[a] < klass[b]; });
    std::vector<uintlen_t> want_nodes{};
    for (uintlen_t k = 0; k < fn; ++k)
      if (k == 0 || klass[want_edges[k]] != klass[want_edges[k - 1]])
        want_nodes.push_back(k);
    if (groups.edges != want_edges || groups.nodes_index != want_nodes)
      fail("s122-fold-reduce", seed);
    g_checks++;
    // the degenerate folds : the empty domain , the lone expression , the
    // all-equal board , the all-distinct board
    {
      const auto empty = calculate_equal_expression_gropus<pi_version_v>(
          uintlen_t(0), [](uintlen_t, uintlen_t) noexcept {
            return std::strong_ordering::equivalent;
          });
      if (!empty.edges.empty() || !empty.nodes_index.empty())
        fail("s122-fold-empty", seed);
      g_checks++;
      const auto lone = calculate_equal_expression_gropus<pi_version_v>(
          uintlen_t(1), [](uintlen_t, uintlen_t) noexcept {
            return std::strong_ordering::equivalent;
          });
      if (lone.edges != std::vector<uintlen_t>{0} ||
          lone.nodes_index != std::vector<uintlen_t>{0})
        fail("s122-fold-lone", seed);
      g_checks++;
      const auto flat = calculate_equal_expression_gropus<pi_version_v>(
          uintlen_t(7), [](uintlen_t, uintlen_t) noexcept {
            return std::strong_ordering::equivalent;
          });
      if (flat.edges != std::vector<uintlen_t>{0, 1, 2, 3, 4, 5, 6} ||
          flat.nodes_index != std::vector<uintlen_t>{0})
        fail("s122-fold-all-equal", seed);
      g_checks++;
      const auto solo = calculate_equal_expression_gropus<pi_version_v>(
          uintlen_t(7),
          [](uintlen_t a, uintlen_t b) noexcept { return a <=> b; });
      if (solo.edges != std::vector<uintlen_t>{0, 1, 2, 3, 4, 5, 6} ||
          solo.nodes_index != std::vector<uintlen_t>{0, 1, 2, 3, 4, 5, 6})
        fail("s122-fold-all-distinct", seed);
      g_checks++;
    }
  }

  // ( s122e ) the control dependence pair -- the forest vs the brute
  // pdom-chain definition , the live query vs the adce flood fixpoint
  {
    fuzz_graph_t g = make_fuzz_graph(rng, seed, 2, 9, 3);
    std::vector<uintlen_t> exits{};
    for (uintlen_t b = 0; b < g.n; ++b)
      if (g.succs[b].empty())
        exits.push_back(b);
    if (g_div.mod(rng(), 4, seed) == 0)
      exits.clear(); // the empty-exits degenerate draw
    // my own post-dominator oracle : the reference dominator fixpoint over
    // the transposed rows with the exits as entries
    std::vector<std::vector<uintlen_t>> pred_rows(g.n);
    for (uintlen_t u = 0; u < g.n; ++u)
      for (uintlen_t v : g.succs[u])
        pred_rows[v].push_back(u);
    const ref_dominators_t post_ref(pred_rows, exits);
    std::vector<uintlen_t> pdoms(g.n, uintlen_t(-1));
    for (uintlen_t b = 0; b < g.n; ++b)
      if (post_ref.idom[b] != uintlen_t(-1))
        pdoms[b] = (post_ref.idom[b] == post_ref.root) ? b : post_ref.idom[b];
    // the ancestor test over my own pdom tree
    auto at_or_above = [&](uintlen_t ctrl, uintlen_t x) noexcept {
      if (pdoms[x] == uintlen_t(-1))
        return false;
      uintlen_t cur = x;
      for (uintlen_t guard = 0; guard < g.n + 2; ++guard) {
        if (cur == ctrl)
          return true;
        if (pdoms[cur] == cur)
          return false;
        cur = pdoms[cur];
      }
      return false;
    };
    const auto cdf =
        make_control_dependence_forest<pi_version_v>(pdoms, g.succs_f);
    // the brute definition : c depends on b iff some succ s of b has c at
    // or above it and b itself does not
    for (uintlen_t b = 0; b < g.n; ++b)
      for (uintlen_t cc = 0; cc < g.n; ++cc) {
        bool want = false;
        if (cc != b && pdoms[cc] != uintlen_t(-1))
          for (uintlen_t s : g.succs[b])
            if (pdoms[s] != uintlen_t(-1) && at_or_above(cc, s) &&
                !at_or_above(cc, b)) {
              want = true;
              break;
            }
        const bool have =
            std::ranges::find(cdf.range()[cc], b) != cdf.range()[cc].end();
        if (want != have)
          fail("s122-cd", seed);
        g_checks++;
      }
    // the live control dependences : the adce flood vs the fixpoint
    {
      std::vector<uint8_t> obs(g.n, 0);
      for (uintlen_t b = 0; b < g.n; ++b)
        obs[b] = uint8_t(g_div.mod(rng(), 100, seed) < 25);
      const auto live_cb = calculate_live_control_dependences<pi_version_v>(
          cdf, [&](uintlen_t b) noexcept { return !!obs[b]; });
      std::vector<uint8_t> live(g.n, 0);
      for (bool changed = true; changed;) {
        changed = false;
        for (uintlen_t b = 0; b < g.n; ++b) {
          if (live[b])
            continue;
          for (uintlen_t cc = 0; cc < g.n; ++cc)
            if ((obs[cc] || live[cc]) &&
                std::ranges::find(cdf.range()[cc], b) !=
                    cdf.range()[cc].end()) {
              live[b] = 1;
              changed = true;
              break;
            }
        }
      }
      std::vector<uintlen_t> want_live{};
      for (uintlen_t b = 0; b < g.n; ++b)
        if (live[b])
          want_live.push_back(b);
      std::vector<uintlen_t> got_live = live_cb;
      std::ranges::sort(got_live);
      if (got_live != want_live)
        fail("s122-cd-live", seed);
      g_checks++;
    }
  }

  // ( s122f ) the natural loops + the nesting -- MY dominance intervals off
  // the reference dominator tree , the kernel rows vs the brute back-edge
  // closure , the nesting vs the laminar containment oracle
  {
    auto loops_face_ =
        [&](const std::vector<std::vector<uintlen_t>> &succs,
            MJZ_MAYBE_UNUSED const std::vector<uintlen_t> &entries,
            const ref_dominators_t &dom_ref) noexcept {
          const uintlen_t nn = uintlen_t(succs.size());
          // my own intervals : the dom-tree children + the pre/post walk
          std::vector<uintlen_t> clean(nn, uintlen_t(-1));
          for (uintlen_t b = 0; b < nn; ++b)
            if (dom_ref.idom[b] != uintlen_t(-1))
              clean[b] =
                  (dom_ref.idom[b] == dom_ref.root) ? b : dom_ref.idom[b];
          std::vector<std::vector<uintlen_t>> kids(nn);
          for (uintlen_t b = 0; b < nn; ++b)
            if (clean[b] != uintlen_t(-1) && clean[b] != b)
              kids[clean[b]].push_back(b);
          std::vector<uintlen_t> ib(nn, 0), ie(nn, 0);
          {
            uintlen_t timer{};
            std::vector<std::pair<uintlen_t, uint32_t>> stk{};
            for (uintlen_t r = 0; r < nn; ++r) {
              if (ib[r] != 0)
                continue;
              if (dom_ref.idom[r] != dom_ref.root)
                continue; // only the tree roots enter the walk
              ib[r] = ++timer;
              stk.push_back({r, 0});
              while (!stk.empty()) {
                const uintlen_t node = stk.back().first;
                const uintlen_t ci = stk.back().second;
                if (ci < kids[node].size()) {
                  stk.back().second = ci + 1;
                  const uintlen_t child = kids[node][ci];
                  ib[child] = ++timer;
                  stk.push_back({child, 0});
                } else {
                  ie[node] = ++timer;
                  stk.pop_back();
                }
              }
            }
          }
          // my own pred rows
          std::vector<std::vector<uintlen_t>> preds(nn);
          for (uintlen_t u = 0; u < nn; ++u)
            for (uintlen_t v : succs[u])
              preds[v].push_back(u);
          // the dominance face with the unreachable-header guard
          auto dom_of = [&](uintlen_t v, uintlen_t u) noexcept {
            if (dom_ref.idom[v] == uintlen_t(-1))
              return false;
            return dom_ref.dominates(v, u);
          };
          // the brute natural loops : the back-edge sources + the pred closure
          // that never crosses the header
          std::vector<std::vector<uintlen_t>> want_rows{};
          std::vector<uintlen_t> headers{};
          for (uintlen_t v = 0; v < nn; ++v) {
            std::vector<uintlen_t> back{};
            for (uintlen_t u : preds[v])
              if (dom_of(v, u))
                back.push_back(u);
            if (back.empty())
              continue;
            std::vector<uint8_t> in_loop(nn, 0);
            in_loop[v] = 1;
            // the header NEVER walks its own preds -- a self back edge ( u ==
            // v ) is the whole loop { v } on its own ; seeding the stack with
            // the header would cross it and swallow the whole upstream basin
            // ( everything that merely REACHES the header )
            std::vector<uintlen_t> stk{};
            for (uintlen_t u : back) {
              in_loop[u] = 1;
              if (u != v)
                stk.push_back(u);
            }
            while (!stk.empty()) {
              const uintlen_t u = stk.back();
              stk.pop_back();
              for (uintlen_t p : preds[u])
                if (!in_loop[p] && dom_ref.idom[p] != uintlen_t(-1)) {
                  in_loop[p] = 1; // the closure rides the reachable subgraph
                  stk.push_back(p);
                }
            }
            std::vector<uintlen_t> members{};
            for (uintlen_t w = 0; w < nn; ++w)
              if (in_loop[w])
                members.push_back(w);
            want_rows.push_back(std::move(members));
            headers.push_back(v);
          }
          const uintlen_t lcnt = uintlen_t(want_rows.size());
          // the kernel over my intervals + my preds
          const auto preds_f = make_basic_forest<pi_version_v>(preds);
          const auto got =
              calculate_natural_loops_with_header_given_dominance_intervals<
                  pi_version_v>(ib, ie, preds_f, false);
          if (got.nodes_index.size() != lcnt)
            fail("s122-loops-row-count", seed);
          for (uintlen_t k = 0; k < lcnt; ++k) {
            const auto &&row = got.range()[k];
            if (uintlen_t(std::ranges::size(row)) != want_rows[k].size())
              fail("s122-loops-row-size", seed);
            else if (uintlen_t(*row.begin()) != headers[k])
              fail("s122-loops-header-first", seed);
            std::vector<uintlen_t> gotm(row.begin(), row.end());
            std::ranges::sort(gotm);
            if (gotm != want_rows[k])
              fail("s122-loops-members", seed);
          }
          g_checks++;
          // the empty-row face : every non-header node grows a row
          const auto got1 =
              calculate_natural_loops_with_header_given_dominance_intervals<
                  pi_version_v>(ib, ie, preds_f, true);
          if (got1.nodes_index.size() != nn)
            fail("s122-loops-empty-row-count", seed);
          for (uintlen_t k = 0; k < lcnt; ++k)
            if (!std::ranges::equal(got1.range()[headers[k]], got.range()[k]))
              fail("s122-loops-empty-row-content", seed);
          g_checks++;
          // the nesting : my laminar containment oracle
          {
            // the laminarity of the brute family ( disjoint or nested )
            for (uintlen_t j = 0; j < lcnt; ++j)
              for (uintlen_t k = j + 1; k < lcnt; ++k) {
                uintlen_t common = 0;
                for (uintlen_t x : want_rows[j])
                  if (std::binary_search(want_rows[k].begin(),
                                         want_rows[k].end(), x))
                    ++common;
                if (common != 0 && common != want_rows[j].size() &&
                    common != want_rows[k].size())
                  fail("s122-loops-laminar", seed);
              }
            std::vector<uintlen_t> want_inner(nn, uintlen_t(-1)),
                want_outer(lcnt, 0), want_nest(lcnt, 0);
            for (uintlen_t b = 0; b < nn; ++b) {
              uintlen_t best = uintlen_t(-1);
              for (uintlen_t k = 0; k < lcnt; ++k)
                if (std::binary_search(want_rows[k].begin(), want_rows[k].end(),
                                       b))
                  if (best == uintlen_t(-1) ||
                      want_rows[k].size() < want_rows[best].size())
                    best = k;
              want_inner[b] = best;
            }
            for (uintlen_t k = 0; k < lcnt; ++k) {
              uintlen_t best = k;
              uintlen_t best_sz = want_rows[k].size();
              uintlen_t cnt{};
              for (uintlen_t j = 0; j < lcnt; ++j) {
                if (j == k)
                  continue;
                bool cont = want_rows[j].size() > want_rows[k].size();
                if (cont)
                  for (uintlen_t x : want_rows[k])
                    if (!std::binary_search(want_rows[j].begin(),
                                            want_rows[j].end(), x)) {
                      cont = false;
                      break;
                    }
                if (cont) {
                  ++cnt;
                  if (want_rows[j].size() > best_sz) {
                    best_sz = want_rows[j].size();
                    best = j;
                  }
                }
              }
              want_outer[k] = cnt ? best : k;
              want_nest[k] = cnt;
            }
            std::vector<uintlen_t> inner(nn, 0), outer(lcnt, 0), nest(lcnt, 0);
            calculate_nesting_of_natural_loop_headers<pi_version_v>(
                got, inner, outer, nest);
            for (uintlen_t b = 0; b < nn; ++b)
              if (inner[b] != want_inner[b])
                fail("s122-nest-inner", seed);
            for (uintlen_t k = 0; k < lcnt; ++k) {
              if (outer[k] != want_outer[k])
                fail("s122-nest-outer", seed);
              if (nest[k] != want_nest[k])
                fail("s122-nest-depth", seed);
            }
            g_checks++;
          }
        };
    // the live cfg rides the s1 reference ( the harness 's own oracle )
    loops_face_(c.raw_succs, c.entries, ref);
    // the degenerate boards : the lone self loop , the loop-free chain
    {
      const std::vector<std::vector<uintlen_t>> lone{{0}};
      const std::vector<uintlen_t> lone_entries{0};
      const ref_dominators_t lone_ref(lone, lone_entries);
      loops_face_(lone, lone_entries, lone_ref);
    }
    {
      const std::vector<std::vector<uintlen_t>> chain{{1}, {2}, {}, {}};
      const std::vector<uintlen_t> chain_entries{0};
      const ref_dominators_t chain_ref(chain, chain_entries);
      loops_face_(chain, chain_entries, chain_ref);
    }
  }

  // ( s122g ) the dominator forest helper -- the builder vs the brute
  // transpose over the reference idoms
  {
    std::vector<uintlen_t> clean(n, uintlen_t(-1));
    for (uintlen_t b = 0; b < n; ++b)
      if (ref.idom[b] != uintlen_t(-1))
        clean[b] = (ref.idom[b] == ref.root) ? b : ref.idom[b];
    std::vector<std::vector<uintlen_t>> want(n);
    for (uintlen_t v = 0; v < n; ++v)
      if (clean[v] != uintlen_t(-1) && clean[v] != v)
        want[clean[v]].push_back(v); // the ascending child order
    const auto forest =
        make_dominator_forest_given_dominators<pi_version_v>(clean);
    if (forest.node_count() != n || !forest.invariant())
      fail("s122-domforest-shape", seed);
    for (uintlen_t x = 0; x < n; ++x) {
      std::vector<uintlen_t> got(forest.range()[x].begin(),
                                 forest.range()[x].end());
      std::ranges::sort(got);
      if (got != want[x])
        fail("s122-domforest-children", seed);
      g_checks++;
    }
    // the pipeline 's own forest over the same board agrees
    for (uintlen_t x = 0; x < n; ++x) {
      std::vector<uintlen_t> got(f.dom_forest_.range()[x].begin(),
                                 f.dom_forest_.range()[x].end());
      std::ranges::sort(got);
      if (got != want[x])
        fail("s122-domforest-pipeline", seed);
      g_checks++;
    }
  }

  // ( s122h ) the bijective round-trip faces
  {
    const uintlen_t bn = uintlen_t(2 + g_div.mod(rng(), 14, seed));
    std::vector<uintlen_t> perm = make_index_vector_range<pi_version_v>(bn);
    for (uintlen_t i = 0; i + 1 < bn; ++i) {
      const uintlen_t j = uintlen_t(i + g_div.mod(rng(), bn - i, seed));
      std::swap(perm[i], perm[j]);
    }
    // the original order transform : the closure piped over iota answers
    // the source row
    {
      auto view = std::views::iota(uintlen_t(0), bn) |
                  original_order_transform<pi_version_v>(perm);
      for (uintlen_t i = 0; i < bn; ++i)
        if (view[uintlen_t(i)] != perm[i])
          fail("s122-orig-order", seed);
      g_checks++;
    }
    // the transformer ordering : distinct keys answer the exact sorted
    // permutation
    {
      const auto got = optimize_transformer_ordering<pi_version_v>(
          bn, [&perm](uintlen_t v) noexcept { return perm[v]; });
      std::vector<uintlen_t> want = make_index_vector_range<pi_version_v>(bn);
      std::ranges::sort(want, std::ranges::less{},
                        [&perm](uintlen_t v) noexcept { return perm[v]; });
      if (got != want)
        fail("s122-ordering-distinct", seed);
      g_checks++;
    }
    // the duplicate-key face : a permutation of the ids , sorted by key
    {
      std::vector<uintlen_t> keys(bn);
      for (auto &&k : keys)
        k = uintlen_t(g_div.mod(rng(), 3, seed));
      const auto got = optimize_transformer_ordering<pi_version_v>(
          bn, [&keys](uintlen_t v) noexcept { return keys[v]; });
      std::vector<uint8_t> seen(bn, 0);
      for (uintlen_t v : got) {
        if (v >= bn || seen[v])
          fail("s122-ordering-perm", seed);
        seen[v] = 1;
      }
      for (uintlen_t i = 0; i + 1 < bn; ++i)
        if (keys[got[i]] > keys[got[i + 1]])
          fail("s122-ordering-sorted", seed);
      g_checks++;
    }
    // the gathers : the forward face vs the manual gather , the inverse
    // face vs my own inverse , the round trip back to the source
    {
      std::vector<uintlen_t> data(bn);
      for (uintlen_t i = 0; i < bn; ++i)
        data[i] = i * 5u + 1u;
      const auto fwd = make_reorder_bijective_transform_indices<pi_version_v>(
          perm, data.begin());
      for (uintlen_t p = 0; p < bn; ++p)
        if (fwd[p] != data[perm[p]])
          fail("s122-gather", seed);
      std::vector<uintlen_t> my_inv(bn, uintlen_t(-1));
      for (uintlen_t i = 0; i < bn; ++i)
        my_inv[perm[i]] = i;
      const auto inv =
          make_reorder_inv_bijective_transform_indices<pi_version_v>(
              perm, data.begin());
      for (uintlen_t p = 0; p < bn; ++p)
        if (inv[p] != data[my_inv[p]])
          fail("s122-inv-gather", seed);
      const auto back =
          make_reorder_inv_bijective_transform_indices<pi_version_v>(
              perm, fwd.begin());
      for (uintlen_t p = 0; p < bn; ++p)
        if (back[p] != data[p])
          fail("s122-roundtrip", seed);
      g_checks += 3;
    }
    // the in-place reorder : the gather + the identity reset of the map
    {
      std::vector<uintlen_t> map2 = perm;
      std::vector<uintlen_t> data2(bn);
      for (uintlen_t i = 0; i < bn; ++i)
        data2[i] = i * 5u + 1u;
      std::vector<uintlen_t> want2(bn);
      for (uintlen_t p = 0; p < bn; ++p)
        want2[p] = data2[map2[p]];
      reorder_range_bijective_transform_indices<pi_version_v>(map2,
                                                              data2.begin());
      for (uintlen_t p = 0; p < bn; ++p) {
        if (data2[p] != want2[p])
          fail("s122-reorder-gather", seed);
        if (map2[p] != p)
          fail("s122-reorder-reset", seed);
      }
      g_checks += 2;
    }
    // the degenerate boards : the empty map and the lone identity
    {
      std::vector<uintlen_t> empty_map{};
      std::vector<uintlen_t> empty_data{};
      const auto g0 = make_reorder_bijective_transform_indices<pi_version_v>(
          empty_map, empty_data.begin());
      if (!g0.empty())
        fail("s122-gather-empty", seed);
      reorder_range_bijective_transform_indices<pi_version_v>(
          empty_map, empty_data.begin());
      if (!empty_data.empty() || !empty_map.empty())
        fail("s122-reorder-empty", seed);
      std::vector<uintlen_t> one_map{0};
      std::vector<uintlen_t> one_data{42};
      reorder_range_bijective_transform_indices<pi_version_v>(one_map,
                                                              one_data.begin());
      if (one_data[0] != 42 || one_map[0] != 0)
        fail("s122-reorder-lone", seed);
      g_checks++;
    }
  }

  // ( s122i ) the coloring faces -- greedy vs my first fit , the timeline
  // sweep vs the peak clique , both linear scans vs the split + conflict
  // invariants , the interference builder vs my neighbor sets
  {
    // the greedy by order : the reference first fit over the same order
    const uintlen_t cn = uintlen_t(2 + g_div.mod(rng(), 11, seed));
    std::vector<std::vector<uintlen_t>> adj(cn);
    std::vector<std::vector<uint8_t>> neigh(cn, std::vector<uint8_t>(cn, 0));
    {
      const uintlen_t pairs = uintlen_t(g_div.mod(rng(), 2 * cn + 2, seed));
      for (uintlen_t k = 0; k < pairs; ++k) {
        const uintlen_t u = uintlen_t(g_div.mod(rng(), cn, seed));
        const uintlen_t v = uintlen_t(g_div.mod(rng(), cn, seed));
        if (u == v)
          continue;
        adj[u].push_back(v);
        adj[v].push_back(u);
        neigh[u][v] = neigh[v][u] = 1;
        if (g_div.mod(rng(), 6, seed) == 0) { // the duplicate edge face
          adj[u].push_back(v);
          adj[v].push_back(u);
        }
      }
    }
    std::vector<uintlen_t> order(cn);
    for (uintlen_t i = 0; i < cn; ++i)
      order[i] = i;
    for (uintlen_t i = 0; i + 1 < cn; ++i) {
      const uintlen_t j = uintlen_t(i + g_div.mod(rng(), cn - i, seed));
      std::swap(order[i], order[j]);
    }
    const auto cf = make_basic_forest<pi_version_v>(adj);
    const auto [gcols, gcnt] =
        color_graph_greedy_by_order<pi_version_v>(cf, order);
    {
      // my first fit
      std::vector<uintlen_t> wcols(cn, uintlen_t(-1));
      uintlen_t wcnt{};
      for (uintlen_t i : order) {
        std::vector<uint8_t> used(wcnt + 1, 0);
        for (uintlen_t j : adj[i])
          if (wcols[j] != uintlen_t(-1))
            used[wcols[j]] = 1;
        uintlen_t pick = wcnt;
        for (uintlen_t cc = 0; cc < wcnt; ++cc)
          if (!used[cc]) {
            pick = cc;
            break;
          }
        wcols[i] = pick;
        wcnt = std::max(wcnt, pick + 1);
      }
      if (gcols != wcols || gcnt != wcnt)
        fail("s122-greedy-by-order", seed);
      g_checks++;
      // the validity + the degree bound
      uintlen_t max_deg{};
      for (uintlen_t u = 0; u < cn; ++u) {
        uintlen_t deg{};
        for (uintlen_t v = 0; v < cn; ++v)
          deg += neigh[u][v];
        max_deg = std::max(max_deg, deg);
        for (uintlen_t v : adj[u])
          if (gcols[u] == gcols[v])
            fail("s122-greedy-validity", seed);
        for (uintlen_t col : gcols)
          if (col != uintlen_t(-1) && col >= gcnt)
            fail("s122-greedy-color-range", seed);
      }
      if (gcnt > max_deg + 1)
        fail("s122-greedy-bound", seed);
      g_checks++;
    }
    // the timeline colorer : the sweep peak is the exact answer
    const uintlen_t tcount = uintlen_t(2 + g_div.mod(rng(), 18, seed));
    std::vector<basic_index_range_t<pi_version_v>> tls(tcount);
    for (uintlen_t i = 0; i < tcount; ++i) {
      const uintlen_t beg = uintlen_t(g_div.mod(rng(), 40, seed));
      const uintlen_t len = uintlen_t(g_div.mod(rng(), 9, seed));
      tls[i] = basic_index_range_t<pi_version_v>{.i = beg, .n = len};
    }
    const auto [tc, tcc] = color_timeline<pi_version_v>(tls);
    {
      uintlen_t peak{};
      {
        std::vector<std::pair<uintlen_t, uint32_t>> evs{};
        for (uintlen_t i = 0; i < tcount; ++i) {
          if (!tls[i].n)
            continue;
          evs.push_back({tls[i].i, 1});
          evs.push_back({tls[i].ending(), 0});
        }
        std::ranges::sort(evs); // the ends walk before the starts at a tie
        uintlen_t active{};
        for (auto &&e : evs) {
          active += e.second ? 1u : 0u;
          active -= e.second ? 0u : 1u;
          peak = std::max(peak, active);
        }
      }
      for (uintlen_t i = 0; i < tcount; ++i) {
        if (!tls[i].n) {
          if (tc[i] != uintlen_t(-1))
            fail("s122-timeline-empty", seed);
          continue;
        }
        if (tc[i] == uintlen_t(-1) || tc[i] >= tcc)
          fail("s122-timeline-color-range", seed);
      }
      for (uintlen_t a = 0; a < tcount; ++a)
        for (uintlen_t b = a + 1; b < tcount; ++b) {
          const bool overlap = tls[a].n && tls[b].n &&
                               tls[a].i < tls[b].ending() &&
                               tls[b].i < tls[a].ending();
          if (overlap && tc[a] == tc[b])
            fail("s122-timeline-overlap", seed);
        }
      if (tcc != peak)
        fail("s122-timeline-peak", seed);
      g_checks++;
    }
    // the interference builder : the rows vs my neighbor sets
    {
      const auto ig = build_interference_undirected_graph<pi_version_v>(
          tcount, [&](uintlen_t a, uintlen_t b) noexcept {
            return tls[a].n && tls[b].n && tls[a].i < tls[b].ending() &&
                   tls[b].i < tls[a].ending();
          });
      std::vector<std::vector<uintlen_t>> want_rows(tcount);
      uintlen_t pair_cnt{};
      for (uintlen_t a = 0; a < tcount; ++a)
        for (uintlen_t b = a + 1; b < tcount; ++b) {
          const bool overlap = tls[a].n && tls[b].n &&
                               tls[a].i < tls[b].ending() &&
                               tls[b].i < tls[a].ending();
          if (overlap) {
            want_rows[a].push_back(b);
            want_rows[b].push_back(a);
            ++pair_cnt;
          }
        }
      if (ig.node_count() != tcount || ig.edge_count() != 2 * pair_cnt)
        fail("s122-interference-shape", seed);
      if (!ig.invariant())
        fail("s122-interference-invariant", seed);
      for (uintlen_t u = 0; u < tcount; ++u) {
        std::vector<uintlen_t> got(ig.range()[u].begin(), ig.range()[u].end());
        std::ranges::sort(got);
        std::ranges::sort(want_rows[u]);
        if (got != want_rows[u])
          fail("s122-interference-neighbors", seed);
        g_checks++;
      }
    }
    // the linear scan family : the split + the conflict invariants vs my
    // own peak sweep
    {
      const uintlen_t rcount = uintlen_t(1 + g_div.mod(rng(), 4, seed));
      const uintlen_t rcount2 = uintlen_t(g_div.mod(rng(), 9, seed));
      std::vector<std::array<uintlen_t, 3>> live(rcount2);
      for (uintlen_t k = 0; k < rcount2; ++k) {
        live[k][0] = k; // the source
        live[k][1] = uintlen_t(g_div.mod(rng(), 12, seed));
        live[k][2] = uintlen_t(1 + g_div.mod(rng(), 5, seed));
      }
      uintlen_t peak{};
      {
        std::vector<std::pair<uintlen_t, uint32_t>> evs{};
        for (uintlen_t k = 0; k < rcount2; ++k) {
          evs.push_back({live[k][1], 1});
          evs.push_back({live[k][1] + live[k][2], 0});
        }
        std::ranges::sort(evs);
        uintlen_t active{};
        for (auto &&e : evs) {
          active += e.second ? 1u : 0u;
          active -= e.second ? 0u : 1u;
          peak = std::max(peak, active);
        }
      }
      const uintlen_t used_want = std::min(peak, rcount);
      const uintlen_t spilled_want = peak - used_want;
      auto ranges_overlap = [&](uintlen_t i, uintlen_t j) noexcept {
        return live[i][1] < live[j][1] + live[j][2] &&
               live[j][1] < live[i][1] + live[i][2];
      };
      // the plain scan face
      {
        std::map<uintlen_t, std::pair<uint8_t, uintlen_t>> assigned{};
        uintlen_t calls{};
        const auto [used, spilled] = assign_locations_linear_scan<pi_version_v>(
            live, rcount,
            [&](uintlen_t, uintlen_t, uintlen_t source, bool is_reg,
                uintlen_t loc) noexcept {
              assigned[source] = {uint8_t(is_reg ? 1 : 0), loc};
              ++calls;
            });
        if (calls != rcount2)
          fail("s122-scan-count", seed);
        if (used != used_want || spilled != spilled_want)
          fail("s122-scan-split", seed);
        for (uintlen_t i = 0; i < rcount2; ++i) {
          const auto &ai = assigned[live[i][0]];
          if (ai.first ? (ai.second >= rcount) : (ai.second >= spilled_want))
            fail("s122-scan-loc-bound", seed);
          for (uintlen_t j = i + 1; j < rcount2; ++j)
            if (ranges_overlap(i, j) &&
                assigned[live[i][0]] == assigned[live[j][0]])
              fail("s122-scan-conflict", seed);
        }
        g_checks++;
      }
      // the compact face : the spilled ranges take the re-colored slots
      {
        std::map<uintlen_t, std::pair<uint8_t, uintlen_t>> assigned{};
        uintlen_t calls{};
        const auto [used, spilled] =
            assign_locations_linear_scan_compact<pi_version_v>(
                live, rcount,
                [&](uintlen_t, uintlen_t, uintlen_t source, bool is_reg,
                    uintlen_t loc) noexcept {
                  assigned[source] = {uint8_t(is_reg ? 1 : 0), loc};
                  ++calls;
                });
        if (calls != rcount2)
          fail("s122-scan-compact-count", seed);
        if (used != used_want || spilled != spilled_want)
          fail("s122-scan-compact-split", seed);
        uintlen_t spilled_n{};
        for (uintlen_t k = 0; k < rcount2; ++k)
          if (!assigned[live[k][0]].first)
            ++spilled_n;
        for (uintlen_t i = 0; i < rcount2; ++i) {
          const auto &ai = assigned[live[i][0]];
          if (ai.first ? (ai.second >= rcount) : (ai.second >= spilled_n))
            fail("s122-scan-compact-loc-bound", seed);
          for (uintlen_t j = i + 1; j < rcount2; ++j)
            if (ranges_overlap(i, j) &&
                assigned[live[i][0]] == assigned[live[j][0]])
              fail("s122-scan-compact-conflict", seed);
        }
        g_checks++;
      }
    }
  }

  // ( s122j ) the dot printers -- the needles + the statement round trip
  {
#if MJZ_FUZZ_UBSAN_
    std::printf("    ( skipped under ubsan : the lib 's constexpr format\n"
                "      machinery does not compile under gcc 's ubsan )\n");
#else
    fuzz_graph_t g = make_fuzz_graph(rng, seed, 1, 10, 3);
    const uintlen_t nc = g.n;
    std::vector<uintlen_t> names(nc);
    for (uintlen_t v = 0; v < nc; ++v)
      names[v] = v;
    // the needles : the manual scan , no library string machinery
    auto needle_len = [](const char *n) noexcept {
      uintlen_t l{};
      while (n[l])
        ++l;
      return l;
    };
    auto has_needle = [&](const auto &str, const char *n) noexcept {
      const uintlen_t nl = needle_len(n);
      if (uintlen_t(str.size()) < nl)
        return false;
      const char *h = str.data();
      const uintlen_t hn = uintlen_t(str.size());
      for (uintlen_t i = 0; i + nl <= hn; ++i) {
        bool ok = true;
        for (uintlen_t j = 0; j < nl; ++j)
          if (h[i + j] != n[j]) {
            ok = false;
            break;
          }
        if (ok)
          return true;
      }
      return false;
    };
    // the statement scanner : every ';'-terminated statement is a node
    // decl or an edge , the numbers round trip
    auto num_of = [](const char *b, const char *be) noexcept -> uintlen_t {
      uintlen_t r = 0;
      bool any = false;
      for (; b < be; ++b) {
        if (*b >= '0' && *b <= '9') {
          r = r * 10u + uintlen_t(*b - '0');
          any = true;
        } else if (*b == ' ' || *b == '\t' || *b == '\r') {
          continue;
        } else {
          return uintlen_t(-1);
        }
      }
      return any ? r : uintlen_t(-1);
    };
    auto parse_dot = [&](const auto &str,
                         std::vector<std::pair<uintlen_t, uintlen_t>> &edges,
                         std::vector<uintlen_t> &nodes) noexcept {
      const char *p = str.data();
      const char *const e = p + str.size();
      while (p < e) {
        const char *end = p;
        while (end < e && *end != ';' && *end != '\n')
          ++end;
        if (end < e && *end == '\n' && end == p) {
          p = end + 1;
          continue;
        }
        // the " -> " split
        const char *arrow = p;
        while (end - arrow >= 4 && !(arrow[0] == ' ' && arrow[1] == '-' &&
                                     arrow[2] == '>' && arrow[3] == ' '))
          ++arrow;
        if (end - arrow >= 4 && arrow > p) {
          edges.emplace_back(num_of(p, arrow), num_of(arrow + 4, end));
        } else {
          const uintlen_t v = num_of(p, end);
          if (v != uintlen_t(-1))
            nodes.push_back(v);
        }
        if (end >= e)
          break;
        p = end + 1;
      }
    };
    // the styled face : a custom name + a custom style ride the needles
    {
      const auto s = directed_graph_to_dot_styled<pi_version_v>(
          g.succs_f, names, "SW", "node [shape=box];");
      if (!has_needle(s, "digraph SW {"))
        fail("s122-dot-styled-name", seed);
      if (!has_needle(s, "node [shape=box];"))
        fail("s122-dot-styled-style", seed);
      std::vector<std::pair<uintlen_t, uintlen_t>> edges{};
      std::vector<uintlen_t> nodes{};
      parse_dot(s, edges, nodes);
      std::vector<std::pair<uintlen_t, uintlen_t>> want{};
      std::vector<uintlen_t> want_nodes(nc);
      for (uintlen_t v = 0; v < nc; ++v) {
        want_nodes[v] = v;
        for (uintlen_t succ : g.succs[v])
          want.emplace_back(v, succ);
      }
      std::ranges::sort(edges);
      std::ranges::sort(want);
      std::ranges::sort(nodes);
      if (edges != want)
        fail("s122-dot-styled-edges", seed);
      if (nodes != want_nodes)
        fail("s122-dot-styled-nodes", seed);
      g_checks++;
    }
    // the plain face : the default style needles + the custom graph name
    {
      const auto s = directed_graph_to_dot<pi_version_v>(g.succs_f, "ZZ");
      if (!has_needle(s, "digraph ZZ {"))
        fail("s122-dot-plain-name", seed);
      if (!has_needle(s, "shape=circle"))
        fail("s122-dot-plain-style-node", seed);
      if (!has_needle(s, "fillcolor=lightblue"))
        fail("s122-dot-plain-style-fill", seed);
      if (!has_needle(s, "gray40"))
        fail("s122-dot-plain-style-edge", seed);
      std::vector<std::pair<uintlen_t, uintlen_t>> edges{};
      std::vector<uintlen_t> nodes{};
      parse_dot(s, edges, nodes);
      std::vector<std::pair<uintlen_t, uintlen_t>> want{};
      std::vector<uintlen_t> want_nodes(nc);
      for (uintlen_t v = 0; v < nc; ++v) {
        want_nodes[v] = v;
        for (uintlen_t succ : g.succs[v])
          want.emplace_back(v, succ);
      }
      std::ranges::sort(edges);
      std::ranges::sort(want);
      std::ranges::sort(nodes);
      if (edges != want)
        fail("s122-dot-plain-edges", seed);
      if (nodes != want_nodes)
        fail("s122-dot-plain-nodes", seed);
      g_checks++;
    }
#endif // !MJZ_FUZZ_UBSAN_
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
inline int run_test_graph_fuzz_dsu_s122_dsu_scc_order_bits(int argc,
                                                           char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s122_dsu_scc_order_bits", [](fn::fuzz_state_t &st) {
        fn::s01_dominators_from_entries(st); // the s1 round 's filler : st.ref
        fn::s122_dsu_scc_order_bits(st);
      });
}
} // namespace mjz::graph_ns::test_ns

#endif
