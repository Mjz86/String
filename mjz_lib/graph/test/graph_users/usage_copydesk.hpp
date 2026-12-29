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
// usage_copydesk.hpp -- task "copydesk" (TUI round): a print shop's
// dead-store audit rendered as terminal art. First-time user of mjz's
// header-only C++20 graph library; EVERY expected fact below was
// hand-derived on paper BEFORE the kernel ran.
//
// SCENARIO: the shop runs a job sheet as straight-line register code over
// 5 registers r0..r4. Each line is `reg[k] = reg[j] op const`, a copy, or
// the final print. Every line that WRITES a register costs ink. The shop
// wants the dead-store pass (graph/opt/dse.hpp): which WRITES are
// overwritten before any read (wasted ink), and the pruned job sheet that
// prints the same result.
//
// ----------------------------- THE JOB SHEET -------------------------------
//  op  code             value id  events emitted (in order)
//   0  r0 = 10          v0        store r0 <- v0
//   1  r1 = 32          v1        store r1 <- v1
//   2  r2 = r0 + 3      v2        load r0; store r2 <- v2
//   3  r1 = r1 + 8      v3        load r1; store r1 <- v3
//   4  r3 = r2 + 7      v4        load r2; store r3 <- v4
//   5  r4 = r3 * 2      v5        load r3; store r4 <- v5
//   6  r2 = r2 (copy)   v2 again  load r2; store r2 <- v2  (SELF-COPY)
//   7  r4 = r3 + 18     v7        load r3; store r4 <- v7
//   8  r3 = r0 - 4      v8        load r0; store r3 <- v8
//   9  r0 = 99          v9        store r0 <- v9
//  10  r0 = r3 + 34     v10       load r3; store r0 <- v10
//  11  print r0, r4     --        load r0; load r4   (final read of 2 regs)
// 21 events in ONE block/row (10 loads + 11 stores), straight-line code
// with no traps/calls/prints in the middle: nothing forces a dse_break_v;
// the print at the end is an EXACT read, modeled as loads.
//
// --------------------------- HAND DERIVATIONS ------------------------------
// The dse window table tracks, per (group=0, key=register): the remembered
// live store (site = its GLOBAL EVENT ORDINAL, counting loads too), its
// value id, and a read flag. Rules (checked in order): a store of the SAME
// value id to the same slot dies itself (rule same, survivor stands); a
// store of a DIFFERENT value over an UNREAD remembered store kills the
// remembered one (rule overwrite); loads set the read flag.
//
// (A) sweeping the 21 events by hand (event ordinals in brackets):
//   [0] store r0 v0   -> table r0=(0,v0,unread)
//   [1] store r1 v1   -> r1=(1,v1,unread)
//   [2] load r0        -> r0 read
//   [3] store r2 v2   -> r2=(3,v2,unread)
//   [4] load r1        -> r1 read
//   [5] store r1 v3   -> r1 WAS read: no kill; r1=(5,v3,unread)
//   [6] load r2        -> r2 read
//   [7] store r3 v4   -> r3=(7,v4,unread)
//   [8] load r3        -> r3 read
//   [9] store r4 v5   -> r4=(9,v5,unread)
//  [10] load r2        -> r2 read again (the self-copy's own read)
//  [11] store r2 v2   -> SAME value id as the remembered (3,v2): the NEW
//                        store dies -- dead.push({11, rule same})
//  [12] load r3        -> r3 read again (2nd read of v4)
//  [13] store r4 v7   -> (9,v5) UNREAD and different value: the REMEMBERED
//                        store dies -- dead.push({9, rule overwrite});
//                        r4=(13,v7,unread)
//  [14] load r0        -> r0 read again (2nd read of v0)
//  [15] store r3 v8   -> (7,v4) WAS read (twice): NO kill; r3=(15,v8,unread)
//  [16] store r0 v9   -> (0,v0) WAS read: NO kill; r0=(16,v9,unread)
//  [17] load r3        -> r3 read
//  [18] store r0 v10  -> (16,v9) UNREAD, different value: it dies --
//                        dead.push({16, rule overwrite}); r0=(18,v10,unread)
//  [19] load r0        -> r0 read (final print)
//  [20] load r4        -> r4 read (final print)
//
// (B) the dead-store list, in the kernel's DISCOVERY order (the sweep
//     order, NOT site order -- the self-copy verdict at [11] is discovered
//     before the overwrite verdict at [13] even though site 9 < site 11):
//       dead[0] = {site 11, dse_same_v}      -> op6 (the self-copy)
//       dead[1] = {site  9, dse_overwrite_v} -> op5 (r4 = 40, unread)
//       dead[2] = {site 16, dse_overwrite_v} -> op9 (r0 = 99, unread)
//     count = 3 dead writes; the other 8 stores are live.
// (C) write-for-write verdicts: op0 live (read @op2 before both later r0
//     writes), op1 live (read @op3), op2 live (read @op4, @op6), op3 live
//     (r1's final value, never read again -- a trailing store the window
//     cannot remove), op4 live (read TWICE @op5,@op7, then overwritten
//     @op8 -- the read flag saves it), op5 DEAD (overwritten @op7 before
//     any read), op6 DEAD (same-value self-copy), op7 live (read @op11),
//     op8 live (read @op10), op9 DEAD (overwritten @op10 before any read),
//     op10 live (read @op11, the print).
// (D) replay semantics: r0=10, r1=32, r2=13, r3=20, r4=40, (self-copy keeps
//     r2=13), r4=38, r3=6, r0=99, r0=40 -> final registers
//     (r0,r1,r2,r3,r4) = (40, 40, 13, 6, 38); the print says "40, 38".
// (E) pruned replay (dropping the kernel's 3 dead writes): identical
//     (40, 40, 13, 6, 38) and the same printed pair -- the pruned sheet
//     prints the same result.
// (F) window-break soundness pair (the kernel's contract: a row boundary is
//     a window break): the single-row stream [store k0 v1; store k0 v2]
//     answers dead = [{0, overwrite}]; the SAME two stores split into two
//     rows answer dead = [] -- the pass does NOT kill across the window
//     break (sound, not aggressive).
// ---------------------------------------------------------------------------

