# AGENT-B TUI-COMPETITION REPORT -- the graph lib, 4 projects

repo: `/home/z/my-project/String` -- folder:
`mjz_lib/graph/test/graph_users/tui_comp/agent_b/`

state on handoff: the predecessor died mid-work. `agent_b_common.hpp` +
`usage_bfdom.hpp` were near-done; `usage_phiforge.hpp` was mid-debug with a
scratch twin (`pf_inst_tmp.hpp`, instrumented per-class fuzz counters). what
this round did: verified bfdom green as inherited, finished phiforge (one
oracle bug in its self-fuzz, details below, scratch removed), and built the
two remaining projects (`usage_vncost.hpp`, `usage_livepulse.hpp`) plus the
aggregator (`agent_b_all.hpp`).

verification (all drivers in /tmp, `g++ -std=c++2a -O1 -Wall -Wextra -Wshadow`,
NO -I flags -- the true-relative includes carry every TU):

```
/tmp/agent_b_all  ->  bfdom: 30 facts, 0 failed     self-fuzz: 2505 checks, 0 fails
                      phiforge: 35 facts, 0 failed  self-fuzz: 13685 checks, 0 fails
                      vncost: 31 facts, 0 failed    self-fuzz: 3123 checks, 0 fails
                      livepulse: 29 facts, 0 failed self-fuzz: 2669 checks, 0 fails
                      agent_b: 4 projects, all green
```

totals: **125 pinned facts, 0 failed; 21,982 fuzz checks, 0 fails.**

required-family coverage: bfdom = search_breadth_first + search_depth_first +
dom_dominators + dom_forest (+ csr). phiforge = idf_frontiers + idf_iterated +
ssa_phi_placement + ssa_events + ssa_rename + ssa_live (+ csr + dom). vncost =
opt/vn + opt/cse. livepulse = opt/mark + opt/census + opt/alias (+ csr +
search_depth_first + dom). non-graph bonus: byte_str formatting
(`../../../../../byte_str/formatting/format.hpp` + range_formatters) is ridden
by ALL FOUR projects (bfdom already carried it, so the rule is satisfied at
project 1 and then some).

---

## 1. bfdom -- the brainfuck frontend -> CFG -> dominance -> trace (verified)

PITCH. A 15-character brainfuck program (`++[>++[>+<-]<-]`) is lowered by a
loop-header stack into a 7-block CFG, and the whole graph family is walked
over it in one file: BFS layers and a 6-arc tree, DFS intervals with the two
`]` arcs classified as the only back edges, Lengauer-Tarjan idoms
hand-pinned as [0,0,1,2,3,3,1], post-dominators from the halt, the dominator
forest, and a 19-entry execution trace that ends with cell2 = 4 -- exactly
the hand math (2 passes x 2 bumps). A char-level interpreter runs the same
source and must agree with the block-level one byte-for-byte, and the token
census rows are byte_str-formatted spans. The fuzz mints 150 random programs
and answers each against three brute oracles: iterative dominators, BFS
levels, and interpreter agreement.

exact faces: `make_basic_forest`, `make_inv`, `is_graph`, `get_row_of`,
`get_edge_from/to`, `edge_range`, `range`,
`calculate_dominators_from_entry`, `calculate_post_dominators_from_exit`,
`make_dominator_forest_given_dominators`,
`calculate_breadth_first_levels_and_parent`,
`calculate_depth_first_intervals`, `for_each_unreachable_block`; byte_str
`format`/`_fmt` literals + range formatters.

facts: 30, 0 failed. fuzz: 2505 checks, 0 fails (150 programs).

frictions: none new -- the project was verified green exactly as the
predecessor left it (clean build with -Wall -Wextra -Wshadow, all 30 facts +
fuzz green on first run).

---

## 2. phiforge -- the SSA phi-placement studio (finished from mid-debug)

PITCH. A 16-line mini-IR (6 blocks, 5 vars, 15 events) runs the full
classical SSA pipeline in front of the reader: dominators, the CHK dominance
frontiers (b3 fronts itself -- the loop header), per-var write/read rows from
ssa_events, phi placement as iterated DF (4 phis, all at b3 -- including
var d, which is never read: placement is liveness-blind and the file says
so), the 12-callback Cytron rename walk with its phi entries and 12 slot
seeds, the uninitialized-read walk reusing the same engine, Briggs
trivial-phi picks, and live-defs over the def-use forest that kills
{d=7, c=c-1, phi c, phi d} together. The pinned program ends on a
hand-computed dead set; the fuzz regenerates 150 random programs and checks
idoms/DF/placement against brute oracles plus the rename walk's reaches
against an independent dominator-chain oracle.

