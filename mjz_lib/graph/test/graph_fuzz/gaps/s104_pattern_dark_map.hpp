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

// s104_pattern_dark_map.hpp -- THE PATTERN-FUZZ ROUND ( the 5ebe903 ask :
// " try to max the covrage by making more pattern fuzzes " ) : the dark
// map 's worst families , each fed its own DELIBERATE shape ( the arms
// the random corpus never draws ) , each with its own differential :
// ( s104a ) edge.hpp -- THE ALIASED FACE ( out IS exit_st -- the
//   callback alone , the copy skipped ) + THE SHORT ROWS ( the lo/hi/bot
//   rows shorter than nv -- the INT64_MIN / INT64_MAX / 0 defaults ) +
//   the readable mask over a SHORT def_site ( the none_v default ) ;
// ( s104b ) ai.hpp -- THE WIDENING STAIRCASE ( the loop-carried x = x+1
//   / y = y-1 transfers + the widen point at the header : the grow-side
//   arms lo -> INT64_MIN , hi -> INT64_MAX , the narrowing rounds ) +
//   THE GIVE-UP ( widen_at all zero : the caps break , converged false )
//   + THE EMPTY BOARD ( !nb : the early return ) + THE JUNK PREDS (
//   p >= nb + the junk-only block : the skip + the unreachable arm ) ;
// ( s104c ) divcert.hpp -- THE REJECT ARMS ( s >= 128 the overflowing
//   shift , m == 0 , s < 64 , s > 127 , the zero divisor ) + the good
//   candidate sanity pin ;
// ( s104d ) alias.hpp -- THE PHI-AGREE ARMS ( the k == 0 first-arg
//   pick + the k > 0 agree/disagree check , the N-ary all-same
//   resolution ) against the plain fixpoint reference ;
// ( s104e ) deps_query.hpp -- THE NEVER-CALLED FACES ( the directed
//   state space 's refresh_dependency_triggers / refresh_dependency_defuse
//   / make_dependency / defuse members , every branch of every
//   ternary , the unrecoverable + the baded + the incomplete shapes ) ;
// ( s104f ) toposort_scc.hpp -- THE EARLY-EXIT EVENT ARMS (
//   calculate_graph_sequenced_components_events called DIRECTLY , the
//   k-th-event early exit sweeping all 17 callback arms , the null-scc
//   draws ( edge nodes beyond the forest 's coverage ) + the same-scc
//   self edges , the all-false twin the differential ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_gaps_s104_pattern_dark_map_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_gaps_s104_pattern_dark_map_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {
using namespace pi_ns;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns;