#ifndef MJZ_GRAPH_USERS_USAGE_COPYDESK_FILE_
#define MJZ_GRAPH_USERS_USAGE_COPYDESK_FILE_

#include "../../opt/base.hpp" // none_v (the opt family's no-id sentinel)
#include "../../opt/dse.hpp"  // calculate_dead_stores + the dse_* constants

using namespace mjz;                   // the scalars (uintlen_t, pair_t, ...)
using namespace mjz::graph_ns;         // the graph family
using namespace mjz::graph_ns::opt_ns; // the opt family (the full preamble)

// ----------------------------- fixed data ----------------------------------
enum : uintlen_t {
  cd_set_e = 0,
  cd_add_e,
  cd_sub_e,
  cd_mul_e,
  cd_copy_e,
  cd_print_e
};
inline constexpr uintlen_t copydesk_op_count_v = 12;
inline constexpr uintlen_t copydesk_reg_count_v = 5;
struct copydesk_op_t final {
  uintlen_t kind{};
  uintlen_t dst{};
  uintlen_t src{};
  long long cst{};
};
// the job sheet, in program order (src/dst = none_v = "no register").
inline constexpr copydesk_op_t copydesk_sheet_v[copydesk_op_count_v] = {
    {cd_set_e, 0, none_v, 10},       //  0: r0 = 10
    {cd_set_e, 1, none_v, 32},       //  1: r1 = 32
    {cd_add_e, 2, 0, 3},             //  2: r2 = r0 + 3
    {cd_add_e, 1, 1, 8},             //  3: r1 = r1 + 8
    {cd_add_e, 3, 2, 7},             //  4: r3 = r2 + 7
    {cd_mul_e, 4, 3, 2},             //  5: r4 = r3 * 2
    {cd_copy_e, 2, 2, 0},            //  6: r2 = r2     (self-copy)
    {cd_add_e, 4, 3, 18},            //  7: r4 = r3 + 18
    {cd_sub_e, 3, 0, 4},             //  8: r3 = r0 - 4
    {cd_set_e, 0, none_v, 99},       //  9: r0 = 99     (the dead write)
    {cd_add_e, 0, 3, 34},            // 10: r0 = r3 + 34
    {cd_print_e, none_v, none_v, 0}, // 11: print r0, r4
};

