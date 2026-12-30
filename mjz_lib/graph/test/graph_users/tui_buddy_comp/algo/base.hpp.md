# base.hpp -- 44 main-born entries
### make_zeros_view<version_v> / zero_transform_of_t<version_v>  ( base.hpp:415 )
- task: A constant-zero index range carrying its own bound — the allocation-free filler for non-owning CSR members (the edgeless views).
- summary: the constant-zero row storage: a sized random-access `std::ranges::transform_view` over `std::views::iota(0, n)` with the `zero_transform_of_t` functor (the C++20 spelling of a repeat — every element 0, no storage, no allocation, constexpr). `usable_index_range_c` holds (random-access + sized + uintlen_t-convertible reference) so it slots into `basic_forest_t`'s member seat.
- contract: Input: `make_zeros_view(n)` takes any bound `n`. Output: a view of `n` elements, each reading `uintlen_t{}`; O(1) construction, no allocation, constexpr; read-only — the elements are prvalues.
- weaknesses: the value is a prvalue (`operator()` returns by value) — a mutable-index consumer cannot write through it (the read-only face is the whole point).

### range_bijective_inv<version_v>  ( base.hpp:108 )
- task: Inverts a permutation-with-holes — the shared helper the csr transform / inv_transform family and bijective.hpp ride to undo index maps.
- summary: Result sized distance(range), initialized none_v (-1); every entry with value < sz writes inverse[value] = its position, the rest (the -1 sentinel, any junk >= sz) are skipped.
- contract: INPUT: any range of uintlen_t-convertibles (index_range_of_c — input ranges, pipelines and views included; the wrapper WALKS a non-sized range for the distance). OUTPUT: the inverse vector of length distance(range); duplicate values keep the LAST writer; slots no position maps to stay -1.
- weaknesses: A non-injective input silently keeps only the last writer (stale -1s elsewhere); the non-sized input is walked twice (the distance pass + the fill pass); allocating face only — no client-storage variant.

### is_superset_forward_interval_of_fn<version_v> (by-value twin)  ( base.hpp:160 )
- task: The interval-superset containment test — `x's interval contains y's` (= x dominates / post-dominates / is a DFS-ancestor of y) — as one factory every interval-based consumer reads; for dominance, natural-loop and reachability kernels over precomputed interval rows.
- summary: Returns a closure (dom, sub) answering `begin[dom] <= begin[sub] && end[dom] >= end[sub]`, guarded false when either begin is 0 (the unreached-node convention — an unreached node neither dominates nor is dominated). The lvalue range parameters are captured by reference; the by-value twin `is_superset_forward_interval_of_fn` moves/copies the range objects into the closure.
- contract: INPUT: two lvalue index ranges indexed by node id; begin == 0 marks an unstarted node (answers false). version_v must be given explicitly at the call site — it rides only the concepts and does not deduce. OUTPUT: a noexcept bool closure over (dom, sub); O(1) per call; the reference closure requires the rows to outlive it (the forward twin owns its copies).
- weaknesses: Reference captures — storing the closure past the rows' lifetime dangles (the forward twin is the storage-safe spelling); the begin == 0 sentinel is a convention (an interval legitimately starting at 0 is indistinguishable).