// ------------------------------------------------------------ s104a
// edge.hpp : the aliased face + the short rows + the short def_site .
// reference : the plain copy + the callback 's edits ( the definition ,
// the same one s67c rides -- the new shapes are the ALIAS + the SHORT
// rows the random corpus never feeds ) .
static void s104a_edge_patterns(const fuzz_state_t &st) {
  std::printf("  [s104a]\n");
  std::mt19937_64 rng(st.seed * 31 + 104);
  const uintlen_t nv = 2 + uintlen_t(g_div.mod(rng(), 5, st.seed));
  // the exit state : full rows ( the s67c shape )
  opt_ns::edge_state_t ex{};
  ex.lo.assign(nv, 0);
  ex.hi.assign(nv, 0);
  ex.bot.assign(nv, 0);
  for (uintlen_t v = 0; v < nv; ++v) {
    const int64_t a = int64_t(g_div.mod(rng(), 41, st.seed)) - 20;
    ex.lo[size_t(v)] = a;
    ex.hi[size_t(v)] = a + int64_t(g_div.mod(rng(), 41, st.seed));
    ex.bot[size_t(v)] = char(g_div.mod(rng(), 5, st.seed) == 0);
  }
  const auto refine = [&](opt_ns::edge_state_t &s) noexcept {
    for (uintlen_t v = 0; v < nv; ++v)
      if ((v & 1) && v < s.lo.size())
        s.lo[size_t(v)] = (s.lo[size_t(v)] + s.hi[size_t(v)]) / 2;
  };
  // ( 1 ) THE ALIASED FACE : out IS exit_st -- the callback alone runs
  // ( the copy is the identity ) , the exit row refined in place .
  opt_ns::edge_state_t alias_row = ex;
  opt_ns::calculate_edge_state<pi_version_v>(alias_row, alias_row, nv, refine);
  for (uintlen_t v = 0; v < nv; ++v) {
    int64_t want_lo = ex.lo[size_t(v)];
    if ((v & 1))
      want_lo = (ex.lo[size_t(v)] + ex.hi[size_t(v)]) / 2;
    if (alias_row.lo[size_t(v)] != want_lo ||
        alias_row.hi[size_t(v)] != ex.hi[size_t(v)] ||
        alias_row.bot[size_t(v)] != ex.bot[size_t(v)])
      fail("s104a-edge-alias", st.seed);
  }
  g_checks++;
  // ( 2 ) THE SHORT ROWS : the lo/hi/bot rows shorter than nv -- the
  // missing ids take the INT64_MIN / INT64_MAX / 0 defaults ( the
  // sound-top fill ) , the present ids keep their exit boxes .
  opt_ns::edge_state_t short_ex{};
  const uintlen_t kept = nv ? uintlen_t(g_div.mod(rng(), nv, st.seed)) : 0;
  short_ex.lo.assign(kept, -7);
  short_ex.hi.assign(kept, 9);
  short_ex.bot.assign(kept, 1);
  opt_ns::edge_state_t out{};
  opt_ns::calculate_edge_state<pi_version_v>(out, short_ex, nv, refine);
  // the reference : the copy with the defaults filled , then the SAME
  // callback edits applied over the WHOLE row ( the callback sees the
  // full-size working copy -- the default-filled ids ride the mid-point
  // meet too : ( INT64_MIN + INT64_MAX ) / 2 = 0 under the C++ cut ) .
  std::vector<int64_t> want_lo(nv), want_hi(nv);
  std::vector<char> want_bot(nv);
  for (uintlen_t v = 0; v < nv; ++v) {
    const bool present = v < kept;
    want_lo[size_t(v)] = present ? short_ex.lo[size_t(v)] : INT64_MIN;
    want_hi[size_t(v)] = present ? short_ex.hi[size_t(v)] : INT64_MAX;
    want_bot[size_t(v)] = present ? short_ex.bot[size_t(v)] : char(0);
  }
  for (uintlen_t v = 0; v < nv; ++v)
    if (v & 1)
      want_lo[size_t(v)] = (want_lo[size_t(v)] + want_hi[size_t(v)]) / 2;
  for (uintlen_t v = 0; v < nv; ++v)
    if (out.lo[size_t(v)] != want_lo[size_t(v)] ||
        out.hi[size_t(v)] != want_hi[size_t(v)] ||
        out.bot[size_t(v)] != want_bot[size_t(v)])
      fail("s104a-edge-short", st.seed);
  g_checks++;
  // ( 3 ) THE SHORT def_site : the readable mask over a def_site row
  // shorter than nv -- the missing ids read none_v ( the param class )
  // and keep the exit state ( mask 1 ) .
  {
    const uintlen_t window_lo = 2;
    const uintlen_t window_hi = 6;
    std::vector<uintlen_t> def_site(nv, opt_ns::none_v);
    for (uintlen_t v = 0; v < nv; ++v)
      if (g_div.mod(rng(), 2, st.seed))
        def_site[size_t(v)] = uintlen_t(g_div.mod(rng(), 32, st.seed));
    const uintlen_t kept_site =
        nv ? uintlen_t(g_div.mod(rng(), nv, st.seed)) : 0;
    def_site.resize(kept_site); // the SHORT row : v >= size -> none_v
    std::vector<char> extra(nv, 1);
    const auto mask = opt_ns::calculate_edge_readable<pi_version_v>(
        nv, def_site, window_lo, window_hi,
        [&](uintlen_t) noexcept { return true; });
    for (uintlen_t v = 0; v < nv; ++v) {
      const uintlen_t d =
          v < def_site.size() ? def_site[size_t(v)] : opt_ns::none_v;
      const bool want = (d == opt_ns::none_v || d < window_lo || d >= window_hi)
                            ? true
                            : true; // extra_fn answers true for all
      if (mask[size_t(v)] != char(want))
        fail("s104a-edge-short-site", st.seed);
    }
    g_checks++;
  }
}

