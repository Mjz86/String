TASK: marquee ( opt family : bits.hpp )

# marquee -- a theater marquee's driver program, analyzed with the known-bits
# and demanded-bits engines of mjz_lib/graph/opt/bits.hpp

An honest first-timer UX report. I had NO session context: my inputs were
QUICKSTART.md, the ALGO.md catalog, and the header sources themselves. Every
expected mask below was hand-derived (forward and backward) BEFORE any engine
ran; the fact run then checked each one, plus an independent concrete
simulation oracle. **31 derived facts, 31 passed, 0 failed.**

## the scenario

The marquee's control desk holds 4 named 64-bit wires; each wire packs EIGHT
7-segment digits (one byte per digit: segments a..g = bits 0..6, bit 7 = the
spare, unconnected bit). A straight-line "driver program" -- three input
loads from a fixed set of 5 concrete input states, then AND / OR / XOR with
constants, a copy, and two byte-scroll shifts -- feeds a readout that wires
only the 7 segment bits of each digit byte (root demand
0x007F7F7F7F7F7F7F). The team wants (a) which bits are provably constant
across all reachable input states (known bits), (b) which bits the final
readout actually demands (demanded bits), and (c) proof that masking the
non-demanded bits changes no printed glyph.

## the library mapping

| need | kernel | header |
|---|---|---|
| forward known bits | `run_known_bits_analysis<version_t{}>(preds, phis, events, source_count, 5 callbacks)` | opt/bits.hpp:68 |
| backward demanded bits | `run_demanded_bits_analysis<version_t{}>(same bundle, different transfer)` | opt/bits.hpp:199 |
| the masks themselves | `basic_known_bits_t<version_t{}, 64>{zero, one}` , `uintN_t<version_t{}, 64>` | opt/bits.hpp:38 , uintN.hpp |

The bundle for a straight-line program: `preds_of_block` and `phis_of_block`
are both 1-node 0-edge forests, `events_of_block` is one row of 14 event
ordinals, `source_count` = 10 (SSA versions).

## the discovery path

1. QUICKSTART.md -- the crucial line for this family: the opt kernels live
   ONE namespace deeper (`using namespace mjz::graph_ns::opt_ns;`).
2. `grep "bits.hpp" test/ALGO.md` -- the section header
   `### opt/bits.hpp -- origin: fix` plus both kernel entries and their
   callback contracts.
3. `graph/opt/bits.hpp` itself -- the file DOES have a model comment block
   (the `-1 : the event does not read` convention, the phi-seat ruling,
   the monotone transfer contract), which is what let me build the bundle.
4. `graph/opt/use_lists.hpp` -- to learn what `events_of_block` must
   satisfy (the requires-clause in bits.hpp says NOTHING about it).
5. `mjz_lib/uintN.hpp` -- before writing code, to check what widths
   `uintN_t` supports.

## what was smooth

- Both engines were EXACT on all 10 sources against my hand tables AND
  against my independent concrete oracle (the per-bit constants of five
  simulated runs): 20 zero/one masks + 10 demanded masks, first try.
- The demanded engine's root-demand channel worked exactly as the header
  comment describes: a write-less PRINT event receives an EMPTY result
  mask and `interpret_demand` answers the readout's own demand.
- The masking contract held on every input state (the masked run zeroes
  the spare bit of every byte, the dead top bytes, and byte 0 of both
  scroll sources -- and the segments never notice), and my tightness
  spot-checks show the engine's mask is neither inflated (zeroing a
  demanded bit DOES change a readout) nor too small.
- Zero-warning builds under `-Wall -Wextra -Wshadow -Wuninitialized
  -Wsign-conversion` with **both** gcc 14.2 and clang 19.1; exit 0;
  two-run `cmp` byte-identical; gcc output == clang output.

## every wall I hit ( numbered , with exact surprises )

1. **The engine only accepts ONE read source per event.** The model is
   `read_source_of_event(block, event) -> THE read operand's source` --
   i.e. effectively unary events. My first sketch had wire-to-wire binary
   ops (`D = A XOR C`); impossible to express. I redesigned to
   constant-operand ops (AND/OR/XOR/shift/copy -- conveniently exactly the
   op set the scenario wanted). This is in the header source, but nowhere
   in ALGO.md's prose; a first-timer designing a "program" hits it.
2. **There is NO way to seed input knowledge except the LOAD-event trick.**
   `value[]` starts empty for every source, including inputs; the only seed
   channel is an event with `read == -1` whose `interpret_event` returns
   the input set's own constant bits (the engine passes empty read bits
   and still calls the transfer). I had to invent this idiom; it is not
   documented anywhere (it works beautifully -- facts K/naive, K/A0).
