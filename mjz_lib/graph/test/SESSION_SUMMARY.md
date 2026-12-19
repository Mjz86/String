# the session summary ( fix branch , 2026-12-19 , THE NEW-COMPONENTS-FUZZ round : the two e4644fa faces fuzzed + his copy-prop question answered + the background-kill pitfall landed )

## the round record ( the author 's asks , both mid-session messengers answered )

- the asks : his e727fcb + 1d333b1 ( " why dont the new components
  have fuzzers? like the renamer , also see where they differ from
  their original " -- the 1d333b1 collect also added the -1 clamp on
  the kill answers , narrowing the result domain back to
  [ 0 , var_count ) u { -1 } ) + his 1467f77 ( " is the make_copy_rename
  actually correct ? like does it do copy prop well ? " ) + his c2eef5b
  ( the pitfall ask : the background-process kill , this box 's own
  discovery , confirmed + recorded in IMPORTANT.md ) .
- THE s94 ROUND ( the e727fcb/1d333b1 ask PAID ) :
  graph_fuzz/ssa/s94_copy_rename_live_defs.hpp -- the first in-tree
  fuzz of BOTH faces , wired appended ( the include alphabetical ,
  the call at the stream 's tail , the s01-s93 draws unchanged ) :
  - s94a make_copy_rename : the value-table interpreter ( an
    original-var id or the kill , -1 ; every pair copies the source 's
    CURRENT value -- the capture-time anchoring pinned by
    construction , no slot machine in the oracle ) + the
    single-version differential vs opt/ren.hpp 's build_copy_rename
    ( junk-free streams with no capture-then-redefine pair MUST
    answer identically -- the agreement domain the e4644fa review
    recorded , now a hard oracle ; the disagreement classes stay
    outside the hard domain ) .
  - s94b calculate_live_defs : the brute BFS closure over random
    def-use rows ( duplicates , self loops , junk row entries , junk
    roots -- dropped exactly as the kernel 's guards do ) + the
    identity-bridge differential vs opt/mark.hpp 's
    calculate_live_sites ( the promotion probe in-tree : the same
    bipartite tables feed the opt face directly and the graph face
    through each site 's arg-def rows , the answers agree on every
    site ) + the degenerate shapes ( the empty forest , the lone
    node , the all-junk roots ) on the same lambda .
- HIS 1467f77 COPY-PROP QUESTION , ANSWERED : the face IS correct copy
  propagation -- the value-table differential ( 500 iterations , two
  seeds , ~3M checks green ) proves the semantics . the probe 's
  shapes : chains collapse fully ( c:=a; d:=c answers d->a ) , swaps
  keep each side 's own value ( a:=b; b:=a answers b->b ) , kills
  PROPAGATE ( a:=junk; c:=a answers c->-1 -- the old face is blind
  to junk pairs ) , and a var re-defined between two captures answers
  the RIGHT one per capture ( a:=b; b:=c; d:=b : old rewires a->c ,
  the honest answer is a->b -- the conflation visible as old
  [ 2,2,2,2 ] vs new [ 1,2,2,2 ] ) . the verdict rides the ALGO.md
  entry 's verified line .
- THE GATE REPAIR this round : all_users.hpp 's patchbay-FIRST order --
  the previous session 's fix only landed as the COMMENT upstream (
  the 4b616e9 squash kept the marker , the reorder itself was lost ) ,
  and the users gate died on aggregate_ns_ exactly as recorded .
  THE ROOT CAUSE FOUND : the reorder was eaten by clang-format 's
  INCLUDE SORTING ( the LLVM style re-sorted patchbay back to the
  middle between the edit and the commit -- the same thing happened
  to this session 's first reorder until the guard went in ) . the
  reorder restored BEHIND the ` // clang-format off/on ` guard ( the
  format pass can never eat it again ) ; the suite green again ; the
  trap rides IMPORTANT.md 's pitfalls ( THE FORMAT-SORT EATS
  LOAD-BEARING INCLUDES ) .
- THE BACKGROUND-PROCESS KILL ( this box 's own trap , his c2eef5b ) :
  this sandbox kills background processes between tool calls ( the
  nohup gates chain vanished with no log , the long fuzz stopped
  ~650 iters in ) -- the entry is in IMPORTANT.md 's pitfalls now ,
  the rule : launch + wait INSIDE one tool call with a generous
  timeout .
- the gates : the strict fuzz aggregate TU zero-warning under
  clang-19 ( 0/0 ) , the fuzz windows 200+300+120 iterations across
  three seeds ~3.7M checks 0 fails ( plus the killed long window 's
  ~650 green iters ) , the graph battery 15 suites 0 failed , the
  users suite 6/6 programs 0 failed ( after the reorder ) , the aes
  TU 1000 iterations 18028 checks 0 fails ( the -fconstexpr-steps
  flag is load-bearing : without it the KAT static_assert dies on
  the step limit ) . g++ 14.2 still OOMs the aggregate TU ( the
  standing state , unchanged ) .
- the riders : the TODO hygiene -- 14 paid [ x ] items pruned per the
  paid-leaves-the-list discipline ( the records live in the round
  records + the ALGO entries ) ; the head item 's dead archive-probe
  references re-pointed at the in-tree s94 round ; TESTS.md gains
  the s94 round + the map rows ; the two faces ' ALGO.md entries
  carry the s94 verified lines .
- the delivery : the commit + the fetch loop ( answered his two
  mid-session commits : pulled , inspected , integrated ) + the 7z
  archive ( everything incl .git ) in the delivery dir ; NO push
  credentials ( the archive is the vehicle ) .

## where the two faces differ from their originals ( the 1d333b1 answer , one screen )

| shape | build_copy_rename ( old ) | make_copy_rename ( new ) |
|---|---|---|
| rename discipline | latest-transitive walk over the final map | capture-time anchoring ( per-def slots ) |
| a var re-defined between captures | rewires history ( a:=b; b:=c -> a answers c ) | the honest per-capture answer ( a answers b ) |
| junk src ( a:=junk ) | pair skipped , dest keeps its old value | a kill : dest answers -1 ( the clamp ) |
| kill propagation ( a:=junk; c:=a ) | c answers a 's pre-kill value | c answers -1 |
| junk dest | skipped | skipped ( the seam the author flagged ) |
| chains | collapsed ( resolve_capped ) | collapsed ( the DSU root ) |
| answers ' domain | var ids only ( none_v = keep your name ) | var ids or -1 ( a kill is an answer ) |
| hard agreement | the two agree exactly on junk-free streams with no capture-then-redefine pair ( fuzzed hard in s94a ) | same |
