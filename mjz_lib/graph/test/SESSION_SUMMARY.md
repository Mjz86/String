# the session summary ( fix branch , 2026-12-19 , THE BROKEN-FACE-MIGRATION + UX-ROUND : the old renamer removed + the minijzc call sites fixed + the sixteen-agent UX fleet + the coverage refresh )

## the round record ( the author 's asks , all git-as-messenger mid-session )

- the asks : his 2d806e3 ( " maybe remove the broken one , fix all
  call sites in minijzc and give the fixed minijzc repo in a 7z ,
  also using contextless agents test the UX of the graph/*.hpp
  files and opt/*.hpp , the agents may not read the api from the
  test/.../*.hpp files " ) + his 4eb19b6 confirmation ( " the broken
  one is in opt , wich doesnt hamdled its suposedly supported non
  ssa " ) + his 04f91f0 ( " improving fuzz test covrage ,
  documentation and opt 's non author style things " ) + his
  a748ce2 ( " try to do everything in todo this session , also ,
  for the non pedantic issues the agents faced , fix them if they r
  easy to fix , typo for example " ) + his 45a0002 ( " make sure the
  UX agents test every api and functionality , senario and header " )
  -- five mid-session commits , each pulled + integrated the same
  hour .
- THE BROKEN ONE REMOVED : opt/ren.hpp 's build_copy_rename +
  resolve_capped ( the version-conflating rename the s94 round
  pinned -- 2265/26070 disagreements on ordered streams , ALL the
  capture-then-redefine class ; the face could not serve the
  non-SSA streams it supposedly supported ) . the file 's content is
  empty per the unreachable-file protocol ; the sole rename face is
  graph/ssa.hpp 's make_copy_rename ( the s94a value-table oracle
  carries it ) . the String-side call sites migrated : s65b retired
  with the old contract ( the round keeps s65a 's live-sites oracle )
  , s94a 's old-face differential retired ( the value-table oracle
  stays the hard pin ) .
- THE MINIJZC FIX ( the 7z delivered ) : the vendored clone re-synced
  to the String tip ; the three call sites migrated -- copyprop.hpp
  now rides gns::make_copy_rename ( the -1 kill keeps the original
  name , the crossed-cycle knot resolves structurally inside the
  kernel -- the seed-7406 hang class is gone by construction ) ,
  fz_ren re-pinned to the value-table oracle , unit_tests 17h
  re-pinned ( chains , the swap , the crossed 3-cycle [1,2,1] ,
  kills that propagate , junk dests , the redefinition-honesty
  shape ) . the gates per branch : main units 6497/0 + selftest
  208/0 + demo 206/0 + fuzz 200/0 + random-cfg 0 + fuzz-kernels 59
  components x 30000 seeds 0 fails + the vendored AES battery
  18028/0 ; lox units 46/0 + corpus 10/0 + the REPL smoke + the
  book 's exit codes 65/70 ; qhi --test 57/0 + --ltest 127/0 +
  --fuzz 2958/0 + --lfuzz 4370/0 . the whole minijzc repo ( incl
  .git + the vendor ) rides the 7z in the delivery dir (
  minijzc-fixed-c0d955e.7z , 1188 files , the archive test green ) .
- THE UX FLEET ( the 2d806e3 + 45a0002 asks PAID ) : sixteen
  contextless agents -- eight over the graph/*.hpp families , eight
  over ALL FIFTY-TWO opt/*.hpp headers + the aggregators -- each
  reading ONLY the public headers ( never the test trees ) ,
  writing a first-time-user usage per family and a UX report .
  the deliverables : mjz_lib/test_users/ux/ ( 16 usage headers +
  16 reports + the ux_all.hpp aggregator -- 1,082 checks , 0
  failed , the two-TU ODR probe green ) . the UX-purity rule held :
  no agent read a test tree ; the QUICKSTART 's absence ( the
  author 's own 9e57c9d move to graph/test/ ) was discovered
  independently by every agent .
- THE EASY FIXES ( the a748ce2 ask ) : the typo renames (
  make_forest_given_parents_inludes -> _includes , scc cacon ->
  canon , every call site ) ; optimize.hpp 's missing bijective
  include ( the lone-include wall , the third sighting ) ;
  basic_index_range_t re-exported into graph_ns ; the idf keep_idf
  clause + forwarder now spell the ( df_owner , frontier ) truth ;
  ssa_destruct 's copy_callback clause spells all six seats
  ( destination , source , edge , phi , var , sequence ) ; the
  escape.hpp short safe-row guard ( a missing row is all-unsafe ,
  the fail-closed posture ) ; the inv.hpp short in_loop-mask guard (
  past-end reads as outside , the family convention ) ; the csr
  inv-builder 's junk-target guards in BOTH loops ( the ASAN-caught
  OOB write the substrate agent found ) ; the transform_remap
  keep-none edge ( 0 nodes , not 1 ) ; the mst.hpp undirected-twin
  convention banner line . the EXPENSIVE ones skipped per the
  ruling : the placeholder-clause cures ( the format_* faces , the
  comparator defaults ) , the version_v defaulting sweep , the
  kernel-side mst divergence -- all recorded in TODO 's UX ledger
  as author-call items .
- THE COVERAGE REFRESH ( the 04f91f0 ask ) : the gcov spell over
  the fuzz corpus ( TWO 200-iteration seeds , 1.2M + 1.19M checks ,
  0 fails ) : 74 graph-lib files , 26,205 line-instances ,
  95.34 % ran ( was 95.21 % / 21,928 ) . the two coverage fixes :
  alias.hpp 63.64 % -> 87.50 % ( the all-none single table left the
  phi arm dark -- the caller-seeded table + the junk-def draw + the
  topological draw ; the lesson : a per-def fixpoint verification
  is only an oracle when the def graph HAS a fixpoint , random
  cyclic defs oscillate and the guard exits mid-state ) and
  sccp.hpp 82.35 % -> 100 % ( the meet table 's two value pools
  were DISJOINT -- the equal arm never fired ; the pools now share
  a value ) . the standing dark map rides COVERAGE.md .
- the gates : the strict clang-19 aggregate 0/0 ( re-run after every
  lib edit ) , the battery 15 suites 0 failed , the fuzz windows
  green on five seeds ( 4242/777/99/424242/31337 , ~6M checks 0
  fails ) , the users suite 6/6 , the ux suite 16/0 , the aes TU
  1000 iterations 18028/0 . g++ 14.2 still OOMs the aggregate TU (
  the standing state ) .
- the delivery : the commits ( the removal , the UX round + easy
  fixes , the coverage round ) + the fetch loop ( answered his five
  mid-session commits : pulled , inspected , integrated , re-gated )
  + the 7z archives ( the String repo + the fixed minijzc repo in
  the delivery dir ) + one last loop check .

## the UX fleet 's verdict ( one screen -- the full reports live in mjz_lib/test_users/ux/reports/ )

| family | faces | the sharpest finding |
|---|---|---|
| substrate ( base + csr ) | 30 + 96 checks | map_make_basic_inv_forest_edges_data OOB on junk targets ( ASAN-proven -- the guard landed ) ; compress_nodes keep-none = 1 not 0 ( fixed ) |
| ordering ( toposort + scc ) | 21 faces | the sequenced-components return packing is body-only knowledge ; wave_exit precedes wave_entry in the 16-callback face |
| dominance ( dom + idf ) | 19 faces | keep_idf 's clause names lied ( inverted vs the real pair -- fixed ) ; the _scc_condensed input shape is stated nowhere |
| loops ( loop + cd ) | 34 checks | the dominance-interval encoding is undiscoverable from loop.hpp itself ( base.hpp + search.hpp producers only ) |
| ssa ( ssa + ssa_destruct ) | 27 faces | ssa_destruct 's copy_callback clause misdescribed the 6-arg call ( fixed ) ; rename_ssa 's 17-param + 14-callback face is the hardest call in the lib |
| queries ( deps family + algo ) | 159 checks | format_* faces undrivable ( the span formatting gap ) ; the naming traps ( make_edge 's child = the dependent ) |
| traversal ( search + reach + dijkstra + dsu ) | 34 faces | the dijkstra distance-vector layout is pure reverse-engineering ; A* is spelled calculate_A_start_path |
| color_misc ( color + dot + bijective ) | 26 checks | the dot output string took 4 attempts to consume ; the in-place reorders silently consume the map |
| opt analysis ( base..schedule ) | 56 checks | the MII callbacks key by global flat edge id ; the interference rows use the BEGIN-only canon |
| opt cfg ( cfg..apply ) | 71 checks | the two-namespace reach ( opt_ns vs graph_ns ) ; the marks_t template-arg-before-deducible trap |
| opt memory ( alias..use_lists ) | 38 checks | the `const auto&` + requires-only typing makes bodies the real docs ; a real SIGSEGV on the short safe-row table ( fixed ) |
| opt abstract ( interval..divcert ) | 85 checks | the solve_forward callback contract is prose-only ; the opt_ns namespaces ( iv_ns etc ) do not exist |
| opt control ( route..vn ) | 66 checks | the transposable same-shaped mask params compile then misbehave ; the version NTTP deduced everywhere here |
| opt graphs ( mst..edge ) | 104 checks | mst 's silence on row symmetry ( prim 7 vs kruskal 6 on one-arc rows -- the banner line landed ) ; the per-face weight-sign rules |
| opt layout ( semicolor..bits ) | 43 checks | the undirected-twin double-edge trap ; the uintN_t explicit-only friction |
| opt ssa ( ssa_opt..aggregators ) | 97 checks | optimize.hpp 's missing bijective include ( fixed ) ; run_constant_propagation SIGSEGVs on the empty-forest shape ; ren.hpp 's emptiness recorded |
