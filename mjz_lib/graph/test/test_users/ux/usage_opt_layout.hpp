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
/* UX usage driver for the opt/layout family (task 2-g).
   First-time-user style: every public face of the six assigned headers,
   small hand-checkable inputs, PASS/FAIL per check.  */

#include "../../../csr.hpp" /* the CSR builders my inputs need */
#include "../../../opt/bits.hpp"
#include "../../../opt/census.hpp"
#include "../../../opt/layout.hpp"
#include "../../../opt/layoutb.hpp"
#include "../../../opt/lcm.hpp"
#include "../../../opt/semicolor.hpp"

namespace ux_opt_layout_detail {

inline constexpr mjz::version_t ux_v{};
using ux_len = mjz::uintlen_t;
using ux_rows = std::vector<std::vector<ux_len>>;
namespace opt = mjz::graph_ns::opt_ns;
using ux_edge = mjz::graph_ns::edge_id_t<ux_v>;
using ux_phase = opt::semicolor_phase_e;

struct ux_report_t {
  unsigned passed{};
  unsigned failed{};
  unsigned total{};
};

inline void ux_check(ux_report_t &r, bool ok, const char *what) {
  ++r.total;
  if (ok) {
    ++r.passed;
    printf("[PASS] check %u: %s\n", r.total, what);
  } else {
    ++r.failed;
    printf("[FAIL] check %u: %s\n", r.total, what);
  }
}

inline bool ux_vec_eq(const std::vector<ux_len> &a,
                      const std::vector<ux_len> &b) {
  if (a.size() != b.size())
    return false;
  for (size_t i = 0; i < a.size(); ++i)
    if (a[i] != b[i])
      return false;
  return true;
}

inline void ux_print_vec(const char *tag, const std::vector<ux_len> &v) {
  printf("   %s={", tag);
  for (size_t i = 0; i < v.size(); ++i)
    printf("%s%llu", i ? "," : "", (unsigned long long)v[i]);
  printf("}\n");
}

/* legality of an undirected twin coloring */
inline bool
ux_legal(const mjz::graph_ns::basic_forest_t<ux_v, std::vector<ux_len>> &g,
         const std::vector<ux_len> &colors) {
  uint64_t v = 0;
  for (auto row : g.range()) {
    for (auto w : row)
      if (w < colors.size() && w != v && colors[uint64_t(w)] == colors[v])
        return false;
    ++v;
  }
  return true;
}

/* ------------------------------------------------------------------ */
/* layout.hpp : calculate_reverse_postorder / calculate_trace_layout   */
/* ------------------------------------------------------------------ */
inline void ux_test_layout(ux_report_t &r) {
  using opt::none_v;
  /* the diamond: 0->{1,2}, 1->{3}, 2->{3} */
  const ux_rows dia{{1, 2}, {3}, {3}, {}};
  const std::vector<char> all_reach{1, 1, 1, 1};

  /* 1. RPO of the diamond (slot order tiebreak) */
  {
    auto rpo = opt::calculate_reverse_postorder(dia, all_reach, 0);
    const std::vector<ux_len> want{0, 2, 1, 3};
    bool ok = ux_vec_eq(rpo, want);
    if (!ok)
      ux_print_vec("rpo", rpo);
    ux_check(r, ok, "layout: RPO of diamond 0->{1,2},1->3,2->3 == [0,2,1,3]");
  }
  /* 2. degenerate: no rows at all */
  {
    auto rpo =
        opt::calculate_reverse_postorder(ux_rows{}, std::vector<char>{}, 0);
    ux_check(r, rpo.empty(),
             "layout: RPO of the empty row set == {} (degenerate)");
  }
  /* 3. degenerate: junk entry / unreachable entry */
  {
    auto a = opt::calculate_reverse_postorder(dia, all_reach, 7);
    auto b =
        opt::calculate_reverse_postorder(dia, std::vector<char>{0, 1, 1, 1}, 0);
    ux_check(r, a.empty() && b.empty(),
             "layout: RPO junk entry (7>=nb) and unreachable entry == {}");
  }
  /* 4. reachability mask hides block 2 */
  {
    auto rpo =
        opt::calculate_reverse_postorder(dia, std::vector<char>{1, 1, 0, 1}, 0);
    const std::vector<ux_len> want{0, 1, 3};
    bool ok = ux_vec_eq(rpo, want);
    if (!ok)
      ux_print_vec("rpo", rpo);
    ux_check(r, ok, "layout: RPO with reach={1,1,0,1} == [0,1,3]");
  }
  /* 5. trace layout: score = pred count, ties to the earliest slot */
  {
    const std::vector<ux_len> preds_per_block{0, 1, 1, 2};
    const auto rpo = opt::calculate_reverse_postorder(dia, all_reach, 0);
    auto t = opt::calculate_trace_layout(dia, all_reach, preds_per_block, rpo);
    const std::vector<ux_len> want_order{0, 1, 3, 2};
    const std::vector<ux_len> want_next{1, 3, none_v, 2};
    bool ok = ux_vec_eq(t.order, want_order) && ux_vec_eq(t.next, want_next) &&
              t.next.size() == 4;
    if (!ok) {
      ux_print_vec("order", t.order);
      ux_print_vec("next", t.next);
    }
    ux_check(r, ok,
             "layout: trace chains of the diamond: order [0,1,3,2], "
             "next [1,3,none,2]");
  }
  /* 6. degenerate: empty trace */
  {
    auto t = opt::calculate_trace_layout(ux_rows{}, std::vector<char>{},
                                         std::vector<ux_len>{},
                                         std::vector<ux_len>{});
    ux_check(r, t.order.empty() && t.next.empty(),
             "layout: trace layout of the empty graph == empty (degenerate)");
  }
  /* 7. degenerate: a lone self-loop node */
  {
    const ux_rows self{{0}};
    const auto rpo =
        opt::calculate_reverse_postorder(self, std::vector<char>{1}, 0);
    auto t = opt::calculate_trace_layout(self, std::vector<char>{1},
                                         std::vector<ux_len>{0}, rpo);
    bool ok = ux_vec_eq(t.order, std::vector<ux_len>{0}) &&
              ux_vec_eq(t.next, std::vector<ux_len>{none_v});
    ux_check(r, ok,
             "layout: trace layout of the lone self-loop node: order "
             "[0], next [none]");
  }
}

/* ------------------------------------------------------------------ */
/* layoutb.hpp : calculate_block_frequencies / calculate_block_layout  */
/* ------------------------------------------------------------------ */
inline void ux_test_layoutb(ux_report_t &r) {
  /* 8. the chain 0->1->2, multipliers 2 then 1, entry weight 1 */
  {
    const ux_rows rows{{1}, {2}, {}};
    const auto succs = mjz::graph_ns::make_basic_forest<ux_v>(rows);
    const std::vector<ux_len> mult_per_succ_edge{2,
                                                 1}; /* edge0:0->1, e1:1->2 */
    auto freq = opt::calculate_block_frequencies<ux_v>(
        std::vector<ux_len>{0}, 1, succs,
        [&mult_per_succ_edge](ux_edge e) noexcept -> ux_len {
          return mult_per_succ_edge[uint64_t(e.index)];
        },
        1000);
    const std::vector<ux_len> want{1, 2, 2};
    bool ok = ux_vec_eq(freq, want);
    if (!ok)
      ux_print_vec("freq", freq);
    ux_check(r, ok, "layoutb: block frequencies of chain (x2,x1) == [1,2,2]");
  }
  /* 9. a self-loop saturates at the cap */
  {
    const ux_rows rows{{1}, {1}};
    const auto succs = mjz::graph_ns::make_basic_forest<ux_v>(rows);
    auto freq = opt::calculate_block_frequencies<ux_v>(
        std::vector<ux_len>{0}, 1, succs,
        [](ux_edge) noexcept -> ux_len { return 1; }, 10);
    const std::vector<ux_len> want{1, 10};
    bool ok = ux_vec_eq(freq, want);
    if (!ok)
      ux_print_vec("freq", freq);
    ux_check(r, ok,
             "layoutb: self-loop frequency saturates at cap 10 == "
             "[1,10]");
  }
  /* 10. degenerate: empty forest / junk entry */
  {
    const auto empty = mjz::graph_ns::make_basic_forest<ux_v>(ux_rows{});
    auto f0 = opt::calculate_block_frequencies<ux_v>(
        std::vector<ux_len>{}, 1, empty,
        [](ux_edge) noexcept -> ux_len { return 1; }, 10);
    const ux_rows rows{{1}, {}};
    const auto succs = mjz::graph_ns::make_basic_forest<ux_v>(rows);
    auto f1 = opt::calculate_block_frequencies<ux_v>(
        std::vector<ux_len>{5}, 1, succs,
        [](ux_edge) noexcept -> ux_len { return 1; }, 10);
    ux_check(r, f0.empty() && ux_vec_eq(f1, std::vector<ux_len>{0, 0}),
             "layoutb: frequencies of the empty forest == {} and of a junk "
             "entry == zeros (degenerate)");
  }
  /* 11. weighted chain layout */
  {
    const ux_rows rows{{1, 2}, {}, {}, {}};
    const auto succs = mjz::graph_ns::make_basic_forest<ux_v>(rows);
    const std::vector<ux_len> edge_w{10, 20}; /* e0:0->1, e1:0->2 */
    const std::vector<ux_len> block_w{5, 1, 1, 9};
    auto order = opt::calculate_block_layout<ux_v>(
        succs,
        [&edge_w](ux_edge e) noexcept -> ux_len {
          return edge_w[uint64_t(e.index)];
        },
        [&block_w](ux_len b) noexcept -> ux_len {
          return block_w[uint64_t(b)];
        });
    const std::vector<ux_len> want{3, 0, 2, 1};
    bool ok = ux_vec_eq(order, want);
    if (!ok)
      ux_print_vec("order", order);
    ux_check(r, ok,
             "layoutb: weighted layout (bw [5,1,1,9], ew [10,20]) == "
             "[3,0,2,1]");
  }
  /* 12. degenerate: single node / empty forest */
  {
    const auto one = mjz::graph_ns::make_basic_forest<ux_v>(ux_rows{{}});
    auto o1 = opt::calculate_block_layout<ux_v>(
        one, [](ux_edge) noexcept -> ux_len { return 1; },
        [](ux_len) noexcept -> ux_len { return 7; });
    const auto empty = mjz::graph_ns::make_basic_forest<ux_v>(ux_rows{});
    auto o0 = opt::calculate_block_layout<ux_v>(
        empty, [](ux_edge) noexcept -> ux_len { return 1; },
        [](ux_len) noexcept -> ux_len { return 7; });
    ux_check(r, ux_vec_eq(o1, std::vector<ux_len>{0}) && o0.empty(),
             "layoutb: layout of the single node == [0] and of the empty "
             "forest == {} (degenerate)");
  }
}

/* ------------------------------------------------------------------ */
/* lcm.hpp : run_monotone_block_dataflow / calculate_lazy_code_motion  */
/* ------------------------------------------------------------------ */
inline void ux_test_lcm(ux_report_t &r) {
  const ux_rows chain{{1}, {2}, {}};
  const auto succs = mjz::graph_ns::make_basic_forest<ux_v>(chain);
  const auto preds = mjz::graph_ns::make_basic_inv_forest<ux_v>(chain);

  /* 13. forward dataflow: distances on the chain */
  {
    std::vector<ux_len> dist(3, 0);
    opt::run_monotone_block_dataflow<ux_v>(
        succs, preds, false, [&dist](ux_len b) noexcept -> bool {
          const ux_len nd = (b == 0) ? ux_len(0) : dist[uint64_t(b - 1)] + 1;
          if (nd > dist[uint64_t(b)]) {
            dist[uint64_t(b)] = nd;
            return true;
          }
          return false;
        });
    bool ok = ux_vec_eq(dist, std::vector<ux_len>{0, 1, 2});
    if (!ok)
      ux_print_vec("dist", dist);
    ux_check(r, ok, "lcm: forward monotone dataflow distance == [0,1,2]");
  }
  /* 14. backward dataflow: liveness of the whole chain */
  {
    std::vector<char> live(3, 0);
    opt::run_monotone_block_dataflow<ux_v>(
        succs, preds, true, [&live, &chain](ux_len b) noexcept -> bool {
          bool nd = (b == 2);
          for (ux_len w : chain[uint64_t(b)])
            nd = nd || live[uint64_t(w)];
          if (nd && !live[uint64_t(b)]) {
            live[uint64_t(b)] = 1;
            return true;
          }
          return false;
        });
    ux_check(r, live[0] && live[1] && live[2],
             "lcm: backward monotone dataflow liveness: all three live");
  }
  /* 15. lazy code motion on the diamond */
  {
    const ux_rows dia{{1, 2}, {3}, {3}, {}};
    const auto s = mjz::graph_ns::make_basic_forest<ux_v>(dia);
    const auto p = mjz::graph_ns::make_basic_inv_forest<ux_v>(dia);
    std::vector<ux_len> ins, del;
    auto ret = opt::calculate_lazy_code_motion<ux_v>(
        s, p, std::vector<ux_len>{0}, 1,
        [](ux_len, ux_len) noexcept -> bool { return true; },
        [](ux_len b, ux_len) noexcept -> bool { return b == 1 || b == 3; },
        [&ins](ux_len b, ux_len e) noexcept -> void {
          ins.push_back(b * 100 + e);
        },
        [&del](ux_len b, ux_len e) noexcept -> void {
          del.push_back(b * 100 + e);
        });
    bool ok = ret.first == 1 && ret.second == 2 &&
              ux_vec_eq(ins, std::vector<ux_len>{0}) &&
              ux_vec_eq(del, std::vector<ux_len>{100, 300});
    if (!ok) {
      printf("   ret=(%llu,%llu)\n", (unsigned long long)ret.first,
             (unsigned long long)ret.second);
      ux_print_vec("ins", ins);
      ux_print_vec("del", del);
    }
    ux_check(r, ok,
             "lcm: PRE on the diamond: 1 insertion at B0, 2 deletions (B1,B3)");
  }
  /* 16. degenerate: no expressions / empty graph */
  {
    const ux_rows dia{{1, 2}, {3}, {3}, {}};
    const auto s = mjz::graph_ns::make_basic_forest<ux_v>(dia);
    const auto p = mjz::graph_ns::make_basic_inv_forest<ux_v>(dia);
    auto dummy = [](ux_len, ux_len) noexcept -> void {};
    auto a = opt::calculate_lazy_code_motion<ux_v>(
        s, p, std::vector<ux_len>{0}, 0,
        [](ux_len, ux_len) noexcept -> bool { return true; },
        [](ux_len, ux_len) noexcept -> bool { return true; }, dummy, dummy);
    const auto es = mjz::graph_ns::make_basic_forest<ux_v>(ux_rows{});
    const auto ep = mjz::graph_ns::make_basic_inv_forest<ux_v>(ux_rows{});
    auto b = opt::calculate_lazy_code_motion<ux_v>(
        es, ep, std::vector<ux_len>{}, 1,
        [](ux_len, ux_len) noexcept -> bool { return true; },
        [](ux_len, ux_len) noexcept -> bool { return true; }, dummy, dummy);
    ux_check(r, a.first == 0 && a.second == 0 && b.first == 0 && b.second == 0,
             "lcm: degenerate LCM: 0 expressions and the empty graph answer "
             "(0,0)");
  }
  /* 17. a single block that evaluates the expression keeps it */
  {
    const auto s = mjz::graph_ns::make_basic_forest<ux_v>(ux_rows{{}});
    const auto p = mjz::graph_ns::make_basic_inv_forest<ux_v>(ux_rows{{}});
    auto ret = opt::calculate_lazy_code_motion<ux_v>(
        s, p, std::vector<ux_len>{0}, 1,
        [](ux_len, ux_len) noexcept -> bool { return true; },
        [](ux_len, ux_len) noexcept -> bool { return true; },
        [](ux_len, ux_len) noexcept -> void {},
        [](ux_len, ux_len) noexcept -> void {});
    ux_check(r, ret.first == 0 && ret.second == 0,
             "lcm: single transparent evaluating block: nothing moves");
  }
}

/* ------------------------------------------------------------------ */
/* census.hpp : calculate_census_tables / region mask / header order   */
/* ------------------------------------------------------------------ */
inline void ux_test_census(ux_report_t &r) {
  /* 18. the census tables over a two-block site stream (block 0 owns sites
   * 0..2, block 1 owns site 3) */
  {
    const std::vector<std::pair<ux_len, ux_len>> block_sites{{0, 3}, {3, 4}};
    const std::vector<ux_len> def_of_site{0, 5, 1, 0};
    const std::vector<char> const_of_site{0, 0, 0, 1};
    const std::vector<ux_len> value_of_site{0, 0, 0, 7};
    auto C = opt::calculate_census_tables(block_sites, def_of_site,
                                          const_of_site, value_of_site, 3);
    bool ok = ux_vec_eq(C.def_site, std::vector<ux_len>{3, 2, opt::none_v}) &&
              ux_vec_eq(C.def_block, std::vector<ux_len>{1, 0, opt::none_v}) &&
              C.const_mask[0] == 1 && C.const_mask[1] == 0 &&
              C.const_mask[2] == 0 &&
              ux_vec_eq(C.const_value, std::vector<ux_len>{7, 0, 0});
    if (!ok) {
      ux_print_vec("def_site", C.def_site);
      ux_print_vec("def_block", C.def_block);
    }
    ux_check(r, ok,
             "census: tables over 4 sites/2 blocks: last def wins "
             "(v0 site3/block1), v1 site2/block0, v2 none, const 7 on "
             "v0");
  }
  /* 19. degenerate: zero vars / no sites */
  {
    auto C0 = opt::calculate_census_tables(
        std::vector<std::pair<ux_len, ux_len>>{}, std::vector<ux_len>{},
        std::vector<char>{}, std::vector<ux_len>{}, 0);
    auto C1 = opt::calculate_census_tables(
        std::vector<std::pair<ux_len, ux_len>>{}, std::vector<ux_len>{},
        std::vector<char>{}, std::vector<ux_len>{}, 2);
    ux_check(r,
             C0.def_site.empty() && C0.const_mask.empty() &&
                 ux_vec_eq(C1.def_site,
                           std::vector<ux_len>{opt::none_v, opt::none_v}),
             "census: degenerate: 0 vars -> empty tables, no sites -> "
             "all none_v");
  }
  /* 20. the region mask */
  {
    const std::vector<std::pair<ux_len, ux_len>> block_sites{{0, 3}, {3, 4}};
    const std::vector<ux_len> def_of_site{0, 5, 1, 0};
    auto C = opt::calculate_census_tables(block_sites, def_of_site,
                                          std::vector<char>(4, 0),
                                          std::vector<ux_len>(4, 0), 2);
    auto m0 = opt::calculate_defs_in_region_mask(C, std::vector<char>{1, 1});
    auto m1 = opt::calculate_defs_in_region_mask(C, std::vector<char>{1, 0});
    bool ok = (m0.size() == 2 && m0[0] == 1 && m0[1] == 1) &&
              (m1.size() == 2 && m1[0] == 0 && m1[1] == 1);
    ux_check(r, ok,
             "census: defs-in-region mask: both blocks -> [1,1]; "
             "block 0 only -> [0,1] (v0 def sits in block 1)");
  }
  /* 21. degenerate: empty region mask keeps every def out */
  {
    const std::vector<std::pair<ux_len, ux_len>> block_sites{{0, 1}};
    auto C = opt::calculate_census_tables(block_sites, std::vector<ux_len>{0},
                                          std::vector<char>{1},
                                          std::vector<ux_len>{9}, 1);
    auto m = opt::calculate_defs_in_region_mask(C, std::vector<char>{});
    ux_check(r, m.size() == 1 && m[0] == 0,
             "census: empty in_region mask -> no var counts as defined "
             "inside (degenerate)");
  }
  /* 22. innermost-first header order */
  {
    const std::vector<ux_len> inner{0, 1, 2, 2};
    const std::vector<ux_len> nest{1, 2, 1, 9};
    auto h = opt::calculate_innermost_first_headers(inner, nest);
    bool ok = ux_vec_eq(h, std::vector<ux_len>{1, 0, 2});
    if (!ok)
      ux_print_vec("headers", h);
    ux_check(r, ok,
             "census: innermost-first headers of nest [1,2,1,9] == [1,0,2]");
  }
  /* 23. degenerate: no headers */
  {
    auto h = opt::calculate_innermost_first_headers(std::vector<ux_len>{},
                                                    std::vector<ux_len>{});
    ux_check(r, h.empty(),
             "census: innermost-first of empty == {} "
             "(degenerate)");
  }
}

/* ------------------------------------------------------------------ */
/* bits.hpp : run_known_bits_analysis / run_demanded_bits_analysis     */
/* ------------------------------------------------------------------ */
inline void ux_test_bits(ux_report_t &r) {
  using bits_t = opt::basic_known_bits_t<ux_v, 64>;
  using mask_t = mjz::uintN_t<ux_v, 64>;
  auto mk = [](uint64_t z, uint64_t o) noexcept -> bits_t {
    return bits_t{mask_t(z), mask_t(o)};
  };
  const ux_rows succ{{1}, {}};
  const auto preds = mjz::graph_ns::make_basic_inv_forest<ux_v>(succ);
  const ux_rows phis{{}, {0}}; /* phi 0 lives in block 1 */
  const auto phis_f = mjz::graph_ns::make_basic_forest<ux_v>(phis);
  const ux_rows events{{0, 1}, {0}};

  /* 24. the forward known-bits fixpoint */
  {
    std::vector<bits_t> got(4, bits_t{});
    opt::run_known_bits_analysis<ux_v>(
        preds, phis_f, events, 3,
        [](ux_len b, ux_len e) noexcept -> ux_len {
          if (b == 0 && e == 0)
            return ux_len(-1); /* writes s0 with no read */
          if (b == 0 && e == 1)
            return 0; /* reads s0 */
          return 1;   /* (b==1,e==0) reads s1 */
        },
        [](ux_len b, ux_len e) noexcept -> ux_len {
          if (b == 0 && e == 0)
            return 0; /* writes s0 */
          if (b == 0 && e == 1)
            return 1; /* writes s1 */
          return 2;   /* writes s2 */
        },
        [](ux_len, ux_edge) noexcept -> ux_len { return 0; },
        [&mk](ux_len b, ux_len e, bits_t rb) noexcept -> bits_t {
          if (b == 0 && e == 0)
            return mk(0x0F, 0xF0);
          if (b == 0 && e == 1)
            return rb;
          return bits_t{rb.zero, mask_t(rb.one | mask_t(1))};
        },
        [&got](ux_len s, bits_t b) noexcept -> void {
          if (s < got.size())
            got[uint64_t(s)] = b;
        });
    bool ok = got[0].zero.words[0] == 0x0F && got[0].one.words[0] == 0xF0 &&
              got[1].zero.words[0] == 0x0F && got[1].one.words[0] == 0xF0 &&
              got[2].zero.words[0] == 0x0F && got[2].one.words[0] == 0xF1 &&
              got[3].zero.words[0] == 0x0F && got[3].one.words[0] == 0xF0;
    if (!ok)
      for (unsigned i = 0; i < 4; ++i)
        printf("   s%u: zero=%llX one=%llX\n", i,
               (unsigned long long)got[i].zero.words[0],
               (unsigned long long)got[i].one.words[0]);
    ux_check(r, ok,
             "bits: known bits s0/s1 {0x0F,0xF0}, s2 {0x0F,0xF1}, "
             "phi source {0x0F,0xF0}");
  }
  /* 25. degenerate: the empty system */
  {
    const auto e_preds = mjz::graph_ns::make_basic_inv_forest<ux_v>(ux_rows{});
    const auto e_phis = mjz::graph_ns::make_basic_forest<ux_v>(ux_rows{});
    unsigned fired = 0;
    opt::run_known_bits_analysis<ux_v>(
        e_preds, e_phis, ux_rows{}, 0,
        [](ux_len, ux_len) noexcept -> ux_len { return ux_len(-1); },
        [](ux_len, ux_len) noexcept -> ux_len { return ux_len(-1); },
        [](ux_len, ux_edge) noexcept -> ux_len { return ux_len(-1); },
        [](ux_len, ux_len, bits_t rb) noexcept -> bits_t { return rb; },
        [&fired](ux_len, bits_t) noexcept -> void { ++fired; });
    ux_check(r, fired == 0,
             "bits: known bits of the empty system fires "
             "nothing (degenerate)");
  }
  /* 26. the backward demanded-bits fixpoint */
  {
    const ux_rows ev2{{0}, {0, 1}}; /* b0: print(s0); b1: s1->s2, print(s2) */
    std::vector<mask_t> got(3, mask_t{});
    const auto preds2 = mjz::graph_ns::make_basic_inv_forest<ux_v>(succ);
    const auto no_phis =
        mjz::graph_ns::make_basic_forest<ux_v>(ux_rows{{}, {}});
    opt::run_demanded_bits_analysis<ux_v>(
        preds2, no_phis, ev2, 3,
        [](ux_len b, ux_len e) noexcept -> ux_len {
          if (b == 0)
            return 0;
          return (e == 0) ? 1 : 2;
        },
        [](ux_len b, ux_len e) noexcept -> ux_len {
          if (b == 1 && e == 0)
            return 2;
          return ux_len(-1);
        },
        [](ux_len, ux_edge) noexcept -> ux_len { return ux_len(-1); },
        [](ux_len b, ux_len e, mask_t m) noexcept -> mask_t {
          if (b == 0 && e == 0)
            return mask_t(0xFF);
          if (b == 1 && e == 1)
            return mask_t(0x0F);
          return m;
        },
        [&got](ux_len s, mask_t m) noexcept -> void {
          if (s < got.size())
            got[uint64_t(s)] = m;
        });
    bool ok = got[0].words[0] == 0xFF && got[1].words[0] == 0x0F &&
              got[2].words[0] == 0x0F;
    if (!ok)
      for (unsigned i = 0; i < 3; ++i)
        printf("   s%u: demanded=%llX\n", i,
               (unsigned long long)got[i].words[0]);
    ux_check(r, ok,
             "bits: demanded bits s0=0xFF (print), s1=s2=0x0F "
             "(print of s2 through the copy)");
  }
  /* 27. degenerate: no events at all -> all masks empty */
  {
    const auto preds0 = mjz::graph_ns::make_basic_inv_forest<ux_v>(succ);
    const auto no_phis =
        mjz::graph_ns::make_basic_forest<ux_v>(ux_rows{{}, {}});
    std::vector<mask_t> got(2, mask_t(0xFFFFFFFFFFFFFFFFull));
    opt::run_demanded_bits_analysis<ux_v>(
        preds0, no_phis, ux_rows{{}, {}}, 2,
        [](ux_len, ux_len) noexcept -> ux_len { return ux_len(-1); },
        [](ux_len, ux_len) noexcept -> ux_len { return ux_len(-1); },
        [](ux_len, ux_edge) noexcept -> ux_len { return ux_len(-1); },
        [](ux_len, ux_len, mask_t m) noexcept -> mask_t { return m; },
        [&got](ux_len s, mask_t m) noexcept -> void {
          if (s < got.size())
            got[uint64_t(s)] = m;
        });
    ux_check(r, got[0].words[0] == 0 && got[1].words[0] == 0,
             "bits: demanded bits of the eventless system == empty masks "
             "(degenerate)");
  }
  /* 28. the bit-knowledge value type itself */
  {
    bits_t a = mk(0xF0, 0x0F);
    bits_t b = a;
    mask_t both = mask_t(a.zero & a.one);
    ux_check(r,
             b.zero.words[0] == 0xF0 && b.one.words[0] == 0x0F &&
                 both.words[0] == 0,
             "bits: basic_known_bits_t copies and keeps zero/one disjoint");
  }
}

/* ------------------------------------------------------------------ */
/* semicolor.hpp : the SDP coloring family                             */
/* ------------------------------------------------------------------ */
inline void ux_test_semicolor(ux_report_t &r) {
  using opt::splitmix_rng_t;
  /* the DIRECTED triangle: make_basic_undirect_forest_from_directed builds
   * the symmetric twin itself -- feeding it already-symmetric rows would
   * double every edge (each arc its own term) */
  const ux_rows k3_rows{{1, 2}, {2}, {}};
  const auto k3 =
      mjz::graph_ns::make_basic_undirect_forest_from_directed<ux_v>(k3_rows);

  /* 29. the deterministic rng */
  {
    splitmix_rng_t a{}, b{};
    const uint64_t n1 = a.next();
    const uint64_t n2 = a.next();
    const uint64_t n3 = a.next();
    const double u1 = b.uniform01();
    const double u2 = b.uniform01();
    const double norm = a.approx_normal01();
    bool ok = n1 == 0xE220A8397B1DCDAFull && n2 == 0x6E789E6AA1B965F4ull &&
              n3 == 0x06C45D188009454Full && b.next() == n3 &&
              u1 == 0.8833108082136426 && u2 == 0.43152799704850997 &&
              norm > -8.0 && norm < 8.0;
    ux_check(r, ok,
             "semicolor: splitmix64 sequence (3 words hand-computed) "
             "+ uniform01 pair + a finite normal draw");
  }
  /* 30. the SDP feasibility kernel on K3 */
  {
    unsigned pocs_events = 0;
    auto vc = opt::find_vector_coloring<ux_v>(
        k3, -0.5 + opt::semicolor_edge_slack_v, 0,
        [&pocs_events](ux_phase p, ux_len, double) noexcept -> void {
          if (p == ux_phase::pocs_round_v)
            ++pocs_events;
        });
    double nrm_max = 0.0;
    for (uint64_t i = 0; i < uint64_t(vc.d ? 3 : 0); ++i) {
      double n2 = 0.0;
      for (uint64_t s = 0; s < uint64_t(vc.d); ++s) {
        const double c = vc.u[i * uint64_t(vc.d) + s];
        n2 += c * c;
      }
      const double err = (n2 - 1.0) < 0.0 ? -(n2 - 1.0) : (n2 - 1.0);
      if (err > nrm_max)
        nrm_max = err;
    }
    bool ok = vc.tau >= -0.55 && vc.tau <= -0.35 && vc.iters >= 1 &&
              vc.d >= 1 && vc.u.size() == 3 * uint64_t(vc.d) && nrm_max < 1e-9;
    printf("   tau=%.6f iters=%llu d=%llu events=%u\n", vc.tau,
           (unsigned long long)vc.iters, (unsigned long long)vc.d, pocs_events);
    ux_check(r, ok && pocs_events >= 1,
             "semicolor: find_vector_coloring on K3: tau near -1/2, unit "
             "rows, >=1 POCS event");
  }
  /* 31. degenerate: the empty graph answers the empty coloring */
  {
    const auto empty =
        mjz::graph_ns::make_basic_undirect_forest_from_directed<ux_v>(
            ux_rows{});
    auto vc = opt::find_vector_coloring<ux_v>(
        empty, -0.5, 8, [](ux_phase, ux_len, double) noexcept -> void {});
    ux_check(r, vc.u.empty() && vc.d == 0 && vc.tau == -1.0 && vc.iters == 0,
             "semicolor: find_vector_coloring of the empty graph == "
             "(no vectors, tau -1, 0 rounds) (degenerate)");
  }
  /* 32. the legality repair on a fully-conflicted K3 */
  {
    std::vector<ux_len> colors{0, 0, 0};
    ux_len count = 1;
    const auto g = k3;
    auto repairs = opt::repair_monochromatic_edges<ux_v>(
        g, colors, count, [](ux_phase, ux_len, double) noexcept -> void {});
    bool ok = ux_vec_eq(colors, std::vector<ux_len>{1, 2, 0}) && count == 3 &&
              repairs == 2;
    if (!ok) {
      ux_print_vec("colors", colors);
      printf("   count=%llu repairs=%llu\n", (unsigned long long)count,
             (unsigned long long)repairs);
    }
    ux_check(r, ok,
             "semicolor: repair of all-zero K3 == colors [1,2,0], "
             "count 3, 2 repairs (hand-traced)");
  }
  /* 33. a legal coloring needs no repair */
  {
    const ux_rows path{{1}, {2}, {}}; /* directed path 0-1-2 */
    const auto pg =
        mjz::graph_ns::make_basic_undirect_forest_from_directed<ux_v>(path);
    std::vector<ux_len> colors{0, 1, 0};
    ux_len count = 2;
    auto repairs = opt::repair_monochromatic_edges<ux_v>(
        pg, colors, count, [](ux_phase, ux_len, double) noexcept -> void {});
    ux_check(r,
             repairs == 0 && colors[0] == 0 && colors[1] == 1 &&
                 colors[2] == 0 && count == 2,
             "semicolor: repair of an already-legal path coloring == 0 "
             "repairs");
  }
  /* 34. the exponential descent, greedy one-hot seed on K3 */
  {
    splitmix_rng_t rng{42};
    auto rep = opt::descend_exponential_potential<ux_v>(
        k3, 5.0, 0.05, 8, 1e-6, rng,
        [](ux_phase, ux_len, double) noexcept -> void {},
        opt::exp_init_e::greedy_one_hot_v);
    bool ok = rep.d == 3 && rep.u.size() == 9 && rep.initial_potential == 3.0 &&
              rep.rounds >= 1 && rep.potential <= 3.0;
    printf("   d=%llu F0=%.6f F=%.6f rounds=%llu\n", (unsigned long long)rep.d,
           rep.initial_potential, rep.potential,
           (unsigned long long)rep.rounds);
    ux_check(r, ok,
             "semicolor: greedy one-hot seed on K3: F0 == |E| == 3 "
             "exactly, d == 3, descent does not rise");
  }
  /* 35. the ramped schedule rides the full round cap */
  {
    splitmix_rng_t rng{7};
    auto rep = opt::descend_exponential_potential<ux_v>(
        k3, 5.0, 0.05, 8, 1e-6, rng,
        [](ux_phase, ux_len, double) noexcept -> void {},
        opt::exp_init_e::greedy_one_hot_v,
        opt::exp_alpha_schedule_e::low_to_high_v);
    ux_check(r, rep.rounds == 8 && !rep.converged,
             "semicolor: the low_to_high ramp runs the full 8 rounds with the "
             "quiet gate off");
  }
  /* 36. degenerate: nothing to separate */
  {
    const auto empty =
        mjz::graph_ns::make_basic_undirect_forest_from_directed<ux_v>(
            ux_rows{});
    const auto isolated =
        mjz::graph_ns::make_basic_undirect_forest_from_directed<ux_v>(
            ux_rows{{}, {}, {}});
    splitmix_rng_t r1{}, r2{};
    auto a = opt::descend_exponential_potential<ux_v>(
        empty, 5.0, 0.05, 8, 1e-6, r1,
        [](ux_phase, ux_len, double) noexcept -> void {});
    auto b = opt::descend_exponential_potential<ux_v>(
        isolated, 5.0, 0.05, 8, 1e-6, r2,
        [](ux_phase, ux_len, double) noexcept -> void {});
    ux_check(r,
             a.rounds == 0 && a.converged && a.potential == 0.0 &&
                 b.rounds == 0 && b.converged && b.potential == 0.0,
             "semicolor: descent on the empty and the edgeless graph == 0 "
             "rounds, converged, F 0 (degenerate)");
  }
  /* 37. the KMS events face on K3 */
  {
    unsigned events = 0;
    auto rep = opt::color_graph_sdp_events<ux_v>(
        k3, [&events](ux_phase, ux_len, double) noexcept -> void { ++events; });
    bool in_range = true;
    for (ux_len c : rep.colors)
      in_range = in_range && c < rep.count;
    printf("   count=%llu events=%u tau=%.4f\n", (unsigned long long)rep.count,
           events, rep.sdp_tau);
    ux_check(r,
             rep.colors.size() == 3 && ux_legal(k3, rep.colors) && in_range &&
                 rep.count == 3 && events >= 1,
             "semicolor: color_graph_sdp_events on K3: legal, exactly 3 "
             "colors, events fired");
  }
  /* 38. degenerate KMS: empty and edgeless */
  {
    const auto empty =
        mjz::graph_ns::make_basic_undirect_forest_from_directed<ux_v>(
            ux_rows{});
    const auto isolated =
        mjz::graph_ns::make_basic_undirect_forest_from_directed<ux_v>(
            ux_rows{{}, {}, {}});
    auto a = opt::color_graph_sdp_events<ux_v>(
        empty, [](ux_phase, ux_len, double) noexcept -> void {});
    auto b = opt::color_graph_sdp_events<ux_v>(
        isolated, [](ux_phase, ux_len, double) noexcept -> void {});
    ux_check(r,
             a.colors.empty() && a.count == 0 && b.colors.size() == 3 &&
                 b.count == 1 && b.colors[0] == 0,
             "semicolor: KMS of the empty graph == ({},0) and of the edgeless "
             "== (all 0,1) (degenerate)");
  }
  /* 39. the plain KMS face */
  {
    auto p = opt::color_graph_sdp<ux_v>(k3);
    const auto empty =
        mjz::graph_ns::make_basic_undirect_forest_from_directed<ux_v>(
            ux_rows{});
    auto e = opt::color_graph_sdp<ux_v>(empty);
    ux_check(r,
             p.second == 3 && p.first.size() == 3 && ux_legal(k3, p.first) &&
                 e.first.empty() && e.second == 0,
             "semicolor: color_graph_sdp (the plain pair face) on K3 legal "
             "with 3 colors; empty graph == ({},0)");
  }
  /* 40. the exponential events face, all defaults */
  {
    auto rep = opt::color_graph_sdp_exponential_events<ux_v>(
        k3, 0, [](ux_phase, ux_len, double) noexcept -> void {});
    bool in_range = true;
    for (ux_len c : rep.colors)
      in_range = in_range && c < rep.count;
    printf("   count=%llu d=%llu rounds=%llu F=%.4f\n",
           (unsigned long long)rep.count, (unsigned long long)rep.d,
           (unsigned long long)rep.rounds, rep.potential);
    ux_check(r,
             rep.colors.size() == 3 && ux_legal(k3, rep.colors) && in_range &&
                 rep.count >= 3 && !rep.u.empty() && rep.d >= 1,
             "semicolor: color_graph_sdp_exponential_events (defaults) on K3: "
             "legal, >=3 colors, vectors present");
  }
  /* 41. the exponential events face with the greedy-seeded ramp knobs */
  {
    auto rep = opt::color_graph_sdp_exponential_events<ux_v>(
        k3, 0, [](ux_phase, ux_len, double) noexcept -> void {}, 0x5EEDC0DEull,
        5.0, 0.05, 16, 1e-6, opt::exp_init_e::greedy_one_hot_v,
        opt::exp_alpha_schedule_e::low_to_high_v);
    bool in_range = true;
    for (ux_len c : rep.colors)
      in_range = in_range && c < rep.count;
    ux_check(r,
             rep.d == 3 && rep.u.size() == 9 && rep.colors.size() == 3 &&
                 ux_legal(k3, rep.colors) && in_range && rep.count >= 3,
             "semicolor: exponential events with greedy_one_hot + "
             "low_to_high knobs on K3: legal, rank-3 embedding");
  }
  /* 42. the plain exponential face */
  {
    auto p = opt::color_graph_sdp_exponential<ux_v>(k3);
    const auto empty =
        mjz::graph_ns::make_basic_undirect_forest_from_directed<ux_v>(
            ux_rows{});
    auto e = opt::color_graph_sdp_exponential<ux_v>(empty);
    bool in_range = true;
    for (ux_len c : p.first)
      in_range = in_range && c < p.second;
    ux_check(r,
             p.first.size() == 3 && ux_legal(k3, p.first) && in_range &&
                 p.second >= 3 && e.first.empty() && e.second == 0,
             "semicolor: color_graph_sdp_exponential (the plain pair face) on "
             "K3 legal; empty graph == ({},0)");
  }
  /* 43. the family's named constants */
  {
    bool ok = opt::semicolor_exp_alpha_low_v == 2.0 &&
              opt::semicolor_exp_alpha_high_v == 20.0 &&
              opt::semicolor_default_eta_v == 0.05 &&
              opt::semicolor_default_rounds_v == 128 &&
              opt::semicolor_edge_slack_v == 0.01 &&
              opt::semicolor_pocs_iter_cap_v == 400 &&
              opt::semicolor_singleton_at_v == 2;
    ux_check(r, ok,
             "semicolor: the documented default constants "
             "(alpha ramp 2..20, eta .05, 128 rounds, eps .01, cap "
             "400)");
  }
}

} // namespace ux_opt_layout_detail

inline int ux_opt_layout() {
  using namespace ux_opt_layout_detail;
  ux_report_t r{};
  ux_test_layout(r);
  ux_test_layoutb(r);
  ux_test_lcm(r);
  ux_test_census(r);
  ux_test_bits(r);
  ux_test_semicolor(r);
  printf("ux_opt_layout: %u/%u checks passed, %u failed\n", r.passed, r.total,
         r.failed);
  return int(r.failed);
}