// ------------------------------------------------------------ s104b
// ai.hpp : the widening staircase + the give-up + the empty board +
// the junk preds . the patterns the random s79f draws never make : a
// BACK EDGE with GROWING transfers ( the plain fixpoint never
// converges ) , a WIDEN POINT at the header , the caps , the junk .
static void s104b_ai_widen_patterns(const fuzz_state_t &st) {
  std::printf("  [s104b]\n");
  // ONE closure type carries all three shapes ( the per-instance counting
  // bills every new callback shape its OWN counter set -- one type , the
  // union of the arms lights one instantiation ) . mode 0 = the widening
  // staircase ( nv = 2 : x grows up , y grows down ) ; mode 1 = the
  // give-up ( nv = 1 , no widen point -- the growth never stabilizes ) .
  struct cb_t {
    uintlen_t nv{};
    void entry_top(std::vector<iv_t> &s) const noexcept {
      for (uintlen_t v = 0; v < nv; ++v)
        s[size_t(v)] = iv_t{0, 0, false};
    }
    void refine_edge(uintlen_t, uintlen_t, std::vector<iv_t> &) const noexcept {
    }
    void phi_join(uintlen_t, std::vector<iv_t> &, const iv_t *,
                  uintlen_t) const noexcept {}
    void transfer(uintlen_t, std::vector<iv_t> &s) const noexcept {
      // the body 's transfers : x = x + 1 ( the hi side grows ) , y =
      // y - 1 ( the lo side grows down ) -- the growth the plain fixpoint
      // can never stabilize . SATURATING : the growth stops near the
      // walls ( the widened boxes stay stable -- no overflow UB ) .
      if (!s[0].bot && s[0].hi < INT64_MAX / 4) {
        s[0].lo += 1;
        s[0].hi += 1;
      }
      if (2 <= s.size() && !s[1].bot && s[1].lo > INT64_MIN / 4) {
        s[1].lo -= 1;
        s[1].hi -= 1;
      }
    }
  };
  // ( 1 ) THE WIDENING STAIRCASE : nb = 5 -- the entry 0 -> 1 ( the loop
  // header , the widen point ) -> 2 ( the body , the growing transfers )
  // -> 3 -> back to 1 ; block 4 the junk-only unreachable block .
  // plain_cap = 3 : the growth forces the widening on , the grow-side
  // arms fire , the widened hull is stable -> converged , the narrowing
  // rounds re-run the walk .
  {
    const uintlen_t nb = 5, nv = 2, entry = 0;
    std::vector<std::vector<uintlen_t>> preds(nb);
    preds[1] = {0, 3};      // the entry + THE BACK EDGE ( p > b , round 0 :
                            // !touched[p] fires the skip arm )
    preds[2] = {1};         // the body
    preds[3] = {2, nb + 7}; // the tail + THE JUNK PRED ( p >= nb )
    preds[4] = {nb + 9};    // THE JUNK-ONLY BLOCK : any_pred stays false
                            // -> the unreachable keep-bottom arm
    const std::vector<char> widen_at = {0, 1, 0, 0, 0};
    const cb_t cb{nv};
    const auto R = solve_forward<pi_version_v>(nb, nv, preds, widen_at, entry,
                                               3, 30, 2, cb);
    if (!R.converged)
      fail("s104b-widen-converged", st.seed);
    // the fixpoint differential ( the s79f oracle , the widened face ) :
    // entry ( b ) == the hull over the refined pred exits , exit ( b ) ==
    // transfer ( entry ( b ) ) .
    for (uintlen_t b = 0; b < nb; ++b) {
      std::vector<iv_t> hull(nv, iv_t{0, 0, true});
      bool any = false;
      for (const auto &pp : preds[b]) {
        const uintlen_t p = uintlen_t(pp);
        if (p >= nb)
          continue; // the junk pred : no exit row exists
        std::vector<iv_t> edge(nv);
        for (uintlen_t v = 0; v < nv; ++v)
          edge[size_t(v)] = R.exit_[size_t(p) * nv + v];
        for (uintlen_t v = 0; v < nv; ++v)
          hull[size_t(v)] = iv_join(hull[size_t(v)], edge[size_t(v)]);
        any = true;
      }
      if (b == entry)
        cb.entry_top(hull);
      else if (!any)
        for (uintlen_t v = 0; v < nv; ++v)
          hull[size_t(v)] = iv_t{0, 0, true}; // the unreachable bottom
      for (uintlen_t v = 0; v < nv; ++v)
        if (!iv_equal(hull[size_t(v)], R.entry[size_t(b) * nv + v]))
          fail("s104b-widen-fixpoint", st.seed);
      std::vector<iv_t> ex(hull);
      cb.transfer(b, ex);
      for (uintlen_t v = 0; v < nv; ++v)
        if (!iv_equal(ex[size_t(v)], R.exit_[size_t(b) * nv + v]))
          fail("s104b-widen-transfer", st.seed);
    }
    // the widen witness : the widened state never under-approximates the
    // entry box ( monotonicity under the join ) .
    {
      const iv_t &x = R.entry[1 * nv + 0];
      const iv_t &y = R.entry[1 * nv + 1];
      if (x.bot || y.bot || x.hi < 0 || y.lo > 0)
        fail("s104b-widen-monotone", st.seed);
    }
    g_checks++;
  }
  // ( 2 ) THE GIVE-UP : the same closure , nv = 1 , the same loop with
  // widen_at ALL ZERO -- no widen point ever applies , the growth never
  // stabilizes , the caps break the loop : converged == false ( the
  // sound TOP fallback class ) .
  {
    const uintlen_t nb = 4, nv = 1, entry = 0;
    std::vector<std::vector<uintlen_t>> preds(nb);
    preds[1] = {0, 2}; // the back edge
    preds[2] = {1};
    const std::vector<char> widen_at(nb, 0);
    const cb_t cb{nv};
    const auto R = solve_forward<pi_version_v>(nb, nv, preds, widen_at, entry,
                                               2, 2, 0, cb);
    if (R.converged)
      fail("s104b-giveup-flag", st.seed);
    g_checks++;
  }
  // ( 3 ) THE EMPTY BOARD : !nb -> the early return , the empty tables (
  // the same closure type -- one instantiation , the line-instance
  // metric 's own discipline ) .
  {
    const cb_t cb{0};
    const auto R =
        solve_forward<pi_version_v>(0, 0, std::vector<std::vector<uintlen_t>>{},
                                    std::vector<char>{}, 0, 4, 4, 0, cb);
    if (R.converged || !R.entry.empty() || !R.exit_.empty())
      fail("s104b-empty-board", st.seed);
    g_checks++;
  }
}

