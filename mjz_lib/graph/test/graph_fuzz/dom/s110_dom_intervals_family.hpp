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

// s110_dom_intervals_family.hpp -- THE DOMINANCE INTERVAL FAMILY ROUND :
// the three faces of search_dominance_intervals.hpp against a plain-c++
// mirror -- the dominator forest derived MY way from the reference oracle
// ( st.ref.idom , the virtual root mapped to the self root , the
// unreached stay -1 ) , the mirror an explicit-frame dfs over my own
// forest rows ( begin/end the entry/exit ticks , [ begin , end ) covering
// exactly the subtree 's ticks , the depth 1 at the roots , 0 the
// unreached ) :
// ( s110a ) the callback face -- the ( node , depth , timer ) event
//   streams of every entry and exit captured flat and compared triple
//   for triple + the tick law ( a full order numbers every node twice ) ;
// ( s110b ) the truncated order -- the dropped roots ' subtrees keep
//   their zero slots ( the zero-init contract : the end buffer doubles
//   as the child cursor , begin/end move together , nonzero depth needs
//   nonzero begin ) ;
// ( s110c ) the duplicate root -- the already-numbered root skipped (
//   the begin!=0 guard ) ;
// ( s110d ) the value face -- ( forest , idoms ) over the iota order ,
//   plus the containment differential ( the interval of a contains the
//   interval of b iff the reference says a dominates b -- every pair ,
//   the unreached islands included : their 2-tick blocks contain nothing
//   but themselves ) ;
// ( s110e ) the depth face -- the idom chain mirror ( 1 + the strict
//   hops , the self root 1 , the none slots 0 ) , every slot + the
//   returned max ;
// ( s110f ) the degenerate boards -- the all-none board , the single
//   self root , the deep chain , the wide star , a drawn forest -- each
//   through the interval faces AND the depth face ;
// ( s110g ) the junk idom slots -- the garbage values ( n+1 , n+2 ,
//   the huge bit ) are never roots never children , the nodes never
//   numbered ( the mirror agrees slot for slot -- the depth face NOT fed
//   the junk : its chain walk would read the garbage out of range ) .
// the plain and value faces ride the callback face inside the header --
// every worklist symbol is called directly here .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_dom_s110_dom_intervals_family_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_dom_s110_dom_intervals_family_FILE_

#include "../../../search_dominance_intervals.hpp"
#include "../fuzz_common.hpp"
#include "../fuzz_oracles.hpp"
#include "../fuzz_state.hpp"