### word_call_stack_t::word  ( base.hpp:200 )
- task: Indexed word access into the caller's arena — the base read/write every other accessor of the manual stack machine composes; for the recursion-simulation algorithms (dom_forest, ssa_rename) that drive the struct.
- summary: Raw word access `*(data + index)` returning `decltype(auto)` (the reference), const and non-const pair; asserts only `base_pointer <= stack_pointer`.
- contract: INPUT: index within the arena — unchecked (capacity is not the struct's knowledge; the caller owns the arena). OUTPUT: a reference to the word.
- weaknesses: The assert checks an invariant irrelevant to a plain indexed read — there is no bounds check.

### word_call_stack_t::frame_word  ( base.hpp:208 )
- task: Frame-relative word access — addressing within the current call frame of the simulated stack machine.
- summary: `word(base_pointer + index)` — const and non-const pair.
- contract: index within the current frame — unchecked.
- weaknesses: Unchecked.

### word_call_stack_t::push  ( base.hpp:214 )
- task: Pushes one word onto the simulated stack.
- summary: `word(stack_pointer++) = wrd`, assert-bracketed before and after.
- contract: Capacity unchecked — the struct knows no capacity (the caller owns the arena); only base <= stack is asserted.
- weaknesses: No overflow check against the arena — the caller sizes it.

### word_call_stack_t::sized_push  ( base.hpp:220 )
- task: Reserves a block of count slots in O(1) — the block-base primitive for struct-object storage on the machine.
- summary: Bumps `stack_pointer` by count; returns `stack_pointer - count - base_pointer` — the FRAME-RELATIVE offset of the first new slot.
- contract: count within the arena — unchecked; asserts `base_pointer <= stack_pointer` before and after (unsigned wrap is caught only if it lands below the base).
- weaknesses: Overflow wraps in unsigned arithmetic — beyond the base <= stack asserts there is no detection.

### word_call_stack_t::abs_sized_push  ( base.hpp:227 )
- task: Absolute-offset variant of sized_push — the block base as an absolute word address.
- summary: `sized_push(count) + base_pointer`.
- contract: As sized_push.
- weaknesses: None material.

### word_call_stack_t::sized_pop  ( base.hpp:230 )
- task: Drops a block of count slots — the drain side of the block primitives.
- summary: Decrements `stack_pointer` by count; returns `stack_pointer - base_pointer` — the new frame-relative top.
- contract: count <= the current frame size — the after-assert catches underflow past base_pointer.
- weaknesses: None material.

### word_call_stack_t::abs_sized_pop  ( base.hpp:237 )
- task: Rewinds the stack top by count words and reports where the freed block began, in absolute arena coordinates. For callers that address the arena directly (abs_object views) rather than frame-relative.
- summary: `sized_pop(count) + base_pointer`: pops count words, returns the freed block's absolute start (= the new stack_pointer) — pipe it to `abs_object<T>` to view the just-popped words. Rel twin is sized_pop, push-side twin is abs_sized_push.
- contract: Requires count <= stack_pointer - base_pointer and base_pointer <= stack_pointer (asserts, debug builds only; release wraps). Caller owns arena capacity. Output: stack_pointer decreases by count, arena contents untouched, return = the freed block's absolute start index.
- weaknesses: Underflow past the frame base is assert-only; a wrapping subtract in release silently corrupts stack_pointer.

### word_call_stack_t::has_frame  ( base.hpp:240 )
- task: Reports whether a frame is open — the unwind guard for simulated-recursion code that must pop_frame everything before finishing.
- summary: `!!base_pointer` — true iff at least one push_frame is open; bp==0 doubles as the no-frame sentinel because the first frame's saved-base word sits at arena slot 0.
- contract: Requires nothing. Output: bool, true exactly when base_pointer != 0; no state change.
- weaknesses: Independent of has_data: an open empty frame answers has_data()==false and has_frame()==true — check both in a generic unwind.

### word_call_stack_t::has_data  ( base.hpp:241 )
- task: Reports whether any word is on the stack — the non-empty test for drain loops and post-drain sanity checks.
- summary: `!!stack_pointer` — true iff at least one word is pushed; a frame's in-band saved-base word counts as data.
- contract: Requires nothing. Output: bool, true exactly when stack_pointer != 0; no state change.
- weaknesses: Says nothing about frames — an open frame can sit over an empty data region; do not use it as the sole frame-drain condition.

### word_call_stack_t::frame_size  ( base.hpp:243 )
- task: Current frame's word count — the bound for frame-relative offsets (frame_word, object<T>) and the base of remain_frame_size.
- summary: `stack_pointer - base_pointer` guarded by asserts(base_pointer <= stack_pointer); counts the frame's own words only, not the saved-base word below it.
- contract: Requires base_pointer <= stack_pointer (assert). Output: non-negative word count of the current frame (0 = empty frame or no frame); no state change.
- weaknesses: Release builds answer garbage if the invariant is already broken; it subtracts no header object — use remain_frame_size for payload bounds.

### word_call_stack_t::pop  ( base.hpp:248 )
- task: LIFO pop of one raw word — the unwind primitive for scalar temporaries pushed with push().
- summary: `word(--stack_pointer)` — decrements the top then reads the freed word; asserts stack_pointer && base_pointer <= stack_pointer before, the invariant after.
- contract: Requires stack_pointer > base_pointer — a pop at the frame base eats the saved-base word and breaks pop_frame (asserts, debug only). Output: the word previously on top; stack_pointer decreases by 1; storage untouched.
- weaknesses: No empty guard in release — pop at stack_pointer==0 wraps the pointer.

### word_call_stack_t::push_frame  ( base.hpp:255 )
- task: Opens a new frame — saves the old base in-band, re-bases the frame pointer, reserves header words: the frame discipline for algorithms that simulate recursion over one word arena.
- summary: Pushes the old base_pointer as a word, sets base_pointer = stack_pointer, then sized_push(reserve_after). Returns the reserved block's frame-relative offset — 0 by construction (the reservation starts at the new base), which push_frame_object pipes straight into object<T>.
- contract: Requires base_pointer <= stack_pointer (asserts) and caller-owned room for 1 + reserve_after words — the struct knows no capacity. Output: an open frame whose first reserve_after words are reserved but uninitialized; return = 0.
- weaknesses: The frame-linking scheme carries no comment in the header; reserved words are uninitialized; the always-0 return hides the general offset contract.

### word_call_stack_t::abs_push_frame  ( base.hpp:262 )
- task: push_frame with the answer re-based to absolute arena coordinates — the new frame's absolute base, for callers that keep absolute addresses alive across frame switches.
- summary: `push_frame(reserve_after) + base_pointer` — equals the new base_pointer; word(ret) and frame_word(0) address the same slot. Same invariants as push_frame.
- contract: Same as push_frame: asserts plus caller-owned room for 1 + reserve_after words. Output: absolute index of the new frame's first word; frame open, reservation uninitialized.
- weaknesses: Inherits push_frame's uninitialized reservation and missing capacity check.

### word_call_stack_t::pop_frame  ( base.hpp:265 )
- task: Closes the innermost frame — rewinds the top to the frame base and restores the in-band saved base: the unwind half of the frame discipline.
- summary: `stack_pointer = base_pointer; base_pointer = word(stack_pointer - 1); stack_pointer--` — the frame's words die and the saved-base word is consumed; asserts base_pointer && base_pointer <= stack_pointer before, the invariant after.
- contract: Requires an open frame (base_pointer != 0, assert) and an intact saved-base word at base_pointer-1 — pop() below the frame base corrupts it (debug-only). Output: base_pointer = the outer frame's base (0 after the outermost closes), stack_pointer = old base_pointer - 1.
- weaknesses: The restored value is never validated — a corrupted saved word silently re-bases wrong; release wraps when base_pointer==0.

### word_call_stack_t::abs_object_impl<T> (const and mutable twins)  ( base.hpp:275 )
- task: The pack-expansion core that materializes a T of live arena references at an absolute offset — the shared engine of every object view in the struct.
- summary: `T{word(offset + Is)...}` over an index_sequence sizeof(T)/sizeof(uintlen_t*) long, with const and mutable twins. The header comment states the contract: T is an aggregate of uintlen_t& members, not uintlen_t — the result binds references INTO the arena.
- contract: Requires T to be an aggregate of exactly sizeof(T)/sizeof(uintlen_t*) uintlen_t& members (no static_assert — the comment carries it alone) and offset + word count inside the caller's arena. Output: T whose members alias arena words [offset, offset + sizeof(T)/word); writes through them hit the arena.
- weaknesses: No static_assert on T's shape: a T of plain uintlen_t members compiles and silently copies word values instead of aliasing the arena; offset is unchecked.

### word_call_stack_t::abs_object<T> (const and mutable twins)  ( base.hpp:287 )
- task: Builds a T of live references to the arena words at an absolute offset — the absolute-coordinate face of the object views.
- summary: `abs_object_impl<T>(offset, make_index_sequence<sizeof(T)/sizeof(uintlen_t*)>)` — const at 287, mutable at 292; T's uintlen_t& members bind to words [offset, offset + sizeof(T)/word).
- contract: Requires abs_object_impl's reference-aggregate contract and offset + word count within the arena (unchecked). Output: T aliasing the arena; underlying words keep their prior contents (no init); no pointer state changes.
- weaknesses: Same unchecked reference-aggregate contract and unchecked offset.

### word_call_stack_t::object<T> (const and mutable twins)  ( base.hpp:298 )
- task: Frame-relative object view — binds T's reference members to the current frame's words: typed frame-local variables for simulated-recursion algorithms.
- summary: `abs_object<T>(offset + base_pointer)` — const at 298, mutable at 302; same reference-aggregate contract, offset measured from the frame base.
- contract: Requires the reference-aggregate contract and offset + sizeof(T)/word <= frame_size() (unchecked). Output: T aliasing the frame's words; no state change.
- weaknesses: The offset bound is caller-owned — past frame_size() it reads the next frame's or the arena's words; the reference-aggregate contract is unchecked.

### word_call_stack_t::pop_object<T>  ( base.hpp:307 )
- task: Pops sizeof(T)/word words and returns a T of references to them — reads a frame's typed locals back on unwind (the pop_def discipline of the ssa rename engine).
- summary: `object<T>(sized_pop(sizeof(T)/sizeof(uintlen_t*)))` — rewinds the top past the object's words and binds T to them. The header comment (line 306) pins the validity rule: storage is untouched, so the references hold until the next push.
- contract: Requires sizeof(T) divisible by the word size, T a reference aggregate, and at least sizeof(T)/word words above base_pointer (asserts). Output: T aliasing the popped words with values intact (only the pointer rewinds); stack_pointer decreased.
- weaknesses: Returned references dangle once anything pushes over the region; the depth guard is assert-only.

### word_call_stack_t::push_object<T>  ( base.hpp:310 )
- task: Reserves sizeof(T)/word fresh words and returns a T of references to them — allocates a typed local on the word stack (the push_def discipline).
- summary: `object<T>(sized_push(sizeof(T)/sizeof(uintlen_t*)))` — advances the top over the object's words and binds T to the new slot. The words are NOT initialized: writes through the returned T are the initialization.
- contract: Requires caller-owned room for sizeof(T)/word words (the struct tracks no capacity) and the reference-aggregate contract. Output: T aliasing the freshly reserved words; stack_pointer advanced; contents are stale arena data until written.
- weaknesses: Read-before-write yields stale words; capacity checking is entirely the caller's.

### word_call_stack_t::push_frame_object<T>  ( base.hpp:313 )
- task: Opens a frame whose header is a typed object T — the one-call frame pattern for recursive algorithms (frame state words + payload region).
- summary: `object<T>(push_frame(sizeof(T)/sizeof(uintlen_t*)))` — the old base is saved in-band and the reservation becomes T's members at frame-relative 0: T is the frame header.
- contract: Requires caller-owned room for 1 + sizeof(T)/word words and the reference-aggregate contract. Output: T aliasing the frame's header words at frame offset 0; frame open; header words uninitialized until written through T.
- weaknesses: Header words hold garbage on entry — initialize before the first descent; the 1-word saved-base overhead is easy to forget when sizing the arena.

### word_call_stack_t::remain_frame_size<frame_obj_t>  ( base.hpp:318 )
- task: Payload capacity of the current frame — frame_size minus the typed header's words: the loop bound for draining a frame's fixed-size entries.
- summary: `frame_size() - sizeof(frame_obj_t)/sizeof(uintlen_t*)` — words left after the header object; the caller keeps frame_size >= the header's words (the safe domain).
- contract: Requires frame_size() >= sizeof(frame_obj_t)/word (unchecked — release underflow wraps). Output: non-negative payload word count; no state change.
- weaknesses: Silent underflow when the frame is smaller than the header.

### basic_dedup_worklist_t::push  ( base.hpp:335 )
- task: FIFO enqueue with at-most-once-pending dedup — the shared queue of the sparse fixpoint engines (known bits, demanded bits, constant propagation, dead-block cascade); push of an already-pending id is a no-op.
- summary: Returns false when at_(index) & 1 (already pending); else takes ring slot i = r.enqueue(), writes `at_(i) = (at_(i) & 1) | (index << 1)` — payload in the high bits, the slot word's own low bit (id i's pending flag) preserved — sets `at_(index) |= 1`, stores the ring back, returns true.
- contract: Requires a zero-initialized word array of max_size() words and ids < max_size() (the id space IS the word array); under that contract the ring can never fill (all-ids-pending makes every push short-circuit). Output: true iff newly queued; flag and payload written; a recycled slot's stale payload overwritten.
- weaknesses: The ids<max_size / zero-init contract is implicit — an out-of-range id writes OOB directly and a full-ring enqueue writes through at_(-1) (asserts only, release runs on); non-zeroed data corrupts both planes.

