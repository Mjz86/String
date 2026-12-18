TASK ID: U3 (the "netlist" usage, deps_query.hpp + bdeps_query.hpp -- the
LOW-LEVEL dependency-query bases, driven DIRECTLY, no engines)

# First-time-user report: a PCB assembly tracker over the deps-family bases

## The task I was given

Act as a senior C++ engineer who has never used this library. Build "netlist":
an electronics assembly revision tracker for a 5-part PCB (PWR, REG, MCU, SENS,
RF) where pads feed and need each other bidirectionally, drive the
assembly-state lattice (unresolved / prepped / placed / verified / failed)
through a wave machine to answer "what can be placed now", and prove the
backing edge arena reuses its storage honestly across an EDGE CHURN (delete a
part's slab, re-add edges, verify the arena did not grow). The targets are the
LOW-LEVEL bases -- `deps_query.hpp` (`base_state_space_t`,
`directed_state_space_t`, `basic_dependency_graph_base_t`, the flags enum) and
`bdeps_query.hpp` (`base_node_id_t`, `base_edges_ids_t`,
`base_edge_connections_list_t`) -- used DIRECTLY, not through the
udeps/rdeps/stated engines. Every fact hand-derived first, exit 0 iff all pins
pass.

## What I read, in order

1. `graph/test/QUICKSTART.md` (40 lines) -- the preamble, the callback rule,
   the honest warnings. Note: its claim that the deps family "keeps its own
   concept vocabulary and does NOT reach [base.hpp's] `dummy_lambda_t`" is
   STALE for this chain -- `bdeps_query.hpp` includes `graph/base.hpp` at its
   line 30, so `dummy_lambda_t` and the whole `base.hpp` vocabulary are in
   fact reachable (verified by probe; the no-op-lambda advice itself is
   correct anyway).
2. `graph/test/ALGO.md` -- grepped `deps` / `bdeps` and read group 2 only: the
   `deps_query.hpp` section (lines 1336-1559) and `bdeps_query.hpp` (1561-
   1643). This is the real manual: the state-lattice summary, the flags enum
   layout, the `[!direction]` warning, the "name says dec but increments"
   note, the arena's signed-magnitude encoding, and the family map
   (deps=bidirectional two-slot, udeps=packed uni, rdeps=recycling, stated=
   the facade) all came from there.
3. `graph/bdeps_query.hpp` (312 lines) then `graph/deps_query.hpp` (937 lines)
   -- the two components under test, read in include order. bdeps is the
   storage substrate (handle + slab descriptor + the arena with 64 pow2
   free-list buckets); deps is the state machine on top.
4. Contract reading the headers forced on me:
   `versions.hpp` (`basic_index_range_t` -- `has_inside` is the arena's bounds
   check), `memories.hpp` (`bit_branchless_teranary` = branchless select,
   `operator_and/or`, `to_underlying`), `all_macors.hpp` (`MJZ_ENUM_MATH_FOR`
   -- unary `+` is how you read a flag's bits), `tuple.hpp` (`tuple_t::get<I>`
   for the seed tuple), `asserts.hpp` (asserts are release-mode ASSUMPTIONS --
   every lib contract I drove had to be satisfied or it is UB, not an error),
   and -- read but deliberately NOT included -- `stated_query.hpp`'s banner
   (the only real documentation of the wave protocol and its complexity) and
   `test/deps_family_probe.hpp` (the intended driving pattern: born-asleep
   nodes, seed, run, defuse-to-resolved). Sibling usage files
   (servicemap/deploy) supplied the ADL `state_to_str` hook pattern.

## Scenario -> library mapping

| scenario step | library face used |
| --- | --- |
| part identity, "was this seat ever allocated" | `base_node_id_t`: default ctor = sentinel `uintlen_t(-1)`, `operator bool`, `operator!`, defaulted `<=>`/`==`, `index()` |
| a pad's needs-list vs feeds-list | the two `directed_state_space_t` slots; `dependency(me, true/false)` -- forward slot = NEEDS, backward slot = FEEDS |
| the assembly lattice (unresolved..failed) | `base_state_space_t` predicates: `is_incomplete/is_unrecoverable/is_triggered/is_asleep`, `refresh`, `error`, `canonicalize` |
| "what can be placed now" | `directed_state_space_t::can_trigger` (satisfied-count == needed-count) + `query_forward` / `seed_all_nodes` |
| the placement waves (place PWR, then REG, then MCU+SENS, then RF) | `run_one_callback` / `run_all_callback` + `defuse_forward` (default `resolved_state_v = {failed,failed}`) inside the callback |
| the in-wave signal (which part just became placeable) | `passive_trigger(id)` -> `previous_states_t{id, forward opt, backward opt}` |
| revision: a late part feeding an already-placed part | `make_edge` late -> `make_dependency` regression contract latches the consumer unrecoverable |
| "what is stuck / failed on the board" | `is_unresolved/is_failed/is_unrecoverable(i, flags)` + `view_all_fail_ids(flags)` |
| edge churn: remove a part, re-add, storage honesty | `edge_list_push_back` / `edge_list_delete` on `base_edge_connections_list_t`, the free-list mask, `get_connections` spans |
| reading a slab out of the arena | `base_edges_ids_t::get_connections(span)` / `get_connections_view()` / `get_range_index_view()` (rows = the FEEDS slots) |
| debug dumps | `format_node_state`, `format_node_state_direct(_dot)`, `format_graph_state`, `format_graph_dot`, the ADL `state_to_str` hook through `state_to_str_impl_` |

## What was smooth

- The QUICKSTART preamble held: `using namespace mjz;` + `using namespace
  mjz::graph_ns;`, no `-I` flags, true relative includes, and not one standard
  header needed by hand (`std::printf`, `std::vector`, `std::string` all ride
  the lib's own include chain).
- The arena is genuinely good engineering and does exactly what the scenario
  needs. My hand-traced churn cycle -- 4 pushes (slab capacities 1, 2, 4, 4,
  arena grows 1 -> 3 -> 7), `edge_list_delete`, then 4 pushes for the re-added
  part -- landed EXACTLY as derived: the re-added part's third push popped the
  deleted part's capacity-4 block and reused it at the same begin index, and 8
  pushes never grew the arena past 7 slots. The free-list mask traced to the
  value too (7 -> 6 -> 5 -> 3). AND the whole cycle is constexpr: the entire
  delete/reuse story replays in a `static_assert` (vector constexpr works
  here), which is the strongest honesty proof a backing store can give.
- The `base_node_id_t` handle is exactly what a public handle should be:
  sentinel default, explicit `operator bool`, defaulted ordering, the sentinel
  sorts after every real id, `id(0)` is a real seat. All five pins matched
  first try.
- The wave machine, once decoded, did exactly what my hand simulation said:
  seed `{1,0,0}`, waves `[0]`, `[1]`, `[2,3]` (in edge-creation order, from
  REG's backward slab), `[4]`, then a final EMPTY callback; the per-node
  satisfied-count ladder `{0,1,1,1,2}` after the run matched my derivation of
  defuse's in-degree re-initialization to the digit.
- ALGO.md's group-2 catalog is honest and precise. Every trap it names
  (`[!direction]`, "dec but increments", the sentinel tags in a counter field,
  the silent `canonicalize` repairs) is real and pin-able.

## What bit me (exact diagnostics and traps)

1. **The format faces do not compile from the family's own include set.**
   `g.format_node_state(id)` alone, on a TU whose only lib include is
   `deps_query.hpp`, dies with ~40 lines of
   `byte_str/formatting/base.hpp:835: error: no matching function for call to
   '...format_to_pv(...)'` -- the node printers pass a `std::span` (the
   connections) and the graph printers pass piped `views::transform` rows to
   the format engine, but the range formatters live in
   `byte_str/formatting/range_formatters.hpp`, which the bdeps chain never
   includes (`basic_formatters.hpp` + `format.hpp` only). This is the SAME
   disease `dot.hpp` had before the servicemap round fixed it in-tree; the
   deps family still has it (the lib's own harness works only because it rides
   `alllib_import.hpp` first). I may not modify lib files, so the one missing
   include rides my usage header -- my only non-`graph/*` lib include.
2. **The callback contract in the requires-clause is a lie.**
   `run_one_callback`/`run_all_callback` require
   `execute_resolution_wave_fn(std::move(id_range))` with
   `std::span<const node_id_t> id_range` -- my span-typed lambda compiled
   against the requires-clause and then failed inside the kernel at
   `deps_query.hpp:465` (`static assertion failed` in
   `run_resolution_queries`), because the kernel actually invokes the callback
   with a `views::transform` view, and its own `static_assert` demands
   invocability with THAT type. The callback parameter must be `auto&&`.
   Also: the kernel calls the callback one final time with an EMPTY view after
   the last real wave -- count your invocations accordingly.
3. **The default state space is already "triggered".** A default
   `base_state_space_t` is `{current=0, trigger=0}`, and the lattice calls
   `trigger <= current` latched-triggered -- a fresh default node can never
   query-fire, and `make_node({placed,placed}, ...)` (a self-triggered space)
   silently births an UNRECOVERABLE slot, because `make_node_temp_impl` routes
   the space through `directed_state_space_t::defuse`, which rejects any
   `fresh.is_triggered()` state by latching the error. Nothing at the faces
   says "birth states must have trigger > current"; you learn it by reading
   `make_node_temp_impl` + `defuse`, or the hard way. (Pinned: I2.)
4. **The consteval wall.** The family's branchless idiom
   (`bit_branchless_teranary`) bitcasts the whole 32-byte `self_t`, padding
  included. The member-wise copies inside `dec_zero_in_degree`, `defuse`,
   `refresh_dependency_defuse/_triggers` leave the padding uninitialized, so
   GCC 14 rejects ANY constant evaluation of those faces --
   `error: '__builtin_bit_cast' accessing uninitialized byte at offset 2` --
   even when the object was constructed via `std::bit_cast` from a zeroed byte
   array. Result: the state-transition faces are runtime-only; my constexpr
   replay covers the lattice table, the handle, the pure arena decodes, the
   FULL churn cycle, and the no-bitcast directed faces (`can_trigger`,
   `actively_trigger`, the predicates), and part C pins the rest at runtime.
5. **The arena's signed-magnitude encoding is triple-duty and undocumented at
   the faces.** `begin < 0` means a capacity field lives at `[~begin]` (data
   starts one past it); `length < 0` means implicit pow2 capacity; `length ==
   0` makes the implicit branch (0) WIN over an existing capacity field
   (`get_capacity` checks `has_implicit_capacity()` before the field). The
   in-place implicit->explicit promotion in `edge_list_push_back` (the `~begin`
   flip) and the free-list's 1-based/negative index encoding are single-line,
   comment-free tricks. And `edge_list_delete` takes the descriptor BY VALUE
   and does NOT reset the caller's copy -- the stale descriptor still
   resolves and now ALIASES whoever recycled the slots (pinned as E11; the
   graph-level faces never delete, so the hazard is real only for direct
   arena users like me). The non-pow2 "remainder count" free-list branch is
   the least-documented path of all; my churn only crosses pow2 buckets, so I
   decoded it from source but deliberately did not pin it.
6. Smaller traps, all pinned or worked around: `events_running()` answers
   "is a wave mid-flight", NOT "are events queued" (false right after
   seeding); the flags_e PRESETS (`forward`/`backward`/`bidirectional`)
   smuggle `unresolved_fail_bit`, so `is_failed(id, forward)` counts merely
   unresolved parts as failed while the bare `forward_bit` does not;
   out-of-bounds/sentinel ids make the failure predicates answer TRUE (and
   `query`/`defuse` answer false); the triggered/`asleep` node refuses
   `dec_zero_in_degree`; `dspace_t{x}` aggregate init triggers
   `-Wmissing-field-initializers` under `-Wextra`, so nodes must be built by
   member assignment; and `passive_trigger` on the sentinel would trip a
   release-mode assumption (it `asserts(is_inbounds(id))`) -- never call it
   with an unchecked id.

## Build

- `g++ (Debian 14.2.0-19) 14.2.0`, `-std=c++2a -O1 -Wall -Wextra`:
  **zero warnings** (empty compiler output), clean exit. The standalone driver
  is `/tmp/tu_nl.cpp` (`#include` the usage header by absolute path + a
  3-line `main`), no `-I` flags, per the author's hard rule.

## Pinned facts

91 numbered checks, every one pinned to a value hand-derived before its code
ran: the 5 handle facts (sentinel/ordering), the 10 lattice facts (the full
predicate table, the error latch, the three canonicalize repair modes, the
done state answering no to all four), the 11 directed-counter facts (the
-1/-2 tags, the incrementing "dec", the refused count on a triggered node,
the two refresh paths, the defuse accept/reject pair and the missing passive
gate), the 8 pure arena decodes (the signed-magnitude conventions, the
implicit-capacity ladder, the bounds-checked span), the 12 churn facts (the
full delete/reuse cycle, the free-mask trace 7->6->5->3, the stale-descriptor
hazard, the compile-time replay), the 3 arena-reserve facts, the 13 build
facts (slabs both directions, bounds checks, the seed tuple, the misleading
`events_running`, the born-failed trap, the graph-level passive gate), the 12
wave facts (all four wave id-sets in order, the signal payload, the tag flip
active->passive before the callback, the ac ladder, the mid-run fail view,
the terminal empty callback), the 7 revision facts (`run_all`'s remaining
limit and callback count, the late-edge failure latch, the flag-preset fail
views, the duplicate edge), the 5 accessor/view facts, and the 5 string-face
facts (three exact byte-for-byte texts). Plus ~36 `static_assert`s (the
constexpr replay), including the entire churn cycle.

**Result: 91/91 PASS, 0 failed, exit code 0.**

## Mutation check

Copied the header to `/tmp/mut/` (include paths rewritten to absolute; the
repo untouched), flipped exactly one hand-derived pin -- the wave-3 order
`[2,3]` -> `[3,2]` -- rebuilt, reran:

- check 68 (the wave-3 order pin itself): **[FAIL]**
- `RESULT: netlist 90/91 checks passed, 1 failed`, **exit code 1** (non-zero,
  as required). The oracle and the computation are properly separated; the
  library-derived facts (the wave ids actually delivered) stayed PASS, only
  the mutated expectation failed.

## Typos / stale docs noticed (not fixed, per instructions)

- `QUICKSTART.md:63-64` -- the deps family "does NOT reach" `base.hpp` /
  `dummy_lambda_t` claim is stale: `bdeps_query.hpp:30` includes
  `graph/base.hpp` directly (verified by probe).
- `memories.hpp:635` and every graph call site (`bdeps_query.hpp:76,97`,
  `deps_query.hpp` throughout) -- `bit_branchless_teranary` should be
  "ternary"; `branchless_teranary` likewise.
- `deps_query.hpp:222` -- `dec_zero_in_degree` increments (ALGO.md says this
  too, but the face name remains the trap).
- `deps_query.hpp:478-515` -- the `extra_later` pair in `make_edge_impl` is
  positional and easy to swap (fan-out passes `(true, id, child, e, 0)`,
  fan-in `(false, child, id, e, 0)`); nothing at the call faces reveals the
  order.
- The capacity-field value convention is inconsistent between allocation
  paths: the bump path stores the TRUE capacity in the field
  (`bdeps_query.hpp:185`), the free-list explicit path stores capacity-1
  (`:201`). Decoded from source; my pins only exercise the bump-path
  convention.

## Verdict

These are internal bases, and it shows -- but they are honest ones. The
storage substrate (`base_node_id_t`, the slab descriptor, the free-list arena)
is directly usable and provably correct in its reuse: I would ship the churn
cycle's `static_assert` as documentation of the whole design. The state lattice
and the wave machine are usable only after you reverse-engineer them from the
source: the five-state model is real and coherent, but its contracts (birth
states must be trigger>current, defuse rejects triggered fresh states, the
presets' unresolved_fail bit, the [!direction] slot mapping, the empty
terminal callback, the mid-flight meaning of `events_running`) live in the
implementation, not in the API, and two of them are compile-time walls the
first-time user hits blind (the missing range-formatters include, the
span-vs-view callback contract). My verdict: usable as a public SUBSTRATE
with ALGO.md open in the other window; too internal to hand to a user as the
graph API itself -- that is what the stated/udeps engines are for, and this
round proved they are load-bearing.
