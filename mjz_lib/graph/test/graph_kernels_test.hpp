// MIT License ( same as the repo , see mjz_lib/... )
// the unit tests for the graph kernel families that had no direct
// coverage :
//   search ( the breadth first levels + parent / no parent walks , the
//   depth first intervals with the edge classification , the unreachable
//   walk , the irreducible - region family ) ,
//   dom ( the single - exit post dominators , the multi - entry
//   dominators , the unreachable -1 convention ) ,
//   idf ( the post dominance frontier kernel + the iterated dominance
//   frontiers closure , against brute definition oracles ) ,
//   loop ( the natural loops + the loop nesting layer ) ,
//   color ( the timeline ( interval ) coloring , the greedy by order
//   coloring , the chordal coloring ) ,
//   optimize ( the maximum cardinality search ordering , the bucket
//   ordering , the degree ordering , the transformer ordering ) ,
//   constraints ( the checked bounds + the cycle witness ) ,
//   sequence ( the topological waves , the node -> scc map ) ,
//   ssa ( the read / write / noop / read - and - write / read - xor -
//   write / pred block calculators of a var ) ,
//   dsu ( find / unite / cache vs brute classes ) ,
//   dijkstra ( the shortest positive paths vs a brute bellman ford ) and
//   bijective ( the reorder transforms and the inverse permutation ) .
//
// the oracles are brute force by definition ( the remove - a - node
// dominator definition , the frontier definition , the fixpoint closure ,
// the manual walks on hand - built graphs ) , so the kernels are pinned
// to their contracts , not to their own implementations .

#ifndef MJZ_SRC_GRAPH_TEST_graph_kernels_test_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_kernels_test_FILE_

#include "../../alllib_import.hpp"
#include "../alllib.hpp"
#include "analysis_pipeline.hpp"

