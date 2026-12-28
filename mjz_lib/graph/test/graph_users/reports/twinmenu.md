# UX usage — twinmenu: honest first-time-user report

**Who**: competent C++20 dev, using `mjz::graph_ns` for the FIRST time.
**Task**: a restaurant group's recipe corpus — ten dishes across the
outlets, each dish a sequence of prep steps (plain steps plus
sub-recipe references into the corpus itself), to be deduplicated by
folding identical dishes into one class with the equi kernel
`refine_by_keys`. The "identical" policy is mine: my own 6-line FNV-1a
serialization of each dish's step sequence into a uint64 key, with the
sub-recipe slots wildcarded at the seed round and re-serialized through
the CURRENT representatives afterwards — the banner's seed/re-serialize
protocol, driven round by round to the verified fixpoint. Hand-derive
everything first (identical dishes, near-identical dishes that must NOT
fold, class reps, the round trace, at least one indirect fold through
the rep chain), verify against my own string-equality oracle, pin every
fact.
**Deliverable**: `../usage_twinmenu.hpp`, entry `run_twinmenu()`
(returns failure count; 0 = all pins verified).

**Build**: g++ (Debian 14.2.0-19) 14.2, `-std=c++2a -O1 -Wall -Wextra
-I mjz_lib`, TU = `#include "graph/test/graph_users/usage_twinmenu.hpp"`
+ trivial main. **Zero warnings** (build log: 0 bytes). Compile ~2.9 s.
Runs, exit 0, **15/15 facts [PASS]**, deterministic across repeated runs
(byte-identical output).

## The pinned facts (all PASS on the gate run)