// hand-derived (B): the exact dead-store sequence in discovery order,
// expressed as {global event ordinal, rule}.
inline constexpr uintlen_t copydesk_hand_dead_count_v = 3;
inline constexpr uintlen_t
    copydesk_hand_dead_site_v[copydesk_hand_dead_count_v] = {11, 9, 16};
inline constexpr uintlen_t
    copydesk_hand_dead_rule_v[copydesk_hand_dead_count_v] = {
        dse_same_v, dse_overwrite_v, dse_overwrite_v};
// hand-derived (B): the ops those sites belong to (store-site -> op).
inline constexpr uintlen_t copydesk_hand_dead_op_v[copydesk_hand_dead_count_v] =
    {6, 5, 9};

// hand-derived (C): per-STORE-op verdict: none_v = live, else the dse rule.
inline constexpr uintlen_t copydesk_hand_rule_of_op_v[copydesk_op_count_v] = {
    none_v,          //  0 live
    none_v,          //  1 live
    none_v,          //  2 live
    none_v,          //  3 live (trailing store, no later reader)
    none_v,          //  4 live (read twice, then overwritten)
    dse_overwrite_v, //  5 DEAD
    dse_same_v,      //  6 DEAD (self-copy)
    none_v,          //  7 live
    none_v,          //  8 live
    dse_overwrite_v, //  9 DEAD
    none_v,          // 10 live
    none_v};         // 11 print (no store)

// hand-derived (D)/(E): final register values and the printed pair.
inline constexpr long long copydesk_hand_final_v[copydesk_reg_count_v] = {
    40, 40, 13, 6, 38};
inline constexpr long long copydesk_hand_print_v[2] = {40, 38};

// ------------------------- the event builder -------------------------------
// walks the sheet exactly like the audit models it: each op first emits its
// READS (loads), then its WRITE (store). Copies load their source and store
// the source's CURRENT value id -- that is what makes the self-copy a
// same-value store. Stores of computed values use the op index as the value
// id (SSA-style: the id IS the value).
struct copydesk_events_t final {
  std::vector<std::vector<dse_event_t>> rows{};
  std::vector<uintlen_t>
      store_site_of_op{}; // global ordinal, none_v = no store
};
inline copydesk_events_t copydesk_build_events() {
  copydesk_events_t ev;
  ev.store_site_of_op.assign(copydesk_op_count_v, none_v);
  std::vector<dse_event_t> row;
  row.reserve(32);
  std::vector<uintlen_t> vid_of_reg(copydesk_reg_count_v, none_v);
  for (uintlen_t i = 0; i < copydesk_op_count_v; ++i) {
    const copydesk_op_t &op = copydesk_sheet_v[i];
    switch (op.kind) {
    case cd_add_e:
    case cd_sub_e:
    case cd_mul_e:
    case cd_copy_e:
      row.push_back(dse_event_t{dse_load_v, 0, op.src, none_v});
      break;
    case cd_print_e: // the final read of exactly two registers
      row.push_back(dse_event_t{dse_load_v, 0, 0, none_v});
      row.push_back(dse_event_t{dse_load_v, 0, 4, none_v});
      break;
    default:
      break; // cd_set_e reads nothing
    }
    uintlen_t vid = none_v;
    if (op.kind == cd_set_e || op.kind == cd_add_e || op.kind == cd_sub_e ||
        op.kind == cd_mul_e)
      vid = i; // a fresh computed value
    else if (op.kind == cd_copy_e)
      vid = vid_of_reg[op.src]; // the copied value id (may be none_v)
    if (vid != none_v) {
      ev.store_site_of_op[i] = uintlen_t(row.size());
      row.push_back(dse_event_t{dse_store_v, 0, op.dst, vid});
      vid_of_reg[op.dst] = vid;
    }
  }
  ev.rows.push_back(std::move(row)); // one block: the whole straight-line sheet
  return ev;
}

