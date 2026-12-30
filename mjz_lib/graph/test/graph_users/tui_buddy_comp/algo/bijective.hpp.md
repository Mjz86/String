# bijective.hpp -- 6 main-born entries
### original_order_transform<version_v>  ( bijective.hpp:34 )
- task: Turns an index-keyed table into a lazy transform closure: applied to any index stream, it reads `transform_range[i]` — permutation application without allocating.
- summary: Returns a `views::transform` adaptor closure whose lambda owns the range (moved-in for rvalues, copied for lvalues); each element access is one random-access subscript.
- contract: in: an `index_range_of_c` range; the lambda body additionally subscripts it, so instantiation requires `operator[]` even though the concept does not — non-subscriptable ranges fail late, in the body. out: a closure awaiting an index range of `uintlen_t`; lifetime is self-contained (value capture), element validity tracks the captured range.
- weaknesses: Constraint gap: the concept admits ranges that then hard-error at element access; the moved-in temporary capture is safe but subtle to read.

### optimize_transformer_ordering<version_v>  ( bijective.hpp:42 )
- task: Argsort: orders the ids [0..sz) ascending by the key `index_transformer` assigns — gives layout/scheduling passes the permutation to feed the reorder family.
- summary: Sorts the identity vector with the callback as projection; the requires-clause pins the callback shape (`{ index_transformer(+index) } noexcept`).
- contract: in: sz and a callback invocable on `uintlen_t`, `noexcept`, returning a `std::ranges::less`-comparable key — comparability is checked by the sort, not the clause. out: a vector of sz distinct ids sorted ascending by key.
- weaknesses: Keys recompute per comparison — O(n log n) callback calls, precompute keys when the callback is expensive; the sort is unstable, equal keys interleave in unspecified order.

### make_reorder_bijective_transform_indices<version_v>  ( bijective.hpp:57 )
- task: Allocating gather: materializes the permuted copy `data[map[i]]` — for callers that need the reordered sequence while the source survives.
- summary: `ret[i] = *(data + map[i])` built as a transform view copied through `back_inserter`; returns `std::vector<iter_value_t<it_t>>`.
- contract: in: `map` a `usable_index_range_c` (random-access, sized, `uintlen_t` values) and `data` a random-access iterator; map values must be valid offsets into data — unchecked, junk reads OOB. out: a vector sized `size(map)` holding `*(data + map[i])`; source data untouched.
- weaknesses: map is sized, so an exact `reserve(size(map))` was available but unused — the copy rides logarithmic reallocation churn; the name is verbose.

### make_reorder_inv_bijective_transform_indices<version_v>  ( bijective.hpp:74 )
- task: Allocating gather by the inverse permutation — materializes `data[inv(map)[i]]` when only the forward map was computed.
- summary: One line: `make_reorder_bijective_transform_indices(range_bijective_inv(map), data)`.
- contract: in: map a true bijection over [0,n) — holes (`uintlen_t(-1)`) survive into the inverse as -1 slots and then dereference `data + uintlen_t(-1)` (OOB); data a random-access iterator over at least n elements. out: a vector with the inverse-permuted sequence, size `size(map)`.
- weaknesses: No hole tolerance: unlike `range_bijective_inv` alone (holes stay holes), this twin dereferences them out of bounds.

### reorder_range_bijective_transform_indices  ( bijective.hpp:83 )
- task: In-place gather — rewrites `data` so `data'[i] = data[map[i]]` with zero allocation; for physically permuting storage once the map is known.
- summary: Cycle chasing: a moved-out `first` holds each cycle head's displaced element; the chase moves elements backward along the cycle and rewrites every visited slot `map[old_i] = old_i`; fixed points are skipped.
- contract: in: map a mutable index range holding a bijection of [0,n) onto itself — junk, repeats, or `-1` entries loop forever or read/write OOB; data a random-access iterator addressing at least n elements; map and data in distinct storage (aliasing corrupts the chase). out: `data'[i] == data[map[i]]` for all i; map destroyed — rewritten to the identity; O(1) extra space.
- weaknesses: Destroys the map (identity rewrite) — a mutation cost documented nowhere in the signature or comments; a non-bijective map (junk `-1`, out-of-range, duplicates) hangs the chase or goes OOB.

### reorder_range_bijective_transform_iterators  ( bijective.hpp:105 )
- task: The same in-place gather for iterator-addressed storage: `map` holds absolute iterators and `beginning` is the base — permutes pointee sequences that have no index operator.
- summary: Identical cycle-chase, but offsets are computed as `*(bg + old_i) - beginning` and map slots are rewritten to `old_i + beginning`.
- contract: in: map a random-access range whose value type is a random-access iterator into the same sequence as `beginning`, holding exactly `beginning + p(i)` for a bijection p — a non-bijective map loops or goes OOB; map storage must not alias the permuted sequence. out: pointees gathered (`*(beginning+i)' == *(beginning + p(i))`); map rewritten to identity offsets (`beginning + i` at slot i); O(1) extra.
- weaknesses: No `version_v` template parameter — off-canon signature for this lib; near-line-for-line duplicate of the indices kernel (a projection or one templated kernel could serve both); same undocumented map-destruction contract.
