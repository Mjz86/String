# UX usage — lostproperty: honest first-time-user report

**Who**: competent C++20 dev, using `mjz::graph_ns` for the FIRST time.
**Task**: the airport lost-property desk — tags get copied through chains
(tag B is a copy of tag A), some items were handed back to owners (the
seeds, the live roots). Which current tags are still reachable from a
handed-back item's history (the ESCAPED set — still in the system) vs
orphaned? Table must contain a copy CYCLE (both directions), a dead-end
orphan chain, and an untouched seed. Hand-derive FIRST with my own
transitive walk over my own pair table, pin everything.
**Deliverable**: `../usage_lostproperty.hpp`, entry
`run_lostproperty()` (returns failure count; 0 = all pins verified).

**Build**: g++ (Debian 14.2.0-19) 14.2, `-std=c++2a -O1 -Wall -Wextra
-I …/mjz_lib`, TU = `#include
"graph/test/graph_users/usage_lostproperty.hpp"` + trivial main.
**Zero warnings** (build log: 0 lines). Compile ~2.8 s. Runs, exit 0,
**19/19 facts [PASS]**, byte-identical output across two runs.

## The pinned facts (all PASS on the gate run)

| id | fact | status |
|---|---|---|
| L0 | closure is a 10-slot 0/1 mask (n_vars slots, values 0/1) | PASS |
| L1 | mask hygiene: every slot exactly 0 or 1 | PASS |
| L2 | my own transitive walk over the pair table == hand derivation {0,1,2,3,4,5,6} (oracle sanity) | PASS |
| L3 | library closure == my own walk (mask equality — the whole answer in one pin) | PASS |
| L4 | ESCAPED set == {0,1,2,3,4,5,6}: 7 of 10 tags | PASS |
| L5 | \|escaped\| == 7 | PASS |
| L6 | the chain: scarf lineage 0 -> 1 -> 2 fully escaped | PASS |
| L7 | the cycle: claim tags X=5 and Y=6 BOTH escaped (pairs 5->6 AND 6->5 present; the closure terminates) | PASS |
| L8 | untouched seed stays a member: tag 4 (TEDDY, no copy pair touches it) is escaped | PASS |
| L9 | directionality: OLD tag 9 (ancestor of seed 0, pair 9->0) NOT escaped — edges run src->dst only | PASS |
| L10 | the dead-end chain: walkie tags 7 -> 8 connected but orphaned — not escaped | PASS |
| L11 | ORPHANED == the complement == {7,8,9} | PASS |
| D1 | empty seed row -> empty closure (all 10 orphaned) | PASS |
| D2 | junk seed 9999 (>= n_vars) skipped: closure of {0,9999} == closure of {0} == {0,1,2} | PASS |
| D3 | junk pair endpoints dropped: mini table with junk pairs (0,99),(99,1) -> closure {0,3}, no leak | PASS |
| S1 | audit: escaped tag sealed + orphaned tag read aloud -> NO escape fires | PASS |
| S2 | audit: escaped tag 5 read aloud at flag 0 -> fires | PASS |
| S3 | audit (fail closed): event row with NO flag row counts all-unsafe -> fires | PASS |
| S4 | audit: every escaped tag SEALED + junk tag 999 read aloud -> invisible -> NO escape | PASS |

(S1–S4 are the bonus face `scan_position_escapes`, the desk's audit log:
"has any escaped tag been observed at an unsafe position?")

## What I tried first, and how I found the faces

1. **QUICKSTART.md first** (as instructed). 40 lines; the preamble, the
   one-namespace-deeper warning for `opt_ns`, the honest-warnings list.
2. **Grepped ALGO.md** for `### opt/escape.hpp`: the catalog entry —
   `calculate_copy_closure<version_v>(copy_src, copy_dst, seeds, n_vars)`
   at line 65, "the named-edge face builds the copy graph … the lib's
   own BFS collects the closure in O(V+C)", junk endpoints/seeds
   skipped, "a seed untouched by any copy stays a member". Plus
   `scan_position_escapes` — fail-closed, missing row = all-unsafe.
3. **Read `graph/opt/escape.hpp` itself** (131 lines). The banner is the
   real manual: the closure is "the seeds plus every var reachable from
   them through copy edges — the same set a graph BFS from the seeds
   would collect". That sentence IS my oracle's spec.
4. **Read the machinery underneath** (`search.hpp`'s
   `calculate_breadth_first_levels_no_parent`, `csr.hpp`'s
   `graph_from_sparse_id_edges_t`) because I did not want to trust the
   direction of the edges — this is where I confirmed edges run
   src -> dst only (ancestors never join the closure) and where I found
   worry #5 below.
5. **Read `usage_mailroute.hpp` + its report** as the worked sibling
   example and copied the file shape (banner, pin lambda, using-lift).
6. **Wrote /tmp probes** (the registry, the pairs, my own BFS oracle)
   — probe 1 failed on the `opt_ns` lift (exact error below), probe 1
   fixed + probe 2 (degenerates + the four audit scans) matched my hand
   derivations exactly, first try after that. Then the deliverable
   compiled clean on the first attempt.

## Time-to-first-compiling-line

~5 minutes of pure reading (QUICKSTART 1 min, ALGO.md section 2 min,
escape.hpp 1 min, search.hpp/csr.hpp confirmation 1 min, mailroute
shape 1 min) before typing; the first probe compile FAILED on the
`opt_ns` lift; the first compiling-and-correct line landed at
**~6 minutes** from opening QUICKSTART.md (it printed the exact
closure I had derived by hand). Total session to a passing gate +
this report: **~10 min wall**. Reading dominated; compile-error
cycles: one (the documented opt_ns one).

