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

// the s79 round ( the aaf57dd coverage ask ) : the opt family 's
// VALUE faces -- the pure-math members the coverage audit found
// unfuzzed : the interval lattice ( iv_equal / iv_join / iv_narrow /
// the three excludes predicates ) , the linform scale + cost faces ,
// sccp 's meet , vn 's mixed_sort_key , divcert 's exactness
// certificate , ai 's solve_forward fixpoint + edge_state_at query ,
// alias 's resolve_single_ids fixpoint , constraints ' inf sentinel .
// every oracle is brute value math -- zero runtime cost .
// appended at the stream 's end -- the earlier sections ' draws stay
// put .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_s79_value_faces_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_s79_value_faces_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns;

static void s79_opt_value_faces(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  {
    // ---- s79a : the interval lattice -----------------------------
    for (int trial = 0; trial < 24; ++trial) {
      auto draw_iv = [&](void) noexcept -> iv_t {
        if (trial % 7 == 0)
          return iv_t{0, 0, true};
        const int64_t lo = int64_t(rng() % 64) - 32;
        const int64_t hi = lo + int64_t(rng() % 64);
        return iv_t{lo, hi, false};
      };
      const iv_t a = draw_iv(), b = draw_iv();
      // iv_join : the hull , bot the identity
      {
        const iv_t j = iv_join(a, b);
        iv_t want = a;
        if (a.bot)
          want = b;
        else if (!b.bot)
          want =
              iv_t{a.lo < b.lo ? a.lo : b.lo, a.hi > b.hi ? a.hi : b.hi, false};
        if (!iv_equal(j, want))
          fail("iv-join", seed);
      }
      // iv_narrow : the tighter non-empty meet , bot skips
      {
        iv_t got = a;
        iv_narrow(got, b);
        iv_t want = a;
        if (!a.bot && !b.bot) {
          const int64_t lo = b.lo > a.lo ? b.lo : a.lo;
          const int64_t hi = b.hi < a.hi ? b.hi : a.hi;
          if (lo <= hi)
            want = iv_t{lo, hi, false};
        }
        if (!iv_equal(got, want))
          fail("iv-narrow", seed);
      }
      // the three excludes predicates : membership spelled by brute
      {
        const bool want0 = a.bot || a.hi < 0 || a.lo > 0;
        const bool want1 = a.bot || a.hi < -1 || a.lo > -1;
        const bool want2 = a.bot || a.lo > INT64_MIN;
        if (iv_excludes_zero(a) != want0 || iv_excludes_minus1(a) != want1 ||
            iv_excludes_min(a) != want2)
          fail("iv-excludes", seed);
      }
    }
    // ---- s79b : lin_scale + lin_cost -----------------------------
    for (int trial = 0; trial < 16; ++trial) {
      lin_form_t L{};
      const uintlen_t nt = 1 + uintlen_t(rng() % 3);
      for (uintlen_t k = 0; k < nt; ++k)
        lin_term(L, int64_t(rng() % 9) - 4, 2 + uintlen_t(rng() % 5));
      lin_const(L, int64_t(rng() % 9) - 4, int64_t(rng() % 9) - 4);
      const int64_t k = int64_t(rng() % 17) - 8;
      // lin_scale : every term and the constant scale with wrap
      {
        lin_form_t got = L;
        lin_scale(got, k);
        if (k == 0) {
          if (!got.t.empty() || got.c != 0)
            fail("lin-scale-zero", seed);
        } else {
          lin_form_t want = L;
          want.c = int64_t(uint64_t(L.c) * uint64_t(k));
          for (auto &p : want.t)
            p.second = int64_t(uint64_t(p.second) * uint64_t(k));
          if (!lin_equal(got, want))
            fail("lin-scale", seed);
        }
      }
      // lin_cost : the emission price from the contract
      {
        const uintlen_t got = lin_cost(L);
        uintlen_t want = 0;
        uintlen_t terms = 0;
        bool first = true;
        for (const auto &p : L.t) {
          if (p.second == 0)
            continue;
          ++terms;
          want += first ? (p.second == 1 ? 0u : 2u)
                        : (p.second == 1 || p.second == -1 ? 1u : 3u);
          first = false;
        }
        if (!terms)
          want = 1;
        else if (L.c != 0)
          want += 2;
        if (!want)
          want = 1;
        if (got != want)
          fail("lin-cost", seed);
      }
    }
    // ---- s79c : sccp_meet ( the exhaustive lattice table ) -------
    for (int a = 0; a < 3; ++a)
      for (int b = 0; b < 3; ++b)
        for (int av = 0; av < 2; ++av)
          for (int bv = 0; bv < 2; ++bv) {
            const uint8_t ta = uint8_t(a), tb = uint8_t(b);
            // the pools must SHARE a value : the equal arm ( av == vb )
            // stayed dark while the two pools were disjoint sets
            const int64_t va = av * 7 - 3, vb = bv * 5 - 3;
            uint8_t r = 9;
            int64_t rc = -99;
            sccp_meet(ta, va, tb, vb, r, rc);
            uint8_t wr = 9;
            int64_t wrc = -99;
            if (ta == sccp_top_v) {
              wr = tb;
              wrc = vb;
            } else if (tb == sccp_top_v) {
              wr = ta;
              wrc = va;
            } else if (ta == sccp_od_v || tb == sccp_od_v) {
              wr = sccp_od_v;
            } else if (va == vb) {
              wr = sccp_cn_v;
              wrc = va;
            } else {
              wr = sccp_od_v;
            }
            if (r != wr || (wr == sccp_cn_v && rc != wrc))
              fail("sccp-meet", seed);
          }
    // ---- s79d : vn 's mixed_sort_key -----------------------------
    {
      const uintlen_t nv = 8;
      std::vector<char> mask(nv, 0);
      std::vector<int64_t> vals(nv, 0);
      for (uintlen_t v = 0; v < nv; ++v) {
        mask[v] = char(rng() % 2);
        vals[v] = int64_t(rng() % 1000) - 500;
      }
      for (uintlen_t v = 0; v < nv; ++v) {
        const uint64_t got = mixed_sort_key(nv, mask, vals, v);
        uint64_t want = uint64_t(v);
        if (mask[v])
          want = (uint64_t(1) << 63) ^ uint64_t(vals[v]);
        if (got != want)
          fail("mixed-key", seed);
      }
      if (mixed_sort_key(nv, mask, vals, none_v) != 0)
        fail("mixed-key-absent", seed);
    }
    // ---- s79e : divcert 's check_exactness ------------------------
    for (int trial = 0; trial < 12; ++trial) {
      const uint64_t D = 2 + rng() % 61;
      const uint32_t s = uint32_t(64 + rng() % 8);
      using u128 = mjz::uintN_t<pi_version_v, 128>;
      // the reciprocal family : m near ceil ( 2^s / D ) , the 64-bit
      // emission window only ( the wider family skips the trial )
      const u128 two_s = u128(1) << uintlen_t(s);
      const u128 base = (two_s + u128(D - 1)) / u128(D);
      if (base >= (u128(1) << uintlen_t(64)))
        continue;
      const uint64_t m = uint64_t(base) + uint64_t(rng() % 3) - 1;
      const bool cert = check_exactness<pi_version_v>(m, s, D);
      if (!cert)
        continue; // no claim without the certificate
      // the certificate 's claim : floor ( n * m / 2^s ) == n / D for
      // every audited dividend ( the boundary cases are the ones
      // that bite : the multiples and their +-1 neighbors )
      auto q_magic = [&](uint64_t nn) noexcept -> uint64_t {
        return uint64_t((u128(nn) * u128(m)) >> uintlen_t(s));
      };
      for (int k = 0; k < 64; ++k) {
        const uint64_t nn = uint64_t(k) * D;
        for (int64_t d = -1; d <= 1; ++d) {
          if (d < 0 && nn == 0)
            continue;
          const uint64_t x = nn + uint64_t(d);
          if (q_magic(x) != x / D)
            fail("divcert-exact", seed);
        }
      }
      if (check_exactness<pi_version_v>(m, s, 0))
        fail("divcert-zero-D", seed);
    }
    // ---- s79f : ai 's solve_forward + edge_state_at ---------------
    {
      const uintlen_t nb = 3 + uintlen_t(rng() % 5);
      const uintlen_t nv = 1 + uintlen_t(rng() % 2);
      const uintlen_t entry = 0;
      std::vector<std::vector<uintlen_t>> preds(nb);
      for (uintlen_t b = 1; b < nb; ++b) {
        const uintlen_t k = 1 + uintlen_t(rng() % 2);
        for (uintlen_t j = 0; j < k; ++j)
          preds[b].push_back(uintlen_t(rng() % b)); // acyclic : 0..b-1
      }
      const std::vector<char> widen_at(nb, 0);
      struct cb_t {
        uintlen_t nv{};
        void entry_top(std::vector<iv_t> &st) const noexcept {
          for (uintlen_t v = 0; v < nv; ++v)
            st[v] = iv_t{int64_t(-4), int64_t(4), false};
        }
        void refine_edge(uintlen_t, uintlen_t,
                         std::vector<iv_t> &e) const noexcept {
          for (uintlen_t v = 0; v < nv; ++v)
            if (!e[v].bot)
              iv_narrow(e[v], iv_t{int64_t(-3), int64_t(3), false});
        }
        void phi_join(uintlen_t, std::vector<iv_t> &, const iv_t *,
                      uintlen_t) const noexcept {}
        void transfer(uintlen_t, std::vector<iv_t> &st) const noexcept {
          for (uintlen_t v = 0; v < nv; ++v)
            if (!st[v].bot)
              iv_narrow(st[v], iv_t{int64_t(-2), int64_t(2), false});
        }
      } cb{nv};
      const ai_result_t<pi_version_v> R = solve_forward<pi_version_v>(
          nb, nv, preds, widen_at, entry, 64, 64, 4, cb);
      if (!nb || !nv) {
        if (R.converged || !R.entry.empty())
          fail("ai-empty", seed);
      } else {
        if (!R.converged)
          fail("ai-converged", seed);
        // the fixpoint is a fixpoint : entry ( b ) == the hull of
        // the refined pred exits ( + the entry rule ) , exit ( b )
        // == transfer ( entry ( b ) ) -- recomputed off R 's tables
        for (uintlen_t b = 0; b < nb; ++b) {
          std::vector<iv_t> hull(nv, iv_t{0, 0, true});
          for (const auto &pp : preds[b]) {
            const uintlen_t p = uintlen_t(pp);
            std::vector<iv_t> edge(nv);
            for (uintlen_t v = 0; v < nv; ++v)
              edge[v] = R.exit_[size_t(p) * nv + v];
            cb.refine_edge(p, b, edge);
            for (uintlen_t v = 0; v < nv; ++v)
              hull[v] = iv_join(hull[v], edge[v]);
          }
          if (b == entry)
            cb.entry_top(hull);
          for (uintlen_t v = 0; v < nv; ++v)
            if (!iv_equal(hull[v], R.entry[size_t(b) * nv + v]))
              fail("ai-fixpoint", seed);
          std::vector<iv_t> ex(hull);
          cb.transfer(b, ex);
          for (uintlen_t v = 0; v < nv; ++v)
            if (!iv_equal(ex[v], R.exit_[size_t(b) * nv + v]))
              fail("ai-transfer", seed);
          // edge_state_at : the same read , the B4 face
          if (!preds[b].empty()) {
            const uintlen_t p = preds[b].front();
            const auto edge = edge_state_at(R, nv, p, b, cb);
            for (uintlen_t v = 0; v < nv; ++v)
              if (!iv_equal(edge[v], R.exit_[size_t(p) * nv + v]))
                fail("ai-edge-twin", seed);
          }
        }
        // the junk face : p past the rows answers TOP rows , not bot
        const auto junk = edge_state_at(R, nv, nb + 3, 0, cb);
        for (uintlen_t v = 0; v < nv; ++v)
          if (junk[v].bot || junk[v].lo != INT64_MIN || junk[v].hi != INT64_MAX)
            fail("ai-edge-junk", seed);
      }
    }
    // ---- s79g : alias 's resolve_single_ids ( the fixpoint ) -----
    {
      const uintlen_t nv = 6;
      std::vector<alias_def_t> defs{};
      for (uintlen_t d = 0; d < 7; ++d) {
        alias_def_t def{};
        // UNIQUE vars ( + the one junk-def draw lights the var>=n_vars
        // skip ) , and the references are STRICTLY LOWER than the var
        // ( the topological draw ) : a def cycle has NO fixpoint -- the
        // kernel oscillates until the guard exits mid-state , and the
        // per-def verification is only a valid oracle when a fixpoint
        // exists ( the repro : phi v1<-v3<-v5<-{v2,v4}<-v5 ... )
        def.var = d < nv ? d : nv;
        if (!def.var || rng() % 2) {
          def.kind = alias_phi_v;
          const uintlen_t na = def.var ? 1 + uintlen_t(rng() % 2) : 0;
          for (uintlen_t a = 0; a < na; ++a)
            def.args.push_back(uintlen_t(rng() % def.var));
        } else {
          def.kind = alias_copy_v;
          def.src = uintlen_t(rng() % def.var);
        }
        defs.push_back(def);
      }
      // the caller-seeded table : some vars carry their OWN id before
      // the fixpoint ( the face 's contract -- the callers seed the
      // known-single vars , the fixpoint propagates ) . the all-none
      // start left every phi arm dark ( nothing can ever become
      // single ) -- the empty-dead instantiation 's cousin .
      std::vector<uintlen_t> single(nv, none_v);
      for (uintlen_t v = 0; v < nv; ++v)
        if (rng() % 2)
          single[v] = v;
      resolve_single_ids<pi_version_v>(defs, single, nv, 96);
      // the fixpoint verification : every def 's rule HOLDS on the
      // final table ( copies agree with src , phis single iff all
      // args carry the same id )
      for (const alias_def_t &d : defs) {
        if (d.var >= nv)
          continue;
        if (d.kind == alias_copy_v) {
          if (d.src < nv && single[d.var] != single[d.src])
            fail("alias-copy-fp", seed);
        } else if (d.kind == alias_phi_v) {
          bool ok = !d.args.empty();
          uintlen_t want = none_v;
          for (uintlen_t k = 0; k < d.args.size() && ok; ++k) {
            const uintlen_t a = d.args[k];
            if (a >= nv || single[a] == none_v) {
              ok = false;
              break;
            }
            if (k == 0)
              want = single[a];
            else
              ok &= (single[a] == want);
          }
          if (single[d.var] != (ok ? want : uintlen_t(none_v)))
            fail("alias-phi-fp", seed);
        }
      }
    }
    // ---- s79h : constraints ' inf sentinel ------------------------
    if (constraint_inf<pi_version_v, int64_t>() !=
            int64_t(std::numeric_limits<int64_t>::max() / 4) ||
        constraint_inf<pi_version_v, int32_t>() != int32_t(0x1FFFFFFF))
      fail("constraint-inf", seed);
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
inline int run_test_graph_fuzz_opt_s79_value_faces(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s79_value_faces",
      [](fn::fuzz_state_t &st) { fn::s79_opt_value_faces(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
