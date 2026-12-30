# dsu.hpp -- 16 main-born entries
### disjoint_set_union_t::get_range_size  ( dsu.hpp:39 )
- task: The logical element count n regardless of rank mode — sizes loops and validates indices.
- summary: `max(m_range_size, -m_range_size)` — |n|; the sign of `m_range_size` encodes the mode (positive = rank mode).
- contract: in: valid after `init`. out: n, the count `init` was called with.
- weaknesses: The sign-trick layout is documented only by the struct-head one-liner comment ('2x the size ... will give you ranking').

### disjoint_set_union_t::has_ranks  ( dsu.hpp:43 )
- task: Mode probe — tells whether unions run union-by-rank (storage was at least 2n at init) or blind linking.
- summary: `0 < m_range_size` — a positive sign means the rank half is active.
- contract: in: valid after init. out: true iff rank mode.
- weaknesses: None.

### disjoint_set_union_t::get_impl  ( dsu.hpp:44 )
- task: Raw word read into the packed `parent_then_rank` storage — parents at [0,n), ranks at [n,2n).
- summary: `*(begin(parent_then_rank) + intlen_t(i))`.
- contract: in: i < n for a parent word, i < 2n for a rank word — unchecked. out: the raw word.
- weaknesses: Unchecked — no assert on i.

### disjoint_set_union_t::set_impl  ( dsu.hpp:47 )
- task: Raw word write into the packed storage — the one primitive every mutating accessor rides.
- summary: `*(begin(parent_then_rank) + intlen_t(i)) = v`.
- contract: in: i within the packed layout's bounds — unchecked. out: the word written.
- weaknesses: Unchecked; writing a parent slot mid-find corrupts the forest silently.

### disjoint_set_union_t::get_parent  ( dsu.hpp:50 )
- task: Named parent read — the find chain's edge fetch.
- summary: `get_impl(i)` under the parent name.
- contract: in: i < n. out: node i's current parent id.
- weaknesses: Unchecked bounds.

### disjoint_set_union_t::get_rank  ( dsu.hpp:53 )
- task: Named rank read — the union-by-rank tie-breaker input.
- summary: 0 when rankless; else the back-half word at `get_range_size() + i`.
- contract: in: i < n. out: node i's rank, 0 in rankless mode.
- weaknesses: None material.

### disjoint_set_union_t::set_parent  ( dsu.hpp:58 )
- task: Named parent write — the linking and compression primitive.
- summary: `set_impl(i, parent)`.
- contract: in: i < n, parent a valid node id — unchecked. out: the parent slot updated.
- weaknesses: Unchecked; a parent value >= n poisons every later find.

### disjoint_set_union_t::set_rank  ( dsu.hpp:62 )
- task: Named rank write — bumps the union tie-breaker.
- summary: No-op when rankless; else writes the back half at `get_range_size() + i`.
- contract: in: i < n. out: the rank word updated iff rank mode.
- weaknesses: Silently drops the write in rankless mode — a caller bumping ranks there gets no signal.

### disjoint_set_union_t::init  ( dsu.hpp:67 )
- task: (Re)initializes n singleton sets over client storage — the entry point that also picks rank mode from capacity.
- summary: Asserts `range_size_ <= size(storage)` and `< uintlen_t(-1)>>1`; picks rank mode iff storage >= 2n (the sign of `m_range_size`); then parents self and ranks zero over [0,n) — in rank mode the loop's `set_rank(i,0)` zeroes the whole back half [n,2n).
- contract: in: storage words >= n (>= 2n to engage ranks — a 2n-1-word store silently runs rankless); the asserts are debug-level guards. out: parent(i) == i for i < n; the rank half zeroed iff rank mode; |m_range_size| == n; words past the used prefix untouched.
- weaknesses: Mode is chosen by storage capacity, not caller intent — 2n-1 words silently degrade to rankless; the guards are debug-level only.

### disjoint_set_union_t::find_no_cache_root  ( dsu.hpp:78 )
- task: Pure root query — walks the parent chain without mutating; the const half of find.
- summary: Walks to the self-parent root; the loop exits when `parent == exchange(root_node, parent)` — the exchange idiom reads, advances, and compares in one line.
- contract: in: child < n and a well-formed forest (junk parents poison the walk). out: child's root; no mutation — chains stay as they are.
- weaknesses: No compression of its own — repeated calls on deep chains stay deep unless paired with cache_root_of_found.

### disjoint_set_union_t::is_cache_root_of_found_valid  ( dsu.hpp:87 )
- task: Invariant predicate — validates a cached compression state, for tests and assertions.
- summary: `root_node == get_parent(child) && get_parent(root_node) == root_node` — child points straight at root and root is self-rooted.
- contract: in: node ids < n. out: true iff the (root, child) pair is coherent post-compression.
- weaknesses: Unused within the header — a test/assert helper living in the production substrate.

### disjoint_set_union_t::cache_root_of_found  ( dsu.hpp:91 )
- task: Full path compression — reparents every node on child's old chain to root_node; the mutator half of find.
- summary: Walks the chain setting each parent to `root_node`, stopping at the self-parent node; returns root_node.
- contract: in: root_node must actually be child's root — a garbage root silently corrupts the forest. out: every node on the old chain now points directly at root_node.
- weaknesses: No assert that root_node is a root — misuse corrupts silently.

### disjoint_set_union_t::find_and_cache_root  ( dsu.hpp:101 )
- task: The everyday find — returns child's root and compresses the path in one call.
- summary: `cache_root_of_found(find_no_cache_root(child), child)`.
- contract: in: child < n, well-formed forest. out: child's root; the walked path now points directly at it.
- weaknesses: None material.

### disjoint_set_union_t::find_and_unite_root  ( dsu.hpp:105 )
- task: The union operation — merges i's and j's sets iff distinct, returning whether a merge happened.
- summary: Finds both roots (compressed); equal returns false; else links by rank — lower rank under higher, a tie links j under i and bumps the new parent's rank (`rank_i + 1`).
- contract: in: i, j < n. out: true iff the two sets were distinct (and are now one); the rank invariant is preserved in rank mode.
- weaknesses: In rankless storage both ranks read 0 — every union ties and links j under i, building chains blindly; the assert-gated rankless variant is the honest tool there.

### disjoint_set_union_t::rankless_find_and_unite_root  ( dsu.hpp:130 )
- task: The storage-frugal union — n-word stores get merges too, at the cost of unranked linking.
- summary: Asserts `!has_ranks()`; finds both (compressed), links child under parent blindly, returns true iff distinct.
- contract: in: rankless mode; parent, child < n. out: true iff a merge happened.
- weaknesses: Blind linking can build long chains under adversarial orders — the accepted trade for n-word storage; the mode assert is debug-level.

### disjoint_set_union_t::is_united  ( dsu.hpp:142 )
- task: Same-set query — the DSU's membership test.
- summary: `find_and_cache_root(parent) == find_and_cache_root(child)`.
- contract: in: parent, child < n. out: true iff the two nodes share a root.
- weaknesses: A pure query is non-const — it compresses paths, so shared-observer use is unsafe.
