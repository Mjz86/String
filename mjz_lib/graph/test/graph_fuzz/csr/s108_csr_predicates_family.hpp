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

// s108_csr_predicates_family.hpp -- THE CSR PREDICATE + WINDOW + REKEY
// ROUND : the basic_forest_t predicate trio ( is_undirected_graph /
// is_canon_undirected_graph / is_sorted_unique_undirected_graph , every
// can_have_equal_edges face ) against an independent brute twin over the
// raw members ( the s78 invariant spell + the symmetric reverse-count
// spell + the sorted/unique flavors ) , run on the live cfg rows , a
// fresh junk draw ( the s105c menu : the none_v , n+1..n+4 , the huge
// bit , dups , self loops , unsorted rows ) , the crafted flag-flip
// battery ( the doubled pair , the doubled self loop , the asymmetric
// half , the unsorted symmetric , the junk toe , the degenerate boards )
// + the s78 mutation battery ; the row windows ( get_toes_of_index_range
// -- BOTH overloads , the const + the non-const -- over the node rows ,
// the drawn windows , the degenerate ends , and
// toes_of_index_range_transform over the node birs + the hand-made birs )
// against the manual bounds mirror ( the raw edges slice ) ;
// batchy_range_filter ( the STATIC face ) against the manual selection
// over the raw rows ; and the rekey family -- transform_impl_ ( a public
// member -- the struct carries no access control , the underscore is
// only the naming -- so the seat calls it DIRECT ) with the permutation
// pair vs the hand-built expected CSR + the public rider agreement ,
// inv_transform vs its own hand-built twin + the two round trips ,
// transform_edge_only with the doubling map ( the values double , the
// layout stays , the junk-flip cross-arm rides the predicates again )
// + the identity map + the empty-board faces .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s108_csr_predicates_family_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s108_csr_predicates_family_FILE_

