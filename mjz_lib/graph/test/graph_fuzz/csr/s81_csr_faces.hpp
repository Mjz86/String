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

// the s81 round ( the aaf57dd coverage ask ) : csr.hpp 's direct
// faces the audit found unfuzzed -- the bijection twins
// ( make_inv_bij / make_inverse_to_normal_bij / make_normal_to_inverse_bij and
// the two map_make_basic_inv_forest_edges_bijection faces ) , the data map
// family ( map_basic_forest_edges_data + the two
// map_make_basic_inv_forest_edges_data faces ) , the row rekeys
// ( transform_node_only / inv_transform_node_only / filter_edges )
// and the view plumbing ( begin_of_node family , get_toes family ,
// get_edge_of / edge_of_transform , rrange / range_re / rrange_re ,
// batchy / cyclic / acyclic ) . appended , the stream stays put .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s81_csr_faces_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s81_csr_faces_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s81_csr_faces(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  {
    // a random multigraph with junk rows folded in
    const uintlen_t nbn = 2 + uintlen_t(rng() % 5);
    std::vector<std::vector<uintlen_t>> rows(nbn);
    for (uintlen_t b = 0; b < nbn; ++b) {
      const uintlen_t k = rng() % 4;
      for (uintlen_t j = 0; j < k; ++j)
        rows[b].push_back(uintlen_t(rng() % nbn)); // self loops + dups ok
    }
    const auto g = make_basic_forest<pi_version_v>(rows);
    const uintlen_t nb = g.node_count();
    const uintlen_t ec = g.edge_count();

    // ---- s81a : the bijection twins --------------------------------
    {
      const auto [fbij_f, map_f] = g.make_normal_to_inverse_bij(nb);
      const auto [ibij_f, map_i] = g.make_inverse_to_normal_bij(nb);
      // both forests are the plain inverse
      const auto plain = g.make_inv(nb);
      if (fbij_f.nodes_index != plain.nodes_index ||
          fbij_f.edges != plain.edges ||
          ibij_f.nodes_index != plain.nodes_index ||
          ibij_f.edges != plain.edges)
        fail("bij-forest", seed);
      // the maps are permutations of [0,ec)
      {
        std::set<uintlen_t> pf(map_f.begin(), map_f.end());
        std::set<uintlen_t> pi(map_i.begin(), map_i.end());
        if (uintlen_t(pf.size()) != ec || uintlen_t(pi.size()) != ec)
          fail("bij-perm", seed);
      }
      // the slot semantics : for every directed edge k ( u -> v ) the
      // inv slot holding u sits in v 's row -- map_f [ k ] = that slot
      // , map_i inverts it
      for (uintlen_t k = 0; k < ec; ++k) {
        const uintlen_t u = g.get_edge_from(k);
        const uintlen_t v = g.get_edge_to(k);
        const uintlen_t slot = map_f[k];
        if (plain.get_edge_to(slot) != u || plain.get_edge_from(slot) != v)
          fail("bij-slot", seed);
        if (map_i[slot] != k)
          fail("bij-inverse", seed);
      }
      // the 2-arg member + free faces agree with the 3-arg faces
      {
        const auto [f2, m2] = g.make_inv_bij(false);
        if (f2.nodes_index != fbij_f.nodes_index || f2.edges != fbij_f.edges ||
            m2 != map_f)
          fail("bij-member", seed);
        const auto [f3, m3] =
            map_make_basic_inv_forest_edges_bijection<pi_version_v>(rows, nb);
        const auto [f4, m4] =
            map_make_basic_inv_forest_edges_bijection<pi_version_v>(rows);
        if (f3.nodes_index != plain.nodes_index || f3.edges != plain.edges ||
            m3 != map_f)
          fail("bij-free-3", seed);
        if (f4.nodes_index != plain.nodes_index || f4.edges != plain.edges ||
            m4 != map_f)
          fail("bij-free-2", seed);
      }
    }
    // ---- s81b : the data map family -------------------------------
    {
      // the identity data : data [ j ] = the flat id of source edge j
      std::vector<std::vector<uintlen_t>> data(rows.size());
      uintlen_t flat = 0;
      for (uintlen_t b = 0; b < rows.size(); ++b) {
        for (uintlen_t j = 0; j < rows[b].size(); ++j)
          data[b].push_back(flat++);
      }
      // map_basic_forest_edges_data : the FORWARD forest + the data
      // through , row for row
      {
        const auto [f0, d] =
            map_basic_forest_edges_data<pi_version_v, uintlen_t>(rows, data);
        const auto plain = make_basic_forest<pi_version_v>(rows);
        if (f0.nodes_index != plain.nodes_index || f0.edges != plain.edges)
          fail("data-forward", seed);
        uintlen_t k = 0;
        for (uintlen_t b = 0; b < rows.size(); ++b)
          for (uintlen_t j = 0; j < rows[b].size(); ++j)
            if (d[k++] != data[b][j])
              fail("data-through", seed);
      }
      // map_make_basic_inv_forest_edges_data : every inv slot carries
      // the SOURCE edge 's own id -- the slot/edge pair must close
      {
        const auto plain = g.make_inv(nb);
        const auto [f1, d1] =
            map_make_basic_inv_forest_edges_data<pi_version_v, uintlen_t>(
                rows, data, nb);
        const auto [f2, d2] =
            map_make_basic_inv_forest_edges_data<pi_version_v, uintlen_t>(rows,
                                                                          data);
        if (f1.nodes_index != plain.nodes_index || f1.edges != plain.edges ||
            f2.nodes_index != plain.nodes_index || f2.edges != plain.edges)
          fail("data-inv-forest", seed);
        if (d1 != d2)
          fail("data-inv-faces", seed);
        std::set<uintlen_t> perm(d1.begin(), d1.end());
        if (uintlen_t(perm.size()) != ec)
          fail("data-inv-perm", seed);
        for (uintlen_t e = 0; e < ec; ++e) {
          // inv slot e holds u ; its data names the source edge k =
          // u -> v with v = the row owner of e
          const uintlen_t k = d1[e];
          if (plain.get_edge_to(e) != g.get_edge_from(k) ||
              plain.get_edge_from(e) != g.get_edge_to(k))
            fail("data-inv-slot", seed);
        }
      }
    }
    // ---- s81c : the row rekeys ------------------------------------
    {
      // a random permutation of [0,nb)
      std::vector<uintlen_t> perm(nb);
      for (uintlen_t i = 0; i < nb; ++i)
        perm[i] = i;
      for (uintlen_t i = nb; i-- > 1;) {
        const uintlen_t j = uintlen_t(rng() % (i + 1));
        std::swap(perm[i], perm[j]);
      }
      // transform_node_only : row i of the answer = row perm [ i ]
      {
        const auto t = g.transform_node_only(perm);
        if (t.node_count() != nb)
          fail("tno-shape", seed);
        const auto got = t.range();
        const auto want = g.range();
        for (uintlen_t i = 0; i < nb; ++i) {
          std::vector<uintlen_t> a(got[i].begin(), got[i].end());
          std::vector<uintlen_t> b(want[perm[i]].begin(), want[perm[i]].end());
          if (a != b)
            fail("tno-row", seed);
        }
      }
      // inv_transform_node_only : the inverse rekey
      {
        const auto t = g.inv_transform_node_only(perm);
        const auto got = t.range();
        const auto want = g.range();
        const std::vector<uintlen_t> inv =
            range_bijective_inv<pi_version_v>(perm);
        for (uintlen_t i = 0; i < nb; ++i) {
          std::vector<uintlen_t> a(got[i].begin(), got[i].end());
          std::vector<uintlen_t> b(want[inv[i]].begin(), want[inv[i]].end());
          if (a != b)
            fail("itno-row", seed);
        }
      }
      // filter_edges : the keep mask + the new-slot trace
      {
        std::vector<char> keep(ec, 0);
        for (auto &x : keep)
          x = char(rng() % 2);
        std::vector<uintlen_t> seen_new{};
        const auto t = g.filter_edges(
            [&](edge_id_t<pi_version_v> e, uintlen_t new_i) noexcept {
              const bool want = keep[e.index];
              if (want)
                seen_new.push_back(new_i);
              return want;
            });
        // the replay : row-by-row rebuild
        traversal_result_t<pi_version_v> want{};
        const auto rows_in = g.range();
        for (uintlen_t b = 0; b < nb; ++b) {
          want.nodes_index.push_back(uintlen_t(want.edges.size()));
          for (uintlen_t k = 0; k < rows_in[b].size(); ++k)
            if (keep[g.nodes_index[b] + k])
              want.edges.push_back(uintlen_t(rows_in[b][intlen_t(k)]));
        }
        if (t.nodes_index != want.nodes_index || t.edges != want.edges)
          fail("filter-rows", seed);
        // the new-slot trace : 0,1,2,... in emission order
        for (uintlen_t k = 0; k < seen_new.size(); ++k)
          if (seen_new[k] != k)
            fail("filter-trace", seed);
      }
    }
    // ---- s81d : the view plumbing ----------------------------------
    {
      const auto rows_v = g.range();
      for (uintlen_t b = 0; b < nb; ++b) {
        const uintlen_t begin_b = g.begin_of_node(b);
        const uintlen_t end_b = (b + 1 < nb) ? g.begin_of_node(b + 1) : ec;
        if (begin_b != uintlen_t(g.nodes_index[b]))
          fail("view-begin", seed);
        // the row bounds
        {
          const auto bir = g.get_node_basic_index_range(b);
          const auto [bi, be] = bir.bounds();
          if (bi != begin_b || be != end_b)
            fail("view-bounds", seed);
        }
        // the toes : the edge values slice
        {
          const auto toes = g.get_toes_of(b);
          if (uintlen_t(toes.size()) != end_b - begin_b)
            fail("view-toes-size", seed);
          for (uintlen_t k = 0; k < toes.size(); ++k)
            if (uintlen_t(toes[intlen_t(k)]) != g.get_edge_to(begin_b + k))
              fail("view-toes", seed);
        }
        // get_edge_of : the full id triples
        {
          uintlen_t k = 0;
          for (const auto &e : g.get_edge_of(b)) {
            if (e.index != begin_b + k || e.from != b ||
                e.to != g.get_edge_to(begin_b + k))
              fail("view-edge-id", seed);
            ++k;
          }
          if (k != end_b - begin_b)
            fail("view-edge-count", seed);
        }
      }
      // begin_of_node_range : the row-start view == nodes_index
      {
        uintlen_t k = 0;
        for (const auto &x : g.begin_of_node_range())
          if (uintlen_t(x) != uintlen_t(g.nodes_index[k++]))
            fail("view-begin-range", seed);
      }
      // basic_index_range_transform + toes_of_transform : the per-row views
      // ( the partial pipelines -- piped through the node index range )
      {
        uintlen_t b = 0;
        for (const auto &bir :
             g.node_index_range() | g.basic_index_range_transform()) {
          const auto [bi, be] = bir.bounds();
          const uintlen_t end_b = (b + 1 < nb) ? g.begin_of_node(b + 1) : ec;
          if (bi != g.begin_of_node(b) || be != end_b)
            fail("view-bir-transform", seed);
          ++b;
        }
        b = 0;
        for (const auto &row : g.node_index_range() | g.toes_of_transform()) {
          for (uintlen_t k = 0; k < row.size(); ++k)
            if (uintlen_t(row[intlen_t(k)]) !=
                g.get_edge_to(g.begin_of_node(b) + k))
              fail("view-toes-transform", seed);
          ++b;
        }
        b = 0;
        for (const auto &row : g.node_index_range() | g.edge_of_transform()) {
          uintlen_t k = 0;
          for (const auto &e : row) {
            if (e.index != g.begin_of_node(b) + k)
              fail("view-edge-transform", seed);
            ++k;
          }
          ++b;
        }
      }
      // the reverse family
      {
        std::vector<std::vector<uintlen_t>> fwd{}, bwd{}, fwd_rr{};
        for (const auto &row : rows_v)
          fwd.emplace_back(row.begin(), row.end());
        for (const auto &row : g.range_re()) {
          std::vector<uintlen_t> r(row.begin(), row.end());
          std::reverse(r.begin(), r.end());
          fwd_rr.push_back(std::move(r));
        }
        uintlen_t bi = nb;
        for (const auto &row : g.rrange()) {
          std::vector<uintlen_t> a(row.begin(), row.end());
          if (a != fwd[--bi])
            fail("view-rrange", seed);
        }
        for (uintlen_t k = 0; k < nb; ++k)
          if (fwd_rr[k] != fwd[k])
            fail("view-range-re", seed);
        bi = nb;
        for (const auto &row : g.rrange_re()) {
          std::vector<uintlen_t> a(row.begin(), row.end());
          std::reverse(a.begin(), a.end());
          if (a != fwd[--bi])
            fail("view-rrange-re", seed);
        }
      }
      // the batchy / cyclic / acyclic filters
      {
        const uintlen_t mn = uintlen_t(rng() % 3);
        const uintlen_t mx = mn + 1 + uintlen_t(rng() % 3);
        uintlen_t nsel = 0;
        for (const auto &row : g.batchy_range(mn, mx)) {
          const uintlen_t sz = uintlen_t(std::ranges::size(row));
          if (!(mn <= sz && sz < mx))
            fail("view-batchy", seed);
          ++nsel;
        }
        uintlen_t want_sel = 0;
        for (uintlen_t b = 0; b < nb; ++b) {
          const uintlen_t end_b = (b + 1 < nb) ? g.begin_of_node(b + 1) : ec;
          const uintlen_t sz = end_b - g.begin_of_node(b);
          if (mn <= sz && sz < mx)
            ++want_sel;
        }
        if (nsel != want_sel)
          fail("view-batchy-count", seed);
        uintlen_t ncy = 0, nac = 0;
        for (const auto &cr : g.cyclic_range()) {
          (void)cr;
          ++ncy;
        }
        for (const auto &cr : g.acyclic_range()) {
          (void)cr;
          ++nac;
        }
        for (uintlen_t b = 0; b < nb; ++b) {
          const uintlen_t end_b = (b + 1 < nb) ? g.begin_of_node(b + 1) : ec;
          const uintlen_t sz = end_b - g.begin_of_node(b);
          if (sz >= 2)
            --ncy;
          if (sz < 2)
            --nac;
        }
        if (ncy || nac)
          fail("view-cyclic", seed);
      }
    }
    g_checks++;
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
inline int run_test_graph_fuzz_csr_s81_csr_faces(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s81_csr_faces",
      [](fn::fuzz_state_t &st) { fn::s81_csr_faces(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