// --------------------------- the replay engine ------------------------------
struct copydesk_replay_t final {
  long long regs[copydesk_reg_count_v]{};
  long long printed[2]{};
  uintlen_t prints{};
};
// runs the sheet; drop[i] == true removes op i (the pruned sheet).
inline copydesk_replay_t
copydesk_replay(const bool (&drop)[copydesk_op_count_v]) {
  copydesk_replay_t r{};
  for (uintlen_t i = 0; i < copydesk_op_count_v; ++i) {
    if (drop[i])
      continue;
    const copydesk_op_t &op = copydesk_sheet_v[i];
    switch (op.kind) {
    case cd_set_e:
      r.regs[op.dst] = op.cst;
      break;
    case cd_add_e:
      r.regs[op.dst] = r.regs[op.src] + op.cst;
      break;
    case cd_sub_e:
      r.regs[op.dst] = r.regs[op.src] - op.cst;
      break;
    case cd_mul_e:
      r.regs[op.dst] = r.regs[op.src] * op.cst;
      break;
    case cd_copy_e:
      r.regs[op.dst] = r.regs[op.src];
      break;
    case cd_print_e:
      r.printed[0] = r.regs[0];
      r.printed[1] = r.regs[4];
      ++r.prints;
      break;
    }
  }
  return r;
}

// ----------------------------- checks --------------------------------------
inline void copydesk_check(int &fails, uintlen_t &total, const char *what,
                           bool ok) {
  ++total;
  std::cout << "  [" << (ok ? "PASS" : "FAIL") << "] " << what << '\n';
  if (!ok)
    ++fails;
}

// ------------------------- the TUI face (terminal art) ---------------------
// 14 frames, cycling: 0 = the job sheet as it arrives; 1..12 = the sweep
// walks op 0..op 11 (current op highlighted, each write's last read marked,
// dead writes struck through the moment the sweep discovers them);
// 13 = the pruned sheet + PASS badge. Every frame is EXACTLY 24 lines of
// EXACTLY 80 visible columns (ANSI escapes excluded from the count). Pure
// function of the frame index: no I/O, fixed data only.

inline constexpr uintlen_t copydesk_frame_count_v = 14;

inline const char *const copydesk_code_v[copydesk_op_count_v] = {
    "r0 = 10",     "r1 = 32",     "r2 = r0 + 3",           "r1 = r1 + 8",
    "r3 = r2 + 7", "r4 = r3 * 2", "r2 = r2   (self-copy)", "r4 = r3 + 18",
    "r3 = r0 - 4", "r0 = 99",     "r0 = r3 + 34",          "print r0, r4"};
inline const char *const copydesk_action_v[copydesk_op_count_v] = {
    "writes r0 <- 10",     "writes r1 <- 32",     "reads r0, writes r2",
    "reads r1, writes r1", "reads r2, writes r3", "reads r3, writes r4",
    "reads r2, writes r2", "reads r3, writes r4", "reads r0, writes r3",
    "writes r0 <- 99",     "reads r3, writes r0", "reads r0 and r4 (print)"};
// final per-op verdict text (the frame-13 column):
inline const char *const copydesk_verdict_v[copydesk_op_count_v] = {
    "live: last read @op8",
    "live: last read @op3",
    "live: read @op4, @op6",
    "live: final r1 value (no later reader)",
    "live: read @op5, @op7 then overwritten",
    "DEAD: overwritten @op7 unread (overwrite)",
    "DEAD: same-value self-copy (same)",
    "live: read @op11 (the print)",
    "live: read @op10",
    "DEAD: overwritten @op10 unread (overwrite)",
    "live: read @op11 (the print)",
    "the final read of 2 registers"};