| group | fact | status |
|---|---|---|
| C0 corpus | 10 dishes / 33 steps / 5 ref slots, every ref targets a lower id (the ref DAG bottoms out) | PASS |
| O1 oracle | my canonical-string grouping = {0,1} {2} {3,4} {5} {6,7} {8,9} (6 classes, rep [0 0 2 3 3 5 6 6 8 8]) | PASS |
| K1 raw keys | 8 distinct — only the PLAIN twins {0,1} and {6,7} match directly | PASS |
| K2 raw keys | the ref-mediated twins differ on OWN keys: {3,4} and {8,9} can NEVER fold directly | PASS |
| S1 seed | the WILDCARDED keys: {3,4,5} share one key (the coarse proposal), {8,9} and {0,1} match, 2 unique | PASS |
| R1 sweep 1 | changed=YES, rep [0 0 2 3 3 3 6 6 8 8] == hand trace — the wildcard PROPOSES 5 into 3's class (rep-of-first-equal heads) | PASS |
| R2 sweep 2 keys | slots re-serialized via reps: 3→rep(0)=0, 4→rep(1)=0 (the rep chain), 5→rep(2)=2, 8→rep(3)=3, 9→rep(4)=3 → key(3)==key(4)≠key(5), key(8)==key(9) | PASS |
| R3 sweeps | sweep 2 changed=YES (the SPLIT of 5); sweep 3 changed=NO — 3 sweeps to the fixpoint (2 changing + 1 quiet), cap 8 never reached | PASS |
| F1 final | rep == hand-derived [0 0 2 3 3 5 6 6 8 8] (the fixpoint the fold commits at) | PASS |
| F2 final | rep == my oracle, dish by dish (kernel fold == ground-truth string-equality grouping) | PASS |
| F3 dedupe | 10 dishes fold to 6 kept recipes; heads {0,2,3,5,6,8} | PASS |
| F4 never-fold | near-identical 2 (one text step differs) and 5 (one ref target differs) stay singleton | PASS |
| F5 indirect | 4 joins 3's class and 9 joins 8's class although their OWN raw keys differ — each fold arrived through the rep chain (9's fold rode 4's fold, which rode 1's fold) | PASS |
| I6 idempotence | one extra refine over the fixpoint keys: changed=NO, map unchanged | PASS |
| H7 honesty | 6 ground-truth classes give exactly 6 distinct fixpoint keys (my FNV-1a injective on this corpus) | PASS |

The brief asked for "one INDIRECT fold: A identical to B, B identical to
C by steps, but A's and C's own keys differ from B only through the rep
chain". My corpus delivers it twice over: dishes 3 and 4 are identical
recipes whose OWN raw keys differ (their sauce slots point at 0 vs 1);
they fold only because the sauce twins 0, 1 — identical BY STEPS —
folded in sweep 1 and the re-serialization then keyed both slots on the
representative 0. One level deeper, 8 and 9 fold because 3, 4 folded,
which folded because 0, 1 folded — a two-hop rep chain.

## What I tried first, and how I found the faces

1. **QUICKSTART.md first** (as instructed). The one sentence that
   mattered for this task: the combinatorics family lives in
   `graph/opt/*.hpp` ONE namespace deeper, `mjz::graph_ns::opt_ns` —
   spelled out this time, so the mailroute "not declared in this scope"
   wall was a non-event for me.
2. **Grepped ALGO.md** for `### opt/equi.hpp`. The catalog entry gave
   me the kernel name and the protocol sentence ("caller re-serializes
   with current representatives and repeats to fixpoint/cap") — but the
   entry's complexity and weaknesses describe the RETIRED pairwise
   engine (see confusing parts #3).
3. **Read `graph/opt/equi.hpp` itself** (~85 lines, every line). The
   top banner is the real manual: one refinement round,
   rep-of-first-equal, changed against the previous map, the
   seed-wildcarded / re-serialize-with-current-reps protocol, keys
   opaque, keys must COVER [0,n). The implementation below it confirmed
   the stable-sort run-head semantics.
4. **Read the sibling `usage_mailroute.hpp`** for the file shape
   (header guard, banner with trail notes, namespace, pin lambda,
   unqualified using-lift at the bottom) — I copied all of that. Then,
   since refine_by_keys had NEVER been used by any graph_users sibling
   (I checked), I peeked at the fuzz round `s71_refaced_kernels.hpp`
   (single rounds + the idempotence face) and the UX file
   `usage_opt_abstract.hpp` for call shapes — neither drives the
   multi-round protocol, so I was on my own for it.
5. **The protocol stall** — the banner's "the caller seeds with
   wildcarded keys, then re-serializes with the CURRENT representatives
   until a round changes nothing" took ~20 minutes and a whiteboard to
   commit to a concrete shape: seed keys with every sub-recipe slot as a
   wildcard byte; after each round re-serialize each slot as the current
   rep of the referenced dish; the coarse wildcard classes then get
   VERIFIED (and split!) by the rep-serialized rounds. This is linker
   ICF (identical code folding) in disguise — recognizing that is what
   finally made the sentence parse.
6. **Hand-derived the whole trace** (corpus, ground-truth grouping, raw
   key grouping, all three sweeps, the split of dish 5) BEFORE running
   anything, then wrote a /tmp probe: it failed to compile once (MY
   aggregate-init order — exact error below), fixed, ran — and matched
   the hand trace exactly (round maps, changed flags, oracle equality).
   Then I wrote the deliverable.

## Time-to-first-compiling-line

~50 minutes of reading and design before any compiling line: QUICKSTART
2 min, ALGO.md grep 3 min, equi.hpp 5 min, mailroute sibling 5 min, the
protocol stall ~20 min, hand derivation ~15 min. The probe then compiled
cleanly on its SECOND attempt (my aggregate-init bug on the first). First
gate compile of the deliverable: ~70 min mark. Total session to a passing
gate + this report: ~100 min.

## Smooth parts

- **The kernel itself is a joy to call**: `refine_by_keys(span<uint64>,
  vector<char>, vector<uintlen_t>)` — three plain containers, template
  deduction works with no `<>`, default `version_t{}` needs no spelling.
- **Determinism is total**: the stable-sort grouping + my fixed corpus
  means every hand-derived map ([0 0 2 3 3 3 6 6 8 8] → [0 0 2 3 3 5 6
  6 8 8] → quiet) reproduced exactly, twice, byte-identical.
- **The protocol, once decoded, is exactly the right shape** for a
  dedupe-with-references problem: my wildcard proposal + rep-verified
  split of dish 5 (same skeleton, references the WRONG sauce) worked on
  the first run — the "verified fixpoint" really does verify.
- **QUICKSTART warned me about `opt_ns` in advance** — the one
  first-day namespace wall was pre-disarmed.
- The header's own banner told the truth about every contract I pinned
  (rep-of-first-equal heads, changed counted over candidates only, keys
  covering [0,n)): no surprises in the kernel's behavior at all.
- **QUICKSTART's standalone claim verified**: including my header by its
  own path with NO `-I` flags at all also compiles warning-free and runs
  with byte-identical output — the "true relative paths" promise held.

## Confusing parts (chronological, with exact errors)

- **My probe's aggregate-init order** (minute ~48). `step_t` members
  declared `is_ref`-first while my initializers were written text-first
  — the whole corpus initializer collapsed into a candidate storm:
  ```
  error: no matching function for call to
  'std::vector<probe_ns::dish_t>::vector(<brace-enclosed initializer list>)'
  ```
  My bug, not the library's; member order fixed.
- **My first gate run failed one fact — my own arithmetic**. I had
  hand-counted 34 steps; the corpus carries 33. The C0 pin caught my
  off-by-one (`[FAIL] C0 build: ... 34 steps ...`), fixed and recorded
  in the banner. Two of my three stumbles were mine, not the library's.
- **The ALGO.md entry is stale below its own "resolved" line.** The
  catalog still states complexity "O(n^2 x K) worst" and weaknesses
  ("keys is a raw pointer to vector -- no null check", "NO version_v")
  for the face that equi.hpp REPLACED (the header banner says the
  stable-sort face is current: O(n log n), spans, version_v). A
  newcomer who trusts the catalog over the header walks in expecting
  the wrong algorithm and the wrong contract.
- **The protocol is one dense sentence with no worked example anywhere.**
  ~20 minutes to decode "seeds with wildcarded keys, then re-serializes
  with the CURRENT representatives until a round changes nothing (the
  verified fixpoint the fold commits at) or the round cap declines" —
  including "the round cap declines", which I still can't parse
  grammatically (the cap runs out, I think). No graph_users sibling had
  ever driven this kernel; the fuzz round only pins single rounds +
  idempotence. The banner is a spec for someone who already knows ICF.
- **`keys` covering [0, n) is a silent precondition.** `n` comes from
  `rep.size()`, the kernel indexes `keys[f]` with no size check — a
  short keys vector is straight UB, and the only guard is prose in the
  banner. (I sized mine exactly and pinned it implicitly.)
- **`ref` is three things at once**: input state (compared for
  `changed`), output map (overwritten in place), and the size authority
  for `n`. Easy to mis-wire against `keys` and `cand`; a result struct
  would have prevented the class of mistakes.
- **`noexcept` on an allocating kernel**: `refine_by_keys` is `noexcept`
  but heap-allocates (a fresh `by_key`/`nrep` per round plus
  `std::stable_sort`'s buffer) — `bad_alloc` would terminate rather
  than propagate. Style posture, not a bug I hit.

## Honest verdict — would I use this library again?

Yes, for identical-entity folding problems — with the caveat that I'd
budget the reading time up front. The kernel did exactly what its banner
said, exactly deterministically, on the first working run: the wildcard
proposal round, the rep-chain re-serialization that committed the two
indirect folds, the split that kept the near-identical dishes apart,
and the quiet third round — every hand-derived map matched, and my
string-equality oracle agreed with the final fold dish by dish. That is
the strongest confidence signal a black-box user can get, and for an
algorithm this subtle (folding through representatives, not raw
contents) the behavior was impressively predictable.

The costs are documentation, not capability: the driving protocol —
the whole point of this kernel — is one compressed sentence with no
example anywhere in the repo, and ALGO.md's entry actively describes the
retired engine. I'd also call the three-parallel-arrays API
(`keys`/`cand`/`rep`, with `n` owned by `rep` and no size check on
`keys`) the loosest contract I met in this library. Having decoded the
protocol once, though, I would absolutely reach for this kernel again —
it expressed my dedupe exactly.

Score: **algorithms 9/10, API surface 6/10, docs/onboarding 3/10.**
