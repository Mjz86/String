/*MIT License

Copyright (c) 2026 Mjz86

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software") to deal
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

// s111_base_stack_views_family.hpp -- the base stack/views round : the
// kernel faces of graph/base.hpp against plain-C++ mirrors --
// ( a ) the view/range helpers : make_view_vector_range ( the fresh
// face + the append face 's old-size return ) , to_index_vec ,
// make_index_vector_range and range_bijective_inv ( the bijection round
// trip both ways + the -1 hole board + the empty/singleton boards ) over
// random junk rows and non-vector ranges ( the filter + transform
// pipelines , the raw succs row , the zeros view ) ;
// ( b ) the interval predicates : is_superset_interval_of_fn 's [i,n)
// containment with the begin-0 invalid sentinel against a manual mirror
// , the by-value forward twin -- and the capture differential ( the ref
// twin follows the live boards after a mutation , the forward twin keeps
// its snapshot ) ;
// ( c ) make_zeros_view : the lazy zero read ( the reread still 0 , the
// view holds no state ) , the empty bound , the size face , the
// materialization cross through the copy family ;
// ( d ) word_call_stack_t : the word/frame/object discipline over a
// mirrored cursor model ( the base_pointer/stack_pointer arithmetic --
// every push writes at the top , sized_push returns the old frame count
// , the frame link word restores on pop_frame , remain_frame_size =
// stack - base - the object header ) , the object faces driven direct
// ( abs_object / object / abs_object_impl -- a PUBLIC member template ,
// called direct with its index_sequence AND reached through every
// object face , both the plain and the const overloads ) and only LEGAL
// sequences ( pop 's contract needs sp > bp -- the empty-stack pop and
// the frame-base pop are contract violations , never fed ) ;
// ( e ) basic_dedup_worklist_t : the ring + flag encoding driven
// through the public push/pop_next faces with the at_ / ring_
// accessors called direct -- every stored word checked against a
// word-for-word mirror ( my own ring cursor arithmetic , the enqueue
// slot wrap + the normalize folds ) , the queue semantics against the
// pending-flags + FIFO mirror ;
// ( f ) basic_once_worklist_t : the never-clearing flag kernel -- the
// ids share the words with their own flags ( the payload rides the
// queue slots ' high bits , the flag the low bit , the drain strips it
// ) , the at_ accessor called direct against the word-for-word mirror .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_base_s111_base_stack_views_family_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_base_s111_base_stack_views_family_FILE_

#include "../../../base.hpp"
#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_oracles.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s111_base_stack_views_family(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  std::printf("  [s111]\n");

  // ( s111a ) the view/range family : the copy helpers + the inverse
  // kernel over random junk boards and non-vector ranges , every face
  // against a plain-C++ mirror .
  {
    const uintlen_t m = uintlen_t(
        g_div.mod(rng(), 16, seed)); // 0..15 , the empty board included
    std::vector<uintlen_t> src(m);
    for (uintlen_t i = 0; i < m; ++i) {
      // the junk menu : the in-range id , the out-of-range targets
      // n+1..n+4 , the -1 hole , the huge bit , plain draws
      const uintlen_t pick = uintlen_t(g_div.mod(rng(), 6, seed));
      if (pick == 0)
        src[i] = i;
      else if (pick == 1)
        src[i] = uintlen_t(g_div.mod(rng(), m ? m : 1, seed));
      else if (pick == 2)
        src[i] = uintlen_t(n + 1 + g_div.mod(rng(), 4, seed));
      else if (pick == 3)
        src[i] = uintlen_t(-1);
      else if (pick == 4)
        src[i] = uintlen_t(1) << (sizeof(uintlen_t) * 8 - 1);
      else
        src[i] = uintlen_t(g_div.mod(rng(), 1000, seed));
    }
    // the fresh face : the whole row lands in a new vector
    const auto fresh = make_view_vector_range<pi_version_v>(src);
    if (fresh.size() != m)
      fail("views-fresh-size", seed);
    for (uintlen_t i = 0; i < m; ++i)
      if (fresh[i] != src[i])
        fail("views-fresh-values", seed);
    g_checks++;
    // the append face : the return is the OLD size , the prefix keeps ,
    // the row lands after the offset
    std::vector<uintlen_t> acc{0xabc, 0xabd};
    const uintlen_t old_sz = make_view_vector_range<pi_version_v>(acc, src);
    if (old_sz != 2)
      fail("views-append-old-size", seed);
    if (acc.size() != 2 + m)
      fail("views-append-size", seed);
    if (acc[0] != 0xabc || acc[1] != 0xabd)
      fail("views-append-prefix", seed);
    for (uintlen_t i = 0; i < m; ++i)
      if (acc[2 + i] != src[i])
        fail("views-append-tail", seed);
    g_checks++;
    // the empty append face : an empty range never moves the acc
    const std::vector<uintlen_t> empty_row{};
    const uintlen_t old_empty =
        make_view_vector_range<pi_version_v>(acc, empty_row);
    if (old_empty != 2 + m || acc.size() != 2 + m)
      fail("views-append-empty", seed);
    g_checks++;
    // to_index_vec : the same copy under its second name
    const auto idxv = to_index_vec<pi_version_v>(src);
    if (idxv.size() != m)
      fail("views-to-index-size", seed);
    for (uintlen_t i = 0; i < m; ++i)
      if (idxv[i] != src[i])
        fail("views-to-index-values", seed);
    g_checks++;
    // the non-vector range face : a filter pipeline ( the clean-rows
    // mirror drops the -1 holes )
    auto keep = [](uintlen_t v) noexcept { return v != uintlen_t(-1); };
    auto filtered = std::views::filter(src, keep);
    std::vector<uintlen_t> want{};
    for (uintlen_t i = 0; i < m; ++i)
      if (src[i] != uintlen_t(-1))
        want.push_back(src[i]);
    const auto got_f = to_index_vec<pi_version_v>(filtered);
    if (got_f.size() != want.size())
      fail("views-filtered-size", seed);
    for (uintlen_t i = 0; i < got_f.size(); ++i)
      if (got_f[i] != want[i])
        fail("views-filtered-values", seed);
    g_checks++;
    // the raw succs row : the campaign 's own board , junk targets and
    // duplicates included
    {
      const uintlen_t u = uintlen_t(g_div.mod(rng(), n, seed));
      const auto &row = c.raw_succs[size_t(u)];
      const auto rowv = to_index_vec<pi_version_v>(row);
      if (rowv.size() != row.size())
        fail("views-row-size", seed);
      for (uintlen_t i = 0; i < rowv.size(); ++i)
        if (rowv[i] != row[i])
          fail("views-row-values", seed);
      g_checks++;
    }
    // make_index_vector_range : the iota board ( 0 the empty face )
    {
      const uintlen_t k = uintlen_t(g_div.mod(rng(), 12, seed));
      const auto iot = make_index_vector_range<pi_version_v>(k);
      if (iot.size() != k)
        fail("views-iota-size", seed);
      for (uintlen_t i = 0; i < k; ++i)
        if (iot[i] != i)
          fail("views-iota-values", seed);
      g_checks++;
    }
    // the inverse kernel : the bijection round trip both ways
    {
      const uintlen_t bm = uintlen_t(2 + g_div.mod(rng(), 10, seed));
      std::vector<uintlen_t> perm(bm);
      for (uintlen_t i = 0; i < bm; ++i)
        perm[i] = i;
      for (uintlen_t i = 0; i + 1 < bm; ++i) {
        const uintlen_t j = uintlen_t(i + g_div.mod(rng(), bm - i, seed));
        std::swap(perm[i], perm[j]);
      }
      const auto inv = range_bijective_inv<pi_version_v>(perm);
      if (inv.size() != bm)
        fail("views-inv-size", seed);
      for (uintlen_t i = 0; i < bm; ++i)
        if (inv[perm[i]] != i)
          fail("views-inv-forward", seed);
      for (uintlen_t j = 0; j < bm; ++j)
        if (perm[inv[j]] != j)
          fail("views-inv-backward", seed);
      // the non-vector face : the same permutation through a transform
      // pipeline -- the same inverse ( the random-access face of the
      // concept )
      const auto inv2 = range_bijective_inv<pi_version_v>(
          std::views::transform(perm, [](uintlen_t v) noexcept { return v; }));
      for (uintlen_t j = 0; j < bm; ++j)
        if (inv2[j] != inv[j])
          fail("views-inv-pipeline", seed);
      // the iota board : the identity map inverts to itself , the size
      // round trips
      const auto iot = make_index_vector_range<pi_version_v>(bm);
      const auto inv3 = range_bijective_inv<pi_version_v>(iot);
      if (inv3.size() != bm)
        fail("views-inv-identity-size", seed);
      for (uintlen_t j = 0; j < bm; ++j)
        if (inv3[j] != j)
          fail("views-inv-identity", seed);
      g_checks++;
    }
    // the partial board : the -1 holes claim nothing , the mapped ids
    // claim exactly their slot
    {
      const uintlen_t pm = uintlen_t(1 + g_div.mod(rng(), 12, seed));
      const uintlen_t pk = uintlen_t(g_div.mod(rng(), pm + 1, seed));
      std::vector<uintlen_t> domain(pm), targets(pm);
      for (uintlen_t i = 0; i < pm; ++i) {
        domain[i] = i;
        targets[i] = i;
      }
      for (uintlen_t i = 0; i + 1 < pm; ++i) {
        const uintlen_t j = uintlen_t(i + g_div.mod(rng(), pm - i, seed));
        std::swap(domain[i], domain[j]);
      }
      for (uintlen_t i = 0; i + 1 < pm; ++i) {
        const uintlen_t j = uintlen_t(i + g_div.mod(rng(), pm - i, seed));
        std::swap(targets[i], targets[j]);
      }
      std::vector<uintlen_t> map(pm, uintlen_t(-1));
      std::vector<uint8_t> mapped(pm, 0);
      for (uintlen_t j = 0; j < pk; ++j) {
        map[domain[j]] = targets[j];
        mapped[targets[j]] = 1;
      }
      const auto inv = range_bijective_inv<pi_version_v>(map);
      if (inv.size() != pm)
        fail("views-inv-partial-size", seed);
      for (uintlen_t i = 0; i < pm; ++i)
        if (map[i] != uintlen_t(-1) && inv[map[i]] != i)
          fail("views-inv-partial-claim", seed);
      for (uintlen_t t = 0; t < pm; ++t)
        if (!mapped[t] && inv[t] != uintlen_t(-1))
          fail("views-inv-partial-hole", seed);
      g_checks++;
    }
    // the degenerate boards : empty + singleton
    {
      const std::vector<uintlen_t> empty_board{};
      if (!range_bijective_inv<pi_version_v>(empty_board).empty())
        fail("views-inv-empty", seed);
      const std::vector<uintlen_t> one{0};
      const auto inv1 = range_bijective_inv<pi_version_v>(one);
      if (inv1.size() != 1 || inv1[0] != 0)
        fail("views-inv-singleton", seed);
      if (!to_index_vec<pi_version_v>(empty_board).empty())
        fail("views-to-index-empty", seed);
      if (make_index_vector_range<pi_version_v>(uintlen_t{}).size())
        fail("views-iota-empty", seed);
      g_checks++;
    }
  }

  // ( s111b ) the interval predicates : the [i,n) containment faces
  // against a manual mirror -- the begin-0 sentinel marks the invalid
  // interval ( never a superset ) , the forward twin keeps a snapshot
  // of the boards while the ref twin follows the live boards .
  {
    const uintlen_t m = uintlen_t(1 + g_div.mod(rng(), 9, seed));
    std::vector<uintlen_t> ib(m), ie(m);
    for (uintlen_t i = 0; i < m; ++i) {
      ib[i] = (g_div.mod(rng(), 6, seed) == 0)
                  ? uintlen_t(0) // the invalid sentinel
                  : uintlen_t(1 + g_div.mod(rng(), m, seed)); // the [i,n) begin
      ie[i] = uintlen_t(g_div.mod(
          rng(), m + 2, seed)); // an arbitrary end ( the pure comparison face )
    }
    // the manual mirror : [bd,ed) contains [bs,es) iff bd <= bs and
    // ed >= es -- a begin of 0 owns the whole row ( no interval )
    const auto mirror = [&](const std::vector<uintlen_t> &b,
                            const std::vector<uintlen_t> &e, uintlen_t dom,
                            uintlen_t sub) noexcept {
      if (b[dom] == 0 || b[sub] == 0)
        return false;
      return b[dom] <= b[sub] && e[dom] >= e[sub];
    };
    auto sup = is_superset_interval_of_fn<pi_version_v>(ib, ie);
    auto fwd = is_superset_forward_interval_of_fn<pi_version_v>(ib, ie);
    for (uintlen_t dom = 0; dom < m; ++dom)
      for (uintlen_t sub = 0; sub < m; ++sub) {
        const bool want = mirror(ib, ie, dom, sub);
        if (sup(dom, sub) != want)
          fail("interval-ref", seed);
        if (fwd(dom, sub) != want)
          fail("interval-forward", seed);
      }
    g_checks++;
    // the capture differential : the boards mutate under both twins --
    // the ref twin answers from the live boards , the forward twin
    // from its snapshot
    const std::vector<uintlen_t> ob = ib, oe = ie;
    for (uintlen_t i = 0; i < m; ++i) {
      ib[i] = (g_div.mod(rng(), 3, seed) == 0)
                  ? uintlen_t(0)
                  : uintlen_t(g_div.mod(rng(), m + 3, seed));
      ie[i] = uintlen_t(g_div.mod(rng(), m + 3, seed));
    }
    for (uintlen_t dom = 0; dom < m; ++dom)
      for (uintlen_t sub = 0; sub < m; ++sub) {
        if (sup(dom, sub) != mirror(ib, ie, dom, sub))
          fail("interval-ref-live", seed);
        if (fwd(dom, sub) != mirror(ob, oe, dom, sub))
          fail("interval-forward-snapshot", seed);
      }
    g_checks++;
    // the no-interval board : every begin the sentinel , every pair
    // false on both faces
    {
      std::vector<uintlen_t> zb(m, 0), ze(m);
      for (uintlen_t i = 0; i < m; ++i)
        ze[i] = uintlen_t(g_div.mod(rng(), m + 2, seed));
      auto zsup = is_superset_interval_of_fn<pi_version_v>(zb, ze);
      auto zfwd = is_superset_forward_interval_of_fn<pi_version_v>(zb, ze);
      for (uintlen_t dom = 0; dom < m; ++dom)
        for (uintlen_t sub = 0; sub < m; ++sub) {
          if (zsup(dom, sub))
            fail("interval-zero-board-ref", seed);
          if (zfwd(dom, sub))
            fail("interval-zero-board-forward", seed);
        }
      g_checks++;
    }
  }

  // ( s111c ) make_zeros_view : the lazy zero read -- a transform over
  // an iota bound , nothing materializes , every read 0 , the reread
  // still 0 ( the view holds no state ) , the empty bound the empty
  // view , the copy family materializes the zeros on demand .
  {
    const uintlen_t z = uintlen_t(g_div.mod(rng(), 24, seed));
    const auto zv = make_zeros_view<pi_version_v>(z);
    if (uintlen_t(std::ranges::size(zv)) != z)
      fail("zeros-size", seed);
    uintlen_t walked = 0;
    for (uintlen_t v : zv) {
      if (v != 0)
        fail("zeros-walk-values", seed);
      walked++;
    }
    if (walked != z)
      fail("zeros-walk-count", seed);
    for (uintlen_t i = 0; i < z; ++i) {
      const uintlen_t r1 = zv[i];
      const uintlen_t r2 = zv[i]; // the same word twice -- the lazy face
      if (r1 != 0 || r2 != 0)
        fail("zeros-lazy-reread", seed);
    }
    g_checks++;
    // the materialization cross : the copy family over the zeros view
    const auto zvec = make_view_vector_range<pi_version_v>(zv);
    if (zvec.size() != z)
      fail("zeros-material-size", seed);
    for (uintlen_t i = 0; i < z; ++i)
      if (zvec[i] != 0)
        fail("zeros-material-values", seed);
    const auto zidx = to_index_vec<pi_version_v>(zv);
    if (zidx.size() != z)
      fail("zeros-to-index-size", seed);
    for (uintlen_t i = 0; i < z; ++i)
      if (zidx[i] != 0)
        fail("zeros-to-index-values", seed);
    // the view holds no state -- the materializations changed nothing
    if (z && zv[uintlen_t(g_div.mod(rng(), z, seed))] != 0)
      fail("zeros-stateless", seed);
    g_checks++;
    // the empty bound
    const auto ze = make_zeros_view<pi_version_v>(uintlen_t{});
    if (uintlen_t(std::ranges::size(ze)) != 0 ||
        std::ranges::begin(ze) != std::ranges::end(ze))
      fail("zeros-empty", seed);
    g_checks++;
  }

  // ( s111d ) word_call_stack_t : the word/frame/object discipline over
  // a mirrored cursor model -- the plain model owns the arena copy +
  // the sp/bp mirrors and re-derives every face 's arithmetic itself .
  // the legality contracts are honored ( pop needs sp > bp -- the
  // empty-stack pop and the pop that would eat the frame 's saved link
  // word are contract violations , never fed ; pop_frame needs bp != 0 )
  // -- only legal sequences are driven .
  {
    struct obj1_t {
      uintlen_t &a;
    };
    struct obj2_t {
      uintlen_t &a;
      uintlen_t &b;
    };
    struct obj3_t {
      uintlen_t &a;
      uintlen_t &b;
      uintlen_t &c;
    };
    constexpr uintlen_t k1 = uintlen_t(sizeof(obj1_t) / sizeof(uintlen_t *));
    constexpr uintlen_t k2 = uintlen_t(sizeof(obj2_t) / sizeof(uintlen_t *));
    constexpr uintlen_t k3 = uintlen_t(sizeof(obj3_t) / sizeof(uintlen_t *));
    const uintlen_t words = uintlen_t(16 + g_div.mod(rng(), 48, seed));
    std::vector<uintlen_t> arena(words);
    for (uintlen_t w = 0; w < words; ++w)
      arena[w] = uintlen_t(0x5eed0000ull + uint64_t(w)); // the sentinels
    std::vector<uintlen_t> mem(arena);                   // the mirror arena
    uintlen_t sp{};
    uintlen_t bp{};
    word_call_stack_t<uintlen_t *> stack{arena.data()};
    const auto check_face = [&]() {
      if (stack.has_data() != (sp != 0))
        fail("stack-has-data", seed);
      if (stack.has_frame() != (bp != 0))
        fail("stack-has-frame", seed);
      if (stack.frame_size() != sp - bp)
        fail("stack-frame-size", seed);
    };
    // the fresh stack : the degenerate faces . pop / pop_frame are NOT
    // fed here -- their contracts ( asserts(stack_pointer) ,
    // asserts(base_pointer) ) own the empty-stack calls
    if (stack.has_data() || stack.has_frame() || stack.frame_size())
      fail("stack-fresh", seed);
    if (stack.sized_push(0) != 0)
      fail("stack-sized-push-zero", seed);
    if (stack.abs_sized_push(0) != 0)
      fail("stack-abs-sized-push-zero", seed);
    if (stack.sized_pop(0) != 0)
      fail("stack-sized-pop-zero", seed);
    g_checks++;
    const uintlen_t steps = uintlen_t(48 + g_div.mod(rng(), 96, seed));
    for (uintlen_t step = 0; step < steps; ++step) {
      const uintlen_t room = words - sp;
      const uintlen_t op = uintlen_t(g_div.mod(rng(), 12, seed));
      if (op == 0) {
        // the word push -- every push writes at the top
        if (!room)
          continue;
        const uintlen_t v = uintlen_t(g_div.mod(rng(), 1 << 20, seed));
        stack.push(v);
        mem[sp++] = v;
      } else if (op == 1) {
        // the word pop -- LIFO , legal only above the frame base ( the
        // contract : asserts(stack_pointer) + the post-decrement
        // base_pointer <= stack_pointer -- a pop at sp == bp would eat
        // the saved link word )
        if (sp == bp)
          continue;
        const uintlen_t want = mem[sp - 1];
        if (stack.pop() != want)
          fail("stack-pop", seed);
        --sp;
      } else if (op == 2) {
        // the frame push -- the OLD bp is stored as the link word , the
        // new base is the old top , the reserved words start at frame
        // offset 0 ( the return is identically 0 )
        const uintlen_t r = uintlen_t(g_div.mod(rng(), 4, seed));
        if (room < 1 + r)
          continue;
        mem[sp] = bp; // the saved link word
        ++sp;
        bp = sp;
        sp += r;
        if (stack.push_frame(r) != 0)
          fail("stack-push-frame", seed);
      } else if (op == 3) {
        // the frame pop -- the unwind restores the saved base
        if (!bp)
          continue;
        const uintlen_t saved = mem[bp - 1];
        stack.pop_frame();
        sp = bp - 1;
        bp = saved;
      } else if (op == 4) {
        // the payload push -- push_object binds the fresh words , the
        // writes through the references land in the ARENA
        if (room < k2)
          continue;
        const uintlen_t slot = sp;
        auto o = stack.template push_object<obj2_t>();
        sp += k2;
        const uintlen_t va = uintlen_t(g_div.mod(rng(), 1 << 12, seed));
        const uintlen_t vb = uintlen_t(g_div.mod(rng(), 1 << 12, seed));
        o.a = va;
        o.b = vb;
        mem[slot] = va;
        mem[slot + 1] = vb;
        if (arena[slot] != va || arena[slot + 1] != vb)
          fail("stack-push-object", seed);
      } else if (op == 5) {
        // the payload pop -- pop_object binds the popped words , the
        // reads see the stored values
        if (sp - bp < k2)
          continue;
        sp -= k2;
        auto o = stack.template pop_object<obj2_t>();
        if (o.a != mem[sp] || o.b != mem[sp + 1])
          fail("stack-pop-object", seed);
      } else if (op == 6) {
        // the frame object push -- push_frame_object opens the frame
        // AND binds the object at the frame base
        if (room < 1 + k3)
          continue;
        mem[sp] = bp; // the saved link word
        ++sp;
        bp = sp; // the new base
        auto o = stack.template push_frame_object<obj3_t>();
        sp += k3; // the object words -- the call reserved them
        const uintlen_t va = uintlen_t(g_div.mod(rng(), 1 << 12, seed));
        const uintlen_t vb = uintlen_t(g_div.mod(rng(), 1 << 12, seed));
        const uintlen_t vc = uintlen_t(g_div.mod(rng(), 1 << 12, seed));
        o.a = va;
        o.b = vb;
        o.c = vc;
        mem[bp] = va;
        mem[bp + 1] = vb;
        mem[bp + 2] = vc;
        if (arena[bp] != va || arena[bp + 1] != vb || arena[bp + 2] != vc)
          fail("stack-push-frame-object", seed);
      } else if (op == 7) {
        // sized_push returns the OLD frame count ( stack - base before
        // the push )
        const uintlen_t k = uintlen_t(g_div.mod(rng(), 4, seed));
        if (room < k)
          continue;
        if (stack.sized_push(k) != sp - bp)
          fail("stack-sized-push", seed);
        sp += k;
      } else if (op == 8) {
        // abs_sized_push returns the ABSOLUTE old top
        const uintlen_t k = uintlen_t(g_div.mod(rng(), 4, seed));
        if (room < k)
          continue;
        if (stack.abs_sized_push(k) != sp)
          fail("stack-abs-sized-push", seed);
        sp += k;
      } else if (op == 9) {
        // the sized pops -- the new frame count / the absolute new top
        const uintlen_t k = uintlen_t(g_div.mod(rng(), 4, seed));
        if (sp - bp < k)
          continue;
        sp -= k;
        if (g_div.mod(rng(), 2, seed) == 0) {
          if (stack.sized_pop(k) != sp - bp)
            fail("stack-sized-pop", seed);
        } else {
          if (stack.abs_sized_pop(k) != sp)
            fail("stack-abs-sized-pop", seed);
        }
      } else if (op == 10) {
        // the object faces direct : abs_object ( the absolute words ) ,
        // object ( the frame-relative words ) , abs_object_impl ( the
        // impl face with the index_sequence offsets ) + the const
        // twins . abs_object_impl is a PUBLIC member template of the
        // struct -- called direct , AND reached through every object
        // face ( abs_object / object / pop_object / push_object /
        // push_frame_object all route through it )
        const uintlen_t pick = uintlen_t(g_div.mod(rng(), 4, seed));
        // the writes never touch a live word ( a saved link or a payload
        // below sp ) : the free region [ sp , words ) only -- a written
        // link word would corrupt pop_frame 's restore ( the arena IS
        // the stack 's storage )
        if (pick == 0) {
          if (words - sp <= k2)
            continue;
          const uintlen_t off =
              sp + uintlen_t(g_div.mod(rng(), words - sp - k2 + 1, seed));
          auto o = stack.template abs_object<obj2_t>(off);
          const uintlen_t va = uintlen_t(g_div.mod(rng(), 1 << 12, seed));
          const uintlen_t vb = uintlen_t(g_div.mod(rng(), 1 << 12, seed));
          o.a = va;
          o.b = vb;
          mem[off] = va;
          mem[off + 1] = vb;
          if (arena[off] != va || arena[off + 1] != vb)
            fail("stack-abs-object", seed);
        } else if (pick == 1) {
          if (words - sp <= k2)
            continue;
          const uintlen_t foff =
              (sp - bp) +
              uintlen_t(g_div.mod(rng(), words - sp - k2 + 1, seed));
          auto o = stack.template object<obj2_t>(foff);
          const uintlen_t va = uintlen_t(g_div.mod(rng(), 1 << 12, seed));
          const uintlen_t vb = uintlen_t(g_div.mod(rng(), 1 << 12, seed));
          o.a = va;
          o.b = vb;
          mem[bp + foff] = va;
          mem[bp + foff + 1] = vb;
          if (arena[bp + foff] != va || arena[bp + foff + 1] != vb)
            fail("stack-object", seed);
        } else if (pick == 2) {
          if (words - sp <= k3)
            continue;
          const uintlen_t off =
              sp + uintlen_t(g_div.mod(rng(), words - sp - k3 + 1, seed));
          auto o = stack.template abs_object_impl<obj3_t>(
              off, std::make_index_sequence<size_t(k3)>{});
          const uintlen_t va = uintlen_t(g_div.mod(rng(), 1 << 12, seed));
          const uintlen_t vb = uintlen_t(g_div.mod(rng(), 1 << 12, seed));
          const uintlen_t vc = uintlen_t(g_div.mod(rng(), 1 << 12, seed));
          o.a = va;
          o.b = vb;
          o.c = vc;
          mem[off] = va;
          mem[off + 1] = vb;
          mem[off + 2] = vc;
          if (arena[off] != va || arena[off + 1] != vb || arena[off + 2] != vc)
            fail("stack-abs-object-impl", seed);
        } else {
          // the const twins -- the const faces still bind the live
          // words ( the iterator is the non-const pointer )
          const word_call_stack_t<uintlen_t *> &cs = stack;
          if (words - sp <= k2)
            continue;
          const uintlen_t off =
              sp + uintlen_t(g_div.mod(rng(), words - sp - k2 + 1, seed));
          auto o = cs.template abs_object_impl<obj2_t>(
              off, std::make_index_sequence<size_t(k2)>{});
          const uintlen_t va = uintlen_t(g_div.mod(rng(), 1 << 12, seed));
          o.a = va; // the write through the CONST face lands in the arena
          mem[off] = va;
          if (arena[off] != va)
            fail("stack-abs-object-impl-const", seed);
          const uintlen_t roff =
              words - 1 - uintlen_t(g_div.mod(rng(), words, seed));
          if (cs.template abs_object<obj1_t>(roff).a != mem[roff])
            fail("stack-abs-object-const", seed);
          if (words - bp >= k1 && words - sp >= k1) {
            const uintlen_t rfoff =
                (sp - bp) +
                uintlen_t(g_div.mod(rng(), words - sp - k1 + 1, seed));
            if (cs.template object<obj1_t>(rfoff).a != mem[bp + rfoff])
              fail("stack-object-const", seed);
          }
        }
      } else {
        // op == 11 : the reads + remain_frame_size -- the drain face is
        // the frame size minus the object header ( stack - base - k )
        const uintlen_t a = uintlen_t(g_div.mod(rng(), words, seed));
        if (stack.word(a) != mem[a])
          fail("stack-word", seed);
        if (sp > bp) {
          const uintlen_t fi = uintlen_t(g_div.mod(rng(), sp - bp, seed));
          if (stack.frame_word(fi) != mem[bp + fi])
            fail("stack-frame-word", seed);
        }
        if (sp - bp >= k2 &&
            stack.template remain_frame_size<obj2_t>() != sp - bp - k2)
          fail("stack-remain", seed);
      }
      check_face();
    }
    // the unwind : every frame pops ( the saved bases restore ) , the
    // pre-frame words drain with pop ( legal -- sp > bp == 0 ) , the
    // untouched sentinel words never moved ( the arena equals the
    // mirror word for word )
    while (bp) {
      const uintlen_t saved = mem[bp - 1];
      stack.pop_frame();
      sp = bp - 1;
      bp = saved;
      check_face();
    }
    while (sp) {
      const uintlen_t want = mem[sp - 1];
      if (stack.pop() != want)
        fail("stack-drain-pop", seed);
      --sp;
      check_face();
    }
    if (stack.has_data() || stack.has_frame())
      fail("stack-drain-tail", seed);
    for (uintlen_t w = 0; w < words; ++w)
      if (arena[w] != mem[w])
        fail("stack-arena", seed);
    g_checks++;
  }

  // ( s111e ) basic_dedup_worklist_t : the ring + flag encoding driven
  // through the public push/pop_next faces , the at_ / ring_ accessors
  // called DIRECT against a word-for-word mirror of the packed store
  // ( my own ring cursor arithmetic -- the enqueue slot wrap + the
  // normalize folds ) . the queue semantics ride the pending-flags +
  // FIFO mirror . the id space stays tiny so the ring wraps many times
  // over its life .
  {
    const uintlen_t kn = uintlen_t(2 + g_div.mod(rng(), 6, seed));
    basic_dedup_worklist_t<pi_version_v, std::vector<uintlen_t>> kwl{
        .data = std::vector<uintlen_t>(kn, 0)};
    std::vector<uintlen_t> mdata(kn, 0); // the encoding mirror
    std::vector<uintlen_t> order{};      // the FIFO mirror
    std::vector<uint8_t> pending(kn, 0);
    uintlen_t q_head{}; // the FIFO mirror 's cursor
    uintlen_t m_head{}; // the ring cursor mirror
    uintlen_t m_tail{}; // the ring cursor mirror
    const auto my_index = [&](uintlen_t i) noexcept {
      return i < kn ? i : i - kn;
    };
    const auto my_enqueue = [&]() noexcept {
      ++m_tail; // the full face is unreachable -- a fresh id exists only while
                // pending < kn
      if (m_head >= kn) {
        m_head -= kn;
        m_tail -= kn;
      }
      return my_index(my_index(m_tail) + kn - 1); // back
    };
    const auto my_dequeue = [&]() noexcept {
      const uintlen_t i = my_index(m_head); // front
      ++m_head;
      if (m_head >= kn) {
        m_head -= kn;
        m_tail -= kn;
      }
      return i;
    };
    const auto q_count = [&]() noexcept {
      return uintlen_t(order.size() - size_t(q_head));
    };
    const uintlen_t steps = uintlen_t(24 + g_div.mod(rng(), 48, seed));
    for (uintlen_t step = 0; step < steps; ++step) {
      if (g_div.mod(rng(), 2, seed)) {
        // the push face -- the return says newly queued vs pending
        const uintlen_t id = uintlen_t(g_div.mod(rng(), kn, seed));
        const bool want_new = !pending[id];
        if (kwl.push(id) != want_new)
          fail("dedup-push", seed);
        if (want_new) {
          const uintlen_t slot = my_enqueue();
          mdata[slot] = (mdata[slot] & 1) | (id << 1); // the payload word
          mdata[id] |= 1;                              // the pending flag
          pending[id] = 1;
          order.push_back(id);
        }
      } else if (kwl.has_next()) {
        // the pop face -- FIFO , the flag clears before the pop returns
        const uintlen_t slot = my_dequeue();
        const uintlen_t want = order[size_t(q_head)];
        ++q_head;
        pending[want] = 0;
        if (kwl.pop_next() != want)
          fail("dedup-order", seed);
        if (mdata[slot] >> 1 != want)
          fail("dedup-slot-payload", seed);
        mdata[want] ^= 1;
        // the mid-drain re push of the just popped id -- the flag
        // cleared BEFORE the pop returned , so the re push must re
        // queue it
        if (g_div.mod(rng(), 3, seed) == 0) {
          if (!kwl.push(want))
            fail("dedup-repush-popped", seed);
          const uintlen_t slot2 = my_enqueue();
          mdata[slot2] = (mdata[slot2] & 1) | (want << 1);
          mdata[want] |= 1;
          pending[want] = 1;
          order.push_back(want);
        }
      }
      // the accessor faces direct : ring_ ( the getter + the setter
      // round trip ) + the at_ word-for-word sweep
      const auto r = kwl.ring_();
      if (r.capacity != kn || r.head != m_head || r.tail != m_tail)
        fail("dedup-ring", seed);
      if (r.size() != q_count())
        fail("dedup-ring-size", seed);
      kwl.ring_(r); // the setter face -- the identity write-back
      for (uintlen_t i = 0; i < kn; ++i)
        if (kwl.at_(i) != mdata[i])
          fail("dedup-at-encoding", seed);
      if (kwl.size() != q_count())
        fail("dedup-size", seed);
      if (kwl.is_empty() != (q_count() == 0))
        fail("dedup-empty", seed);
      if (kwl.has_next() != (q_count() != 0))
        fail("dedup-has-next", seed);
      if (kwl.max_size() != kn)
        fail("dedup-max-size", seed);
    }
    // the drain tail
    while (kwl.has_next()) {
      const uintlen_t slot = my_dequeue();
      const uintlen_t want = order[size_t(q_head)];
      ++q_head;
      pending[want] = 0;
      if (kwl.pop_next() != want)
        fail("dedup-drain", seed);
      if (mdata[slot] >> 1 != want)
        fail("dedup-drain-slot", seed);
      mdata[want] ^= 1;
    }
    if (q_count())
      fail("dedup-drain-tail", seed);
    for (uintlen_t i = 0; i < kn; ++i)
      if (kwl.at_(i) != mdata[i])
        fail("dedup-at-drain", seed);
    g_checks++;
  }

  // ( s111f ) basic_once_worklist_t : the never-clearing flag kernel --
  // the ids share the words with their own flags ( the payload rides
  // the queue slots ' high bits , the flag the low bit , the drain
  // strips the flag bit and never leaks it into an id ) , the at_
  // accessor called direct against the word-for-word mirror , the once
  // discipline against the seen-flags + FIFO mirror . the full face is
  // the caller contract -- an unseen-id push at tail == max_size would
  // write past the store , the seat never feeds it .
  {
    const uintlen_t on = uintlen_t(2 + g_div.mod(rng(), 8, seed));
    basic_once_worklist_t<pi_version_v, std::vector<uintlen_t>> owl{
        .data = std::vector<uintlen_t>(on, 0)};
    std::vector<uintlen_t> mdata(on, 0); // the encoding mirror
    std::vector<uint8_t> seen(on, 0);
    std::vector<uintlen_t> order{}; // the FIFO mirror
    uintlen_t m_head{}, m_tail{};   // the queue cursors
    const uintlen_t steps = uintlen_t(24 + g_div.mod(rng(), 48, seed));
    for (uintlen_t step = 0; step < steps; ++step) {
      if (g_div.mod(rng(), 3, seed)) {
        // the push face -- a seen id returns false FOREVER ( the
        // popped ones too -- the once discipline )
        const uintlen_t id = uintlen_t(g_div.mod(rng(), on, seed));
        const bool want_new = !seen[id];
        if (m_tail == on && want_new)
          continue; // the full face -- only legal sequences
        if (owl.push(id) != want_new)
          fail("once-push", seed);
        if (want_new) {
          mdata[id] |= 1;           // the flag
          mdata[m_tail] |= id << 1; // the payload in the queue slot
          ++m_tail;
          seen[id] = 1;
          order.push_back(id);
        }
      } else if (owl.has_next()) {
        // the pop face -- FIFO , the payload word 's high bits ( the
        // flag bit strips on the shift )
        const uintlen_t want = order[size_t(m_head)];
        if (mdata[m_head] >> 1 != want)
          fail("once-slot-payload", seed);
        ++m_head;
        if (owl.pop_next() != want)
          fail("once-order", seed);
        // the re push of the just popped id must return false : the
        // flag survived the pop ( the once discipline )
        if (owl.push(want))
          fail("once-repush-popped", seed);
      }
      // the at_ sweep -- every word of the store against the mirror
      for (uintlen_t i = 0; i < on; ++i)
        if (owl.at_(i) != mdata[i])
          fail("once-at-encoding", seed);
      if (owl.size() != m_tail - m_head)
        fail("once-size", seed);
      if (owl.is_empty() != (m_tail == m_head))
        fail("once-empty", seed);
      if (owl.is_full() != (m_tail == on))
        fail("once-full", seed);
      if (owl.has_next() != (m_tail != m_head))
        fail("once-has-next", seed);
      if (owl.head != m_head || owl.tail != m_tail)
        fail("once-cursors", seed);
    }
    // the drain : each pushed id exactly once
    while (owl.has_next()) {
      const uintlen_t want = order[size_t(m_head)];
      ++m_head;
      if (owl.pop_next() != want)
        fail("once-drain", seed);
    }
    if (m_tail != m_head)
      fail("once-drain-tail", seed);
    for (uintlen_t i = 0; i < on; ++i)
      if (owl.at_(i) != mdata[i])
        fail("once-at-drain", seed);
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
inline int run_test_graph_fuzz_base_s111_base_stack_views_family(int argc,
                                                                 char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s111_base_stack_views_family",
      [](fn::fuzz_state_t &st) { fn::s111_base_stack_views_family(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