// the walk frame (1..12) at which each dead write is DISCOVERED (its killer
// runs); none_v = live op.
inline constexpr uintlen_t copydesk_discovered_at_v[copydesk_op_count_v] = {
    none_v, none_v, none_v, none_v, none_v, 8,
    7,      none_v, none_v, 11,     none_v, none_v};
// the op that LAST READS each store (none_v = no later reader).
inline constexpr uintlen_t copydesk_last_read_v[copydesk_op_count_v] = {
    8, 3, 6, none_v, 7, none_v, none_v, 11, 10, none_v, 11, none_v};

inline const char *const copydesk_note_a_v[copydesk_frame_count_v] = {
    "the job sheet arrives: 12 lines of register code; every write costs ink.",
    "op0 writes r0 <- 10. the pass starts its window table.",
    "op1 writes r1 <- 32.",
    "op2 reads r0 (op0's ink observed), writes r2 <- 13.",
    "op3 reads r1, then overwrites r1 <- 40: op1's ink WAS read -> kept.",
    "op4 reads r2, writes r3 <- 20.",
    "op5 reads r3, writes r4 <- 40. nobody has read it yet...",
    "op6 reads r2 and stores r2 <- v2 again: SAME value id -> this store",
    "op7 reads r3 (2nd read of op4's ink), writes r4 <- 38 over op5's",
    "op8 reads r0 (2nd read of op0's ink), overwrites r3 <- 6: op4's ink",
    "op9 writes r0 <- 99. unread so far -- one more r0 write decides it.",
    "op10 reads r3, writes r0 <- 40 over the unread op9 -> op9 is DEAD",
    "op11 prints r0, r4: the final read of exactly 2 registers.",
    "the verdict: 3 dead writes (op5, op6, op9), 8 live; the pruned sheet",
};
inline const char *const copydesk_note_b_v[copydesk_frame_count_v] = {
    "the dead-store pass sweeps once, tracking each register's last write.",
    "the table remembers (site, value id, read?) per register.",
    "op1's ink waits for its reader.",
    "the window discipline: reads set the read flag on the remembered store.",
    "read-then-overwrite is the live pattern.",
    "op4's ink is now the remembered live write of r3.",
    "if the next r4 write comes first, this ink was wasted.",
    "is DEAD itself (rule same) -- the remembered op2 ink stands.",
    "unread store -> op5's ink was wasted (rule overwrite).",
    "was read TWICE before the overwrite -> it survives.",
    "op0's ink also survives: it was read @op2 and @op8.",
    "(rule overwrite); r0 <- v10 is now the live writer.",
    "both final writes were read -> the pass cannot prune them.",
    "prints the same pair, 40 38 -- verified against the hand derivation.",
};
// register snapshots after each walk step (frame f = after op f-1):
inline const char *const copydesk_regs_v[copydesk_frame_count_v] = {
    "r0=--   r1=--   r2=--   r3=--   r4=--",
    "r0=10   r1=--   r2=--   r3=--   r4=--",
    "r0=10   r1=32   r2=--   r3=--   r4=--",
    "r0=10   r1=32   r2=13   r3=--   r4=--",
    "r0=10   r1=40   r2=13   r3=--   r4=--",
    "r0=10   r1=40   r2=13   r3=20   r4=--",
    "r0=10   r1=40   r2=13   r3=20   r4=40",
    "r0=10   r1=40   r2=13   r3=20   r4=40",
    "r0=10   r1=40   r2=13   r3=20   r4=38",
    "r0=10   r1=40   r2=13   r3=6    r4=38",
    "r0=99   r1=40   r2=13   r3=6    r4=38",
    "r0=40   r1=40   r2=13   r3=6    r4=38",
    "r0=40   r1=40   r2=13   r3=6    r4=38   print: 40, 38",
    "r0=40   r1=40   r2=13   r3=6    r4=38   print: 40, 38  (pruned: same)"};