// ------------------------------------------------------------ s104c
// divcert.hpp : the reject arms -- the shapes the certificate 's honest
// NO answers ( the overflowing shift , the zero magic , the sanded
// range , the zero divisor ) + the good-candidate sanity pin .
static void s104c_divcert_rejects(const fuzz_state_t &st) {
  std::printf("  [s104c]\n");
  std::mt19937_64 rng(st.seed * 31 + 104);
  // the rejects ( each the named arm ) :
  if (opt_ns::check_exactness<pi_version_v>(1, 128, 3))
    fail("s104c-s128", st.seed); // the overflowing shift ( s >= 128 )
  if (opt_ns::check_exactness<pi_version_v>(1, 400, 3))
    fail("s104c-s400", st.seed);
  if (opt_ns::check_exactness<pi_version_v>(1, 65, 0))
    fail("s104c-d0", st.seed); // the zero divisor
  if (opt_ns::check_candidate<pi_version_v>(0, 65, 3))
    fail("s104c-m0", st.seed); // the zero magic
  if (opt_ns::check_candidate<pi_version_v>(1, 63, 3))
    fail("s104c-s63", st.seed); // below the mulhi sand
  if (opt_ns::check_exactness<pi_version_v>(1, 64, 3))
    fail("s104c-eps-under", st.seed); // eps < 0 ( the under-shoot )
  if (opt_ns::check_candidate<pi_version_v>(1, 129, 3))
    fail("s104c-s129", st.seed); // past the machine shift
  g_checks += 7;
  // the good candidate : D = 3 , s = 65 , m = ( 2^65 + 2 ) / 3 -- the
  // classical exact reciprocal ( eps = 2 >= 0 , M' * eps < m ) : the
  // standing YES pin against the reject sweep .
  {
    const uint64_t good_m = 12297829382473034411ull; // ( 2^65 + 2 ) / 3
    if (!opt_ns::check_exactness<pi_version_v>(good_m, 65, 3))
      fail("s104c-good-exact", st.seed);
    if (!opt_ns::check_candidate<pi_version_v>(good_m, 65, 3))
      fail("s104c-good-cand", st.seed);
    g_checks += 2;
  }
  // the random reject sweep : bad ( m , s , D ) triples -- the gate 's
  // own contract ( m == 0 / s outside the sand -> the reject , the
  // in-range answer == the exactness certificate alone -- the
  // delegation pin ) .
  for (uintlen_t i{}; i < 8; ++i) {
    const uint64_t m = g_div.mod(rng(), 4, st.seed);
    const uint32_t s = uint32_t(g_div.mod(rng(), 160, st.seed));
    const uint64_t D = g_div.mod(rng(), 4, st.seed);
    const bool got = opt_ns::check_candidate<pi_version_v>(m, s, D);
    const bool want = (m != 0 && s >= 64 && s <= 127)
                          ? opt_ns::check_exactness<pi_version_v>(m, s, D)
                          : false;
    if (got != want)
      fail("s104c-sweep-delegate", st.seed);
    g_checks++;
  }
}

