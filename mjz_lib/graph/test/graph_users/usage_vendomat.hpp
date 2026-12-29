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
// usage_vendomat.hpp -- task "vendomat" -- a first-time user's TUI demo of
// mjz::graph_ns::opt_ns's common-subexpression faces (graph/opt/cse.hpp).
//
// SCENARIO. A vending machine's pricing engine evaluates a straight-line
// formula over 5 price registers.  The firmware wants CSE: the repeated
// subterms computed once, plus the pruned evaluation schedule that yields
// identical totals for every slot configuration.
//
// THE FORMULA (12 straight-line ops over 5 price registers).
//   registers (value ids 0..4): r0=base  r1=deposit  r2=coupon
//                               r3=tax_bp r4=svc_fee
//   site s defines value v(5+s); block split b0/b1/b2 (a straight-line chain,
//   so the dominator tree IS the chain b0 -> b1 -> b2):
//     b0 (fee setup):
//       s00 v05 := ADD    ( r0 , r1 )   sticker + deposit (the hold)
//       s01 v06 := SUB    ( v05 , r2 ) minus the coupon
//       s02 v07 := MUL    ( r1 , r3 )   deposit * tax_bp          [entry A]
//       s03 v08 := MUL    ( r1 , r3 )   deposit * tax_bp AGAIN   [dup of s02]
//     b1 (tax pass):
//       s04 v09 := DIV10K ( v07 )       rescale the deposit tax  [entry B]
//       s05 v10 := DIV10K ( v08 )       rescale AGAIN -- arg v08 differs
//                                       from s04's v07, so round 1 MISSES;
//                                       after the redirect v08->v07 it is
//                                       a TRUE duplicate of s04 (round 2)
//       s06 v11 := MUL    ( r4 , r3 )   svc * tax_bp -- LOOKS like s02 but
//                                       differs by ONE OPERAND (r4 vs r1)
//       s07 v12 := DIV10K ( v11 )       rescale the service tax (arg v11)
//     b2 (tally):
//       s08 v13 := ADD    ( v06 , v10 ) net + dep tax (reads the dup v10)
//       s09 v14 := ADD    ( v13 , v12 ) plus svc tax
//       s10 v15 := ADD    ( r0 , r1 )   base + deposit AGAIN      [dup of s00]
//       s11 v16 := ADD    ( v14 , v15 ) grand + hold = TOTAL (reads dup v15)
//   DIV10K is the fixed-point rescale x/10000 (tax stored in basis points).
//
// ======================== HAND DERIVATIONS (made BEFORE any kernel call)
//
// D1. Round 1 (the kernel over the ORIGINAL argument rows).
//   Walk: b0 records entries (ADD r0,r1)=s00, (SUB v05,r2)=s01,
//   (MUL r1,r3)=s02; s03's key equals s02's => HIT, reuse v07.
//   b1 records (DIV10K v07)=s04; s05's args are (v08) != (v07) => MISS,
//   records its own entry; s06 (MUL r4,r3) vs (MUL r1,r3) differ in the
//   first operand => MISS; s07 (DIV10K v11) vs (DIV10K v07) => MISS.
//   b2: s08 (ADD v06,v10) MISS, s09 (ADD v13,v12) MISS, s10 (ADD r0,r1)
//   => HIT s00's entry, reuse v05; s11 (ADD v14,v15) MISS.
//   Verdict: round 1 finds exactly TWO duplicates {s02,s03}, {s00,s10};
//   hits are s03 -> (v07, s02) and s10 -> (v05, s00); all other ten
//   sites are quiet misses {found=false, val=0, site=0}.
//
// D2. The redirect fixpoint (calculate_fixpoint_rounds drives it).
//   Round 1 changes: consumers of v08 read v07 (s05), consumers of v15
//   read v05 (s11) => changed.  Round 2: s05's key is now (DIV10K v07),
//   EQUAL to s04's entry => NEW duplicate {s04,s05}, redirect v10 -> v09
//   (s08 reads v09) => changed.  Round 3: the same three hits, no new
//   redirect, no arg changes => QUIET.  So the driver answers
//   rounds == 2 and sweeps == 3, and the redirect map is exactly
//   {v08->v07, v15->v05, v10->v09} (dedup count = 3).
//
// D3. The pruned schedule.  Eliminated sites {s03, s05, s10}; the kept 9
//   ops s00,s01,s02,s04,s06,s07,s08,s09,s11 with final (redirected) args:
//   s08 ( v06 , v09 ) and s11 ( v14 , v05 ); every other kept site keeps
//   its original args.  The schedule is closed: every argument is an input
//   register or a value defined by an EARLIER KEPT site.
//
// D4. The totals (int64 cents; DIV10K truncates toward zero, all products
//   here are non-negative).  v05=r0+r1, v06=v05-r2, v07=v08=r1*r3,
//   v09=v10=v07/10000, v11=r4*r3, v12=v11/10000, v13=v06+v10,
//   v14=v13+v12, v15=v05, v16=v14+v15.  Configs (base,dep,coup,bp,svc):
//     A (125, 50, 25, 825, 75): v05=175 v06=150 v07=41250 v09=4
//        v11=61875 v12=6 v13=154 v14=160 v16=335
//     B (200,100,  0,   0,  0): v16=600
//     C (999,  5,999,7125,1234): v05=1004 v06=5 v07=35625 v09=3
//        v11=8792250 v12=879 v13=8 v14=887 v16=1891
//     D (  0,  0,  0, 825,100): v16=8
//   The pruned schedule must reproduce v16 exactly on every configuration.
// ============================================================================