// a tiny line builder: tracks VISIBLE width (ANSI escapes excluded) and
// pads each line to exactly 80 visible columns before the '\n'.
struct copydesk_line_t final {
  std::string buf{};
  uintlen_t vis{0};
  void plain(std::string_view t) {
    buf.append(t);
    vis += uintlen_t(t.size());
  }
  void color(std::string_view code, std::string_view t) {
    buf.append(code);
    buf.append(t);
    buf.append("\x1b[0m");
    vis += uintlen_t(t.size());
  }
  void finish(std::string &out) {
    const uintlen_t pad = vis < uintlen_t(80) ? uintlen_t(80) - vis : 0;
    buf.append(pad, ' ');
    buf.push_back('\n');
    out.append(buf);
    buf.clear();
    vis = 0;
  }
};

inline std::string copydesk_op_label(uintlen_t op) {
  // right-aligned 2-char op number: " op 0  " / " op 11 " (both 7 chars)
  return " op " + (op < 10 ? std::string(" ") : std::string()) +
         std::to_string(op) + "  ";
}

inline void copydesk_op_row(copydesk_line_t &ln, uintlen_t op, uintlen_t f) {
  // marker column: the current walk op gets '=>'
  if (f >= 1 && f <= 12 && op == f - 1) {
    ln.color("\x1b[93m", "=>");
    ln.color("\x1b[93m", copydesk_op_label(op));
    ln.color("\x1b[93m", copydesk_code_v[op]);
    ln.plain(" | ");
    ln.color("\x1b[93m", copydesk_action_v[op]);
    return;
  }
  const uintlen_t cur = (f >= 1 && f <= 12)
                            ? f - 1
                            : (f == 13 ? copydesk_op_count_v /* all processed */
                                       : none_v);
  if (f == 0 || cur == none_v || op > cur) {
    // unprocessed (or frame 0): dim
    ln.plain("   ");
    ln.color("\x1b[90m", copydesk_op_label(op));
    ln.color("\x1b[90m", copydesk_code_v[op]);
    ln.plain(" | ");
    ln.color("\x1b[90m", f == 0 ? "--" : "...");
    return;
  }
  // processed op (op < cur, or the verdict frame)
  const uintlen_t rule = copydesk_hand_rule_of_op_v[op];
  const bool dead = rule != none_v;
  const bool discovered = dead && (f >= copydesk_discovered_at_v[op]);
  if (dead && discovered) {
    ln.plain("   ");
    ln.color("\x1b[90m", copydesk_op_label(op));
    ln.color("\x1b[9m\x1b[90m", std::string("~~") + copydesk_code_v[op] + "~~");
    ln.plain(" | ");
    ln.color("\x1b[31m", f == 13 ? copydesk_verdict_v[op]
                                 : (f == copydesk_discovered_at_v[op]
                                        ? "DEAD (just discovered)"
                                        : (rule == dse_same_v
                                               ? "DEAD: same-value self-copy"
                                               : "DEAD: overwritten unread")));
    return;
  }
  if (dead) { // dead but the sweep has not reached the killer yet
    ln.plain("   ");
    ln.color("\x1b[0m", copydesk_op_label(op));
    ln.color("\x1b[0m", copydesk_code_v[op]);
    ln.plain(" | ");
    ln.color("\x1b[90m", "inked, no read yet");
    return;
  }
  // live op: mark the last read once the sweep has passed it
  const uintlen_t lr = copydesk_last_read_v[op];
  const bool store_op = op != 11;
  ln.plain("   ");
  ln.color("\x1b[0m", copydesk_op_label(op));
  ln.color("\x1b[0m", copydesk_code_v[op]);
  ln.plain(" | ");
  if (op == 11) {
    ln.color("\x1b[36m", "final read: r0, r4");
  } else if (f == 13) {
    ln.color("\x1b[32m", copydesk_verdict_v[op]);
  } else if (store_op && lr != none_v && lr <= cur) {
    ln.color("\x1b[32m", "live: last read @op" + std::to_string(lr));
  } else {
    ln.color("\x1b[90m", "inked");
  }
}