exact faces: `make_basic_forest`, `make_inv_bij`,
`calculate_dominators_from_entry`, `make_dominator_forest_given_dominators`,
`calculate_dominance_frontiers_given_dominators`,
`calculate_write_blocks_of_var`, `calculate_read_blocks_of_var`,
`calculate_read_and_write_blocks_of_var`,
`calculate_read_xor_write_blocks_of_var`, `calculate_blocks_of_phis`,
`calculate_blocks_of_phis_scc_condensed`, `calculate_phis_of_block`,
`calculate_phis_of_block_scc_condensed`, `for_each_phi_block_of_var`,
`calculate_iterated_dominance_frontiers_given_dominance_frontiers`
(the unpack face -- writes(a) + forced {b5} answers {b3,b5}), `rename_ssa`,
`for_each_maybe_uninitialized_read`, `calculate_trivial_phi_picked`,
`calculate_live_defs`, `make_edgeless_view_of`; byte_str formatting.

facts: 35, 0 failed. fuzz: 13685 checks, 0 fails (150 programs).

frictions:
- F1 (the one the predecessor died on): all 35 pinned facts passed while the
  self-fuzz bled 404 fails -- the brute-IDF ORACLE, not the kernel, was
  wrong. the lib seeds the worklist with `enq_work(node, incl=false)`: a
  def block enters the WALK but not the ANSWER unless a frontier edge
  re-hits it (write blocks at {0,4} with DF(1)={3,4}: the answer is
  {0,3,6}, and block 4 itself is correctly absent). ALGO.md's "the answer
  is IDF(D u U) u U" does not spell the seed-exclusion bit, so a
  differential-oracle author has to read the `incl` discipline out of
  idf_iterated.hpp to model it. one walked/hit split in the oracle fixed
  all 404.

---

## 3. vncost -- the value-numbering cost playground (new)

PITCH. One 20-site, 2-loop program, three engines, and a single number the
frames chase: the cost ledger (const=1, phi=2, bin=3) starts at 50 units.
`value_number` finds 9 hits -- const twins, a renamed-operand hit (s4 keys
through ren[v2]=v0), three commuted-order hits, a phi-twin congruence hit,
and the loop-body recompute that was the header's s9 all along -- and the
program drops to 28 units, the loop blocks b1..b4 from 22 to 14 per
iteration. The same program through the RAW cse memo answers only 4 hits,
and the frames pin exactly why (the memo keys raw operand rows; it is blind
to ren and to commutation), then the client half -- rewrite through ren,
drop, re-run -- answers 0 hits: the cse fixpoint. last,
`calculate_fixpoint_rounds` drives a snapshot-disciplined const fold for 3
changed rounds (13, 100, then 16/10000/16, then 19) and the ledger lands at
16 units: 68% gone, hand-derived end to end. the s15 sibling-miss (same key
as the b2 pair that hit, no dominance, no hit) is the soundness story the
scoped table tells by itself.

exact faces: `make_basic_forest`, `make_inv`,
`calculate_dominators_from_entry`, `make_dominator_forest_given_dominators`;
opt: `value_number` (+ `vn_site_t`/`vn_result_t`/`vn_op_t` keys),
`calculate_dominator_scoped_memo_hits` (+ `cse_query_t`/`cse_hit_t`),
`calculate_fixpoint_rounds` (over fix_ns::run_fixpoint); byte_str
formatting.