### basic_dedup_worklist_t::max_size  ( base.hpp:346 )
- task: The fixed id space and the ring capacity in one number — the sizing answer for callers allocating the word array.
- summary: `std::ranges::size(data)` — id count and queue capacity at once: each id is pending at most once, so the queue never needs more slots.
- contract: Requires data to be a sized range (the concept enforces it). Output: the word/id count; no state change.
- weaknesses: None material.

### basic_dedup_worklist_t::size  ( base.hpp:349 )
- task: Pending count — how many ids remain queued; the progress meter of drain loops.
- summary: `ring_().size()` — the embedded ring's tail-head; equals the count of set pending flags.
- contract: Requires the ring invariant (head <= tail <= head + capacity), maintained by push/pop_next. Output: queued count in [0, max_size()]; no state change.
- weaknesses: Garbage data breaks the invariant; only asserts catch it (debug builds).

### basic_dedup_worklist_t::is_empty  ( base.hpp:350 )
- task: Empty test — the negative drain guard.
- summary: `!size()` — no pending ids.
- contract: Requires the ring invariant. Output: bool; no state change.
- weaknesses: None.

### basic_dedup_worklist_t::has_next  ( base.hpp:351 )
- task: The positive drain-loop condition — the named face of the engines' `while (wl.has_next())` idiom.
- summary: `!!size()` — true while at least one id is pending.
- contract: Requires the ring invariant. Output: bool; no state change.
- weaknesses: None.