inline void tui_copydesk_frame(uintlen_t frame, std::string &out) {
  const uintlen_t f = frame % copydesk_frame_count_v;
  copydesk_line_t ln;

  // lines 1-2: title block
  ln.color("\x1b[1;96m",
           "  COPYDESK -- dead-store audit of the print-shop job sheet");
  ln.finish(out);
  ln.color(
      "\x1b[36m",
      "  straight-line register code over r0..r4 -- wasted ink = a write no");
  ln.finish(out);

  // line 3: blank
  ln.finish(out);

  // line 4: column header
  ln.color("\x1b[90m", "     op   code                     | sweep state");
  ln.finish(out);

  // lines 5-16: the 12 op rows
  for (uintlen_t op = 0; op < copydesk_op_count_v; ++op) {
    copydesk_op_row(ln, op, f);
    ln.finish(out);
  }

  // line 17: separator
  ln.color("\x1b[90m", "  -------------------------------------------------");
  ln.finish(out);

  // line 18: the register snapshot
  ln.color("\x1b[36m", copydesk_regs_v[f]);
  ln.finish(out);

  // lines 19-20: the walk narration / verdict
  ln.plain(copydesk_note_a_v[f]);
  ln.finish(out);
  ln.plain(copydesk_note_b_v[f]);
  ln.finish(out);

  // line 21: blank
  ln.finish(out);

  // lines 22-23: badge / info
  if (f == 13) {
    ln.color(
        "\x1b[92m",
        "[PASS] kernel verdict == hand derivation write-for-write (3 dead");
    ln.finish(out);
    ln.color("\x1b[92m",
             "writes); pruned replay prints the identical pair -- no waste.");
    ln.finish(out);
  } else {
    ln.plain(f == 0 ? "the sweep is about to start at op0."
                    : "sweeping op " + std::to_string(f - 1) + " of 11.");
    ln.finish(out);
    ln.finish(out);
  }

  // line 24: footer
  ln.color("\x1b[90m", "frame " + std::to_string(f) +
                           "/14 -- copydesk -- mjz::graph_ns::opt_ns");
  ln.color("\x1b[90m", " opt/dse.hpp");
  ln.finish(out);
}