facts: 31, 0 failed. fuzz: 3123 checks, 0 fails (150 programs: vn
structural invariants vs brute dominators + a recursive memo oracle + the
fold's snapshot discipline).

frictions:
- F1: byte_str's `format()` renders `const char*` operands as POINTER
  VALUES -- the "+" / "*" op glyphs and the " comm" tags printed as
  `0x563c...` addresses until wrapped as `std::string`/string_view; the
  same root prints `std::span<const char>` rows of 0/1 bytes as control
  characters, so every 0/1 mask had to become a hand-built bit-string.
  string-shaped arguments must actually BE string-shaped.
- F2: `value_number` resolves bin/phi operands through the ren map AS IT
  GROWS along the walk -- a key is pinned at visit time, not at function
  exit. my first plan (re-key operands of hit pairs with the FINAL ren map
  as a fuzz invariant) is unsound and produces false mismatches; the sound
  invariant set is structural only (definer kept, tag/op/pred agreement,
  definer block dominates hit block).
- F3: `const_mask`/`const_val` are pure CLIENT tables, and the keyed-bin
  discipline only sees consts the client declared (absent operand -> const
  0). thinning that table silently flips bin keys from value-keyed to
  var-keyed and CHANGES the hit set -- no error, no diagnostic, just a
  different (still self-consistent) answer. the client table IS the keying
  policy.

---

## 4. livepulse -- the observability probe dashboard (new)

PITCH. A 13-site, 11-var, 2-loop program is held FIXED while each frame
changes only the OBSERVABILITY POLICY, and the tool's job is to show the
analysis react: policy ALL keeps all 13 sites live, policy IO (watch the
print) reports 2 live and 11 dead, policy PHI resurrects the feeding chain
and kills the whole inner loop, policy MEM answers 1, policy v6 answers 7.
the dramatic frame is honest: the print reads v10, the census's LAST-def
rule moved v10's def to the store that runs after the print, and the
var-granular mark-sweep never sees the phi that actually feeds it -- the
composed discipline orphans the entire arithmetic, on screen, with the
bit-rows to prove it. on top of the same census: region masks for both
loops (v9 is region-defined; v10 is NOT -- its last def sits outside the
loop it merges inside of), the innermost-first header order [b2, b1], and
an allocation-identity frame where resolve_single_ids carries allocation 7
along the copy chain {v0, v2, v9} while arithmetic and a mixed phi fail
closed. the graph families build the loop facts from scratch: DFS back
edges b4->b2 / b5->b1, dominator-checked membership.

exact faces: `make_basic_forest`, `make_inv`,
`calculate_dominators_from_entry`, `make_dominator_forest_given_dominators`,
`calculate_depth_first_intervals`; opt: `calculate_live_sites`,
`calculate_census_tables`, `calculate_defs_in_region_mask`,
`calculate_innermost_first_headers`, `resolve_single_ids` (+ `alias_def_t`);
byte_str formatting.

facts: 29, 0 failed. fuzz: 2669 checks, 0 fails (150 random IRs: mark vs a
plain-stack BFS oracle, census vs the naive rebuild, region masks vs direct
loops, header order vs the spec sort, alias vs its fixpoint rules + a
quiet-state rule check).

frictions:
- F1: mark's var-granular `def_of_var` + census's last-def-wins COMPOSE into
  a position-blind analysis: a redefinition after an observable read makes
  the whole upstream chain read dead, because the read's true feeding def
  (the phi) is not the def the census picked. each contract is documented
  in isolation; the interaction is the surprise -- and it is exactly the
  kind of thing a probe tool should surface rather than paper over (the
  pinned program is built around it).
- F2: the DFS class of the exit arc b1->b6 is FORWARD, not cross -- b6 is a
  DFS-tree descendant of b1 through the b2->b5 path, so the
  ancestor-to-descendant test beats the "already visited" intuition. my
  hand-derived fact pinned cross first and the run corrected me (the tree
  path, not the visit stamp alone, decides the class).
- F3: `resolve_single_ids` propagates `single[src]` to `single[dst]`
  UNCONDITIONALLY -- a copy whose source is still obscure wipes the
  destination, so a seeded allocation id survives only on vars with no
  copy/phi def in the list. seeding the id on a var that also has a copy
  def destroys the id in round 1 instead of spreading it; the seed must sit
  on the allocation site, not on a copy of it.

---

## closing argument

four projects, four different corners of the lib, one discipline: every
number on every frame is either a hand-derived pinned fact (125 of them,
0 failed) or survives a differential fuzz against an independent oracle
(21,982 checks, 0 fails), and every frame is a pure, deterministic,
24x80 CSI-clean function of its frame index. bfdom and phiforge prove the
classic pipeline families (search/dom/idf/ssa) on real programs; vncost and
livepulse prove the opt family the same way -- vn/cse on a cost story with
a 68% ending, mark/census/alias on a dashboard whose analysis REACTS
across frames. the predecessor's death left exactly one land mine (the IDF
seed-exclusion oracle, phiforge F1) and it is now both fixed and written
down; the three frictions that cost this round real time -- byte_str's
pointer-print of char* operands, vn's visit-time key pinning, and the
last-def/mark position blindness -- are each turned into a pinned,
on-screen teaching moment instead of a hidden workaround. agent_b's four
projects are the only entries in this competition where "the tool reacts"
is a literal, fuzz-verified claim.
