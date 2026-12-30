# reach.hpp -- 20 main-born entries
### rand_gen_t::rand_gen_t  ( reach.hpp:60 )
- task: Seeds the 64-word PRNG state the reachability checker's per-SCC HLL sketch seeding consumes.
- summary: seeds 64 words from `0xdeadbeef * phi_32` via xorshift/mix (`bitswap`) -- deterministic.
- contract: requires: nothing (constexpr default construction). Output: `rand_generator` = 64 mixed u32 words, identical on every construction.
- weaknesses: fixed seed means adversarial inputs could in principle be tuned against the sketches; no reseed entry point.

### rand_gen_t::next  ( reach.hpp:69 )
- task: Advances the whole 64-word state; the sketch maker consumes the fresh state eight words (256 bits) at a time.
- summary: advances all 64 words (`u32 ^= u32 >> 16; u32 *= phi_32;`) and returns `*this`.
- contract: requires: nothing beyond a constructed state. Output: the same object, all 64 words mixed once more.
- weaknesses: O(64) work even when one word is needed (fine here -- the maker consumes 8 words at a time).

### tighten_max_byte_8x8  ( reach.hpp:78 )
- task: Branchless per-byte max of two u64s -- the merge primitive for the HLL sketch halves.
- summary: branchless SWAR per-byte max of two u64s (borrow-based >= masks per byte lane, then select) -- used to merge HLL sketch bytes.
- contract: requires: nothing; the 8 byte lanes are independent. Output: each result byte = max of the two input bytes in that lane.
- weaknesses: completely uncommented -- the canonical SWAR max deserves the one-line comment it does not get.

### representitive_power_impl  ( reach.hpp:105 )
- task: Scores a candidate representative node from its 128-bit sketch -- how much it sees forward and backward -- for the checker's representative chains.
- summary: scores a candidate representative from its sketch: per-byte `2^min(byte,60)` sums for the forward/backward halves (approx cardinalities), bottleneck = min, 128-bit product, harmonic-mean approximation via `card >> (bit_width(...) - 1)`, plus a wave score favoring mid-graph nodes; returns a 4-tuple compared lexicographically by callers.
- contract: requires: tightness's low 64 bits = the forward HLL, high 64 = the backward; wave in [-max_wave, max_wave] (negated = self-sequenced); max_wave >= 0. Output: `tuple_t{harmonic_mean_approx, bottleneck_score, card, wave_score}` -- callers order candidates by its lexicographic comparison.
- weaknesses: the whole scoring model is heuristic with zero documentation; `2^min(byte,60)` can produce astronomically large lane values that only the min/harmonic-mean keeps sane -- unexplained magic.

### representitive_power_forward / representitive_power_backward  ( reach.hpp:143 )
- task: Direction-named seams over the scoring impl: the forward and the backward representative-selection call sites.
- summary: forwarding wrappers (currently identical); exist as named seams for direction-specific scoring.
- contract: requires: the impl's contract on the sketch halves, wave and max_wave. Output: the impl's 4-tuple.
- weaknesses: identical bodies -- speculative generality.

### tighten_forward  ( reach.hpp:154 )
- task: Merges two sketches' forward halves: the HLL union for the low 64 bits.
- summary: merges sketches: high 64 bits kept from `tightest`, low 64 = byte-max with `rhs` (SWAR) -- the forward-HLL union.
- contract: requires: both operands are sketches with the low half forward. Output: high half = tightest's, low half = per-byte max of the two lows.
- weaknesses: half-assignment semantics undocumented (which half is forward must be known to the caller).

### make_forward  ( reach.hpp:161 )
- task: Seeds the forward half of a sketch: 8 HLL lanes from the PRNG state, OR-ed into the low 64 bits.
- summary: seeds a sketch: 8 lanes = `countr_zero` of 8 random 256-bit words (bit_cast from the 64xu32 state), OR-ed into the low 64 bits. `MJZ_CX_AL_FN`.
- contract: requires: the rand_gen advanced to fresh state (the caller calls next()). Output: tightest's low 64 bits gain the 8 lanes; existing lane bits survive via the OR.
- weaknesses: 256-bit words from a 32-bit PRNG -- lane quality depends entirely on `rand_gen_t`'s mixing; uncommented.

### tighten_backward  ( reach.hpp:174 )
- task: Merges two sketches' backward halves: the same HLL union over the high 64 bits.
- summary: `rotl(tighten_forward(rotr(lhs,64), rotr(rhs,64)), 64)` -- the same merge for the high (backward) half via 64-bit rotation.
- contract: requires: both operands are sketches with the high half backward. Output: low half = lhs's, high half = per-byte max of the two highs.
- weaknesses: none material.