## Smooth parts

- `calculate_copy_closure(src, dst, seeds, n_vars)` is the friendliest
  kernel face I have seen in this library: four plain arguments, plain
  `std::vector`s, NO user callbacks, NO concepts to satisfy, template
  deduction works with no `<>` — the quickstart's scary noexcept wall
  never fired for this family.
- **Junk tolerance is real and pinned**: junk seeds skipped (D2), junk
  endpoints dropped (D3), empty seeds early-out (D1) — all three
  degenerates matched my hand derivation on the first run.
- **Cycles just work**: the 5↔6 double-direction pair needed zero
  special handling — the closure terminated and both members are in.
  A visited set really is the whole difference between a closure and
  an infinite loop.
- **The mask return shape is pin-friendly**: `escaped == hand_vector`
  is one `std::vector<char>` equality — the entire answer is one
  comparable object (L3/L4), which my own BFS oracle also produces.
- **Determinism**: byte-identical output across runs; library closure
  == my walk, every time.

## Confusing parts (chronological, with exact errors)

1. **The QUICKSTART preamble does not reach this family** (the
   documented `opt_ns` lift — I ran the probe anyway to keep the
   honest error on record). Compiling with only
   `using namespace mjz; using namespace mjz::graph_ns;`:
   ```
   error: 'calculate_copy_closure' was not declared in this scope; did
   you mean 'mjz::graph_ns::opt_ns::calculate_copy_closure'?
   ```
   (g++'s "did you mean" saves you — a lucky break; the quickstart DOES
   warn about the one-deeper namespace, but the preamble code block
   reads like "the whole preamble" and my eyes skipped the prose.)
   Fix: one `using namespace mjz::graph_ns::opt_ns;`.
2. **The return shape is a 0/1 MASK, not a set.** The banner says
   "the closure", ALGO.md says "level != 0 IS the closure", but
   neither spells "returns `std::vector<char>` of n_vars entries,
   1 = member". I expected a container of ids and had to read the
   signature (6 lines) to learn the mask face. Not wrong — just
   undocumented in words.
3. **The closure is DIRECTIONAL — the opposite of alias intuition.**
   Edges run src -> dst only: my tag 9 (the scarf's OLD tag, pair
   9->0 whose copy is the live seed 0) is NOT in the closure. For
   "which descendants of live roots still float" that is exactly
   right; for a true alias analysis ("B aliases live A => A is live
   too") it would be wrong. The banner's "reachable from them" is
   technically accurate, but a first-timer must decide which direction
   their problem needs before trusting the answer. I pinned it (L9)
   so the contract is on record.
4. **Parallel-row trust: `copy_dst` is indexed without a
   row-length check.** ALGO.md admits it ("copy_dst still indexed
   without a row-length check"). Pass a shorter `copy_dst` and you
   get silent out-of-bounds reads on a `std::vector::operator[]` —
   no concept, no assert, no junk-skip. My own oracle guards
   (`i < copy_dst.size()`); the library does not. My tables are
   matched by construction, but this is the one place I could have
   handed the kernel UB by a typo and never found out.
5. **Junk endpoints still mint graph NODES.** In
   `graph_from_sparse_id_edges_t`'s ctor, `from`/`to` are pushed into
   `sorted_var_of_index` BEFORE the keep filter — the edges are
   dropped, but junk ids (my 99s in D3) still get nodes in the
   internal CSR. Harmless for the result (junk nodes have no kept
   in-edges, never join the closure), but the final
   `ali[copy_graph.get_var_of(b)] = 1` only stays in bounds because
   junk nodes are never visited — an invariant I had to verify by
   reading three library files, not something the banner or ALGO.md's
   "junk dropped at the keep face" tells you (the VARS survive even
   though the EDGES do not).
6. **Minor**: `scan_position_escapes` carries no `version_v`
   (ALGO.md itself files it "partial — version_v only"), while its
   sibling has the defaulted template param — a small family
   inconsistency, cosmetic, never bit me. And the usual printf dance:
   `uintlen_t` is `uint64_t` here, so `-Wformat` demands `%llu` +
   cast (the mailroute report warned me; they were right, zero
   warnings on the first gate attempt because of it).

## Honest verdict — would I use this library again?

Yes. This is the easiest on-ramp I have seen in this library so far:
one 4-argument plain-data call answered a genuine reachability
question, handled my copy cycle, my dead-end orphan chain, my
untouched seed, and every junk case exactly as the banner promised,
and matched my own independent BFS on the first correct compile.
All 19 pinned facts passed with zero warnings, and the byte-identical
reruns plus the mask-equality pin against my own oracle is the
strongest confidence signal a black-box user can get.

The costs are again documentation, not capability: the `opt_ns` lift
(the one real compile failure, though pre-warned), the undocumented
mask return shape, and — the one I actually had to chase through
three headers — the directional closure semantics and the internal
node-space story behind "junk dropped". Budget one careful read of the
131-line header (plus the ALGO.md section) before the first line of
user code; having done that, I would reach for this family again
without hesitation for any "what is reachable from the live roots"
question. The unchecked `copy_dst` row-length is the only thing I
would genuinely want fixed before sharing this kernel with a team.

Score: **algorithms 9/10, API surface 8/10, docs/onboarding 5/10.**
