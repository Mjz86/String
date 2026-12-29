// MIT License ( same as the repo , see mjz_lib/... )
// the unit tests for the optimization kernel family in graph/ :
//   lcm ( lazy code motion ) , constraints ( difference constraints ) ,
//   cd ( control dependence + the adce flood ) , lcssa ( the loop exit
//   phi layer ) , dependence ( the gcd test + the loop distribution ) ,
//   schedule ( the critical path list schedule + the recurrence mii ) ,
//   layout ( block frequencies + the chain layout ) , pressure ( the
//   live range splitting ) , shrinkwrap ( the save / restore layer ) and
//   bits ( the known / demanded bits engines ) .

// ------------------------------------------------------------------
// converted to a header test ( mjz_lib/graph/test/ ) from
// tests/opt_kernels_test.cpp : the program body is verbatim ; only the include
// paths moved and the file 's main ( ) became run_opt_kernels_test_impl ( )
// inside opt_kernels_test_detail_ns . running the test :
//   include this header and call mjz::graph_ns::test_ns::run_opt_kernels_test(
//   )  ( returns 0 on pass ) .
// ------------------------------------------------------------------

#ifndef MJZ_SRC_GRAPH_TEST_opt_kernels_test_FILE_
#define MJZ_SRC_GRAPH_TEST_opt_kernels_test_FILE_

#include "../../alllib_import.hpp"
#include "../alllib.hpp"

