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
// the SCC order semantics probe : what the tarjan emission order actually
// guarantees , what the entry order changes , and whether the consumers
// ( resolve_parallel_copies , calculate_too_much_t , reachability_checker_t )
// are right about it .
//
// claims under test :
//  P1  the partition is invariant under the entry order ( any permutation ) .
//  P2  the row emission sequence is a REVERSE topological order of the
//      condensation , for EVERY entry order : every edge crosses backward .
//  P3  the reversed row sequence is a topological order .
//  P4  in the unique destination copy graph shape , every multi node row is
//      one simple cycle walked in discovery order ( member[i] -> member[i+1] ,
//      the last -> the first ) .
//  P5  calculate_graph_topo_scc_order gives topological rows + the same
//      partition .
//  P6  resolve_parallel_copies emits a serialization of the parallel copy
//      semantics : every read sees the original value or the saved temp ,
//      every destination ends with its pair 's original source value ,
//      regardless of the input pair order .
//  P7  reachability_checker_t::can_reach == brute condensation reachability .
//  P8  calculate_too_much_t 's immediate dominators == the multi entry
//      dominators from the condensation 's source components .
//  P9  the wave numbers : u 's scc reaching v 's ( different ) scc forces
//      | wave ( u ) | < | wave ( v ) | .

// ------------------------------------------------------------------
// converted to a header test ( mjz_lib/graph/test/ ) from
// ../scripts/scc_order_probe.cpp : the program body is verbatim ; only the
// include paths moved and the file 's main ( ) became run_scc_order_probe_impl
// ( ) inside scc_order_probe_detail_ns . running the test :
//   include this header and call mjz::graph_ns::test_ns::run_scc_order_probe( )
//   ( returns 0 on pass ) .
// originally the standalone scripts/scc_order_probe.cpp ; argv[1] =
// iters , argv[2] = seed ( positional ) + the ( iters , seed ) overload .
// ------------------------------------------------------------------

#ifndef MJZ_SRC_GRAPH_TEST_scc_order_probe_FILE_
#define MJZ_SRC_GRAPH_TEST_scc_order_probe_FILE_

#include "../algo.hpp"
#include "../reach.hpp"
#include "cmdline.hpp"
#include "ssa_pipeline.hpp"

