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

// s126_sccp_ssaopt_optimize.hpp -- THE SCCP + SSA-OPT + UMBRELLA-OPTIMIZE
// ROUND ( the s126 worklist : the sccp_engine_t leftover faces of
// opt/sccp.hpp + the pass helpers of opt/ssa_opt.hpp + the umbrella faces
// of optimize.hpp -- all 21 direct-called , the engine 's own public
// members , each face fed only legal sequences -- the guards are the
// tricky part : edge_id / push_edge need run ( ) 's nb + 1 slot prefix
// first , lower 's pre-meet contract rides the descent-only table ,
// eval_phi rides the entry tables ) . THE DIFFERENTIALS : ( s126a ) the
// sccp engine vs a brute Jacobi mirror over the drawn program -- the
// lattice , cval , the block / edge executability tables , the junk-slot
// arm ( none_v + n+1..n+4 + the huge bit appended to the rows BOTH sides
// ride , the t >= nb skip rule ) , the zero-guard trip + the huge-guard
// completion + the empty board + the eval_phi idempotence valve at the
// fixpoint ; ( s126b ) the engine vs run_constant_propagation -- the
// cross-pass differential , the pass 's -1-operand skip + its top-none /
// over-all branch rule mirrored in the engine 's client faces , the
// branch events ' own value slots ( the pass 's documented rule " the
// result lands there even for events that write nothing " -- without
// them the engine 's branch conditions stay TOP and every const branch
// misses ) , the duplicate-pred gate ( the engine meets per-PRED
// any-slot , the pass per-EDGE , the rename gives duplicate slots equal
// args -- a divergent draw drops to the bexec-only check ) ; ( s126c ) the
// member table : lower 's descent-refusal contract vs the hand table ,
// push_edge 's slot / block guards , edge_id 's prefix , n_blocks / n_vars ,
// pred_exec_into 's any-slot rule + its none_v / out-of-range guards ,
// eval_phi 's empty meet + the undef-operand OVERDEF face ; ( s126d )
// the pass 's degenerate boards -- the empty program , the all-const
// board vs the BFS closure ( no branch events : every out edge live ) ,
// the no-writes board ( every source stays top ) ; ( s126e )
// eliminate_dead_code vs the mark-sweep mirror ( the prints-observable /
// never-observable / all-observable faces + the fired-exactly-once
// partition census + the empty board ) ; ( s126f ) eliminate_trivial_phis
// vs the Briggs mirror ( the picked-source rule + the chain resolution ,
// the cycle + the non-trivial ends answer undefined ) + the no-phi board ;
// ( s126g ) eliminate_unreachable_blocks vs the BFS mirror ( the drawn
// multi-entry set + the all-reachable identity face + the empty board +
// the edge-mapping stream -- the NEW edge ids are GLOBAL , the running
// ret . edges . size ( ) across every kept row , not the per-row slot )
// ; ( s126h ) eliminate_dead_blocks vs the
// no-pred-cascade mirror ( the drawn force-keep callback + the
// all-entries identity + the edge-mapping stream -- the same GLOBAL
// new-edge-id rule ) ; ( s126i )
// merge_straight_line_blocks vs the full-rescan sweep mirror ( the
// pinned chain collapse + the all-entries identity + the empty board ) ;
// ( s126j ) out_degree_mask_truncated_ vs the formula mirror ( the
// 70-wide passthrough + the empty row clears the mask whole ) ; ( s126k )
// the optimize family : organize_graph_edges / trim_to_directed_graph_edges
// vs the sort / filter mirrors ( the junk rows where the faces only
// reorder them ) , optimize_transformer_ordering_graph vs BOTH the
// hand mirror AND the lib 's own composed pieces ( the argsort + the
// organize + the transform applied individually ) , the MCS orderings (
// both overloads + the partial-order face ) vs the lib 's own
// bucket-list discipline transliterated bit for bit ( the head-pop LIFO
// lists + the reverse row walk + the unselected-neighbor bump , which
// pulls the UNSEEDED neighbors into the buckets -- the drawn subset is
// the SEED , not the cover , the doc 's own method text + the s61 pin ;
// LATENT LIB BUG KEPT AS THE DOCUMENTED BEHAVIOR : the unlink of an
// unseeded neighbor clobbers the bucket-0 head with none_v and can
// silently drop seeded-but-unpopped nodes -- the short-vector early
// return ) , the bucket / degree
// orderings vs the stable-descending mirrors ( the junk rows where the
// faces read sizes only , the empty-board size quirks : the bucket faces
// answer 1 + bucket_max junk words , the degree face one word , the MCS
// face empty ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_optimize_s126_sccp_ssaopt_optimize_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_optimize_s126_sccp_ssaopt_optimize_FILE_

#include "../../../opt/sccp.hpp"
#include "../../../opt/ssa_opt.hpp"
#include "../../../optimize.hpp"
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
using namespace mjz::graph_ns::opt_ns;

