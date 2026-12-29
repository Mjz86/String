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
//
// the lib wide component gate ( test_lib_components below ) extends the
// charter from the graph family to EVERY component of mjz_lib : the tuple
// family , the scalar family ( uintN , uintdyn , the decimal conversions ,
// the float parser ) , the container family ( the unordered vector , the
// index ring ) , the string family ( the string , the view , the hash ,
// the in place string , the formatting ) , the allocs family , the threads
// family and the misc family ( the optional ref , the bit rotate , the
// cache lines , the command line , the coroutine frames , the static
// ranges ) . templates that are never instantiated are never checked — the
// aggregate header plus this gate makes the compiler check them all .
// ------------------------------------------------------------------

#ifndef MJZ_SRC_GRAPH_TEST_instantiate_check_FILE_
#define MJZ_SRC_GRAPH_TEST_instantiate_check_FILE_

#include "../../alllib.hpp"
// the command line header rides outside the aggregate ( the fuzz harness
// includes it the same way ) .
#include "cmdline.hpp"

namespace mjz::graph_ns::test_ns {
namespace instantiate_check_detail_ns {

using namespace mjz;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns;
using namespace mjz::bstr_ns;
using namespace mjz::bstr_ns::litteral_ns;
using namespace mjz::bstr_ns::format_ns;
using namespace mjz::bstr_ns::format_ns::fmt_litteral_ns;
using namespace mjz::allocs_ns;
using namespace mjz::threads_ns;
using namespace mjz::ccoro_ns;

using forest_t = basic_forest_t<version_t{}, std::vector<uintlen_t>>;

static uintlen_t sink{};

// the optimization kernel family ( defined below main ) .
static void test_opt_kernels(const forest_t &f) noexcept;

// the lib wide component family ( defined below main ) .
static void test_lib_components() noexcept;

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
  auto ecls = [](edge_id_t<version_t{}>) noexcept { return uintlen_t{}; };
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
static void test_rw_blocks() noexcept {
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
  auto cnt = for_each_phi_block_of_var<>(df, wb,
                                         make_edgeless_view_of<version_t{}>(wb),
                                         [](auto &&...) noexcept {});
  sink += cnt;
  auto res = calculate_blocks_of_phis<>(df, wb,
                                        make_edgeless_view_of<version_t{}>(wb));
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

// 12 . the minimum path cover of a DAG ( the flat CSR decomposition ) : the
// compile gate + a small golden -- the cover 's own checks are tie-break
// free ( they hold for ANY maximum matching the kernel picks ) . the gate
// must not disturb the suite 's sink parity ( the component_sink
// precedent ) -- the asserts face carries the failures .
static void test_path_cover() noexcept {
  // the empty face : no nodes , no paths , the CSR stays empty
  {
    const forest_t empty_f{};
    const auto empty_cover =
        calculate_minimum_path_cover_dag<version_t{}>(empty_f);
    asserts(asserts.assume_rn, empty_cover.paths.node_count() == uintlen_t(0));
    asserts(asserts.assume_rn, empty_cover.paths.edge_count() == uintlen_t(0));
  }
  // 0 -> { 1 , 3 } , 1 -> 2 : the minimum cover is 2 paths
  // ( n - maximum bipartite matching = 4 - 2 )
  {
    const auto f = make_basic_forest<version_t{}>(
        std::vector<std::vector<uintlen_t>>{{1, 3}, {2}, {}, {}});
    const auto cover = calculate_minimum_path_cover_dag<version_t{}>(f);
    asserts(asserts.assume_rn, cover.paths.node_count() == uintlen_t(2));
    asserts(asserts.assume_rn,
            cover.paths.edge_count() == uintlen_t(4)); // vertex-disjoint
    std::vector<uintlen_t> seen(4, 0);
    for (auto &&path : cover.paths.range())
      for (uintlen_t u : path) {
        asserts(asserts.assume_rn, u < uintlen_t(4));
        ++seen[u];
      }
    for (uintlen_t u = 0; u < uintlen_t(4); ++u)
      asserts(asserts.assume_rn, seen[u] == 1u); // every node exactly once
    // every row is a real chain : succ_of carries it one for one
    for (auto &&path : cover.paths.range())
      for (uintlen_t k = 1; k < uintlen_t(std::ranges::size(path)); ++k)
        asserts(asserts.assume_rn,
                cover.succ_of[uintlen_t(path[intlen_t(k - 1)])] ==
                    uintlen_t(path[intlen_t(k)]));
  }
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
        f, preds, bij, phis, [](auto &&...) noexcept { return uintlen_t{}; },
        [](uintlen_t s) noexcept { return s; }, [](auto &&...) noexcept {},
        [](auto &&...) noexcept {},
        [](auto &&...) noexcept { return uintlen_t{}; },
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
  test_rw_blocks();
  test_phi_blocks(f);
  test_uninit(f);
  test_linear_scan();
  test_path_cover();
  test_opt_kernels(f);
  test_lib_components();
  return int(sink) & 1;
}

// the lib wide component gate : every component of mjz_lib instantiated ,
// not just the graph family ( templates that are never instantiated are
// never checked ) . the compile check , not the semantics — the semantics
// live in the dedicated tests and the fuzzers .
static void test_lib_components() noexcept {
  // the component gate keeps its own accumulator : the suite 's pass
  // contract rides the parity of the ORIGINAL sink ( int ( sink ) & 1 ) ,
  // so this gate must not disturb it .
  uintlen_t component_sink{};
  // ---- the tuple family : tuple_t , pair_t , the aggregate tuple face ----
  {
    const tuple_t<uintlen_t, uintlen_t, double> t{uintlen_t(1), uintlen_t(2),
                                                  3.0};
    const auto [a, b, c] = t;
    component_sink += uintlen_t(a) + uintlen_t(b) + uintlen_t(c);
    const pair_t<uintlen_t, double> p{7, 2.0};
    const auto [x, y] = p;
    component_sink += x + uintlen_t(y);
    component_sink += uintlen_t(tuple_size_v<pair_t<uintlen_t, double>>);
    component_sink += uintlen_t(tuple_element_t<1, tuple_t<int, uintlen_t>>{});
    component_sink += uintlen_t(get<0>(p));
  }
  // ---- the scalar family : uintN ( the fixed widths 64 , 128 , 256 plus
  // the 192 word intermediate the div magic produces ) , the decimal
  // conversions ( mjz_uintconv through the ascii face ) , the division
  // magic ( the named structs , the tuple orderings , the structured
  // bindings , the member helpers ) ----
  {
    char dec[48]{};
    using u256_t = uintN_t<version_t{}, 256>;
    u256_t v{};
    v.nth_word(0) = 0x1234;
    v.nth_word(1) = 0x5678;
    const u256_t w = v + v;
    const u256_t m = v * v;
    const u256_t d = v / (v + u256_t{});
    const u256_t r = v % (v + u256_t{});
    component_sink +=
        w.nth_word(0) + m.nth_word(1) + d.nth_word(0) + r.nth_word(0);
    const uintN_t<version_t{}, 64> u64{};
    const uintN_t<version_t{}, 128> u128{};
    component_sink += uintlen_t(u64 == u64) + uintlen_t(u64 < u64) +
                      uintlen_t(u64 >= u64) + uintlen_t(u128 != u128);
    component_sink += u64.to_ascii(dec, sizeof(dec));
    u256_t back{};
    back.nth_word(0) = 1;
    component_sink += back.to_ascii(dec, sizeof(dec));
    const auto magic =
        make_division_magic<version_t{}, 64>(~uint64_t(0), uint64_t(10));
    const auto [M, maxd, dv, sh, pw, ss] = magic;
    const auto qr = magic.quotient_and_remainder_of(uint64_t(42));
    component_sink += uintlen_t(qr.first) + uintlen_t(qr.second) +
                      uintlen_t(M) + uintlen_t(maxd) + uintlen_t(dv) +
                      uintlen_t(sh) + uintlen_t(pw) + uintlen_t(ss);
    const auto [fbc, pw2, ss2, qb2] =
        get_devision_by_mul_rs_shift_and_bit_count<version_t{}, 64>(
            ~uint64_t(0), uint64_t(10));
    component_sink += fbc + pw2 + ss2 + qb2;
    const auto [M2, sh2, pw3, ss3, maxd2] =
        get_devide_inverse_and_shift<version_t{}, 64>(~uint64_t(0),
                                                      uint64_t(10));
    component_sink += M2.nth_word(0) + sh2 + pw3 + ss3 + maxd2.nth_word(0);
  }
  // ---- the scalar family : uintdyn ( the dynamic width span view ) ----
  {
    uint64_t va[2] = {11, 0}, vb[2] = {3, 0};
    uint_dyn_t<version_t{}, false> u(std::span<uint64_t>(va, 2));
    const uint_dyn_t<version_t{}, true> v(std::span<const uint64_t>(vb, 2));
    u += v;
    u *= uint64_t(3);
    u <<= 2;
    u >>= 1;
    uint64_t dq[2] = {}, dmn[2] = {17, 0}, drv[2] = {5, 0};
    uint_dyn_t<version_t{}, false> dvq(std::span<uint64_t>(dq, 2));
    uint_dyn_t<version_t{}, false> dvm(std::span<uint64_t>(dmn, 2));
    uint_dyn_t<version_t{}, false> dvr(std::span<uint64_t>(drv, 2));
    std::ignore = uint_dyn_t<version_t{}, false>::operator_modulo_and_devide(
        dvq, dvm, dvr);
    component_sink += u.nth_word(0) + dq[0] + dmn[0];
  }
  // ---- the scalar family : the float parser ( maths ) ----
  {
    const auto f =
        big_float_t<version_t{}>::float_from_big(uintN_t<version_t{}, 64>{});
    (void)f;
  }
  // ---- the container family : the unordered vector , the index ring ----
  {
    struct hash_fn_t {
      MJZ_CX_FN uintlen_t operator()(const uint64_t &key,
                                     uintlen_t) const noexcept {
        return uintlen_t(key);
      }
    };
    unordered_vector_t<version_t{}, uint64_t, uint64_t, hash_fn_t> table{};
    component_sink += table.insert(uint64_t(1), uint64_t(2));
    component_sink += table.find(uint64_t(1)).value_or(0);
    table.erase(uint64_t(1));
    basic_index_ring_t<version_t{}> ring{};
    ring.capacity = 4;
    ring.normalize();
    component_sink += ring.enqueue();
    component_sink += ring.front();
    component_sink += ring.dequeue();
    component_sink += ring.size() + ring.index(0) + uintlen_t(ring.is_empty()) +
                      uintlen_t(ring.is_full()) + uintlen_t(ring.in_range(0));
  }
  // ---- the string family : the string , the view , the hash , the
  // formatting ( the heavy benchmark face lives in main.cpp ) ----
  {
    using str_t = basic_str_t<version_t{}>;
    str_t s = "component gate"_str;
    str_t sub = s.make_substring(0, 4);
    s.remove_prefix(1);
    component_sink += s.find("o"_str, 0);
    component_sink += "42"_str.to_integral<uintlen_t>().value_or(0);
    (void)sub;
    const basic_string_view_t<version_t{}> view{};
    component_sink += view.size();
    const hash_bytes_t<version_t{}> hashed{"abcd", 4};
    component_sink += uintlen_t(hashed);
    implace_str_t<version_t{}> out{};
    format_to(out, "{}:{}"_fmt, uintlen_t(1), uintlen_t(2));
    (void)out;
  }
  // ---- the allocs family : the null allocator , the pmr adaptor , the
  // heavy allocator stacks ( the bump / pool / blocks / page bodies ) .
  // the constructed pair is side effect free ; the heavy four compile
  // their bodies through never taken branches ( constructing them walks
  // the vtable self mutation dance — the compile check is the point ,
  // the runtime exercise belongs to the dedicated alloc tests ) ----
  {
    null_alloc_t<version_t{}> na{};
    alloc_base_ref_t<version_t{}> ref = na();
#if MJZ_WITH_iostream
    // the pmr face only exists in iostream builds ( the adaptor header is
    // compiled out otherwise ) .
    pmr_adaptor_t<version_t{}> adaptor{ref};
    std::ignore = adaptor.is_equal(adaptor);
#endif
    (void)ref;
  }
  {
    using info_t = alloc_info_t<version_t{}>;
    using block_t = block_info_t<version_t{}>;
    // the fake objects live in aligned byte storage : never constructed ,
    // never executed ( the branch is never taken ) — the point is only
    // to odr-use ( instantiate ) the member bodies . plain nullptr deref
    // bindings trip -Wnull-dereference , the storage keeps the reference
    // opaque to the analyzer .
    if (false) {
      // the bump stack allocator :
      using bump_init_t = stack_alloc_t<version_t{}, false>;
      using bump_obj_t = typename bump_init_t::obj_t;
      alignas(bump_obj_t) std::byte bump_storage_[sizeof(bump_obj_t)]{};
      bump_obj_t &obj = reinterpret_cast<bump_obj_t &>(bump_storage_);
      std::ignore = obj.is_owner(block_t{}, info_t{});
      std::ignore = obj.deallocate(block_t{}, info_t{});
      std::ignore = obj.allocate(uintlen_t(8), info_t{});
      // the pool allocator :
      using pool_init_t = pool_alloc_info_t<version_t{}, 3, false>;
      using pool_obj_t = typename pool_init_t::obj_t;
      alignas(pool_obj_t) std::byte pool_storage_[sizeof(pool_obj_t)]{};
      pool_obj_t &pool = reinterpret_cast<pool_obj_t &>(pool_storage_);
      std::ignore = pool.is_owner(block_t{}, info_t{});
      std::ignore = pool.deallocate(block_t{}, info_t{});
      std::ignore = pool.allocate(uintlen_t(8), info_t{});
      // the blocks ( bucket ) allocator :
      using bucket_init_t = bucket_alloc_info_t<version_t{}, false>;
      using bucket_obj_t = typename bucket_init_t::obj_t;
      alignas(bucket_obj_t) std::byte bucket_storage_[sizeof(bucket_obj_t)]{};
      bucket_obj_t &bucket = reinterpret_cast<bucket_obj_t &>(bucket_storage_);
      std::ignore = bucket.is_owner(block_t{}, info_t{});
      std::ignore = bucket.deallocate(block_t{}, info_t{});
      std::ignore = bucket.allocate(uintlen_t(8), info_t{});
      // the page allocator :
      using page_obj_t =
          typename allocs_ns::page_alloc_ns::page_alloc_t<version_t{}>::obj_t;
      alignas(page_obj_t) std::byte page_storage_[sizeof(page_obj_t)]{};
      page_obj_t &page = reinterpret_cast<page_obj_t &>(page_storage_);
      std::ignore = page.is_owner(block_t{}, info_t{});
      std::ignore = page.deallocate(block_t{}, info_t{});
      std::ignore = page.allocate(uintlen_t(8), info_t{});
    }
  }
  // ---- the threads family : the bit mutex , the big mutex , the atomic
  // ref , the lock guard ----
  {
    bit_mutex_t<> bm{};
    {
      const lock_guard_t<bit_mutex_t<>> guard{bm};
      (void)guard;
    }
    bm.lock();
    bm.unlock();
    std::ignore = bm.try_lock();
    bm.unlock(); // try_lock acquired it : hand it back before the scope ends
    big_mutex_t<> big{};
    big.lock();
    big.unlock();
    std::ignore = big.try_lock();
    big.unlock();
    int atomic_target = 0;
    atomic_ref_t<int> ar{atomic_target};
    ar.store(1);
    component_sink += uintlen_t(ar.load());
  }
  // ---- the misc family ----
  {
    // the optional ref :
    int boxed = 5;
    const optional_ref_t<int> oref{&boxed};
    component_sink += uintlen_t(*oref + oref.value() + oref.has_value());
    // the bit rotate :
    component_sink += uintlen_t(bit_rotate_t{3}.rotate_left(uint8_t(0xF0), 4));
    uint64_t rotated = uint64_t(1);
    rotated <<= bit_rotate_t{7};
    component_sink += rotated;
    // the cache lines :
    const mjz_sharable_cache_line_t shared_line{};
    const mjz_unique_cache_line_t unique_line{};
    component_sink += uintlen_t(sizeof(shared_line) + sizeof(unique_line));
    // the command line :
    const char *argv_gate[] = {"gate", "--flag", "value"};
    const auto args = cmdline_ns::main_args_t::from_argc_argv(
        3, const_cast<char *const *>(argv_gate));
    component_sink += uintlen_t(args.tokens_.count_);
    // the coroutine frames ( the noop path is safe by construction ) :
    auto handle = base_coroutine_frame_t::noop();
    std::ignore = handle.resume();
    std::ignore = handle.destroy();
    std::ignore = handle.request_cancel();
    // the static ranges :
    const auto &static_range = make_static_range(
        []() noexcept { return std::views::iota(uintlen_t{}, uintlen_t(4)); });
    for (uintlen_t value : static_range)
      component_sink += value;
  }
  std::ignore = component_sink;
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
            f, [](uintlen_t) noexcept { return int64_t(0); });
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
    sink += uintlen_t(calculate_dependence_distribution<version_t{}>(f).size());
  }
  // the scheduler + the recurrence mii .
  {
    auto [order, starts, makespan] =
        calculate_critical_path_list_schedule<version_t{}>(
            f, [](uintlen_t) noexcept { return uintlen_t(1); }, 1,
            [](uintlen_t, uintlen_t) noexcept { return uintlen_t(0); },
            [](uintlen_t) noexcept { return uintlen_t(1); },
            [](uintlen_t, uintlen_t) noexcept {}, [](uintlen_t) noexcept {});
    sink += uintlen_t(order.size()) + uintlen_t(starts.size()) + makespan;
    sink += calculate_recurrence_mii<version_t{}>(
        f, [](uintlen_t) noexcept { return uintlen_t(1); },
        [](uintlen_t) noexcept { return uintlen_t(1); });
  }
  // the layout family .
  {
    auto freq = calculate_block_frequencies<version_t{}>(
        entries, 1, f,
        [](edge_id_t<version_t{}>) noexcept { return uintlen_t(1); },
        uintlen_t(-1) / 8);
    sink += uintlen_t(freq.size());
    auto order = calculate_block_layout<version_t{}>(
        f, [](edge_id_t<version_t{}>) noexcept { return uintlen_t(0); },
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
    // the split kernel 's uses forest owns one row per live range ( the
    // graph 's inverse forest is not a uses forest ) : one range
    // [ 0 , 4 ) whose single use sits at point 1 .
    const auto uses_f = make_basic_forest<version_t{}>(
        std::vector<std::vector<uintlen_t>>{{1}});
    sink += uintlen_t(calculate_live_range_splits<version_t{}>(
        4, begins, ends, uses_f, 1,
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
        [](uintlen_t, edge_id_t<version_t{}>) noexcept {
          return uintlen_t(-1);
        },
        [](uintlen_t, uintlen_t, basic_known_bits_t<version_t{}, 64>) noexcept {
          return basic_known_bits_t<version_t{}, 64>{};
        },
        [](uintlen_t, basic_known_bits_t<version_t{}, 64>) noexcept {});
    run_demanded_bits_analysis<version_t{}>(
        preds, f, empty_events, 0,
        [](uintlen_t, uintlen_t) noexcept { return uintlen_t(-1); },
        [](uintlen_t, uintlen_t) noexcept { return uintlen_t(-1); },
        [](uintlen_t, edge_id_t<version_t{}>) noexcept {
          return uintlen_t(-1);
        },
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

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face .
// the historical run_* spellings stay ( the callers keep compiling ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_instantiate_check(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_instantiate_check();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_instantiate_check_FILE_