#ifndef MJZ_GRAPH_USERS_USAGE_VENDOMAT_FILE_
#define MJZ_GRAPH_USERS_USAGE_VENDOMAT_FILE_

#include "../../csr.hpp"
#include "../../opt/cse.hpp"

namespace mjz_usage_vendomat_ns {

using namespace mjz;                   // uintlen_t, version_t, pair_t
using namespace mjz::graph_ns;         // the graph family
using namespace mjz::graph_ns::opt_ns; // the opt family (one deeper)

// ---------------------------------------------------------------------------
// the fixed program (all hand-derived in the file banner)
// ---------------------------------------------------------------------------
inline constexpr uintlen_t vendomat_reg_count = 5;
inline constexpr uintlen_t vendomat_site_count = 12;
inline constexpr uintlen_t vendomat_block_count = 3;
inline constexpr uintlen_t vendomat_value_count =
    vendomat_reg_count + vendomat_site_count;

enum vendomat_opcode_e : uintlen_t {
  vendomat_OP_ADD = 1,
  vendomat_OP_SUB = 2,
  vendomat_OP_MUL = 3,
  vendomat_OP_DIV10K = 4
};

inline constexpr uintlen_t vendomat_value_of_site(uintlen_t s) {
  return vendomat_reg_count + s;
}
inline const char *vendomat_mnemonic(uintlen_t opcode) {
  switch (opcode) {
  case vendomat_OP_ADD:
    return "ADD   ";
  case vendomat_OP_SUB:
    return "SUB   ";
  case vendomat_OP_MUL:
    return "MUL   ";
  default:
    return "DIV10K";
  }
}
struct vendomat_site_info_t {
  uintlen_t block;
  uintlen_t opcode;
  uintlen_t arity;
  const char *comment;
};
inline constexpr vendomat_site_info_t vendomat_sites[vendomat_site_count] = {
    {0, vendomat_OP_ADD, 2, "sticker + deposit (the hold)"},
    {0, vendomat_OP_SUB, 2, "minus the coupon"},
    {0, vendomat_OP_MUL, 2, "deposit * tax_bp"},
    {0, vendomat_OP_MUL, 2, "deposit * tax_bp AGAIN"},
    {1, vendomat_OP_DIV10K, 1, "rescale dep tax (/10000)"},
    {1, vendomat_OP_DIV10K, 1, "rescale dep tax AGAIN"},
    {1, vendomat_OP_MUL, 2, "svc * tax_bp (near-miss of s02)"},
    {1, vendomat_OP_DIV10K, 1, "rescale svc tax (/10000)"},
    {2, vendomat_OP_ADD, 2, "net + dep tax (reads the dup)"},
    {2, vendomat_OP_ADD, 2, "plus svc tax"},
    {2, vendomat_OP_ADD, 2, "base + deposit AGAIN"},
    {2, vendomat_OP_ADD, 2, "grand + hold = TOTAL (reads the dup)"}};
inline std::vector<std::vector<uintlen_t>> vendomat_original_args() {
  return std::vector<std::vector<uintlen_t>>{
      {0, 1},    // s00 v05 := ADD    ( r0 , r1 )
      {5, 2},    // s01 v06 := SUB    ( v05, r2 )
      {1, 3},    // s02 v07 := MUL    ( r1 , r3 )
      {1, 3},    // s03 v08 := MUL    ( r1 , r3 )   dup of s02
      {7},       // s04 v09 := DIV10K ( v07 )
      {8},       // s05 v10 := DIV10K ( v08 )       miss now, dup after redirect
      {4, 3},    // s06 v11 := MUL    ( r4 , r3 )   near-miss of s02
      {11},      // s07 v12 := DIV10K ( v11 )
      {6, 10},   // s08 v13 := ADD    ( v06, v10 )  reads the dup
      {13, 12},  // s09 v14 := ADD    ( v13, v12 )
      {0, 1},    // s10 v15 := ADD    ( r0 , r1 )   dup of s00
      {14, 15}}; // s11 v16 := ADD    ( v14, v15 )  reads the dup
}
inline std::vector<std::vector<uintlen_t>> vendomat_sites_of_block() {
  return std::vector<std::vector<uintlen_t>>{
      {0, 1, 2, 3}, {4, 5, 6, 7}, {8, 9, 10, 11}};
}
inline std::vector<cse_query_t> vendomat_queries() {
  std::vector<cse_query_t> q(vendomat_site_count);
  for (uintlen_t s = 0; s < vendomat_site_count; ++s) {
    q[s].key_a = vendomat_sites[s].opcode;
    q[s].key_b = vendomat_sites[s].arity;
    q[s].val = vendomat_value_of_site(s);
    q[s].eligible = true;
  }
  return q;
}
inline std::vector<std::vector<int64_t>> vendomat_configs() {
  // (base, deposit, coupon, tax_bp, svc_fee) in integer cents / basis points
  return std::vector<std::vector<int64_t>>{{125, 50, 25, 825, 75},
                                           {200, 100, 0, 0, 0},
                                           {999, 5, 999, 7125, 1234},
                                           {0, 0, 0, 825, 100}};
}
inline constexpr int64_t vendomat_expected_totals[4] = {335, 600, 1891, 8};

// ---------------------------------------------------------------------------
// little shared helpers
// ---------------------------------------------------------------------------
struct vendomat_log_t {
  uintlen_t total{};
  uintlen_t failed{};
  bool verbose{};
};
inline void vendomat_check(vendomat_log_t &log, bool ok, const char *what) {
  ++log.total;
  if (!ok)
    ++log.failed;
  if (log.verbose)
    std::printf("  [%s] %s\n", ok ? "PASS" : "FAIL", what);
}
inline unsigned long long vendomat_ull(uintlen_t v) {
  return static_cast<unsigned long long>(v);
}
inline long long vendomat_ll(int64_t v) { return static_cast<long long>(v); }
inline void vendomat_append_value_name(std::string &s, uintlen_t v) {
  if (v < vendomat_reg_count) {
    s += 'r';
    s += char('0' + v);
  } else {
    s += 'v';
    s += char('0' + v / 10);
    s += char('0' + v % 10);
  }
}
inline bool vendomat_hit_eq(const cse_hit_t &a, bool found, uintlen_t val,
                            uintlen_t site) {
  return a.found == found && a.val == val && a.site == site;
}
// cse_hit_t is a bare aggregate with no operator==: the site-indexed hit
// rows must be compared field by field (a first-timer friction point).
inline bool vendomat_hits_eq(const std::vector<cse_hit_t> &a,
                             const std::vector<cse_hit_t> &b) {
  if (a.size() != b.size())
    return false;
  for (uintlen_t i = 0; i < a.size(); ++i)
    if (a[i].found != b[i].found || a[i].val != b[i].val ||
        a[i].site != b[i].site)
      return false;
  return true;
}

inline int64_t vendomat_apply(uintlen_t opcode, int64_t a, int64_t b) {
  switch (opcode) {
  case vendomat_OP_ADD:
    return a + b;
  case vendomat_OP_SUB:
    return a - b;
  case vendomat_OP_MUL:
    return a * b;
  case vendomat_OP_DIV10K:
    return a / 10000;
  default:
    return 0;
  }
}
// evaluates the program over a config; `skip` lists eliminated sites
inline std::vector<int64_t>
vendomat_evaluate(const std::vector<int64_t> &cfg,
                  const std::vector<std::vector<uintlen_t>> &args,
                  const std::vector<uintlen_t> &skip) {
  std::vector<int64_t> vals(vendomat_value_count, 0);
  for (uintlen_t r = 0; r < vendomat_reg_count; ++r)
    vals[r] = cfg[r];
  for (uintlen_t s = 0; s < vendomat_site_count; ++s) {
    if (std::find(skip.begin(), skip.end(), s) != skip.end())
      continue;
    const int64_t a = vals[args[s][0]];
    const int64_t b = (args[s].size() > 1) ? vals[args[s][1]] : 0;
    vals[vendomat_value_of_site(s)] =
        vendomat_apply(vendomat_sites[s].opcode, a, b);
  }
  return vals;
}

// ---------------------------------------------------------------------------
// the CSE pass (the shared core for run_ and the TUI frames)
// ---------------------------------------------------------------------------
struct vendomat_result_t {
  vendomat_log_t log{};
  std::vector<std::vector<uintlen_t>> final_args{};
  std::vector<std::pair<uintlen_t, uintlen_t>> redirects{};
  std::vector<uintlen_t> eliminated{};
  std::vector<std::vector<std::vector<uintlen_t>>> args_log{};
  std::vector<std::vector<cse_hit_t>> hits_log{};
  std::vector<int64_t> totals_orig{};
  std::vector<int64_t> totals_pruned{};
  uintlen_t rounds{};
  uintlen_t sweeps{};
};

inline vendomat_result_t vendomat_cse_core(bool verbose) {
  vendomat_result_t R{};
  R.log.verbose = verbose;
  vendomat_log_t &log = R.log;

  const traversal_result_t<> dom_tree =
      make_basic_forest(std::vector<std::vector<uintlen_t>>{{1}, {2}, {}});
  const std::vector<std::vector<uintlen_t>> sites_of_block =
      vendomat_sites_of_block();
  const std::vector<cse_query_t> queries = vendomat_queries();
  const std::vector<std::vector<uintlen_t>> orig_args =
      vendomat_original_args();

  // the argument rows are the pass's working state; the fixpoint driver
  // (calculate_fixpoint_rounds) owns the loop, my step_fn owns the round:
  // run the memo kernel, record the hits, apply the redirects.
  std::vector<std::vector<uintlen_t>> args = orig_args;
  auto step = [&](uintlen_t) noexcept -> bool {
    R.hits_log.push_back(calculate_dominator_scoped_memo_hits(
        dom_tree, sites_of_block, args, queries));
    ++R.sweeps;
    const std::vector<cse_hit_t> &hits = R.hits_log.back();
    bool changed = false;
    for (uintlen_t s = 0; s < vendomat_site_count; ++s) {
      if (!hits[s].found)
        continue;
      const uintlen_t from = vendomat_value_of_site(s);
      const uintlen_t to = hits[s].val;
      bool known = false;
      for (const auto &p : R.redirects)
        known = known || (p.first == from && p.second == to);
      if (!known) {
        R.redirects.push_back({from, to});
        changed = true; // a NEW duplicate was eliminated this round
      }
      for (std::vector<uintlen_t> &row : args)
        for (uintlen_t &a : row)
          if (a == from) {
            a = to; // the client rewrite: read the leader's value
            changed = true;
          }
    }
    R.args_log.push_back(args);
    return changed;
  };

  const uintlen_t rounds = calculate_fixpoint_rounds(step, 16);

  // an independent call over the ORIGINAL rows, to pin round 1 outside the
  // driver too
  const std::vector<cse_hit_t> direct = calculate_dominator_scoped_memo_hits(
      dom_tree, sites_of_block, orig_args, queries);

  R.rounds = rounds;
  R.final_args = args;
  R.totals_orig.clear();
  R.totals_pruned.clear();
  std::vector<uintlen_t> eliminated_mask(vendomat_site_count, 0);
  for (const auto &p : R.redirects)
    eliminated_mask[p.first - vendomat_reg_count] = 1;
  for (uintlen_t s = 0; s < vendomat_site_count; ++s)
    if (eliminated_mask[s])
      R.eliminated.push_back(s);
  const std::vector<std::vector<int64_t>> configs = vendomat_configs();
  for (uintlen_t k = 0; k < configs.size(); ++k) {
    const std::vector<int64_t> vo =
        vendomat_evaluate(configs[k], orig_args, {});
    const std::vector<int64_t> vp =
        vendomat_evaluate(configs[k], R.final_args, R.eliminated);
    R.totals_orig.push_back(vo.back());
    R.totals_pruned.push_back(vp.back());
  }

  // ================= the pinned facts (D1..D4) ==============================
  vendomat_check(log, vendomat_site_count == 12 && vendomat_reg_count == 5,
                 "the program is 12 straight-line ops over 5 price registers");
  {
    uintlen_t listed = 0;
    for (uintlen_t b = 0; b < dom_tree.node_count(); ++b)
      listed += uintlen_t(sites_of_block[b].size());
    vendomat_check(log,
                   dom_tree.node_count() == vendomat_block_count &&
                       listed == vendomat_site_count,
                   "the dominator chain b0->b1->b2 covers all 12 sites");
  }
  vendomat_check(log, direct.size() == vendomat_site_count,
                 "the kernel answers one site-indexed row per site (12)");
  vendomat_check(log, vendomat_hit_eq(direct[3], true, 7, 2),
                 "round-1 hit: s03 is a duplicate of s02 (MUL r1,r3 -> v07)");
  vendomat_check(log, vendomat_hit_eq(direct[10], true, 5, 0),
                 "round-1 hit: s10 is a duplicate of s00 (ADD r0,r1 -> v05)");
  {
    bool quiet = true;
    static const uintlen_t misses[10] = {0, 1, 2, 4, 5, 6, 7, 8, 9, 11};
    for (uintlen_t s : misses)
      quiet = quiet && vendomat_hit_eq(direct[s], false, 0, 0);
    vendomat_check(log, quiet,
                   "round-1: the other ten sites are quiet misses {false,0,0}");
  }
  vendomat_check(log, !direct[5].found,
                 "round-1: s05 misses (its arg v08 differs from s04's v07)");
  vendomat_check(log, !direct[6].found,
                 "round-1: s06 misses (looks repeated, one operand differs)");
  vendomat_check(log, !direct[7].found,
                 "round-1: s07 misses (arg v11 differs from s04's v07)");
  vendomat_check(log, rounds == 2,
                 "the fixpoint converges in 2 changed rounds");
  vendomat_check(log, R.sweeps == 3,
                 "the driver swept 3 rounds (2 changed + the quiet one)");
  vendomat_check(
      log, R.hits_log.size() == 3 && vendomat_hits_eq(R.hits_log[0], direct),
      "the driver's first sweep equals the direct round-1 call");
  vendomat_check(
      log, vendomat_hit_eq(R.hits_log[1][5], true, 9, 4),
      "round-2 hit: s05 becomes a duplicate of s04 (DIV10K v07 -> v09)");
  vendomat_check(log,
                 vendomat_hit_eq(R.hits_log[1][3], true, 7, 2) &&
                     vendomat_hit_eq(R.hits_log[1][10], true, 5, 0),
                 "round-2: s03 and s10 still hit the same leaders");
  {
    uintlen_t hits = 0;
    for (const cse_hit_t &h : R.hits_log[1])
      hits += h.found ? 1u : 0u;
    vendomat_check(log, hits == 3,
                   "round-2: exactly 3 hits and 8 quiet misses");
  }
  vendomat_check(
      log, vendomat_hits_eq(R.hits_log[2], R.hits_log[1]),
      "the quiet round-3 sweep repeats round-2 exactly (idempotence)");
  {
    std::vector<std::pair<uintlen_t, uintlen_t>> want = {
        {8, 7}, {10, 9}, {15, 5}};
    std::vector<std::pair<uintlen_t, uintlen_t>> got = R.redirects;
    std::sort(got.begin(), got.end());
    std::sort(want.begin(), want.end());
    vendomat_check(
        log, got == want,
        "the redirect map is exactly {v08->v07, v15->v05, v10->v09}");
  }
  vendomat_check(
      log, R.eliminated == std::vector<uintlen_t>({3, 5, 10}),
      "eliminated sites are exactly {s03, s05, s10} (dedup count 3)");
  vendomat_check(log, vendomat_site_count - R.eliminated.size() == 9,
                 "the pruned schedule has 9 ops (12 - 3)");
  vendomat_check(log, R.final_args[8] == std::vector<uintlen_t>({6, 9}),
                 "s08's final args are (v06, v09) (redirected from v10)");
  vendomat_check(log, R.final_args[11] == std::vector<uintlen_t>({14, 5}),
                 "s11's final args are (v14, v05) (redirected from v15)");
  {
    bool same = true;
    static const uintlen_t untouched[7] = {0, 1, 2, 4, 6, 7, 9};
    for (uintlen_t s : untouched)
      same = same && R.final_args[s] == orig_args[s];
    vendomat_check(log, same, "every other kept site kept its original args");
  }
  { // closedness + program order of the pruned schedule
    bool closed = true;
    for (uintlen_t s = 0; s < vendomat_site_count; ++s) {
      if (std::find(R.eliminated.begin(), R.eliminated.end(), s) !=
          R.eliminated.end())
        continue;
      for (uintlen_t a : R.final_args[s]) {
        if (a < vendomat_reg_count)
          continue; // an input register
        const uintlen_t def_site = a - vendomat_reg_count;
        const bool kept = std::find(R.eliminated.begin(), R.eliminated.end(),
                                    def_site) == R.eliminated.end();
        closed = closed && kept && def_site < s;
      }
    }
    vendomat_check(
        log, closed,
        "the pruned schedule is closed (args are inputs or earlier kept defs)");
  }
  { // the duplicate classes, op-for-op (the CSE verdict)
    const bool classC = vendomat_hit_eq(R.hits_log[0][10], true, 5, 0) &&
                        orig_args[0] == orig_args[10] &&
                        vendomat_sites[0].opcode == vendomat_sites[10].opcode;
    const bool classA = vendomat_hit_eq(R.hits_log[0][3], true, 7, 2) &&
                        orig_args[2] == orig_args[3] &&
                        vendomat_sites[2].opcode == vendomat_sites[3].opcode;
    const bool classB = vendomat_hit_eq(R.hits_log[1][5], true, 9, 4) &&
                        R.final_args[4] == R.final_args[5] &&
                        vendomat_sites[4].opcode == vendomat_sites[5].opcode;
    vendomat_check(log, classC, "duplicate class {s00,s10} = ADD ( r0 , r1 )");
    vendomat_check(log, classA, "duplicate class {s02,s03} = MUL ( r1 , r3 )");
    vendomat_check(
        log, classB,
        "duplicate class {s04,s05} = DIV10K ( v07 ) after the redirect");
  }
  { // the near-miss: same opcode + arity, exactly ONE operand differs
    uintlen_t diffs = 0;
    for (uintlen_t k = 0; k < orig_args[2].size(); ++k)
      diffs += (orig_args[2][k] != orig_args[6][k]) ? 1u : 0u;
    const bool near_miss =
        vendomat_sites[2].opcode == vendomat_sites[6].opcode &&
        vendomat_sites[2].arity == vendomat_sites[6].arity && diffs == 1;
    vendomat_check(log, near_miss && !direct[6].found,
                   "near-miss: s06 vs s02 share opcode+arity, differ in "
                   "exactly ONE operand");
  }
  { // the totals (D4): original == hand constant, pruned == original
    char buf[96];
    static const char tag[4] = {'A', 'B', 'C', 'D'};
    for (uintlen_t k = 0; k < R.totals_orig.size(); ++k) {
      std::snprintf(buf, sizeof buf,
                    "cfg %c: the original schedule's total is %lld", tag[k],
                    vendomat_ll(R.totals_orig[k]));
      vendomat_check(log, R.totals_orig[k] == vendomat_expected_totals[k], buf);
      std::snprintf(buf, sizeof buf,
                    "cfg %c: the pruned schedule's total matches (%lld)",
                    tag[k], vendomat_ll(R.totals_pruned[k]));
      vendomat_check(log, R.totals_pruned[k] == R.totals_orig[k], buf);
    }
    // the theory anchor: each duplicate value equals its leader on every cfg
    bool dup_exact = true;
    for (uintlen_t k = 0; k < configs.size(); ++k) {
      const std::vector<int64_t> vo =
          vendomat_evaluate(configs[k], orig_args, {});
      dup_exact =
          dup_exact && vo[8] == vo[7] && vo[10] == vo[9] && vo[15] == vo[5];
    }
    vendomat_check(log, dup_exact,
                   "every duplicate value equals its leader on all 4 configs "
                   "(v08=v07 v10=v09 v15=v05)");
    // cfg A intermediates (D4)
    const std::vector<int64_t> va =
        vendomat_evaluate(configs[0], orig_args, {});
    vendomat_check(log, va[9] == 4,
                   "cfg A intermediate: v09 == 4 (dep tax rescaled)");
    vendomat_check(log, va[12] == 6,
                   "cfg A intermediate: v12 == 6 (svc tax rescaled)");
    vendomat_check(log, va[13] == 154,
                   "cfg A intermediate: v13 == 154 (net + dep tax)");
  }
  return R;
}

// ---------------------------------------------------------------------------
// run_vendomat -- prints the audit and returns the FAILED-check count
// ---------------------------------------------------------------------------
inline int run_vendomat() {
  std::printf("=== vendomat: pricing-engine CSE (opt/cse.hpp) ===\n");
  const std::vector<std::vector<uintlen_t>> orig = vendomat_original_args();
  for (uintlen_t s = 0; s < vendomat_site_count; ++s) {
    std::printf("  s%02llu v%02llu := %s( ", vendomat_ull(s),
                vendomat_ull(vendomat_value_of_site(s)),
                vendomat_mnemonic(vendomat_sites[s].opcode));
    for (uintlen_t k = 0; k < orig[s].size(); ++k) {
      std::string name;
      vendomat_append_value_name(name, orig[s][k]);
      if (k)
        std::printf(" , ");
      std::printf("%s", name.c_str());
    }
    std::printf(" )   ; %s\n", vendomat_sites[s].comment);
  }
  const vendomat_result_t R = vendomat_cse_core(true);
  std::printf("fixpoint: %llu changed rounds, %llu sweeps, %llu redirects:",
              vendomat_ull(R.rounds), vendomat_ull(R.sweeps),
              vendomat_ull(R.redirects.size()));
  for (const auto &p : R.redirects)
    std::printf(" v%llu->v%llu", vendomat_ull(p.first), vendomat_ull(p.second));
  std::printf("\npruned schedule (%llu ops):",
              vendomat_ull(vendomat_site_count - R.eliminated.size()));
  for (uintlen_t s = 0; s < vendomat_site_count; ++s)
    if (std::find(R.eliminated.begin(), R.eliminated.end(), s) ==
        R.eliminated.end())
      std::printf(" s%02llu", vendomat_ull(s));
  std::printf("\ntotals (original vs pruned):");
  for (uintlen_t k = 0; k < R.totals_orig.size(); ++k)
    std::printf(" %lld/%lld", vendomat_ll(R.totals_orig[k]),
                vendomat_ll(R.totals_pruned[k]));
  std::printf("\n=== vendomat: %llu/%llu facts verified, %llu failed ===\n",
              vendomat_ull(R.log.total - R.log.failed),
              vendomat_ull(R.log.total), vendomat_ull(R.log.failed));
  return int(R.log.failed);
}

// ---------------------------------------------------------------------------
// the TUI face -- 10 frames, 24 lines x 80 visible columns, pure in `frame`
// ---------------------------------------------------------------------------
inline constexpr uintlen_t vendomat_frame_count = 10;

struct vendomat_canvas_t {
  char cells[24][80];
  unsigned char colors[24][80];
};
inline void vendomat_canvas_init(vendomat_canvas_t &cv) {
  for (uintlen_t r = 0; r < 24; ++r)
    for (uintlen_t c = 0; c < 80; ++c) {
      cv.cells[r][c] = ' ';
      cv.colors[r][c] = 0;
    }
}
inline void vendomat_canvas_put(vendomat_canvas_t &cv, uintlen_t r, uintlen_t c,
                                const char *s, unsigned char color) {
  if (24 <= r)
    return;
  for (uintlen_t i = 0; s[i] != '\0' && c + i < 80; ++i) {
    cv.cells[r][c + i] = s[i];
    cv.colors[r][c + i] = color;
  }
}
inline void vendomat_canvas_h(vendomat_canvas_t &cv, uintlen_t r, uintlen_t c,
                              uintlen_t n, char ch, unsigned char color) {
  if (24 <= r)
    return;
  for (uintlen_t i = 0; i < n && c + i < 80; ++i) {
    cv.cells[r][c + i] = ch;
    cv.colors[r][c + i] = color;
  }
}
inline void vendomat_append_sgr(std::string &out, unsigned char code) {
  out += "\x1b[";
  out += char('0' + code / 10);
  if (code >= 10)
    out += char('0' + code % 10);
  out += 'm';
}
inline void vendomat_emit(const vendomat_canvas_t &cv, std::string &out) {
  for (uintlen_t r = 0; r < 24; ++r) {
    unsigned char cur = 0;
    for (uintlen_t c = 0; c < 80; ++c) {
      if (cv.colors[r][c] != cur) {
        vendomat_append_sgr(out, cv.colors[r][c]);
        cur = cv.colors[r][c];
      }
      out += cv.cells[r][c];
    }
    if (cur != 0)
      vendomat_append_sgr(out, 0);
    out += '\n';
  }
}
inline void vendomat_append_site_row(std::string &s, uintlen_t site,
                                     const std::vector<uintlen_t> &args,
                                     const char *comment) {
  s += 's';
  s += char('0' + site / 10);
  s += char('0' + site % 10);
  s += ' ';
  vendomat_append_value_name(s, vendomat_value_of_site(site));
  s += " := ";
  s += vendomat_mnemonic(vendomat_sites[site].opcode);
  s += '(';
  for (uintlen_t k = 0; k < args.size(); ++k) {
    s += ' ';
    vendomat_append_value_name(s, args[k]);
    s += (k + 1 < args.size()) ? ',' : ' ';
  }
  s += ')';
  while (s.size() < 32)
    s += ' ';
  s += "; ";
  s += comment;
}
// the 12 op rows live at these canvas rows (block separators between)
inline constexpr uintlen_t vendomat_site_row[vendomat_site_count] = {
    3, 4, 5, 6, 8, 9, 10, 11, 13, 14, 15, 16};

inline void tui_vendomat_frame(uintlen_t frame, std::string &out) {
  const vendomat_result_t R = vendomat_cse_core(false);
  const uintlen_t f = frame % vendomat_frame_count;
  vendomat_canvas_t cv;
  vendomat_canvas_init(cv);

  // which argument snapshot the frame shows (f0-f3 original, f4/f5 after
  // round 1, f6 after round 2, f7+ the final pruned view)
  const std::vector<std::vector<uintlen_t>> shown_args =
      (f <= 3) ? vendomat_original_args()
               : ((f <= 5) ? R.args_log[0] : R.args_log[1]);

  unsigned char col[vendomat_site_count];
  const char *comment[vendomat_site_count];
  for (uintlen_t s = 0; s < vendomat_site_count; ++s) {
    col[s] = 97;
    comment[s] = vendomat_sites[s].comment;
  }
  const char *subtitle = "";
  if (f == 0) {
    subtitle = "the straight-line pricing formula: 12 ops, 5 price registers";
  } else if (f == 1) {
    subtitle =
        "round 1, block b0: the memo table records s00 s01 s02 -- s03 HITS";
    col[0] = 92;
    comment[0] = "sticker + deposit [entry C]";
    col[1] = 97;
    comment[1] = "minus the coupon [entry]";
    col[2] = 91;
    comment[2] = "deposit * tax_bp  [entry A]";
    col[3] = 91;
    comment[3] = "DUP of s02 -> reuse v07";
    for (uintlen_t s = 4; s < vendomat_site_count; ++s)
      col[s] = 90;
  } else if (f == 2) {
    subtitle = "round 1, block b1: s05 and s06 MISS -- both look repeated, but "
               "are not";
    col[0] = 32;
    col[2] = 31;
    col[3] = 31;
    col[1] = 90;
    col[4] = 94;
    comment[4] = "rescale dep tax  [entry B]";
    col[5] = 93;
    comment[5] = "MISS: arg v08 != v07 (differs by one operand)";
    col[6] = 93;
    comment[6] = "NEAR-MISS of s02: r4 vs r1 (one operand)";
    col[7] = 97;
    comment[7] = "rescale svc tax  [entry, arg v11]";
    for (uintlen_t s = 8; s < vendomat_site_count; ++s)
      col[s] = 90;
  } else if (f == 3) {
    subtitle = "round 1, block b2: s10 HITS s00 -- the second true duplicate";
    col[0] = 32;
    col[1] = 90;
    col[2] = 31;
    col[3] = 31;
    col[4] = 34;
    col[5] = 90;
    col[6] = 90;
    col[7] = 90;
    col[8] = 97;
    comment[8] = "net + dep tax [entry, reads dup v10]";
    col[9] = 97;
    comment[9] = "plus svc tax [entry]";
    col[10] = 92;
    comment[10] = "DUP of s00 -> reuse v05";
    col[11] = 97;
    comment[11] = "grand + hold [entry, reads dup v15]";
  } else if (f == 4) {
    subtitle = "redirect pass 1: consumers of v08 and v15 read v07 and v05";
    col[5] = 96;
    comment[5] = "redirected: v08 -> v07 (key now equals s04's!)";
    col[11] = 96;
    comment[11] = "redirected: v15 -> v05";
    for (uintlen_t s = 0; s < vendomat_site_count; ++s)
      if (s != 5 && s != 11)
        col[s] = 90;
  } else if (f == 5) {
    subtitle =
        "round 2: NOW s05's key (DIV10K v07) equals s04's -- a NEW duplicate";
    col[4] = 94;
    comment[4] = "rescale dep tax  [entry B]";
    col[5] = 94;
    comment[5] = "NOW DUP of s04 -> reuse v09 (round 2!)";
    for (uintlen_t s = 0; s < vendomat_site_count; ++s)
      if (s != 4 && s != 5)
        col[s] = 90;
  } else if (f == 6) {
    subtitle =
        "redirect pass 2: v10 -> v09; round 3 is quiet -- the fixpoint stops";
    col[8] = 96;
    comment[8] = "redirected: v10 -> v09";
    for (uintlen_t s = 0; s < vendomat_site_count; ++s)
      if (s != 8)
        col[s] = 90;
  } else {
    // f7..f9: the pruned schedule + the verdict
    subtitle =
        (f == 7)
            ? "the pruned schedule: 12 ops -> 9 ops, identical totals"
            : ((f == 8) ? "slot configurations A..D: original vs pruned totals"
                        : "VERIFIED: 3 duplicate classes, 1 near-miss, 9-op "
                          "schedule");
    col[3] = 90;
    comment[3] = "ELIMINATED (reuses s02's v07)";
    col[5] = 90;
    comment[5] = "ELIMINATED (reuses s04's v09, round 2)";
    col[10] = 90;
    comment[10] = "ELIMINATED (reuses s00's v05)";
    col[8] = 97;
    comment[8] = "net + dep tax (arg v10 -> v09)";
    col[11] = 97;
    comment[11] = "grand + hold (arg v15 -> v05)";
  }

  // title / subtitle
  vendomat_canvas_put(cv, 0, 0, "VENDOMAT PRICING CSE", 97);
  {
    char buf[32];
    std::snprintf(buf, sizeof buf, "frame %llu/9", vendomat_ull(f));
    vendomat_canvas_put(cv, 0, 80 - uintlen_t(11), buf, 0);
  }
  vendomat_canvas_put(cv, 1, 0, subtitle, 96);
  // the block separators
  vendomat_canvas_put(cv, 2, 0, "-- b0: fee setup ", 90);
  vendomat_canvas_h(cv, 2, 17, 63, '-', 90);
  vendomat_canvas_put(cv, 7, 0, "-- b1: the tax pass ", 90);
  vendomat_canvas_h(cv, 7, 20, 60, '-', 90);
  vendomat_canvas_put(cv, 12, 0, "-- b2: the tally ", 90);
  vendomat_canvas_h(cv, 12, 17, 63, '-', 90);
  // the 12 op rows
  for (uintlen_t s = 0; s < vendomat_site_count; ++s) {
    std::string row;
    vendomat_append_site_row(row, s, shown_args[s], comment[s]);
    vendomat_canvas_put(cv, vendomat_site_row[s], 0, row.c_str(), col[s]);
  }
  // the panel
  if (f == 0) {
    vendomat_canvas_put(
        cv, 18, 1, "registers: r0=base r1=deposit r2=coupon r3=tax_bp r4=svc",
        0);
    vendomat_canvas_put(cv, 19, 1,
                        "kernel: calculate_dominator_scoped_memo_hits", 92);
    vendomat_canvas_put(
        cv, 20, 1, "driver: calculate_fixpoint_rounds (the redirect fixpoint)",
        92);
  } else if (f == 1) {
    vendomat_canvas_put(cv, 18, 1,
                        "duplicate class A = {s02, s03}: MUL ( r1 , r3 )", 91);
    vendomat_canvas_put(cv, 19, 1,
                        "one computation kept (s02); s03 reuses value v07", 91);
  } else if (f == 2) {
    vendomat_canvas_put(
        cv, 18, 1,
        "s05: same OPCODE as s04, but the ARGUMENT row differs -> miss", 93);
    vendomat_canvas_put(
        cv, 19, 1,
        "s06: same opcode as s02, ONE operand differs (r4 vs r1) -> miss", 93);
  } else if (f == 3) {
    vendomat_canvas_put(cv, 18, 1,
                        "duplicate class C = {s00, s10}: ADD ( r0 , r1 )", 92);
    vendomat_canvas_put(
        cv, 19, 1, "round-1 verdict: 2 true duplicates, 1 near-miss (s06)", 0);
  } else if (f == 4) {
    vendomat_canvas_put(cv, 18, 1,
                        "round 1 changed = true: v08 -> v07, v15 -> v05", 96);
    vendomat_canvas_put(
        cv, 19, 1, "the pruned schedule is NOT done: s05 still computes", 0);
  } else if (f == 5) {
    vendomat_canvas_put(cv, 18, 1,
                        "duplicate class B = {s04, s05}: DIV10K ( v07 )", 94);
    vendomat_canvas_put(
        cv, 19, 1, "a duplicate the FIRST pass could not see -- two rounds",
        94);
  } else if (f == 6) {
    vendomat_canvas_put(
        cv, 18, 1, "round 2 changed = true: v10 -> v09; round 3 is QUIET", 96);
    vendomat_canvas_put(
        cv, 19, 1, "calculate_fixpoint_rounds answers 2 (quiet round excluded)",
        96);
  } else if (f == 7) {
    vendomat_canvas_put(
        cv, 18, 1, "kept ops: s00 s01 s02 s04 s06 s07 s08 s09 s11  (9 ops)", 0);
    vendomat_canvas_put(
        cv, 19, 1,
        "every remaining argument is an input or an earlier kept def", 0);
  } else if (f == 8) {
    char buf[96];
    static const char tag[4] = {'A', 'B', 'C', 'D'};
    for (uintlen_t k = 0; k < R.totals_orig.size(); ++k) {
      std::snprintf(
          buf, sizeof buf,
          "cfg %c: original total %lld, pruned total %lld  (identical)", tag[k],
          vendomat_ll(R.totals_orig[k]), vendomat_ll(R.totals_pruned[k]));
      vendomat_canvas_put(cv, uintlen_t(17 + k), 1, buf, 0);
    }
    vendomat_canvas_put(cv, 21, 1, "DIV10K truncates: 41250/10000 = 4", 90);
  } else {
    vendomat_canvas_put(
        cv, 18, 1, "classes {s00,s10} {s02,s03} {s04,s05}; near-miss s06 kept;",
        92);
    vendomat_canvas_put(
        cv, 19, 1, "pruned 9 ops; identical totals on all 4 cfgs; rounds == 2;",
        92);
    vendomat_canvas_put(
        cv, 20, 1, "redirect map: v08->v07  v15->v05  v10->v09 (3 dedups).",
        92);
  }
  {
    char buf[80];
    if (R.log.failed == 0)
      std::snprintf(buf, sizeof buf, "[ PASS ] %llu/%llu facts verified",
                    vendomat_ull(R.log.total - R.log.failed),
                    vendomat_ull(R.log.total));
    else
      std::snprintf(buf, sizeof buf, "[ FAIL ] %llu of %llu facts failed",
                    vendomat_ull(R.log.failed), vendomat_ull(R.log.total));
    vendomat_canvas_put(cv, 22, 1, buf, R.log.failed == 0 ? 92 : 91);
  }
  vendomat_canvas_put(
      cv, 23, 0, "mjz_lib graph/opt/cse.hpp -- memo hits + fixpoint rounds",
      90);
  vendomat_emit(cv, out);
}

} // namespace mjz_usage_vendomat_ns

using mjz_usage_vendomat_ns::run_vendomat;
using mjz_usage_vendomat_ns::tui_vendomat_frame;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_vendomat(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_vendomat();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_VENDOMAT_FILE_