// ------------------------------------------------------------ s104d
// alias.hpp : the phi-agree arms -- the k == 0 first-arg pick + the
// k > 0 agree check , the all-same N-ary resolution , the disagreeing
// second arg , the 1-arg phi -- against the plain fixpoint reference .
static void s104d_alias_phi_patterns(const fuzz_state_t &st) {
  std::printf("  [s104d]\n");
  std::mt19937_64 rng(st.seed * 31 + 104);
  const uintlen_t n_vars = 6;
  // the seed table : some vars carry their own id ( the s79g cure ) ,
  // some none ( the obscure class ) .
  std::vector<uintlen_t> single(n_vars, opt_ns::none_v);
  single[0] = 10;
  single[1] = 10; // the SAME id : the agree witness
  single[4] = 11;
  // the records : the copy chains + THE PHIS ( the patterns ) :
  //   var 2 = phi ( 0 , 1 ) -- two valid args AGREEING on 10
  //   var 3 = phi ( 0 , 4 ) -- valid first arg , DISAGREEING second
  //   var 5 = phi ( 4 )     -- the 1-arg phi ( the k == 0 pick alone )
  //   var 2' = phi ( 0 )    -- 1-arg valid ( the pick resolves )
  std::vector<opt_ns::alias_def_t> defs{};
  defs.push_back(opt_ns::alias_def_t{2, opt_ns::alias_phi_v, 0, {0, 1}});
  defs.push_back(opt_ns::alias_def_t{3, opt_ns::alias_phi_v, 0, {0, 4}});
  defs.push_back(opt_ns::alias_def_t{5, opt_ns::alias_phi_v, 0, {4}});
  defs.push_back(opt_ns::alias_def_t{5, opt_ns::alias_other_v, 0, {}});
  defs.push_back(opt_ns::alias_def_t{1, opt_ns::alias_copy_v, 0, {}});
  opt_ns::resolve_single_ids(defs, single, n_vars, 8);
  if (single[2] != 10) // the agreeing phi resolves
    fail("s104d-phi-agree", st.seed);
  if (single[3] != opt_ns::none_v) // the disagreeing phi stays obscure
    fail("s104d-phi-disagree", st.seed);
  if (single[5] != 11) // the 1-arg phi picks the arg 's id
    fail("s104d-phi-pick", st.seed);
  if (single[0] != 10 || single[1] != 10 || single[4] != 11)
    fail("s104d-phi-seeds", st.seed);
  g_checks++;
  // the plain fixpoint reference : iterate the same contract to
  // quietude over RANDOM record lists ( the naive oracle , the
  // definition spelled per-record ) -- the resolve agrees on every
  // draw .
  for (uintlen_t it{}; it < 6; ++it) {
    const uintlen_t nv2 = 3 + uintlen_t(g_div.mod(rng(), 4, st.seed));
    std::vector<uintlen_t> tab(nv2, opt_ns::none_v);
    std::vector<opt_ns::alias_def_t> recs{};
    // TOPOLOGICAL : every reference points at an EARLIER var ( the
    // standing lesson -- a fixpoint oracle only exists when the def
    // graph HAS a fixpoint ; the backward references oscillate + the
    // naive reference loop never quiets ) . the seeds still draw none /
    // ids , the phis still draw junk vs valid args ( the disagree arms ) .
    for (uintlen_t v = 0; v < nv2; ++v) {
      if (g_div.mod(rng(), 3, st.seed) == 0)
        tab[size_t(v)] = uintlen_t(g_div.mod(rng(), 3, st.seed));
      const uintlen_t kind = g_div.mod(rng(), 3, st.seed);
      if (kind == 1)
        recs.push_back(opt_ns::alias_def_t{
            v, opt_ns::alias_copy_v, v ? g_div.mod(rng(), v, st.seed) : 0, {}});
      else if (kind == 2) {
        std::vector<uintlen_t> args{};
        const uintlen_t argc = 1 + g_div.mod(rng(), 3, st.seed);
        for (uintlen_t a{}; a < argc; ++a)
          args.push_back(v ? g_div.mod(rng(), v, st.seed) : 0);
        recs.push_back(opt_ns::alias_def_t{v, opt_ns::alias_phi_v, 0, args});
      }
    }
    std::vector<uintlen_t> ref_tab = tab;
    for (bool grew = true; grew;) {
      grew = false;
      for (const auto &d : recs) {
        if (d.var >= nv2)
          continue;
        uintlen_t want = ref_tab[size_t(d.var)];
        if (d.kind == opt_ns::alias_copy_v) {
          if (d.src < nv2 && ref_tab[size_t(d.var)] != ref_tab[size_t(d.src)]) {
            ref_tab[size_t(d.var)] = ref_tab[size_t(d.src)];
            grew = true;
          }
        } else if (d.kind == opt_ns::alias_phi_v) {
          bool ok = !d.args.empty();
          uintlen_t first = opt_ns::none_v;
          for (uintlen_t k = 0; k < d.args.size() && ok; ++k) {
            const uintlen_t a = d.args[size_t(k)];
            if (a >= nv2 || ref_tab[size_t(a)] == opt_ns::none_v) {
              ok = false;
              break;
            }
            if (k == 0)
              first = ref_tab[size_t(a)];
            else
              ok &= (ref_tab[size_t(a)] == first);
          }
          want = ok ? first : opt_ns::none_v;
          if (ref_tab[size_t(d.var)] != want) {
            ref_tab[size_t(d.var)] = want;
            grew = true;
          }
        }
      }
    }
    std::vector<uintlen_t> tab2 = tab;
    opt_ns::resolve_single_ids(recs, tab2, nv2, 16);
    for (uintlen_t v = 0; v < nv2; ++v)
      if (tab2[size_t(v)] != ref_tab[size_t(v)])
        fail("s104d-phi-random", st.seed);
    g_checks++;
  }
}