### make_backward  ( reach.hpp:178 )
- task: Seeds the backward half of a sketch (the high 64 bits).
- summary: rotate, `make_forward`, rotate back -- seeds the backward half.
- contract: requires: fresh PRNG state. Output: lhs's high 64 bits gain the 8 lanes; the low half untouched.
- weaknesses: none material.

### reachability_checker_t::reachability_checker_t  ( reach.hpp:186 )
- task: One-shot preprocessing of a static digraph so later may_reach/can_reach queries need no graph walks; for anyone issuing many reachability questions over one graph.
- summary: Builds the whole apparatus in one constructor: two HLL sketch passes over the SCCs (forward over successors, then backward over preds in reverse), per-SCC representative selection, weak-connectivity DSU, dominance and DFS interval arrays, wave sequencing. Accepts any range-of-range.
- contract: Input: any range-of-range (outer size = node count, inner values = successor ids); no validation, out-of-range successors index OOB; the template parameter R (line 185) is unused. Output: a fully initialized checker -- CSR succ/pred forests, 128-bit sketches stored at SCC roots, forward/backward representative chains, weak-component DSU, zero-init dominance/DFS interval arrays (0 = no interval), traversed_roots all false, cache reserved to edge count.
- weaknesses: No input validation -- junk successors index OOB; dead template parameter R; the two-pass sketch fixed point the query filters rely on is stated nowhere.

### maximizer_compress_pass_fn  ( reach.hpp:334 )
- task: Path compression for the representative chains (forward/backward *_representitive_* arrays); exists so repeated representative hops stay O(1) after first touch.
- summary: Full two-pass path compression on a representative chain: find the self-pointing root, then repoint every node on the path at the root.
- contract: Input: range_ where range_[x] == x marks a chain root and every other slot points toward one; start in range. Output: returns the chain's root; side effect -- every node on start's path now points directly at the root.
- weaknesses: Trailing semicolon after the function body (line 349) -- cosmetic.

### is_dominator_impl_  ( reach.hpp:351 )
- task: The checker's internal dominance predicate; the single place the dominance interval arrays become a relation for the query filters.
- summary: Interval dominance test delegating to base.hpp's is_superset_interval_of_fn closure; 0-sentinel intervals answer false in both directions, so interval-less nodes are harmless.
- contract: Input: u, v < n (arrays sized n, built by the constructor; interval begin 0 = no interval). Output: true iff u's dominance interval contains v's.
- weaknesses: None material -- a one-line forwarder.

### structured_may_reach  ( reach.hpp:356 )
- task: The cheap-answer cascade: settles most reachability queries from precomputed structure alone and returns idk only when structure cannot tell.
- summary: Filter chain, cheapest first: same SCC root => yes; different weak component => no; |wave[u]| >= |wave[v]| => no; dominance or DFS-interval ancestorship => yes; sketch inconsistency => no; cached pair => yes; a traversed root => no; else idk. u and v are reduced to SCC roots first.
- contract: Input: u, v < n. Output: yes/no are sound answers (yes => reachable, no => unreachable), idk = undecidable from structure; the sketch and wave arms presume the constructor's two-pass build reached a consistent fixed point, which is checked nowhere outside debug.
- weaknesses: The sketch and wave arms are valid only under the build's fixed point -- nowhere stated or verified; each guard's soundness is implicit.

### may_reach  ( reach.hpp:394 )
- task: Expands structured_may_reach's idk via representative hops and transitivity rules; resolves reachability without walking the graph.
- summary: Compresses u and v through both representative chains (4 compressions), tries direct equalities (f_u == b_v, f_u == v, b_v == u => yes), then runs a bounded fixpoint over 11 structured sub-queries (smr_fu_bv ... smr_v_fu) applying 15 implication rules -- 4 set yes, 5 set no, 6 deduce other sub-query values (e.g. smr_bv_fu==no => smr_v_fu=no). test_and_set_fn asserts prior-value consistency in debug.
- contract: Input: u, v < n. Output: yes/no/idk, sound; representatives are real one-step hops (chains follow actual edges), so answers derived from them are trustworthy. Termination is structural: a pass breaks unless a rule newly set some slot, bounding passes by the slot count.
- weaknesses: Termination and every implication are hand-verified with zero comments -- the least verifiable block in the family; may_bool_t::err is never produced or handled; rule order matters and is undocumented.