#include "../../../csr.hpp"
#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s108_csr_predicates_family(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  std::printf("  [s108]\n");

  // the empty board ( every arm 's degenerate face rides it )
  const traversal_result_t<pi_version_v> ef_{};

  // ---- the brute twins over the raw members ( the s78 spell ) : the
  // row of node a is the edges slice [ nodes_index[a] , next or ec )
  const auto brute_inv_ =
      [](const std::vector<uintlen_t> &e_,
         const std::vector<uintlen_t> &ni_) noexcept -> bool {
    const uintlen_t nc_ = uintlen_t(ni_.size());
    const uintlen_t ec_ = uintlen_t(e_.size());
    if (!nc_)
      return !ec_;
    if (ni_[0])
      return false;
    if (ec_ < ni_[nc_ - 1])
      return false;
    return std::ranges::is_sorted(ni_);
  };
  // the undirected twin : every edge ( a -> b ) with b in range needs a
  // reverse ( b -> a ) -- the count of a in b 's row -- once ( strict )
  // or at all ( the dups face )
  const auto brute_undir_ = [&](const std::vector<uintlen_t> &e_,
                                const std::vector<uintlen_t> &ni_,
                                const bool can_eq_) noexcept -> bool {
    const uintlen_t nc_ = uintlen_t(ni_.size());
    const uintlen_t ec_ = uintlen_t(e_.size());
    if (!brute_inv_(e_, ni_))
      return false;
    for (uintlen_t a = 0; a < nc_; ++a) {
      const uintlen_t lo_ = ni_[a];
      const uintlen_t hi_ = (a + 1 < nc_) ? ni_[a + 1] : ec_;
      for (uintlen_t k = lo_; k < hi_; ++k) {
        const uintlen_t b_ = e_[k];
        if (nc_ <= b_)
          return false;
        const uintlen_t blo_ = ni_[b_];
        const uintlen_t bhi_ = (b_ + 1 < nc_) ? ni_[b_ + 1] : ec_;
        uintlen_t cnt_{};
        for (uintlen_t q = blo_; q < bhi_; ++q)
          if (e_[q] == a)
            ++cnt_;
        if (!cnt_)
          return false;
        if (!can_eq_ && cnt_ != 1)
          return false;
      }
    }
    return true;
  };
  // the sorted+unique twin : all toes in range + the monotone flavor
  // ( non-decreasing on the dups face , strictly increasing on the
  // strict face ) , then the same symmetric multiplicity ( the
  // equal_range twin , linear )
  const auto brute_ssu_ = [&](const std::vector<uintlen_t> &e_,
                              const std::vector<uintlen_t> &ni_,
                              const bool can_eq_) noexcept -> bool {
    const uintlen_t nc_ = uintlen_t(ni_.size());
    const uintlen_t ec_ = uintlen_t(e_.size());
    if (!brute_inv_(e_, ni_))
      return false;
    for (uintlen_t a = 0; a < nc_; ++a) {
      const uintlen_t lo_ = ni_[a];
      const uintlen_t hi_ = (a + 1 < nc_) ? ni_[a + 1] : ec_;
      for (uintlen_t k = lo_; k < hi_; ++k)
        if (nc_ <= e_[k])
          return false;
      for (uintlen_t k = lo_ + 1; k < hi_; ++k)
        if (can_eq_ ? e_[k] < e_[k - 1] : e_[k] <= e_[k - 1])
          return false;
    }
    for (uintlen_t a = 0; a < nc_; ++a) {
      const uintlen_t lo_ = ni_[a];
      const uintlen_t hi_ = (a + 1 < nc_) ? ni_[a + 1] : ec_;
      for (uintlen_t k = lo_; k < hi_; ++k) {
        const uintlen_t b_ = e_[k];
        const uintlen_t blo_ = ni_[b_];
        const uintlen_t bhi_ = (b_ + 1 < nc_) ? ni_[b_ + 1] : ec_;
        uintlen_t cnt_{};
        for (uintlen_t q = blo_; q < bhi_; ++q)
          if (e_[q] == a)
            ++cnt_;
        if (!cnt_)
          return false;
        if (!can_eq_ && cnt_ != 1)
          return false;
      }
    }
    return true;
  };
  // the six-call differential ( both flag faces of all three names --
  // is_canon_undirected_graph is the spelling of the sorted twin )
  auto pred_faces_ = [&](const traversal_result_t<pi_version_v> &fst_) {
    const bool mu_f_ = brute_undir_(fst_.edges, fst_.nodes_index, false);
    const bool mu_t_ = brute_undir_(fst_.edges, fst_.nodes_index, true);
    const bool ms_f_ = brute_ssu_(fst_.edges, fst_.nodes_index, false);
    const bool ms_t_ = brute_ssu_(fst_.edges, fst_.nodes_index, true);
    if (fst_.is_undirected_graph(false) != mu_f_)
      fail("s108-undir-strict", seed);
    if (fst_.is_undirected_graph(true) != mu_t_)
      fail("s108-undir-dups", seed);
    if (fst_.is_canon_undirected_graph(false) != ms_f_)
      fail("s108-canon-strict", seed);
    if (fst_.is_canon_undirected_graph(true) != ms_t_)
      fail("s108-canon-dups", seed);
    if (fst_.is_sorted_unique_undirected_graph(false) != ms_f_)
      fail("s108-suu-strict", seed);
    if (fst_.is_sorted_unique_undirected_graph(true) != ms_t_)
      fail("s108-suu-dups", seed);
    g_checks += 6;
  };
  // the crafted battery runner : the mirror ride + the spelled bits
  // ( undir strict , undir dups , suu strict , suu dups )
  auto expect_ = [&](const std::vector<std::vector<uintlen_t>> &rows_,
                     const bool us_f_, const bool us_t_, const bool ss_f_,
                     const bool ss_t_) {
    const auto fst_ = make_basic_forest<pi_version_v>(rows_);
    pred_faces_(fst_);
    if (fst_.is_undirected_graph(false) != us_f_ ||
        fst_.is_undirected_graph(true) != us_t_)
      fail("s108-crafted-undir", seed);
    if (fst_.is_canon_undirected_graph(false) != ss_f_ ||
        fst_.is_canon_undirected_graph(true) != ss_t_ ||
        fst_.is_sorted_unique_undirected_graph(false) != ss_f_ ||
        fst_.is_sorted_unique_undirected_graph(true) != ss_t_)
      fail("s108-crafted-suu", seed);
    g_checks += 2;
  };

  // ( s108a ) the predicate family -- the boards
  {
    // the crafted flag-flip battery : the doubled pair + the doubled
    // self loop flip on the can_have_equal_edges bit , the asymmetric
    // half + the junk toe flip to false , the unsorted symmetric splits
    // the two predicates ( undirected true , sorted false )
    expect_({{1}, {0, 2}, {1, 3}, {2}}, true, true, true, true);
    expect_({{1, 1}, {0, 0}}, false, true, false, true);
    expect_({{0}}, true, true, true, true);
    expect_({{0, 0}}, false, true, false, true);
    expect_({{1}, {}}, false, false, false, false);
    expect_({{2, 1}, {0}, {0}}, true, true, false, false);
    expect_({{3}}, false, false, false, false);
    expect_({}, true, true, true, true);   // the empty board
    expect_({{}}, true, true, true, true); // the lone empty row

    // the live board : the cfg 's own rows ( dups + self loops possible )
    pred_faces_(make_basic_forest<pi_version_v>(c.raw_succs));

    // the fresh junk draw ( the s105c menu ) + the s78 mutation battery
    {
      const uintlen_t n2 = uintlen_t(2 + g_div.mod(rng(), 9, seed));
      std::vector<std::vector<uintlen_t>> rows2(n2);
      for (uintlen_t b = 0; b < n2; ++b) {
        const uintlen_t deg_ = uintlen_t(g_div.mod(rng(), 6, seed));
        for (uintlen_t k = 0; k < deg_; ++k) {
          const uintlen_t r_ = uintlen_t(g_div.mod(rng(), 8, seed));
          rows2[b].push_back(r_ == 0 ? uintlen_t(-1)
                             : r_ == 1
                                 ? n2 + 1 + uintlen_t(g_div.mod(rng(), 4, seed))
                                 : uintlen_t(g_div.mod(rng(), n2, seed)));
        }
      }
      const auto f2 = make_basic_forest<pi_version_v>(rows2);
      pred_faces_(f2);
      // the row-0 arm : the first offset moved off zero -- invariant
      // false , every predicate false , the twin agrees
      {
        auto broken_ = f2;
        broken_.nodes_index[0] += 1 + uintlen_t(g_div.mod(rng(), 3, seed));
        pred_faces_(broken_);
      }
      // the tail arm : the last offset pushed past the edge count
      {
        auto broken_ = f2;
        broken_.nodes_index[n2 - 1] =
            f2.edge_count() + 1 + uintlen_t(g_div.mod(rng(), 3, seed));
        pred_faces_(broken_);
      }
      // the unsorted-index arm : two adjacent distinct offsets swapped
      {
        auto broken_ = f2;
        if (broken_.nodes_index[0] != broken_.nodes_index[1])
          std::swap(broken_.nodes_index[0], broken_.nodes_index[1]);
        pred_faces_(broken_);
      }
      // the interior arm : a middle offset moved -- may or may not
      // break , the twin decides , the predicates must agree
      {
        auto broken_ = f2;
        const uintlen_t mid_ = 1 + uintlen_t(g_div.mod(rng(), n2 - 1, seed));
        broken_.nodes_index[mid_] =
            uintlen_t(g_div.mod(rng(), f2.edge_count() + 4, seed));
        pred_faces_(broken_);
      }
    }
    // the junk menu on the live rows : the none_v + n+1 + the huge bit
    {
      std::vector<std::vector<uintlen_t>> jrows_ = c.raw_succs;
      for (uintlen_t b = 0; b < n; ++b) {
        if (g_div.mod(rng(), 3, seed) != 0)
          continue;
        jrows_[b].push_back(uintlen_t(-1));
        jrows_[b].push_back(n + 1);
        jrows_[b].push_back(uintlen_t(1) << (sizeof(uintlen_t) * 8 - 1));
      }
      pred_faces_(make_basic_forest<pi_version_v>(jrows_));
    }
  }

  // the shared clean board : a proper graph ( every toe < nc ) -- the
  // windows , the batchy filter and the rekey family all ride it
  {
    const uintlen_t n3 = uintlen_t(2 + g_div.mod(rng(), 9, seed));
    std::vector<std::vector<uintlen_t>> rows3(n3);
    for (uintlen_t b = 0; b < n3; ++b) {
      const uintlen_t deg_ = uintlen_t(g_div.mod(rng(), 6, seed));
      for (uintlen_t k = 0; k < deg_; ++k)
        rows3[b].push_back(uintlen_t(g_div.mod(rng(), n3, seed)));
    }
    const traversal_result_t<pi_version_v> f3 =
        make_basic_forest<pi_version_v>(rows3);
    const traversal_result_t<pi_version_v> &cf3 = f3;
    traversal_result_t<pi_version_v> mf3 = f3;
    const uintlen_t ec3 = f3.edge_count();
    const auto &e3 = f3.edges;
    const auto &i3 = f3.nodes_index;

    // ( s108b ) the row windows : get_toes_of_index_range ( the const
    // overload ) vs the manual bounds mirror -- the raw edges slice
    {
      for (uintlen_t b = 0; b < n3; ++b) {
        const uintlen_t lo_ = i3[b];
        const uintlen_t hi_ = (b + 1 < n3) ? i3[b + 1] : ec3;
        const auto row_ = cf3.get_toes_of_index_range(
            basic_index_range_t<pi_version_v>{.i = lo_, .n = hi_ - lo_});
        std::vector<uintlen_t> got_(row_.begin(), row_.end());
        std::vector<uintlen_t> want_{};
        for (uintlen_t k = lo_; k < hi_; ++k)
          want_.push_back(e3[k]);
        if (got_ != want_ || uintlen_t(got_.size()) != hi_ - lo_)
          fail("s108-window-const", seed);
        g_checks++;
      }
      // the non-const overload on the mutable copy -- the same mirror
      for (uintlen_t b = 0; b < n3; ++b) {
        const uintlen_t lo_ = i3[b];
        const uintlen_t hi_ = (b + 1 < n3) ? i3[b + 1] : ec3;
        const auto row_ = mf3.get_toes_of_index_range(
            basic_index_range_t<pi_version_v>{.i = lo_, .n = hi_ - lo_});
        std::vector<uintlen_t> got_(row_.begin(), row_.end());
        std::vector<uintlen_t> want_{};
        for (uintlen_t k = lo_; k < hi_; ++k)
          want_.push_back(e3[k]);
        if (got_ != want_)
          fail("s108-window-mut", seed);
        g_checks++;
      }
      // the drawn windows + the degenerate ends ( the empty front , the
      // one-past-the-end seat , the full span ) + the empty board 's own
      std::vector<basic_index_range_t<pi_version_v>> wins_{};
      for (uintlen_t w = 0; w < 6; ++w) {
        const uintlen_t lo_ = uintlen_t(g_div.mod(rng(), ec3 + 1, seed));
        const uintlen_t len_ =
            (lo_ < ec3) ? uintlen_t(g_div.mod(rng(), ec3 - lo_ + 1, seed)) : 0;
        wins_.push_back(basic_index_range_t<pi_version_v>{.i = lo_, .n = len_});
      }
      wins_.push_back(basic_index_range_t<pi_version_v>{.i = 0, .n = 0});
      wins_.push_back(basic_index_range_t<pi_version_v>{.i = ec3, .n = 0});
      wins_.push_back(basic_index_range_t<pi_version_v>{.i = 0, .n = ec3});
      for (const auto &w_ : wins_) {
        const auto row_ = cf3.get_toes_of_index_range(w_);
        std::vector<uintlen_t> got_(row_.begin(), row_.end());
        std::vector<uintlen_t> want_{};
        for (uintlen_t k = w_.i; k < w_.i + w_.n; ++k)
          want_.push_back(e3[k]);
        if (got_ != want_)
          fail("s108-window-drawn", seed);
        g_checks++;
      }
      {
        const auto row_ = ef_.get_toes_of_index_range(
            basic_index_range_t<pi_version_v>{.i = 0, .n = 0});
        if (!std::ranges::empty(row_))
          fail("s108-window-empty-board", seed);
        g_checks++;
      }
      // the adaptor : the node birs piped through
      // toes_of_index_range_transform -- the same slice per row
      {
        uintlen_t b = 0;
        for (const auto &row_ :
             cf3.basic_index_range() | cf3.toes_of_index_range_transform()) {
          const uintlen_t lo_ = i3[b];
          const uintlen_t hi_ = (b + 1 < n3) ? i3[b + 1] : ec3;
          std::vector<uintlen_t> got_(row_.begin(), row_.end());
          std::vector<uintlen_t> want_{};
          for (uintlen_t k = lo_; k < hi_; ++k)
            want_.push_back(e3[k]);
          if (got_ != want_ ||
              uintlen_t(got_.size()) != uintlen_t(rows3[b].size()))
            fail("s108-toes-xform-node", seed);
          g_checks++;
          ++b;
        }
        if (b != n3)
          fail("s108-toes-xform-count", seed);
        g_checks++;
      }
      // the hand-made birs ride the same adaptor -- the arbitrary windows
      {
        uintlen_t pos = 0;
        for (const auto &row_ : wins_ | cf3.toes_of_index_range_transform()) {
          std::vector<uintlen_t> got_(row_.begin(), row_.end());
          std::vector<uintlen_t> want_{};
          for (uintlen_t k = wins_[pos].i; k < wins_[pos].i + wins_[pos].n; ++k)
            want_.push_back(e3[k]);
          if (got_ != want_)
            fail("s108-toes-xform-drawn", seed);
          g_checks++;
          ++pos;
        }
        if (pos != wins_.size())
          fail("s108-toes-xform-drawn-count", seed);
        g_checks++;
      }
      // the empty board : the adaptor yields nothing
      {
        uintlen_t cnt_ = 0;
        for (const auto &row_ :
             ef_.basic_index_range() | ef_.toes_of_index_range_transform()) {
          (void)row_;
          ++cnt_;
        }
        if (cnt_)
          fail("s108-toes-xform-empty", seed);
        g_checks++;
      }
    }

    // ( s108c ) batchy_range_filter -- the STATIC face piped over the
    // rows , the manual selection over the raw rows decides the stream
    // ( contents + order )
    {
      for (uintlen_t trial_ = 0; trial_ < 6; ++trial_) {
        const uintlen_t mn_ = uintlen_t(g_div.mod(rng(), 4, seed));
        const uintlen_t mx_ = mn_ + 1 + uintlen_t(g_div.mod(rng(), 4, seed));
        std::vector<std::vector<uintlen_t>> kept_{};
        for (uintlen_t b = 0; b < n3; ++b) {
          const uintlen_t sz_ = uintlen_t(rows3[b].size());
          if (mn_ <= sz_ && sz_ < mx_)
            kept_.push_back(rows3[b]);
        }
        uintlen_t got_{};
        bool ok_{true};
        for (const auto &row_ :
             cf3.range() |
                 traversal_result_t<pi_version_v>::batchy_range_filter(mn_,
                                                                       mx_)) {
          const std::vector<uintlen_t> one_(row_.begin(), row_.end());
          if (got_ >= kept_.size() || one_ != kept_[got_])
            ok_ = false;
          ++got_;
        }
        if (got_ != kept_.size())
          ok_ = false;
        if (!ok_)
          fail("s108-batchy-mirror", seed);
        g_checks++;
      }
      // the degenerate windows : ( 0 , huge ) keeps everything ,
      // ( 0 , 1 ) keeps the empty rows alone
      {
        uintlen_t all_{}, empt_{};
        for (MJZ_MAYBE_UNUSED const auto &row_ :
             cf3.range() |
                 traversal_result_t<pi_version_v>::batchy_range_filter(
                     0, uintlen_t(-1)))
          ++all_;
        for (MJZ_MAYBE_UNUSED const auto &row_ :
             cf3.range() |
                 traversal_result_t<pi_version_v>::batchy_range_filter(0, 1))
          ++empt_;
        uintlen_t want_empt_{};
        for (uintlen_t b = 0; b < n3; ++b)
          if (rows3[b].empty())
            ++want_empt_;
        if (all_ != n3 || empt_ != want_empt_)
          fail("s108-batchy-degenerate", seed);
        g_checks++;
      }
      // the empty board : no rows at all
      {
        uintlen_t got_{};
        for (const auto &row_ :
             ef_.range() |
                 traversal_result_t<pi_version_v>::batchy_range_filter(0, 4)) {
          (void)row_;
          ++got_;
        }
        if (got_)
          fail("s108-batchy-empty", seed);
        g_checks++;
      }
    }

    // ( s108d ) the rekey family : transform_impl_ ( direct -- the
    // member is public , the struct has no access control ) ,
    // inv_transform , transform_edge_only -- the permutation pair + the
    // doubling map vs the hand-built expected CSRs
    {
      // the permutation + its inverse ( the fisher-yates draw )
      std::vector<uintlen_t> perm_(n3);
      for (uintlen_t i = 0; i < n3; ++i)
        perm_[i] = i;
      for (uintlen_t i = n3; i-- > 1;) {
        const uintlen_t j_ = uintlen_t(g_div.mod(rng(), i + 1, seed));
        std::swap(perm_[i], perm_[j_]);
      }
      const std::vector<uintlen_t> inv_ =
          range_bijective_inv<pi_version_v>(perm_);
      // transform_impl_ direct : the new node p owns old row perm_ [ p ]
      // , the targets rekeyed through inv_
      {
        std::vector<std::vector<uintlen_t>> want_rows_(n3);
        for (uintlen_t p = 0; p < n3; ++p)
          for (uintlen_t j : rows3[perm_[p]])
            want_rows_[p].push_back(inv_[j]);
        const auto want_ = make_basic_forest<pi_version_v>(want_rows_);
        const auto got_ = f3.transform_impl_(perm_, inv_);
        if (got_.nodes_index != want_.nodes_index || got_.edges != want_.edges)
          fail("s108-xform-impl", seed);
        // the public rider transform ( perm ) rides the same pair -- the
        // identical forest
        const auto via_ = f3.transform(perm_);
        if (via_.nodes_index != got_.nodes_index || via_.edges != got_.edges)
          fail("s108-xform-impl-rider", seed);
        g_checks += 2;
      }
      // inv_transform : the new node p owns old row inv_ [ p ] , the
      // targets rekeyed through perm_
      {
        std::vector<std::vector<uintlen_t>> want_rows_(n3);
        for (uintlen_t p = 0; p < n3; ++p)
          for (uintlen_t j : rows3[inv_[p]])
            want_rows_[p].push_back(perm_[j]);
        const auto want_ = make_basic_forest<pi_version_v>(want_rows_);
        const auto got_ = f3.inv_transform(perm_);
        if (got_.nodes_index != want_.nodes_index || got_.edges != want_.edges)
          fail("s108-inv-transform", seed);
        g_checks++;
      }
      // the round trips : either order of the two rekeys restores the
      // board ( the nodes_index + the edges both )
      {
        const auto rt_a_ = f3.inv_transform(perm_).transform(perm_);
        if (rt_a_.nodes_index != f3.nodes_index || rt_a_.edges != f3.edges)
          fail("s108-roundtrip-a", seed);
        const auto rt_b_ = f3.transform(perm_).inv_transform(perm_);
        if (rt_b_.nodes_index != f3.nodes_index || rt_b_.edges != f3.edges)
          fail("s108-roundtrip-b", seed);
        g_checks += 2;
      }
      // transform_edge_only + the doubling map : the values double , the
      // layout stays -- the hand-built expected CSR
      {
        std::vector<uintlen_t> dbl_(n3);
        for (uintlen_t i = 0; i < n3; ++i)
          dbl_[i] = 2 * i;
        traversal_result_t<pi_version_v> want_{};
        want_.nodes_index = f3.nodes_index;
        want_.edges = std::vector<uintlen_t>(f3.edges.size(), uintlen_t(0));
        for (uintlen_t k = 0; k < uintlen_t(f3.edges.size()); ++k)
          want_.edges[k] = 2 * f3.edges[k];
        const auto got_ = f3.transform_edge_only(dbl_);
        if (got_.nodes_index != want_.nodes_index || got_.edges != want_.edges)
          fail("s108-edge-only-doubling", seed);
        g_checks++;
        // the doubled board : the values junk where 2*to >= n3 -- the
        // predicate family rides it again , the twin owns the call
        pred_faces_(got_);
      }
      // the identity map : the result IS the original
      {
        std::vector<uintlen_t> id_(n3);
        for (uintlen_t i = 0; i < n3; ++i)
          id_[i] = i;
        const auto got_ = f3.transform_edge_only(id_);
        if (got_.nodes_index != f3.nodes_index || got_.edges != f3.edges)
          fail("s108-edge-only-identity", seed);
        g_checks++;
      }
      // the empty board : every face answers the empty forest
      {
        const std::vector<uintlen_t> none_{};
        const auto e1_ = ef_.transform_impl_(none_, none_);
        const auto e2_ = ef_.inv_transform(none_);
        const auto e3_ = ef_.transform_edge_only(none_);
        if (e1_.node_count() != 0 || e1_.edge_count() != 0 ||
            e2_.node_count() != 0 || e2_.edge_count() != 0 ||
            e3_.node_count() != 0 || e3_.edge_count() != 0)
          fail("s108-xform-empty", seed);
        g_checks += 3;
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
inline int run_test_graph_fuzz_csr_s108_csr_predicates_family(int argc,
                                                              char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s108_csr_predicates_family",
      [](fn::fuzz_state_t &st) { fn::s108_csr_predicates_family(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