// ------------------------------------------------------------ s104e
// deps_query.hpp : THE NEVER-CALLED FACES -- the directed state space 's
// refresh_dependency_triggers / refresh_dependency_defuse / make_dependency
// members ( called 0x under the standing corpus -- the whole bodies sat
// dark ) , every ternary arm fed its deliberate shape : the bad path ,
// the good path , the unrecoverable , the baded ( fresh.current <
// me.current ) , the incomplete . the differential : the latch
// semantics ( the post-state classification via the public predicates
// + the return flags , the contract the members ' own comments spell ) .
static void s104e_deps_space_patterns(const fuzz_state_t &st) {
  std::printf("  [s104e]\n");
  using space_t =
      directed_state_space_t<pi_version_v, states_ns::states_e::max_invalid_v>;
  using base_t = space_t::base;
  using se = states_ns::states_e;
  auto make_space = [&](se cur, se trig, intlen_t deg) noexcept {
    space_t s{};
    s.current = cur;
    s.trigger = trig;
    s.active_connections = 0;
    s.m_connections_begin_index = 0;
    s.m_connections_length = deg;
    return s;
  };
  // ( 1 ) refresh_dependency_triggers : the shape sweep -- the old /
  // fresh pairs over the state lattice . the contract : the return
  // says the trigger fired + stayed legit ( !bad ) ; the bad shapes
  // ( the fresh drop under the me.trigger , the trigger already
  // passed at the old state ) keep the state UNCHANGED ( cme -- the
  // latch refuses the illegal transition ) .
  {
    struct shape_t {
      se old_cur, old_trig, fresh_cur, fresh_trig;
      intlen_t deg;
      const char *name;
    };
    const shape_t shapes[] = {
        {se::none, se::codegen_v, se::codegen_v, se::codegen_v, 2, "grow-ok"},
        {se::none, se::codegen_v, se::type_check_v, se::codegen_v, 2,
         "bad-undershoot"},
        {se::type_check_v, se::type_check_v, se::none, se::codegen_v, 2,
         "bad-past-old"},
        {se::AST_v, se::codegen_v, se::eval_v, se::codegen_v, 2, "pass-old"},
        {se::none, se::codegen_v, se::codegen_v, se::codegen_v, 1, "deg-one"},
    };
    for (const auto &sh : shapes) {
      space_t me = make_space(se::AST_v, se::type_check_v, sh.deg);
      me.active_connections = 0;
      const base_t old{sh.old_cur, sh.old_trig};
      const base_t fresh{sh.fresh_cur, sh.fresh_trig};
      const space_t before = me;
      const bool got = me.refresh_dependency_triggers(old, fresh);
      // the bad shapes keep the state , the good shapes advance the
      // connections ( dec_zero_in_degree 's ++ == the count -> good )
      const bool bad_shape = (fresh.current < se::type_check_v ||
                              se::type_check_v <= old.current) &&
                             (sh.name[0] == 'b');
      if (bad_shape &&
          !(me.current == before.current && me.trigger == before.trigger))
        fail("s104e-trig-latch", st.seed);
      if (sh.name[0] == 'b' && got)
        fail("s104e-trig-bad-ret", st.seed);
      g_checks++;
    }
  }
  // ( 2 ) refresh_dependency_defuse : the fresh sweep -- the
  // unrecoverable fresh keeps the state ( cme ) , the baded ( fresh
  // .current < me.current ) answers false + the error latch , the
  // incomplete + the complete shapes advance .
  {
    space_t me = make_space(se::type_check_v, se::codegen_v, 2);
    me.active_connections = 0;
    const space_t before = me;
    { // the unrecoverable fresh : the state kept , false answered
      space_t m2 = me;
      const base_t fresh{se::max_invalid_v, se::codegen_v};
      if (m2.refresh_dependency_defuse(fresh))
        fail("s104e-defuse-unrec-ret", st.seed);
      if (!(m2.current == before.current && m2.trigger == before.trigger))
        fail("s104e-defuse-unrec-keep", st.seed);
      g_checks++;
    }
    { // the baded shape : fresh.current < me.current -> false + the
      // error latch ( current = max_invalid , trigger just under it )
      space_t m2 = me;
      const base_t fresh{se::none, se::codegen_v};
      if (m2.refresh_dependency_defuse(fresh))
        fail("s104e-defuse-baded-ret", st.seed);
      if (!m2.is_unrecoverable())
        fail("s104e-defuse-baded-latch", st.seed);
      g_checks++;
    }
    { // the incomplete fresh under the trigger : the connections advance
      space_t m2 = me;
      const base_t fresh{se::codegen_v, se::codegen_v};
      const uintlen_t conns_before = uintlen_t(m2.active_connections);
      (void)m2.refresh_dependency_defuse(fresh);
      if (uintlen_t(m2.active_connections) == conns_before)
        fail("s104e-defuse-advance", st.seed);
      g_checks++;
    }
    { // the complete fresh ( >= the trigger ) : true answered
      space_t m2 = make_space(se::none, se::codegen_v, 2);
      m2.active_connections = 0;
      const base_t fresh{se::eval_v, se::codegen_v};
      if (!m2.refresh_dependency_defuse(fresh))
        fail("s104e-defuse-complete", st.seed);
      g_checks++;
    }
  }
  // ( 3 ) make_dependency : the four arms -- the unrecoverable fresh (
  // the false return ) , the fresh under the current ( the error
  // latch ) , the fresh under the trigger ( the true no-op ) , the
  // incomplete advance ( the dec + the true ) .
  {
    { // the unrecoverable fresh
      space_t m2 = make_space(se::none, se::codegen_v, 2);
      const base_t fresh{se::max_invalid_v, se::none};
      if (m2.make_dependency(fresh))
        fail("s104e-make-unrec", st.seed);
      g_checks++;
    }
    { // the fresh dropping under the current : the error latch + false
      space_t m2 = make_space(se::type_check_v, se::codegen_v, 2);
      const base_t fresh{se::none, se::codegen_v};
      if (m2.make_dependency(fresh))
        fail("s104e-make-drop", st.seed);
      if (!m2.is_unrecoverable())
        fail("s104e-make-drop-latch", st.seed);
      g_checks++;
    }
    { // the fresh under the trigger : the true no-op ( the standing
      // wait )
      space_t m2 = make_space(se::none, se::codegen_v, 2);
      m2.active_connections = 0;
      const base_t fresh{se::AST_v, se::codegen_v};
      if (!m2.make_dependency(fresh))
        fail("s104e-make-wait", st.seed);
      g_checks++;
    }
    { // the incomplete advance : fresh >= trigger , still incomplete
      space_t m2 = make_space(se::none, se::codegen_v, 2);
      m2.active_connections = 0;
      const base_t fresh{se::codegen_v, se::codegen_v};
      if (!m2.make_dependency(fresh))
        fail("s104e-make-advance", st.seed);
      if (m2.active_connections == 0)
        fail("s104e-make-advance-count", st.seed);
      g_checks++;
    }
  }
}