namespace mjz::graph_ns::test_ns {
namespace graph_kernels_test_detail_ns {

using namespace mjz;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns;
inline static constexpr version_t pv{};

static int fails = 0;
#define MJZ_TEST_KERNELS_CHECK(cond)                                           \
  do {                                                                         \
    if (!(cond)) {                                                             \
      std::printf("FAIL %s : %d\n", #cond, __LINE__);                          \
      fails++;                                                                 \
    }                                                                          \
  } while (0)

// ---------- the brute oracles ----------
static std::vector<std::set<uintlen_t>>
brute_reach_sets(const std::vector<std::vector<uintlen_t>> &rows) {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<std::set<uintlen_t>> reach(n);
  for (uintlen_t s = 0; s < n; s++) {
    std::vector<uintlen_t> stack{s};
    std::vector<uint8_t> seen(n, 0);
    seen[s] = 1;
    while (!stack.empty()) {
      const uintlen_t u = stack.back();
      stack.pop_back();
      for (uintlen_t v : rows[u])
        if (!seen[v]) {
          seen[v] = 1;
          stack.push_back(v);
        }
    }
    for (uintlen_t v = 0; v < n; v++)
      if (seen[v])
        reach[s].insert(v);
  }
  return reach;
}

// the remove - a - node definition : u dominates v iff every entry - to - v
// path passes u ( v unreachable from entry once u is removed ) .
static std::vector<std::set<uintlen_t>>
brute_dom_sets(const std::vector<std::vector<uintlen_t>> &rows,
               uintlen_t entry) {
  const uintlen_t n = uintlen_t(rows.size());
  const auto reach = brute_reach_sets(rows);
  std::vector<std::set<uintlen_t>> dom(n);
  for (uintlen_t v = 0; v < n; v++) {
    if (!reach[entry].count(v))
      continue; // unreachable : no dominators at all
    for (uintlen_t u = 0; u < n; u++) {
      if (!reach[entry].count(u))
        continue;
      std::vector<uint8_t> seen(n, 0);
      std::vector<uintlen_t> stack{};
      if (u != entry) {
        seen[entry] = 1;
        stack.push_back(entry);
      }
      while (!stack.empty()) {
        const uintlen_t x = stack.back();
        stack.pop_back();
        for (uintlen_t y : rows[x]) {
          if (y == u || seen[y])
            continue;
          seen[y] = 1;
          stack.push_back(y);
        }
      }
      if (!seen[v])
        dom[v].insert(u);
    }
  }
  return dom;
}

// the immediate dominator : the strict dominator with the largest
// dominator set ( the closest one ) ; the entry is its own , the
// unreachable keep -1 .
static std::vector<uintlen_t>
brute_idoms(const std::vector<std::vector<uintlen_t>> &rows, uintlen_t entry) {
  const uintlen_t n = uintlen_t(rows.size());
  const auto dom = brute_dom_sets(rows, entry);
  std::vector<uintlen_t> idoms(n, uintlen_t(-1));
  for (uintlen_t v = 0; v < n; v++) {
    if (dom[v].empty())
      continue;
    if (v == entry) {
      idoms[v] = v;
      continue;
    }
    uintlen_t best = v;
    uintlen_t best_size = 0;
    for (uintlen_t u : dom[v]) {
      if (u == v)
        continue;
      if (dom[u].size() >= best_size) {
        best_size = uintlen_t(dom[u].size());
        best = u;
      }
    }
    idoms[v] = best;
  }
  return idoms;
}

// dominates via the idom chain ( including the reflexive case ) .
static bool chain_dominates(const std::vector<uintlen_t> &idoms, uintlen_t a,
                            uintlen_t b) noexcept {
  uintlen_t walk = b;
  for (uintlen_t step = 0;; step++) {
    if (walk == uintlen_t(-1))
      return false;
    if (walk == a)
      return true;
    const uintlen_t next = idoms[walk];
    if (next == walk)
      return false;
    walk = next;
    if (step > idoms.size())
      return false;
  }
}

// the frontier definition : c is in the post dominance frontier of b (
// the control - dependence contract ) iff c weakly post dominates some
// successor of b while c does not strictly post dominate b . the -1
// blocks post dominate nothing ( not even themselves ) .
static std::vector<std::set<uintlen_t>>
brute_post_dom_frontiers(const std::vector<std::vector<uintlen_t>> &rows,
                         const std::vector<uintlen_t> &ipdoms) {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<std::set<uintlen_t>> pdf(n);
  for (uintlen_t b = 0; b < n; b++)
    for (uintlen_t c = 0; c < n; c++) {
      if (ipdoms[c] == uintlen_t(-1) || c == b)
        continue;
      for (uintlen_t s : rows[b]) {
        const bool weak_pdom_s =
            (ipdoms[s] != uintlen_t(-1)) && chain_dominates(ipdoms, c, s);
        const bool strict_pdom_b =
            (ipdoms[b] != uintlen_t(-1)) && chain_dominates(ipdoms, c, b);
        if (weak_pdom_s && !strict_pdom_b) {
          pdf[c].insert(b);
          break;
        }
      }
    }
  return pdf;
}

// the idf closure : seeds queue , members join only through a frontier
// row ( the seeds themselves only if a frontier row carries them ) .
static std::set<uintlen_t>
brute_idf(const std::vector<std::set<uintlen_t>> &frontiers,
          const std::vector<uintlen_t> &seeds) {
  std::set<uintlen_t> visited{};
  std::vector<uintlen_t> work{seeds};
  for (uintlen_t head = 0; head < work.size(); head++) {
    for (uintlen_t y : frontiers[work[head]]) {
      if (visited.insert(y).second)
        work.push_back(y);
    }
  }
  return visited;
}

// the natural loop of a back edge p -> h ( h dominates p ) : h plus the
// reverse - reachable from p that avoids h .
static std::vector<std::set<uintlen_t>>
brute_natural_loops(const std::vector<std::vector<uintlen_t>> &rows,
                    const std::vector<uintlen_t> &idoms) {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<std::set<uintlen_t>> loops{};
  std::vector<std::vector<uintlen_t>> preds(n);
  for (uintlen_t u = 0; u < n; u++)
    for (uintlen_t v : rows[u])
      preds[v].push_back(u);
  for (uintlen_t h = 0; h < n; h++) {
    std::set<uintlen_t> loop{};
    for (uintlen_t p : preds[h]) {
      if (!chain_dominates(idoms, h, p))
        continue;
      // the back edge p -> h .
      std::vector<uintlen_t> stack{p};
      std::set<uintlen_t> seen{h, p};
      while (!stack.empty()) {
        const uintlen_t x = stack.back();
        stack.pop_back();
        for (uintlen_t q : preds[x]) {
          if (seen.count(q))
            continue;
          if (!chain_dominates(idoms, h, q))
            continue;
          seen.insert(q);
          stack.push_back(q);
        }
      }
      for (uintlen_t x : seen)
        loop.insert(x);
    }
    if (!loop.empty())
      loops.push_back(loop);
  }
  return loops;
}

// the brute bellman ford over the global edge ids .
static std::vector<uintlen_t>
brute_shortest(const std::vector<std::vector<uintlen_t>> &rows,
               const std::vector<uintlen_t> &weights, uintlen_t entry) {
  const uintlen_t n = uintlen_t(rows.size());
  const uintlen_t inf = ~uintlen_t(0);
  std::vector<uintlen_t> dist(n, inf);
  dist[entry] = 0;
  for (bool changed = true; changed;) {
    changed = false;
    uintlen_t e = 0;
    for (uintlen_t u = 0; u < n; u++) {
      for (uintlen_t v : rows[u]) {
        if (dist[u] != inf && dist[u] + weights[e] < dist[v]) {
          dist[v] = dist[u] + weights[e];
          changed = true;
        }
        e++;
      }
    }
  }
  return dist;
}

// ---------- 1 . the breadth first walks ( search.hpp ) ----------
static void bfs_tests() {
  // two components : 0 -> {1,2} -> 3 and 4 -> 5 .
  const std::vector<std::vector<uintlen_t>> rows{{1, 2}, {3}, {3}, {}, {5}, {}};
  auto f = make_basic_forest<pv>(rows);
  const uintlen_t n = 6;
  {
    std::vector<uintlen_t> level(n, 0);
    std::vector<uintlen_t> order(n, uintlen_t(-1));
    std::vector<uintlen_t> parent(n, uintlen_t(-1));
    uintlen_t entries = 0, tree_edges = 0, visited_edges = 0;
    auto [max_level, visited] = calculate_breadth_first_levels_and_parent<pv>(
        level, order, parent, f, std::views::iota(uintlen_t(0), n),
        [&](uintlen_t, uintlen_t, uintlen_t) noexcept { entries++; },
        [&](edge_id_t<pv> edge_id) noexcept {
          MJZ_TEST_KERNELS_CHECK(f.get_edge_from(edge_id.index) ==
                                 edge_id.from);
          MJZ_TEST_KERNELS_CHECK(f.get_edge_to(edge_id.index) == edge_id.to);
          tree_edges++;
        },
        [&](edge_id_t<pv> edge_id) noexcept {
          MJZ_TEST_KERNELS_CHECK(f.get_edge_from(edge_id.index) ==
                                 edge_id.from);
          MJZ_TEST_KERNELS_CHECK(f.get_edge_to(edge_id.index) == edge_id.to);
          visited_edges++;
        });
    MJZ_TEST_KERNELS_CHECK(max_level == 3);
    MJZ_TEST_KERNELS_CHECK(visited == n);
    MJZ_TEST_KERNELS_CHECK(entries == n);
    MJZ_TEST_KERNELS_CHECK(tree_edges == 4);
    MJZ_TEST_KERNELS_CHECK(visited_edges == 1); // the second 2 -> 3
    MJZ_TEST_KERNELS_CHECK((level == std::vector<uintlen_t>{1, 2, 2, 3, 1, 2}));
    MJZ_TEST_KERNELS_CHECK(parent[0] == uintlen_t(-1));
    MJZ_TEST_KERNELS_CHECK(parent[4] == uintlen_t(-1));
    MJZ_TEST_KERNELS_CHECK(parent[1] == 0 && parent[2] == 0);
    MJZ_TEST_KERNELS_CHECK(parent[3] == 1); // 1 queued before 2
    MJZ_TEST_KERNELS_CHECK(parent[5] == 4);
    // the order : the bfs queue itself ( component 0 first ) .
    MJZ_TEST_KERNELS_CHECK((order == std::vector<uintlen_t>{0, 1, 2, 3, 4, 5}));
  }
  {
    std::vector<uintlen_t> level(n, 0);
    std::vector<uintlen_t> order(n, uintlen_t(-1));
    uintlen_t entries = 0, tree_edges = 0, visited_edges = 0;
    auto [max_level, visited] = calculate_breadth_first_levels_no_parent<pv>(
        level, order, f, std::views::iota(uintlen_t(0), n),
        [&](uintlen_t, uintlen_t) noexcept { entries++; },
        [&](edge_id_t<pv> edge_id) noexcept {
          MJZ_TEST_KERNELS_CHECK(f.get_edge_from(edge_id.index) ==
                                 edge_id.from);
          MJZ_TEST_KERNELS_CHECK(f.get_edge_to(edge_id.index) == edge_id.to);
          tree_edges++;
        },
        [&](edge_id_t<pv> edge_id) noexcept {
          MJZ_TEST_KERNELS_CHECK(f.get_edge_from(edge_id.index) ==
                                 edge_id.from);
          MJZ_TEST_KERNELS_CHECK(f.get_edge_to(edge_id.index) == edge_id.to);
          visited_edges++;
        });
    MJZ_TEST_KERNELS_CHECK(max_level == 3 && visited == n);
    MJZ_TEST_KERNELS_CHECK(entries == n && tree_edges == 4 &&
                           visited_edges == 1);
    MJZ_TEST_KERNELS_CHECK((level == std::vector<uintlen_t>{1, 2, 2, 3, 1, 2}));
  }
  // the unreachable walk .
  {
    std::set<uintlen_t> unreachable{};
    const uintlen_t count = for_each_unreachable_block<pv>(
        f, std::vector<uintlen_t>{0},
        [&](uintlen_t node) noexcept { unreachable.insert(node); });
    MJZ_TEST_KERNELS_CHECK(count == 2);
    MJZ_TEST_KERNELS_CHECK((unreachable == std::set<uintlen_t>{4, 5}));
  }
}

// ---------- 2 . the depth first intervals + the edge classes ----------
static void dfs_tests() {
  // 0 -> {1,2} , 1 -> {2} , 2 -> {0,3} , 3 -> {} , 4 -> {1} ( a second
  // root so a cross edge shows up ) .
  const std::vector<std::vector<uintlen_t>> rows{{1, 2}, {2}, {0, 3}, {}, {1}};
  auto f = make_basic_forest<pv>(rows);
  const uintlen_t n = 5;
  std::vector<uintlen_t> begin(n, 0), end(n, 0), parent(n, uintlen_t(-1));
  std::set<pair_t<uintlen_t, uintlen_t>> tree{}, back{}, forward{}, cross{};
  const uintlen_t timer = calculate_depth_first_intervals<pv>(
      begin, end, parent, f, std::views::iota(uintlen_t(0), n),
      [](auto &&...) noexcept {}, // entry
      [&](edge_id_t<pv> edge_id) noexcept {
        MJZ_TEST_KERNELS_CHECK(f.get_edge_from(edge_id.index) == edge_id.from);
        MJZ_TEST_KERNELS_CHECK(f.get_edge_to(edge_id.index) == edge_id.to);
        tree.insert({edge_id.from, edge_id.to});
      },
      [&](edge_id_t<pv> edge_id) noexcept {
        MJZ_TEST_KERNELS_CHECK(f.get_edge_from(edge_id.index) == edge_id.from);
        MJZ_TEST_KERNELS_CHECK(f.get_edge_to(edge_id.index) == edge_id.to);
        back.insert({edge_id.from, edge_id.to});
      },
      [&](edge_id_t<pv> edge_id) noexcept {
        MJZ_TEST_KERNELS_CHECK(f.get_edge_from(edge_id.index) == edge_id.from);
        MJZ_TEST_KERNELS_CHECK(f.get_edge_to(edge_id.index) == edge_id.to);
        cross.insert({edge_id.from, edge_id.to});
      },
      [&](edge_id_t<pv> edge_id) noexcept {
        MJZ_TEST_KERNELS_CHECK(f.get_edge_from(edge_id.index) == edge_id.from);
        MJZ_TEST_KERNELS_CHECK(f.get_edge_to(edge_id.index) == edge_id.to);
        forward.insert({edge_id.from, edge_id.to});
      },
      [](auto &&...) noexcept {}); // exit
  MJZ_TEST_KERNELS_CHECK(timer == 10);
  MJZ_TEST_KERNELS_CHECK((begin == std::vector<uintlen_t>{1, 2, 3, 4, 9}));
  MJZ_TEST_KERNELS_CHECK((end == std::vector<uintlen_t>{8, 7, 6, 5, 10}));
  MJZ_TEST_KERNELS_CHECK((
      parent == std::vector<uintlen_t>{uintlen_t(-1), 0, 1, 2, uintlen_t(-1)}));
  MJZ_TEST_KERNELS_CHECK(
      (tree == std::set<pair_t<uintlen_t, uintlen_t>>{{0, 1}, {1, 2}, {2, 3}}));
  MJZ_TEST_KERNELS_CHECK(
      (back == std::set<pair_t<uintlen_t, uintlen_t>>{{2, 0}}));
  MJZ_TEST_KERNELS_CHECK(
      (forward == std::set<pair_t<uintlen_t, uintlen_t>>{{0, 2}}));
  MJZ_TEST_KERNELS_CHECK(
      (cross == std::set<pair_t<uintlen_t, uintlen_t>>{{4, 1}}));
  // the interval containment : u is an ancestor of v iff u 's interval
  // nests v 's .
  for (uintlen_t u = 0; u < n; u++)
    for (uintlen_t v = 0; v < n; v++) {
      bool is_anc = begin[u] <= begin[v] && end[u] >= end[v] && u != v;
      // the parent chain oracle .
      bool via_parent = false;
      for (uintlen_t w = v; w != uintlen_t(-1); w = parent[w])
        if (w == u && u != v) {
          via_parent = true;
          break;
        }
      MJZ_TEST_KERNELS_CHECK(is_anc == via_parent);
    }
}

// ---------- 3 . the irreducible family ( search.hpp ) ----------
static void unreducible_tests() {
  // the classic two - node swap : 0 -> {1,2} , 1 -> 2 , 2 -> 1 . 2 -> 1
  // is a dfs ancestor edge whose head does not dominate it , so the
  // region is irreducible .
  const std::vector<std::vector<uintlen_t>> rows{{1, 2}, {2}, {1}};
  auto sf = make_basic_forest<pv>(rows);
  auto pf = sf.make_inv();
  const auto idoms = calculate_dominators_from_entry<pv>(0, sf, pf);
  MJZ_TEST_KERNELS_CHECK((idoms == std::vector<uintlen_t>{0, 0, 0}));
  auto dom_forest = make_dominator_forest_given_dominators<pv>(idoms);
  std::vector<uintlen_t> dbegin(3, 0), dend(3, 0);
  std::ignore = calculate_dominance_intervals_given_dominators_and_forest<pv>(
      dbegin, dend, dom_forest, idoms,
      std::views::iota(uintlen_t(0), uintlen_t(3)));
  std::vector<uintlen_t> fbegin(3, 0), fend(3, 0), fparent(3, 0);
  std::ignore = calculate_depth_first_intervals<pv>(
      fbegin, fend, fparent, sf, std::views::iota(uintlen_t(0), uintlen_t(3)),
      [](auto &&...) noexcept {}, [](auto &&...) noexcept {},
      [](auto &&...) noexcept {}, [](auto &&...) noexcept {},
      [](auto &&...) noexcept {}, [](auto &&...) noexcept {});
  std::set<pair_t<uintlen_t, uintlen_t>> unreduce{};
  const uintlen_t count =
      count_unreducibles_given_dfs_and_dominance_intervals<pv>(
          dbegin, dend, fbegin, fend, sf,
          std::views::iota(uintlen_t(0), uintlen_t(3)));
  MJZ_TEST_KERNELS_CHECK(count == 1);
  // the for_each variant reports the same edge -- by its OWN csr id
  // ( the commit face : the id is the flat slot position ) .
  const uintlen_t count2 =
      for_each_unreducibles_given_depth_first_and_dominance_intervals<pv>(
          dbegin, dend, fbegin, fend, sf,
          std::views::iota(uintlen_t(0), uintlen_t(3)),
          [&](edge_id_t<pv> edge_id) noexcept {
            MJZ_TEST_KERNELS_CHECK(sf.get_edge_from(edge_id.index) ==
                                   edge_id.from);
            MJZ_TEST_KERNELS_CHECK(sf.get_edge_to(edge_id.index) == edge_id.to);
            unreduce.insert({edge_id.from, edge_id.to});
          },
          [](auto &&...) noexcept {});
  MJZ_TEST_KERNELS_CHECK(count2 == 1);
  MJZ_TEST_KERNELS_CHECK(
      (unreduce == std::set<pair_t<uintlen_t, uintlen_t>>{{2, 1}}));
  // the union variant folds the region into one class .
  {
    disjoint_set_union_t<pv, std::vector<uintlen_t>> dsu{};
    dsu.parent_then_rank.resize(6); // 2x the node count : the ranks ride along
    union_unreducibles_given_depth_first_and_dominance_intervals<pv>(
        dsu, dbegin, dend, fbegin, fend, sf,
        std::views::iota(uintlen_t(0), uintlen_t(3)));
    MJZ_TEST_KERNELS_CHECK(dsu.find_and_cache_root(1) ==
                           dsu.find_and_cache_root(2));
    MJZ_TEST_KERNELS_CHECK(dsu.find_and_cache_root(0) !=
                           dsu.find_and_cache_root(1));
  }
}

// ---------- 4 . the dominator family ( dom.hpp ) ----------
static void dominator_tests() {
  // 0 -> {1,2} , 1 -> 3 , 2 -> 3 , 3 -> {} , 4 -> 2 ( unreachable 4 ) .
  const std::vector<std::vector<uintlen_t>> rows{{1, 2}, {3}, {3}, {}, {2}};
  auto sf = make_basic_forest<pv>(rows);
  auto pf = sf.make_inv();
  {
    const auto idoms = calculate_dominators_from_entry<pv>(0, sf, pf);
    const auto brute = brute_idoms(rows, 0);
    MJZ_TEST_KERNELS_CHECK(idoms.size() == 5);
    for (uintlen_t v = 0; v < 5; v++)
      MJZ_TEST_KERNELS_CHECK(idoms[v] == brute[v]);
    // the unreachable node keeps -1 .
    MJZ_TEST_KERNELS_CHECK(idoms[4] == uintlen_t(-1));
  }
  // the multi - entry layer : entries { 0 , 4 } . 2 and 3 have no strict
  // dominator ( reachable heads from both entries ) , 1 is only fed by
  // the 0 side , the entries are their own idoms .
  {
    const auto idoms =
        calculate_dominators_from_entries<pv>(std::vector<uintlen_t>{0, 4}, sf);
    MJZ_TEST_KERNELS_CHECK((idoms == std::vector<uintlen_t>{0, 0, 2, 3, 4}));
  }
  // the single - entry version agrees with the synthetic - root one .
  {
    const auto a =
        calculate_dominators_from_entries<pv>(std::vector<uintlen_t>{0}, sf);
    const auto b = calculate_dominators_from_entry<pv>(0, sf, pf);
    for (uintlen_t v = 0; v < 5; v++)
      MJZ_TEST_KERNELS_CHECK(a[v] == b[v]);
  }
  // the post dominator layer on the reversed graph : the exit as the
  // entry . 0 -> {1,2} , 1 -> 3 , 2 -> 3 : everything funnels into 3 .
  {
    const std::vector<std::vector<uintlen_t>> rrows{{1, 2}, {3}, {3}, {}};
    auto rsf = make_basic_forest<pv>(rrows);
    auto rpf = rsf.make_inv();
    const auto pdoms = calculate_post_dominators_from_exit<pv>(3, rsf, rpf);
    // brute : reverse the graph , dominators with exit as entry .
    std::vector<std::vector<uintlen_t>> rev(4);
    for (uintlen_t u = 0; u < 4; u++)
      for (uintlen_t v : rrows[u])
        rev[v].push_back(u);
    const auto brute = brute_idoms(rev, 3);
    for (uintlen_t v = 0; v < 4; v++)
      MJZ_TEST_KERNELS_CHECK(pdoms[v] == brute[v]);
    MJZ_TEST_KERNELS_CHECK((pdoms == std::vector<uintlen_t>{3, 3, 3, 3}));
    // the multi - exit layer agrees on the single exit .
    const auto pdoms2 = calculate_post_dominators_from_exits<pv>(
        std::vector<uintlen_t>{3}, rsf);
    for (uintlen_t v = 0; v < 4; v++)
      MJZ_TEST_KERNELS_CHECK(pdoms2[v] == pdoms[v]);
  }
  // the multi - exit case : 0 -> {1,2} , 2 -> 3 : exits { 1 , 3 } . 0
  // has no strict post dominator ( the two arms reach different exits )
  // so it is its own ipdom ; 2 funnels into 3 .
  {
    const std::vector<std::vector<uintlen_t>> rrows{{1, 2}, {}, {3}, {}};
    auto rsf = make_basic_forest<pv>(rrows);
    const auto pdoms = calculate_post_dominators_from_exits<pv>(
        std::vector<uintlen_t>{1, 3}, rsf);
    MJZ_TEST_KERNELS_CHECK((pdoms == std::vector<uintlen_t>{0, 1, 3, 3}));
  }
}

// ---------- 5 . the frontier kernels ( idf.hpp ) ----------
static void frontier_tests() {
  // the post dominance frontier kernel = the control dependence
  // contract , checked against the brute definition oracle .
  {
    const std::vector<std::vector<uintlen_t>> rows{{1, 2}, {3}, {3}, {}};
    auto sf = make_basic_forest<pv>(rows);
    auto pdoms =
        calculate_post_dominators_from_exits<pv>(std::vector<uintlen_t>{3}, sf);
    pdoms.resize(4);
    auto pdf_forest =
        calculate_post_dominance_frontiers_given_post_dominators<pv>(pdoms, sf);
    const auto brute = brute_post_dom_frontiers(rows, pdoms);
    for (uintlen_t c = 0; c < 4; c++) {
      std::set<uintlen_t> row{pdf_forest.range()[c].begin(),
                              pdf_forest.range()[c].end()};
      MJZ_TEST_KERNELS_CHECK(row == brute[c]);
    }
    // the classic diamond by hand : 1 and 2 are control dependent on 0 .
    MJZ_TEST_KERNELS_CHECK((brute[1] == std::set<uintlen_t>{0}));
    MJZ_TEST_KERNELS_CHECK((brute[2] == std::set<uintlen_t>{0}));
    MJZ_TEST_KERNELS_CHECK(brute[0].empty() && brute[3].empty());
  }
  // the iterated dominance frontiers closure vs the brute fixpoint .
  {
    // a two level example : the inner block 's frontier climbs twice .
    // rows : 0 -> 1 , 1 -> 2 , 2 -> 1 ( the loop ) , 2 -> 3 .
    const std::vector<std::vector<uintlen_t>> rows{{1}, {2}, {1, 3}, {}};
    auto sf = make_basic_forest<pv>(rows);
    auto pf = sf.make_inv();
    const auto idoms = calculate_dominators_from_entry<pv>(0, sf, pf);
    auto df_forest =
        calculate_dominance_frontiers_given_dominators<pv>(idoms, pf);
    // the brute df rows from the definition .
    const uintlen_t n = 4;
    std::vector<std::set<uintlen_t>> brute_df(n);
    for (uintlen_t b = 0; b < n; b++) {
      std::set<uintlen_t> row{df_forest.range()[b].begin(),
                              df_forest.range()[b].end()};
      brute_df[b] = row;
    }
    // the definition oracle over the raw idoms .
    std::vector<std::set<uintlen_t>> want_df(n);
    std::vector<std::vector<uintlen_t>> preds(n);
    for (uintlen_t u = 0; u < n; u++)
      for (uintlen_t v : rows[u])
        preds[v].push_back(u);
    for (uintlen_t b = 0; b < n; b++)
      for (uintlen_t pred : preds[b]) {
        // every node that dominates pred but not strictly b .
        for (uintlen_t x = 0; x < n; x++) {
          if (!chain_dominates(idoms, x, pred))
            continue;
          if (x != b && chain_dominates(idoms, x, b))
            continue;
          want_df[x].insert(b);
        }
      }
    for (uintlen_t x = 0; x < n; x++)
      MJZ_TEST_KERNELS_CHECK(brute_df[x] == want_df[x]);
    // the idf closure : seeds { 2 } . the brute walk .
    const auto idf =
        calculate_iterated_dominance_frontiers_given_dominance_frontiers<pv>(
            df_forest, std::vector<uintlen_t>{2});
    std::set<uintlen_t> got{idf.begin(), idf.end()};
    const std::set<uintlen_t> want = brute_idf(want_df, {2});
    MJZ_TEST_KERNELS_CHECK(got == want);
    // the unpack face ( the b7b49ab follow-up ask ) : the answer is
    // IDF ( D u U ) u U -- the unpack blocks walk AND emit . the
    // plain / vector / callbacked / scc-condensed kernels and the
    // blocks-of-phis families all agree with the brute union .
    {
      // D = { 2 } , U = { 3 } : 3 is NOT in IDF ( { 2 } ) = { 1 } , so
      // the answer { 1 , 3 } differs from the one-range closure --
      // the distinguishing shape ( the u U part is what u pin here ) .
      const std::set<uintlen_t> want_u = [&]() {
        std::set<uintlen_t> s = brute_idf(want_df, {2, 3});
        s.insert(uintlen_t(3));
        return s;
      }();
      MJZ_TEST_KERNELS_CHECK(want_u != want);
      MJZ_TEST_KERNELS_CHECK((want_u == std::set<uintlen_t>{1, 3}));
      // the in-closure variant : U = { 1 } ( the loop header , already
      // in the closure ) answers the closure itself .
      const auto idf_in_closure =
          calculate_iterated_dominance_frontiers_given_dominance_frontiers<pv>(
              df_forest, std::vector<uintlen_t>{2}, std::vector<uintlen_t>{1});
      MJZ_TEST_KERNELS_CHECK(
          (std::set<uintlen_t>{idf_in_closure.begin(), idf_in_closure.end()} ==
           want));
      std::vector<uintlen_t> buf(n, 0);
      const uintlen_t count_plain =
          calculate_iterated_dominance_frontiers_given_dominance_frontiers<pv>(
              buf, df_forest, std::vector<uintlen_t>{2},
              std::vector<uintlen_t>{3});
      MJZ_TEST_KERNELS_CHECK(count_plain == want_u.size());
      MJZ_TEST_KERNELS_CHECK(
          (std::set<uintlen_t>{buf.begin(),
                               buf.begin() + intlen_t(count_plain)} == want_u));
      const auto idf_u =
          calculate_iterated_dominance_frontiers_given_dominance_frontiers<pv>(
              df_forest, std::vector<uintlen_t>{2}, std::vector<uintlen_t>{3});
      MJZ_TEST_KERNELS_CHECK(
          (std::set<uintlen_t>{idf_u.begin(), idf_u.end()} == want_u));
      std::vector<uintlen_t> buf2(n, 0);
      std::vector<uintlen_t> cback{};
      uintlen_t rides{};
      const uintlen_t count_cback =
          calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked<
              pv>(buf2, df_forest, std::vector<uintlen_t>{2},
                  std::vector<uintlen_t>{3},
                  [&](uintlen_t node, uintlen_t idx) noexcept {
                    cback.push_back(node);
                    rides = idx + 1;
                  });
      MJZ_TEST_KERNELS_CHECK(count_cback == want_u.size());
      MJZ_TEST_KERNELS_CHECK(rides == want_u.size());
      MJZ_TEST_KERNELS_CHECK(
          (std::set<uintlen_t>{cback.begin(), cback.end()} == want_u));
      const auto an =
          calculate_strongly_connected_components_canon_analysis<pv>(df_forest);
      std::vector<uintlen_t> buf3(2 * n, 0);
      std::vector<uintlen_t> condensed{};
      const uintlen_t count_cond =
          calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked_scc_condensed<
              pv>(buf3, an, std::vector<uintlen_t>{2},
                  std::vector<uintlen_t>{3},
                  [&](uintlen_t scc, uintlen_t) noexcept {
                    for (uintlen_t m : an.sccs.range()[scc])
                      condensed.push_back(m);
                  });
      MJZ_TEST_KERNELS_CHECK(count_cond > 0);
      MJZ_TEST_KERNELS_CHECK(
          (std::set<uintlen_t>{condensed.begin(), condensed.end()} == want_u));
      // the duplicates + the out-of-range tolerance : U = { 3 , 3 , n+3 }
      // answers the same set ( the bit dedup + the seed guard ) .
      const auto idf_dups =
          calculate_iterated_dominance_frontiers_given_dominance_frontiers<pv>(
              df_forest, std::vector<uintlen_t>{2},
              std::vector<uintlen_t>{3, 3, n + 3});
      MJZ_TEST_KERNELS_CHECK(
          (std::set<uintlen_t>{idf_dups.begin(), idf_dups.end()} == want_u));
      // the empty-U identity : the two-range face with no unpacks is
      // the one-range answer ( byte-identical back-compat ) .
      const auto idf_no_u =
          calculate_iterated_dominance_frontiers_given_dominance_frontiers<pv>(
              df_forest, std::vector<uintlen_t>{2}, std::vector<uintlen_t>{});
      MJZ_TEST_KERNELS_CHECK(
          (std::set<uintlen_t>{idf_no_u.begin(), idf_no_u.end()} == want));
      // the families : the per-var rows = IDF ( D u U ) u U , the
      // aligned unpack forest , vs the brute union ( as sets ) .
      {
        const std::vector<std::vector<uintlen_t>> write_rows{{2}, {}};
        const std::vector<std::vector<uintlen_t>> unpack_rows{{3}, {}};
        const auto writes_f = make_basic_forest<pv>(write_rows);
        const auto unpacks_f = make_basic_forest<pv>(unpack_rows);
        const auto phis =
            calculate_blocks_of_phis<pv>(df_forest, writes_f, unpacks_f);
        MJZ_TEST_KERNELS_CHECK(phis.node_count() == 2);
        MJZ_TEST_KERNELS_CHECK(
            (std::set<uintlen_t>{phis.range()[0].begin(),
                                 phis.range()[0].end()} == want_u));
        MJZ_TEST_KERNELS_CHECK(phis.range()[1].empty());
        const auto phis_c = calculate_blocks_of_phis_scc_condensed<pv>(
            df_forest, writes_f, unpacks_f);
        MJZ_TEST_KERNELS_CHECK(
            (std::set<uintlen_t>{phis_c.range()[0].begin(),
                                 phis_c.range()[0].end()} == want_u));
        MJZ_TEST_KERNELS_CHECK(phis_c.range()[1].empty());
        // the default-empty third param : the pre-unpack behavior .
        const auto phis_old = calculate_blocks_of_phis<pv>(
            df_forest, writes_f, make_edgeless_view_of<pv>(writes_f));
        MJZ_TEST_KERNELS_CHECK(
            (std::set<uintlen_t>{phis_old.range()[0].begin(),
                                 phis_old.range()[0].end()} == want));
        // the for_each faces with the unpack forest .
        std::set<uintlen_t> fe_blocks{};
        std::set<uintlen_t> fe_singles{};
        std::ignore = for_each_phi_blocks_of_var<pv>(
            df_forest, writes_f, unpacks_f,
            [&](uintlen_t, std::span<uintlen_t> blocks) noexcept {
              fe_blocks.insert(blocks.begin(), blocks.end());
            });
        std::ignore = for_each_phi_block_of_var<pv>(
            df_forest, writes_f, unpacks_f,
            [&](uintlen_t, uintlen_t block) noexcept {
              fe_singles.insert(block);
            });
        MJZ_TEST_KERNELS_CHECK(fe_blocks == want_u);
        MJZ_TEST_KERNELS_CHECK(fe_singles == want_u);
      }
    }
  }
}

// ---------- 6 . the natural loops + the nesting ( loop.hpp ) ----------
static void loop_tests() {
  // 0 -> 1 , 1 -> 2 , 2 -> 3 , 3 -> 2 ( inner loop ) , 3 -> 4 ,
  // 4 -> 1 ( outer loop ) .
  const std::vector<std::vector<uintlen_t>> rows{{1}, {2}, {3}, {2, 4}, {1}};
  auto sf = make_basic_forest<pv>(rows);
  auto pf = sf.make_inv();
  const auto idoms = calculate_dominators_from_entry<pv>(0, sf, pf);
  auto dom_forest = make_dominator_forest_given_dominators<pv>(idoms);
  std::vector<uintlen_t> dbegin(5, 0), dend(5, 0);
  std::ignore = calculate_dominance_intervals_given_dominators_and_forest<pv>(
      dbegin, dend, dom_forest, idoms,
      std::views::iota(uintlen_t(0), uintlen_t(5)));
  auto loops =
      calculate_natural_loops_with_header_given_dominance_intervals<pv>(
          dbegin, dend, pf, false);
  // rows per header ascending : header 1 ( back edge 4 -> 1 ) owns
  // {1,2,3,4} , header 2 ( back edge 3 -> 2 ) owns {2,3} .
  MJZ_TEST_KERNELS_CHECK(loops.node_count() == 2);
  std::set<uintlen_t> outer{loops.range()[0].begin(), loops.range()[0].end()};
  std::set<uintlen_t> inner{loops.range()[1].begin(), loops.range()[1].end()};
  MJZ_TEST_KERNELS_CHECK((outer == std::set<uintlen_t>{1, 2, 3, 4}));
  MJZ_TEST_KERNELS_CHECK((inner == std::set<uintlen_t>{2, 3}));
  // the brute oracle agrees .
  {
    const auto brute = brute_natural_loops(rows, idoms);
    MJZ_TEST_KERNELS_CHECK(brute.size() == 2);
    MJZ_TEST_KERNELS_CHECK((brute[0] == outer));
    MJZ_TEST_KERNELS_CHECK((brute[1] == inner));
  }
  // the nesting layer : loop 0 = the outer , loop 1 = the inner .
  {
    std::vector<uintlen_t> inner_most(5, uintlen_t(-1));
    std::vector<uintlen_t> outer_most(2, uintlen_t(-1));
    std::vector<uintlen_t> nest(2, uintlen_t(-1));
    calculate_nesting_of_natural_loop_headers<pv>(loops, inner_most, outer_most,
                                                  nest);
    MJZ_TEST_KERNELS_CHECK(inner_most[0] == uintlen_t(-1));
    MJZ_TEST_KERNELS_CHECK(inner_most[1] == 0);
    MJZ_TEST_KERNELS_CHECK(inner_most[2] == 1);
    MJZ_TEST_KERNELS_CHECK(inner_most[3] == 1);
    MJZ_TEST_KERNELS_CHECK(inner_most[4] == 0);
    MJZ_TEST_KERNELS_CHECK(outer_most[0] == 0); // the outermost is itself
    MJZ_TEST_KERNELS_CHECK(outer_most[1] == 0);
    MJZ_TEST_KERNELS_CHECK(nest[0] == 0); // depth 0
    MJZ_TEST_KERNELS_CHECK(nest[1] == 1); // depth 1
  }
}

// ---------- 7 . the coloring family ( color.hpp ) ----------
static void color_tests() {
  // the timeline coloring : half open intervals , touching intervals
  // share a slot . [0,2) , [1,3) , [2,4) , [5,6) .
  {
    std::vector<basic_index_range_t<pv>> timelines{
        {0, 2}, {1, 3}, {2, 4}, {5, 6}};
    auto [colors, color_count] = color_timeline<pv>(timelines);
    MJZ_TEST_KERNELS_CHECK(color_count == 2);
    // the validity oracle : same color => disjoint ( half open ) .
    for (uintlen_t a = 0; a < 4; a++)
      for (uintlen_t b = a + 1; b < 4; b++) {
        const auto [ab, an] = timelines[a].bounds();
        const auto [bb, bn] = timelines[b].bounds();
        const bool disjoint = ab + an <= bb || bb + bn <= ab;
        if (colors[a] == colors[b])
          MJZ_TEST_KERNELS_CHECK(disjoint);
      }
    // the overlapping pair 0 / 1 must differ .
    MJZ_TEST_KERNELS_CHECK(colors[0] != colors[1]);
    MJZ_TEST_KERNELS_CHECK(colors[1] != colors[2]);
  }
  // the greedy by order coloring on the path 0 - 1 - 2 - 3 .
  {
    const std::vector<std::vector<uintlen_t>> rows{{1}, {0, 2}, {1, 3}, {2}};
    auto f = make_basic_forest<pv>(rows);
    auto [colors, color_count] = color_graph_greedy_by_order<pv>(
        f, std::views::iota(uintlen_t(0), uintlen_t(4)));
    MJZ_TEST_KERNELS_CHECK(color_count == 2);
    MJZ_TEST_KERNELS_CHECK((colors == std::vector<uintlen_t>{0, 1, 0, 1}));
    // the default greedy is the same order .
    auto [colors2, count2] = color_graph_greedy<pv>(f);
    MJZ_TEST_KERNELS_CHECK(count2 == 2);
    MJZ_TEST_KERNELS_CHECK(colors2 == colors);
  }
  // the chordal coloring : an interval graph ( chordal ) , the clique of
  // [0,3) , [1,4) , [2,5) forces 3 colors ; [6,8) is isolated .
  {
    auto overlap = [](auto &&a, auto &&b) noexcept {
      return a.first < b.first + b.second && b.first < a.first + a.second;
    };
    const std::vector<std::pair<uintlen_t, uintlen_t>> intervals{
        {0, 3}, {1, 4}, {2, 5}, {6, 8}};
    std::vector<std::vector<uintlen_t>> rows(4);
    for (uintlen_t a = 0; a < 4; a++)
      for (uintlen_t b = 0; b < 4; b++)
        if (a != b && overlap(intervals[a], intervals[b]))
          rows[a].push_back(b);
    auto f = make_basic_forest<pv>(rows);
    auto [colors, color_count] = color_chordal_graph<pv>(f);
    // the clique number of the 3 interval clique is 3 : the chordal
    // coloring is optimal .
    MJZ_TEST_KERNELS_CHECK(color_count == 3);
    MJZ_TEST_KERNELS_CHECK(colors[0] != colors[1]);
    MJZ_TEST_KERNELS_CHECK(colors[0] != colors[2]);
    MJZ_TEST_KERNELS_CHECK(colors[1] != colors[2]);
    // the isolated interval reuses color 0 .
    MJZ_TEST_KERNELS_CHECK(colors[3] == 0);
  }
}

// ---------- 7b . the SDP coloring family ( opt/semicolor.hpp ) ----------
static void semicolor_tests() {
  using opt_ns::semicolor_phase_e;
  using opt_ns::splitmix_rng_t;
  // the self-computed math : the pinned constants at the 2-ulp band (
  // deterministic on every box -- no libm anywhere , the series ' own
  // last-ulp wobble is the only slack ) .
  {
    using opt_ns::semicolor_detail_ns::cx_exp_;
    using opt_ns::semicolor_detail_ns::cx_sqrt_;
    const auto near2ulp = [](double got, double want) noexcept {
      const double scale = want < 1.0 ? 1.0 : (want < 0.0 ? -want : want);
      const double d = got - want;
      return (d < 0.0 ? -d : d) <= 4e-16 * scale;
    };
    MJZ_TEST_KERNELS_CHECK(near2ulp(cx_sqrt_(2.0), 1.4142135623730951));
    MJZ_TEST_KERNELS_CHECK(cx_sqrt_(0.0) == 0.0);
    MJZ_TEST_KERNELS_CHECK(cx_sqrt_(9.0) == 3.0);
    MJZ_TEST_KERNELS_CHECK(cx_sqrt_(1e-300) > 0.0);
    // the spec 's own potential table : exp ( +-5 )
    MJZ_TEST_KERNELS_CHECK(cx_exp_(0.0) == 1.0);
    MJZ_TEST_KERNELS_CHECK(near2ulp(cx_exp_(5.0), 148.41315910257660));
    MJZ_TEST_KERNELS_CHECK(near2ulp(cx_exp_(-5.0), 0.0067379469990854671));
    MJZ_TEST_KERNELS_CHECK(near2ulp(cx_exp_(1.0), 2.7182818284590452));
    MJZ_TEST_KERNELS_CHECK(near2ulp(cx_exp_(-1.0), 0.36787944117144233));
  }
  // the splitmix stream : same seed , same bits ( the cross-box
  // determinism the family 's seed contract rides ) .
  {
    splitmix_rng_t a{42}, b{42};
    bool same = true;
    for (uintlen_t i{}; i < 64; ++i)
      same = same && a.next() == b.next();
    MJZ_TEST_KERNELS_CHECK(same);
    splitmix_rng_t c{42}, d{43};
    MJZ_TEST_KERNELS_CHECK(c.next() != d.next());
  }
  // the degenerate shapes : the empty graph , the isolated vertices .
  {
    auto empty = make_basic_forest<pv>(std::vector<std::vector<uintlen_t>>{});
    auto [c0, n0] = opt_ns::color_graph_sdp<pv>(empty, 3);
    auto [e0, en0] = opt_ns::color_graph_sdp_exponential<pv>(empty, 0, 3);
    MJZ_TEST_KERNELS_CHECK(n0 == 0 && c0.empty());
    MJZ_TEST_KERNELS_CHECK(en0 == 0 && e0.empty());
    // the events faces on the empty graph ( the n==0 report paths )
    dummy_lambda_t dum{};
    auto rep0 = opt_ns::color_graph_sdp_events<pv>(empty, dum, 3);
    auto erep0 =
        opt_ns::color_graph_sdp_exponential_events<pv>(empty, 0, dum, 3);
    MJZ_TEST_KERNELS_CHECK(rep0.count == 0 && rep0.colors.empty());
    MJZ_TEST_KERNELS_CHECK(erep0.count == 0 && erep0.colors.empty());
    std::vector<std::vector<uintlen_t>> isolated(4);
    auto f = make_basic_forest<pv>(isolated);
    auto [c1, n1] = opt_ns::color_graph_sdp<pv>(f, 3);
    auto [e1, en1] = opt_ns::color_graph_sdp_exponential<pv>(f, 0, 3);
    const std::vector<uintlen_t> all_zero(4, 0);
    MJZ_TEST_KERNELS_CHECK(n1 == 1);
    MJZ_TEST_KERNELS_CHECK(c1 == all_zero);
    MJZ_TEST_KERNELS_CHECK(en1 == 1);
    MJZ_TEST_KERNELS_CHECK(e1 == all_zero);
  }
  // the compile-time KAT : both pipelines run INSIDE the evaluation ( the
  // transient vectors ) and the scalar verdicts land the static_asserts .
  // the greedy-seeded low_to_high face rides the SAME evaluation : the
  // one-hot seed 's F0 == | E | exactly , the ramp 's full cap , the final
  // alpha , the k_g dimension .
  {
    struct kat_t {
      uintlen_t kms_count{}, exp_count{}, seed_count{}, seed_rounds{};
      uintlen_t seed_d{};
      bool kms_legal{}, exp_legal{}, kms_conv{}, exp_conv{};
      bool seed_legal{}, seed_conv{};
      double kms_tau{}, exp_pot{}, exp_pot0{};
      double seed_f0{}, seed_alpha_end{};
    };
    constexpr auto run = []() noexcept {
      std::vector<std::vector<uintlen_t>> rows{{1, 2}, {0}, {0}};
      auto f = make_basic_forest<pv>(rows);
      dummy_lambda_t dum{};
      auto [cols, cnt] = opt_ns::color_graph_sdp<pv>(f, 11);
      auto [ecols, ecnt] = opt_ns::color_graph_sdp_exponential<pv>(f, 0, 11);
      auto rep = opt_ns::color_graph_sdp_events<pv>(f, dum, 11);
      auto erep = opt_ns::color_graph_sdp_exponential_events<pv>(f, 0, dum, 11);
      auto srep = opt_ns::color_graph_sdp_exponential_events<pv>(
          f, 0, dum, 11, 5.0, 0.05, 8, 1e-6,
          opt_ns::exp_init_e::greedy_one_hot_v,
          opt_ns::exp_alpha_schedule_e::low_to_high_v);
      return kat_t{cnt,
                   ecnt,
                   srep.count,
                   srep.rounds,
                   srep.d,
                   cols[0] != cols[1] && cols[0] != cols[2],
                   ecols[0] != ecols[1] && ecols[0] != ecols[2],
                   rep.sdp_converged,
                   erep.converged,
                   srep.colors[0] != srep.colors[1] &&
                       srep.colors[0] != srep.colors[2],
                   srep.converged,
                   rep.sdp_tau,
                   erep.potential,
                   erep.initial_potential,
                   srep.initial_potential,
                   srep.alpha};
    };
    constexpr kat_t kat = run();
    static_assert(kat.kms_count >= 2 && kat.kms_count <= 3, "kms count");
    static_assert(kat.kms_legal, "kms legality");
    static_assert(kat.kms_conv, "kms sdp converged");
    static_assert(kat.kms_tau <= -0.5 + 0.01 + 1e-6, "kms tau");
    static_assert(kat.exp_count >= 2 && kat.exp_count <= 3, "exp count");
    static_assert(kat.exp_legal, "exp legality");
    static_assert(kat.exp_pot < kat.exp_pot0, "exp descends");
    static_assert(kat.seed_count >= 2 && kat.seed_count <= 3, "seed count");
    static_assert(kat.seed_legal, "seed legality");
    static_assert(kat.seed_f0 == 2.0, "seed one-hot F0");
    static_assert(kat.seed_rounds == 8 && !kat.seed_conv, "seed ramp cap");
    static_assert(kat.seed_alpha_end == 20.0, "seed ramp end alpha");
    static_assert(kat.seed_d == 2, "seed k_g dimension");
  }
  // the live shapes : C5 , K4 , the Petersen , K33 -- legality + counts +
  // determinism ( the same seed answers the same bits , both faces ) .
  {
    const std::vector<std::vector<uintlen_t>> shapes[4] = {
        {// C5 : the odd cycle
         {1, 4},
         {0, 2},
         {1, 3},
         {2, 4},
         {3, 0}},
        {// K4
         {1, 2, 3},
         {0, 2, 3},
         {0, 1, 3},
         {0, 1, 2}},
        {// the Petersen graph ( chi = 3 )
         {1, 4, 5},
         {0, 2, 6},
         {1, 3, 7},
         {2, 4, 8},
         {3, 0, 9},
         {0, 7, 8},
         {1, 8, 9},
         {2, 5, 9},
         {3, 5, 6},
         {4, 6, 7}},
        {// K33 : the bipartite double cover
         {3, 4, 5},
         {3, 4, 5},
         {3, 4, 5},
         {0, 1, 2},
         {0, 1, 2},
         {0, 1, 2}},
    };
    const uintlen_t n_expected[4] = {5, 4, 10, 6};
    for (uintlen_t s{}; s < 4; ++s) {
      const auto &rows = shapes[s];
      const uintlen_t n = n_expected[s];
      auto f = make_basic_forest<pv>(rows);
      auto [cols, cnt] = opt_ns::color_graph_sdp<pv>(f, 7);
      auto [ecols, ecnt] = opt_ns::color_graph_sdp_exponential<pv>(f, 0, 7);
      MJZ_TEST_KERNELS_CHECK(cnt >= 1 && cnt <= n);
      MJZ_TEST_KERNELS_CHECK(ecnt >= 1 && ecnt <= n);
      for (uintlen_t u{}; u < n; ++u)
        for (uintlen_t v : rows[u]) {
          MJZ_TEST_KERNELS_CHECK(cols[u] != cols[v]);
          MJZ_TEST_KERNELS_CHECK(ecols[u] != ecols[v]);
          MJZ_TEST_KERNELS_CHECK(cols[u] < cnt && ecols[u] < ecnt);
        }
      // the bipartite face separates ( the SDP feasibility with tau at
      // the target ) and the exponential descent strictly descends .
      if (s == 3) {
        dummy_lambda_t dum{};
        auto rep = opt_ns::color_graph_sdp_events<pv>(f, dum, 7);
        auto erep =
            opt_ns::color_graph_sdp_exponential_events<pv>(f, 0, dum, 7);
        MJZ_TEST_KERNELS_CHECK(rep.sdp_converged);
        // the factoring 's tau rides the PSD tolerance 's own accuracy
        // class ( the eigensolver 's approximation , not the target )
        MJZ_TEST_KERNELS_CHECK(rep.sdp_tau <= -0.5 + 0.01 + 1e-6);
        MJZ_TEST_KERNELS_CHECK(erep.potential < erep.initial_potential);
      }
      // determinism : the same seed , the same answer bits .
      auto [cols2, cnt2] = opt_ns::color_graph_sdp<pv>(f, 7);
      auto [ecols2, ecnt2] = opt_ns::color_graph_sdp_exponential<pv>(f, 0, 7);
      MJZ_TEST_KERNELS_CHECK(cols2 == cols && cnt2 == cnt);
      MJZ_TEST_KERNELS_CHECK(ecols2 == ecols && ecnt2 == ecnt);
    }
  }
  // the greedy-seeded ramped knobs ( the experiment 's own ask ) : on every
  // live shape the low_to_high face rides the DSATUR one-hot seed -- the
  // F0 == | E | pin ( every edge dot starts EXACTLY zero ) , the full cap
  // ( the ramped objective never quiets ) , the final alpha = alpha_high ,
  // the k_g dimension , the legality , the determinism ; the high_to_low
  // walk and the noise face round legally too .
  {
    const std::vector<std::vector<uintlen_t>> shapes[4] = {
        {{1, 4}, {0, 2}, {1, 3}, {2, 4}, {3, 0}},
        {{1, 2, 3}, {0, 2, 3}, {0, 1, 3}, {0, 1, 2}},
        {{1, 4, 5},
         {0, 2, 6},
         {1, 3, 7},
         {2, 4, 8},
         {3, 0, 9},
         {0, 7, 8},
         {1, 8, 9},
         {2, 5, 9},
         {3, 5, 6},
         {4, 6, 7}},
        {{3, 4, 5}, {3, 4, 5}, {3, 4, 5}, {0, 1, 2}, {0, 1, 2}, {0, 1, 2}},
    };
    const uintlen_t n_expected[4] = {5, 4, 10, 6};
    const uintlen_t k_expected[4] = {3, 4, 3, 2}; // the DSATUR counts
    dummy_lambda_t dum{};
    for (uintlen_t s{}; s < 4; ++s) {
      const auto &rows = shapes[s];
      const uintlen_t n = n_expected[s];
      uintlen_t edges{};
      for (uintlen_t u{}; u < n; ++u)
        for (uintlen_t v : rows[u])
          edges += uintlen_t(v > u);
      auto f = make_basic_forest<pv>(rows);
      auto srep = opt_ns::color_graph_sdp_exponential_events<pv>(
          f, 0, dum, 7, 5.0, 0.05, 16, 1e-6,
          opt_ns::exp_init_e::greedy_one_hot_v,
          opt_ns::exp_alpha_schedule_e::low_to_high_v);
      MJZ_TEST_KERNELS_CHECK(srep.count >= 1 && srep.count <= n);
      for (uintlen_t u{}; u < n; ++u)
        for (uintlen_t v : rows[u]) {
          MJZ_TEST_KERNELS_CHECK(srep.colors[u] != srep.colors[v]);
          MJZ_TEST_KERNELS_CHECK(srep.colors[u] < srep.count);
        }
      // the one-hot seed : every edge dot exactly zero , F0 == | E |
      // ( the pin pair is exact ON PURPOSE -- the float-equal face
      // stays off for it )
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wfloat-equal"
      MJZ_TEST_KERNELS_CHECK(srep.initial_potential == double(edges));
#pragma GCC diagnostic pop
      // the ramp : the full cap , no quiet exit , the end at alpha_high
      MJZ_TEST_KERNELS_CHECK(srep.rounds == 16 && !srep.converged);
      MJZ_TEST_KERNELS_CHECK(srep.alpha == 20.0);
      // the dimension : the DSATUR count ( the k_g rank )
      MJZ_TEST_KERNELS_CHECK(srep.d == k_expected[s]);
      // determinism : the same seed , the same answer bits .
      auto srep2 = opt_ns::color_graph_sdp_exponential_events<pv>(
          f, 0, dum, 7, 5.0, 0.05, 16, 1e-6,
          opt_ns::exp_init_e::greedy_one_hot_v,
          opt_ns::exp_alpha_schedule_e::low_to_high_v);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wfloat-equal"
      MJZ_TEST_KERNELS_CHECK(srep2.colors == srep.colors &&
                             srep2.count == srep.count &&
                             srep2.potential == srep.potential);
#pragma GCC diagnostic pop
      // the reverse ramp : the walk ends at alpha_low
      auto hrep = opt_ns::color_graph_sdp_exponential_events<pv>(
          f, 0, dum, 7, 5.0, 0.05, 16, 1e-6,
          opt_ns::exp_init_e::greedy_one_hot_v,
          opt_ns::exp_alpha_schedule_e::high_to_low_v);
      MJZ_TEST_KERNELS_CHECK(hrep.alpha == 2.0);
      MJZ_TEST_KERNELS_CHECK(hrep.rounds == 16);
      for (uintlen_t u{}; u < n; ++u)
        for (uintlen_t v : rows[u])
          MJZ_TEST_KERNELS_CHECK(hrep.colors[u] != hrep.colors[v]);
      // the noise face : the dispersed seed rounds legal too ( the draws
      // off the same stream -- F0 leaves the | E | pin , the legality not )
      auto nrep = opt_ns::color_graph_sdp_exponential_events<pv>(
          f, 0, dum, 7, 5.0, 0.05, 16, 1e-6,
          opt_ns::exp_init_e::greedy_one_hot_v,
          opt_ns::exp_alpha_schedule_e::low_to_high_v, 0.1);
      for (uintlen_t u{}; u < n; ++u)
        for (uintlen_t v : rows[u])
          MJZ_TEST_KERNELS_CHECK(nrep.colors[u] != nrep.colors[v]);
      MJZ_TEST_KERNELS_CHECK(nrep.count >= 1 && nrep.count <= n);
    }
  }
  // the DSATUR seed kernel directly : the hand-traced C5 labels ( the
  // pick / color book on paper ) , the K33 bipartite count , the legality
  // oracle , and the junk / parallel-arc rows ( the presence bits make the
  // duplicate arc idempotent , the junk target never touches an id ) .
  {
    using opt_ns::semicolor_detail_ns::greedy_saturation_color_;
    {
      std::vector<std::vector<uintlen_t>> rows{
          {1, 4}, {0, 2}, {1, 3}, {2, 4}, {3, 0}};
      auto f = make_basic_forest<pv>(rows);
      const auto [labels, count] = greedy_saturation_color_<pv>(f);
      MJZ_TEST_KERNELS_CHECK(count == 3);
      const std::vector<uintlen_t> want{0, 1, 0, 1, 2}; // the hand trace
      MJZ_TEST_KERNELS_CHECK(labels == want);
      for (uintlen_t u{}; u < 5; ++u)
        for (uintlen_t v : rows[u])
          MJZ_TEST_KERNELS_CHECK(labels[u] != labels[v]);
    }
    { // K33 : the bipartite count is exactly 2
      std::vector<std::vector<uintlen_t>> rows{{3, 4, 5}, {3, 4, 5}, {3, 4, 5},
                                               {0, 1, 2}, {0, 1, 2}, {0, 1, 2}};
      auto f = make_basic_forest<pv>(rows);
      const auto [labels, count] = greedy_saturation_color_<pv>(f);
      MJZ_TEST_KERNELS_CHECK(count == 2);
    }
    { // the empty graph : the empty labels
      auto empty = make_basic_forest<pv>(std::vector<std::vector<uintlen_t>>{});
      const auto [labels, count] = greedy_saturation_color_<pv>(empty);
      MJZ_TEST_KERNELS_CHECK(labels.empty() && count == 0);
    }
    { // the junk + parallel rows : the clean arcs stay legal ( the
      // parallel arc never double-counts a color bit , the junk target is
      // skipped outright )
      std::vector<std::vector<uintlen_t>> rows{{1, 1, 9}, {0, 2, 2}, {1, 1}};
      auto f = make_basic_forest<pv>(rows);
      const auto [labels, count] = greedy_saturation_color_<pv>(f);
      MJZ_TEST_KERNELS_CHECK(labels[0] != labels[1]);
      MJZ_TEST_KERNELS_CHECK(labels[1] != labels[2]);
      MJZ_TEST_KERNELS_CHECK(labels[0] < count && labels[1] < count &&
                             labels[2] < count);
    }
  }
  // the single edge : the exponential descent converges ( the antipodal
  // optimum , the quiet round ends the sweep ) , and the K8 clique fires
  // the unaccepted-capture singleton fallback ( the vectors cannot
  // separate a clique at t = -1/2 + eps -- the paper 's own safety path ) .
  {
    std::vector<std::vector<uintlen_t>> rows{{1}, {0}};
    auto f = make_basic_forest<pv>(rows);
    dummy_lambda_t dum{};
    auto rep = opt_ns::color_graph_sdp_exponential_events<pv>(f, 0, dum, 3, 5.0,
                                                              0.05, 512, 1e-6);
    MJZ_TEST_KERNELS_CHECK(rep.converged);
    MJZ_TEST_KERNELS_CHECK(rep.potential < 0.01); // near the e^-5 floor
    MJZ_TEST_KERNELS_CHECK(rep.count == 2);
    const uintlen_t k8 = 8;
    std::vector<std::vector<uintlen_t>> clique(k8);
    for (uintlen_t a{}; a < k8; ++a)
      for (uintlen_t b{}; b < k8; ++b)
        if (a != b)
          clique[a].push_back(b);
    auto g = make_basic_forest<pv>(clique);
    auto krep = opt_ns::color_graph_sdp_events<pv>(g, dum, 5);
    MJZ_TEST_KERNELS_CHECK(krep.count == k8); // every vertex its own color
    MJZ_TEST_KERNELS_CHECK(krep.singleton_fallbacks >= 1);
  }
  // the events face : the phase stream fires for both pipelines .
  {
    std::vector<std::vector<uintlen_t>> rows{{1}, {0, 2}, {1, 3}, {2}};
    auto f = make_basic_forest<pv>(rows);
    uintlen_t pocs_events{}, exp_events{};
    auto on = [&](semicolor_phase_e ph, uintlen_t, double) noexcept {
      if (ph == semicolor_phase_e::pocs_round_v)
        ++pocs_events;
      if (ph == semicolor_phase_e::exp_round_v)
        ++exp_events;
    };
    auto rep = opt_ns::color_graph_sdp_events<pv>(f, on, 5);
    auto erep = opt_ns::color_graph_sdp_exponential_events<pv>(f, 0, on, 5);
    MJZ_TEST_KERNELS_CHECK(pocs_events >= 1);
    MJZ_TEST_KERNELS_CHECK(exp_events >= 1);
    MJZ_TEST_KERNELS_CHECK(rep.count >= 2 && erep.count >= 2);
  }
}

// ---------- 8 . the ordering family ( optimize.hpp ) ----------
static void ordering_tests() {
  // the maximum cardinality search on the 4 - path : a valid mcs is a
  // permutation whose greedy coloring of a chordal graph is optimal (
  // pinned in the color tests ) ; here the exact pick sequence on a
  // small star : the center 0 with leaves 1..3 ( symmetric adjacency ) .
  {
    const std::vector<std::vector<uintlen_t>> rows{{1, 2, 3}, {0}, {0}, {0}};
    auto f = make_basic_forest<pv>(rows);
    const auto order = optimize_maximum_cardinality_search_ordering<pv>(f);
    MJZ_TEST_KERNELS_CHECK((order.size() == 4));
    // a permutation .
    std::vector<uintlen_t> sorted(order);
    std::ranges::sort(sorted);
    MJZ_TEST_KERNELS_CHECK((sorted == std::vector<uintlen_t>{0, 1, 2, 3}));
    // the mcs property : each pick maximizes the visited - neighbor
    // count among the unvisited ( ties by the initial order ) .
    std::vector<uint8_t> visited(4, 0);
    for (uintlen_t step = 0; step < 4; step++) {
      const uintlen_t pick = order[step];
      uintlen_t best_count{};
      for (uintlen_t v = 0; v < 4; v++) {
        if (visited[v])
          continue;
        uintlen_t count{};
        for (uintlen_t u : rows[v])
          count += visited[u];
        if (count > best_count) {
          best_count = count;
        }
      }
      // the pick 's visited - neighbor count is at least the best ( the
      // tie break may prefer a smaller id ) .
      uintlen_t pick_count{};
      for (uintlen_t u : rows[pick])
        pick_count += visited[u];
      MJZ_TEST_KERNELS_CHECK(pick_count >= best_count);
      visited[pick] = 1;
    }
  }
  // the bucket ordering : stable sort by ( key desc , position asc ) .
  // the graph must carry one row per key ( sz comes from the graph ) .
  {
    const std::vector<std::vector<uintlen_t>> rows{
        {1, 2}, {2}, {}, {0, 1, 2}, {}};
    auto f = make_basic_forest<pv>(rows);
    const std::vector<uintlen_t> keys{2, 1, 2, 0, 1};
    const auto order = optimize_maximum_bucket_ordering<pv>(
        f, std::views::iota(uintlen_t(0), uintlen_t(5)),
        [&](uintlen_t i) noexcept { return keys[i]; }, uintlen_t(2));
    MJZ_TEST_KERNELS_CHECK((order == std::vector<uintlen_t>{0, 2, 1, 4, 3}));
  }
  // the degree ordering : the same bucket sort keyed by out - degree .
  {
    const std::vector<std::vector<uintlen_t>> rows{{1, 2}, {2}, {}, {0, 1, 2}};
    auto f = make_basic_forest<pv>(rows);
    const auto order = optimize_maximum_degree_ordering<pv>(
        f, std::views::iota(uintlen_t(0), uintlen_t(4)));
    MJZ_TEST_KERNELS_CHECK((order == std::vector<uintlen_t>{3, 0, 1, 2}));
  }
  // the transformer ordering : the ids sorted by the transformer key .
  {
    const std::vector<uintlen_t> keys{5, 3, 3, 1};
    const auto order = optimize_transformer_ordering<pv>(
        4, [&](uintlen_t i) noexcept { return keys[i]; });
    MJZ_TEST_KERNELS_CHECK((order == std::vector<uintlen_t>{3, 1, 2, 0}));
    // the graph variant : the rows follow the new indices .
    const std::vector<std::vector<uintlen_t>> rows{{1}, {0}, {3}, {2}};
    auto f = make_basic_forest<pv>(rows);
    auto [order2, moved] = optimize_transformer_ordering_graph<pv>(
        f, [&](uintlen_t i) noexcept { return keys[i]; });
    MJZ_TEST_KERNELS_CHECK((order2 == std::vector<uintlen_t>{3, 1, 2, 0}));
    // node 3 ( key 1 ) becomes 0 , 1 ( key 3 ) becomes 1 , 2 stays 2 ,
    // 0 ( key 5 ) becomes 3 : the edges 1<->0 become 1<->3 , 3<->2
    // become 0<->2 .
    MJZ_TEST_KERNELS_CHECK(moved.node_count() == 4);
    MJZ_TEST_KERNELS_CHECK(moved.edge_count() == 4);
    {
      const std::vector<uintlen_t> row0{moved.range()[0].begin(),
                                        moved.range()[0].end()};
      const std::vector<uintlen_t> row3{moved.range()[3].begin(),
                                        moved.range()[3].end()};
      MJZ_TEST_KERNELS_CHECK((row0 == std::vector<uintlen_t>{2}));
      MJZ_TEST_KERNELS_CHECK((row3 == std::vector<uintlen_t>{1}));
    }
  }
}

// ---------- 9 . the checked constraints + the witness ----------
static void constraint_tests() {
  { // feasible : the greatest solution at 0 , the witness empty .
    const std::vector<std::vector<uintlen_t>> edges{{1}, {}, {}};
    auto f = make_basic_forest<pv>(edges);
    std::vector<uintlen_t> witness{};
    const auto bounds =
        calculate_difference_constraint_bounds_checked<pv, int64_t>(
            f, [](uintlen_t) noexcept { return int64_t(5); }, &witness);
    MJZ_TEST_KERNELS_CHECK(witness.empty());
    MJZ_TEST_KERNELS_CHECK((bounds == std::vector<int64_t>{0, 0, 0}));
  }
  { // the negative cycle : the checked variant hands the witness over .
    const std::vector<std::vector<uintlen_t>> edges{{1}, {0}};
    auto f = make_basic_forest<pv>(edges);
    std::vector<uintlen_t> witness{};
    const auto bounds =
        calculate_difference_constraint_bounds_checked<pv, int64_t>(
            f,
            [](uintlen_t edge) noexcept {
              return edge ? int64_t(-1) : int64_t(-2);
            },
            &witness);
    MJZ_TEST_KERNELS_CHECK(!witness.empty());
    MJZ_TEST_KERNELS_CHECK(witness.size() == 2);
    MJZ_TEST_KERNELS_CHECK(witness[0] != witness[1]);
    // the bounds keep the last relaxed values ( the witness flags the
    // infeasibility , the bounds are meaningless from then on ) .
    MJZ_TEST_KERNELS_CHECK(bounds.size() == 2);
  }
}

// ---------- 10 . the topological waves + the node -> scc map ----------
static void sequence_tests() {
  // the dag : 0 -> 1 , 0 -> 2 , 1 -> 3 , 2 -> 3 , 3 -> 4 . the waves
  // are the longest - path - from - a - source levels .
  {
    const std::vector<std::vector<uintlen_t>> rows{{1, 2}, {3}, {3}, {4}, {}};
    auto f = make_basic_forest<pv>(rows);
    auto waves = calculate_acyclic_graph_topological_sort_waves<pv>(f);
    // the brute levels .
    std::vector<uintlen_t> level(5, 0);
    for (bool changed = true; changed;) {
      changed = false;
      for (uintlen_t v = 0; v < 5; v++) {
        uintlen_t best = 0;
        for (uintlen_t u = 0; u < 5; u++)
          for (uintlen_t w : rows[u])
            if (w == v && level[u] + 1 > best)
              best = level[u] + 1;
        if (best > level[v]) {
          level[v] = best;
          changed = true;
        }
      }
    }
    MJZ_TEST_KERNELS_CHECK((level == std::vector<uintlen_t>{0, 1, 1, 2, 3}));
    // the wave rows group exactly by level .
    MJZ_TEST_KERNELS_CHECK(waves.node_count() == 4);
    std::vector<uintlen_t> seen{};
    uintlen_t wave_i = 0;
    for (auto &&row : waves.range()) {
      std::set<uintlen_t> want{};
      for (uintlen_t v = 0; v < 5; v++)
        if (level[v] == wave_i)
          want.insert(v);
      std::set<uintlen_t> got{row.begin(), row.end()};
      MJZ_TEST_KERNELS_CHECK(got == want);
      for (uintlen_t v : got)
        seen.push_back(v);
      wave_i++;
    }
    std::vector<uintlen_t> sorted(seen);
    std::ranges::sort(sorted);
    MJZ_TEST_KERNELS_CHECK((sorted == std::vector<uintlen_t>{0, 1, 2, 3, 4}));
  }
  // the node -> scc map : 0 <-> 1 ( a cycle ) , 1 -> 2 .
  {
    const std::vector<std::vector<uintlen_t>> rows{{1}, {0, 2}, {}};
    auto f = make_basic_forest<pv>(rows);
    auto sccs = calculate_strongly_connected_components<pv>(f);
    std::vector<uintlen_t> scc_of(3, uintlen_t(-1));
    node_to_scc_map<pv>(scc_of, sccs);
    MJZ_TEST_KERNELS_CHECK(scc_of[0] == scc_of[1]);
    MJZ_TEST_KERNELS_CHECK(scc_of[2] != scc_of[0]);
    // the map is a partition of the nodes over the component ids .
    std::set<uintlen_t> ids{scc_of[0], scc_of[2]};
    MJZ_TEST_KERNELS_CHECK(ids.size() == 2);
    MJZ_TEST_KERNELS_CHECK(*ids.begin() == 0 && *ids.rbegin() == 1);
  }
}

// ---------- 10b . the scc analysis family ( scc.hpp 's index / analysis
// faces ) + the csr joined_edge_range + the named-edge dedup knob ----------
static void scc_analysis_tests() {
  // the shared hand shape : 0 <-> 1 ( a cycle ) , 1 -> 2 -- the sccs are
  // { 2 } then { 0 , 1 } ( the reverse topological partial order ) , so
  // node -> scc reads { 1 , 1 , 0 } .
  const std::vector<std::vector<uintlen_t>> rows{{1}, {0, 2}, {}};
  auto f = make_basic_forest<pv>(rows);
  // ---- the with_index pair : the forest matches the plain face + the map
  // is the partition 's own labeling ----
  {
    auto [sccs, scc_of] =
        calculate_strongly_connected_components_with_index<pv>(f);
    auto plain = calculate_strongly_connected_components<pv>(f);
    MJZ_TEST_KERNELS_CHECK(sccs.node_count() == 2);
    MJZ_TEST_KERNELS_CHECK(sccs.edge_count() == plain.edge_count());
    std::vector<std::vector<uintlen_t>> got{}, want{};
    for (auto &&row : sccs.range())
      got.emplace_back(row.begin(), row.end());
    for (auto &&row : plain.range())
      want.emplace_back(row.begin(), row.end());
    MJZ_TEST_KERNELS_CHECK(got == want);
    MJZ_TEST_KERNELS_CHECK((scc_of == std::vector<uintlen_t>{1, 1, 0}));
    // the map is a partition of the nodes over the component ids .
    std::set<uintlen_t> ids{scc_of[0], scc_of[1], scc_of[2]};
    MJZ_TEST_KERNELS_CHECK(ids.size() == 2);
  }
  // ---- the mechanical analysis : row u lists the successor scc id of
  // every CROSSING edge whose source sits in u -- the parallel arcs
  // preserved , the intra-scc arcs dropped at the build ( the condensation
  // dag carries no self loops ) , the slot order the original edge order
  // ----
  {
    auto a = calculate_strongly_connected_components_analysis<pv>(f);
    MJZ_TEST_KERNELS_CHECK(a.dag_of_sccs.node_count() == 2);
    MJZ_TEST_KERNELS_CHECK(a.dag_of_sccs.edge_count() == 1);
    // row 0 ( the { 2 } component ) : no source edges . row 1 ( the
    // { 0 , 1 } component ) : the 1 -> 2 crossing alone survives ( the
    // 0 -> 1 / 1 -> 0 intra arcs drop at the build ) -- the scc id is
    // { 0 } in the original edge order .
    MJZ_TEST_KERNELS_CHECK(a.dag_of_sccs.range()[0].size() == 0);
    MJZ_TEST_KERNELS_CHECK(
        (std::vector<uintlen_t>(a.dag_of_sccs.range()[1].begin(),
                                a.dag_of_sccs.range()[1].end()) ==
         std::vector<uintlen_t>{0}));
  }
  // ---- the canonical canon analysis : the condensation DAG -- every row
  // sorted , duplicate-free , self-loop-free ----
  {
    auto a = calculate_strongly_connected_components_canon_analysis<pv>(f);
    MJZ_TEST_KERNELS_CHECK(a.dag_of_sccs.node_count() == 2);
    MJZ_TEST_KERNELS_CHECK(a.dag_of_sccs.edge_count() == 1);
    // the crossing edge only : row 1 = { 0 } .
    MJZ_TEST_KERNELS_CHECK(a.dag_of_sccs.range()[0].size() == 0);
    MJZ_TEST_KERNELS_CHECK(a.dag_of_sccs.range()[1].size() == 1 &&
                           a.dag_of_sccs.range()[1][0] == 0);
    // the csr invariant holds on the compacted dag .
    MJZ_TEST_KERNELS_CHECK(a.dag_of_sccs.invariant());
  }
  // ---- the all-intra shape : 0 -> 0 ( self loop ) , 0 -> 1 , 1 -> 2 ,
  // 2 -> 0 -- one component , every arc is intra-scc : the mechanical
  // row keeps nothing ( the crossings alone enter the dag ) , the
  // canonical row likewise ( all intra-scc ) ----
  {
    const std::vector<std::vector<uintlen_t>> r2{{0, 1}, {2}, {0}};
    auto f2 = make_basic_forest<pv>(r2);
    auto m = calculate_strongly_connected_components_analysis<pv>(f2);
    MJZ_TEST_KERNELS_CHECK(m.sccs.node_count() == 1);
    MJZ_TEST_KERNELS_CHECK(m.dag_of_sccs.node_count() == 1);
    MJZ_TEST_KERNELS_CHECK(m.dag_of_sccs.edge_count() == 0);
    MJZ_TEST_KERNELS_CHECK(m.dag_of_sccs.range()[0].size() == 0);
    auto c = calculate_strongly_connected_components_canon_analysis<pv>(f2);
    MJZ_TEST_KERNELS_CHECK(c.dag_of_sccs.edge_count() == 0);
    MJZ_TEST_KERNELS_CHECK(c.dag_of_sccs.range()[0].size() == 0);
    MJZ_TEST_KERNELS_CHECK(c.dag_of_sccs.invariant());
  }
  // ---- the parallel-arc shape : the two 0 -> 2 arcs cross the two
  // singleton components ( the parallel arcs of the condensation
  // multigraph ) -- the mechanical row keeps both , the canonical
  // collapses them ; the singleton sccs are { 2 } , { 0 } , { 1 } in the
  // reverse topological order ( scc ids : 2 -> 0 , 0 -> 1 , 1 -> 2 ) ----
  {
    const std::vector<std::vector<uintlen_t>> r3{{2, 2}, {0}, {}};
    auto f3 = make_basic_forest<pv>(r3);
    auto m = calculate_strongly_connected_components_analysis<pv>(f3);
    MJZ_TEST_KERNELS_CHECK(m.sccs.node_count() == 3);
    MJZ_TEST_KERNELS_CHECK(m.dag_of_sccs.edge_count() == 3);
    // the mechanical rows : row 1 ( node 0 's scc ) carries the two
    // parallel crossings { 0 , 0 } , row 2 ( node 1 's scc ) the single
    // 1 -> 0 crossing { 1 } .
    MJZ_TEST_KERNELS_CHECK(m.dag_of_sccs.range()[0].size() == 0);
    MJZ_TEST_KERNELS_CHECK(
        (std::vector<uintlen_t>(m.dag_of_sccs.range()[1].begin(),
                                m.dag_of_sccs.range()[1].end()) ==
         std::vector<uintlen_t>{0, 0}));
    MJZ_TEST_KERNELS_CHECK(
        (std::vector<uintlen_t>(m.dag_of_sccs.range()[2].begin(),
                                m.dag_of_sccs.range()[2].end()) ==
         std::vector<uintlen_t>{1}));
    auto c = calculate_strongly_connected_components_canon_analysis<pv>(f3);
    // the canonical rows : the parallel pair collapses to one entry .
    MJZ_TEST_KERNELS_CHECK(c.dag_of_sccs.edge_count() == 2);
    MJZ_TEST_KERNELS_CHECK(c.dag_of_sccs.range()[1].size() == 1 &&
                           c.dag_of_sccs.range()[1][0] == 0);
    MJZ_TEST_KERNELS_CHECK(c.dag_of_sccs.range()[2].size() == 1 &&
                           c.dag_of_sccs.range()[2][0] == 1);
    MJZ_TEST_KERNELS_CHECK(c.dag_of_sccs.invariant());
  }
  // ---- the empty graph ----
  {
    const std::vector<std::vector<uintlen_t>> r4{};
    auto f4 = make_basic_forest<pv>(r4);
    auto [sccs, scc_of] =
        calculate_strongly_connected_components_with_index<pv>(f4);
    MJZ_TEST_KERNELS_CHECK(sccs.node_count() == 0 && scc_of.empty());
    auto m = calculate_strongly_connected_components_analysis<pv>(f4);
    MJZ_TEST_KERNELS_CHECK(m.dag_of_sccs.node_count() == 0);
    MJZ_TEST_KERNELS_CHECK(m.dag_of_sccs.edge_count() == 0);
    auto c = calculate_strongly_connected_components_canon_analysis<pv>(f4);
    MJZ_TEST_KERNELS_CHECK(c.dag_of_sccs.node_count() == 0);
    MJZ_TEST_KERNELS_CHECK(c.dag_of_sccs.edge_count() == 0);
  }
  // ---- the compile-time KAT : the whole family runs inside the constant
  // evaluation ( the constexpr-vector trap -- the pipeline inside ONE
  // constexpr lambda , the scalar verdicts static_asserted out of it ) .
  // the shape carries the parallel pair 0 -> 2 twice -- the mechanical
  // row keeps BOTH crossings , the canonical collapses them , so the two
  // faces stay discriminated under the crossing-only contract ----
  {
    struct kat_t {
      uintlen_t mech_edges;
      uintlen_t canon_edges;
      uintlen_t scc_count;
      uintlen_t scc_of_2;
      bool map_is_partition;
    };
    constexpr auto kat = [&] {
      const std::vector<std::vector<uintlen_t>> r{{1, 2, 2}, {0, 3}, {}, {}};
      auto ff = make_basic_forest<pv>(r);
      auto a = calculate_strongly_connected_components_analysis<pv>(ff);
      auto c = calculate_strongly_connected_components_canon_analysis<pv>(ff);
      auto [sccs, scc_of] =
          calculate_strongly_connected_components_with_index<pv>(ff);
      return kat_t{a.dag_of_sccs.edge_count(), c.dag_of_sccs.edge_count(),
                   sccs.node_count(), scc_of[2],
                   scc_of[0] == scc_of[1] && scc_of[0] != scc_of[2] &&
                       scc_of[0] != scc_of[3]};
    }();
    static_assert(kat.mech_edges == uintlen_t(3));  // the mechanical dag
    static_assert(kat.canon_edges == uintlen_t(2)); // the canonical dag
    static_assert(kat.scc_count == uintlen_t(3));   // three components
    static_assert(kat.scc_of_2 == uintlen_t(1));    // node 2 sits in scc 1
    static_assert(kat.map_is_partition);
  }
  // ---- the joined_edge_range face : the flat edge_id_t walk equals the
  // per-row walks concatenated ( index = the global slot , from = the
  // owning row , to = the raw target ) ----
  {
    const std::vector<std::vector<uintlen_t>> r5{{1, 2}, {}, {0, 1, 2}};
    auto f5 = make_basic_forest<pv>(r5);
    std::vector<std::tuple<uintlen_t, uintlen_t, uintlen_t>> flat{};
    for (edge_id_t<pv> e : f5.joined_edge_range())
      flat.emplace_back(e.index, e.from, e.to);
    // the expected triples : row 0 owns the first two slots , row 2 the
    // last three ( the global slot = the row-major edge position ) .
    const std::vector<std::tuple<uintlen_t, uintlen_t, uintlen_t>> want{
        {0, 0, 1}, {1, 0, 2}, {2, 2, 0}, {3, 2, 1}, {4, 2, 2}};
    MJZ_TEST_KERNELS_CHECK(flat == want);
    // the empty graph : the flat walk is empty .
    const std::vector<std::vector<uintlen_t>> r6{};
    auto f6 = make_basic_forest<pv>(r6);
    uintlen_t count{};
    for (edge_id_t<pv> e MJZ_MAYBE_UNUSED : f6.joined_edge_range())
      ++count;
    MJZ_TEST_KERNELS_CHECK(count == 0);
  }
  // ---- the named-edge dedup knob : the parallel arcs collapse to the
  // LOWEST pair index ( the ( src , dest , index ) sort keeps it first )
  // , the dropped duplicates never fire the edge mapping , every
  // mentioned var stays a node ----
  {
    const std::vector<edge_id_t<pv>> pairs{
        {0, 5, 2}, {1, 5, 2}, {2, 5, 9}, {3, 2, 9}, {4, 5, 2}};
    std::set<uintlen_t> mapped_edges{};
    graph_from_sparse_id_edges_t<pv> g(
        pairs, [](edge_id_t<pv>) noexcept { return true; },
        [&](edge_id_t<pv> old_edge, edge_id_t<pv> new_edge) noexcept {
          mapped_edges.insert(old_edge.index * 1000 + new_edge.index);
        },
        [](uintlen_t, uintlen_t) noexcept {},
        /*remove_duplicate_edges=*/true);
    // the ( 5 , 2 ) triple collapses to pair index 0 ; ( 5 , 9 ) and
    // ( 2 , 9 ) stay : three edges , three nodes .
    MJZ_TEST_KERNELS_CHECK(g.graph.edge_count() == 3);
    MJZ_TEST_KERNELS_CHECK(g.graph.node_count() == 3);
    // only the kept pairs map ( the dropped duplicates never fire the
    // callback ) : pair 3 -> new 0 , pair 0 -> new 1 , pair 2 -> new 2 (
    // the kept sort is ( src , dest , index ) : ( 2 , 9 , 3 ) first , then
    // ( 5 , 2 , 0 ) , then ( 5 , 9 , 2 ) ) .
    MJZ_TEST_KERNELS_CHECK(
        (mapped_edges == std::set<uintlen_t>{3000, 1, 2002}));
    // the row of var 2 : the ( 2 , 9 ) edge . the rows of var 5 : the
    // deduped ( 5 , 2 ) + ( 5 , 9 ) .
    MJZ_TEST_KERNELS_CHECK(g.graph.range()[0].size() == 1);
    MJZ_TEST_KERNELS_CHECK(g.graph.range()[1].size() == 2);
    MJZ_TEST_KERNELS_CHECK(g.graph.range()[1][0] == 0);
    MJZ_TEST_KERNELS_CHECK(g.graph.range()[1][1] == 2);
    // the kept pair table : ( 2 , 9 , 3 ) , ( 5 , 2 , 0 ) , ( 5 , 9 , 2 ) .
    MJZ_TEST_KERNELS_CHECK(g.sorted_src_dest_pairs.size() == 3);
    MJZ_TEST_KERNELS_CHECK(g.sorted_src_dest_pairs[0].index == 3);
    MJZ_TEST_KERNELS_CHECK(g.sorted_src_dest_pairs[1].index == 0);
    MJZ_TEST_KERNELS_CHECK(g.sorted_src_dest_pairs[2].index == 2);
  }
}

// ---------- 11 . the var block calculators ( ssa.hpp ) ----------
static void ssa_var_tests() {
  // events : ( source , var , reads , writes ) per block .
  std::vector<std::vector<std::tuple<uintlen_t, uintlen_t, bool, bool>>> events(
      4);
  events[0].emplace_back(0, 0, false, true);  // var0 written
  events[0].emplace_back(1, 1, true, false);  // var1 read
  events[1].emplace_back(2, 0, true, false);  // var0 read
  events[1].emplace_back(3, 2, true, true);   // var2 read + written
  events[2].emplace_back(4, 1, true, true);   // var1 read + written
  events[3].emplace_back(5, 3, false, false); // var3 noop
  const uintlen_t var_count = 4;
  {
    auto reads = calculate_read_blocks_of_var<pv>(var_count, events);
    auto writes = calculate_write_blocks_of_var<pv>(var_count, events);
    auto noops = calculate_noop_blocks_of_var<pv>(var_count, events);
    auto rw = calculate_read_and_write_blocks_of_var<pv>(var_count, events);
    auto xor_ = calculate_read_xor_write_blocks_of_var<pv>(var_count, events);
    auto preds = calculate_pred_blocks_of_var<pv>(
        var_count, events, [](bool, bool) noexcept { return true; });
    MJZ_TEST_KERNELS_CHECK(reads.node_count() == var_count);
    // var0 : read in 1 . var1 : read in 0 and 2 . var2 : read in 1 .
    // var3 : nowhere .
    MJZ_TEST_KERNELS_CHECK(reads.edge_count() == 4);
    MJZ_TEST_KERNELS_CHECK(reads.range()[0].size() == 1);
    MJZ_TEST_KERNELS_CHECK(reads.range()[0][0] == 1);
    MJZ_TEST_KERNELS_CHECK(reads.range()[1].size() == 2);
    MJZ_TEST_KERNELS_CHECK(reads.range()[1][0] == 0);
    MJZ_TEST_KERNELS_CHECK(reads.range()[1][1] == 2);
    MJZ_TEST_KERNELS_CHECK(reads.range()[2].size() == 1);
    MJZ_TEST_KERNELS_CHECK(reads.range()[2][0] == 1);
    MJZ_TEST_KERNELS_CHECK(reads.range()[3].size() == 0);
    // var0 written in 0 , var2 written in 1 , var1 written in 2 .
    MJZ_TEST_KERNELS_CHECK(writes.edge_count() == 3);
    MJZ_TEST_KERNELS_CHECK(writes.range()[0][0] == 0);
    MJZ_TEST_KERNELS_CHECK(writes.range()[2][0] == 1);
    MJZ_TEST_KERNELS_CHECK(writes.range()[1][0] == 2);
    // the noop rows : var3 only .
    MJZ_TEST_KERNELS_CHECK(noops.edge_count() == 1);
    MJZ_TEST_KERNELS_CHECK(noops.range()[3][0] == 3);
    // the read - and - write : var1 in 2 , var2 in 1 .
    MJZ_TEST_KERNELS_CHECK(rw.edge_count() == 2);
    MJZ_TEST_KERNELS_CHECK(rw.range()[1][0] == 2);
    MJZ_TEST_KERNELS_CHECK(rw.range()[2][0] == 1);
    // the read - xor - write : only the pure reads and the pure writes
    // ( a read - AND - write event has read == write so it drops out ) :
    // var0 ( 0 w , 1 r ) , var1 ( 0 r only ) , var2 nowhere .
    MJZ_TEST_KERNELS_CHECK(xor_.edge_count() == 3);
    MJZ_TEST_KERNELS_CHECK(xor_.range()[0].size() == 2);
    MJZ_TEST_KERNELS_CHECK(xor_.range()[1].size() == 1);
    MJZ_TEST_KERNELS_CHECK(xor_.range()[2].size() == 0);
    MJZ_TEST_KERNELS_CHECK(xor_.range()[3].size() == 0);
    // the unfiltered pred rows : every event mentioning the var ( the
    // noop event included ) : 2 + 2 + 1 + 1 .
    MJZ_TEST_KERNELS_CHECK(preds.edge_count() == 6);
  }
}

// ---------- 12 . the disjoint set union ----------
static void dsu_tests() {
  disjoint_set_union_t<pv, std::vector<uintlen_t>> dsu{};
  dsu.parent_then_rank.resize(6);
  dsu.init(6);
  MJZ_TEST_KERNELS_CHECK(dsu.find_and_cache_root(0) == 0);
  // unite 0-1 , 2-3 , 1-3 ( a merge ) , 4-5 .
  MJZ_TEST_KERNELS_CHECK(dsu.find_and_unite_root(0, 1));
  MJZ_TEST_KERNELS_CHECK(dsu.find_and_unite_root(2, 3));
  MJZ_TEST_KERNELS_CHECK(dsu.find_and_unite_root(1, 3));
  MJZ_TEST_KERNELS_CHECK(!dsu.find_and_unite_root(0, 3)); // already one
  MJZ_TEST_KERNELS_CHECK(dsu.find_and_unite_root(4, 5));
  const std::vector<uintlen_t> roots{
      dsu.find_and_cache_root(0), dsu.find_and_cache_root(1),
      dsu.find_and_cache_root(2), dsu.find_and_cache_root(3),
      dsu.find_and_cache_root(4), dsu.find_and_cache_root(5)};
  MJZ_TEST_KERNELS_CHECK(roots[0] == roots[1]);
  MJZ_TEST_KERNELS_CHECK(roots[1] == roots[2]);
  MJZ_TEST_KERNELS_CHECK(roots[2] == roots[3]);
  MJZ_TEST_KERNELS_CHECK(roots[4] == roots[5]);
  MJZ_TEST_KERNELS_CHECK(roots[0] != roots[4]);
  // the is_united probe and the cached roots stay valid .
  MJZ_TEST_KERNELS_CHECK(dsu.is_united(roots[0], 5) == false);
  MJZ_TEST_KERNELS_CHECK(dsu.is_united(roots[0], 2) == true);
  // the rankless unite on a fresh dsu .
  {
    disjoint_set_union_t<pv, std::vector<uintlen_t>> d2{};
    d2.parent_then_rank.resize(3);
    d2.init(3);
    d2.rankless_find_and_unite_root(0, 1);
    d2.rankless_find_and_unite_root(1, 2);
    MJZ_TEST_KERNELS_CHECK(d2.find_and_cache_root(0) ==
                           d2.find_and_cache_root(2));
  }
}

// ---------- 13 . the shortest positive paths ( dijkstra.hpp ) ----------
static void dijkstra_tests() {
  // 0 -> 1 ( w1 ) , 0 -> 2 ( w5 ) , 1 -> 3 ( w1 ) , 2 -> 3 ( w1 ) .
  const std::vector<std::vector<uintlen_t>> rows{{1, 2}, {3}, {3}, {}, {3}};
  auto f = make_basic_forest<pv>(rows);
  const std::vector<uintlen_t> weights{1, 5, 1, 1, 7};
  auto [parents, dist] =
      calculate_shortest_positive_path_distanced<pv>(0, f, weights);
  const auto brute = brute_shortest(rows, weights, 0);
  for (uintlen_t v = 0; v < 4; v++)
    MJZ_TEST_KERNELS_CHECK(dist[v] == brute[v]);
  MJZ_TEST_KERNELS_CHECK(
      (brute == std::vector<uintlen_t>{0, 1, 5, 2, ~uintlen_t(0)}));
  // the parents follow the shortest tree : 3 via 1 ( not via 2 ) .
  MJZ_TEST_KERNELS_CHECK(parents[0] == uintlen_t(-1));
  MJZ_TEST_KERNELS_CHECK(parents[1] == 0);
  MJZ_TEST_KERNELS_CHECK(parents[2] == 0);
  MJZ_TEST_KERNELS_CHECK(parents[3] == 1);
  // the unreachable node 4 stays at the infinite distance .
  MJZ_TEST_KERNELS_CHECK(dist[4] == ~uintlen_t(0));
  // the parent - only wrapper .
  {
    const auto only_parents =
        calculate_shortest_positive_path<pv>(0, f, weights);
    MJZ_TEST_KERNELS_CHECK(only_parents == parents);
  }
}

// ---------- 14 . the bijective transforms ----------
static void bijective_tests() {
  // make_view_vector_range materializes any index range .
  {
    const auto v = make_view_vector_range<pv>(
        std::views::iota(uintlen_t(0), uintlen_t(4)) |
        std::views::transform([](uintlen_t i) noexcept { return i * 10; }));
    MJZ_TEST_KERNELS_CHECK((v == std::vector<uintlen_t>{0, 10, 20, 30}));
  }
  // the inverse permutation .
  {
    const std::vector<uintlen_t> perm{2, 0, 3, 1};
    const auto inv = range_bijective_inv<pv>(perm);
    MJZ_TEST_KERNELS_CHECK((inv == std::vector<uintlen_t>{1, 3, 0, 2}));
  }
  // the out - of - place reorder : ret [ i ] = data [ map [ i ] ] .
  {
    const std::vector<uintlen_t> map{1, 2, 0};
    const std::vector<uintlen_t> data{10, 20, 30};
    const auto out =
        make_reorder_bijective_transform_indices<pv>(map, data.begin());
    MJZ_TEST_KERNELS_CHECK((out == std::vector<uintlen_t>{20, 30, 10}));
    // the inverse direction .
    const auto inv_out =
        make_reorder_inv_bijective_transform_indices<pv>(map, data.begin());
    MJZ_TEST_KERNELS_CHECK((inv_out == std::vector<uintlen_t>{30, 10, 20}));
  }
  // the in - place reorder : data [ i ] < = data [ map [ i ] ] , the map
  // becomes the identity .
  {
    const std::vector<uintlen_t> want{20, 30, 10};
    std::vector<uintlen_t> map{1, 2, 0};
    std::vector<uintlen_t> data{10, 20, 30};
    reorder_range_bijective_transform_indices<pv>(map, data.begin());
    MJZ_TEST_KERNELS_CHECK(data == want);
    MJZ_TEST_KERNELS_CHECK((map == std::vector<uintlen_t>{0, 1, 2}));
  }
  // the iterator flavour : the map carries iterators into mutable data .
  {
    std::vector<uintlen_t> data{10, 20, 30};
    uintlen_t *base = data.data();
    std::vector<uintlen_t *> map{base + 1, base + 2, base + 0};
    reorder_range_bijective_transform_iterators(map, base);
    MJZ_TEST_KERNELS_CHECK((data == std::vector<uintlen_t>{20, 30, 10}));
    for (uintlen_t i = 0; i < 3; i++)
      MJZ_TEST_KERNELS_CHECK(map[size_t(i)] == base + i);
  }
  // the original order transform view : a piped adaptor , i -> transform [ i ]
  // .
  {
    const std::vector<uintlen_t> transform{7, 5, 6};
    const auto view = std::views::iota(uintlen_t(0), uintlen_t(3)) |
                      original_order_transform<pv>(transform);
    std::vector<uintlen_t> got{};
    for (uintlen_t x : view)
      got.push_back(x);
    MJZ_TEST_KERNELS_CHECK((got == std::vector<uintlen_t>{7, 5, 6}));
  }
}

static void idfex_tests() {
  // the author 's idf experiment ( idfex.hpp ) : the condensed iterated-df
  // faces over the df-graph 's canon condensation + the push_heap /
  // pop_heap priority queue , the scc_has_cycle emission bit . the hand
  // df shape : 0 <-> 1 ( a 2-cycle ) , 1 -> 2 ( crossing ) , 2 -> 2 ( the
  // self loop of a loop header ) , 2 -> 3 ( crossing ) -- the sccs are
  // { 3 } / { 2 } / { 0 , 1 } ( the reverse topological partial order ,
  // ids walk DOWN the dag rows ) , has_cycle reads { 0 , 1 , 1 } , the
  // dag rows are { } / { 0 } / { 1 } .
  const std::vector<std::vector<uintlen_t>> rows{{1}, {0, 2}, {2, 3}, {}};
  auto df = make_basic_forest<pv>(rows);
  // ---- the condensation the experiment rides ----
  auto an = calculate_strongly_connected_components_canon_analysis<pv>(df);
  MJZ_TEST_KERNELS_CHECK(an.sccs.node_count() == 3);
  MJZ_TEST_KERNELS_CHECK((std::vector<uintlen_t>(an.sccs.range()[0].begin(),
                                                 an.sccs.range()[0].end()) ==
                          std::vector<uintlen_t>{3}));
  MJZ_TEST_KERNELS_CHECK((std::vector<uintlen_t>(an.sccs.range()[1].begin(),
                                                 an.sccs.range()[1].end()) ==
                          std::vector<uintlen_t>{2}));
  MJZ_TEST_KERNELS_CHECK((std::vector<uintlen_t>(an.sccs.range()[2].begin(),
                                                 an.sccs.range()[2].end()) ==
                          std::vector<uintlen_t>{0, 1}));
  MJZ_TEST_KERNELS_CHECK(!an.scc_has_cycle[0] && an.scc_has_cycle[1] &&
                         an.scc_has_cycle[2]);
  MJZ_TEST_KERNELS_CHECK(an.dag_of_sccs.edge_count() == 2);
  MJZ_TEST_KERNELS_CHECK(an.dag_of_sccs.range()[0].size() == 0);
  MJZ_TEST_KERNELS_CHECK(an.dag_of_sccs.range()[1].size() == 1 &&
                         an.dag_of_sccs.range()[1][0] == 0);
  MJZ_TEST_KERNELS_CHECK(an.dag_of_sccs.range()[2].size() == 1 &&
                         an.dag_of_sccs.range()[2][0] == 1);
  // ---- the experiment vs the plain kernel : the member SET is the
  // contract ( the emission orders differ , the sets must not ) . the
  // buffer discipline : the collected idfscc.hpp dropped the heap arena
  // ( the pq verdict rode : the reads are the fifo 's ) -- ONE buf of
  // scc-count words , the marks + the packed zero-out records in the
  // same words , reused across every ride , all-zero after every ride .
  std::vector<uintlen_t> buf(2 * 4, 0);
  auto ride_ = [&](const std::vector<uintlen_t> &defs,
                   std::vector<uintlen_t> &got) {
    got.clear();
    const uintlen_t emissions =
        calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked_scc_condensed<
            pv>(buf, an, defs, [&](uintlen_t scc, uintlen_t) noexcept {
          for (uintlen_t m : an.sccs.range()[scc])
            got.push_back(m);
        });
    return emissions;
  };
  auto set_of_ = [](std::vector<uintlen_t> v) {
    std::ranges::sort(v);
    return v;
  };
  {
    // the seed inside the 2-cycle : the cycle bit emits the whole scc ,
    // the condensation walk drains the rest ( 3 scc emissions , the
    // members 0 1 2 3 ) .
    std::vector<uintlen_t> got{};
    MJZ_TEST_KERNELS_CHECK(ride_({0}, got) == 3);
    MJZ_TEST_KERNELS_CHECK(
        (set_of_(got) == std::vector<uintlen_t>{0, 1, 2, 3}));
    for (uintlen_t w : std::span(buf).first(4))
      MJZ_TEST_KERNELS_CHECK(w == 0);
  }
  {
    // the seed on the self-looped header : its own scc emitted ( the
    // cycle bit ) + the downstream ( 2 emissions , the members 2 3 ) .
    std::vector<uintlen_t> got{};
    MJZ_TEST_KERNELS_CHECK(ride_({2}, got) == 2);
    MJZ_TEST_KERNELS_CHECK((set_of_(got) == std::vector<uintlen_t>{2, 3}));
    for (uintlen_t w : std::span(buf).first(4))
      MJZ_TEST_KERNELS_CHECK(w == 0);
  }
  {
    // the seed on the acyclic sink + the junk seed + the empty def row :
    // nothing emitted ( the junk drops at the seed-mapping guard , the
    // family 's own tolerance ) .
    std::vector<uintlen_t> got{};
    MJZ_TEST_KERNELS_CHECK(ride_({3}, got) == 0);
    MJZ_TEST_KERNELS_CHECK(got.empty());
    MJZ_TEST_KERNELS_CHECK(ride_({uintlen_t(-1)}, got) == 0);
    MJZ_TEST_KERNELS_CHECK(got.empty());
    MJZ_TEST_KERNELS_CHECK(ride_({}, got) == 0);
    MJZ_TEST_KERNELS_CHECK(got.empty());
  }
  {
    // the plain kernel agrees on the same rides ( the oracle twin ) .
    for (auto defs :
         {std::vector<uintlen_t>{0}, std::vector<uintlen_t>{2},
          std::vector<uintlen_t>{3}, std::vector<uintlen_t>{uintlen_t(-1)}}) {
      std::vector<uintlen_t> want{};
      calculate_iterated_dominance_frontiers_given_dominance_frontiers_callbacked<
          pv>(
          std::vector<uintlen_t>(4), df, defs,
          [&](uintlen_t node, uintlen_t) noexcept { want.push_back(node); });
      std::vector<uintlen_t> got{};
      ride_(defs, got);
      MJZ_TEST_KERNELS_CHECK(set_of_(got) == set_of_(want));
    }
  }
  // ---- the caller faces : the blocks-of-phis pair against the plain
  // family on the same write rows ( the rows compare as sets -- the
  // discovery order vs the scc-grouped order ) ----
  auto wr =
      make_basic_forest<pv>(std::vector<std::vector<uintlen_t>>{{0}, {2}, {3}});
  auto plain =
      calculate_blocks_of_phis<pv>(df, wr, make_edgeless_view_of<pv>(wr));
  auto exp = calculate_blocks_of_phis_scc_condensed<pv>(
      df, wr, make_edgeless_view_of<pv>(wr));
  MJZ_TEST_KERNELS_CHECK(exp.edge_count() == plain.edge_count());
  for (uintlen_t v = 0; v < 3; ++v) {
    MJZ_TEST_KERNELS_CHECK(
        set_of_(std::vector<uintlen_t>(plain.range()[v].begin(),
                                       plain.range()[v].end())) ==
        set_of_(std::vector<uintlen_t>(exp.range()[v].begin(),
                                       exp.range()[v].end())));
  }
  // ---- the inverted face : the phis-of-block rows pinned verbatim
  // ( var 0 reaches blocks 0 1 2 3 , var 1 reaches 2 3 , var 2 nothing )
  // ----
  auto pin = calculate_phis_of_block<pv>(df, wr, make_edgeless_view_of<pv>(wr));
  auto pexp = calculate_phis_of_block_scc_condensed<pv>(
      df, wr, make_edgeless_view_of<pv>(wr));
  MJZ_TEST_KERNELS_CHECK(pexp.edge_count() == pin.edge_count());
  MJZ_TEST_KERNELS_CHECK(
      (std::vector<uintlen_t>(pexp.range()[0].begin(), pexp.range()[0].end()) ==
       std::vector<uintlen_t>{0}));
  MJZ_TEST_KERNELS_CHECK(
      (std::vector<uintlen_t>(pexp.range()[1].begin(), pexp.range()[1].end()) ==
       std::vector<uintlen_t>{0}));
  MJZ_TEST_KERNELS_CHECK(
      (std::vector<uintlen_t>(pexp.range()[2].begin(), pexp.range()[2].end()) ==
       std::vector<uintlen_t>{0, 1}));
  MJZ_TEST_KERNELS_CHECK(
      (std::vector<uintlen_t>(pexp.range()[3].begin(), pexp.range()[3].end()) ==
       std::vector<uintlen_t>{0, 1}));
}

// the dominance-frontier definition oracle ( the forward form ) : v is
// in DF ( d ) iff d dominates some pred of v while d does not STRICTLY
// dominate v . only called on fully-reachable shapes ( the -1 blocks
// dominate nothing beyond themselves -- the kernel 's exact row for
// them is the direct-call twin 's business , not the definition 's ) .
static std::vector<std::set<uintlen_t>>
brute_frontiers_def(const std::vector<std::vector<uintlen_t>> &succ_rows,
                    const std::vector<uintlen_t> &idoms) {
  const uintlen_t n = uintlen_t(succ_rows.size());
  std::vector<std::vector<uintlen_t>> preds(n);
  for (uintlen_t u = 0; u < n; ++u)
    for (uintlen_t v : succ_rows[u])
      if (v < n)
        preds[v].push_back(u);
  std::vector<std::set<uintlen_t>> df(n);
  for (uintlen_t d = 0; d < n; ++d)
    for (uintlen_t v = 0; v < n; ++v) {
      bool dom_pred = false;
      for (uintlen_t p : preds[v])
        if (chain_dominates(idoms, d, p)) {
          dom_pred = true;
          break;
        }
      const bool strict_v = d != v && chain_dominates(idoms, d, v);
      if (dom_pred && !strict_v)
        df[d].insert(v);
    }
  return df;
}

// the natural-loop definition oracle : per back edge u -> h ( h
// dominating u ) the flood of everything that reaches u without
// passing h , h pre-seeded . the member SET is the contract ( the row
// 's [ header , the back-edge sources , the rest ] order is the kernel
// 's own ) .
static std::map<uintlen_t, std::set<uintlen_t>>
brute_natural_loops_def(const std::vector<std::vector<uintlen_t>> &succ_rows,
                        const std::vector<uintlen_t> &idoms) {
  const uintlen_t n = uintlen_t(succ_rows.size());
  std::vector<std::vector<uintlen_t>> preds(n);
  for (uintlen_t u = 0; u < n; ++u)
    for (uintlen_t v : succ_rows[u])
      if (v < n)
        preds[v].push_back(u);
  std::map<uintlen_t, std::set<uintlen_t>> loops{};
  for (uintlen_t u = 0; u < n; ++u)
    for (uintlen_t h : succ_rows[u]) {
      if (h >= n || !chain_dominates(idoms, h, u))
        continue; // not a back edge
      // the textbook seed : h first , u only when it is not h ( a
      // self-loop 's loop is the header alone -- re-seeding u would
      // flood the header 's OUTSIDE preds in , the s88 fuzz catch ) .
      std::set<uintlen_t> members{h};
      std::vector<uintlen_t> stack{};
      if (u != h && members.insert(u).second)
        stack.push_back(u);
      while (!stack.empty()) {
        const uintlen_t x = stack.back();
        stack.pop_back();
        // THE KERNEL 'S OWN CONTRACT : the flood walks only preds the
        // header DOMINATES ( the interval filter inside the kernel ) --
        // the pure textbook definition would admit an unreachable
        // outside pred hanging into the loop region ( the s88 catch ) .
        for (uintlen_t p : preds[x])
          if (chain_dominates(idoms, h, p) && members.insert(p).second)
            stack.push_back(p);
      }
      auto &row = loops[h];
      row.insert(members.begin(), members.end());
    }
  return loops;
}

static void analysis_pipeline_tests() {
  // THE SIMPLE ANALYSIS PIPELINE ( analysis_pipeline.hpp ) : the
  // one-call analysis bundle -- preds inverse , idoms , dominator
  // forest , dominance intervals , natural loops + the nesting ranks ,
  // dominance frontiers -- pinned three ways : the DELEGATION IDENTITY
  // ( every member equals the direct kernel call , the chain stated
  // once must not drift ) , the brute oracles ( the remove-a-node
  // idoms , the definition frontiers , the flood loops , the idom
  // -chain containment ) , and the hand shapes ( the loop ladder , the
  // unreachable , the entries pair , the degenerates ) .
  const std::vector<std::vector<uintlen_t>> rows{{1}, {2, 3}, {1}, {}};
  auto succs = make_basic_forest<pv>(rows);
  auto pipeline = run_analysis_pipeline_from_entry<pv>(succs, 0);
  const auto &P = pipeline;
  // the CSR pair equality ( the forest carries no operator== -- the
  // member rows compare as vectors ) .
  auto forest_eq_ = [](const auto &a, const auto &b) {
    return a.node_count() == b.node_count() &&
           a.edge_count() == b.edge_count() && a.nodes_index == b.nodes_index &&
           a.edges == b.edges;
  };
  // ---- the delegation identity : every member == the direct call ----
  {
    auto preds = succs.make_inv(uintlen_t(rows.size()));
    MJZ_TEST_KERNELS_CHECK(P.node_count == uintlen_t(rows.size()));
    MJZ_TEST_KERNELS_CHECK(forest_eq_(P.preds_of_node, preds));
    MJZ_TEST_KERNELS_CHECK(
        P.idoms_of_node ==
        calculate_dominators_from_entry<pv>(0, succs, preds));
    MJZ_TEST_KERNELS_CHECK(forest_eq_(
        P.dominator_forest,
        make_dominator_forest_given_dominators<pv>(P.idoms_of_node)));
    auto iv = calculate_dominance_intervals_given_dominators_and_forest<pv>(
        P.dominator_forest, P.idoms_of_node);
    MJZ_TEST_KERNELS_CHECK(P.dominance_interval_begin == iv.first);
    MJZ_TEST_KERNELS_CHECK(P.dominance_interval_end == iv.second);
    MJZ_TEST_KERNELS_CHECK(forest_eq_(
        P.natural_loops,
        calculate_natural_loops_with_header_given_dominance_intervals<pv>(
            P.dominance_interval_begin, P.dominance_interval_end, preds,
            true)));
    std::vector<uintlen_t> inner(rows.size(), uintlen_t(-1)),
        outer(rows.size(), 0), nest(rows.size(), 0);
    calculate_nesting_of_natural_loop_headers<pv>(P.natural_loops, inner, outer,
                                                  nest);
    MJZ_TEST_KERNELS_CHECK(P.inner_most_loop_of_node == inner);
    MJZ_TEST_KERNELS_CHECK(P.outer_most_loop_of_loop == outer);
    MJZ_TEST_KERNELS_CHECK(P.nest_of_loop == nest);
    MJZ_TEST_KERNELS_CHECK(
        forest_eq_(P.dominance_frontiers,
                   calculate_dominance_frontiers_given_dominators<pv>(
                       P.idoms_of_node, preds)));
  }
  // ---- the brute oracles on the same shape ----
  {
    MJZ_TEST_KERNELS_CHECK(P.idoms_of_node == brute_idoms(rows, 0));
    const auto df = brute_frontiers_def(rows, P.idoms_of_node);
    for (uintlen_t d = 0; d < rows.size(); ++d) {
      std::set<uintlen_t> row{P.dominance_frontiers.range()[d].begin(),
                              P.dominance_frontiers.range()[d].end()};
      MJZ_TEST_KERNELS_CHECK(row == df[d]);
    }
    const auto loops = brute_natural_loops_def(rows, P.idoms_of_node);
    uintlen_t nonempty_rows{};
    for (uintlen_t h = 0; h < rows.size(); ++h)
      nonempty_rows += uintlen_t(P.natural_loops.range()[h].size() != 0);
    MJZ_TEST_KERNELS_CHECK(uintlen_t(loops.size()) == nonempty_rows);
    for (const auto &[header, members] : loops) {
      std::set<uintlen_t> row{P.natural_loops.range()[header].begin(),
                              P.natural_loops.range()[header].end()};
      MJZ_TEST_KERNELS_CHECK(row == members);
      MJZ_TEST_KERNELS_CHECK(P.inner_most_loop_of_node[header] == header);
    }
    // the interval containment == the idom-chain dominance ( every
    // ordered pair , the reflexive case included ) .
    for (uintlen_t d = 0; d < rows.size(); ++d)
      for (uintlen_t s = 0; s < rows.size(); ++s) {
        const bool interval =
            P.dominance_interval_begin[d] != 0 &&
            P.dominance_interval_begin[s] != 0 &&
            P.dominance_interval_begin[d] <= P.dominance_interval_begin[s] &&
            P.dominance_interval_end[d] >= P.dominance_interval_end[s];
        MJZ_TEST_KERNELS_CHECK(interval ==
                               chain_dominates(P.idoms_of_node, d, s));
      }
    // the hand pins : the loop ladder 0 -> 1 -> { 2 , 3 } , 2 -> 1 (
    // the back edge ) -- idoms 0 0 1 1 , the loop row [ 1 , 2 ] , DF (
    // 2 ) = DF ( 1 ) = { 1 } ( the header carries ITSELF : 1 dominates
    // 2 , a pred of 1 , without strictly dominating 1 ) , DF ( 0 ) =
    // DF ( 3 ) = { } .
    MJZ_TEST_KERNELS_CHECK(
        (P.idoms_of_node == std::vector<uintlen_t>{0, 0, 1, 1}));
    uintlen_t loop_rows{};
    for (uintlen_t h = 0; h < rows.size(); ++h)
      loop_rows += uintlen_t(P.natural_loops.range()[h].size() != 0);
    MJZ_TEST_KERNELS_CHECK(loop_rows == 1);
    MJZ_TEST_KERNELS_CHECK(
        (std::vector<uintlen_t>(P.natural_loops.range()[1].begin(),
                                P.natural_loops.range()[1].end()) ==
         std::vector<uintlen_t>{1, 2}));
    MJZ_TEST_KERNELS_CHECK(
        P.inner_most_loop_of_node ==
        (std::vector<uintlen_t>{uintlen_t(-1), 1, 1, uintlen_t(-1)}));
    for (uintlen_t d : {uintlen_t(0), uintlen_t(3)})
      MJZ_TEST_KERNELS_CHECK(P.dominance_frontiers.range()[d].size() == 0);
    for (uintlen_t d : {uintlen_t(1), uintlen_t(2)})
      MJZ_TEST_KERNELS_CHECK(P.dominance_frontiers.range()[d].size() == 1 &&
                             P.dominance_frontiers.range()[d][0] == 1);
  }
  // ---- the entries pair : the single-entry agreement + the
  // multi-entry + unreachable contract ----
  {
    const auto multi = run_analysis_pipeline_from_entries<pv>(
        succs, std::vector<uintlen_t>{0});
    MJZ_TEST_KERNELS_CHECK(multi.idoms_of_node == P.idoms_of_node);
    MJZ_TEST_KERNELS_CHECK(forest_eq_(multi.preds_of_node, P.preds_of_node));
    MJZ_TEST_KERNELS_CHECK(
        forest_eq_(multi.dominance_frontiers, P.dominance_frontiers));
    // the unreachable node ( 3 has no preds ) : idom -1 under both
    // faces , the interval timed as its OWN isolated root ( the -1
    // branch of the interval kernel -- a tight singleton pair , the
    // containment oracle above already pinned its semantics ) .
    const std::vector<std::vector<uintlen_t>> rows2{{1}, {2}, {1}, {}};
    auto succs2 = make_basic_forest<pv>(rows2);
    const auto single2 = run_analysis_pipeline_from_entry<pv>(succs2, 0);
    MJZ_TEST_KERNELS_CHECK(single2.idoms_of_node[3] == uintlen_t(-1));
    MJZ_TEST_KERNELS_CHECK(single2.dominance_interval_begin[3] != 0);
    MJZ_TEST_KERNELS_CHECK(single2.dominance_interval_end[3] != 0);
    const auto multi2 = run_analysis_pipeline_from_entries<pv>(
        succs2, std::vector<uintlen_t>{0});
    MJZ_TEST_KERNELS_CHECK(multi2.idoms_of_node == single2.idoms_of_node);
    MJZ_TEST_KERNELS_CHECK(multi2.dominance_interval_begin ==
                           single2.dominance_interval_begin);
    // the second entry makes 3 reachable and self-idomed ; 1 and 2
    // still ride the 0 -> 1 chain ( the synthetic root folds back
    // into the self-idom of each entry ) .
    const auto two = run_analysis_pipeline_from_entries<pv>(
        succs2, std::vector<uintlen_t>{0, 3});
    MJZ_TEST_KERNELS_CHECK(
        (two.idoms_of_node == std::vector<uintlen_t>{0, 0, 1, 3}));
    MJZ_TEST_KERNELS_CHECK(two.dominance_interval_begin[3] != 0);
  }
  // ---- the degenerates : the empty graph , the single node , the
  // self-loop singleton ----
  {
    const auto empty = run_analysis_pipeline_from_entry<pv>(
        make_basic_forest<pv>(std::vector<std::vector<uintlen_t>>{}), 0);
    MJZ_TEST_KERNELS_CHECK(empty.node_count == 0);
    MJZ_TEST_KERNELS_CHECK(empty.idoms_of_node.empty());
    MJZ_TEST_KERNELS_CHECK(empty.dominance_frontiers.node_count() == 0);
    const std::vector<std::vector<uintlen_t>> one{{}};
    const auto solo =
        run_analysis_pipeline_from_entry<pv>(make_basic_forest<pv>(one), 0);
    MJZ_TEST_KERNELS_CHECK((solo.idoms_of_node == std::vector<uintlen_t>{0}));
    MJZ_TEST_KERNELS_CHECK(solo.dominance_frontiers.node_count() == 1 &&
                           solo.dominance_frontiers.edge_count() == 0);
    MJZ_TEST_KERNELS_CHECK(solo.natural_loops.edge_count() == 0);
    const std::vector<std::vector<uintlen_t>> selfloop{{0}};
    const auto selfed = run_analysis_pipeline_from_entry<pv>(
        make_basic_forest<pv>(selfloop), 0);
    MJZ_TEST_KERNELS_CHECK((selfed.idoms_of_node == std::vector<uintlen_t>{0}));
    MJZ_TEST_KERNELS_CHECK(selfed.natural_loops.node_count() == 1);
    {
      std::set<uintlen_t> row{selfed.natural_loops.range()[0].begin(),
                              selfed.natural_loops.range()[0].end()};
      MJZ_TEST_KERNELS_CHECK(row == std::set<uintlen_t>{0});
    }
    MJZ_TEST_KERNELS_CHECK(selfed.inner_most_loop_of_node[0] == 0);
  }
}

inline int run_graph_kernels_test_impl() {
  fails = 0;
  bfs_tests();
  dfs_tests();
  unreducible_tests();
  dominator_tests();
  frontier_tests();
  loop_tests();
  color_tests();
  semicolor_tests();
  ordering_tests();
  constraint_tests();
  sequence_tests();
  scc_analysis_tests();
  idfex_tests();
  analysis_pipeline_tests();
  ssa_var_tests();
  dsu_tests();
  dijkstra_tests();
  bijective_tests();
  if (fails) {
    std::printf("graph_kernels_test : %d FAILS\n", fails);
    return 1;
  }
  std::printf("graph_kernels_test : ALL PASSED\n");
  return 0;
}

} // namespace graph_kernels_test_detail_ns

inline int run_graph_kernels_test() {
  return graph_kernels_test_detail_ns::run_graph_kernels_test_impl();
}

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face .
// the historical run_* spellings stay ( the callers keep compiling ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_kernels_test(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_graph_kernels_test();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_kernels_test_FILE_
