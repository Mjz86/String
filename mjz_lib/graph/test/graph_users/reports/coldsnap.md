TASK ID: coldsnap (opt family: alias.hpp)

# First-time-user report: COLDSNAP -- a cold-chain may-alias audit, as a TUI demo

## The task I was given

Act as a first-time user of the header-only C++20 graph library with no prior
context. Build "coldsnap": a cold-chain warehouse audit. Pallets move between
freezer cells by a week's move log ("pallet p moved to cell c"); two pallets
that ever shared a cell MAY alias the same physical stock, transitively
through shared cells. Ride `mjz_lib/graph/opt/alias.hpp` (the fixpoint
engine), hand-derive the may-alias pairs for all 10 unordered pairs BEFORE
any kernel call, pin every verdict at runtime, verify the fixpoint is
stable, render the scenario as a deterministic 24x80 TUI animation,
zero-warning under the five-flag battery on two compilers, exit 0.

## What I read, in order

1. `graph/test/QUICKSTART.md` -- the preamble (the opt family lives ONE
   namespace deeper; `none_v` lives in `graph/opt/base.hpp`), the callback
   rule (alias.hpp takes no callbacks), the honest warnings.
2. `graph/test/ALGO.md` -- grepped "alias.hpp": ONE kernel,
   `resolve_single_ids(defs, single, n_vars, max_rounds)` at line 56, with
   the verdict "right contract, naive engine -- round-robin rescans", the
   O(rounds x defs) complexity, and the warning that "the cap can silently
   truncate a legitimately long chain".
3. `graph/opt/alias.hpp` (99 lines, read end to end -- twice, because the
   semantics of the phi needed care) and `graph/opt/base.hpp` for `none_v`
   and the family conventions.

## Scenario -> library mapping

The warehouse question is connected components of the pallet-cell
shares-graph. The library's engine is a copy/phi fixpoint over per-var def
records with a pre-seeded `single[]` table. My encoding (stated in the
header banner, hand-simulated round by round before running):

- vars = the 5 pallets; seed `single[p] = p` (each pallet its own pristine
  stock-group, "the Alloc pass" the contract mentions).
- a move into a cell with ONE prior occupant q = a SYMMETRIC share: BOTH
  directed copy edges (p:=q and q:=p). The engine's round-robin rescans
  re-fire OLD edges after later merges -- that is what propagates a group id
  across a whole component (the transitive closure) without any unification
  primitive.
