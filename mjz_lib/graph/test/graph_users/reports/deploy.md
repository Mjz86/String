TASK ID: other-components-1/8 (deploy, stated_query.hpp)

I am a senior C++ engineer doing an honest first-time-user evaluation of this
header-only C++20 graph library. This report is a CONTINUATION: an earlier,
cut-off session (my earlier self) already wrote the deliverable
`agents_stage/usage_deploy.hpp`; this session re-read the docs and the header
myself, re-verified the program from scratch (build / run / mutation /
standalone-header), and wrote this report. The usage file's own comments are
the discovery trail of the earlier half; everything below is what *I* can
defend after holding the code myself.

## the task

(the component under test: graph/stated_query.hpp, riding its whole chain —
deps_query.hpp / bdeps_query.hpp / udeps_query.hpp / rdeps_query.hpp)

A 10-job deploy pipeline (fetch, build-core, build-ui, test-unit, test-e2e,
lint, image, stage, deploy-prod, notify) driven through the author-recommended
`basic_dependency_graph_t` — the event-list, wave-driven facade over the
bidirectional dependency engine. Pinned, hand-derived-first answers for:
resolution waves in auto mode, a job failure (test-unit) and which jobs end
blocked vs poisoned, manual scheduling in chosen order (manual mode + one-at-a-
time `query_forward`), cancellation of a job whose work must not run but whose
dependents must still proceed (the banner's "complete-cancellation"), plus the
small faces (connection counts, fail views with and without
`unresolved_fail_bit`, `seed_all_nodes`, `get_node`/`is_inbounds`,
`events_running`, quiescence). Oracle: a naive in-degree simulator (my own
state rules over the raw dependency rows), agreed at every step.

## what I read , in order

earlier half (per the usage file's comments, re-read this session):

1. `test/QUICKSTART.md` — the 40-line entry: the include model, the namespace
   preamble, the noexcept callback rule, the honest-warnings list.
2. `test/ALGO.md` — grepped `### stated_query.hpp` (line 1801) and, because
   the facade only makes sense over its base, the whole `### deps_query.hpp`
   section (line 1334) plus its storage backend `### bdeps_query.hpp`, and the
   sibling `### udeps_query.hpp` (line 1641) and `### rdeps_query.hpp`
   (line 1726) sections (the uni variants the banner and the facade aliases
   ride).
3. `graph/stated_query.hpp` (495 lines, all of it — the banner is most of the
   file), `graph/deps_query.hpp` (the state lattice comment at lines 58-65,
   `dependency(me,direction)` at 333-337, the flags enum at 259, the
   query/defuse faces at 742-812, `seed_all_nodes`), and a peek at
   `graph/base.hpp` (the scalars + `dummy_lambda_t` at line 39).

this continuation (my own pass): stated_query.hpp in full a second time —
the wave bodies (`execute_resolution_wave` bidirectional at 262 and uni at
351, near-duplicates), `ignite_join_defuse_all_impl` at 199 (the rvalue
`defuse` rung), the X-macro states at 446-492 — and a typo sweep of the
whole `graph/*.hpp` chain (see the typo list).

## scenario -> library mapping

| scenario step | library face ( file ) |
| --- | --- |
| 10 jobs with pending/failed/complete states | custom state enum (`max_invalid_v = 2`) + `basic_dependency_graph_t<version_t{}, job_event_t, max_invalid_v>` ( stated_query.hpp ) |
| a job waits for all its dependencies | waiting state `{current=pending, trigger=max}` via `make_nodes_get_first` ( deps_query.hpp:719 ) |
| run one wave of ready jobs | `run_one(param...)` -> `execute_resolution_wave` -> event_list + ignite/join/defuse ( stated_query.hpp:294/262 ) |
| run all waves | `run_all(limit, param...)`, returns the REMAINING limit ( stated_query.hpp:298 ) |
| deterministic within-wave order | edge-slab creation order; join/defuse in REVERSE ignite order ( `ignite_join_defuse_all_impl`, stated_query.hpp:199 ) |
| manual scheduling ( driver picks each wave ) | defuse with `forward_bit|query_me_bit` ( drop `query_deps_bit` ) + `query_forward(node)` per chosen job ( deps_query.hpp:775/742 ) |
| a job fails | `defuse(id, {max_invalid, failed_v}, forward)` — defuse returns false, node latches unrecoverable ( deps_query.hpp:757 ) |
| blocked vs poisoned | `is_unresolved(i, flags)` vs `is_unrecoverable(i)`; `view_all_fail_ids(flags)` with/without `unresolved_fail_bit` ( deps_query.hpp:841/850 ) |
| cancellation without work ( dependents still proceed ) | the banner's complete-cancellation: fire the event, defuse to `resolved_state_v` skipping the work ( deps_query.hpp:784 ) |
| pre-ignite / pre-run defuse rejection | `defuse_forward(id)` returns false, node unchanged ( deps_query.hpp:787 ) |
| job names in debug output | the ADL `state_to_str` hook picked up by `state_to_str_impl_` ( deps_query.hpp:37 ) |
| per-job dependency / fanout counts | `dependency(id, true/false).connection_count()` ( deps_query.hpp ) |
| seed the roots | `seed_all_nodes(forward)` -> ( forward seeds, backward seeds, invalid ) ( deps_query.hpp:802 ) |
| quiescence | `run_one() == false`, `events_running() == false` ( deps_query.hpp:443 ) |

## what was smooth

- the face choice took five minutes: the stated_query.hpp banner itself says
  to use `basic_dependency_graph_t` outside the author's mcc compiler, and
  that is exactly the right entry — event-driven, wave-driven, no SEMA
  vocabulary needed.
- the engine is genuinely deterministic: ignite order = edge-slab creation
  order, join/defuse = reverse ( LIFO ). every hand-derived wave expectation
  held exactly — [fetch], [core,ui,lint], [unit,image], [stage] — and the
  naive in-degree oracle reproduced the engine's waves one-for-one.
- the state-machine answers are *stable* in the way an orchestrator wants:
  after test-unit fails, lint stays runnable (`can_trigger()` still true),
  test-e2e reads blocked-not-poisoned ( `is_unresolved` && !
  `is_unrecoverable` ), and nothing downstream silently runs. failure
  poisons exactly the failed node.
- the naive-oracle cross-check pattern was cheap to build and made believing
  the engine easy — 58 checks, first build of this session, all PASS.
- the bounds-checked faces ( `get_node` returns optional, `is_inbounds` )
  behave as documented; `seed_all_nodes`'s 3-tuple answer ( 1 forward seed,
  0 backward, 0 invalid ) matched the hand derivation.
- `run_all(100)` returning the REMAINING limit ( 96 ) gives the wave count
  for free once you know the convention.

## what bit me

- **the state lattice is the wall.** the whole semantics live in the
  `{current, trigger}` pair against `max_invalid`: waiting = trigger latched
  to max; running = trigger latched to current; complete = both max
  ("latch forever success"); unrecoverable = current max + trigger max-1
  ("latch forever error"). the only doc is a five-line comment inside
  `base_state_space_t::is_asleep()` ( deps_query.hpp:58-65 ) — which the
  earlier session reverse-engineered from the requires-clauses. you cannot
  guess `failed_v` must be `max_invalid_v - 1`; the `error()` member
  hard-codes it ( deps_query.hpp:98 ).
- **`dependency(me, direction)` indexes `directions[!direction]`**
  ( deps_query.hpp:333-337 ). double negation: pass `true`, get slot 1. the
  usage file always spells `dependency(id, true)` for "forward" and lets
  the pinned connection-count check catch a mixup — that check exists
  because the earlier session did not trust itself here.
- **the include trap ( a real compile failure my earlier self hit, recorded
  at the top of the usage file )**: the QUICKSTART's "callback rule"
  recommends `graph_ns::dummy_lambda_t{}` as the no-op callback — but
  `dummy_lambda_t` lives in `graph/base.hpp` ( line 39 ) and
  stated_query.hpp's chain ( deps -> rdeps -> udeps -> bdeps -> formatting )
  never pulls base.hpp in. calling the base face `run_one_callback(
  dummy_lambda_t{})` with only the stated_query include fails to compile;
  the usage file carries an explicit `#include "graph/base.hpp"`.
- **the names you need are buried inside the classes**: `node_id_t` (
  `base_node_id_t<version_t{}>` ), `flags_e`, `state_space_t`,
  `previous_states_t` — the usage file re-aliases them at namespace scope so
  the driver reads clean. first-timers will fight the template spelling of
  the handle before anything else.
- **the banner's multithreading / cancellation notes** ( stated_query.hpp
  lines 43-197 ) are the most valuable and the hardest read in the family:
  lowercase stream-of-consciousness with misspellings ("parallezim",
  "parralel", "for the love all all determinism"). the content is real —
  ignite-to-join is the read-only parallel window, defuse must be exclusive,
  the O(K+E_K) wave bound, the OR-parallelism determinism rule ( ban
  order-sensitive atomics; use the yield/suspension-point mechanism ), and
  the cancellation semantics ( transitively-cancelled vs complete-cancel :
  "a node that has all of its dependencies complete-canceled can get
  complete-canceled, complete-cancellation will make it complete, so no one
  will be able to depend on it anymore" ). I had to read it three times, and
  the cancellation sentence is what check 52 pins.
- **the cancellation ladder is a trap you must hand-simulate first** (
  recorded in the usage file at lines 592-598 ): (a) defusing a
  never-ignited node returns false and changes NOTHING; (b) defusing an
  ignited-but-unrun node also returns false; (c) the ONLY way to cancel is
  the complete-cancel — let the event fire, skip the work, defuse to
  `resolved_state_v`. there is no "defuse a sleeping job out of the graph"
  API.
- **a quirk worth its own check** ( check 48 ): right after `query_forward`
  succeeds, `events_running()` is still false — the just-ignited id sits on
  the apply list, and `events_running()` reads the applied list. the author
  calls this family of behavior "trigger freedom" and loves it; a first-time
  user calls it a surprise.
- **the fail view counts the failed node itself.** the engine's
  `view_all_fail_ids(forward)` = {unit, e2e, deploy, notify} while the
  oracle's blocked set = {e2e, deploy, notify} — the failed node had to be
  added by hand to make the comparison ( usage file lines 641-647 ). the
  view answers "unresolved ∪ unrecoverable", not "innocent bystanders".
- **the `asserts(please_optimize_emplaceback)` idiom** ( stated_query.hpp
  lines 270-275, duplicated 357-361 ): the assert sits inside the loop and
  fires only if a reserve( size(range) ) somehow fails to hold capacity to
  the end — an assert-trap-in-waiting per ALGO.md, harmless on the empty
  range ( never reached ), but reading it stops the heart for a second.
- **duplication as friction**: the wave machinery exists twice in this one
  file ( bidirectional vs uni `execute_resolution_wave`, identical modulo
  signal construction ), and ALGO.md counts three more copies of
  `run_resolution_queries` across deps/udeps/rdeps. as a user you only ride
  one, but any fix to one is not a fix to all.

## compile time + warning status

`g++ (Debian) 14.2.0`, driver = one TU:
`#include "/home/z/my-project/agents_stage/usage_deploy.hpp"` +
`int main(){ return run_deploy(); }`,
`g++ -std=c++2a -O0 -Wall -Wextra -I .../mjz_lib`:
**zero warnings** ( the build log is 0 bytes ), exit 0, ~5.7 s wall
( ~3.3 s user ). the standalone-header TU ( below ) compiles in ~3.0 s.

## pinned-fact count + PASS count

**58 runtime checks + 1 compile-time static_assert** ( the ADL
`state_to_str_impl_` hook is pinned at compile time ). run result:
`RESULT: deploy orchestrator: 58 checks, 0 failed`, program exit code 0.
all pinned expectations were correct as written — nothing needed fixing this
session.

## the mutation check

copied the header to /tmp, broke ONE pinned expectation ( `run_all(100) ==
96` changed to `== 95` ), rebuilt, reran:
`[FAIL] check 8: A: run_all(100) runs 4 waves -> returns 96`,
`RESULT: 58 checks, 1 failed`, **exit code 1**. the harness genuinely
catches a broken pin — the check machinery is not decorative.

## the standalone-header result

a TU with ONLY `#include "graph/stated_query.hpp"` + an empty `main`,
`-std=c++2a -I .../mjz_lib`: **compiles clean ( exit 0, zero warnings ),
runs, exit 0**, ~3.0 s. stated_query.hpp and its whole chain (
deps/rdeps/udeps -> bdeps -> byte_str formatting ) are
standalone-self-sufficient — NOT a repeat of the matching.hpp bug class a
previous round found. the one caveat: a standalone TU does NOT get
`dummy_lambda_t` ( see the include trap above ) — it compiles fine until you
try to use the QUICKSTART's recommended no-op callback.

## typos noticed in graph/*.hpp ( not fixed — the author collects these )

- `graph/stated_query.hpp:70` — "parralel" ( -> parallel )
- `graph/stated_query.hpp:93` — "parallezim" ( -> parallelism, "AND")
- `graph/stated_query.hpp:96` — "parallezim" ( -> parallelism, "OR")
- `graph/stated_query.hpp:97` — "for the love all all determinism"
  ( -> "for the love of all determinism": doubled "all" + missing "of" )
- `graph/stated_query.hpp:135` — "at your on expense" ( -> "at your own
  expense" )
- `graph/stated_query.hpp:161` — "worklost" ( -> worklist )
- `graph/stated_query.hpp:270,273,274,275,357,359,360,361` — the identifier
  `please_optimize_emplaceback` ( -> emplace_back; ALGO.md already collects
  this one and it is still present )
- `graph/deps_query.hpp:64` — "non of the above" ( -> none of the above,
  in the is_asleep doc comment )

( the deps_query typos older rounds collected — "sucsuss", "in-dgree" — are
already fixed in the current tree; I re-checked. `defuse_and_yield` in
rdeps_query.hpp:333 is spelled correctly despite ALGO.md's stale note. )

## the verdict

would I use stated_query.hpp again? **yes, and I would reach for
`basic_dependency_graph_t` specifically** — but only after paying the state-
lattice toll. what this file family does is genuinely rare in C++: a
dependency engine where every node carries a two-word state machine, waves
are deterministic, failure propagation is exact ( blocked ≠ poisoned ), and
the event contract ( ignite / join / reverse-defuse ) lets you run real work
between ignite and join with the parallelism rules written down — by the
author, for once, in a real doc banner, which no other file in the family
has. the 58/58 first-build pass with a naive oracle agreeing at every wave
is the strongest evidence I can offer that the semantics are sound. the
costs are real too: the banner reads like a chat log ("parallezim",
"for the love all all determinism"), the state encoding is undocumented
anywhere a newcomer would look, `dependency(me, !direction)`'s double
negation is a loaded footgun, the no-op callback recommended by the
QUICKSTART is not reachable from this include chain, and the wave machinery
is copy-pasted between four files. so: a good engine with a bad manual —
the manual happens to be the best in the family anyway.