namespace mjz::graph_ns::test_ns {
namespace opt_kernels_test_detail_ns {

using namespace mjz;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns;
inline static constexpr version_t pv{};

static int fails = 0;
#define MJZ_TEST_OPT_KERNELS_CHECK(cond)                                       \
  do {                                                                         \
    if (!(cond)) {                                                             \
      std::printf("FAIL %s : %d\n", #cond, __LINE__);                          \
      fails++;                                                                 \
    }                                                                          \
  } while (0)

// ---- the lazy code motion ----
static void lcm_tests() {
  { // the classic diamond : one insertion covers both arm evaluations .
    std::vector<std::vector<uintlen_t>> succs{{1, 2}, {3}, {3}, {}};
    auto sf = make_basic_forest<pv>(succs);
    auto pf = sf.make_inv();
    std::vector<uintlen_t> ins{}, dels{};
    auto [ni, nd] = calculate_lazy_code_motion<pv>(
        sf, pf, std::vector<uintlen_t>{0}, 1,
        [](uintlen_t, uintlen_t) noexcept { return true; },
        [](uintlen_t b, uintlen_t) noexcept { return b == 1 || b == 3; },
        [&](uintlen_t b, uintlen_t e) noexcept { ins.push_back(b * 100 + e); },
        [&](uintlen_t b, uintlen_t e) noexcept {
          dels.push_back(b * 100 + e);
        });
    MJZ_TEST_OPT_KERNELS_CHECK(ni == 1 && nd == 2);
    MJZ_TEST_OPT_KERNELS_CHECK(ins.size() == 1 && ins[0] == 0);
    MJZ_TEST_OPT_KERNELS_CHECK(dels.size() == 2 && dels[0] == 100 &&
                               dels[1] == 300);
  }
  { // the straight chain : the later evaluation goes .
    std::vector<std::vector<uintlen_t>> succs{{1}, {}};
    auto sf = make_basic_forest<pv>(succs);
    auto pf = sf.make_inv();
    std::vector<uintlen_t> ins{}, dels{};
    std::ignore = calculate_lazy_code_motion<pv>(
        sf, pf, std::vector<uintlen_t>{0}, 1,
        [](uintlen_t, uintlen_t) noexcept { return true; },
        [](uintlen_t, uintlen_t) noexcept { return true; },
        [&](uintlen_t b, uintlen_t e) noexcept { ins.push_back(b * 100 + e); },
        [&](uintlen_t b, uintlen_t e) noexcept {
          dels.push_back(b * 100 + e);
        });
    MJZ_TEST_OPT_KERNELS_CHECK(ins.empty());
    MJZ_TEST_OPT_KERNELS_CHECK(dels.size() == 1 && dels[0] == 100);
  }
  { // the single block loop : the loop body evaluation hoists to the entry .
    std::vector<std::vector<uintlen_t>> succs{{1}, {1, 2}, {}};
    auto sf = make_basic_forest<pv>(succs);
    auto pf = sf.make_inv();
    std::vector<uintlen_t> ins{}, dels{};
    std::ignore = calculate_lazy_code_motion<pv>(
        sf, pf, std::vector<uintlen_t>{0}, 1,
        [](uintlen_t, uintlen_t) noexcept { return true; },
        [](uintlen_t b, uintlen_t) noexcept { return b == 1; },
        [&](uintlen_t b, uintlen_t e) noexcept { ins.push_back(b * 100 + e); },
        [&](uintlen_t b, uintlen_t e) noexcept {
          dels.push_back(b * 100 + e);
        });
    MJZ_TEST_OPT_KERNELS_CHECK(ins.size() == 1 && ins[0] == 0);
    MJZ_TEST_OPT_KERNELS_CHECK(dels.size() == 1 && dels[0] == 100);
  }
  { // the tail bits beyond expression_count never leak into the plan .
    std::vector<std::vector<uintlen_t>> succs{{1}, {}};
    auto sf = make_basic_forest<pv>(succs);
    auto pf = sf.make_inv();
    uintlen_t ins{};
    auto [ni, nd] = calculate_lazy_code_motion<pv>(
        sf, pf, std::vector<uintlen_t>{0}, 3,
        [](uintlen_t, uintlen_t) noexcept { return true; },
        [](uintlen_t b, uintlen_t) noexcept { return b == 0; },
        [&](uintlen_t, uintlen_t) noexcept { ins++; },
        [](uintlen_t, uintlen_t) noexcept {});
    MJZ_TEST_OPT_KERNELS_CHECK(ni == ins && nd == 0 && ni == 0);
  }
}

// ---- the difference constraints ----
static void constraints_tests() {
  { // feasible : the greatest solution sits at 0 / the tight bounds .
    std::vector<std::vector<uintlen_t>> edges{{1}, {}, {}};
    auto f = make_basic_forest<pv>(edges);
    auto [bounds, witness] =
        calculate_difference_constraint_bounds<pv, int64_t>(
            f, [](uintlen_t) noexcept { return int64_t(5); });
    MJZ_TEST_OPT_KERNELS_CHECK(witness.empty());
    MJZ_TEST_OPT_KERNELS_CHECK(bounds[0] == 0 && bounds[1] == 0 &&
                               bounds[2] == 0);
  }
  { // the positive cycle stays feasible .
    std::vector<std::vector<uintlen_t>> edges{{1}, {0}};
    auto f = make_basic_forest<pv>(edges);
    auto [bounds, witness] =
        calculate_difference_constraint_bounds<pv, int64_t>(
            f, [](uintlen_t) noexcept { return int64_t(1); });
    MJZ_TEST_OPT_KERNELS_CHECK(witness.empty());
    MJZ_TEST_OPT_KERNELS_CHECK(bounds[0] == 0 && bounds[1] == 0);
  }
  { // the negative cycle gives a witness walk .
    std::vector<std::vector<uintlen_t>> edges{{1}, {0}};
    auto f = make_basic_forest<pv>(edges);
    auto [bounds, witness] =
        calculate_difference_constraint_bounds<pv, int64_t>(
            f, [](uintlen_t edge) noexcept {
              return edge ? int64_t(-1) : int64_t(-2);
            });
    MJZ_TEST_OPT_KERNELS_CHECK(!witness.empty());
    MJZ_TEST_OPT_KERNELS_CHECK(witness.size() == 2);
    MJZ_TEST_OPT_KERNELS_CHECK(witness[0] != witness[1]);
  }
}

// ---- the control dependence + the adce flood ----
static void cd_tests() {
  std::vector<std::vector<uintlen_t>> succs{{1, 2}, {3}, {3}, {}};
  auto sf = make_basic_forest<pv>(succs);
  auto pf = sf.make_inv();
  auto pdoms =
      calculate_post_dominators_from_exits<pv>(std::vector<uintlen_t>{3}, sf);
  pdoms.resize(4); // drop the synthetic root
  auto cdf = make_control_dependence_forest<pv>(pdoms, sf);
  auto cr = cdf.range();
  MJZ_TEST_OPT_KERNELS_CHECK(cr[0].size() == 0);
  MJZ_TEST_OPT_KERNELS_CHECK(cr[1].size() == 1 && cr[1][0] == 0);
  MJZ_TEST_OPT_KERNELS_CHECK(cr[2].size() == 1 && cr[2][0] == 0);
  MJZ_TEST_OPT_KERNELS_CHECK(cr[3].size() == 0);
  // the api after the upstream improvement : the live branches come back
  // as a sorted vector instead of a callback stream .
  std::vector<uintlen_t> live = calculate_live_control_dependences<pv>(
      cdf, [](uintlen_t b) noexcept { return b == 1; });
  MJZ_TEST_OPT_KERNELS_CHECK(live.size() == 1);
  MJZ_TEST_OPT_KERNELS_CHECK(live.size() == 1 && live[0] == 0);
}

// ---- the loop exit phi layer ----
static void lcssa_tests() {
  std::vector<std::vector<uintlen_t>> succs{{1, 4}, {1, 2}, {3}, {}, {3}};
  auto sf = make_basic_forest<pv>(succs);
  auto pf = sf.make_inv();
  auto idoms = calculate_dominators_from_entry<pv>(0, sf, pf);
  auto domf = make_dominator_forest_given_dominators<pv>(idoms);
  auto df = calculate_dominance_frontiers_given_dominators<pv>(idoms, pf);
  auto in_loop = [](uintlen_t b) noexcept { return b == 0 || b == 1; };
  auto phis = calculate_loop_exit_phi_blocks<pv>(df, pf, in_loop);
  MJZ_TEST_OPT_KERNELS_CHECK(phis.size() == 3);
  MJZ_TEST_OPT_KERNELS_CHECK(phis[0] == 2 && phis[1] == 3 && phis[2] == 4);
}

// ---- the dependence family ----
static void dependence_tests() {
  int64_t a[]{2}, b[]{4};
  MJZ_TEST_OPT_KERNELS_CHECK(!gcd_dependence_impossible<pv>(a, b, 0));
  MJZ_TEST_OPT_KERNELS_CHECK(gcd_dependence_impossible<pv>(a, b, 1));
  { // the backward edge 2->1 forbids cut 2 : s1/s2 stay glued ,
    // every other cut splits ( the cut-inversion fix 's pole : segments
    // split at the ALLOWED cuts , the carried pair stays whole ) .
    std::vector<std::vector<uintlen_t>> deps{{}, {2}, {1}, {}};
    auto df = make_basic_forest<pv>(deps);
    auto seg = calculate_dependence_distribution<pv>(df);
    MJZ_TEST_OPT_KERNELS_CHECK(seg[0] == 0 && seg[1] == 1 && seg[2] == 1 &&
                               seg[3] == 2);
  }
  { // a forward only body : nothing is forced , every statement takes
    // its own lane ( the maximally-split distribution -- the old pin
    // " the minimal single loop " was the inverted pole ) .
    std::vector<std::vector<uintlen_t>> deps{{}, {0}, {1}, {}};
    auto df = make_basic_forest<pv>(deps);
    auto seg = calculate_dependence_distribution<pv>(df);
    MJZ_TEST_OPT_KERNELS_CHECK(seg[0] == 0 && seg[1] == 1 && seg[2] == 2 &&
                               seg[3] == 3);
  }
}

// ---- the scheduler ----
static void schedule_tests() {
  std::vector<std::vector<uintlen_t>> deps{{}, {0}, {0}, {1, 2}};
  auto df = make_basic_forest<pv>(deps);
  uintlen_t lat[4] = {1, 1, 5, 1};
  std::vector<uintlen_t> order{}, starts{};
  auto [ord, strt, makespan] = calculate_critical_path_list_schedule<pv>(
      df, [&](uintlen_t n) noexcept { return lat[n]; }, 1,
      [](uintlen_t, uintlen_t) noexcept { return uintlen_t(0); },
      [](uintlen_t) noexcept { return uintlen_t(0); },
      [&](uintlen_t n, uintlen_t s) noexcept {
        order.push_back(n);
        starts.push_back(s);
      },
      [](uintlen_t) noexcept {});
  MJZ_TEST_OPT_KERNELS_CHECK(order.size() == 4);
  MJZ_TEST_OPT_KERNELS_CHECK(order[0] == 0 &&
                             order[1] == 2); // the critical path first
  MJZ_TEST_OPT_KERNELS_CHECK(makespan == 7);
  MJZ_TEST_OPT_KERNELS_CHECK(starts[1] == 1);
  { // the recurrence mii : the self loop 5 / 1 -> 5 ; the chain -> 0 .
    std::vector<std::vector<uintlen_t>> self{{0}};
    auto sf = make_basic_forest<pv>(self);
    MJZ_TEST_OPT_KERNELS_CHECK(
        calculate_recurrence_mii<pv>(
            sf, [](uintlen_t) noexcept { return uintlen_t(5); },
            [](uintlen_t) noexcept { return uintlen_t(1); }) == 5);
    std::vector<std::vector<uintlen_t>> chain{{1}, {}};
    auto cf = make_basic_forest<pv>(chain);
    MJZ_TEST_OPT_KERNELS_CHECK(
        calculate_recurrence_mii<pv>(
            cf, [](uintlen_t) noexcept { return uintlen_t(9); },
            [](uintlen_t) noexcept { return uintlen_t(1); }) == 0);
  }
  { // the three node cycle 0 - 1 - 2 - 0 with a chain into it :
    // ( 3 + 5 + 7 ) / ( 1 + 2 + 2 ) = 15 / 5 -> ceil = 3 , the chain
    // into the cycle does not change the bound .
    std::vector<std::vector<uintlen_t>> rows{{1}, {2}, {0}, {0}};
    auto tf = make_basic_forest<pv>(rows);
    MJZ_TEST_OPT_KERNELS_CHECK(
        calculate_recurrence_mii<pv>(
            tf,
            [](uintlen_t e) noexcept {
              return uintlen_t(e == 0 ? 3 : e == 1 ? 5 : 7);
            },
            [](uintlen_t e) noexcept { return uintlen_t(e == 0 ? 1 : 2); }) ==
        3);
  }
  { // the zero distance sentinel : a self loop with latency 7 and
    // distance 0 is unbounded , the answer is the latency cap
    // ( max latency * node count , the value the binary search
    // converged to ) . a zero latency zero distance self loop stays
    // at 0 .
    std::vector<std::vector<uintlen_t>> rows{{0}};
    auto zf = make_basic_forest<pv>(rows);
    MJZ_TEST_OPT_KERNELS_CHECK(
        calculate_recurrence_mii<pv>(
            zf, [](uintlen_t) noexcept { return uintlen_t(7); },
            [](uintlen_t) noexcept { return uintlen_t(0); }) == 7);
    MJZ_TEST_OPT_KERNELS_CHECK(
        calculate_recurrence_mii<pv>(
            zf, [](uintlen_t) noexcept { return uintlen_t(0); },
            [](uintlen_t) noexcept { return uintlen_t(0); }) == 0);
  }
  { // the mixed case : a normal two node cycle ( ( 1 + 1 ) / ( 1 + 1 )
    // -> 1 ) under an unbounded self loop ( 3 / 0 ) — the sentinel wins
    // at the cap max latency ( 3 ) * node count ( 3 ) = 9 .
    std::vector<std::vector<uintlen_t>> rows{{1}, {0}, {2}};
    auto mf = make_basic_forest<pv>(rows);
    MJZ_TEST_OPT_KERNELS_CHECK(
        calculate_recurrence_mii<pv>(
            mf, [](uintlen_t e) noexcept { return uintlen_t(e == 2 ? 3 : 1); },
            [](uintlen_t e) noexcept { return uintlen_t(e == 2 ? 0 : 1); }) ==
        9);
  }
}

// ---- the layout family ----
static void layout_tests() {
  std::vector<std::vector<uintlen_t>> succs{{1}, {1, 2}, {}};
  auto sf = make_basic_forest<pv>(succs);
  auto freq = calculate_block_frequencies<pv>(
      std::vector<uintlen_t>{0}, 10, sf,
      [](edge_id_t<pv>) noexcept { return uintlen_t(1); }, 1000);
  MJZ_TEST_OPT_KERNELS_CHECK(freq[0] == 10 && freq[1] == 1000 &&
                             freq[2] == 1000);
  auto freq2 = calculate_block_frequencies<pv>(
      std::vector<uintlen_t>{0}, 10, sf,
      [](edge_id_t<pv>) noexcept { return uintlen_t(0); }, 1000);
  MJZ_TEST_OPT_KERNELS_CHECK(freq2[0] == 10 && freq2[1] == 0 && freq2[2] == 0);
  std::vector<std::vector<uintlen_t>> succs2{{1, 4}, {2}, {3}, {}, {3}};
  auto sf2 = make_basic_forest<pv>(succs2);
  uintlen_t w[5] = {3, 3, 3, 0, 1};
  uintlen_t bw[5] = {9, 8, 7, 6, 5};
  auto order = calculate_block_layout<pv>(
      sf2, [&](edge_id_t<pv> e) noexcept { return w[e.index]; },
      [&](uintlen_t b) noexcept { return bw[b]; });
  MJZ_TEST_OPT_KERNELS_CHECK(order.size() == 5);
  MJZ_TEST_OPT_KERNELS_CHECK(order[0] == 0 && order[1] == 1 && order[2] == 2 &&
                             order[3] == 3);
}

// ---- the live range splitting ----
static void pressure_tests() {
  std::vector<uintlen_t> begins{0, 0, 0};
  std::vector<uintlen_t> ends{10, 10, 10};
  std::vector<std::vector<uintlen_t>> uses{{0}, {2}, {0}};
  auto uf = make_basic_forest<pv>(uses);
  std::vector<std::pair<uintlen_t, uintlen_t>> splits{};
  bool fits = calculate_live_range_splits<pv>(
      10, begins, ends, uf, 2,
      [&](uintlen_t r, uintlen_t c, uintlen_t) noexcept {
        splits.push_back({r, c});
      });
  MJZ_TEST_OPT_KERNELS_CHECK(fits);
  MJZ_TEST_OPT_KERNELS_CHECK(splits.size() == 2);
  MJZ_TEST_OPT_KERNELS_CHECK(splits[0].first == 1 && splits[0].second == 0);
  MJZ_TEST_OPT_KERNELS_CHECK(splits[1].first == 0 && splits[1].second == 2);
}

// ---- the shrink wrapping ----
static void shrinkwrap_tests() {
  std::vector<std::vector<uintlen_t>> succs{{1}, {2}, {}};
  auto sf = make_basic_forest<pv>(succs);
  auto pf = sf.make_inv();
  { // the user block : save at the entry , restore past the last use .
    std::vector<uintlen_t> saves{}, restores{};
    auto [ns, nr] = calculate_shrink_wrapping<pv>(
        sf, pf, std::vector<uintlen_t>{0}, 1,
        [](uintlen_t b, uintlen_t) noexcept { return b == 1; },
        [](uintlen_t, uintlen_t) noexcept { return false; },
        [&](uintlen_t b, uintlen_t r) noexcept { saves.push_back(b * 10 + r); },
        [&](uintlen_t b, uintlen_t r, bool) noexcept {
          restores.push_back(b * 10 + r);
        });
    MJZ_TEST_OPT_KERNELS_CHECK(ns == 1 && nr == 1);
    MJZ_TEST_OPT_KERNELS_CHECK(saves[0] == 0 && restores[0] == 10);
  }
  { // the use right at the entry needs its own entry save .
    std::vector<uintlen_t> saves{}, restores{};
    auto [ns, nr] = calculate_shrink_wrapping<pv>(
        sf, pf, std::vector<uintlen_t>{0}, 1,
        [](uintlen_t b, uintlen_t) noexcept { return b == 0; },
        [](uintlen_t, uintlen_t) noexcept { return false; },
        [&](uintlen_t b, uintlen_t r) noexcept { saves.push_back(b * 10 + r); },
        [&](uintlen_t b, uintlen_t r, bool) noexcept {
          restores.push_back(b * 10 + r);
        });
    MJZ_TEST_OPT_KERNELS_CHECK(ns == 1 && nr == 1);
    MJZ_TEST_OPT_KERNELS_CHECK(saves[0] == 0 && restores[0] == 0);
  }
}

// ---- the bits engines ----
static void bits_tests() {
  using kb_t = basic_known_bits_t<pv, 64>;
  std::vector<std::vector<uintlen_t>> preds{{}, {0}, {}};
  auto pf = make_basic_forest<pv>(preds);
  auto ph =
      make_basic_forest<pv>(std::vector<std::vector<uintlen_t>>{{}, {}, {}});
  struct ev_t {
    uintlen_t read, write;
    int kind; // 0 const , 1 add , 2 print
  };
  std::vector<std::vector<ev_t>> events{
      {{uintlen_t(-1), 0, 0}}, {{0, 1, 1}}, {{1, uintlen_t(-1), 2}}};
  std::vector<kb_t> known(2);
  run_known_bits_analysis<pv>(
      pf, ph, events, 2,
      [&](uintlen_t b, uintlen_t e) noexcept { return events[b][e].read; },
      [&](uintlen_t b, uintlen_t e) noexcept { return events[b][e].write; },
      [](uintlen_t, edge_id_t<pv>) noexcept { return uintlen_t(-1); },
      [&](uintlen_t b, uintlen_t e, kb_t kb) noexcept -> kb_t {
        const ev_t &ev = events[b][e];
        if (ev.kind == 0) {
          const uint64_t value = 4;
          return kb_t{uintN_t<pv, 64>(~value), uintN_t<pv, 64>(value)};
        }
        if (ev.kind == 1) {
          const uint64_t unknown = ~(kb.zero.nth_word(0) | kb.one.nth_word(0));
          if (!unknown) {
            const uint64_t v = kb.one.nth_word(0) + 2;
            return kb_t{uintN_t<pv, 64>(~v), uintN_t<pv, 64>(v)};
          }
          return kb_t{};
        }
        return kb_t{};
      },
      [&](uintlen_t s, kb_t kb) noexcept {
        if (s < 2)
          known[s] = kb;
      });
  MJZ_TEST_OPT_KERNELS_CHECK(known[0].one.nth_word(0) == 4);
  MJZ_TEST_OPT_KERNELS_CHECK(known[0].zero.nth_word(0) == ~uint64_t(4));
  MJZ_TEST_OPT_KERNELS_CHECK(known[1].one.nth_word(0) == 6);
  MJZ_TEST_OPT_KERNELS_CHECK(known[1].zero.nth_word(0) == ~uint64_t(6));
  std::vector<uintN_t<pv, 64>> demanded(2);
  run_demanded_bits_analysis<pv>(
      pf, ph, events, 2,
      [&](uintlen_t b, uintlen_t e) noexcept { return events[b][e].read; },
      [&](uintlen_t b, uintlen_t e) noexcept { return events[b][e].write; },
      [](uintlen_t, edge_id_t<pv>) noexcept { return uintlen_t(-1); },
      [&](uintlen_t b, uintlen_t e,
          uintN_t<pv, 64> dr) noexcept -> uintN_t<pv, 64> {
        const ev_t &ev = events[b][e];
        if (ev.kind == 2)
          return uintN_t<pv, 64>(~uint64_t(0));
        return dr;
      },
      [&](uintlen_t s, uintN_t<pv, 64> dm) noexcept {
        if (s < 2)
          demanded[s] = dm;
      });
  MJZ_TEST_OPT_KERNELS_CHECK(demanded[0].nth_word(0) == ~uint64_t(0));
  MJZ_TEST_OPT_KERNELS_CHECK(demanded[1].nth_word(0) == ~uint64_t(0));
}

inline int run_opt_kernels_test_impl() {
  fails = 0;
  lcm_tests();
  constraints_tests();
  cd_tests();
  lcssa_tests();
  dependence_tests();
  schedule_tests();
  layout_tests();
  pressure_tests();
  shrinkwrap_tests();
  bits_tests();
  std::printf("opt kernels test : %s\n", fails ? "FAILED" : "PASSED");
  return fails ? 1 : 0;
}

} // namespace opt_kernels_test_detail_ns

inline int run_opt_kernels_test() {
  return opt_kernels_test_detail_ns::run_opt_kernels_test_impl();
}

} // namespace mjz::graph_ns::test_ns

#undef MJZ_TEST_OPT_KERNELS_CHECK

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face .
// the historical run_* spellings stay ( the callers keep compiling ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_opt_kernels_test(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_opt_kernels_test();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_opt_kernels_test_FILE_