### basic_dedup_worklist_t::pop_next  ( base.hpp:353 )
- task: FIFO dequeue of the oldest pending id, clearing its flag BEFORE the return — so a re-push inside the drain re-queues it for a later pass: the fixpoint relaxation discipline.
- summary: Dequeues slot i from the ring, reads `index = at_(i) >> 1` (payload in the high bits), asserts the flag set, clears it with `at_(index) ^= 1`, returns index; the slot returns to the ring for reuse.
- contract: Requires non-empty (empty dequeue answers -1 — asserts in debug, an OOB at_(-1) read in release) and a consistent flag/payload pairing. Output: the oldest pending id, now un-pending (a re-push queues it again); slot free; the payload read strips the flag bit.
- weaknesses: Empty-pop is assert-only; release reads out of bounds through at_(-1).

### basic_dedup_worklist_t::at_  ( base.hpp:364 )
- task: Raw mutable word access into the backing array — the single choke point of the packed flag+payload plane.
- summary: `*(std::ranges::begin(data) + i)` — an unchecked uintlen_t& to word i; the trailing underscore marks the internal face.
- contract: Requires i < max_size() (unchecked — no assert even in debug). Output: reference to word i; no state change.
- weaknesses: No bounds guard at all — the one internal face without an assert.

### basic_dedup_worklist_t::ring_  ( base.hpp:368 )
- task: Loads the embedded ring state as a value — the read half of the load/mutate/store protocol over the ring.
- summary: Returns `ring_t{.capacity = max_size(), .head = head, .tail = tail}` — a basic_index_ring_t snapshot by value; capacity is re-derived from the data range on every load.
- contract: Requires sized data (capacity source) and head/tail holding live ring state. Output: an independent ring value; no state change.
- weaknesses: Nothing pins data between load and store — resizing or moving the range mid-flight desynchronizes capacity.