#include "../dom/s01_dominators_from_entries.hpp"
#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s110_dom_intervals_family(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  std::printf("  [s110]\n");

  // ---------- the plain-c++ mirror ( no lib code ) ----------
  // the dfs preorder of the dominator forest : begin/end the entry/exit
  // ticks ( the lib 's end buffer doubles as the child cursor -- this
  // walk keeps its own frames ) , the interval [ begin , end ) covering
  // exactly the subtree 's ticks , the depth 1 at the roots .
  struct mirror_r {
    std::vector<uintlen_t> mb{}, me{}, md{}, ent{}, ext{};
    uintlen_t timer{};
  };
  struct mirror_frame {
    uintlen_t node{}, next{}, depth{};
  };
  const auto mirror_intervals =
      [&](const std::vector<uintlen_t> &idoms,
          const std::vector<std::vector<uintlen_t>> &kids,
          const std::vector<uintlen_t> &visit) {
        mirror_r r{};
        r.mb.assign(idoms.size(), 0);
        r.me.assign(idoms.size(), 0);
        r.md.assign(idoms.size(), 0);
        std::vector<mirror_frame> stack{};
        for (const uintlen_t v : visit) {
          if (idoms[size_t(v)] == uintlen_t(-1)) {
            // the unreached island : the 2-tick interval , depth 0
            r.mb[size_t(v)] = ++r.timer;
            r.md[size_t(v)] = 0;
            r.ent.push_back(v), r.ent.push_back(0), r.ent.push_back(r.timer);
            r.me[size_t(v)] = ++r.timer;
            r.ext.push_back(v), r.ext.push_back(0), r.ext.push_back(r.timer);
            continue;
          }
          if (idoms[size_t(v)] != v || r.mb[size_t(v)])
            continue; // only the unvisited self roots start a walk
          stack.push_back({v, 0, 1});
          r.mb[size_t(v)] = ++r.timer;
          r.md[size_t(v)] = 1;
          r.ent.push_back(v), r.ent.push_back(1), r.ent.push_back(r.timer);
          while (!stack.empty()) {
            const mirror_frame fr = stack.back();
            if (fr.next < kids[size_t(fr.node)].size()) {
              const uintlen_t child = kids[size_t(fr.node)][size_t(fr.next)];
              stack.back().next = fr.next + 1;
              stack.push_back({child, 0, fr.depth + 1});
              r.mb[size_t(child)] = ++r.timer;
              r.md[size_t(child)] = fr.depth + 1;
              r.ent.push_back(child), r.ent.push_back(fr.depth + 1),
                  r.ent.push_back(r.timer);
              continue;
            }
            r.me[size_t(fr.node)] = ++r.timer;
            r.ext.push_back(fr.node), r.ext.push_back(fr.depth),
                r.ext.push_back(r.timer);
            stack.pop_back();
          }
        }
        return r;
      };

  // ---------- the board runner : one idoms board x one visit order ,
  // the three interval faces ( the callback form , the plain form ,
  // the and-depth form ) each against the mirror -- the forest rows
  // mine ( the children ascending , the garbage parents dropped by the
  // in-range guard ) ----------
  const auto run_board = [&](const std::vector<uintlen_t> &idoms,
                             const std::vector<uintlen_t> &visit) -> uintlen_t {
    const uintlen_t m = uintlen_t(idoms.size());
    std::vector<std::vector<uintlen_t>> kids(m);
    for (uintlen_t b = 0; b < m; ++b) {
      const uintlen_t p = idoms[size_t(b)];
      if (p != b && p != uintlen_t(-1) && p < m)
        kids[size_t(p)].push_back(b);
    }
    const auto forest = make_basic_forest<pi_version_v>(kids);
    const mirror_r want = mirror_intervals(idoms, kids, visit);

    // the callback face : the event streams captured flat
    std::vector<uintlen_t> ib(m, 0), ie(m, 0), ent{}, ext{};
    const uintlen_t got =
        calculate_dominance_intervals_given_dominators_and_forest<pi_version_v>(
            ib, ie, forest, idoms, visit,
            [&](uintlen_t node, uintlen_t depth, uintlen_t timer) noexcept {
              ent.push_back(node);
              ent.push_back(depth);
              ent.push_back(timer);
            },
            [&](uintlen_t node, uintlen_t depth, uintlen_t timer) noexcept {
              ext.push_back(node);
              ext.push_back(depth);
              ext.push_back(timer);
            });

    // the plain face ( the callbacks dummy )
    std::vector<uintlen_t> pb(m, 0), pe(m, 0);
    calculate_dominance_intervals_given_dominators_and_forest<pi_version_v>(
        pb, pe, forest, idoms, visit);

    // the and-depth face ( the depth written at the entry events )
    std::vector<uintlen_t> db(m, 0), de(m, 0), dd(m, 0);
    const uintlen_t got_d =
        calculate_dominance_intervals_and_depth_given_dominators_and_forest<
            pi_version_v>(db, de, dd, forest, idoms, visit);

    for (uintlen_t b = 0; b < m; ++b) {
      if (ib[size_t(b)] != want.mb[size_t(b)])
        fail("intervals-cb-begin", seed);
      if (ie[size_t(b)] != want.me[size_t(b)])
        fail("intervals-cb-end", seed);
      if (pb[size_t(b)] != want.mb[size_t(b)])
        fail("intervals-plain-begin", seed);
      if (pe[size_t(b)] != want.me[size_t(b)])
        fail("intervals-plain-end", seed);
      if (db[size_t(b)] != want.mb[size_t(b)])
        fail("intervals-depth-begin", seed);
      if (de[size_t(b)] != want.me[size_t(b)])
        fail("intervals-depth-end", seed);
      if (dd[size_t(b)] != want.md[size_t(b)])
        fail("intervals-depth-slots", seed);
      // the zero-init contract : begin/end move together ( the islands
      // keep depth 0 -- nonzero depth needs nonzero begin )
      if ((db[size_t(b)] == 0) != (de[size_t(b)] == 0) ||
          (dd[size_t(b)] != 0 && db[size_t(b)] == 0))
        fail("intervals-zero-pairing", seed);
      g_checks += 8;
    }
    if (got != want.timer)
      fail("intervals-cb-timer", seed);
    if (got_d != want.timer)
      fail("intervals-depth-timer", seed);
    g_checks += 2;
    bool ok_e = ent.size() == want.ent.size();
    for (size_t k = 0; ok_e && k < ent.size(); ++k)
      ok_e = ent[k] == want.ent[k];
    if (!ok_e)
      fail("intervals-cb-entry-stream", seed);
    bool ok_x = ext.size() == want.ext.size();
    for (size_t k = 0; ok_x && k < ext.size(); ++k)
      ok_x = ext[k] == want.ext[k];
    if (!ok_x)
      fail("intervals-cb-exit-stream", seed);
    g_checks += 2;
    return got;
  };

  // ---------- the depth runner : the idom chain mirror ( 1 + the
  // strict hops , the self root 1 , the none slots 0 ) vs the lib 's
  // own chain walk , every slot + the returned max ----------
  const auto run_depth = [&](const std::vector<uintlen_t> &idoms) {
    const uintlen_t m = uintlen_t(idoms.size());
    std::vector<uintlen_t> md(m, 0);
    uintlen_t mmax = 0;
    for (uintlen_t v = 0; v < m; ++v) {
      if (idoms[size_t(v)] == uintlen_t(-1))
        continue;
      uintlen_t hops = 0, cur = v;
      while (idoms[size_t(cur)] != cur) {
        cur = idoms[size_t(cur)];
        ++hops;
      }
      md[size_t(v)] = hops + 1;
      mmax = std::max(mmax, hops + 1);
    }
    std::vector<uintlen_t> buf(m, 0);
    const uintlen_t got =
        calculate_depth_given_immediate_dominators<pi_version_v>(buf, idoms);
    for (uintlen_t v = 0; v < m; ++v) {
      if (buf[size_t(v)] != md[size_t(v)])
        fail("depth-slots", seed);
      g_checks++;
    }
    if (got != mmax)
      fail("depth-max", seed);
    g_checks++;
  };

  // ( s110a ) the cfg board : my own idoms + my own forest from the
  // reference ( the virtual root mapped to the self root , the
  // unreached stay -1 ) , the drawn permutation order , the tick law
  std::vector<uintlen_t> idp(n);
  for (uintlen_t b = 0; b < n; ++b) {
    const uintlen_t d = ref.idom[size_t(b)];
    idp[size_t(b)] = (d == ref.root) ? b : d;
  }
  std::vector<uintlen_t> perm(n);
  for (uintlen_t b = 0; b < n; ++b)
    perm[size_t(b)] = b;
  for (uintlen_t i = n; i-- > 1;) {
    const uintlen_t j = uintlen_t(g_div.mod(rng(), i + 1, seed));
    const uintlen_t t = perm[size_t(i)];
    perm[size_t(i)] = perm[size_t(j)];
    perm[size_t(j)] = t;
  }
  const uintlen_t ticks = run_board(idp, perm);
  if (ticks != 2 * n) // a full order numbers every node exactly twice
    fail("intervals-tick-law", seed);
  g_checks++;

  // ( s110b ) the truncated order : the dropped roots ' subtrees keep
  // their zero slots ( the zero-init contract )
  const uintlen_t keep = 1 + uintlen_t(g_div.mod(rng(), n, seed));
  std::vector<uintlen_t> prefix{};
  for (uintlen_t k = 0; k < keep; ++k)
    prefix.push_back(perm[size_t(k)]);
  run_board(idp, prefix);

  // ( s110c ) the duplicate root : the already-numbered root skipped
  {
    std::vector<uintlen_t> dup = perm;
    for (const uintlen_t v : perm)
      if (idp[size_t(v)] == v) {
        dup.push_back(v);
        break;
      }
    run_board(idp, dup);
  }

  // ( s110d ) the value face : ( forest , idoms ) over the iota order ,
  // plus the containment differential -- the interval of a contains the
  // interval of b iff the reference says a dominates b
  {
    std::vector<std::vector<uintlen_t>> kids(n);
    for (uintlen_t b = 0; b < n; ++b) {
      const uintlen_t p = idp[size_t(b)];
      if (p != b && p != uintlen_t(-1) && p < n)
        kids[size_t(p)].push_back(b);
    }
    const auto forest = make_basic_forest<pi_version_v>(kids);
    auto [vb, ve] =
        calculate_dominance_intervals_given_dominators_and_forest<pi_version_v>(
            forest, idp);
    std::vector<uintlen_t> iota{};
    for (uintlen_t b = 0; b < n; ++b)
      iota.push_back(b);
    const mirror_r want = mirror_intervals(idp, kids, iota);
    for (uintlen_t b = 0; b < n; ++b) {
      if (vb[size_t(b)] != want.mb[size_t(b)] ||
          ve[size_t(b)] != want.me[size_t(b)])
        fail("intervals-value-face", seed);
      g_checks++;
    }
    for (uintlen_t a = 0; a < n; ++a)
      for (uintlen_t b = 0; b < n; ++b) {
        const bool via_ref = ref.dominates(a, b);
        const bool via_iv = vb[size_t(a)] != 0 && vb[size_t(b)] != 0 &&
                            vb[size_t(a)] <= vb[size_t(b)] &&
                            ve[size_t(a)] >= ve[size_t(b)];
        if (via_ref != via_iv)
          fail("intervals-superset-vs-ref", seed);
        g_checks++;
      }
  }

  // ( s110e ) the depth face on the cfg board : the chain mirror , the
  // slots + the returned max
  run_depth(idp);

  // ( s110f ) the degenerate boards -- each through the interval faces
  // AND the depth face
  {
    // the all-none board : every slot unreached ( the 2-tick islands ,
    // the depth zeros )
    const uintlen_t un = 1 + uintlen_t(g_div.mod(rng(), 12, seed));
    const std::vector<uintlen_t> all_none(un, uintlen_t(-1));
    std::vector<uintlen_t> visit{};
    for (uintlen_t b = 0; b < un; ++b)
      visit.push_back(b);
    run_board(all_none, visit);
    run_depth(all_none);
  }
  {
    // the single self-root node
    const std::vector<uintlen_t> single{0};
    run_board(single, single);
    run_depth(single);
  }
  {
    // the deep chain : 0 self-rooted , everyone else under i-1
    const uintlen_t len = 2 + uintlen_t(g_div.mod(rng(), 11, seed));
    std::vector<uintlen_t> chain(len);
    chain[size_t(0)] = 0;
    for (uintlen_t b = 1; b < len; ++b)
      chain[size_t(b)] = b - 1;
    std::vector<uintlen_t> visit{};
    for (uintlen_t b = 0; b < len; ++b)
      visit.push_back(b);
    run_board(chain, visit);
    run_depth(chain);
  }
  {
    // the wide star : everyone under the 0 root
    const uintlen_t len = 2 + uintlen_t(g_div.mod(rng(), 11, seed));
    const std::vector<uintlen_t> star(len, 0);
    std::vector<uintlen_t> visit{};
    for (uintlen_t b = 0; b < len; ++b)
      visit.push_back(b);
    run_board(star, visit);
    run_depth(star);
  }
  {
    // a drawn forest : every node none / self / a child of a drawn
    // earlier non-none node ( the chains terminate at self roots )
    const uintlen_t len = 2 + uintlen_t(g_div.mod(rng(), 11, seed));
    std::vector<uintlen_t> board(len);
    for (uintlen_t b = 0; b < len; ++b) {
      const uintlen_t mode = uintlen_t(g_div.mod(rng(), 4, seed));
      if (mode == 0) {
        board[size_t(b)] = uintlen_t(-1);
        continue;
      }
      if (mode == 1 || b == 0) {
        board[size_t(b)] = b;
        continue;
      }
      const uintlen_t p = uintlen_t(g_div.mod(rng(), b, seed));
      board[size_t(b)] = board[size_t(p)] == uintlen_t(-1) ? b : p;
    }
    std::vector<uintlen_t> visit(len);
    for (uintlen_t b = 0; b < len; ++b)
      visit[size_t(b)] = b;
    for (uintlen_t i = len; i-- > 1;) {
      const uintlen_t j = uintlen_t(g_div.mod(rng(), i + 1, seed));
      const uintlen_t t = visit[size_t(i)];
      visit[size_t(i)] = visit[size_t(j)];
      visit[size_t(j)] = t;
    }
    run_board(board, visit);
    run_depth(board);
  }

  // ( s110g ) the junk idom slots : the garbage values ( n+1 , n+2 ,
  // the huge bit ) are never roots never children -- the nodes never
  // numbered , the mirror agreeing slot for slot ( the depth face NOT
  // fed the junk : its chain walk would read the garbage out of range )
  {
    const uintlen_t menu[] = {n + 1, n + 2,
                              uintlen_t(1) << (sizeof(uintlen_t) * 8 - 1)};
    std::vector<uintlen_t> junk = idp;
    for (uintlen_t b = 0; b < n; ++b)
      if (g_div.mod(rng(), 3, seed) == 0)
        junk[size_t(b)] = menu[g_div.mod(rng(), 3, seed)];
    run_board(junk, perm);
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
inline int run_test_graph_fuzz_dom_s110_dom_intervals_family(int argc,
                                                             char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s110_dom_intervals_family", [](fn::fuzz_state_t &st) {
        fn::s01_dominators_from_entries(st); // the s1 round 's filler : st.ref
        fn::s110_dom_intervals_family(st);
      });
}
} // namespace mjz::graph_ns::test_ns

#endif