- a move into a cell with TWO priors (the week's "sweep" move) = a phi over
  the priors (the entrant's group is the priors' COMMON group; the all-agree
  contract holds because the priors shared that very cell) + reverse copies.
- a move into a pristine cell = an inert `alias_other_v` record.
- verdict rule: two pallets may alias iff their final labels are the same
  non-none value.

Log (11 moves, 5 pallets, 6 cells): a chain (P1 meets P2 in C2, later P2
meets P3 in C3), a swap (P0/P4 exchange C4 and C5), and a provably-never-meet
pair (P3 x P4). Hand pins: alpha = {P1,P2,P3}, beta = {P0,P4}; final labels
[4,3,3,3,4]; verdicts MAY = {(0,4),(1,2),(1,3),(2,3)}, NO = the other 6
pairs. 20 checks, 20 pass, first run, both compilers -- including a 14-record
no-sweep run that must reach the SAME labels via a re-fired old edge, and
cap-0 / cap-1 semantics pins.

## Verification (done myself)

- `g++ -std=c++2a -O2 -Wall -Wextra -Wshadow -Wuninitialized -Wsign-conversion
  /tmp/coldsnap_driver.cpp -o /tmp/coldsnap_g` -> zero warnings (0 bytes of
  diagnostics), run exit 0, 20/20 PASS.
- clang-19 same flags -> zero warnings, exit 0, 20/20 PASS.
- Each binary run twice, `cmp` identical; g++ vs clang outputs identical.
- TUI: scratch TU renders frames 0..15, checks lines/visible widths: all
  frames exactly 24 lines x 80 visible columns, frame f and f+8
  byte-identical (8-frame cycle), eyeballed the freezer-wall art.

## What was smooth

- The QUICKSTART's opt-namespace warning is exactly right: the third
  using-line is required, `none_v` is right there in `opt/base.hpp`, and the
  header compiled standalone from a `graph_users/` seat with only
  `#include "../../opt/alias.hpp"`.
- The in-file contract block (the top comment in alias.hpp) is genuinely
  good prose: "Per var, the client states its def in CODE ORDER", the three
  kinds, the N-ary all-agree phi rule, the "absent arg is obscure" rule, the
  seed policy, the cap as client policy. I did not need ALGO.md to use the
  kernel correctly.
- The kernel did exactly what its source says, first try, on all 20 checks;
  the fixpoint was reached inside round 1 for my full def list, and the
  re-run-stability pin (a quiet round, nothing changes, even with the six
  inert other-records) held.

## Every wall I hit (exact text / exact behavior, ordered)

1. **The may-alias encoding is NOT handed to you.** The kernel is an
   allocation-identity (MUST-same) engine: the phi resolves only when EVERY
   arg already agrees. Two naive encodings I hand-traced BEFORE committing
   both fail:
   - cells as vars with two directed copies per move, `[X:=A, A:=X, X:=B,
     B:=X]`: round 1 ends at the same table it started from but with `grew`
     true -- X flip-flops between the two pallet ids every round, a limit
     cycle, never a quiet round; the cap silently ends it with a
     cap-dependent table. My log would have failed the stability pin.
   - one-directional "later occupant inherits from earlier" copies: converges
     nicely, but the SWAP exchanges identities (A gets b, B gets a -- labels
     swapped, not unified), which answers "definitely-not" for a pair that
     shared both cells. Wrong answer, quietly.
   The fix (symmetric copy PAIRS per share + the phi for multi-prior cells)
   I verified by hand-simulating the kernel's exact round-robin before the
   first run. This is the honest headline: the engine computes the fixpoint
   of the def list YOU build; convergence and closure are caller-borne.
2. **The kernel returns void.** No round count, no `grew` flag, no
   "converged before the cap" answer. For an audit tool that silence is the
   dangerous part: a silently-truncated or oscillating run looks identical to
   a quiet one. I could only pin quietness indirectly (re-run stability). The
   void return also cost me a "how many rounds" fact I wanted to pin.
3. **The contract references machinery that is not in the header**:
   `single[] arrives PRE-SEEDED (the allocations; the wrapper's Alloc pass)`.
   There is no wrapper in this header; the "Alloc pass" is the author's
   compiler, not shipped here. I had to invent the seed policy (pallet ids)
   -- which worked, but the prose reads like a pointer to a collaborator I
   do not have.
4. **phi/none recovery is source-only knowledge.** A phi whose args do not
   (yet) agree writes `none_v` -- and RECOVERS on a later round once the
   args agree, because `want` is recomputed each visit. Nothing in the
   contract block says whether none is sticky; if it had been sticky my
   sweep-move design would have needed a different order. I learned this by
   reading the 12-line phi branch.
5. **Junk records vanish silently**: `if (d.var >= n_vars) continue;` and
   the `d.src < n_vars` copy guard. Good defensive behavior, but a typo'd
   def list just shrinks. I pinned my def census (17 records: 6 other + 10
   copy + 1 phi, args==2) as the first check precisely because the engine
   would never complain.
6. **"faces" plural, one kernel in the file.** The task prompt said
   alias-analysis "faces"; ALGO.md's alias.hpp section lists exactly one
   kernel (+ the `alias_def_t` struct and three kind constants). Not a wall,
   a documentation echo.
7. No library-header compile errors or warnings on either compiler; nothing
   in QUICKSTART's honest-warnings list applies to this header.

## API/doc friction, honestly

- The engine's convergence story should be IN the header: one sentence --
   "a fixpoint holds when a full round changes nothing; the cap stops
   without telling you" -- would have saved me the oscillation derivations.
- `max_rounds` is a good client-owned cap; paired with a void return it
   becomes a silent trap (ALGO.md admits "the cap can silently truncate a
   legitimately long chain" -- the doc knows, the API does not).
- Everything else was pleasant: `alias_def_t` with designated initializers,
   the three kind constants, in-place mutation of client storage, `noexcept`
   throughout, zero surprises in the actual computation.

## Scores (1-10)

- **algorithms: 7** -- the fixpoint engine is small, correct, and its
  semantics are exactly what the source says; but chaotic iteration puts
  convergence on the caller, and oscillation is one careless def away (I
  built two failing encodings by accident, on paper).
- **API design: 6** -- clean in-place table + client cap + junk tolerance;
  docked hard for the void return (no converged flag, no round count) on a
  kernel whose whole contract is "iterate until quiet or give up".
- **documentation: 5** -- the in-file contract prose is the best part
  (genuinely complete for the must-identity use); but nothing anywhere tells
  a MAY-alias user that phi is an all-agree primitive, that none recovers,
  or that the round-robin can oscillate. ALGO.md's verdict ("right contract,
  naive engine") is honest but gives no convergence guidance.

## Would I use it again?

Yes, with reservations: as a copy/phi identity engine it is tight and
trustworthy, and my audit runs green and deterministic on both compilers.
Before using it on a bigger def list I would want two things the API does
not give me: a converged/rounds answer, and a documented convergence recipe
(order defs topologically; avoid multi-writer vars). For straight-line
log-shaped workloads like this one it is perfectly usable today.