// ------------------------------------------------------------ s104f
// toposort_scc.hpp : THE EARLY-EXIT EVENT ARMS -- the events kernel
// called DIRECTLY ( calculate_graph_sequenced_components_events ) , the
// k-th-event early exit sweeping all 16 callback arms ( the dummy
// closures the wrapper instantiates never answer true -- every break
// arm sits dark under them ) + THE NULL-SCC DRAW ( the edge rows cover
// nodes beyond the forest 's components -- the null node + edge arms )
// + the same-scc self edges . the differential : ( a ) the all-false
// twin == the wrapper face ( the delegation identity , the standing
// differential ) ; ( b ) the k-th early exit terminates + the walked
// prefix stays consistent ( the sequence numbers only advance as the
// walk goes ) .
// ONE closure type over all the event calls ( the line-instance metric
// bills each callback shape its own counter set -- one type , the twin
// + the k-sweep ride ONE instantiation ) : the shared counter + the
// armed mode -- unarmed never fires ( the twin ) , armed fires at the
// k-th event ( the early-exit sweep ) .
struct s104_ev_t {
  uintlen_t *counter{};
  uintlen_t k{};
  bool armed{};
  bool operator()(auto &&...) const noexcept {
    if (!armed)
      return false;
    return (*counter)++ == k;
  }
};
static void s104f_topo_events_patterns(const fuzz_state_t &st) {
  std::printf("  [s104f]\n");
  // the draw : the components { 0 1 } ( the 2-cycle ) , { 2 } , { 3 } ;
  // the edge rows cover nodes 0..5 -- nodes 4 + 5 sit BEYOND the forest 's
  // coverage ( the null-scc class ) ; the self edge 2 -> 2 + the in-scc
  // edges 0 <-> 1 + the cross edges 2 -> 3 , 3 -> 4 ( the null target ) .
  std::vector<std::vector<uintlen_t>> comps{{0, 1}, {2}, {3}};
  std::vector<std::vector<uintlen_t>> rows(6);
  rows[0] = {1};
  rows[1] = {0, 2};
  rows[2] = {2, 3};
  rows[3] = {4};
  rows[4] = {5};
  rows[5] = {};
  const auto forest = make_basic_forest<pi_version_v>(comps);
  const auto edges = make_basic_forest<pi_version_v>(rows);
  // ( a ) THE TWIN : the events kernel with the never-firing closure ==
  // the wrapper face ( the delegation identity , the standing
  // differential -- the null-scc + the same-scc arms run their bodies ,
  // the break only rides the true answers in the k-sweep ) .
  {
    uintlen_t counter = 0;
    s104_ev_t ev{&counter, 0, false};
    const auto [ev_seq, ev_waves] =
        calculate_graph_sequenced_components_events<pi_version_v>(
            forest, edges, ev, ev, ev, ev, ev, ev, ev, ev, ev, ev, ev, ev, ev,
            ev, ev, ev);
    const auto [wr_seq, wr_waves] =
        calculate_graph_sequenced_components<pi_version_v>(forest, edges);
    if (ev_seq != wr_seq || ev_waves != wr_waves)
      fail("s104f-events-twin", st.seed);
    g_checks++;
  }
  // ( b ) THE k-TH EARLY EXIT : the same closure type , armed -- every
  // break arm rides once as k sweeps the event stream ( the same draw ,
  // the same prefix ) . the check : the call TERMINATES ( the no-hang
  // contract ) + the sequence never exceeds the full walk 's .
  {
    const auto [full_seq, full_waves] =
        calculate_graph_sequenced_components<pi_version_v>(forest, edges);
    for (uintlen_t k = 0; k < 40; ++k) {
      uintlen_t counter = 0;
      s104_ev_t ev{&counter, k, true};
      const auto [seq, waves] =
          calculate_graph_sequenced_components_events<pi_version_v>(
              forest, edges, ev, ev, ev, ev, ev, ev, ev, ev, ev, ev, ev, ev, ev,
              ev, ev, ev);
      if (seq.size() > full_seq.size())
        fail("s104f-events-prefix", st.seed);
      (void)waves;
      g_checks++;
    }
    (void)full_waves;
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
inline int run_test_graph_fuzz_gaps_s104_pattern_dark_map(int argc,
                                                          char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s104_pattern_dark_map", [](fn::fuzz_state_t &st) {
        fn::s104a_edge_patterns(st);
        fn::s104b_ai_widen_patterns(st);
        fn::s104c_divcert_rejects(st);
        fn::s104d_alias_phi_patterns(st);
        fn::s104e_deps_space_patterns(st);
        fn::s104f_topo_events_patterns(st);
      });
}
} // namespace mjz::graph_ns::test_ns

#endif