static void s126_sccp_ssaopt_optimize(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s126]\n");

  // ---- the engine program pack + the builder ( locals only ) ----
  // the engine 's vars are the pi program 's own source ids ( events '
  // result slots + the phi sources ) , the sites per block ride the phis
  // first , then the value events , then one branch site per non-empty
  // row ( the print events hold no lattice slot ; the branch events DO
  // -- their read 's value lands at their own source slot , the pass 's
  // own documented rule " the result lands there even for events that
  // write nothing " , so the branch condition resolves in the engine
  // exactly the way value_of_source sees it in the pass ) . the branch
  // semantics are the pass-matched rule
  // ( a const cond on a 2-slot row picks the cond & 1 slot , a wider row
  // pushes all slots , a missing branch pushes all , a TOP cond pushes
  // nothing -- the doc 's " the branch has not executed " rule -- and an
  // OVER cond pushes ALL slots : the sound monotone convention . with
  // over pushing NOTHING the fired set would shrink as the lattice
  // descends const -> over , the edge tables would be trace-dependent
  // ( the engine meets the phis eagerly at the block visit , the pass
  // defers them to its own phi queue -- a transient const window exists
  // on one side and not the other ) and the two schedulers would
  // disagree -- the seed-11 lesson ) so the cross-pass arm ( s126b )
  // is exact .
  struct s126_prog_t {
    sccp_engine_t<pi_version_v> eng{};
    std::vector<std::vector<uintlen_t>> rows{};
    std::vector<uintlen_t> site_ev{};
    uintlen_t nb{}, nsrc{}, nphi{}, nvars{};
  };
  struct s126_fix_t {
    std::vector<uint8_t> lat{}, bexec{}, eexec{};
    std::vector<int64_t> cval{};
    std::vector<uintlen_t> pfx{};
  };
  auto build_prog = [&](bool skip_undef, bool junk) noexcept -> s126_prog_t {
    s126_prog_t pp{};
    pp.nb = n;
    pp.nsrc = f.source_count;
    pp.nphi = f.phi_count();
    pp.nvars = pp.nsrc + pp.nphi;
    pp.rows = c.raw_succs;
    if (junk) {
      // the garbage menu ( the s105c discipline ) : the junk rides the
      // rows BOTH sides see -- the engine skips t == none_v / t >= nb on
      // the edge pop , the mirror the same
      for (uintlen_t b = 0; b < pp.nb; ++b) {
        if (g_div.mod(rng(), 2, seed) != 0)
          continue;
        pp.rows[b].push_back(uintlen_t(-1));
        pp.rows[b].push_back(pp.nb + 1);
        pp.rows[b].push_back(pp.nb + 4);
        pp.rows[b].push_back(uintlen_t(1) << (sizeof(uintlen_t) * 8 - 1));
      }
    }
    pp.eng.succs = make_basic_forest<pi_version_v>(pp.rows);
    // the phi tables : one ( pred block , arg ) entry per pred edge of the
    // phi 's home ( the skip_undef flag drops the -1 args -- the pass 's
    // own skip rule for the cross arm )
    std::vector<uintlen_t> phi_home(pp.nphi, uintlen_t(-1));
    for (uintlen_t b = 0; b < pp.nb; ++b)
      for (uintlen_t phi : f.phis_f.index_range()[b])
        phi_home[phi] = b;
    pp.eng.phi_block = phi_home;
    std::vector<uintlen_t> ecount(pp.nphi, 0);
    std::vector<uintlen_t> epred{}, earg{};
    for (uintlen_t p = 0; p < pp.nphi; ++p) {
      const uintlen_t home = phi_home[p];
      for (uintlen_t pe : f.preds_f.index_range()[home]) {
        const uintlen_t arg = f.phi_operand_of(p, pe);
        if (skip_undef && arg == uintlen_t(-1))
          continue;
        epred.push_back(f.preds_f.edges[pe]);
        earg.push_back(arg);
        ++ecount[p];
      }
    }
    pp.eng.phi_entry_begin.assign(pp.nphi + 1, 0);
    for (uintlen_t p = 0; p < pp.nphi; ++p)
      pp.eng.phi_entry_begin[p + 1] = pp.eng.phi_entry_begin[p] + ecount[p];
    pp.eng.phi_entry_pred = epred;
    pp.eng.phi_entry_arg = earg;
    pp.eng.phi_entry_dst.resize(pp.nphi);
    for (uintlen_t p = 0; p < pp.nphi; ++p)
      pp.eng.phi_entry_dst[p] = pp.nsrc + p;
    // the sites + the site rows
    std::vector<sccp_site_t<pi_version_v>> st_sites{};
    std::vector<std::vector<uintlen_t>> site_rows(pp.nb);
    std::vector<uintlen_t> phi_site(pp.nphi, uintlen_t(-1));
    std::vector<uintlen_t> branch_site(pp.nb, uintlen_t(-1));
    std::vector<std::vector<uintlen_t>> ev_site(pp.nb);
    for (uintlen_t b = 0; b < pp.nb; ++b) {
      ev_site[b].assign(f.events[b].size(), uintlen_t(-1));
      for (uintlen_t phi : f.phis_f.index_range()[b]) {
        const uintlen_t s = uintlen_t(st_sites.size());
        st_sites.push_back(
            sccp_site_t<pi_version_v>{sccp_phi_v, uintlen_t(-1), phi});
        pp.site_ev.push_back(uintlen_t(-1));
        site_rows[b].push_back(s);
        phi_site[phi] = s;
      }
      for (uintlen_t e = 0; e < f.events[b].size(); ++e) {
        const pi_event_t &ev = f.events[b][e];
        if (ev.op == op_print_v)
          continue; // the print slots are never read back ; the branch
                    // events carry their read 's value at their own slot
        const uintlen_t s = uintlen_t(st_sites.size());
        st_sites.push_back(
            sccp_site_t<pi_version_v>{sccp_value_v, ev.source, uintlen_t(-1)});
        pp.site_ev.push_back(e);
        site_rows[b].push_back(s);
        ev_site[b][e] = s;
      }
      if (!pp.rows[b].empty()) {
        const uintlen_t s = uintlen_t(st_sites.size());
        st_sites.push_back(sccp_site_t<pi_version_v>{
            sccp_branch_v, uintlen_t(-1), uintlen_t(-1)});
        pp.site_ev.push_back(uintlen_t(-1));
        site_rows[b].push_back(s);
        branch_site[b] = s;
      }
    }
    pp.eng.sites = st_sites;
    pp.eng.sites_of_block = make_basic_forest<pi_version_v>(site_rows);
    // the use rows : the read sources of the value sites , the args of the
    // phi entries , the branch conds
    std::vector<std::vector<uintlen_t>> use_rows(pp.nvars);
    for (uintlen_t b = 0; b < pp.nb; ++b) {
      for (uintlen_t e = 0; e < f.events[b].size(); ++e) {
        if (ev_site[b][e] == uintlen_t(-1))
          continue;
        const uintlen_t reach = f.read_reach_of(b, e);
        if (reach != uintlen_t(-1) && reach < pp.nvars)
          use_rows[reach].push_back(ev_site[b][e]);
      }
      const uintlen_t cond = f.branch_source_of_block[b];
      if (cond != uintlen_t(-1) && cond < pp.nvars &&
          branch_site[b] != uintlen_t(-1))
        use_rows[cond].push_back(branch_site[b]);
    }
    for (uintlen_t p = 0; p < pp.nphi; ++p)
      for (uintlen_t k = pp.eng.phi_entry_begin[p];
           k < pp.eng.phi_entry_begin[p + 1]; ++k)
        if (earg[k] != uintlen_t(-1) && earg[k] < pp.nvars)
          use_rows[earg[k]].push_back(phi_site[p]);
    pp.eng.uses = make_basic_forest<pi_version_v>(use_rows);
    pp.eng.entry_block = first_entry;
    pp.eng.lat.assign(pp.nvars, sccp_top_v);
    pp.eng.cval.assign(pp.nvars, 0);
    return pp;
  };
  // the eval client ( the semantics the caller owns ) -- one body , the
  // pointer capture keeps the pack alive through the run
  auto make_eval = [&](s126_prog_t *pp) noexcept {
    return [pp, &f](uintlen_t s, uintlen_t b) noexcept {
      s126_prog_t &P = *pp;
      const sccp_site_t<pi_version_v> &info = P.eng.sites[s];
      if (info.kind == sccp_branch_v) {
        const uintlen_t out = uintlen_t(P.rows[b].size());
        if (!out)
          return;
        const uintlen_t cond = f.branch_source_of_block[b];
        if (cond == uintlen_t(-1)) {
          for (uintlen_t k = 0; k < out; ++k)
            P.eng.push_edge(b, k);
          return;
        }
        if (P.eng.lat[cond] == sccp_top_v)
          return; // top : the branch has not executed yet ( the doc 's rule )
        if (P.eng.lat[cond] == sccp_od_v) {   // over : every slot -- the sound
          for (uintlen_t k = 0; k < out; ++k) // monotone rule ( see s126b )
            P.eng.push_edge(b, k);
          return;
        }
        if (out == 2) {
          P.eng.push_edge(b, uintlen_t(P.eng.cval[cond] & 1));
          return;
        }
        for (uintlen_t k = 0; k < out; ++k)
          P.eng.push_edge(b, k);
        return;
      }
      const uintlen_t e = P.site_ev[s];
      const pi_event_t &ev = f.events[b][e];
      const uintlen_t reach = f.read_reach_of(b, e);
      const bool ok = reach != uintlen_t(-1) && reach < P.eng.n_vars();
      const uint8_t rl = ok ? P.eng.lat[reach] : sccp_top_v;
      const int64_t rv = ok ? int64_t(P.eng.cval[reach]) : int64_t(0);
      switch (ev.op) {
      case op_const_v:
        P.eng.lower(info.dst, sccp_cn_v, int64_t(ev.k));
        break;
      case op_copy_v:
      case op_branch_v: // the branch slot holds its read 's value ( the
        // pass 's own " even for events that write nothing " rule )
        P.eng.lower(info.dst, rl, rv);
        break;
      case op_add_v:
        if (rl == sccp_cn_v)
          P.eng.lower(info.dst, sccp_cn_v, rv + int64_t(ev.k));
        else if (rl == sccp_od_v)
          P.eng.lower(info.dst, sccp_od_v, int64_t(0));
        else
          P.eng.lower(info.dst, sccp_top_v, int64_t(0));
        break;
      default:
        break;
      }
    };
  };
  // the brute mirror : the plain round-robin over the same equations --
  // the descent-only lower , the any-slot pred executability , the phi
  // meet , the same branch rule -- to the fixpoint
  auto jacobi = [&](s126_prog_t &pp) noexcept -> s126_fix_t {
    s126_fix_t fx{};
    const uintlen_t nb = pp.nb, nvars = pp.nvars;
    std::vector<uint8_t> mlat(nvars, sccp_top_v);
    std::vector<int64_t> mcval(nvars, 0);
    std::vector<uint8_t> mb(nb, 0);
    fx.pfx.assign(nb + 1, 0);
    for (uintlen_t b = 0; b < nb; ++b)
      fx.pfx[b + 1] = fx.pfx[b] + uintlen_t(pp.rows[b].size());
    std::vector<uint8_t> me(fx.pfx[nb], 0);
    bool changed = true;
    auto lower2 = [&](uintlen_t v, uint8_t tag, int64_t val) noexcept {
      if (v >= nvars)
        return;
      if (tag != mlat[v] && mlat[v] != sccp_od_v && tag != sccp_top_v) {
        mlat[v] = tag;
        mcval[v] = val;
        changed = true;
      }
    };
    auto mark_slot = [&](uintlen_t b, uintlen_t k) noexcept {
      const uintlen_t eid = fx.pfx[b] + k;
      if (!me[eid]) {
        me[eid] = 1;
        changed = true;
      }
      const uintlen_t t = pp.rows[b][k];
      if (t != uintlen_t(-1) && t < nb && !mb[t]) {
        mb[t] = 1;
        changed = true;
      }
    };
    auto phi2 = [&](uintlen_t p) noexcept {
      uint8_t r = sccp_top_v;
      int64_t rc = 0;
      const uintlen_t home = pp.eng.phi_block[p];
      for (uintlen_t k = pp.eng.phi_entry_begin[p];
           k < pp.eng.phi_entry_begin[p + 1]; ++k) {
        const uintlen_t pred = pp.eng.phi_entry_pred[k];
        if (pred == uintlen_t(-1) || pred >= nb)
          continue;
        bool any = false;
        uintlen_t j = 0;
        for (uintlen_t tt : pp.rows[pred]) {
          if (tt == home && me[fx.pfx[pred] + j]) {
            any = true;
            break;
          }
          ++j;
        }
        if (!any)
          continue;
        const uintlen_t arg = pp.eng.phi_entry_arg[k];
        const bool ok = arg != uintlen_t(-1) && arg < nvars;
        const uint8_t al = ok ? mlat[arg] : sccp_od_v;
        const int64_t av = ok ? mcval[arg] : int64_t(0);
        if (r == sccp_top_v) {
          r = al;
          rc = av;
        } else if (al == sccp_top_v) {
        } else if (r == sccp_od_v || al == sccp_od_v) {
          r = sccp_od_v;
          rc = 0;
        } else if (rc != av) {
          r = sccp_od_v;
          rc = 0;
        }
      }
      lower2(pp.eng.phi_entry_dst[p], r, rc);
    };
    auto event2 = [&](uintlen_t b, uintlen_t e) noexcept {
      const pi_event_t &ev = f.events[b][e];
      if (ev.op == op_print_v)
        return; // the branch events carry their read 's value at their
                // own slot ( the same rule the engine 's eval rides )
      const uintlen_t reach = f.read_reach_of(b, e);
      const bool ok = reach != uintlen_t(-1) && reach < nvars;
      const uint8_t rl = ok ? mlat[reach] : sccp_top_v;
      const int64_t rv = ok ? mcval[reach] : int64_t(0);
      switch (ev.op) {
      case op_const_v:
        lower2(ev.source, sccp_cn_v, int64_t(ev.k));
        break;
      case op_copy_v:
      case op_branch_v:
        lower2(ev.source, rl, rv);
        break;
      case op_add_v:
        if (rl == sccp_cn_v)
          lower2(ev.source, sccp_cn_v, rv + int64_t(ev.k));
        else if (rl == sccp_od_v)
          lower2(ev.source, sccp_od_v, int64_t(0));
        break;
      default:
        break;
      }
    };
    auto branch2 = [&](uintlen_t b) noexcept {
      const uintlen_t out = uintlen_t(pp.rows[b].size());
      if (!out)
        return;
      const uintlen_t cond = f.branch_source_of_block[b];
      if (cond == uintlen_t(-1)) {
        for (uintlen_t k = 0; k < out; ++k)
          mark_slot(b, k);
        return;
      }
      if (mlat[cond] == sccp_top_v)
        return;                      // top : the branch has not executed yet
      if (mlat[cond] == sccp_od_v) { // over : every slot -- the sound rule
        for (uintlen_t k = 0; k < out; ++k)
          mark_slot(b, k);
        return;
      }
      if (out == 2) {
        mark_slot(b, uintlen_t(mcval[cond] & 1));
        return;
      }
      for (uintlen_t k = 0; k < out; ++k)
        mark_slot(b, k);
    };
    mb[first_entry] = 1;
    const uintlen_t capr = 8 * uintlen_t(nvars + nb + f.source_count + 8) + 16;
    for (uintlen_t it = 0;; ++it) {
      if (it > capr) {
        fail("sccp-mirror-rounds", seed);
        break;
      }
      changed = false;
      for (uintlen_t b = 0; b < nb; ++b) {
        if (!mb[b])
          continue;
        for (uintlen_t p : f.phis_f.index_range()[b])
          phi2(p);
        for (uintlen_t e = 0; e < f.events[b].size(); ++e)
          event2(b, e);
        branch2(b);
      }
      if (!changed)
        break;
    }
    fx.lat = mlat;
    fx.cval = mcval;
    fx.bexec = mb;
    fx.eexec = me;
    return fx;
  };

  // ( s126a ) the sccp engine vs the brute Jacobi mirror : the clean arm ,
  // the junk-slot arm , the guard faces , the empty board , the member
  // differentials ( edge_id 's prefix , n_blocks / n_vars ,
  // pred_exec_into , eval_phi 's idempotence )
  {
    for (int junk_face = 0; junk_face < 2; ++junk_face) {
      s126_prog_t pp = build_prog(bool(false), junk_face != 0);
      const auto eval = make_eval(&pp);
      // the guard : a zero guard trips on the first drain step ( the
      // entry 's own defining events pushed work ) , a huge guard
      // completes -- run ( ) resets its tables so the re-run is clean
      if (pp.eng.run(eval, uint64_t(0)))
        fail("sccp-guard-zero", seed);
      g_checks++;
      const uint64_t guard =
          uint64_t(64) *
              (uint64_t(pp.eng.sites.size()) +
               uint64_t(pp.eng.succs.edge_count()) + uint64_t(pp.nvars) + 64u) +
          64u;
      if (!pp.eng.run(eval, guard))
        fail("sccp-run-guard", seed);
      g_checks++;
      const s126_fix_t fx = jacobi(pp);
      for (uintlen_t v = 0; v < pp.nvars; ++v) {
        if (pp.eng.lat[v] != fx.lat[v])
          fail("sccp-lat", seed);
        if (pp.eng.cval[v] != fx.cval[v])
          fail("sccp-cval", seed);
        g_checks += 2;
      }
      for (uintlen_t b = 0; b < pp.nb; ++b) {
        if (uint8_t(pp.eng.bexec[b]) != fx.bexec[b])
          fail("sccp-bexec", seed);
        g_checks++;
      }
      for (uintlen_t e = 0; e < fx.pfx[pp.nb]; ++e) {
        if (uint8_t(pp.eng.eexec[e]) != fx.eexec[e])
          fail("sccp-eexec", seed);
        g_checks++;
      }
      // edge_id : the engine 's own nb + 1 slot prefix vs my prefix sums
      // ( the table is run ( ) 's product -- the direct calls ride the
      // post-run state )
      if (pp.eng.n_blocks() != pp.nb || pp.eng.n_vars() != pp.nvars)
        fail("sccp-shape", seed);
      g_checks++;
      for (uintlen_t b = 0; b < pp.nb; ++b)
        for (uintlen_t k = 0; k < pp.rows[b].size(); ++k) {
          if (pp.eng.edge_id(b, k) != fx.pfx[b] + k)
            fail("sccp-edge-id", seed);
          g_checks++;
        }
      // pred_exec_into : the any-slot rule vs my own scan over the final
      // executability , + the none_v / out-of-range guards
      for (uintlen_t p = 0; p < pp.nb; ++p)
        for (uintlen_t t = 0; t < pp.nb; ++t) {
          bool want = false;
          uintlen_t j = 0;
          for (uintlen_t tt : pp.rows[p]) {
            if (tt == t && fx.eexec[fx.pfx[p] + j]) {
              want = true;
              break;
            }
            ++j;
          }
          if (pp.eng.pred_exec_into(p, t) != want)
            fail("sccp-pred-exec", seed);
          g_checks++;
        }
      if (pp.eng.pred_exec_into(uintlen_t(-1), 0) ||
          pp.eng.pred_exec_into(pp.nb, 0))
        fail("sccp-pred-exec-junk", seed);
      g_checks++;
      // eval_phi 's idempotence valve : at the fixpoint the re-application
      // writes nothing ( the monotone descent -- a violation is a bug )
      for (uintlen_t p = 0; p < pp.nphi; ++p) {
        const uintlen_t dst = pp.eng.phi_entry_dst[p];
        const uint8_t tl = pp.eng.lat[dst];
        const int64_t tv = pp.eng.cval[dst];
        const uintlen_t wl = uintlen_t(pp.eng.ssa_wl.size());
        pp.eng.eval_phi(p);
        if (pp.eng.lat[dst] != tl || pp.eng.cval[dst] != tv ||
            uintlen_t(pp.eng.ssa_wl.size()) != wl)
          fail("sccp-eval-phi-idempotent", seed);
        g_checks++;
      }
    }
    // the empty board : nb == 0 -- the assigns land , run answers true ,
    // nothing fires
    {
      sccp_engine_t<pi_version_v> eng0{};
      eng0.succs = make_basic_forest<pi_version_v>(
          std::vector<std::vector<uintlen_t>>{});
      eng0.sites_of_block = make_basic_forest<pi_version_v>(
          std::vector<std::vector<uintlen_t>>{});
      eng0.uses = make_basic_forest<pi_version_v>(
          std::vector<std::vector<uintlen_t>>{});
      eng0.lat.assign(1, sccp_top_v);
      eng0.cval.assign(1, 0);
      const auto eval0 = [](uintlen_t, uintlen_t) noexcept {};
      if (!eng0.run(eval0, uint64_t(8)))
        fail("sccp-empty-run", seed);
      if (eng0.n_blocks() != 0 || eng0.n_vars() != 1)
        fail("sccp-empty-shape", seed);
      g_checks += 2;
    }
  }

  // ( s126b ) the engine vs run_constant_propagation : the cross-pass
  // differential -- the same fixpoint equations through the two engines ,
  // the writing-event + phi lattices + the executability tables compared .
  // the equations are MONOTONE ( the branch 's fired set grows top ->
  // const-slot -> over-all , the phi meets widen with the edge set ) , so
  // the fixpoint -- lattices AND tables -- is unique and the engine 's
  // eager scheduling and the pass 's deferred phi queue land on it the
  // same ( the seed-11 transient-const window lesson : the over-all rule
  // is what buys the uniqueness , over-none made the tables
  // trace-dependent )
  {
    s126_prog_t pp = build_prog(true, false); // the pass 's -1-operand skip
    const auto eval = make_eval(&pp);
    const uint64_t guard = uint64_t(64) * (uint64_t(pp.eng.sites.size()) +
                                           uint64_t(pp.eng.succs.edge_count()) +
                                           uint64_t(pp.nvars) + 64u) +
                           64u;
    if (!pp.eng.run(eval, guard))
      fail("sccp-cross-guard", seed);
    g_checks++;
    // the duplicate-pred gate : the engine 's phi meet is per-PRED ( the
    // any-slot rule ) , the pass 's per-EDGE -- the rename gives the
    // duplicate slots equal args so the meets agree , a divergent draw
    // ( same pred , different args ) drops to the bexec-only check
    bool dupe_diverge = false;
    for (uintlen_t p = 0; p < pp.nphi && !dupe_diverge; ++p)
      for (uintlen_t i = pp.eng.phi_entry_begin[p];
           i < pp.eng.phi_entry_begin[p + 1] && !dupe_diverge; ++i)
        for (uintlen_t j = i + 1; j < pp.eng.phi_entry_begin[p + 1]; ++j)
          if (pp.eng.phi_entry_pred[i] == pp.eng.phi_entry_pred[j] &&
              pp.eng.phi_entry_arg[i] != pp.eng.phi_entry_arg[j])
            dupe_diverge = true;
    std::vector<const_prop_value_t> pval(pp.nvars);
    std::vector<uint8_t> pbexec(pp.nb, 0);
    std::vector<uint8_t> peexec(f.succs_f.edge_count(), 0);
    run_constant_propagation<pi_version_v>(
        f.succs_f, f.preds_f, f.succ_to_pred, f.phis_f, f.events,
        f.source_count, std::vector<uintlen_t>{first_entry},
        [&](uintlen_t b, uintlen_t e) noexcept {
          return f.events[b][e].source;
        },
        [&](uintlen_t b, uintlen_t e) noexcept {
          return f.read_reach_of(b, e);
        },
        [&](uintlen_t phi, bi_edge_id_t<pi_version_v> edge) noexcept {
          return f.phi_operand_of(phi, edge.pred_index);
        },
        [&](uintlen_t b, uintlen_t e, uintlen_t,
            const_prop_value_t read) noexcept -> const_prop_value_t {
          const pi_event_t &ev = f.events[b][e];
          switch (ev.op) {
          case op_const_v:
            return const_prop_value_t{const_prop_const_v, ev.k};
          case op_add_v:
            if (read.kind == const_prop_const_v)
              return const_prop_value_t{const_prop_const_v, read.value + ev.k};
            if (read.kind == const_prop_top_v)
              return const_prop_value_t{const_prop_top_v, 0};
            return const_prop_value_t{const_prop_over_v, 0};
          default:
            return read;
          }
        },
        [&](uintlen_t b, auto &&value_of_source) noexcept -> uintlen_t {
          const uintlen_t src = f.branch_source_of_block[b];
          if (src == uintlen_t(-1))
            return ~uintlen_t(0);
          const const_prop_value_t v = value_of_source(src);
          if (v.kind == const_prop_top_v)
            return 0; // top : the branch has not executed yet ( the doc 's rule
                      // )
          if (v.kind == const_prop_over_v)
            return ~uintlen_t(0); // over : every out edge -- the sound rule
          if (std::ranges::size(f.succs_f.range()[b]) == 2)
            return uintlen_t(1) << (v.value & 1u);
          return ~uintlen_t(0);
        },
        [&](uintlen_t s, const_prop_value_t v) noexcept { pval[s] = v; },
        [&](uintlen_t b, bool x) noexcept { pbexec[b] = uint8_t(x); },
        [&](bi_edge_id_t<pi_version_v> edge, bool x) noexcept {
          peexec[edge.succ_index] = uint8_t(x);
        });
    for (uintlen_t b = 0; b < pp.nb; ++b) {
      if (pbexec[b] != uint8_t(pp.eng.bexec[b]))
        fail("cross-bexec", seed);
      g_checks++;
    }
    for (uintlen_t e = 0; e < f.succs_f.edge_count(); ++e) {
      if (peexec[e] != uint8_t(pp.eng.eexec[e]))
        fail("cross-eexec", seed);
      g_checks++;
    }
    if (!dupe_diverge) {
      auto kind_of = [](const const_prop_value_t &v) noexcept -> uint8_t {
        if (v.kind == const_prop_top_v)
          return sccp_top_v;
        if (v.kind == const_prop_const_v)
          return sccp_cn_v;
        return sccp_od_v;
      };
      for (uintlen_t b = 0; b < pp.nb; ++b)
        for (uintlen_t e = 0; e < f.events[b].size(); ++e) {
          if (!f.events[b][e].writes)
            continue;
          const uintlen_t s = f.events[b][e].source;
          if (kind_of(pval[s]) != pp.eng.lat[s] ||
              (kind_of(pval[s]) == sccp_cn_v &&
               int64_t(pval[s].value) != pp.eng.cval[s]))
            fail("cross-event-lattice", seed);
          g_checks++;
        }
      for (uintlen_t p = 0; p < pp.nphi; ++p) {
        const uintlen_t s = pp.nsrc + p;
        if (kind_of(pval[s]) != pp.eng.lat[s] ||
            (kind_of(pval[s]) == sccp_cn_v &&
             int64_t(pval[s].value) != pp.eng.cval[s]))
          fail("cross-phi-lattice", seed);
        g_checks++;
      }
    }
  }

  // ( s126c ) the member table : lower 's descent-refusal contract ,
  // push_edge 's guards , pred_exec_into 's any-slot rule on a hand
  // board , eval_phi 's empty meet + the undef operand
  {
    // c1 : lower -- the hand table ( the documented pre-meet contract :
    // a cn-vs-cn conflict is silently ignored , od is final , top never
    // writes , an out-of-range var is a no-op )
    sccp_engine_t<pi_version_v> eng{};
    eng.succs = make_basic_forest<pi_version_v>(
        std::vector<std::vector<uintlen_t>>{{0}, {0}});
    eng.lat.assign(3, sccp_top_v);
    eng.cval.assign(3, 0);
    if (eng.n_blocks() != 2 || eng.n_vars() != 3)
      fail("member-shape", seed);
    eng.ssa_wl.clear();
    eng.edge_wl.clear();
    eng.lower(0, sccp_cn_v, 5);  // top -> cn 5 : writes
    eng.lower(0, sccp_cn_v, 6);  // cn -> cn 6 : the silent-ignore face
    eng.lower(0, sccp_od_v, 0);  // cn -> od : writes
    eng.lower(0, sccp_cn_v, 9);  // od : the bottom is final , refused
    eng.lower(1, sccp_top_v, 0); // top never writes
    eng.lower(9, sccp_cn_v, 1);  // out-of-range var : a no-op
    // the od descent carries its own val ( the last accepted write 's --
    // cval [ 0 ] == 0 after the od write , the 5 was overwritten )
    if (eng.lat[0] != sccp_od_v || eng.cval[0] != 0)
      fail("lower-table-0", seed);
    if (eng.lat[1] != sccp_top_v || eng.lat[2] != sccp_top_v)
      fail("lower-table-1", seed);
    if (eng.ssa_wl.size() != 2)
      fail("lower-wl", seed);
    if (eng.ssa_wl[0] != 0 || eng.ssa_wl[1] != 0)
      fail("lower-wl-order", seed);
    g_checks += 4;
    // c2 : push_edge -- the slot / block guards ( the prefix is the
    // engine 's own documented nb + 1 table , set the way run ( ) would
    // before the direct calls )
    eng.edge_base.assign(3, 0);
    eng.edge_base[1] = 1;
    eng.edge_base[2] = 2;
    eng.edge_wl.clear();
    eng.push_edge(0, 0);
    eng.push_edge(0, 7); // slot >= the row size : refused
    eng.push_edge(5, 0); // block >= n_blocks : refused
    eng.push_edge(1, 0);
    if (eng.edge_wl.size() != 2)
      fail("push-edge-guards", seed);
    if (eng.edge_wl[0] != eng.edge_id(0, 0) ||
        eng.edge_wl[1] != eng.edge_id(1, 0))
      fail("push-edge-ids", seed);
    g_checks += 2;
    // c3 : pred_exec_into -- the any-slot rule over a duplicate row
    {
      sccp_engine_t<pi_version_v> eng2{};
      eng2.succs = make_basic_forest<pi_version_v>(
          std::vector<std::vector<uintlen_t>>{{1, 1, 2}, {}, {}});
      // the run 's own table walk needs the nb-row sites board ( empty
      // rows ) + a lat , the way any legal client fills the engine
      eng2.sites_of_block = make_basic_forest<pi_version_v>(
          std::vector<std::vector<uintlen_t>>{{}, {}, {}});
      eng2.uses = make_basic_forest<pi_version_v>(
          std::vector<std::vector<uintlen_t>>{{}});
      eng2.lat.assign(1, sccp_top_v);
      eng2.cval.assign(1, 0);
      eng2.entry_block = 0;
      const auto eval2 = [](uintlen_t, uintlen_t) noexcept {};
      if (!eng2.run(eval2, uint64_t(64)))
        fail("member-run", seed);
      // the run drained nothing ( no sites ) -- the executability is
      // client-set ( the public member ) for the rule 's check
      eng2.eexec.assign(3, 0);
      eng2.eexec[1] = 1; // the second slot to block 1
      if (!eng2.pred_exec_into(0, 1))
        fail("pred-exec-any-slot", seed);
      if (eng2.pred_exec_into(0, 2))
        fail("pred-exec-dead-slot", seed);
      if (eng2.pred_exec_into(0, 0))
        fail("pred-exec-no-self", seed);
      g_checks += 3;
    }
    // c4 : eval_phi -- the empty meet ( no executable edge knows nothing ,
    // top is never written ) then the executable meet + the undef
    // operand 's OVERDEF face
    {
      sccp_engine_t<pi_version_v> eng3{};
      eng3.succs = make_basic_forest<pi_version_v>(
          std::vector<std::vector<uintlen_t>>{{1}, {}});
      eng3.sites_of_block = make_basic_forest<pi_version_v>(
          std::vector<std::vector<uintlen_t>>{{}, {}});
      eng3.uses = make_basic_forest<pi_version_v>(
          std::vector<std::vector<uintlen_t>>(6));
      eng3.lat.assign(6, sccp_top_v);
      eng3.cval.assign(6, 0);
      eng3.entry_block = 0;
      const auto eval3 = [](uintlen_t, uintlen_t) noexcept {};
      if (!eng3.run(eval3, uint64_t(64)))
        fail("member-run-3", seed);
      eng3.phi_block.assign(1, 1);
      eng3.phi_entry_begin.assign(2, 0);
      eng3.phi_entry_begin[1] = 1;
      eng3.phi_entry_pred.assign(1, 0);
      eng3.phi_entry_arg.assign(1, 3);
      eng3.phi_entry_dst.assign(1, 5);
      // no executable edge : the meet over nothing stays top
      eng3.eval_phi(0);
      if (eng3.lat[5] != sccp_top_v)
        fail("eval-phi-empty-meet", seed);
      g_checks++;
      // the one executable edge + a const arg : the meet lowers it
      eng3.eexec[0] = 1;
      eng3.lat[3] = sccp_cn_v;
      eng3.cval[3] = 42;
      eng3.eval_phi(0);
      if (eng3.lat[5] != sccp_cn_v || eng3.cval[5] != 42)
        fail("eval-phi-const-meet", seed);
      g_checks++;
      // the undef operand ( arg == none_v ) contributes OVERDEF
      eng3.phi_entry_arg[0] = uintlen_t(-1);
      eng3.lat[5] = sccp_top_v;
      eng3.cval[5] = 0;
      eng3.eval_phi(0);
      if (eng3.lat[5] != sccp_od_v)
        fail("eval-phi-undef-operand", seed);
      g_checks++;
    }
  }

  // ( s126d ) run_constant_propagation 's degenerate boards : the empty
  // program , the all-const board , the no-writes board
  {
    // d1 : the empty program -- zero blocks , zero sources , the pass is
    // a no-op
    {
      const auto empty_f = make_basic_forest<pi_version_v>(
          std::vector<std::vector<uintlen_t>>{});
      uintlen_t fired = 0;
      run_constant_propagation<pi_version_v>(
          empty_f, empty_f, std::vector<uintlen_t>{}, empty_f,
          std::vector<std::vector<pi_event_t>>{}, uintlen_t(0),
          std::vector<uintlen_t>{},
          [](uintlen_t, uintlen_t) noexcept -> uintlen_t {
            return uintlen_t(-1);
          },
          [](uintlen_t, uintlen_t) noexcept -> uintlen_t {
            return uintlen_t(-1);
          },
          [](uintlen_t, bi_edge_id_t<pi_version_v>) noexcept -> uintlen_t {
            return uintlen_t(-1);
          },
          [](uintlen_t, uintlen_t, uintlen_t, const_prop_value_t) noexcept
              -> const_prop_value_t { return const_prop_value_t{}; },
          [](uintlen_t, auto &&) noexcept -> uintlen_t { return 0; },
          [&](uintlen_t, const_prop_value_t) noexcept { ++fired; },
          [&](uintlen_t, bool) noexcept { ++fired; },
          [&](bi_edge_id_t<pi_version_v>, bool) noexcept { ++fired; });
      if (fired)
        fail("prop-empty-fires", seed);
      g_checks++;
    }
    // d2 : the all-const board -- no branch events : every out edge is
    // executable ( the ~0 mask ) , the executability is the BFS closure
    // from the single entry , every writing source of a reachable block
    // answers its own constant
    {
      pi_func_t fp{};
      const uintlen_t fn = uintlen_t(2 + g_div.mod(rng(), 6, seed));
      fp.node_count = fn;
      fp.var_count = uintlen_t(1 + g_div.mod(rng(), 3, seed));
      fp.entries = {0};
      fp.succs.assign(fn, {});
      for (uintlen_t u = 0; u < fn; ++u) {
        const uintlen_t out = uintlen_t(g_div.mod(rng(), 3, seed));
        for (uintlen_t k = 0; k < out; ++k)
          fp.succs[u].push_back(uintlen_t(g_div.mod(rng(), fn, seed)));
      }
      fp.events.assign(fn, {});
      uintlen_t src = 0;
      for (uintlen_t u = 0; u < fn; ++u) {
        const uintlen_t cnt = uintlen_t(g_div.mod(rng(), 4, seed));
        for (uintlen_t k = 0; k < cnt; ++k) {
          pi_event_t e{};
          e.source = src++;
          e.var = uintlen_t(g_div.mod(rng(), fp.var_count, seed));
          e.reads = false;
          e.writes = true;
          e.op = op_const_v;
          e.k = g_div.mod(rng(), 100, seed);
          fp.events[u].push_back(e);
        }
      }
      fp.build();
      std::vector<const_prop_value_t> pval(
          (uintlen_t)(fp.source_count + fp.phi_count()));
      std::vector<uint8_t> pbexec(fn, 0);
      run_constant_propagation<pi_version_v>(
          fp.succs_f, fp.preds_f, fp.succ_to_pred, fp.phis_f, fp.events,
          fp.source_count, std::vector<uintlen_t>{0},
          [&](uintlen_t b, uintlen_t e) noexcept {
            return fp.events[b][e].source;
          },
          [&](uintlen_t b, uintlen_t e) noexcept {
            return fp.read_reach_of(b, e);
          },
          [&](uintlen_t phi, bi_edge_id_t<pi_version_v> edge) noexcept {
            return fp.phi_operand_of(phi, edge.pred_index);
          },
          [&](uintlen_t b, uintlen_t e, uintlen_t,
              const_prop_value_t read) noexcept -> const_prop_value_t {
            const pi_event_t &ev = fp.events[b][e];
            if (ev.op == op_const_v)
              return const_prop_value_t{const_prop_const_v, ev.k};
            return read;
          },
          [&](uintlen_t b, auto &&) noexcept -> uintlen_t {
            if (fp.branch_source_of_block[b] == uintlen_t(-1))
              return ~uintlen_t(0);
            return 0;
          },
          [&](uintlen_t s, const_prop_value_t v) noexcept { pval[s] = v; },
          [&](uintlen_t b, bool x) noexcept { pbexec[b] = uint8_t(x); },
          [](bi_edge_id_t<pi_version_v>, bool) noexcept {});
      // the BFS closure from the entry
      std::vector<uint8_t> reach(fn, 0);
      std::vector<uintlen_t> work{0};
      reach[0] = 1;
      while (!work.empty()) {
        const uintlen_t b = work.back();
        work.pop_back();
        for (uintlen_t t : fp.succs[b])
          if (t < fn && !reach[t]) {
            reach[t] = 1;
            work.push_back(t);
          }
      }
      for (uintlen_t b = 0; b < fn; ++b) {
        if (pbexec[b] != reach[b])
          fail("all-const-bexec", seed);
        g_checks++;
      }
      for (uintlen_t b = 0; b < fn; ++b) {
        if (!reach[b])
          continue;
        for (const pi_event_t &ev : fp.events[b]) {
          if (pval[ev.source].kind != const_prop_const_v ||
              pval[ev.source].value != ev.k)
            fail("all-const-value", seed);
          g_checks++;
        }
      }
    }
    // d3 : the no-writes board -- every event is a print over an
    // undefined read : every source stays top , the executability is the
    // BFS closure again
    {
      pi_func_t fp{};
      const uintlen_t fn = uintlen_t(2 + g_div.mod(rng(), 5, seed));
      fp.node_count = fn;
      fp.var_count = 2;
      fp.entries = {0};
      fp.succs.assign(fn, {});
      for (uintlen_t u = 0; u < fn; ++u) {
        const uintlen_t out = uintlen_t(g_div.mod(rng(), 3, seed));
        for (uintlen_t k = 0; k < out; ++k)
          fp.succs[u].push_back(uintlen_t(g_div.mod(rng(), fn, seed)));
      }
      fp.events.assign(fn, {});
      uintlen_t src = 0;
      for (uintlen_t u = 0; u < fn; ++u) {
        const uintlen_t cnt = uintlen_t(g_div.mod(rng(), 3, seed));
        for (uintlen_t k = 0; k < cnt; ++k) {
          pi_event_t e{};
          e.source = src++;
          e.var = uintlen_t(g_div.mod(rng(), fp.var_count, seed));
          e.reads = true;
          e.writes = false;
          e.op = op_print_v;
          fp.events[u].push_back(e);
        }
      }
      fp.build();
      const uintlen_t tot = uintlen_t(fp.source_count + fp.phi_count());
      std::vector<const_prop_value_t> pval(tot);
      std::vector<uint8_t> pbexec(fn, 0);
      run_constant_propagation<pi_version_v>(
          fp.succs_f, fp.preds_f, fp.succ_to_pred, fp.phis_f, fp.events,
          fp.source_count, std::vector<uintlen_t>{0},
          [&](uintlen_t b, uintlen_t e) noexcept {
            return fp.events[b][e].source;
          },
          [&](uintlen_t b, uintlen_t e) noexcept {
            return fp.read_reach_of(b, e);
          },
          [&](uintlen_t phi, bi_edge_id_t<pi_version_v> edge) noexcept {
            return fp.phi_operand_of(phi, edge.pred_index);
          },
          [](uintlen_t, uintlen_t, uintlen_t, const_prop_value_t) noexcept
              -> const_prop_value_t { return const_prop_value_t{}; },
          [&](uintlen_t b, auto &&) noexcept -> uintlen_t {
            if (fp.branch_source_of_block[b] == uintlen_t(-1))
              return ~uintlen_t(0);
            return 0;
          },
          [&](uintlen_t s, const_prop_value_t v) noexcept { pval[s] = v; },
          [&](uintlen_t b, bool x) noexcept { pbexec[b] = uint8_t(x); },
          [](bi_edge_id_t<pi_version_v>, bool) noexcept {});
      std::vector<uint8_t> reach(fn, 0);
      std::vector<uintlen_t> work{0};
      reach[0] = 1;
      while (!work.empty()) {
        const uintlen_t b = work.back();
        work.pop_back();
        for (uintlen_t t : fp.succs[b])
          if (t < fn && !reach[t]) {
            reach[t] = 1;
            work.push_back(t);
          }
      }
      for (uintlen_t b = 0; b < fn; ++b) {
        if (pbexec[b] != reach[b])
          fail("no-writes-bexec", seed);
        g_checks++;
      }
      for (uintlen_t s = 0; s < tot; ++s) {
        if (pval[s].kind != const_prop_top_v)
          fail("no-writes-top", seed);
        g_checks++;
      }
    }
  }

  // ( s126e ) eliminate_dead_code vs the mark-sweep mirror -- the three
  // observable faces + the fired-exactly-once census + the empty board
  {
    const uintlen_t total_ev = f.source_count;
    const uintlen_t nphi = f.phi_count();
    const uintlen_t nvars = f.source_count + nphi;
    for (int face = 0; face < 3; ++face) {
      const auto is_obs = [&](uintlen_t b, uintlen_t e2) noexcept -> bool {
        if (face == 0)
          return f.events[b][e2].op == op_print_v;
        if (face == 1)
          return false;
        return true;
      };
      // the mirror : the naive mark-sweep to the fixpoint
      std::vector<uintlen_t> def_e(nvars, uintlen_t(-1));
      for (uintlen_t b = 0; b < n; ++b)
        for (uintlen_t e = 0; e < f.events[b].size(); ++e)
          if (f.events[b][e].writes)
            def_e[f.events[b][e].source] = f.event_begin[b] + e;
      std::vector<uint8_t> mle(total_ev, 0), mlp(nphi, 0), mls(nvars, 0);
      for (uintlen_t b = 0; b < n; ++b)
        for (uintlen_t e = 0; e < f.events[b].size(); ++e) {
          if (!is_obs(b, e))
            continue;
          mle[f.event_begin[b] + e] = 1;
          const uintlen_t r = f.read_reach_of(b, e);
          if (r != uintlen_t(-1) && r < nvars)
            mls[r] = 1;
        }
      bool mch = true;
      while (mch) {
        mch = false;
        for (uintlen_t b = 0; b < n; ++b)
          for (uintlen_t e = 0; e < f.events[b].size(); ++e) {
            if (!mle[f.event_begin[b] + e])
              continue;
            const uintlen_t r = f.read_reach_of(b, e);
            if (r != uintlen_t(-1) && r < nvars && !mls[r]) {
              mls[r] = 1;
              mch = true;
            }
          }
        for (uintlen_t b = 0; b < n; ++b)
          for (uintlen_t phi : f.phis_f.index_range()[b]) {
            if (!mlp[phi])
              continue;
            for (uintlen_t pe : f.preds_f.index_range()[b]) {
              const uintlen_t arg = f.phi_operand_of(phi, pe);
              if (arg != uintlen_t(-1) && arg < nvars && !mls[arg]) {
                mls[arg] = 1;
                mch = true;
              }
            }
          }
        for (uintlen_t s = 0; s < nvars; ++s) {
          if (!mls[s])
            continue;
          if (s < f.source_count) {
            if (def_e[s] != uintlen_t(-1) && !mle[def_e[s]]) {
              mle[def_e[s]] = 1;
              mch = true;
            }
          } else if (!mlp[s - f.source_count]) {
            mlp[s - f.source_count] = 1;
            mch = true;
          }
        }
      }
      // the lib
      std::vector<uint8_t> fired_ev(total_ev, 0), dead_ev(total_ev, 0),
          dead_phi(nphi, 0);
      const uintlen_t ret_dead = eliminate_dead_code<pi_version_v>(
          f.succs_f, f.preds_f, f.phis_f, f.events, f.source_count, is_obs,
          [&](uintlen_t b, uintlen_t e2) noexcept {
            return f.read_reach_of(b, e2);
          },
          [&](uintlen_t b, uintlen_t e2) noexcept {
            return f.events[b][e2].writes ? uintlen_t(f.events[b][e2].source)
                                          : uintlen_t(-1);
          },
          [&](uintlen_t phi, uintlen_t pe) noexcept {
            return f.phi_operand_of(phi, pe);
          },
          [&](uintlen_t b, uintlen_t e2) noexcept {
            dead_ev[f.event_begin[b] + e2] = 1;
            fired_ev[f.event_begin[b] + e2]++;
          },
          [&](uintlen_t, uintlen_t phi, uintlen_t) noexcept {
            dead_phi[phi] = 1;
          },
          [&](uintlen_t b, uintlen_t e2) noexcept {
            fired_ev[f.event_begin[b] + e2]++;
          });
      uintlen_t want_dead = 0;
      for (uintlen_t b = 0; b < n; ++b)
        for (uintlen_t e = 0; e < f.events[b].size(); ++e) {
          const uintlen_t ordinal = f.event_begin[b] + e;
          if (dead_ev[ordinal] != uint8_t(!mle[ordinal]))
            fail("dce-event", seed);
          if (fired_ev[ordinal] != 1)
            fail("dce-fired-once", seed);
          if (!mle[ordinal])
            ++want_dead;
          g_checks += 3;
        }
      for (uintlen_t phi = 0; phi < nphi; ++phi) {
        if (dead_phi[phi] != uint8_t(!mlp[phi]))
          fail("dce-phi", seed);
        if (!mlp[phi])
          ++want_dead;
        g_checks += 2;
      }
      if (ret_dead != want_dead)
        fail("dce-count", seed);
      g_checks++;
    }
    // the empty board
    {
      const auto empty_f = make_basic_forest<pi_version_v>(
          std::vector<std::vector<uintlen_t>>{});
      const uintlen_t r0 = eliminate_dead_code<pi_version_v>(
          empty_f, empty_f, empty_f, std::vector<std::vector<pi_event_t>>{},
          uintlen_t(0),
          [](uintlen_t, uintlen_t) noexcept -> bool { return true; },
          [](uintlen_t, uintlen_t) noexcept -> uintlen_t {
            return uintlen_t(-1);
          },
          [](uintlen_t, uintlen_t) noexcept -> uintlen_t {
            return uintlen_t(-1);
          },
          [](uintlen_t, uintlen_t) noexcept -> uintlen_t {
            return uintlen_t(-1);
          },
          [](uintlen_t, uintlen_t) noexcept {},
          [](uintlen_t, uintlen_t, uintlen_t) noexcept {},
          [](uintlen_t, uintlen_t) noexcept {});
      if (r0)
        fail("dce-empty", seed);
      g_checks++;
    }
  }

  // ( s126f ) eliminate_trivial_phis vs the Briggs mirror -- the picked
  // source + the chain resolution ( cycles + non-trivial ends answer
  // undefined ) + the no-phi board
  {
    const uintlen_t nphi = f.phi_count();
    const uintlen_t nsrc = f.source_count;
    std::vector<uintlen_t> phi_home(nphi, uintlen_t(-1));
    for (uintlen_t b = 0; b < f.phis_f.node_count(); ++b)
      for (uintlen_t phi : f.phis_f.index_range()[b])
        if (phi < nphi)
          phi_home[phi] = b;
    // the mirror 's pick : the first other source , a disagreement kills
    // it ( calculate_trivial_phi_picked 's rule , spelled by hand )
    std::vector<uintlen_t> mrepl(nphi, uintlen_t(-2)); // -2 : not trivial
    for (uintlen_t p = 0; p < nphi; ++p) {
      const uintlen_t self_ = nsrc + p;
      uintlen_t pick = uintlen_t(-1);
      bool disagree = false;
      for (uintlen_t pe : f.preds_f.index_range()[phi_home[p]]) {
        const uintlen_t arg = f.phi_operand_of(p, pe);
        if (arg == uintlen_t(-1) || arg == self_)
          continue;
        if (pick == uintlen_t(-1))
          pick = arg;
        else if (pick != arg) {
          disagree = true;
          break;
        }
      }
      if (!disagree)
        mrepl[p] = pick; // the -1 stays : all operands self / undef
    }
    // the resolution : my own walk with the visited set
    auto mres = [&](uintlen_t p) noexcept -> uintlen_t {
      std::vector<uint8_t> seen(nphi, 0);
      uintlen_t cur = p;
      for (;;) {
        const uintlen_t r = mrepl[cur];
        if (r == uintlen_t(-1) || r < nsrc)
          return r;
        const uintlen_t nxt = r - nsrc;
        if (mrepl[nxt] == uintlen_t(-2))
          return uintlen_t(-1); // a non-trivial end
        if (seen[nxt])
          return uintlen_t(-1); // a cycle
        seen[cur] = 1;
        cur = nxt;
      }
    };
    // the expected stream ( blocks ascending , the row order inside )
    std::vector<std::array<uintlen_t, 4>> want{};
    for (uintlen_t b = 0; b < f.phis_f.node_count(); ++b)
      for (uintlen_t phi : f.phis_f.index_range()[b])
        if (phi < nphi && mrepl[phi] != uintlen_t(-2))
          want.push_back(
              std::array<uintlen_t, 4>{b, phi, f.phis_f.edges[phi], mres(phi)});
    std::vector<std::array<uintlen_t, 4>> got{};
    const uintlen_t ret = eliminate_trivial_phis<pi_version_v>(
        f.preds_f, f.phis_f, f.source_count,
        [&](uintlen_t phi, uintlen_t pe) noexcept {
          return f.phi_operand_of(phi, pe);
        },
        [&](uintlen_t b, uintlen_t phi, uintlen_t var,
            uintlen_t repl) noexcept {
          got.push_back(std::array<uintlen_t, 4>{b, phi, var, repl});
        });
    if (ret != uintlen_t(want.size()) || got.size() != want.size())
      fail("trivial-count", seed);
    g_checks++;
    for (uintlen_t i = 0; i < want.size() && i < got.size(); ++i) {
      if (got[i] != want[i])
        fail("trivial-row", seed);
      g_checks++;
    }
    // the no-phi board : zero reports , zero return
    {
      const uintlen_t r0 = eliminate_trivial_phis<pi_version_v>(
          f.preds_f, make_basic_forest<pi_version_v>([&] {
            std::vector<std::vector<uintlen_t>> rows(n);
            return rows;
          }()),
          f.source_count,
          [](uintlen_t, uintlen_t) noexcept -> uintlen_t {
            return uintlen_t(-1);
          },
          [](uintlen_t, uintlen_t, uintlen_t, uintlen_t) noexcept {});
      if (r0)
        fail("trivial-none", seed);
      g_checks++;
    }
  }

  // ( s126g ) eliminate_unreachable_blocks vs the BFS mirror -- the drawn
  // multi-entry set , the all-reachable identity , the empty board , the
  // edge-mapping stream
  {
    const uintlen_t gn = uintlen_t(2 + g_div.mod(rng(), 9, seed));
    std::vector<std::vector<uintlen_t>> rows(gn);
    for (uintlen_t u = 0; u < gn; ++u) {
      const uintlen_t out = uintlen_t(g_div.mod(rng(), 4, seed));
      for (uintlen_t k = 0; k < out; ++k)
        rows[u].push_back(uintlen_t(g_div.mod(rng(), gn, seed)));
    }
    const auto g_f = make_basic_forest<pi_version_v>(rows);
    const uintlen_t ecnt = uintlen_t(1 + g_div.mod(rng(), 3, seed));
    std::vector<uintlen_t> ents{};
    for (uintlen_t i = 0; i < ecnt; ++i)
      ents.push_back(uintlen_t(g_div.mod(rng(), gn, seed)));
    // the BFS mirror
    std::vector<uint8_t> reach(gn, 0);
    std::vector<uintlen_t> work{};
    for (uintlen_t e : ents)
      if (!reach[e]) {
        reach[e] = 1;
        work.push_back(e);
      }
    while (!work.empty()) {
      const uintlen_t b = work.back();
      work.pop_back();
      for (uintlen_t t : rows[b])
        if (t < gn && !reach[t]) {
          reach[t] = 1;
          work.push_back(t);
        }
    }
    std::vector<uintlen_t> want_n2o{};
    for (uintlen_t b = 0; b < gn; ++b)
      if (reach[b])
        want_n2o.push_back(b);
    std::vector<uintlen_t> o2n(gn, uintlen_t(-1));
    for (uintlen_t k = 0; k < want_n2o.size(); ++k)
      o2n[want_n2o[k]] = k;
    std::vector<uintlen_t> pfx(gn + 1, 0);
    for (uintlen_t u = 0; u < gn; ++u)
      pfx[u + 1] = pfx[u] + uintlen_t(rows[u].size());
    std::vector<std::array<uintlen_t, 2>> want_map{};
    std::vector<std::vector<uintlen_t>> want_rows{};
    // the new edge ids are GLOBAL ( compress_nodes emits
    // ret . edges . size ( ) -- the running total across every kept row ,
    // not the per-row position ) : the cursor tracks it row by row
    uintlen_t new_eid = 0;
    for (uintlen_t k = 0; k < want_n2o.size(); ++k) {
      const uintlen_t u = want_n2o[k];
      std::vector<uintlen_t> row{};
      for (uintlen_t j = 0; j < rows[u].size(); ++j)
        if (o2n[rows[u][j]] != uintlen_t(-1)) {
          want_map.push_back(std::array<uintlen_t, 2>{
              pfx[u] + j, new_eid + uintlen_t(row.size())});
          row.push_back(o2n[rows[u][j]]);
        }
      want_rows.push_back(row);
      new_eid += uintlen_t(row.size());
    }
    std::vector<std::array<uintlen_t, 2>> got_map{};
    const auto [kept, new_to_old] = eliminate_unreachable_blocks<pi_version_v>(
        g_f, ents,
        [&](edge_id_t<pi_version_v> oe, edge_id_t<pi_version_v> ne) noexcept {
          got_map.push_back(std::array<uintlen_t, 2>{oe.index, ne.index});
        });
    if (new_to_old != want_n2o)
      fail("unreach-order", seed);
    if (kept.node_count() != uintlen_t(want_n2o.size()))
      fail("unreach-count", seed);
    g_checks += 2;
    for (uintlen_t k = 0; k < want_n2o.size(); ++k) {
      const auto got_row = kept.range()[k];
      std::vector<uintlen_t> a(got_row.begin(), got_row.end());
      if (a != want_rows[k])
        fail("unreach-rows", seed);
      g_checks++;
    }
    if (got_map != want_map)
      fail("unreach-edge-map", seed);
    g_checks++;
    // the all-reachable identity face : every block an entry -- the
    // transform keeps everything ( the identity forest + the identity
    // edge ids )
    {
      std::vector<uintlen_t> all_ents{};
      for (uintlen_t b = 0; b < gn; ++b)
        all_ents.push_back(b);
      const auto [kept2, n2o2] = eliminate_unreachable_blocks<pi_version_v>(
          g_f, all_ents,
          [](edge_id_t<pi_version_v>, edge_id_t<pi_version_v>) noexcept {});
      if (n2o2.size() != gn)
        fail("unreach-identity-count", seed);
      for (uintlen_t b = 0; b < gn; ++b) {
        if (n2o2[b] != b)
          fail("unreach-identity-map", seed);
        const auto got_row = kept2.range()[b];
        std::vector<uintlen_t> a(got_row.begin(), got_row.end());
        if (a != rows[b])
          fail("unreach-identity-rows", seed);
        g_checks++;
      }
    }
    // the empty board
    {
      const auto empty_f = make_basic_forest<pi_version_v>(
          std::vector<std::vector<uintlen_t>>{});
      const auto [kept3, n2o3] = eliminate_unreachable_blocks<pi_version_v>(
          empty_f, std::vector<uintlen_t>{},
          [](edge_id_t<pi_version_v>, edge_id_t<pi_version_v>) noexcept {});
      if (kept3.node_count() || n2o3.size())
        fail("unreach-empty", seed);
      g_checks++;
    }
  }

  // ( s126h ) eliminate_dead_blocks vs the no-pred-cascade mirror -- the
  // drawn force-keep callback , the all-entries identity , the empty
  // board , the edge-mapping stream
  {
    const uintlen_t gn = uintlen_t(2 + g_div.mod(rng(), 9, seed));
    std::vector<std::vector<uintlen_t>> rows(gn);
    for (uintlen_t u = 0; u < gn; ++u) {
      const uintlen_t out = uintlen_t(g_div.mod(rng(), 4, seed));
      for (uintlen_t k = 0; k < out; ++k)
        rows[u].push_back(uintlen_t(g_div.mod(rng(), gn, seed)));
    }
    const auto g_f = make_basic_forest<pi_version_v>(rows);
    std::vector<uintlen_t> ents{uintlen_t(g_div.mod(rng(), gn, seed))};
    if (g_div.mod(rng(), 2, seed) == 0)
      ents.push_back(uintlen_t(g_div.mod(rng(), gn, seed)));
    std::vector<uint8_t> force(gn, 0);
    for (uintlen_t b = 0; b < gn; ++b)
      force[b] = uint8_t(g_div.mod(rng(), 4, seed) == 0);
    // the mirror : the no-pred cascade to the fixpoint
    std::vector<std::vector<uintlen_t>> preds_rows(gn);
    std::vector<uintlen_t> indeg(gn, 0);
    for (uintlen_t u = 0; u < gn; ++u)
      for (uintlen_t t : rows[u]) {
        preds_rows[t].push_back(u);
        ++indeg[t];
      }
    std::vector<uint8_t> keep(gn, 1), is_ent(gn, 0);
    for (uintlen_t e : ents)
      if (e < gn)
        is_ent[e] = 1;
    bool ch2 = true;
    while (ch2) {
      ch2 = false;
      for (uintlen_t b = 0; b < gn; ++b) {
        if (!keep[b] || is_ent[b] || force[b])
          continue;
        bool any = false;
        for (uintlen_t p : preds_rows[b])
          if (keep[p]) {
            any = true;
            break;
          }
        if (!any) {
          keep[b] = 0;
          ch2 = true;
        }
      }
    }
    std::vector<uintlen_t> want_n2o{};
    for (uintlen_t b = 0; b < gn; ++b)
      if (keep[b])
        want_n2o.push_back(b);
    std::vector<uintlen_t> o2n(gn, uintlen_t(-1));
    for (uintlen_t k = 0; k < want_n2o.size(); ++k)
      o2n[want_n2o[k]] = k;
    std::vector<uintlen_t> pfx(gn + 1, 0);
    for (uintlen_t u = 0; u < gn; ++u)
      pfx[u + 1] = pfx[u] + uintlen_t(rows[u].size());
    std::vector<std::array<uintlen_t, 2>> want_map{};
    std::vector<std::vector<uintlen_t>> want_rows{};
    // the same GLOBAL new-edge-id rule ( ret . edges . size ( ) , the
    // running total across the kept rows -- not the per-row position )
    uintlen_t new_eid = 0;
    for (uintlen_t k = 0; k < want_n2o.size(); ++k) {
      const uintlen_t u = want_n2o[k];
      std::vector<uintlen_t> row{};
      for (uintlen_t j = 0; j < rows[u].size(); ++j)
        if (o2n[rows[u][j]] != uintlen_t(-1)) {
          want_map.push_back(std::array<uintlen_t, 2>{
              pfx[u] + j, new_eid + uintlen_t(row.size())});
          row.push_back(o2n[rows[u][j]]);
        }
      want_rows.push_back(row);
      new_eid += uintlen_t(row.size());
    }
    std::vector<std::array<uintlen_t, 2>> got_map{};
    const auto [kept, new_to_old] = eliminate_dead_blocks<pi_version_v>(
        g_f, ents, [&](uintlen_t b) noexcept -> bool { return !!force[b]; },
        [&](edge_id_t<pi_version_v> oe, edge_id_t<pi_version_v> ne) noexcept {
          got_map.push_back(std::array<uintlen_t, 2>{oe.index, ne.index});
        });
    if (new_to_old != want_n2o)
      fail("dead-order", seed);
    if (kept.node_count() != uintlen_t(want_n2o.size()))
      fail("dead-count", seed);
    g_checks += 2;
    for (uintlen_t k = 0; k < want_n2o.size(); ++k) {
      const auto got_row = kept.range()[k];
      std::vector<uintlen_t> a(got_row.begin(), got_row.end());
      if (a != want_rows[k])
        fail("dead-rows", seed);
      g_checks++;
    }
    if (got_map != want_map)
      fail("dead-edge-map", seed);
    g_checks++;
    // the all-entries identity face : nothing ever dies
    {
      std::vector<uintlen_t> all_ents{};
      for (uintlen_t b = 0; b < gn; ++b)
        all_ents.push_back(b);
      const auto [kept2, n2o2] = eliminate_dead_blocks<pi_version_v>(
          g_f, all_ents,
          [&](uintlen_t b) noexcept -> bool { return !!force[b]; },
          [](edge_id_t<pi_version_v>, edge_id_t<pi_version_v>) noexcept {});
      if (n2o2.size() != gn)
        fail("dead-identity-count", seed);
      for (uintlen_t b = 0; b < gn; ++b) {
        if (n2o2[b] != b)
          fail("dead-identity-map", seed);
        g_checks++;
      }
    }
    // the empty board
    {
      const auto empty_f = make_basic_forest<pi_version_v>(
          std::vector<std::vector<uintlen_t>>{});
      const auto [kept3, n2o3] = eliminate_dead_blocks<pi_version_v>(
          empty_f, std::vector<uintlen_t>{},
          [](uintlen_t) noexcept -> bool { return false; },
          [](edge_id_t<pi_version_v>, edge_id_t<pi_version_v>) noexcept {});
      if (kept3.node_count() || n2o3.size())
        fail("dead-empty", seed);
      g_checks++;
    }
  }

  // ( s126i ) merge_straight_line_blocks vs the full-rescan sweep mirror
  // -- the drawn board + veto , the pinned chain collapse , the
  // all-entries identity , the empty board
  {
    const uintlen_t gn = uintlen_t(2 + g_div.mod(rng(), 9, seed));
    std::vector<std::vector<uintlen_t>> rows(gn);
    for (uintlen_t u = 0; u < gn; ++u) {
      const uintlen_t out = uintlen_t(g_div.mod(rng(), 4, seed));
      for (uintlen_t k = 0; k < out; ++k)
        rows[u].push_back(uintlen_t(g_div.mod(rng(), gn, seed)));
    }
    const auto g_f = make_basic_forest<pi_version_v>(rows);
    std::vector<uintlen_t> ents{uintlen_t(g_div.mod(rng(), gn, seed))};
    if (g_div.mod(rng(), 3, seed) == 0)
      ents.push_back(uintlen_t(g_div.mod(rng(), gn, seed)));
    std::vector<uint8_t> veto(gn, 0);
    for (uintlen_t b = 0; b < gn; ++b)
      veto[b] = uint8_t(g_div.mod(rng(), 4, seed) == 0);
    // the mirror : the static candidate set + the full-rescan merge
    // sweep ( the lib 's own worklist discipline is confluent with it )
    std::vector<std::vector<uintlen_t>> preds_rows(gn);
    std::vector<uintlen_t> indeg(gn, 0);
    for (uintlen_t u = 0; u < gn; ++u)
      for (uintlen_t t : rows[u]) {
        preds_rows[t].push_back(u);
        ++indeg[t];
      }
    std::vector<uint8_t> is_ent(gn, 0);
    for (uintlen_t e : ents)
      if (e < gn)
        is_ent[e] = 1;
    std::vector<std::vector<uintlen_t>> mrows = rows;
    std::vector<uintlen_t> mroot(gn, uintlen_t(-1));
    std::vector<uint8_t> mdead(gn, 0);
    auto mresolve = [&](uintlen_t b) noexcept -> uintlen_t {
      while (mroot[b] != uintlen_t(-1))
        b = mroot[b];
      return b;
    };
    bool ch2 = true;
    while (ch2) {
      ch2 = false;
      for (uintlen_t child = 0; child < gn; ++child) {
        if (mdead[child] || is_ent[child] || indeg[child] != 1)
          continue;
        const uintlen_t parent = mresolve(preds_rows[child][0]);
        if (parent == child)
          continue; // the self loop face
        if (mrows[parent].size() != 1 || mrows[parent][0] != child)
          continue;
        if (veto[child])
          continue;
        mrows[parent] = mrows[child];
        mdead[child] = 1;
        mroot[child] = parent;
        ch2 = true;
      }
    }
    std::vector<uintlen_t> kept_list{};
    for (uintlen_t b = 0; b < gn; ++b)
      if (!mdead[b])
        kept_list.push_back(b);
    std::vector<uintlen_t> new_of_old(gn, uintlen_t(-1));
    for (uintlen_t k = 0; k < kept_list.size(); ++k)
      new_of_old[kept_list[k]] = k;
    std::vector<std::array<uintlen_t, 2>> want_merges{};
    for (uintlen_t b = 0; b < gn; ++b)
      if (mdead[b])
        want_merges.push_back(std::array<uintlen_t, 2>{b, mresolve(b)});
    std::vector<uintlen_t> want_bmap(gn, uintlen_t(-1));
    for (uintlen_t b = 0; b < gn; ++b)
      want_bmap[b] = mdead[b] ? new_of_old[mresolve(b)] : new_of_old[b];
    std::vector<std::vector<uintlen_t>> want_rows{};
    for (uintlen_t b : kept_list)
      want_rows.push_back(mrows[b]);
    // the lib
    std::vector<std::array<uintlen_t, 2>> got_merges{};
    std::vector<uintlen_t> got_bmap(gn, uintlen_t(-1));
    const auto merged = merge_straight_line_blocks<pi_version_v>(
        g_f, ents,
        [&](uintlen_t child, uintlen_t) noexcept -> bool {
          return !veto[child];
        },
        [&](uintlen_t child, uintlen_t root) noexcept {
          got_merges.push_back(std::array<uintlen_t, 2>{child, root});
        },
        [&](uintlen_t b, uintlen_t nb2) noexcept { got_bmap[b] = nb2; });
    if (merged.node_count() != uintlen_t(kept_list.size()))
      fail("merge-count", seed);
    g_checks++;
    for (uintlen_t k = 0; k < kept_list.size(); ++k) {
      const auto got_row = merged.range()[k];
      std::vector<uintlen_t> a(got_row.begin(), got_row.end());
      if (a != want_rows[k])
        fail("merge-rows", seed);
      g_checks++;
    }
    if (got_merges != want_merges)
      fail("merge-stream", seed);
    if (got_bmap != want_bmap)
      fail("merge-block-map", seed);
    g_checks += 2;
    // the pinned chain collapse : 0 -> 1 -> ... -> k , the last row empty
    // -- one surviving block holding the last row 's content , every
    // child reported with root 0 , every block mapped to 0
    {
      const uintlen_t len = uintlen_t(3 + g_div.mod(rng(), 5, seed));
      std::vector<std::vector<uintlen_t>> chain{};
      for (uintlen_t i = 0; i + 1 < len; ++i)
        chain.push_back(std::vector<uintlen_t>{i + 1});
      chain.push_back(std::vector<uintlen_t>{});
      const auto chain_f = make_basic_forest<pi_version_v>(chain);
      std::vector<std::array<uintlen_t, 2>> cmerges{};
      std::vector<uintlen_t> cmap(len, uintlen_t(-1));
      const auto cmerged = merge_straight_line_blocks<pi_version_v>(
          chain_f, std::vector<uintlen_t>{0},
          [](uintlen_t, uintlen_t) noexcept -> bool { return true; },
          [&](uintlen_t child, uintlen_t root) noexcept {
            cmerges.push_back(std::array<uintlen_t, 2>{child, root});
          },
          [&](uintlen_t b, uintlen_t nb2) noexcept { cmap[b] = nb2; });
      if (cmerged.node_count() != 1 || cmerged.edge_count() != 0)
        fail("merge-chain-shape", seed);
      if (cmerges.size() != len - 1)
        fail("merge-chain-count", seed);
      for (uintlen_t i = 0; i < cmerges.size(); ++i) {
        if (cmerges[i][0] != i + 1 || cmerges[i][1] != 0)
          fail("merge-chain-root", seed);
        g_checks++;
      }
      for (uintlen_t b = 0; b < len; ++b) {
        if (cmap[b] != 0)
          fail("merge-chain-map", seed);
        g_checks++;
      }
      g_checks += 2;
    }
    // the all-entries identity face : no candidate ever qualifies
    {
      std::vector<uintlen_t> all_ents{};
      for (uintlen_t b = 0; b < gn; ++b)
        all_ents.push_back(b);
      uintlen_t fired = 0;
      const auto m2 = merge_straight_line_blocks<pi_version_v>(
          g_f, all_ents,
          [](uintlen_t, uintlen_t) noexcept -> bool { return true; },
          [&](uintlen_t, uintlen_t) noexcept { ++fired; },
          [](uintlen_t, uintlen_t) noexcept {});
      if (fired || m2.node_count() != gn)
        fail("merge-all-entries", seed);
      g_checks++;
    }
    // the empty board
    {
      const auto empty_f = make_basic_forest<pi_version_v>(
          std::vector<std::vector<uintlen_t>>{});
      const auto m3 = merge_straight_line_blocks<pi_version_v>(
          empty_f, std::vector<uintlen_t>{},
          [](uintlen_t, uintlen_t) noexcept -> bool { return true; },
          [](uintlen_t, uintlen_t) noexcept {},
          [](uintlen_t, uintlen_t) noexcept {});
      if (m3.node_count())
        fail("merge-empty", seed);
      g_checks++;
    }
  }

  // ( s126j ) out_degree_mask_truncated_ vs the formula mirror -- the
  // drawn masks over the harness rows , the 70-wide passthrough , the
  // empty row clears the mask whole
  {
    for (uintlen_t face = 0; face < 4; ++face) {
      const uintlen_t b = uintlen_t(g_div.mod(rng(), n, seed));
      const uintlen_t out = uintlen_t(std::ranges::size(f.succs_f.range()[b]));
      uintlen_t mask{};
      if (face == 0)
        mask = uintlen_t(g_div.mod(rng(), 8, seed));
      else if (face == 1)
        mask = ~uintlen_t(0);
      else if (face == 2)
        mask = uintlen_t(1) << (sizeof(uintlen_t) * 8 - 1);
      else
        mask = uintlen_t(g_div.mod(rng(), 64, seed)) * 3u;
      const uintlen_t got =
          out_degree_mask_truncated_<pi_version_v>(f.succs_f, b, mask);
      const uintlen_t want =
          out >= 64 ? mask : (mask & ((uintlen_t(1) << out) - 1));
      if (got != want)
        fail("mask-trunc", seed);
      g_checks++;
    }
    {
      std::vector<std::vector<uintlen_t>> star(2);
      for (uintlen_t v = 0; v < 70; ++v)
        star[0].push_back(1);
      const auto sf = make_basic_forest<pi_version_v>(star);
      if (out_degree_mask_truncated_<pi_version_v>(sf, 0, ~uintlen_t(0)) !=
          ~uintlen_t(0))
        fail("mask-wide", seed);
      if (out_degree_mask_truncated_<pi_version_v>(sf, 0, 0x123) != 0x123)
        fail("mask-wide-keep", seed);
      if (out_degree_mask_truncated_<pi_version_v>(sf, 1, ~uintlen_t(0)) != 0)
        fail("mask-empty-row", seed);
      g_checks += 3;
    }
  }

  // ( s126k ) the optimize family : the sort / filter / composition /
  // MCS / bucket / degree faces
  {
    // the drawn board : the clean targets + the junk menu ( the s105c
    // discipline ) -- the junk rides only the faces that never index a
    // node by a target value ( organize / trim reorder values , the
    // bucket / degree faces read sizes only ) ; the transform / MCS
    // faces index targets so they feed the clean twin
    const uintlen_t gn = uintlen_t(2 + g_div.mod(rng(), 9, seed));
    std::vector<std::vector<uintlen_t>> rows(gn);
    for (uintlen_t u = 0; u < gn; ++u) {
      const uintlen_t out = uintlen_t(g_div.mod(rng(), 5, seed));
      for (uintlen_t k = 0; k < out; ++k)
        rows[u].push_back(uintlen_t(g_div.mod(rng(), gn, seed)));
      if (g_div.mod(rng(), 3, seed) == 0) {
        rows[u].push_back(uintlen_t(-1));
        rows[u].push_back(gn + 1);
        rows[u].push_back(gn + 4);
        rows[u].push_back(uintlen_t(1) << (sizeof(uintlen_t) * 8 - 1));
      }
    }
    std::vector<std::vector<uintlen_t>> clean_rows(gn);
    for (uintlen_t u = 0; u < gn; ++u)
      for (uintlen_t t : rows[u])
        if (t < gn)
          clean_rows[u].push_back(t);
    const auto rows_f = make_basic_forest<pi_version_v>(rows);
    const auto clean_f = make_basic_forest<pi_version_v>(clean_rows);
    // the drawn permutation ( fisher-yates over the division magic ) + the
    // partial order ( a sub-permutation , the ascending order kept )
    std::vector<uintlen_t> perm(gn);
    for (uintlen_t i = 0; i < gn; ++i)
      perm[i] = i;
    for (uintlen_t i = 0; i + 1 < gn; ++i) {
      const uintlen_t j = i + uintlen_t(g_div.mod(rng(), gn - i, seed));
      const uintlen_t t = perm[i];
      perm[i] = perm[j];
      perm[j] = t;
    }
    std::vector<uintlen_t> part{};
    for (uintlen_t i = 0; i < gn; ++i)
      if (g_div.mod(rng(), 2, seed) == 0)
        part.push_back(i);
    if (part.empty())
      part.push_back(uintlen_t(g_div.mod(rng(), gn, seed)));
    // k1 : organize_graph_edges -- the default-less sort mirror over the
    // junky rows ( equal targets are identical bits , the none_v sorts
    // last ) + the injective-key face over the clean twin
    {
      const auto org1 = organize_graph_edges(rows_f, std::ranges::less{});
      for (uintlen_t u = 0; u < gn; ++u) {
        std::vector<uintlen_t> want = rows[u];
        std::sort(want.begin(), want.end());
        const auto got_row = org1.range()[u];
        std::vector<uintlen_t> a(got_row.begin(), got_row.end());
        if (a != want)
          fail("organize-less", seed);
        g_checks++;
      }
      const auto org2 =
          organize_graph_edges(clean_f, [&](uintlen_t l, uintlen_t r) noexcept {
            return perm[l] < perm[r];
          });
      for (uintlen_t u = 0; u < gn; ++u) {
        std::vector<uintlen_t> want = clean_rows[u];
        std::sort(want.begin(), want.end(),
                  [&](uintlen_t l, uintlen_t r) noexcept {
                    return perm[l] < perm[r];
                  });
        const auto got_row = org2.range()[u];
        std::vector<uintlen_t> a(got_row.begin(), got_row.end());
        if (a != want)
          fail("organize-key", seed);
        g_checks++;
      }
    }
    // k2 : trim_to_directed_graph_edges -- the i < j filter mirror over
    // the junky rows ( the none_v / the out-of-range values compare the
    // same way on both sides )
    {
      const auto trimmed =
          trim_to_directed_graph_edges(rows_f, std::ranges::less{});
      if (trimmed.node_count() != gn)
        fail("trim-shape", seed);
      uintlen_t want_edges = 0;
      for (uintlen_t u = 0; u < gn; ++u) {
        std::vector<uintlen_t> want{};
        for (uintlen_t t : rows[u])
          if (u < t)
            want.push_back(t);
        want_edges += uintlen_t(want.size());
        const auto got_row = trimmed.range()[u];
        std::vector<uintlen_t> a(got_row.begin(), got_row.end());
        if (a != want)
          fail("trim-filter", seed);
        g_checks++;
      }
      // the kept edge total ( the trim drops the backward / self edges )
      if (trimmed.edge_count() != want_edges)
        fail("trim-edge-count", seed);
      g_checks++;
    }
    // k3 : optimize_transformer_ordering_graph -- the umbrella vs BOTH
    // the hand mirror and the lib 's own composed pieces applied
    // individually
    {
      const auto key = [&](uintlen_t v) noexcept { return perm[v]; };
      const auto [order, forest] =
          optimize_transformer_ordering_graph<pi_version_v>(clean_f, key);
      // the hand mirror : the argsort + the key-sorted remapped rows
      std::vector<uintlen_t> want_order(gn);
      for (uintlen_t i = 0; i < gn; ++i)
        want_order[i] = i;
      std::sort(
          want_order.begin(), want_order.end(),
          [&](uintlen_t l, uintlen_t r) noexcept { return key(l) < key(r); });
      std::vector<uintlen_t> o2n(gn, uintlen_t(-1));
      for (uintlen_t k = 0; k < gn; ++k)
        o2n[want_order[k]] = k;
      std::vector<std::vector<uintlen_t>> want_rows(gn);
      for (uintlen_t k = 0; k < gn; ++k) {
        std::vector<uintlen_t> row = clean_rows[want_order[k]];
        std::sort(
            row.begin(), row.end(),
            [&](uintlen_t l, uintlen_t r) noexcept { return key(l) < key(r); });
        for (uintlen_t t : row)
          want_rows[k].push_back(o2n[t]);
      }
      if (order != want_order)
        fail("umbrella-order", seed);
      g_checks++;
      if (forest.node_count() != gn ||
          forest.edge_count() != clean_f.edge_count())
        fail("umbrella-shape", seed);
      for (uintlen_t k = 0; k < gn; ++k) {
        const auto got_row = forest.range()[k];
        std::vector<uintlen_t> a(got_row.begin(), got_row.end());
        if (a != want_rows[k])
          fail("umbrella-rows", seed);
        g_checks++;
      }
      // the composed pieces : the lib 's own argsort + organize +
      // transform , applied individually -- the umbrella must equal their
      // composition exactly
      const auto order2 = optimize_transformer_ordering<pi_version_v>(gn, key);
      const auto orgd = organize_graph_edges<pi_version_v>(
          clean_f,
          [&](uintlen_t l, uintlen_t r) noexcept { return key(l) < key(r); });
      const auto forest2 = orgd.transform(order2);
      if (order2 != want_order)
        fail("umbrella-piece-order", seed);
      for (uintlen_t k = 0; k < gn; ++k) {
        const auto got_row = forest2.range()[k];
        std::vector<uintlen_t> a(got_row.begin(), got_row.end());
        if (a != want_rows[k])
          fail("umbrella-piece-rows", seed);
        g_checks++;
      }
      g_checks++;
    }
    // k4 : optimize_maximum_cardinality_search_ordering -- both overloads
    // + the partial-order face , all vs the lib 's own bucket-list
    // discipline transliterated bit for bit ( the complement-encoded
    // priority , the doubly-linked LIFO buckets , the head-pop , the
    // reverse row walk , the min ( prio + 1 , sz - 1 ) cap ) . NOTE the
    // partial face : the lib bumps EVERY unselected neighbor of the
    // popped node -- including the UNSEEDED ones , which thereby JOIN
    // the buckets ( algo.json 's own method text " bumps each
    // unselected neighbor up one bucket " , the s61 pin ) -- so the
    // drawn subset is the SEED , not the cover ; the unseeded isolated
    // nodes starve the lists and the documented defensive early return
    // hands the short vector back . FINDING ( latent lib bug , kept as
    // the lib 's behavior since the doc supports the bump rule ) : the
    // unlink of an UNSEEDED neighbor walks its initial next / prev pair
    // ( both none_v ) , so the walk REPLACES the bucket-0 head with
    // none_v -- a seeded-but-unpopped bucket-0 node can silently drop
    // out of the lists that way and the output goes short ; the mirror
    // reproduces the whole discipline exactly so the differential
    // catches any future change either way .
    {
      auto mcs_mirror = [&](const std::vector<std::vector<uintlen_t>> &g_rows,
                            const std::vector<uintlen_t> &order) noexcept
          -> std::vector<uintlen_t> {
        const uintlen_t sz = uintlen_t(g_rows.size());
        std::vector<uintlen_t> out{};
        if (!sz)
          return out;
        std::vector<uintlen_t> nxt(sz, uintlen_t(-1)), prv(sz, uintlen_t(-1)),
            head(sz, uintlen_t(-1)),
            cmpl(sz, uintlen_t(-1)); // ~prio ; 0 : the selected face
        auto unlink_ = [&](uintlen_t i, uintlen_t bucket) noexcept {
          const uintlen_t next = nxt[i], prev = prv[i];
          if (next != uintlen_t(-1))
            prv[next] = prev;
          if (prev != uintlen_t(-1))
            nxt[prev] = next;
          else
            head[bucket] = next; // an unseeded node walks here : the
                                 // bucket-0 head is clobbered to none_v
        };
        auto link_ = [&](uintlen_t i, uintlen_t bucket) noexcept {
          nxt[i] = head[bucket];
          prv[i] = uintlen_t(-1);
          if (head[bucket] != uintlen_t(-1))
            prv[head[bucket]] = i;
          head[bucket] = i;
        };
        for (uintlen_t p = order.size(); p-- > 0;)
          link_(order[p], 0); // the reverse seeding : order [ 0 ] the head
        uintlen_t highest{};
        uintlen_t placed{};
        for (;;) {
          while (head[highest] == uintlen_t(-1)) {
            if (!highest)
              return out; // the lists ran dry : the short-vector face
            --highest;
          }
          const uintlen_t cand = head[highest];
          unlink_(cand, highest);
          cmpl[cand] = 0;
          out.push_back(cand);
          if (++placed == sz)
            return out;
          const auto &row = g_rows[cand];
          for (uintlen_t k = row.size(); k-- > 0;) { // the reverse walk
            const uintlen_t nb = row[k];
            if (nb >= sz || !cmpl[nb])
              continue; // out of range ( never drawn here ) / selected
            const uintlen_t prio_index = ~cmpl[nb];
            if (sz <= prio_index)
              continue; // the capped node is stuck at bucket sz - 1
            const uintlen_t bumped = std::min(prio_index + 1, sz - 1);
            unlink_(nb, prio_index);
            --cmpl[nb];
            link_(nb, bumped);
            highest = std::max(highest, bumped);
          }
        }
      };
      std::vector<uintlen_t> iota_order(gn);
      for (uintlen_t i = 0; i < gn; ++i)
        iota_order[i] = i;
      const auto m1 =
          optimize_maximum_cardinality_search_ordering<pi_version_v>(clean_f);
      if (m1 != mcs_mirror(clean_rows, iota_order))
        fail("mcs-iota", seed);
      g_checks++;
      const auto m2 =
          optimize_maximum_cardinality_search_ordering<pi_version_v>(clean_f,
                                                                     perm);
      if (m2 != mcs_mirror(clean_rows, perm))
        fail("mcs-order", seed);
      g_checks++;
      const auto m3 =
          optimize_maximum_cardinality_search_ordering<pi_version_v>(clean_f,
                                                                     part);
      const auto want3 = mcs_mirror(clean_rows, part);
      if (m3 != want3)
        fail("mcs-partial", seed);
      g_checks++;
      // the partial face 's documented closure ( the seed + the bumps ) :
      // the first pop is the seed head ( bucket 0 's head is order [ 0 ] ) ,
      // every later entry is a seed or a bumped neighbor of an earlier
      // entry ( the doc 's own method text ) , no duplicates , everything
      // in range . a seed node can still miss the output only through the
      // unseeded-unlink clobber documented above -- the short-vector face
      // the differential 's exact mirror already carries .
      if (m3.empty() || m3.front() != part.front())
        fail("mcs-partial-cover", seed);
      g_checks++;
      {
        std::vector<uint8_t> is_seed(gn, 0), seen(gn, 0);
        for (uintlen_t v : part)
          if (v < gn)
            is_seed[v] = 1;
        for (uintlen_t i = 0; i < m3.size(); ++i) {
          const uintlen_t v = m3[i];
          if (v >= gn || seen[v]) {
            fail("mcs-partial-cover", seed);
            break;
          }
          seen[v] = 1;
          if (is_seed[v])
            continue;
          bool bumped = false;
          for (uintlen_t j = 0; j < i && !bumped; ++j)
            for (uintlen_t nb : clean_rows[m3[j]])
              if (nb == v) {
                bumped = true;
                break;
              }
          if (!bumped)
            fail("mcs-partial-cover", seed);
        }
        g_checks++;
      }
      // the empty board : the empty forest answers empty
      const auto m0 =
          optimize_maximum_cardinality_search_ordering<pi_version_v>(
              make_basic_forest<pi_version_v>(
                  std::vector<std::vector<uintlen_t>>{}));
      if (!m0.empty())
        fail("mcs-empty", seed);
      g_checks++;
    }
    // k5 : optimize_maximum_bucket_ordering -- the stable bucket-desc
    // mirror ( the pop is the head of the bucket 's list : the ties keep
    // the order position ascending ) , the junky rows fine ( the sizes
    // only ) , the empty-board size quirk ( 1 + bucket_max junk words ,
    // the early return before the RAII truncation )
    {
      const uintlen_t cap = uintlen_t(3 + g_div.mod(rng(), 4, seed));
      std::vector<uintlen_t> bval(gn);
      for (uintlen_t i = 0; i < gn; ++i)
        bval[i] = uintlen_t(g_div.mod(rng(), cap + 1, seed));
      const auto bo = optimize_maximum_bucket_ordering<pi_version_v>(
          rows_f, perm,
          [&](uintlen_t i) noexcept -> uintlen_t { return bval[i]; }, cap);
      std::vector<uintlen_t> want = perm;
      std::stable_sort(
          want.begin(), want.end(),
          [&](uintlen_t a, uintlen_t b) noexcept { return bval[a] > bval[b]; });
      if (bo != want)
        fail("bucket-order", seed);
      g_checks++;
      // the empty board : 1 + bucket_max junk words ( the quirk pinned )
      const auto be = optimize_maximum_bucket_ordering<pi_version_v>(
          make_basic_forest<pi_version_v>(
              std::vector<std::vector<uintlen_t>>{}),
          std::vector<uintlen_t>{},
          [](uintlen_t) noexcept -> uintlen_t { return 0; }, cap);
      if (be.size() != uintlen_t(1 + cap))
        fail("bucket-empty-size", seed);
      for (uintlen_t w : be)
        if (w != uintlen_t(-1))
          fail("bucket-empty-junk", seed);
      g_checks += 2;
    }
    // k6 : optimize_maximum_degree_ordering -- both overloads vs the
    // stable degree-desc mirrors ( the junky rows : the degree counts the
    // junk slots too -- the mirror counts the same rows ) , the
    // empty-board quirk ( one junk word )
    {
      std::vector<uintlen_t> deg(gn);
      for (uintlen_t i = 0; i < gn; ++i)
        deg[i] = uintlen_t(rows[i].size());
      std::vector<uintlen_t> iota_order(gn);
      for (uintlen_t i = 0; i < gn; ++i)
        iota_order[i] = i;
      const auto d1 = optimize_maximum_degree_ordering<pi_version_v>(rows_f);
      std::vector<uintlen_t> want1 = iota_order;
      std::stable_sort(
          want1.begin(), want1.end(),
          [&](uintlen_t a, uintlen_t b) noexcept { return deg[a] > deg[b]; });
      if (d1 != want1)
        fail("degree-iota", seed);
      g_checks++;
      const auto d2 =
          optimize_maximum_degree_ordering<pi_version_v>(rows_f, perm);
      std::vector<uintlen_t> want2 = perm;
      std::stable_sort(
          want2.begin(), want2.end(),
          [&](uintlen_t a, uintlen_t b) noexcept { return deg[a] > deg[b]; });
      if (d2 != want2)
        fail("degree-order", seed);
      g_checks++;
      const auto de = optimize_maximum_degree_ordering<pi_version_v>(
          make_basic_forest<pi_version_v>(
              std::vector<std::vector<uintlen_t>>{}));
      if (de.size() != 1 || de[0] != uintlen_t(-1))
        fail("degree-empty", seed);
      g_checks++;
    }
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
inline int run_test_graph_fuzz_optimize_s126_sccp_ssaopt_optimize(int argc,
                                                                  char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s126_sccp_ssaopt_optimize",
      [](fn::fuzz_state_t &st) { fn::s126_sccp_ssaopt_optimize(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