3. **The known-bits engine MERGES knowledge by OR across every write of a
   source -- so registers are a trap.** My first design had 4 register
   wires re-written in place (`A = A OR 0x81`). Reading the kernel's
   `grew()` merge (bits.hpp:100-105: `to.zero | next.zero`) showed the
   answer would OR the knowledge of DIFFERENT program points of one wire
   -- for my register A that yields one=0xB5, which is NOT the final
   value's constant set (true: 0x00A1A1A1A1A1A1A1). Silent nonsense, no
   assert fires. The header's comment says "the ssa bundle of
   run_constant_propagation", which is the only hint. I re-versioned
   every write (SSA sources) and everything became exact. Worry #1.
4. **`events_of_block` is an unconstrained `const auto &`** (bits.hpp:71) --
   the requires-clause never states that it must be a sized random-access
   range of rows. ALGO.md flags this as a TODO; I confirmed the need by
   reading `make_event_use_lists` (which calls `std::ranges::size(...)`).
   A `std::vector<std::vector<uintlen_t>>` works; a generator view would
   explode inside deep template errors.
5. **`uintN_t` only exists for widths that are multiples of 64**
   (uintN.hpp:213: `requires(64 * (n_bits / 64) == n_bits && !!n_bits)`).
   I first designed 8-bit wires (one digit per wire); the constraint is
   invisible from bits.hpp except through the `n_bits_v = 64` default. I
   dodged the wall by reading uintN.hpp first; the failure mode would have
   been a hard requires-failure naming that constraint.
6. **`version_t` must be passed explicitly in practice.** The earlier
   round's report line ("`version_v` has NO default here (must pass
   `<ux_v>`)") no longer matches the header -- bits.hpp:65 NOW defaults it
   to `version_t{}` -- but the existing test files all pass it explicitly,
   so I did too (`run_known_bits_analysis<version_t{}>`). Doc drift
   between the old reports and today's header.
7. **The phi callback must type-check even with zero phis** -- the
   requires-clause demands `phi_operand_source_of(phi_index, pred_arc)`
   exists; my no-phi program still supplies
   `[](uintlen_t, edge_id_t<version_t{}>) noexcept -> uintlen_t {
   return NO_SRC; }`. gcc then flagged my first version's named-but-unused
   `phi` parameter (`warning: unused parameter 'phi' [-Wunused-parameter]`)
   -- my fault, fixed by dropping the name; the lesson is the clause
   forces declaring parameters you cannot use.
8. **The pred-arc phi prose is incomprehensible on first read** ("the arc
   rides the NORMAL edge argument -- index, from = the phi's block, to =
   the pred block, the b6ea8ec ruling"). With zero phis I never had to
   exercise it; I record it as unread-on-first-pass rather than wrong.

## compile + run + determinism

- `g++ -std=c++2a -O2 -Wall -Wextra -Wshadow -Wuninitialized
  -Wsign-conversion /tmp/marquee_driver.cpp -o /tmp/marquee_g`:
  **zero warnings** (after the one unused-parameter fix of my own),
  exit 0, all 31 facts verified.
- clang 19.1.7, same flags: **zero warnings**, exit 0, 31/31.
- Each binary run twice, `cmp`: **byte-identical**; gcc fact output ==
  clang fact output byte-for-byte.
- The TUI: 14 frames (the driver program walked event by event on input
  state S0, the known/demanded bit maps, the masking-contract panel, the
  PASS badge), every frame EXACTLY 24 lines x 80 visible columns, checked
  programmatically for frames 0..27 including purity and the 14-cycle; all
  14 distinct.

## scores ( 1-10 , first-timer 's gut )

- **algorithms: 9** -- the use-list-driven fixpoint engines were exact on
  every source against two independent oracles (my hand derivation and my
  5-state concrete simulation), and the shared-table reuse story is real.
- **API design: 7** -- the callback bundle is verbose but the
  requires-clauses state every arity exactly (a wrong callback is a hard
  compile error, not a mystery); minus points for the single-read event
  model (#1), the unseedable inputs (#2), and the silent register trap
  (#3).
- **documentation: 6** -- bits.hpp's own model comment block is unusually
  good (the -1 conventions, the root-demand channel, the monotone
  contract), but the load-seeding idiom, the SSA-only merge semantics,
  and the uintN_t width constraint all live only in source.

## verdict + would I use it again

Yes, for an SSA-shaped IR -- the engines were exact, fast, and the
demanded-bits contract (masking the free bits changes nothing observable)
verified on every state. But I would only use it where every source is
written once, and I would wrap the load-seeding idiom in a helper so the
next user does not have to reinvent it. The register trap (#3) is the one
that would burn a real compiler pass: nothing warns, the answers just
quietly describe a merge of values that never coexist. Would use again:
yes, with that one hard rule pinned.