namespace mjz::graph_ns::test_ns {
namespace scc_order_probe_detail_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static uint64_t g_checks = 0;
static uint64_t g_fails = 0;
static const char *g_what = "";
static uintlen_t g_dump_n{};
static std::vector<std::vector<uintlen_t>> g_dump_succs{};
// the dump gate is the --dump command-line flag of the runner ( the
// typed option spec below ) -- no env vars anywhere .
static bool g_dump = false;

static void check_fail() {
  g_fails++;
  std::printf("PROBE FAIL [%s] ( check %llu )\n", g_what,
              (unsigned long long)g_checks);
  if (g_dump) {
    std::printf("  n=%u\n  succs:", unsigned(g_dump_n));
    for (uintlen_t b = 0; b < g_dump_n; ++b) {
      std::printf(" %u:{", unsigned(b));
      for (uintlen_t t : g_dump_succs[b])
        std::printf("%u,", unsigned(t));
      std::printf("}");
    }
    std::printf("\n");
  }
}

#define MJZ_TEST_SCC_ORDER_CHECK(cond)                                         \
  do {                                                                         \
    g_checks++;                                                                \
    if (!(cond)) {                                                             \
      check_fail();                                                            \
    }                                                                          \
  } while (0)

// ---------- the helpers ----------

static traversal_result_t<pi_version_v>
scc_of(const traversal_result_t<pi_version_v> &forest,
       const std::vector<uintlen_t> &entry_order) {
  return calculate_strongly_connected_components_with_order<pi_version_v>(
      forest, entry_order);
}

// canonical partition : members sorted inside a row , rows sorted
static std::vector<std::vector<uintlen_t>>
canonical_partition(const traversal_result_t<pi_version_v> &sccs) {
  std::vector<std::vector<uintlen_t>> rows{};
  for (auto &&row : sccs.range()) {
    if (std::ranges::empty(row))
      continue;
    std::vector<uintlen_t> members(std::ranges::begin(row),
                                   std::ranges::end(row));
    std::ranges::sort(members);
    rows.push_back(std::move(members));
  }
  std::ranges::sort(rows);
  return rows;
}

// node -> row index
static std::vector<uintlen_t>
row_index_of(const traversal_result_t<pi_version_v> &sccs, uintlen_t n) {
  std::vector<uintlen_t> row_of(n, uintlen_t(-1));
  uintlen_t row_i = 0;
  for (auto &&row : sccs.range()) {
    for (uintlen_t node : row)
      row_of[node] = row_i;
    row_i++;
  }
  return row_of;
}

struct raw_graph_t {
  uintlen_t n{};
  std::vector<std::vector<uintlen_t>> succs{};
};

static raw_graph_t random_graph(std::mt19937_64 &rng, uintlen_t n_min,
                                uintlen_t n_max, uintlen_t max_out,
                                uintlen_t min_out) {
  raw_graph_t g{};
  std::uniform_int_distribution<uintlen_t> nn(n_min, n_max);
  g.n = nn(rng);
  g.succs.assign(g.n, {});
  std::uniform_int_distribution<uintlen_t> pick(0, g.n ? g.n - 1 : 0);
  for (uintlen_t from = 0; from < g.n; ++from) {
    std::uniform_int_distribution<uintlen_t> deg(min_out, max_out);
    const uintlen_t out = g.n ? deg(rng) : 0;
    for (uintlen_t i = 0; i < out; ++i)
      g.succs[from].push_back(pick(rng));
  }
  return g;
}

// ---------- P1 + P2 + P3 : the emission order contract ----------

static void probe_emission_order(std::mt19937_64 &rng) {
  g_what = "P1/P2/P3 partition + order";
  raw_graph_t g = random_graph(rng, 1, 40, 5, 0);
  g_dump_n = g.n;
  g_dump_succs = g.succs;
  auto forest = make_basic_forest<pi_version_v>(g.succs);

  // three different entry orders : identity , reversed , a random permutation
  std::vector<uintlen_t> ident(g.n), rev(g.n), shuf(g.n);
  for (uintlen_t i = 0; i < g.n; ++i) {
    ident[i] = i;
    rev[i] = g.n - 1 - i;
  }
  shuf = ident;
  std::ranges::shuffle(shuf, rng);

  auto scc_ident = scc_of(forest, ident);
  auto scc_rev = scc_of(forest, rev);
  auto scc_shuf = scc_of(forest, shuf);
  // the no explicit order variant must equal the identity order 's partition
  auto scc_plain =
      calculate_strongly_connected_components<pi_version_v>(forest);

  const auto part_ident = canonical_partition(scc_ident);
  g_what = "P1 partition invariance";
  MJZ_TEST_SCC_ORDER_CHECK(part_ident == canonical_partition(scc_rev));
  MJZ_TEST_SCC_ORDER_CHECK(part_ident == canonical_partition(scc_shuf));
  MJZ_TEST_SCC_ORDER_CHECK(part_ident == canonical_partition(scc_plain));
  g_what = "P1 plain-vs-ident";

  for (const auto *sccs : {&scc_ident, &scc_rev, &scc_shuf, &scc_plain}) {
    const auto row_of = row_index_of(*sccs, g.n);
    // P2 : every edge crosses backward ( equal rows stay equal )
    g_what = "P2 reverse-topological";
    for (uintlen_t u = 0; u < g.n; ++u)
      for (uintlen_t v : g.succs[u])
        MJZ_TEST_SCC_ORDER_CHECK(row_of[v] <= row_of[u]);
    // P3 : the reversed row sequence is a topological order : walk the
    // rows backward ( the last emitted row first ) and every cross row
    // edge must point at a row NOT YET walked ( later in the sequence ) .
    std::vector<uint8_t> visited(g.n, 0);
    bool topo_ok = true;
    // the row iterator is index based : rebuild the row list
    std::vector<std::vector<uintlen_t>> rows{};
    for (auto &&row : sccs->range()) {
      std::vector<uintlen_t> members(std::ranges::begin(row),
                                     std::ranges::end(row));
      rows.push_back(std::move(members));
    }
    for (uintlen_t k = rows.size(); k-- > 0;) {
      for (uintlen_t u : rows[k])
        for (uintlen_t v : g.succs[u]) {
          bool same_row = false;
          for (uintlen_t m : rows[k])
            same_row = same_row || (m == v);
          if (!same_row && visited[v])
            topo_ok = false; // v 's row walked too early : not topological
        }
      for (uintlen_t u : rows[k])
        visited[u] = 1;
    }
    g_what = "P3 reversed is topological";
    MJZ_TEST_SCC_ORDER_CHECK(topo_ok);
    g_checks++;
    // rows must be exactly the size of the partition
    g_what = "member count";
    uintlen_t members = 0;
    for (auto &&row : rows)
      members += uintlen_t(row.size());
    MJZ_TEST_SCC_ORDER_CHECK(members == g.n);
    g_checks++;
  }
}

// ---------- P4 : the copy graph row shape ----------

static void probe_copy_row_shape(std::mt19937_64 &rng) {
  g_what = "P4 copy row shape";
  raw_graph_t g = random_graph(rng, 1, 24, 4, 0);
  // the unique destination copy shape : every var reads from at most one
  // named var ( out edges of src ) but is written at most once ( in edges )
  std::vector<std::vector<uintlen_t>> copy_succs(g.n);
  std::vector<uintlen_t> dst_of(g.n, uintlen_t(-1));
  for (uintlen_t dst = 0; dst < g.n; ++dst) {
    if ((rng() & 3) == 0)
      continue; // never written
    uintlen_t src = uintlen_t(rng() % g.n);
    if (src == dst)
      continue; // identity dropped
    dst_of[dst] = src;
  }
  for (uintlen_t dst = 0; dst < g.n; ++dst)
    if (dst_of[dst] != uintlen_t(-1))
      copy_succs[dst_of[dst]].push_back(dst);
  auto forest = make_basic_forest<pi_version_v>(copy_succs);
  auto sccs = calculate_strongly_connected_components<pi_version_v>(forest);
  for (auto &&row : sccs.range()) {
    const uintlen_t k = uintlen_t(std::ranges::size(row));
    if (k < 2)
      continue;
    // the row is one simple cycle walked in discovery order :
    // member[i] 's row contains member[i+1] , the last -> the first
    for (uintlen_t i = 0; i < k; ++i) {
      const uintlen_t member = *(std::ranges::begin(row) + intlen_t(i));
      const uintlen_t next = *(std::ranges::begin(row) + intlen_t((i + 1) % k));
      bool found = false;
      for (uintlen_t v : copy_succs[member])
        found = found || (v == next);
      MJZ_TEST_SCC_ORDER_CHECK(found);
      // and the member has exactly one in scc out edge
      uintlen_t in_scc_out = 0;
      for (uintlen_t v : copy_succs[member]) {
        bool in_scc = false;
        for (uintlen_t m : row)
          in_scc = in_scc || (m == v);
        in_scc_out += in_scc;
      }
      MJZ_TEST_SCC_ORDER_CHECK(in_scc_out == 1);
    }
    g_checks++;
  }
}

// ---------- P5 : the topo kernels ----------

static void probe_topo_kernels(std::mt19937_64 &rng) {
  g_what = "P5 topo scc order";
  raw_graph_t g = random_graph(rng, 1, 32, 5, 0);
  auto forest = make_basic_forest<pi_version_v>(g.succs);
  auto sccs = calculate_strongly_connected_components<pi_version_v>(forest);
  auto topo = calculate_graph_topo_scc_order<pi_version_v>(sccs, forest);
  const auto row_of = row_index_of(topo, g.n);
  // topological : every edge crosses forward
  bool topo_ok = true;
  for (uintlen_t u = 0; u < g.n; ++u)
    for (uintlen_t v : g.succs[u])
      topo_ok = topo_ok && (row_of[v] >= row_of[u]);
  MJZ_TEST_SCC_ORDER_CHECK(topo_ok);
  g_checks++;
  // strictly forward between different rows
  for (uintlen_t u = 0; u < g.n; ++u)
    for (uintlen_t v : g.succs[u])
      if (row_of[u] != row_of[v])
        MJZ_TEST_SCC_ORDER_CHECK(row_of[v] > row_of[u]);
  // same partition
  MJZ_TEST_SCC_ORDER_CHECK(canonical_partition(topo) ==
                           canonical_partition(sccs));
  g_checks++;
  // and the plain kernel with the default order agrees partition wise with
  // the explicit identity order
  std::vector<uintlen_t> ident(g.n);
  for (uintlen_t i = 0; i < g.n; ++i)
    ident[i] = i;
  MJZ_TEST_SCC_ORDER_CHECK(canonical_partition(scc_of(forest, ident)) ==
                           canonical_partition(sccs));
  g_checks++;
}

// ---------- P6 : resolve_parallel_copies end to end ----------

static void probe_parallel_copies(std::mt19937_64 &rng) {
  g_what = "P6 parallel copy serialization";
  const uintlen_t V = 1 + uintlen_t(rng() % 24);
  // every var written at most once ( the contract ) , sources may repeat ,
  // identities ( src == dst ) and untouched vars allowed .
  std::vector<uintlen_t> src_of(V, uintlen_t(-1));
  for (uintlen_t dst = 0; dst < V; ++dst) {
    if ((rng() & 3) == 0)
      continue;
    src_of[dst] = uintlen_t(rng() % V);
  }
  std::vector<std::pair<uintlen_t, uintlen_t>> pairs{};
  for (uintlen_t dst = 0; dst < V; ++dst)
    if (src_of[dst] != uintlen_t(-1))
      pairs.emplace_back(src_of[dst], dst);
  if (pairs.empty())
    return;
  std::vector<std::pair<uintlen_t, uintlen_t>> shuffled = pairs;
  std::ranges::shuffle(shuffled, rng);

  for (const auto &prog : {pairs, shuffled}) {
    // the parallel semantics reference : dst gets the ORIGINAL src value
    std::vector<uint64_t> orig(V);
    for (uintlen_t v = 0; v < V; ++v)
      orig[v] = 0x1000 + v * 7 + (rng() & 0xff);
    // the temps live above V
    std::vector<uint64_t> mem(V);
    std::vector<uint8_t> fresh(V, 1); // var still holds its original value
    for (uintlen_t v = 0; v < V; ++v)
      mem[v] = orig[v];
    std::vector<uint64_t> temp_mem{};
    // the elision slots ( the -1 tell ) : written-then-read by design .
    std::vector<uintlen_t> elision_slots{};
    uintlen_t move_count = 0;
    resolve_parallel_copies<pi_version_v>(
        uintlen_t(prog.size()),
        [&](uintlen_t i) noexcept { return prog[i].second; },
        [&](uintlen_t i) noexcept { return prog[i].first; },
        [&](auto &&) noexcept {
          temp_mem.push_back(0);
          return uintlen_t(V + temp_mem.size() - 1);
        },
        [&](edge_id_t<pi_version_v> arc, uintlen_t) noexcept {
          const uintlen_t dst = arc.to;
          const uintlen_t src = arc.from;
          // the discipline : a var read must still be fresh , a temp read
          // must be a saved value ( anything above V ) -- the ELISION
          // SLOT is intentionally written-then-read ( the escape pair
          // as the save , the restores read it back ) .
          bool is_elision_slot = false;
          for (uintlen_t el : elision_slots)
            is_elision_slot = is_elision_slot || el == src;
          if (src < V && !is_elision_slot)
            MJZ_TEST_SCC_ORDER_CHECK(fresh[src]);
          g_checks++;
          const uint64_t value = src < V ? mem[src] : temp_mem[src - V];
          if (dst < V) {
            mem[dst] = value;
            fresh[dst] = 0;
          } else {
            temp_mem[dst - V] = value;
          }
          move_count++;
        },
        [&](auto &&cycle_locations) noexcept {
          // the -1 tell : derive the elision slot ( the escape pair 's
          // dst -- reads the head , writes outside the cycle ) . the
          // prog pair orientation : ( src , dst ) .
          std::vector<uintlen_t> members{};
          for (uintlen_t v : cycle_locations)
            members.push_back(v);
          for (const auto &pr : prog) {
            bool reads_head = pr.first == members[size_t(0)];
            bool dst_member = false;
            for (uintlen_t m : members)
              dst_member = dst_member || pr.second == m;
            if (reads_head && !dst_member)
              elision_slots.push_back(pr.second);
          }
        });
    // the final state matches the parallel semantics
    for (uintlen_t dst = 0; dst < V; ++dst) {
      if (src_of[dst] == uintlen_t(-1)) {
        MJZ_TEST_SCC_ORDER_CHECK(mem[dst] == orig[dst]);
      } else if (src_of[dst] == dst) {
        MJZ_TEST_SCC_ORDER_CHECK(mem[dst] == orig[dst]);
      } else {
        MJZ_TEST_SCC_ORDER_CHECK(mem[dst] == orig[src_of[dst]]);
      }
    }
    g_checks++;
  }
}

// ---------- P7 + P8 + P9 : too_much + the reach checker ----------

static void probe_too_much_and_reach(std::mt19937_64 &rng) {
  g_what = "P7 can_reach";
  {
    raw_graph_t g = random_graph(rng, 1, 12, 4, 0);
    // brute reachability
    std::vector<std::vector<uint8_t>> reach(g.n, std::vector<uint8_t>(g.n, 0));
    for (uintlen_t s = 0; s < g.n; ++s) {
      reach[s][s] = 1;
      std::vector<uintlen_t> stack{s};
      while (!stack.empty()) {
        const uintlen_t u = stack.back();
        stack.pop_back();
        for (uintlen_t v : g.succs[u])
          if (!reach[s][v]) {
            reach[s][v] = 1;
            stack.push_back(v);
          }
      }
    }
    reachability_checker_t<pi_version_v> checker(g.succs);
    for (uintlen_t u = 0; u < g.n; ++u)
      for (uintlen_t v = 0; v < g.n; ++v) {
        g_checks++;
        if (checker.can_reach(u, v) != bool(reach[u][v])) {
          check_fail();
          std::printf("  u=%u v=%u got=%d want=%d\n", unsigned(u), unsigned(v),
                      int(checker.can_reach(u, v)), int(reach[u][v]));
        }
      }
  }
  g_what = "P8/P9 too_much dominators + waves";
  {
    raw_graph_t g = random_graph(rng, 1, 30, 4, 0);
    auto forest = make_basic_forest<pi_version_v>(g.succs);
    auto too_much = calculate_too_much_t<pi_version_v>::make(g.succs);

    // the scc partition + node -> row map
    auto sccs = calculate_strongly_connected_components<pi_version_v>(forest);
    const auto row_of = row_index_of(sccs, g.n);
    const auto &waves = too_much.sequenced_components.first;

    // P9 : u 's row reaching v 's ( different ) row forces |wave u| < |wave v|
    for (uintlen_t s = 0; s < g.n; ++s) {
      std::vector<uint8_t> seen(g.n, 0);
      std::vector<uintlen_t> stack{};
      for (uintlen_t v : g.succs[s])
        stack.push_back(v);
      while (!stack.empty()) {
        const uintlen_t v = stack.back();
        stack.pop_back();
        if (seen[v])
          continue;
        seen[v] = 1;
        if (row_of[v] != row_of[s]) {
          g_checks++;
          const intlen_t wu = waves[s];
          const intlen_t wv = waves[v];
          const intlen_t au = wu < 0 ? -wu : wu;
          const intlen_t av = wv < 0 ? -wv : wv;
          if (!(au < av)) {
            check_fail();
            std::printf("  wave order u=%u (%d) v=%u (%d)\n", unsigned(s),
                        int(wu), unsigned(v), int(wv));
          }
        }
        for (uintlen_t t : g.succs[v])
          if (!seen[t])
            stack.push_back(t);
      }
    }

    // P8 : the dominators agree with the multi entry kernel over the
    // condensation 's source components ( the same entry set too_much
    // feeds its synthetic root ) .
    std::vector<uintlen_t> structural_roots{};
    {
      auto part = sccs.range();
      for (auto &&row : part) {
        if (std::ranges::empty(row))
          continue;
        const intlen_t wave = waves[row[0]];
        if (wave == 1 || wave == -1)
          for (uintlen_t node : row)
            structural_roots.push_back(node);
      }
    }
    auto ref_idoms = calculate_dominators_from_entries<pi_version_v>(
        structural_roots, forest);
    MJZ_TEST_SCC_ORDER_CHECK(ref_idoms.size() == g.n);
    g_checks++;
    for (uintlen_t v = 0; v < g.n; ++v) {
      g_checks++;
      if (too_much.immediate_dominators[v] != ref_idoms[v]) {
        check_fail();
        std::printf("  idom v=%u got=%u want=%u\n", unsigned(v),
                    unsigned(too_much.immediate_dominators[v]),
                    unsigned(ref_idoms[v]));
      }
    }
  }
}

inline int run_scc_order_probe_impl(int argc, char **argv) {
  g_checks = 0;
  g_fails = 0;
  g_dump = false;
  // the typed option spec ( parsed with mjz_lib/cmdline.hpp -- the
  // same constexpr machinery the fuzz driver uses ) :
  //   --iters <u64> ( default 400 ) , --seed <u64> ( default 7001 ) ,
  //   --dump ( the fail dumps , was the PROBE_DUMP env var )
  constexpr auto spec =
      ::mjz::tuple_t{::mjz::cmdline_ns::val_opt_t{"--iters", uint64_t(400)},
                     ::mjz::cmdline_ns::val_opt_t{"--seed", uint64_t(7001)},
                     ::mjz::cmdline_ns::flag_opt_t{"--dump"}};
  const auto parsed =
      ::mjz::cmdline_ns::main_args_t::from_argc_argv(argc, argv).parse(spec);
  if (!parsed) {
    std::printf(
        "scc order probe : bad command line ( token %llu : '%.*s' : %s )\n",
        (unsigned long long)parsed.bad_token_, int(parsed.bad_name_.size()),
        parsed.bad_name_.data(),
        ::mjz::cmdline_ns::errc_message(parsed.errc()).data());
    ::mjz::cmdline_ns::print_usage("scc_order_probe", spec);
    return 2;
  }
  const auto [iters, seed, dump] = parsed.values_;
  g_dump = dump;
  std::printf("scc order probe : iters %llu seed %llu\n",
              (unsigned long long)iters, (unsigned long long)seed);
  std::mt19937_64 rng(seed);
  for (uint64_t i = 0; i < iters; ++i) {
    probe_emission_order(rng);
    probe_copy_row_shape(rng);
    probe_topo_kernels(rng);
    probe_parallel_copies(rng);
    probe_too_much_and_reach(rng);
  }
  std::printf("scc order probe done : %llu checks , %llu fails\n",
              (unsigned long long)g_checks, (unsigned long long)g_fails);
  return g_fails ? 1 : 0;
}

} // namespace scc_order_probe_detail_ns

inline int run_scc_order_probe(int argc, char **argv) {
  return scc_order_probe_detail_ns::run_scc_order_probe_impl(argc, argv);
}
// the plain-call form : zero / omitted keeps the 400 / 7001 defaults .
inline int run_scc_order_probe(uint64_t iters_ = 0, uint64_t seed_ = 0,
                               bool dump_ = false) {
  std::vector<std::string> args{"scc_order_probe"};
  if (iters_) {
    args.push_back("--iters");
    args.push_back(std::to_string(iters_));
  }
  if (seed_) {
    args.push_back("--seed");
    args.push_back(std::to_string(seed_));
  }
  if (dump_)
    args.push_back("--dump");
  std::vector<char *> argv_{};
  argv_.reserve(args.size());
  for (auto &s : args)
    argv_.push_back(s.data());
  return run_scc_order_probe(int(argv_.size()), argv_.data());
}

} // namespace mjz::graph_ns::test_ns

#undef MJZ_TEST_SCC_ORDER_CHECK

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face .
// the historical run_* spellings stay ( the callers keep compiling ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_scc_order_probe(int argc, char **argv) {
  return run_scc_order_probe(argc, argv);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_scc_order_probe_FILE_
