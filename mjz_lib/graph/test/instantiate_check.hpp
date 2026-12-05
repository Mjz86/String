// scratch compile-check of the NEW APIs added in origin/fix commits
// c68574e ("fix") and 76cc06a ("Update uintN.hpp").  instantiates every
// new template so the compiler checks the bodies (templates that are
// never instantiated are never checked).
// mjz_uintconv.hpp is pulled by the graph include chain itself ; with the
// inline-namespace fix the order works without pre-includes .

// ------------------------------------------------------------------
// converted to a header test ( mjz_lib/graph/test/ ) from
// tests/instantiate_check.cpp : the program body is verbatim ; only the include
// paths moved and the file 's main ( ) became run_instantiate_check_impl ( )
// inside instantiate_check_detail_ns . running the test :
//   include this header and call mjz::graph_ns::test_ns::run_instantiate_check(
//   )  ( returns 0 on pass ) .
// the former -fsyntax-only instantiate gate : calling the func
// forces every template instantiation ( the original main
// already returned " int ( sink ) & 1 " ) .
// ------------------------------------------------------------------

#ifndef MJZ_SRC_GRAPH_TEST_instantiate_check_FILE_
#define MJZ_SRC_GRAPH_TEST_instantiate_check_FILE_

#include "../alllib.hpp"