### traverse_representitives  ( reach.hpp:497 )
- task: Exact-fallback helper: fully traverses u's forward and backward representatives so their caches can settle pending queries.
- summary: Traverses both representatives of u: traverse(forward-rep(u)) and traverse(backward-rep(u)), each chain root resolved by path compression first.
- contract: Input: u < n. Output: side effects only -- the two representative roots get cached and marked traversed.
- weaknesses: Work is proportional to the representatives' components, not to the query's locality.

### can_reach  ( reach.hpp:504 )
- task: The public oracle: exact boolean reachability with a work-pattern knob; for callers wanting certainty after the heuristic cascade.
- summary: Reduces to SCC roots, asks may_reach; on idk optionally (extra) traverses both representatives and retries, then exactly traverses u and v and retries. After a root is traversed any un-cached pair against it is provably unreachable, so the returned answer is exact.
- contract: Input: u, v < n; extra defaults true. Output: exact yes/no -- never idk on return (the final may_reach sees traversed roots); may_bool_t::err would read as no but is never produced on this path.
- weaknesses: A single unlucky query pays multiple full DFS sweeps; may_bool_t::err unhandled; per-node 128-bit sketch plus cache is a heavy footprint.

### traverse  ( reach.hpp:524 )
- task: The exact fallback: DFS from one SCC root caching every reachable pair, so future queries on that root are answered from the cache.
- summary: Two runs of calculate_depth_first_intervals: forward over successors caching (root, node) on entry/exit and (from, to) on all four edge kinds; then over preds caching (node, root) and (to, from). Reuses begin_temp/end_temp/parent_temp scratch; marks the root traversed.
- contract: Input: root < n (mapped to its SCC root; scratch re-zeroed internally per run). Output: side effects -- the cache gains (root, x) for forward-reachable x and (x, root) for backward-reachable x; traversed_roots[root] = true; idempotent via early return.
- weaknesses: traversed_roots and the caches are never invalidated -- a mutated graph leaves the checker silently wrong; no reset API.

### cache_reach  ( reach.hpp:565 )
- task: Records one reached pair into the cache -- the writer behind traversal; enforces the heuristic's soundness in debug.
- summary: Reduces u, v to SCC roots, asks structured_may_reach, and inserts bijective_mix(u, v) when the answer was idk; asserts mb != no -- a reached pair must never be provably unreachable.
- contract: Input: u, v < n (any nodes -- root reduction internal). Output: the cache gains the pair key when undecidable; the no-assert is the heuristic's soundness tripwire, debug builds only.
- weaknesses: The soundness assert vanishes in release -- contradictions cache silently.

### bijective_mix  ( reach.hpp:576 )
- task: Collision-free 128-bit pair key for the reachability cache.
- summary: Pair key: pack (u << 64) | v, xor-fold the high half down, multiply by phi_128 -- every step invertible, so distinct pairs give distinct keys.
- contract: Input: u, v < 2^64. Output: injective 128-bit key (reversible fold plus odd-constant multiply).
- weaknesses: Keys are full 128-bit -- the cache footprint rides on it.

### reachability_checker_t::representitive_power_backward  ( reach.hpp:148 )
- task: Scores a candidate predecessor-component's traversal value for the reachability checker's lazy hop -- the lexicographic key the ctor's backward sweep compares to elect each component's backward representative, the pointer chain may_reach chases before any DFS fallback.
- summary: Pure delegation to representitive_power_impl -- the identical body the forward twin wears; 'backward' names the caller's sweep and the word's layout, not the code. The 128-bit tightness packs two 8-byte sketches (high half the backward HLL word, low half the forward one); the impl expands each half's bytes as 2^min(byte, 60) and sums them -- a linear-counting-flavored reach estimate per direction -- then returns the four scores: harmonic_mean_approx (f*b shifted down by the bit width of 1|(f+b) -- a shift-only stand-in for 2ab/(a+b), the balance of the two directions), bottleneck_score (min(f, b) -- the weaker side), card (the raw product), wave_score (max_wave minus the distance of |wave| from the wave band's center -- center waves win; 0 when max_wave <= 1). The call sites compare the returned tuple_t lexicographically (tuple.hpp's defaulted operator<=>): the bigger score wins the representative slot.
- contract: Input: tightness = the component-root's two-direction sketch word (as the tighten/make passes built it), wave = the component's wave number, max_wave = the wave band width; static and pure -- no checker state. Output: the four-score tuple_t; larger lexicographically = better representative; nothing mutated.
- weaknesses: Heuristic and undocumented -- nothing in the header states what 'power' optimizes, so the model cannot be audited against a claim; the body is byte-identical to the forward twin, so the name promises a distinction the code does not make; the 2^min(byte, 60) sum is not a real HLL union (no bias correction, saturation flat); the wave-center bias has no stated reachability argument.
