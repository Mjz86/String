# the other-components round -- the NON-graph side of mjz_lib ( six first-time-user programs )

> the ask : the same treatment the graph lib received ( review + fix +
> doc + first-time-user usage programs with DIVERSE domains , never
> toposort ) , this time over the OTHER components of the lib . six
> contextless agents , one per family , hand-derivation-first , an
> independent oracle per program , honest friction notes , zero
> warnings on BOTH compilers ( g++ 14.2 + clang 19.1.7 ) , sanitizers
> where they run on this box .

## the aggregate

| program | family ( the headers walked ) | facts | lib fixes | pinned-not-fixed |
|---|---|---|---|---|
| slotcar | allocs/ ( the arena family : alloc_ref , page_alloc_base , pool_alloc , blocks_alloc , bump , generic , null , pmr ) | 45/45 | 2 ( the page_alloc_base free-mask + stack-span + exactly-64 pair ) | 5 ( the default-upstream escape , the dangling-ref dtor , the wrong-allocator leak , the transposed-memset reading , the non-top pop split ) |
| dumbwaiter | threads/ ( atomic_ref , cx_atomic_ref , bit_mutex , big_mutext , mutex_ref , lock_guard ) | 43/43 | 1 ( the lock_guard declval noexcept ) | 5 ( the SFINAE-hostile try-form , the try_lock divergence , the rwlock RAII underflow , the payload clobber , the missing optional files ) |
| bakery | byte_str/ + formatting/ ( string , implace , views , hash , lazy , print , the formatters ) | 57/57 | 1 ( base.hpp -> optional_ref standalone include ) | 3 ( the vformatln newline loss , the implace_string wipe , the fixed-float strip divergence ) |
| observatory | uintN , uintdyn , mjz_uintconv , maths | 57/57 | 3 ( the self-resolving byteswap/bitswap members , the mjz_cos fwd-decl ) | 5 ( the consteval/runtime sin-cos disagreement , the zero-divisor exponent , the buggy-rn + has-bug corners , the unchecked-vs-0 error doubling ) |
| patchbay | aggregate_tuple , tuple , packings , optional_ref , releasers , traits | 43/43 | 1 ( aggregate_tuple -> traits standalone include ) | 11 ( the knob-ON hard errors , the empty-tuple , the narrowing/float-equal born-inside-lib , the unaligned AA , ... ) |
| aquarium | unordered_vector , ring , ccoro , outputs , id , lifetimes , memories | 45/45 | 0 | 5 ( the slot-id story , insert-is-insert-or-find , the ring origin , the ccoro pc convention , the mode-dependent relocatability ) |

**290/290 facts PASS , 0 failed** -- g++ 14.2 AND clang 19.1.7 , zero
warnings under the full strict flag set each ; ASAN/UBSAN clean where
the pair compiles ( gcc cannot compile -fsanitize=undefined through
string_abi.hpp -- a gcc constexpr interaction , documented in
bakery.md ) ; TSAN clean on the dumbwaiter threaded invariants .

## the run shape

- the aggregator : ` mjz_lib/test_users/all_users.hpp ` ->
  ` mjz::users_ns::run_test_users_suite ( ) ` -- SIX programs , one
  verdict . each usage header also stands alone ( include + call its
  run function ) .
- THE INCLUDE ORDER IS LOAD-BEARING ( the compile-order-knob findings ) :
  usage_patchbay.hpp rides FIRST ( its MJZ_aggregate_tuple_workaround
  define must precede the first aggregate_tuple.hpp pull -- uintN.hpp
  and range_formatters.hpp both include it ) ; the lifetimes trace pair
  ( MJZ_DO_DEBUG_COUT + MJZ_WITH_iostream ) rides at the aggregator
  top BEFORE any lib include ( the aquarium knob rule ) .
- the standalone-include discipline : every family header is reachable
  by its own relative path ( the no-I contract holds on the non-graph
  side too -- the two missing-include bugs the round paid prove it was
  never verified there before ) .

## the coverage story

- uvec_test.hpp ( the only prior non-graph gate ) is a BENCHMARK , not
  a gate -- zero semantic coverage existed for unordered_vector ; the
  aquarium program pinned the swap-and-pop contract , the interning ,
  the ring , the ccoro protocol , the lifetimes trace , the memories
  scratch -- none tested before .
- div_magic_test.hpp + the s13/s24 uint fuzz own the conversion corner ;
  observatory walked the UNcovered faces ( the big-number arithmetic ,
  the str<->int conversions , the whole of maths.hpp as values ) .
- the allocs family , the threads family , the tuple family , and the
  string family had NO test coverage at all on this tree -- the six
  programs are the first gates they have ever had .

## the honest verdicts ( the per-report conclusions )

- the allocs arena family : usable with every upstream pinned and every
  deallocate answer treated as "maybe" ( the wrong-allocator silent
  leak ) .
- the threads family : the atomic_ref design ( consteval illusion +
  runtime std ) is sound ; the try-family 's three different
  attempt-count loop shapes behind one signature are the trap .
- the string family : use the _fmt spellings ( the constexpr checker +
  cache ) ; the vformat runtime escape hatch loses newlines today .
- the big-number family : correct against the u128 oracle on every
  walked face ; the consteval/runtime split in maths.hpp hides two
  real disagreements ( sin/cos ) .
- the tuple family : aggregate_tuple is a protocol adapter whose public
  faces are hard errors on current compilers with the knob on -- its
  live value is the arity-explicit ladder + the std-tuple pass-throughs .
- the containers family : every answer matched the hand derivation
  first run -- the id story ( slot ids die in swap-and-pop , interning
  ids survive ) is the one contract the header must state .
