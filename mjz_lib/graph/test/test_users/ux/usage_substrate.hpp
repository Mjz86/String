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
// UX substrate for mjz_lib/graph/base.hpp + mjz_lib/graph/csr.hpp (Task 1-a).
// Written by a contextless first-time user from the headers alone.
// All functions inline; entry: ux_substrate() -> number of FAILED checks.
#ifndef MJZ_UX_USAGE_SUBSTRATE_HPP_
#define MJZ_UX_USAGE_SUBSTRATE_HPP_

#include "../../../base.hpp" // true relative path from mjz_lib/test_users/ux/
#include "../../../csr.hpp"  // (pulls base.hpp itself, too)

inline int ux_substrate() {
  using namespace mjz::graph_ns;
  using mjz::basic_index_range_t; // NOT in graph_ns! lives in mjz via ring.hpp
  using u_t = mjz::graph_ns::uintlen_t;
  using ver_t = mjz::graph_ns::version_t;

  unsigned n_pass = 0, n_fail = 0, n_total = 0;
  auto ck = [&](bool ok, const char *what) {
    ++n_total;
    if (ok) {
      ++n_pass;
      std::printf("[PASS] check %u: %s\n", n_total, what);
    } else {
      ++n_fail;
      std::printf("[FAIL] check %u: %s\n", n_total, what);
    }
  };

  // ================= base.hpp =================
  // ---- range_bijective_inv (base.hpp:82) ----
  {
    std::vector<u_t> perm{2, 0, 1};
    auto inv = range_bijective_inv(perm);
    ck(inv.size() == 3 && inv[0] == 1 && inv[1] == 2 && inv[2] == 0,
       "base: range_bijective_inv inverts a permutation");
    std::vector<u_t> holes{2, u_t(-1), 0};
    auto inv2 = range_bijective_inv<ver_t{}>(holes); // explicit version arg
    ck(inv2.size() == 3 && inv2[0] == 2 && inv2[1] == u_t(-1) && inv2[2] == 0,
       "base: range_bijective_inv skips -1 holes (explicit <version_t{}>)");
    auto inv3 = range_bijective_inv(std::vector<u_t>{});
    ck(inv3.empty(), "base: range_bijective_inv on empty range");
  }
  // ---- make_view_vector_range / to_index_vec / make_index_vector_range
  // (base.hpp:95-140) ----
  {
    std::vector<u_t> v{9};
    std::vector<u_t> src{1, 2};
    u_t old = make_view_vector_range(v, src);
    ck(old == 1 && v.size() == 3 && v[1] == 1 && v[2] == 2,
       "base: make_view_vector_range(vec&, range) appends, returns old size");
    auto v2 = make_view_vector_range(src);
    ck(v2.size() == 2 && v2[0] == 1 && v2[1] == 2,
       "base: make_view_vector_range(range) -> vector");
    std::array<u_t, 2> arr{7u, 8u};
    auto iv = to_index_vec(arr);
    ck(iv.size() == 2 && iv[0] == 7 && iv[1] == 8,
       "base: to_index_vec from std::array");
    auto mv = make_index_vector_range(3);
    ck(mv.size() == 3 && mv[0] == 0 && mv[1] == 1 && mv[2] == 2,
       "base: make_index_vector_range(3) -> [0,1,2]");
  }
  // ---- is_superset_interval_of_fn (base.hpp:141) ----
  // pitfall found by FAIL: begin==0 is the "empty interval" sentinel, so an
  // interval legitimately starting at 0 reads as empty; use nonzero begins.
  {
    std::vector<u_t> begins{1, 2, 5, 0};
    std::vector<u_t> ends{10, 3, 6, 0};
    auto sup = is_superset_interval_of_fn(begins, ends);
    ck(sup(0, 1) && sup(0, 2) && !sup(1, 0) && !sup(2, 1) && !sup(0, 3) &&
           !sup(3, 0),
       "base: is_superset_interval_of_fn containment + begin==0 sentinel "
       "guard");
  }
  // ---- basic_iota_forest_t (base.hpp:156) ----
  {
    basic_iota_forest_t<ver_t{}> bif{};
    bif.edges_index = basic_index_range_t<ver_t{}>{.i = 2, .n = 5};
    bif.nodes_index_index = basic_index_range_t<ver_t{}>{.i = 0, .n = 3};
    ck(bif.edges_index.i == 2 && bif.edges_index.n == 5 &&
           bif.nodes_index_index.i == 0 && bif.nodes_index_index.n == 3,
       "base: basic_iota_forest_t aggregate + basic_index_range_t .i/.n "
       "fields");
  }
  // ---- word_call_stack_t (base.hpp:164) ----
  {
    u_t buf[16] = {};
    word_call_stack_t<u_t *> st{};
    st.data = buf;
    ck(!st.has_data() && !st.has_frame(),
       "base: word_call_stack_t empty state");
    st.push(5);
    st.push(7);
    ck(st.pop() == 7 && st.pop() == 5 && st.stack_pointer == 0,
       "base: word_call_stack_t push/pop LIFO");
    u_t r1 = st.sized_push(2);
    st.word(0) = 10;
    st.word(1) = 20;
    u_t r2 = st.sized_pop(2);
    ck(r1 == 0 && r2 == 0 && st.word(0) == 10 && st.word(1) == 20,
       "base: word_call_stack_t sized_push/sized_pop + word rw");
    st.push(5);
    st.push(7);                // buf[0]=5 buf[1]=7 sp=2
    u_t fr = st.push_frame(2); // saves base, sp: 2->3->5, base=3
    ck(fr == 0 && st.frame_size() == 2 && st.has_frame(),
       "base: word_call_stack_t push_frame rel offset + frame_size");
    st.frame_word(0) = 30;
    st.frame_word(1) = 40;
    st.push(9); // sp=6
    ck(st.frame_size() == 3,
       "base: word_call_stack_t frame_size counts pushes");
    st.pop_frame();
    ck(st.base_pointer == 0 && st.stack_pointer == 2,
       "base: word_call_stack_t pop_frame restores stack");
    ck(st.pop() == 7 && st.pop() == 5,
       "base: word_call_stack_t data survives frame roundtrip");
    struct two_refs_t {
      u_t &a;
      u_t &b;
    };
    two_refs_t o = st.push_object<two_refs_t>();
    o.a = 111;
    o.b = 222;
    two_refs_t back = st.pop_object<two_refs_t>();
    ck(back.a == 111 && back.b == 222,
       "base: word_call_stack_t push_object/pop_object reference roundtrip");
    st.push_frame(4);
    ck(st.remain_frame_size<two_refs_t>() == 2,
       "base: word_call_stack_t remain_frame_size inside frame");
    st.pop_frame();
    word_call_stack_t<u_t *> st2{};
    st2.data = buf;
    st2.push(3);       // sp=1
    st2.push_frame(1); // sp=3, base=2
    ck(st2.abs_sized_push(1) == 3 && st2.abs_sized_pop(1) == 3,
       "base: word_call_stack_t abs_sized_push/pop == rel + base_pointer");
    ck(st2.abs_push_frame(2) == 4 && st2.frame_size() == 2,
       "base: word_call_stack_t abs_push_frame returns new absolute base");
    st2.pop_frame();
    ck(st2.base_pointer == 2 && st2.stack_pointer == 3,
       "base: word_call_stack_t pop_frame restores nested frame");
  }
  // ---- basic_dedup_worklist_t (base.hpp:292) ----
  {
    basic_dedup_worklist_t<ver_t{}, std::vector<u_t>> dw{};
    dw.data = std::vector<u_t>(8);
    ck(dw.max_size() == 8 && dw.is_empty() && !dw.has_next(),
       "base: basic_dedup_worklist_t fresh state");
    ck(dw.push(3) && dw.push(4) && !dw.push(3) && dw.push(5) && dw.size() == 3,
       "base: basic_dedup_worklist_t dedups pushes");
    ck(dw.pop_next() == 3 && dw.pop_next() == 4 && dw.pop_next() == 5 &&
           dw.is_empty(),
       "base: basic_dedup_worklist_t FIFO pop order");
    ck(dw.push(3) && dw.pop_next() == 3,
       "base: basic_dedup_worklist_t re-push after pop allowed");
  }
  // ---- basic_once_worklist_t (base.hpp:343) ----
  {
    basic_once_worklist_t<ver_t{}, std::vector<u_t>> ow{};
    ow.data = std::vector<u_t>(4);
    ck(ow.push(2) && !ow.push(2) && ow.push(0) && ow.size() == 2 &&
           ow.has_next(),
       "base: basic_once_worklist_t once-semantics push");
    ck(ow.pop_next() == 2 && ow.pop_next() == 0 && ow.is_empty(),
       "base: basic_once_worklist_t FIFO order");
    basic_once_worklist_t<ver_t{}, std::vector<u_t>> ow2{};
    ow2.data = std::vector<u_t>(2);
    ck(ow2.push(0) && ow2.push(1) && ow2.is_full(),
       "base: basic_once_worklist_t is_full guard (push never checks it)");
  }
  // ---- make_zeros_view (base.hpp:378) ----
  {
    auto zv = make_zeros_view(5);
    u_t sum = 0, cnt = 0;
    for (u_t z : zv) {
      sum += z;
      ++cnt;
    }
    ck(cnt == 5 && sum == 0 && u_t(std::ranges::distance(zv)) == 5,
       "base: make_zeros_view(5) -> five zeros");
    auto ze = make_zeros_view<ver_t{}>(0);
    ck(std::ranges::distance(ze) == 0,
       "base: make_zeros_view(0) empty (explicit version)");
  }

  // ================= csr.hpp =================
  // ---- edge id structs (csr.hpp:36-140) ----
  {
    edge_id_t<ver_t{}> e{1, 5, 9};
    ck(e.index == 1 && e.from == 5 && e.to == 9 && (+e) == e &&
           !(e == edge_id_t<ver_t{}>{2, 5, 9}),
       "csr: edge_id_t fields, operator==, unary +");
    bi_edge_id_t<ver_t{}> bi = e.with_pred(7);
    ck(bi.succ_index == 1 && bi.pred_index == 7 && bi.from == 5 && bi.to == 9,
       "csr: edge_id_t::with_pred -> bi_edge_id_t fields");
    ck(bi.succ() == e && bi.pred() == edge_id_t<ver_t{}>{7, 9, 5} &&
           static_cast<edge_id_t<ver_t{}>>(bi) == bi.succ(),
       "csr: bi_edge_id_t succ/pred/explicit conversion");
    weighted_edge_id_t<ver_t{}, int> w = e.with_weight(42);
    ck(w.index == 1 && w.from == 5 && w.to == 9 && w.weight == 42 &&
           static_cast<edge_id_t<ver_t{}>>(w) == e,
       "csr: edge_id_t::with_weight + conversion back");
    weighted_bi_edge_id_t<ver_t{}, int> wb = bi.with_weight(42);
    ck(wb.bi() == bi && wb.weighted() == w && wb.succ() == e &&
           wb.pred() == edge_id_t<ver_t{}>{7, 9, 5},
       "csr: bi_edge_id_t::with_weight -> weighted_bi_edge_id_t accessors");
    ck(static_cast<bi_edge_id_t<ver_t{}>>(wb) == bi &&
           static_cast<weighted_edge_id_t<ver_t{}, int>>(wb) == w &&
           static_cast<edge_id_t<ver_t{}>>(wb) == e,
       "csr: weighted_bi_edge_id_t three explicit conversions");
    weighted_bi_edge_id_t<ver_t{}, int> wb2 =
        weighted_edge_id_t<ver_t{}, int>{2, 0, 1, 7}.with_pred(4);
    ck(wb2.succ_index == 2 && wb2.pred_index == 4 && wb2.weight == 7,
       "csr: weighted_edge_id_t::with_pred");
  }
  // ---- basic_forest_t core (csr.hpp:158) ----
  std::vector<std::vector<u_t>> rows{{1, 2}, {0}, {}, {}};
  auto g = make_basic_forest(rows);
  ck(g.node_count() == 4 && g.edge_count() == 3,
     "csr: make_basic_forest + counts");
  ck(g.edges.size() == 3 && g.edges[0] == 1 && g.edges[1] == 2 &&
         g.edges[2] == 0 && g.nodes_index.size() == 4 &&
         g.nodes_index[0] == 0 && g.nodes_index[1] == 2 &&
         g.nodes_index[3] == 3,
     "csr: basic_forest_t CSR arrays are public members");
  ck(g.invariant() && g.is_graph() && g.is_canon_graph() &&
         g.is_sorted_unique_graph(),
     "csr: invariant/is_graph/is_canon_graph/is_sorted_unique_graph");
  ck(g.begin_of_node(0) == 0 && g.begin_of_node(1) == 2 &&
         g.begin_of_node(2) == 3 && g.begin_of_node(3) == 3,
     "csr: begin_of_node row offsets");
  {
    u_t cnt = 0, first = 99;
    for (u_t b : g.begin_of_node_range()) {
      if (!cnt)
        first = b;
      ++cnt;
    }
    ck(cnt == 4 && first == 0, "csr: begin_of_node_range view");
  }
  {
    u_t cnt = 0;
    for (u_t n : g.node_index_range()) {
      (void)n;
      ++cnt;
    }
    ck(cnt == 4, "csr: node_index_range view");
  }
  {
    std::vector<u_t> t0;
    for (u_t to : g.get_toes_of(0))
      t0.push_back(to);
    ck(t0.size() == 2 && t0[0] == 1 && t0[1] == 2,
       "csr: get_toes_of(0) row targets");
    u_t cnt = 0;
    for (u_t to : g.get_toes_of(2))
      ++cnt;
    for (u_t to : g.get_toes_of(3))
      ++cnt;
    ck(cnt == 0 && g.get_row_of(0).size() == 2 && g.get_row_of(2).empty(),
       "csr: get_toes_of empty rows + get_row_of alias");
  }
  {
    auto sub =
        g.get_toes_of_index_range(basic_index_range_t<ver_t{}>{.i = 0, .n = 2});
    ck(sub.size() == 2 && sub[0] == 1 && sub[1] == 2,
       "csr: get_toes_of_index_range({i,n}) explicit slice");
  }
  {
    auto bir = g.get_node_basic_index_range(1);
    auto last = g.get_node_basic_index_range(3);
    ck(bir.i == 2 && bir.n == 1 && last.i == 3 && last.n == 0,
       "csr: get_node_basic_index_range incl. last node");
  }
  {
    u_t cnt = 0;
    for (basic_index_range_t<ver_t{}> ir : g.basic_index_range())
      ++cnt;
    ck(cnt == 4, "csr: basic_index_range() per-node {i,n} view");
    u_t cnt2 = 0;
    for (auto iv : g.index_range())
      for (u_t e : iv)
        ++cnt2;
    ck(cnt2 == 3, "csr: index_range() per-node iota views");
    u_t cnt3 = 0;
    for (auto iv : g.node_index_range() | g.basic_index_range_transform())
      ++cnt3;
    ck(cnt3 == 4, "csr: basic_index_range_transform adaptor");
  }
  {
    std::vector<u_t> idxs, froms, tos;
    for (auto e : g.joined_edge_range()) {
      idxs.push_back(e.index);
      froms.push_back(e.from);
      tos.push_back(e.to);
    }
    ck(idxs.size() == 3 && idxs[0] == 0 && idxs[1] == 1 && idxs[2] == 2 &&
           froms[0] == 0 && tos[0] == 1 && tos[1] == 2 && froms[2] == 1 &&
           tos[2] == 0,
       "csr: joined_edge_range flattened edge_ids");
    u_t cnt = 0;
    for (auto e : g.get_edge_of(1))
      ++cnt;
    ck(cnt == 1, "csr: get_edge_of(1) single-edge view");
    u_t cnt2 = 0;
    for (auto ev : g.node_index_range() | g.edge_of_transform())
      ++cnt2;
    ck(cnt2 == 4, "csr: edge_of_transform adaptor");
    u_t cnt3 = 0;
    for (auto ev : g.edge_range())
      ++cnt3;
    ck(cnt3 == 4, "csr: edge_range() per-node edge views");
    u_t cnt4 = 0;
    for (auto r : g.node_index_range() | g.toes_of_transform())
      ++cnt4;
    ck(cnt4 == 4, "csr: toes_of_transform adaptor");
    u_t cnt5 = 0;
    for (auto r : g.basic_index_range() | g.toes_of_index_range_transform())
      ++cnt5;
    ck(cnt5 == 4, "csr: toes_of_index_range_transform adaptor");
  }
  {
    std::vector<u_t> fwd;
    for (auto r : g.range())
      for (u_t t : r)
        fwd.push_back(t);
    ck(fwd.size() == 3 && fwd[0] == 1 && fwd[1] == 2 && fwd[2] == 0,
       "csr: range() rows in node order");
    std::vector<u_t> rev_row;
    for (auto r : g.range_re())
      for (u_t t : r)
        rev_row.push_back(t);
    ck(rev_row.size() == 3 && rev_row[0] == 2 && rev_row[1] == 1 &&
           rev_row[2] == 0,
       "csr: range_re() rows reversed");
    std::vector<u_t> rev_nodes;
    for (auto r : g.rrange())
      for (u_t t : r)
        rev_nodes.push_back(t);
    ck(rev_nodes.size() == 3 && rev_nodes[0] == 0,
       "csr: rrange() nodes reversed");
    std::vector<u_t> rev_both;
    for (auto r : g.rrange_re())
      for (u_t t : r)
        rev_both.push_back(t);
    ck(rev_both.size() == 3 && rev_both[0] == 0 && rev_both[1] == 2 &&
           rev_both[2] == 1,
       "csr: rrange_re() both reversed");
  }
  {
    ck(g.get_edge_to(0) == 1 && g.get_edge_to(1) == 2 && g.get_edge_to(2) == 0,
       "csr: get_edge_to");
    ck(g.get_edge_to_opt(2).value_or(99) == 0 &&
           !g.get_edge_to_opt(3).has_value() &&
           !g.get_edge_to_opt(999).has_value(),
       "csr: get_edge_to_opt guarded for junk indices");
    ck(g.get_edge_from_opt(0).value_or(99) == 0 &&
           g.get_edge_from_opt(1).value_or(99) == 0 &&
           g.get_edge_from_opt(2).value_or(99) == 1 &&
           !g.get_edge_from_opt(3).has_value(),
       "csr: get_edge_from_opt finds owning row");
    ck(g.get_edge_from(2) == 1, "csr: get_edge_from unchecked wrapper");
    auto [f0, t0] = g.get_edge_from_to(0);
    auto [f2, t2] = g.get_edge_from_to(2);
    ck(f0 == 0 && t0 == 1 && f2 == 1 && t2 == 0, "csr: get_edge_from_to pairs");
    ck(g.get_edge_from_to_opt(1).has_value() &&
           !g.get_edge_from_to_opt(3).has_value(),
       "csr: get_edge_from_to_opt guarded");
  }
  {
    u_t cyc = 0, acy = 0, mid = 0;
    for (auto r : g.cyclic_range())
      ++cyc;
    for (auto r : g.acyclic_range())
      ++acy;
    for (auto r : g.batchy_range(1, 3))
      ++mid; // sizes {2,1,0,0}: 1<=sz<3 matches rows of size 1 AND 2
    ck(cyc == 1 && acy == 3 && mid == 2,
       "csr: cyclic/acyclic/batchy row filters");
    auto filt = std::remove_cvref_t<decltype(g)>::batchy_range_filter(1u, 3u);
    u_t cnt = 0;
    for (auto r : g.range() | filt)
      ++cnt;
    ck(cnt == 2, "csr: static batchy_range_filter piped");
  }
  // ---- inverse graph family ----
  {
    auto inv = g.make_inv();
    ck(inv.node_count() == 4 && inv.edge_count() == 3 && inv.edges[0] == 1 &&
           inv.edges[1] == 0 && inv.edges[2] == 0 && inv.nodes_index[0] == 0 &&
           inv.nodes_index[1] == 1,
       "csr: make_inv() transposes CSR");
    auto inv2 = g.make_inv(4);
    ck(inv2.edges == inv.edges && inv2.nodes_index == inv.nodes_index,
       "csr: make_inv(node_count) overload");
    auto inv3 = make_basic_inv_forest(rows, 4);
    auto inv4 = make_basic_inv_forest(rows);
    ck(inv3.edges == inv.edges && inv4.edges == inv.edges,
       "csr: make_basic_inv_forest free fn (both arities)");
    auto invinv = inv.make_inv();
    ck(invinv.edges == g.edges && invinv.nodes_index == g.nodes_index,
       "csr: inv(inv(g)) == g roundtrip");
  }
  {
    auto [invf, bij] = g.make_inv_bij(false);
    ck(bij.size() == 3 && bij[0] == 1 && bij[1] == 2 && bij[2] == 0 &&
           invf.edges == g.make_inv().edges,
       "csr: make_inv_bij(false) normal->inverse edge bijection");
    auto [invf2, bij2] = g.make_inv_bij(true);
    ck(bij2.size() == 3 && bij2[0] == 2 && bij2[1] == 0 && bij2[2] == 1,
       "csr: make_inv_bij(true) inverse->normal");
    auto [f3, b3] = g.make_inv_bij(4, false);
    ck(b3 == bij, "csr: make_inv_bij(node_count, dir) overload");
    auto [f4, b4] = g.make_inverse_to_normal_bij();
    auto [f5, b5] = g.make_normal_to_inverse_bij();
    ck(b4 == bij2 && b5 == bij,
       "csr: make_inverse_to_normal_bij / make_normal_to_inverse_bij");
    auto [f6, b6] =
        map_make_basic_inv_forest_edges_bijection<ver_t{}>(rows, 4, false);
    ck(b6 == bij,
       "csr: map_make_basic_inv_forest_edges_bijection<version> (explicit!)");
    auto [f7, b7] = map_make_basic_inv_forest_edges_bijection(rows);
    ck(b7 == bij,
       "csr: map_make_basic_inv_forest_edges_bijection(range) defaulted");
  }
  // ---- transform family ----
  {
    std::vector<u_t> perm{2, 0, 1, 3};
    auto t = g.transform(perm);
    ck(t.edges.size() == 3 && t.edges[0] == 2 && t.edges[1] == 0 &&
           t.edges[2] == 1 && t.nodes_index.size() == 4 &&
           t.nodes_index[0] == 0 && t.nodes_index[1] == 0 &&
           t.nodes_index[2] == 2,
       "csr: transform(perm) remaps nodes and targets");
    auto it2 = g.inv_transform(perm);
    ck(it2.edges.size() == 3 && it2.edges[0] == 2 && it2.edges[1] == 0 &&
           it2.edges[2] == 1 && it2.nodes_index[0] == 0 &&
           it2.nodes_index[1] == 1 && it2.nodes_index[2] == 1,
       "csr: inv_transform(perm)");
    auto rt = t.inv_transform(perm);
    ck(rt.edges == g.edges && rt.nodes_index == g.nodes_index,
       "csr: transform then inv_transform roundtrip");
    auto tn = g.transform_node_only(perm);
    ck(tn.edges.size() == 3 && tn.edges[0] == 1 && tn.edges[1] == 2 &&
           tn.edges[2] == 0 && tn.nodes_index[1] == 0 && tn.nodes_index[2] == 2,
       "csr: transform_node_only permutes rows, targets NOT remapped");
    auto te = g.transform_edge_only(std::vector<u_t>{10, 20, 30, 40});
    ck(te.edges.size() == 3 && te.edges[0] == 20 && te.edges[1] == 30 &&
           te.edges[2] == 10 && te.nodes_index == g.nodes_index,
       "csr: transform_edge_only remaps targets only");
    auto ite = g.inv_transform_edge_only(perm);
    ck(ite.edges.size() == 3 && ite.edges[0] == 2 && ite.edges[1] == 0 &&
           ite.edges[2] == 1 && ite.nodes_index == g.nodes_index,
       "csr: inv_transform_edge_only inverse target remap");
    auto itn = g.inv_transform_node_only(perm);
    ck(itn.edges.size() == 3 && itn.edges[0] == 0 && itn.edges[1] == 1 &&
           itn.edges[2] == 2 && itn.nodes_index[0] == 0 &&
           itn.nodes_index[1] == 1 && itn.nodes_index[2] == 1 &&
           itn.nodes_index[3] == 3,
       "csr: inv_transform_node_only");
  }
  {
    std::vector<std::vector<u_t>> rows3{{1, 2}, {}, {0}};
    auto h3 = make_basic_forest(rows3);
    std::vector<u_t> map_{0, u_t(-1), 1};
    u_t edge_cb_calls = 0;
    auto [tf, new_to_old] = h3.transform_remap(
        map_, [&](edge_id_t<ver_t{}>, edge_id_t<ver_t{}>) noexcept {
          ++edge_cb_calls;
        });
    ck(tf.node_count() == 2 && tf.edge_count() == 2 && tf.edges[0] == 1 &&
           tf.edges[1] == 0 && new_to_old.size() == 2 && new_to_old[0] == 0 &&
           new_to_old[1] == 2 && edge_cb_calls == 2,
       "csr: transform_remap drops -1 nodes, returns new_to_old, fires edge "
       "callbacks");
    u_t cb2 = 0;
    auto [cf, n2o] = g.compress_nodes(
        [](u_t i) noexcept { return i < 2; },
        [&](edge_id_t<ver_t{}>, edge_id_t<ver_t{}>) noexcept { ++cb2; });
    ck(cf.node_count() == 2 && cf.edge_count() == 2 && cf.edges[0] == 1 &&
           cf.edges[1] == 0 && n2o.size() == 2 && n2o[0] == 0 && n2o[1] == 1 &&
           cb2 == 2,
       "csr: compress_nodes predicate + edge mapping callback");
    auto [ef, en2o] = g.compress_nodes(
        [](u_t) noexcept { return false; },
        [](edge_id_t<ver_t{}>, edge_id_t<ver_t{}>) noexcept {});
    ck(ef.node_count() == 0 && ef.edge_count() == 0 && ef.invariant(),
       "csr: compress_nodes keep-none -> zero nodes (the keep-none edge "
       "fixed)");
    auto ff = g.filter_edges([](edge_id_t<ver_t{}> e, u_t) noexcept {
      return e.from == 0 && e.to == 1;
    });
    auto [ff_f, ff_t] = ff.get_edge_from_to(0);
    ck(ff.node_count() == 4 && ff.edge_count() == 1 && ff_f == 0 && ff_t == 1,
       "csr: filter_edges keeps nodes, drops edges");
  }
  // ---- canonicalize / graphize (mutating) ----
  {
    auto c =
        make_basic_forest(std::vector<std::vector<u_t>>{{2, 1, 2, 5}, {0, 0}});
    ck(!c.is_canon_graph() && c.invariant(),
       "csr: raw unsorted/out-of-range rows: not canon but CSR-consistent");
    u_t kept = c.canonicalize();
    ck(kept == 2 && c.edge_count() == 2 && c.edges[0] == 1 && c.edges[1] == 0 &&
           c.nodes_index[0] == 0 && c.nodes_index[1] == 1 && c.is_canon_graph(),
       "csr: canonicalize sorts, dedups, drops out-of-range targets");
    auto c2 = make_basic_forest(std::vector<std::vector<u_t>>{{5, 0}, {7}});
    u_t kept2 = c2.graphize();
    ck(kept2 == 1 && c2.edge_count() == 1 && c2.edges[0] == 0 && c2.is_graph(),
       "csr: graphize only drops out-of-range targets (no sort/dedup)");
  }
  // ---- undirected predicates ----
  {
    auto u = make_basic_forest(std::vector<std::vector<u_t>>{{1}, {0}, {}, {}});
    ck(u.is_undirected_graph() && u.is_canon_undirected_graph() &&
           u.is_canon_graph(),
       "csr: is_undirected_graph/is_canon_undirected_graph on symmetric graph");
    ck(!g.is_undirected_graph(),
       "csr: is_undirected_graph false on asymmetric g");
    auto bad = make_basic_forest(std::vector<std::vector<u_t>>{{3}, {}});
    ck(bad.invariant() && !bad.is_graph() && !bad.is_sorted_unique_graph(),
       "csr: invariant true but is_graph false with out-of-range target");
    auto uns =
        make_basic_forest(std::vector<std::vector<u_t>>{{2, 1}, {0}, {}});
    ck(uns.invariant() && !uns.is_canon_graph() && uns.is_graph(),
       "csr: unsorted rows fail is_canon_graph but pass is_graph");
    basic_forest_t<ver_t{}, std::vector<u_t>> badcsr{};
    badcsr.edges = std::vector<u_t>{0};
    badcsr.nodes_index = std::vector<u_t>{2, 0};
    ck(!badcsr.invariant(), "csr: invariant rejects malformed nodes_index");
    auto self = make_basic_forest(std::vector<std::vector<u_t>>{{0}});
    ck(self.is_graph() && self.is_undirected_graph() && self.edge_count() == 1,
       "csr: lone node self-loop counts as undirected (quirk)");
  }
  // ---- callbacked builders ----
  {
    std::vector<std::pair<u_t, u_t>> emap, nsz, pcall;
    u_t nbegin = 0, nend = 0;
    auto invc = make_basic_inv_forest_callbacked(
        rows, 4, [&](u_t e, u_t i) noexcept { emap.push_back({e, i}); },
        [&](u_t) noexcept { ++nbegin; }, [&](u_t) noexcept { ++nend; },
        [&](u_t n, u_t c) noexcept { nsz.push_back({n, c}); },
        [&](u_t n, u_t e) noexcept { pcall.push_back({n, e}); });
    ck(invc.edges == g.make_inv().edges && emap.size() == 3 &&
           emap[0].first == 0 && emap[0].second == 1 && emap[1].first == 1 &&
           emap[1].second == 2 && emap[2].first == 2 && emap[2].second == 0 &&
           nbegin == 4 && nend == 4,
       "csr: make_basic_inv_forest_callbacked edge_map + node begin/end "
       "callbacks");
    ck(nsz.size() == 4 && nsz[0].second == 1 && nsz[1].second == 1 &&
           nsz[2].second == 1 && nsz[3].second == 0 && pcall.size() == 1 &&
           pcall[0].first == 4 && pcall[0].second == 3,
       "csr: node_size_callback in-degrees + param_callback totals");
    std::vector<std::vector<u_t>> drows{{1}, {0}};
    auto ud = make_basic_undirect_forest_from_directed(drows, 2);
    ck(ud.node_count() == 2 && ud.edge_count() == 4 && ud.edges[0] == 1 &&
           ud.edges[1] == 1 && ud.edges[2] == 0 && ud.edges[3] == 0 &&
           ud.is_undirected_graph(true) && !ud.is_undirected_graph(false),
       "csr: make_basic_undirect_forest_from_directed doubles edges; "
       "equal-edge flag matters");
    auto ud2 = make_basic_undirect_forest_from_directed(drows);
    ck(ud2.edges == ud.edges, "csr: undirect 1-arg overload infers node_count");
    u_t umap_calls = 0;
    std::vector<std::array<u_t, 3>> utrip;
    auto ud3 = make_basic_undirect_forest_from_directed(
        drows, 2,
        [&](u_t old, u_t neu, u_t inv) noexcept {
          ++umap_calls;
          utrip.push_back({old, neu, inv});
        },
        [](u_t, u_t) noexcept {}, [](u_t, u_t) noexcept {});
    ck(ud3.edges == ud.edges && umap_calls == 2 && utrip[0][0] == 0 &&
           utrip[0][1] == 0 && utrip[0][2] == 2 && utrip[1][0] == 1 &&
           utrip[1][1] == 3 && utrip[1][2] == 1,
       "csr: undirect full-callback edge_map triples");
    dummy_lambda_t dum{};
    auto ud4 =
        make_basic_undirect_forest_from_directed(drows, 2, dum, dum, dum);
    ck(ud4.edges == ud.edges,
       "csr: undirect with public dummy_lambda_t dummies");
  }
  // ---- filtered builders ----
  {
    std::vector<std::vector<u_t>> frows{{1, 2}, {0}, {}, {9}};
    auto fi = filtered_make_basic_inv_forest(frows, 4);
    ck(fi.edge_count() == 3 && fi.edges == g.make_inv().edges,
       "csr: filtered_make_basic_inv_forest drops out-of-range targets");
    auto fi2 = filtered_make_basic_inv_forest(frows);
    ck(fi2.edges == fi.edges,
       "csr: filtered_make_basic_inv_forest 1-arg overload");
    auto ff = filtered_make_basic_forest(
        std::vector<std::vector<u_t>>{{1, 2}, {0}, {}, {u_t(-1)}});
    ck(ff.edge_count() == 3 && ff.edges[0] == 1 && ff.edges[1] == 2 &&
           ff.edges[2] == 0,
       "csr: filtered_make_basic_forest drops -1 targets");
    auto fr =
        filtered_range_of_range(frows, [](u_t t) noexcept { return t < 4; });
    u_t tot = 0;
    for (auto r : fr)
      for (u_t t : r)
        ++tot;
    ck(tot == 3, "csr: filtered_range_of_range explicit predicate");
  }
  // ---- edge-data mapping (template-arg trap: <version, T>) ----
  {
    std::vector<std::vector<u_t>> mrows{{1, 2}, {0}};
    std::vector<std::vector<int>> mdata{{10, 20}, {30}};
    auto [mf, md] = map_basic_forest_edges_data<ver_t{}, int>(mrows, mdata);
    ck(mf.edge_count() == 3 && mf.edges[0] == 1 && mf.edges[1] == 2 &&
           mf.edges[2] == 0 && md.size() == 3 && md[0] == 10 && md[1] == 20 &&
           md[2] == 30,
       "csr: map_basic_forest_edges_data<version, T> parallel edge data");
    std::vector<std::vector<u_t>> irows{{1},
                                        {0}}; // targets must stay < node_count!
    std::vector<std::vector<int>> idata{{10}, {20}};
    auto [imf, imd] =
        map_make_basic_inv_forest_edges_data<ver_t{}, int>(irows, idata, 2);
    ck(imf.edge_count() == 2 && imf.edges[0] == 1 && imf.edges[1] == 0 &&
           imd.size() == 2 && imd[0] == 20 && imd[1] == 10,
       "csr: map_make_basic_inv_forest_edges_data moves data onto inverse "
       "edges");
  }
  // ---- degenerate shapes ----
  {
    auto e0 = make_edgeless_graph(3);
    ck(e0.node_count() == 3 && e0.edge_count() == 0 && e0.invariant() &&
           e0.is_graph() && e0.is_canon_graph(),
       "csr: make_edgeless_graph(3) three isolated nodes");
    u_t cnt = 0;
    for (u_t t : e0.get_toes_of(2))
      ++cnt;
    ck(cnt == 0, "csr: edgeless get_toes_of empty");
    auto ev = make_edgeless_view(3);
    ck(ev.node_count() == 3 && ev.edge_count() == 0 && ev.invariant() &&
           ev.is_graph(),
       "csr: make_edgeless_view(3) zero-filled view forest");
    auto ev2 = make_edgeless_view_of(g);
    ck(ev2.node_count() == 4 && ev2.edge_count() == 0,
       "csr: make_edgeless_view_of sizes from source");
    traversal_result_t<> empty{};
    ck(empty.node_count() == 0 && empty.edge_count() == 0 &&
           empty.invariant() && empty.is_graph(),
       "csr: default traversal_result_t<> empty graph");
    auto lone = make_edgeless_graph(1);
    ck(lone.node_count() == 1 && lone.edge_count() == 0 && lone.invariant(),
       "csr: lone node edgeless");
  }
  // ---- forest from parents ----
  {
    auto p1 = make_forest_given_parents<ver_t{}>(std::vector<u_t>{0, 0, 0});
    ck(p1.node_count() == 3 && p1.edge_count() == 3 && p1.edges[0] == 0 &&
           p1.edges[1] == 1 && p1.edges[2] == 2 && p1.nodes_index[0] == 0 &&
           p1.nodes_index[1] == 3,
       "csr: make_forest_given_parents children land in forward order");
    auto p2 = make_forest_given_parents<ver_t{}>(std::vector<u_t>{1, 0, 0});
    ck(p2.edge_count() == 3 && p2.nodes_index[0] == 0 &&
           p2.nodes_index[1] == 2 && p2.edges[0] == 1 && p2.edges[1] == 2 &&
           p2.edges[2] == 0,
       "csr: make_forest_given_parents({1,0,0})");
    auto p3 = make_forest_given_parents_includes<ver_t{}>(
        std::vector<u_t>{0, 0, 0},
        [](u_t parent, u_t child) noexcept { return child != parent; });
    ck(p3.edge_count() == 2 && p3.edges[0] == 1 && p3.edges[1] == 2 &&
           p3.nodes_index[0] == 0 && p3.nodes_index[1] == 2,
       "csr: make_forest_given_parents_includes predicate filters edges");
  }
  // ---- graph_from_sparse_id_edges_t ----
  {
    std::vector<edge_id_t<ver_t{}>> es{
        {0, 100, 200}, {1, 200, 300}, {2, 100, 300}, {3, 300, 100}};
    std::vector<std::pair<u_t, u_t>> nmap, emap;
    graph_from_sparse_id_edges_t<ver_t{}> gf(
        es, [](edge_id_t<ver_t{}>) noexcept { return true; },
        [&](edge_id_t<ver_t{}> o, edge_id_t<ver_t{}> n) noexcept {
          emap.push_back({o.index, n.index});
        },
        [&](u_t var, u_t idx) noexcept { nmap.push_back({var, idx}); }, false);
    ck(gf.graph.node_count() == 3 && gf.graph.edge_count() == 4 &&
           gf.graph.edges[0] == 1 && gf.graph.edges[1] == 2 &&
           gf.graph.edges[2] == 2 && gf.graph.edges[3] == 0,
       "csr: graph_from_sparse_id_edges_t compacts sparse var ids");
    ck(gf.get_index_of(200) == 1 && gf.get_var_of(2) == 300 &&
           gf.checked_get_index_of(200) == 1 &&
           gf.checked_get_index_of(999) == u_t(-1),
       "csr: get_index_of/get_var_of/checked_get_index_of (guarded junk)");
    ck(nmap.size() == 3 && nmap[0].first == 100 && nmap[0].second == 0 &&
           nmap[1].first == 200 && nmap[1].second == 1 &&
           nmap[2].first == 300 && nmap[2].second == 2,
       "csr: node_mapping callback var->compact id");
    ck(emap.size() == 4 && emap[1].first == 2 && emap[1].second == 1 &&
           emap[2].first == 1 && emap[2].second == 2,
       "csr: edge_maping callback per kept edge (sorted order)");
    std::vector<edge_id_t<ver_t{}>> esd{{0, 100, 200},
                                        {1, 200, 300},
                                        {2, 100, 300},
                                        {3, 300, 100},
                                        {4, 100, 200}};
    graph_from_sparse_id_edges_t<ver_t{}> gd(
        esd, [](edge_id_t<ver_t{}>) noexcept { return true; },
        [](edge_id_t<ver_t{}>, edge_id_t<ver_t{}>) noexcept {},
        [](u_t, u_t) noexcept {}, true);
    ck(gd.graph.edge_count() == 4,
       "csr: remove_duplicate_edges=true dedups parallels");
    graph_from_sparse_id_edges_t<ver_t{}> gn(
        esd, [](edge_id_t<ver_t{}>) noexcept { return true; },
        [](edge_id_t<ver_t{}>, edge_id_t<ver_t{}>) noexcept {},
        [](u_t, u_t) noexcept {}, false);
    ck(gn.graph.edge_count() == 5,
       "csr: remove_duplicate_edges=false keeps parallels");
    graph_from_sparse_id_edges_t<ver_t{}> gk(
        es, [](edge_id_t<ver_t{}> e) noexcept { return e.from == 100; },
        [](edge_id_t<ver_t{}>, edge_id_t<ver_t{}>) noexcept {},
        [](u_t, u_t) noexcept {}, false);
    ck(gk.graph.edge_count() == 2 && gk.graph.node_count() == 3,
       "csr: keep_edge_i filters edges but dropped vars still become nodes");
  }

  std::printf("ux_substrate: %u/%u checks passed, %u failed\n", n_pass, n_total,
              n_fail);
  return int(n_fail);
}

#endif // MJZ_UX_USAGE_SUBSTRATE_HPP_