// ------------------------------ the run -------------------------------------
inline int run_copydesk() {
  int fails = 0;
  uintlen_t total = 0;
  std::cout
      << "=== copydesk: dead-store audit of the print-shop job sheet ===\n";

  // build the event stream; pin its shape first.
  const copydesk_events_t ev = copydesk_build_events();
  uintlen_t loads = 0, stores = 0;
  for (const auto &row : ev.rows)
    for (const auto &e : row) {
      if (e.kind == dse_load_v)
        ++loads;
      else if (e.kind == dse_store_v)
        ++stores;
    }
  copydesk_check(fails, total,
                 "event stream: 1 row / 21 events in program order",
                 ev.rows.size() == 1 && loads + stores == 21);
  copydesk_check(fails, total, "event stream: 11 store events / 10 load events",
                 stores == 11 && loads == 10);

  // the kernel under test: opt/dse.hpp calculate_dead_stores.
  const std::vector<dse_dead_t> dead = calculate_dead_stores(ev.rows);

  // (B): count, exact sequence in discovery order.
  copydesk_check(fails, total, "kernel reports 3 dead writes (of 11 stores)",
                 dead.size() == copydesk_hand_dead_count_v);
  bool seq_ok = dead.size() == copydesk_hand_dead_count_v;
  for (uintlen_t i = 0; seq_ok && i < copydesk_hand_dead_count_v; ++i)
    seq_ok = dead[i].site == copydesk_hand_dead_site_v[i] &&
             dead[i].rule == copydesk_hand_dead_rule_v[i];
  copydesk_check(fails, total,
                 "dead sequence (discovery order) == {11 same, 9 overwrite, "
                 "16 overwrite}",
                 seq_ok);

  // (C): write-for-write verdicts, per store op.
  for (uintlen_t op = 0; op < copydesk_op_count_v; ++op) {
    if (copydesk_sheet_v[op].kind == cd_print_e)
      continue; // no store, no verdict
    const uintlen_t site = ev.store_site_of_op[op];
    uintlen_t got_rule = none_v;
    for (const auto &d : dead)
      if (d.site == site)
        got_rule = d.rule;
    const bool ok = got_rule == copydesk_hand_rule_of_op_v[op];
    const std::string what =
        std::string("op") + std::to_string(op) + " (" + copydesk_code_v[op] +
        ") " +
        (copydesk_hand_rule_of_op_v[op] == none_v
             ? std::string("is LIVE")
             : (copydesk_hand_rule_of_op_v[op] == dse_same_v
                    ? std::string("is DEAD by same")
                    : std::string("is DEAD by overwrite")));
    copydesk_check(fails, total, what.c_str(), ok);
  }
  copydesk_check(
      fails, total,
      "dead writes map back to ops {6, 5, 9} (self-copy, r4=40, r0=99)",
      dead.size() == 3 && ev.store_site_of_op[6] == dead[0].site &&
          ev.store_site_of_op[5] == dead[1].site &&
          ev.store_site_of_op[9] == dead[2].site);
  copydesk_check(fails, total,
                 "the read-twice-then-overwritten write (op4) survives",
                 copydesk_hand_rule_of_op_v[4] == none_v);

  // (D): full replay.
  const bool no_drop[copydesk_op_count_v] = {};
  const copydesk_replay_t full = copydesk_replay(no_drop);
  bool regs_ok = true;
  for (uintlen_t r = 0; r < copydesk_reg_count_v; ++r)
    regs_ok = regs_ok && full.regs[r] == copydesk_hand_final_v[r];
  copydesk_check(fails, total,
                 "full replay: final registers == (40, 40, 13, 6, 38)",
                 regs_ok && full.prints == 1);
  copydesk_check(fails, total, "full replay: the print says 40, 38",
                 full.printed[0] == copydesk_hand_print_v[0] &&
                     full.printed[1] == copydesk_hand_print_v[1]);

  // (E): pruned replay -- drop exactly the KERNEL's dead writes.
  bool drop[copydesk_op_count_v] = {};
  for (const auto &d : dead)
    for (uintlen_t op = 0; op < copydesk_op_count_v; ++op)
      if (ev.store_site_of_op[op] == d.site)
        drop[op] = true;
  const copydesk_replay_t pruned = copydesk_replay(drop);
  bool pruned_ok = pruned.prints == 1;
  for (uintlen_t r = 0; r < copydesk_reg_count_v; ++r)
    pruned_ok = pruned_ok && pruned.regs[r] == full.regs[r];
  copydesk_check(
      fails, total,
      "pruned replay (kernel's dead writes dropped): IDENTICAL final "
      "registers",
      pruned_ok);
  copydesk_check(fails, total, "pruned replay prints the same pair (40, 38)",
                 pruned.printed[0] == full.printed[0] &&
                     pruned.printed[1] == full.printed[1]);

  // (F): the window-break soundness pair.
  const std::vector<std::vector<dse_event_t>> one_row = {
      {dse_event_t{dse_store_v, 0, 0, 1}, dse_event_t{dse_store_v, 0, 0, 2}}};
  const auto dead_one_row = calculate_dead_stores(one_row);
  copydesk_check(
      fails, total,
      "control: two stores in ONE row -> first dies ({0, overwrite})",
      dead_one_row.size() == 1 && dead_one_row[0].site == 0 &&
          dead_one_row[0].rule == dse_overwrite_v);
  const std::vector<std::vector<dse_event_t>> two_rows = {
      {dse_event_t{dse_store_v, 0, 0, 1}}, {dse_event_t{dse_store_v, 0, 0, 2}}};
  const auto dead_two_rows = calculate_dead_stores(two_rows);
  copydesk_check(fails, total,
                 "window break: the SAME stores split into 2 rows -> dead = [] "
                 "(the kernel stays sound across a block boundary)",
                 dead_two_rows.empty());

  std::cout << "=== copydesk: " << total << " facts, " << fails
            << " failed; audit " << (fails ? "FAILED" : "verified") << " ===\n";
  return fails;
}

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_copydesk(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_copydesk();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_COPYDESK_FILE_