### basic_dedup_worklist_t::ring_  ( base.hpp:372 )
- task: Stores back the ring's head/tail after a mutation — the write half of the load/mutate/store protocol.
- summary: `head = r.head; tail = r.tail` — capacity is not persisted (re-derived on every load); the explicit checkpoint after each ring mutation.
- contract: Requires r to hold a valid ring state for the CURRENT capacity — nothing validates it. Output: head/tail updated; nothing else.
- weaknesses: Assert-free — an r whose head/tail exceed the live capacity breaks every later ring op silently.

### basic_once_worklist_t::push  ( base.hpp:385 )
- task: Single-drain enqueue — an id can be queued at most once EVER (the flag never clears): the worklist for one-shot visits, e.g. transitive closure walks (the linear-analysis oracle).
- summary: Returns false when at_(index) & 1 (seen — popped ids included, forever); else sets the flag and writes `at_(tail++) |= index << 1` — payload into word tail's high bits, preserving that word's own low bit (id tail's flag). Slots are append-only and never recycled.
- contract: Requires zero-initialized data, ids < max_size(), and total accepted pushes <= max_size(); push itself checks NEITHER bounds nor fullness — callers guard with is_full. Output: true iff first-ever push of the id; flag permanent; tail advanced.
- weaknesses: Never checks is_full or bounds — an overflow push writes past the array; once-only semantics silently differ from the dedup kernel (a popped id can never re-enter), and the header states no contract.

### basic_once_worklist_t::max_size  ( base.hpp:392 )
- task: The fixed id space — the flag array's length and the queue's terminal capacity at once.
- summary: `std::ranges::size(data)` — ids must stay below it; the queue accepts at most this many pushes over its whole life.
- contract: Requires a sized data range. Output: the word/id count; no state change.
- weaknesses: None material.

### basic_once_worklist_t::size  ( base.hpp:401 )
- task: Undrained entry count — the drain-loop bound.
- summary: `tail - head` — accepted-but-not-yet-popped entries; shrinks per pop and never re-grows past the seen count.
- contract: Requires head <= tail (push/pop_next maintain it). Output: pending count in [0, max_size()].
- weaknesses: None material.

### basic_once_worklist_t::is_empty  ( base.hpp:402 )
- task: Empty test — the negative drain guard.
- summary: `!size()` — no undrained entries.
- contract: Requires head <= tail. Output: bool; no state change.
- weaknesses: None.

### basic_once_worklist_t::is_full  ( base.hpp:403 )
- task: Terminal-full test — true once total accepted pushes reach capacity; permanent, because slots are never recycled (the once semantics).
- summary: `tail == max_size()` — the append cursor has hit the array end; once true it stays true. It is the caller-side guard that push itself never performs.
- contract: Requires head <= tail <= max_size(). Output: bool; no state change.
- weaknesses: Advisory only — push never consults it; pushing an unseen id once full writes out of bounds.

### basic_once_worklist_t::has_next  ( base.hpp:404 )
- task: The positive drain-loop condition — the `while (has_next()) pop_next()` idiom's face.
- summary: `!!size()` — undrained entries remain.
- contract: Requires head <= tail. Output: bool; no state change.
- weaknesses: None.

### basic_once_worklist_t::pop_next  ( base.hpp:405 )
- task: Pops the head id of the once-worklist — the FIFO drain for traversal frontiers where every id must be visited at most once per fill cycle.
- summary: `at_(head++) >> 1` — returns the head slot's payload with bit-0 stripped; that bit can double as the popped id's own membership flag when slot k holds id k, so the shift is load-bearing. The popped id's flag stays set, so `push` keeps rejecting it until `clear()` or re-init.
- contract: in: `has_next()` (head < tail) and pushes never exceeded `max_size()` — unchecked otherwise, an empty pop returns a stale word and advances head. out: ids emerge in FIFO push order, each exactly once; the popped slot keeps its payload word, the id's flag bit stays 1.
- weaknesses: Once-discipline: a drained id can never be re-pushed within the cycle — readers assuming republish/dedup semantics stall; no assert guards an empty pop.

### basic_once_worklist_t::at_  ( base.hpp:406 )
- task: Raw mutable access to the packed word array backing the worklist — for kernels and tests that need to zero, inspect, or patch words directly.
- summary: `*(begin(data) + intlen_t(i))` — word i plays two roles: id i's flag store (bit 0) and, while i < tail, the queue slot holding `payload << 1`.
- contract: in: i < `max_size()` — unchecked. out: a mutable reference; writes can corrupt both a flag and a pending payload when the roles share the word.
- weaknesses: No bounds check; flipping bit 0 of a slot word that is also an id's flag word silently breaks the once-discipline.

### make_view_vector_range<version_v>(vec&, range_); to_index_vec<version_v>(range_)  ( base.hpp:107 )
- task: Materializes any index range into an owning `std::vector<uintlen_t>` — the bridge that lets view/CSR code hand stable storage to kernels wanting a plain vector.
- summary: Two faces: the `(vec&, range_)` overload appends and returns the pre-append size; the `(range_)` overload returns a fresh vector; `to_index_vec` is a synonym. `if constexpr` capability dispatch — iterator-pair `vec.insert` bulk path, else reserve-if-sized + `back_inserter` copy.
- contract: in: an `index_range_of_c` range (elements convertible to `uintlen_t`); the append overload needs a live vector. out: 1-arg — a vector sized as the range; 2-arg — elements appended after the returned old size; capacity growth is the implementation's choice.
- weaknesses: A sized but insert-incompatible range still copies one-by-one with geometric reallocation; the `version_v` parameter is dead in the body (dispatch is purely capability-based).

### make_index_vector_range<version_v>  ( base.hpp:152 )
- task: Builds the identity permutation [0..sz) as an owning vector — the canonical scratch array and argsort seed for the reorder family.
- summary: `iota(0, sz)` materialized through `make_view_vector_range`; the iota view is sized, so the reserve path applies.
- contract: in: sz within vector limits. out: a vector of sz elements, element i == i.
- weaknesses: Allocates n words even where a read-only iota view would do.

### range_bijective_inv<version_v>  ( base.hpp:94 )
- task: The explicit-size inverse — inverts an index map whose RESULT size is known independently of the range length (the partial-remap boards, the compressed domains); the shared helper face the one-arg wrapper delegates to.
- summary: Result sized sz, initialized none_v (-1); every entry with value < sz writes inverse[value] = its INPUT position (never clamped — a position past sz still claims its in-range slot), the rest (the -1 sentinel, any junk >= sz) are skipped.
- contract: INPUT: any range of uintlen_t-convertibles (index_range_of_c — no size, no random access, no operator[] needed) + the result size sz (sz < len, sz == len and sz > len all legal). OUTPUT: the inverse vector of length sz; duplicate values keep the LAST writer; slots no position maps to stay -1; a longer-than-sz range still writes (the stored position may exceed sz).
- weaknesses: A non-injective input silently keeps only the last writer (stale -1s elsewhere); the stored positions may exceed sz (the caller reading them as indices needs its own bounds care); allocating face only — no client-storage variant.