namespace mjz::graph_ns::test_ns {
namespace instantiate_check_detail_ns {

using namespace mjz;
using namespace mjz::graph_ns;

using forest_t = basic_forest_t<version_t{}, std::vector<uintlen_t>>;

static uintlen_t sink{};

// the optimization kernel family ( defined below main ) .
static void test_opt_kernels(const forest_t &f) noexcept;

// 1 . compress_nodes -> transform_remap (saw "push_nack" typo?)
static void test_compress(const forest_t &f) noexcept {
  auto keep = [](uintlen_t) noexcept { return true; };
  auto emap = [](auto &&...) noexcept {};
  auto [g, new_to_old] = f.compress_nodes(keep, emap);
  (void)new_to_old;
  sink += g.edge_count();
}

// 2 . filter_edges (saw undeclared "from"?)
static void test_filter(const forest_t &f) noexcept {
  auto keep = [](auto &&...) noexcept { return true; };
  auto g = f.filter_edges(keep);
  sink += g.edge_count();
}

// 3 . multi-entry dominators (saw undeclared "R2" and "node_count"?)
static void test_multi_entry_dom(const forest_t &f) noexcept {
  std::span<const uintlen_t> entries{};
  auto d = calculate_dominators_from_entries(entries, f);
  sink += d.size();
}

// 4 . post-dominators from exits
static void test_post_dom(const forest_t &f) noexcept {
  std::span<const uintlen_t> exits{};
  auto d = calculate_post_dominators_from_exits(exits, f);
  sink += d.size();
}

// 5 . unreachable blocks
static void test_unreachable(const forest_t &f) noexcept {
  std::span<const uintlen_t> entries{};
  auto u = for_each_unreachable_block(f, entries, [](auto &&...) noexcept {});
  sink += u;
}

// 6 . edge-class grouped forest (user's own version)
static void test_edge_class(const forest_t &f) noexcept {
  auto ecls = [](uintlen_t, uintlen_t, uintlen_t) noexcept {
    return uintlen_t{};
  };
  auto g = make_edge_class_grouped_forest<version_t{}>(f, ecls, 1);
  if (f.edge_count()) {
    sink += g.slot_in_class(0, 0);
    sink += g.class_of_slot(0);
    sink += g.old_edge_to_new[0];
  }
}

// 7 . trivial phi pick
static void test_trivial_phi() noexcept {
  std::span<const uintlen_t> args{};
  sink += calculate_trivial_phi_picked<version_t{}>(args);
}

// 8 . read / write / noop / read-write blocks of var
static void test_rw_blocks(const forest_t &f) noexcept {
  std::vector<std::vector<std::tuple<uintlen_t, uintlen_t, bool, bool>>>
      events{};
  auto r = calculate_read_blocks_of_var<version_t{}>(0, events);
  auto w = calculate_write_blocks_of_var<version_t{}>(0, events);
  auto n = calculate_noop_blocks_of_var<version_t{}>(0, events);
  auto rw = calculate_read_and_write_blocks_of_var<version_t{}>(0, events);
  sink += r.edge_count() + w.edge_count() + n.edge_count() + rw.edge_count();
}

// 9 . for_each_phi_block_of_var (user kept calculate_blocks_of_phis too)
static void test_phi_blocks(const forest_t &df) noexcept {
  forest_t wb{};
  auto cnt = for_each_phi_block_of_var<>(df, wb, [](auto &&...) noexcept {});
  sink += cnt;
  auto res = calculate_blocks_of_phis<>(df, wb);
  sink += res.edge_count();
}

// 10 . uninitialized read detection through the new rename_ssa
static void test_uninit(const forest_t &f) noexcept {
  forest_t dom{}, preds{}, phis{};
  std::vector<uintlen_t> bij{}, scratch{};
  std::span<const uintlen_t> idoms{};
  std::vector<std::vector<std::tuple<uintlen_t, uintlen_t, bool, bool>>>
      events{};
  auto cnt = for_each_maybe_uninitialized_read<>(
      scratch, 0, 0, 0, idoms, dom, f, preds, bij, phis, events,
      [](auto &&...) noexcept {}, [](auto &&...) noexcept {},
      [](auto &&...) noexcept {});
  sink += cnt;
}

// 11 . linear scan locations via timeline coloring
static void test_linear_scan() noexcept {
  std::vector<std::tuple<uintlen_t, uintlen_t, uintlen_t>> live_ranges{};
  auto [regs, spills] = assign_locations_linear_scan<version_t{}>(
      live_ranges, 8, [](auto &&...) noexcept {});
  sink += regs + spills;
}

inline int run_instantiate_check_impl() {
  forest_t f{};
  {
    // the alllib hooks must pull the ssa files in
    std::vector<uintlen_t> scratch{};
    forest_t preds{}, phis{};
    std::vector<uintlen_t> bij{};
    std::vector<std::vector<std::tuple<uintlen_t, uintlen_t, bool, bool>>>
        events{};
    auto [copies, temps] = destroy_ssa<version_t{}>(
        f, preds, bij, phis, 0, [](auto &&...) noexcept { return uintlen_t{}; },
        [](uintlen_t s) noexcept { return s; }, [](auto &&...) noexcept {},
        [](auto &&...) noexcept {}, [](auto &&...) noexcept {},
        [](auto &&...) noexcept {});
    sink += copies + temps;
    auto kept = eliminate_unreachable_blocks<version_t{}>(
        f, std::span<const uintlen_t>{}, [](auto &&...) noexcept {});
    sink += kept.first.edge_count();
  }
  test_compress(f);
  test_filter(f);
  test_multi_entry_dom(f);
  test_post_dom(f);
  test_unreachable(f);
  test_edge_class(f);
  test_trivial_phi();
  test_rw_blocks(f);
  test_phi_blocks(f);
  test_uninit(f);
  test_linear_scan();
  test_opt_kernels(f);
  return int(sink) & 1;
}

// the optimization kernel family : every template instantiated through the
// aggregate header with dummy callbacks ( the compile check , not the
// semantics — the semantics live in the fuzzer ) .
static void test_opt_kernels(const forest_t &f) noexcept {
  std::span<const uintlen_t> entries{};
  const auto preds = f.make_inv();
  // the lazy code motion .
  sink += uintlen_t(calculate_lazy_code_motion<version_t{}>(
                        f, preds, entries, 4,
                        [](uintlen_t, uintlen_t) noexcept { return true; },
                        [](uintlen_t, uintlen_t) noexcept { return false; },
                        [](uintlen_t, uintlen_t) noexcept {},
                        [](uintlen_t, uintlen_t) noexcept {})
                        .first);
  // the difference constraints .
  {
    auto [bounds, witness] =
        calculate_difference_constraint_bounds<version_t{}, int64_t>(
            f.node_count(), f, [](uintlen_t) noexcept { return int64_t(0); });
    sink += uintlen_t(bounds.size()) + uintlen_t(witness.size());
  }
  // the control dependence + the adce flood .
  {
    auto pdoms = calculate_post_dominators_from_exits<version_t{}>(entries, f);
    pdoms.resize(f.node_count());
    auto cdf = make_control_dependence_forest<version_t{}>(pdoms, f);
    sink += cdf.edge_count();
    sink += uintlen_t(calculate_live_control_dependences<version_t{}>(
                          cdf, [](uintlen_t) noexcept { return false; })
                          .size());
  }
  // the loop exit phi layer .
  {
    auto idoms = calculate_dominators_from_entries<version_t{}>(entries, f);
    if (f.node_count())
      idoms.resize(f.node_count());
    auto df = calculate_dominance_frontiers_given_dominators<version_t{}>(
        idoms, preds);
    sink += uintlen_t(calculate_loop_exit_phi_blocks<version_t{}>(
                          df, preds, [](uintlen_t) noexcept { return false; })
                          .size());
  }
  // the gcd test + the loop distribution .
  {
    uint64_t a[]{1}, b[]{3};
    sink += uintlen_t(gcd_dependence_impossible<version_t{}>(a, b, 2));
    sink += uintlen_t(
        calculate_dependence_distribution<version_t{}>(f.node_count(), f)
            .size());
  }
  // the scheduler + the recurrence mii .
  {
    auto [order, starts, makespan] =
        calculate_critical_path_list_schedule<version_t{}>(
            f.node_count(), f, [](uintlen_t) noexcept { return uintlen_t(1); },
            1, [](uintlen_t, uintlen_t) noexcept { return uintlen_t(0); },
            [](uintlen_t) noexcept { return uintlen_t(1); },
            [](uintlen_t, uintlen_t) noexcept {}, [](uintlen_t) noexcept {});
    sink += uintlen_t(order.size()) + uintlen_t(starts.size()) + makespan;
    sink += calculate_recurrence_mii<version_t{}>(
        f.node_count(), f, [](uintlen_t) noexcept { return uintlen_t(1); },
        [](uintlen_t) noexcept { return uintlen_t(1); });
  }
  // the layout family .
  {
    auto freq = calculate_block_frequencies<version_t{}>(
        f.node_count(), entries, 1, f,
        [](uintlen_t) noexcept { return uintlen_t(1); }, uintlen_t(-1) / 8);
    sink += uintlen_t(freq.size());
    auto order = calculate_block_layout<version_t{}>(
        f, [](uintlen_t) noexcept { return uintlen_t(0); },
        [](uintlen_t) noexcept { return uintlen_t(0); });
    sink += uintlen_t(order.size());
  }
  // the pressure family .
  {
    const std::vector<uintlen_t> begins{0};
    const std::vector<uintlen_t> ends{4};
    std::vector<uintlen_t> profile =
        calculate_pressure_profile<version_t{}>(4, 1, begins, ends);
    sink += uintlen_t(profile.size());
    sink += uintlen_t(calculate_live_range_splits<version_t{}>(
        4, 1, begins, ends, preds, 1,
        [](uintlen_t, uintlen_t, uintlen_t) noexcept {}));
  }
  // the shrink wrapping .
  sink += calculate_shrink_wrapping<version_t{}>(
              f, preds, entries, 4,
              [](uintlen_t, uintlen_t) noexcept { return false; },
              [](uintlen_t, uintlen_t) noexcept { return false; },
              [](uintlen_t, uintlen_t) noexcept {},
              [](uintlen_t, uintlen_t, bool) noexcept {})
              .first;
  // the bits engines .
  {
    std::vector<std::vector<uintlen_t>> empty_events(size_t(f.node_count()));
    run_known_bits_analysis<version_t{}>(
        preds, f, empty_events, 0,
        [](uintlen_t, uintlen_t) noexcept { return uintlen_t(-1); },
        [](uintlen_t, uintlen_t) noexcept { return uintlen_t(-1); },
        [](uintlen_t, uintlen_t) noexcept { return uintlen_t(-1); },
        [](uintlen_t, uintlen_t, basic_known_bits_t<version_t{}, 64>) noexcept {
          return basic_known_bits_t<version_t{}, 64>{};
        },
        [](uintlen_t, basic_known_bits_t<version_t{}, 64>) noexcept {});
    run_demanded_bits_analysis<version_t{}>(
        preds, f, empty_events, 0,
        [](uintlen_t, uintlen_t) noexcept { return uintlen_t(-1); },
        [](uintlen_t, uintlen_t) noexcept { return uintlen_t(-1); },
        [](uintlen_t, uintlen_t) noexcept { return uintlen_t(-1); },
        [](uintlen_t, uintlen_t, uintN_t<version_t{}, 64>) noexcept {
          return uintN_t<version_t{}, 64>{};
        },
        [](uintlen_t, uintN_t<version_t{}, 64>) noexcept {});
  }
}

} // namespace instantiate_check_detail_ns

inline int run_instantiate_check() {
  return instantiate_check_detail_ns::run_instantiate_check_impl();
}

} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_instantiate_check_FILE_
