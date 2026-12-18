# the session summary ( fix branch , 2026-12-18 , the typo round + the scope rulings + THE DIVERSE-USER round : eight non-toposort usages )

## the round record ( the typo round + the author 's scope rulings + the diverse round )

- the asks : the user 's session ask ( " fix the typos and try agents
  again but with diverse tasks , not just toposort " ) , then the
  author 's five mid-session task commits ( 24d7d45 " fix typos that
  the agents complianed about u may fix canon " , 1fc5a72 the
  basic_forest_t musing -- " basic_csr_t ?? thats kinda more cryptic "
  , no rename , the meh verdict ; 29700b7 " leave the non graph lib
  to have its typos , the string stuff and other things are more
  vendored " ; cfb27df " for excample all macro " ; 6e4bf11
  " prefarable only graph/* file/folder edits " ) .
- THE TYPO ROUND ( paid twice -- wide first , scoped after ) : the
  first pass swept 124 word families tree-wide ( the 31ea88a sweep 's
  misses + the dictionary pass : indexies -> indices , teranary ->
  ternary , condenced -> condensed , dgree , dependancy , wight ,
  avalible , speculitive , raidex , refrence , litteral , initilize ,
  devide/devision , propgate , ascci-ns , Lmabda , exeptions ,
  heap_strotage , distance_metic_ , immediate_dominatorsr , tighest ,
  the macros THREASHOLD/DEGUG/LIKELYHOD/ASSUMBTION_EXPRESION , three
  file renames -- all_macros / choose_include_macro_ /
  formatted_stream , ~90 prose families ) . THEN the author 's rulings
  arrived mid-session and the scope was CORRECTED : the whole
  non-graph tree reverted byte-for-byte ( the vendored String side
  keeps its spellings -- his 29700b7/cfb27df/6e4bf11 word ) , the
  graph/* slice KEPT ( the agents ' complained typos -- dgree ,
  speculitive , sucsuss , sequencal-family docs , the ssa _condenced
  family , the deps/stated prose ) , the three file renames UNDONE ,
  the cross-boundary call sites restored to the vendored spellings (
  bit_branchless_teranary in the deps family , litteral_ns , the
  devide/devision faces in div_magic/instantiate/s24 ) . the 1fc5a72
  read : basic_forest_t stands , no rename .
- THE DIVERSE ROUND ( the main ask ) : eight MORE contextless agents
  , eight DIFFERENT algorithm families , ZERO toposort -- roadnet (
  dijkstra : the events kernel 's early exit + A* ) , islands ( dsu :
  ranked + rankless + a COMPILE-TIME replay -- the DSU is fully
  constexpr ) , exams ( coloring : greedy + custom order + chordal
  + the timeline interval face ) , oncall ( matching : BOTH bipartite
  engines + König cover + a backtracking oracle ) , fiber ( mst :
  ALL THREE engines + the weighted-pick events + a 2^11 oracle ) ,
  shipnet ( flow : max-flow + min-cut duality pinned twice + a
  32-cut brute ) , mailroute ( euler : circuit + the ok=false
  contract + the undirected path , exact hand-traced tours ) ,
  backbone ( biconnect : bridges + articulation vs removal oracles )
  . ALL EIGHT compiled -Wall -Wextra clean first-attempt-or-fast ,
  ran exit 0 , 159/159 pinned facts PASS , all eight would use it
  again . the battery suite is now SIXTEEN usages ( graph_users.hpp )
  .
- THE DIVERSE ROUND 'S BITES ( the honest ledger ) : ONE library
  compile bug PAID ( matching.hpp used none_v 30 times without
  including opt/base.hpp -- the standalone TU died inside the lib ;
  the include added + verified ) ; ONE doc gap PAID ( the opt_ns
  preamble line -- 5/8 users hit the namespace wall ; the QUICKSTART
  now states it ) ; the recurring caller-only asks logged in TODO.md
  ( the undirected mirror convention , the {start,length} interval
  type , basic_index_range_t 's missing default , the DSU
  component-count face , is_canon_graph 's parallel-arc note , the
  dijkstra weight builder ) .
- the gates : the strict face 0 diagnostics ( twice : the wide round
  , the scoped round -- the -O2 cc1plus oom taught the -O1 solo
  spelling ) ; the one-call pipeline green three times ( the typo
  round 355002/0 + div magic 1319414/0 , the scope-corrected tree the
  same , the diverse-round final with all 16 usages wired ) ; the
  16-usage TU zero warnings + the 16-suite run all verified ; the
  author 's own tests/main.cpp compiled clean mid-round ( the
  -fconstexpr-ops-limit gcc spelling ) .

## the round record ( the 5896cfe collect + the eight-user round + the 1952f6b review )

- the asks : the author 's 5896cfe task ( " make many parralell agents
  write many diffrent real world usages like maybe 8 diffrent ones " ,
  carrying his own concern fixes : the deps-family + toposort + the
  bijection-twin renames , the new csr faces -- canonicalize /
  graphize / the predicate family / get_row_of / the filtered builders
  / the shrink hook , the scc canonicalize now riding the member , the
  graph_user reformat ) , the user 's session asks ( " i never really
  asked for a 'MJZ_MAIN' style ??" -- the agents were directed with
  NO main-style convention imposed , the TODO item retired ;
  " doc the changes i made " ; " make sure it compiles and fix " ;
  " then test it 's UX " ) , and the mid-session 1952f6b ( " r these ok
  fixes " -- the shrink hook call + the is_graph loop , BOTH correct ,
  reviewed + taken verbatim over the same-bug local fixes ) .
- THE INTEGRATION : the local 4-session commits were already squashed
  into the author 's 5896cfe ( verified : the tuple face + the
  renames + the fuzz corpus all present ) -- the branch reset onto it
  , his tree + fixes kept , nothing of the local work lost . the
  session-start fetch answered 5896cfe ; the pre-commit fetch
  answered 1952f6b ( the mid-session-commit pattern again ) ; the
  post-commit fetches answered nothing .
- THE AUTHOR 'S CHANGES DOCED ( the " doc the changes i made " ask ) :
  ALGO.md gained the new-face entries ( index_range_shrink_to_impl_ '
  four-face ladder , is_graph / is_canon_graph /
  is_sorted_unique_graph -- the less_equal strictness trick stated ,
  get_row_of , canonicalize / graphize -- the lazy-view + write-cursor
  compaction with the read-before-write ordering , the filtered
  builder family ) ; the line refs re-anchored over the struct
  reshuffle ; the *_query / toposort renames carried through ALGO.md +
  TESTS.md tree-wide ; the scc_analysis_t + make_condensation_dag
  entries now speak the one-line forward to the csr member ; the
  partial_node_order determinism note ( the author 's own ) kept .
- THE COMPILE-AND-FIX GATES ( the " make sure it compiles and fix "
  ask ) : the author 's draft carried the two breaks his 1952f6b then
  fixed ( the shrink hook 's missing obj in the call , the is_graph
  iterator cast ) -- both verified , his versions taken ; the new
  faces scratch ( all four shrink-hook faces + the predicate family +
  the compaction pair + the filtered family + the span-backed
  storage + the scc member , correctness-checked , ASan-clean ) ; the
  s90 fuzz round wired ( the dirty-draw oracles , the brute predicate
  scans , the degenerate shapes , the per-face filtered builders ) ;
  the dead s85_scc_analisis_round.hpp emptied ( the unreachable-file
  protocol ) .
- THE EIGHT-USER ROUND ( the 5896cfe task , the " test it 's UX " ask )
  : EIGHT contextless agents ( no session context , direction only ,
  the scenario + the box facts + the two-file contract + the honesty
  rules -- NO main-style convention imposed ) each wrote ONE
  real-world usage as a first-time user -- the package manager , the
  CI orchestrator ( riding the EVENTS face unprompted ) , the social
  network ( the order face + the undirected mirror + canonicalize ) ,
  the deadlock monitor ( scc_analysis 's cycle bit as the deadlock
  predicate ) , the spreadsheet ( the sparse-id builder ) , the git
  DAG ( can_reach cross-checked 144 pairs ) , the blast radius ( the
  dominator face as the SPOF chain ) , the curriculum ( the negated
  wave semester encoding ) . ALL EIGHT : compiled clean at
  -Wall -Wextra , ran exit 0 , self-verified every pinned fact ,
  shipped honest UX reports ( graph_users/reports/*.md + the
  summary.md aggregate ) . three shipped compile-time KATs
  ( static_assert 'd whole solver chains ) .
- THE INTEGRATION OF THE EIGHT : the graph_users.hpp battery suite
  ( all eight entries , one suite ) wired into alllib.hpp ( the
  battery now 15 suites ) ; the ODR probe ( the two-TU link ) caught
  the one thing every agent missed ( non-inline definitions in a
  header -- curriculum 's five + pkgmgr 's entry , all inlined ) ; the
  one strict-face diagnostic ( an unused named parameter ) fixed .
- THE UX VERDICT ( summary.md ) : all eight would use it again ; the
  convergent friction : NO entry document ( 8/8 -- the quickstart ask
  ) , the scalar-namespace split ( 4/8 hard errors ) , the noexcept
  concept wall ( 4/8 ) , the return-layout contracts living only in
  the catalog ( 5/8 ) , the name tax ( 6/8 ) ; the NEW library-side
  footguns ( each a real bite , each in TODO.md now ) : the .range ( )
  LIFETIME TRAP ( a temporary 's views capture this -- the round 's
  only SIGABRT ) , the multi-seed BFS levels reading " the first
  seed 's drain " , make_forest_given_parents ' -1-root OOB ( the
  _inludes variant is the guarded one ) , the version_v footgun pair
  . the convergent wins : constexpr everything ( 3 compile-time KATs )
  , the requires-clause contracts ( " best contract spelling I 've
  seen in header-only C++ " ) , scc_analysis_t by name ( 3/8 ) , one
  idiom everywhere , zero warnings tree-wide .
- THE TRIAGE ROUND ( the mid-session 26df7df / e35025c / b39eb3c
  asks , answered after the eight-user round ) : the PEDANTRY AUDIT
  ( summary.md 's new section ) separates the REAL bites ( the
  .range ( ) lifetime trap , the multi-seed BFS first-seed-drain
  levels , the -1-root OOB face pair , the scalar split , the two
  missing defaults , the missing entry doc -- six of the whole
  round ) from the vocabulary discomfort a glance + the catalog
  resolves ( the name-tax asks RETIRED per the author 's e35025c
  ruling -- base.hpp / basic_forest_t are fine names , no name
  changed ) . the SIMPLE ones PAID ( the b39eb3c ask ) : the scalar
  re-export block at graph_ns 's head ( base.hpp -- 4/8 first-TU
  hard errors gone , using namespace mjz::graph_ns now sufficient )
  , the defaulted version_v on traversal_result_t + scc_analysis_t
  ( the <> spelling works ) , mjz_lib/graph/QUICKSTART.md ( the 8/8
  ask -- the 40-line entry doc , its three examples compile-and-run
  verified by a probe TU ) , the catalog notes for the three real
  traps ( the range entry sharpened , the BFS entry states the
  multi-seed semantics , the parents entry names the guarded face ) .
  the gates re-run green : the strict face 0 diagnostics , the
  pipeline green ( 15 suites 0 failed , 4 windows x 60 iters clean )
  . the mid-session rebase note : his three task commits landed on
  the OLD base ( the reset-then-rebase dance -- the session commits
  rebased onto his tip , nothing lost ) .
- the gates this round: the strict face 0 diagnostics (three times --
  the integration commit, the eight-user wiring, and the triage
  round's lib changes); the one-call
  pipeline green THREE times ( the s90 round : 60 iters , 355002
  checks / 0 fails , div magic 1319414 / 0 ; the graph_users suite
  wired : battery + 4 windows clean ) ; the new-faces scratch
  ASan-clean ; the eight-usages harness TU exit 0 ; the two-TU ODR
  probe clean ; this box : NO clang ( g++ 14.2 only ) .

# the PRIOR-session records follow ( fix branch , 2026-12-18 , the 31ea88a task round : the typo sweep + the sized-range clause + the tuple face + the none_v canonicalization + the default version_v family , then the CONTEXTLESS user-experience redo , then the 53b628a comment ruling )

## the round record ( the 31ea88a task round + the contextless user redo + the 53b628a ruling )

- the asks : the author 's 31ea88a task list ( the typo sweep , THE
  SIZED-RANGE TRAP , the pair/tuple wrapper , the none_v
  canonicalization , the count_zero_sized_headers naming review , the
  defaulted version_v family ) , the user 's session ask ( " redo the
  user experience test with a contextless subagent , with direction ,
  and also pull the changes and doc the new functions before that ,
  and do the task in the commit " ) , and the mid-session 53b628a
  ruling ( comment-minimalism in the lib files ) .
- THE TYPO SWEEP : 70 identifier families renamed tree-wide (
  treversal -> traversal , immidiate -> immediate , analisis ->
  analysis , dependant -> dependent , ordenal -> ordinal , dumy ->
  dummy , pram_callack -> param_callback , plese -> please , entact ->
  intact , bumbp -> bump , begining -> beginning , the prose typos in
  the docs ) . `cacon` KEPT -- the author 's own main-branch coinage ,
  never expanded anywhere , its expansion is his call . the one rider
  outside the folder : versions.hpp `beginning ( )` ( the bdeps call
  site forced it ) . one fuzz file renamed ( s85_scc_analysis_round ) .
- THE SIZED-RANGE TRAP PAID : both liveness adapters state the
  `.size ( )` contract in a trailing requires-clause at the signature
  ( `{ succs_rows.size ( ) } -> std::convertible_to<uintlen_t> ;` ) --
  the C-array-of-rows caller now fails the constraint at the call site
  instead of dying inside the kernel .
- THE TUPLE FACE : `calculate_graph_sequenced_components_tuple` -- the
  plain pair 's packed arena answered as its named regions + the wave
  count ( the waves , the complemented map , the topological order ) ,
  structured-bindable , the topo_sequenced composite 's own pattern .
  the wrapper verified on a hand shape ( the cyclic pair 's negated
  waves , the complemented map , the row order , the count ) .
- THE none_v CANONICALIZATION : one definition in opt ( base.hpp ) --
  the matching free_v family ( 5 locals + blossom_free_v ) , route 's
  alias and distances ' struct-local duplicate all ride it .
- THE DEFAULT version_v FAMILY : `= version_t { }` on every no-CSR face
  ( 79 templates , the concept-constrained shapes included : the
  bijective family , the interval factory , color_timeline , the
  pressure profile , the trivial-phi face ) ; the apply twin left
  alone ( its unversioned sibling owns the no-angle-bracket call --
  defaulting it made the call ambiguous , reverted ) .
- THE NAMING REVIEW : emit_the_empty_loop_for_non_header_block
  ADOPTED ( it states its true branch at the signature ) -- the
  riders + the catalog updated .
- THE CONTEXTLESS USER REDO ( the user 's ask ) : a fresh agent with
  NO session context , direction only ( the author 's asks verbatim +
  the box facts + the two-file contract + the honesty rules -- no API
  hints , the meta docs and the old user forbidden ) . it built
  MINI-NINJA ( a tiny build planner : the cycle report via the
  author 's make_condensation_dag + the order face , the buildable
  order with the none_v blocked slots , the parallel waves , the
  touch-rebuild closure -- every fact static_assert 'd in the
  constexpr twin ) and its honest 9-item friction report ( the
  namespace scavenger hunt , the sentinel-padded rows accepted then
  detonating later , the -1 TAIL-positional padding , the MJZ_MAIN
  precedent gap , the deps-family name trap , the named-ids-not-names
  dashed expectation , the vocabulary decoding tax , the compile-time
  split ) -- verdict : trustworthy kernels , punishing
  discoverability ; the catalog does the missing banners ' job . THE
  OUTSIDE VALIDATION : the fresh user rode the new faces UNPROMPTED
  ( make_basic_forest without the angle brackets ,
  make_condensation_dag , three_way_compare_order ) -- the 31ea88a
  fixes work from the outside . the outside confirmations live in
  TODO.md 's action items .
- THE 53b628a RULING ( mid-session , the loop caught it ) : comment
  minimalism in the graph lib files -- the name states it , the
  requires-clause states the contract , ALGO.md carries the catalog .
  the comments this round had added ( the sized-range notes , the
  tuple-face banner , the apply twin note ) trimmed the same hour ;
  the pitfall recorded in IMPORTANT.md .
- the gates : the strict face 0 diagnostics twice ( after the task
  round , after the trim ) ; the one-call pipeline green twice ( 3
  iters , 18436 checks / 0 fails , div magic 63387 / 0 ; then 8 iters ,
  47592 / 0 , div magic 177788 / 0 with the fresh user wired ) ; the
  fresh user 's standalone TU exit 0 ( all facts verified compile time
  + runtime ) ; the loop quiet after the 53b628a integration + the
  trim ( rebase onto the ruling , the re-fetch answered nothing ) .

## the round record ( the quality-comparison round -- the 8a08e8f ask , the 2272a84 + 0ac0632 collects answered mid-session )

- the ask : the author 's 8a08e8f line -- " good job integrating ! ,
  now i want u to compare the quality of opt/* vs graph " -- and TWO
  mid-session collects ( 2272a84 : " also make a simple user of the
  graph lib , using the things in their context , and saying how the
  experience went " ; 0ac0632 : " put it in graph test as a header
  instead of next to main.cpp , tho like fuzz headers it can have
  main-like funcs " ) .
- THE COMPARISON ( mjz_lib/graph/test/OPT_VS_GRAPH.md ) : read off
  the ALGO.md catalog ( 350 rated root entries vs 204 opt entries )
  plus a mechanical whole-tree scan of all 78 headers . the headline :
  root 78.0 % canon vs opt 73.5 % -- but the root number averages two
  layers : the author 's SUBSTRATE runs 94.1 % canon ( the real bar )
  while the author 's own APPLICATION layer runs 50.0 % ( the deps
  family 0-71 % , reach 's monolith , optimize 's zero comments ) ;
  judged layer-honestly the opt family ( all application-layer ) sits
  23 points ABOVE the author 's own application half and 20 under
  the substrate bar . the mechanical voice gaps named per-kloc :
  version_v 2.1x thinner , MJZ_CX 3.9x , noexcept 2.6x ,
  requires-clauses 1.8x thinner , push_back 2.4x denser / reserve
  3.6x sparser , comment lines 10x DENSER ( the opt docs win ) . the
  six named opt gaps ( kernel-reuse six -- layout 's DFS , ai 's
  worklist , alias 's topo , schedule 's heap , ren 's twin resolve ,
  vn 's keyed table ; the version_v four ; the requires-clause gap ;
  the allocation gap ; the junk-contract gap ; the edge-identity
  relapse pair shape/split ) all already live in TODO.md 's ledger --
  the comparison added NOTHING new there ( it is the aggregate view ,
  not a todo list ) .
- THE SIMPLE USER ( mjz_lib/graph/test/graph_user.hpp +
  graph_user_report.md -- born as tests/graph_user.cpp , re-seated
  per the 0ac0632 ask : a header in graph test , the fuzz-header
  pattern -- the plain-call run_graph_user face + the main-like
  graph_user_main twin ( MJZ_MAIN glue ) ; the battery rides the
  quiet face as the " graph_user " suite , wired into
  test/alllib.hpp ) : a tiny compiler backend over one hardcoded
  while-loop function
  -- make_basic_forest + make_inv , the dominator chain
  ( from_entry -> forest -> intervals -> natural loops ) , the cacon
  SCC analysis , the condensation 's acyclic waves ( the emission
  plan ) , opt_ns block liveness + interference rows , color_graph_
  greedy ( 5 registers needed , budget 4 , one spill -- the 5-clique
  is real ) . the whole pipeline is constexpr : the static_assert
  twin pins the idoms / 3 sccs / 1 loop / live-in sets and the
  compiler re-runs it every build ; the runtime prints the compile
  report . the experience report carries the honest friction list :
  the version spelling ( <pv> at every call ) , the sized-range trap
  ( the adapters .size ( ) their row args with no requires-clause
  saying so -- a new TODO ledger line ) , the partition-vs-
  condensation trip ( the constexpr assert caught it IN the compiler
  ) , the count_zero_sized_headers misnomer , the typo surface ,
  the sentinel split -- and the wins : the banners as the api doc ,
  the constexpr twin as the ub catcher , the plain/events face split
  , one include .
- the gates : NO lib bytes changed this round ( docs + test-side
  wiring only ) . the new header 's gates : the strict face ( g++
  -std=c++2a -O2 -fsyntax-only , the full IMPORTANT.md warning set ,
  the gcc spelling -- no clang on this box ) 0 diagnostics over the
  pipeline TU ( the header rides the battery aggregate ) ; the
  one-call pipeline re-ran green WITH the new " graph_user " suite
  wired : PASSED ( battery + 4 fuzz windows x 60 iters , 358,075
  checks / 0 fails , div magic 1,332,836 / 0 ) ; the static_assert
  twin holds .
- the upstream loop : the session-start fetch answered clean at
  0f0c308 ; the pre-commit fetch answered the 2272a84 collect ( the
  user ask ) , the pre-commit fetch after that answered the 0ac0632
  collect ( the header re-seat ) -- both integrated above ; the
  post-work fetches answered nothing ( the record below ) .

# the session summary ( fix branch , 2026-12-17 , the minijzc realign round : all three consumer trees re-vendored to the fix tip f9ce4fe , the moved-kernel + third-forest call sites re-seated )

## the round record ( the minijzc realign round -- the f9ce4fe line , the author 's adoption collect answered mid-round TWICE )

- the ask : the chat 's word -- " now realign minijzc with the latest
  fix br " . the work lives in the minijzc repo ( its own
  CONTINUE/SUMMARY carry the full record ) ; the String side carries
  the ledger + this record only .
- the upstream answered TWICE mid-round : ( 1 ) the fetch after the
  session 's open answered the author 's adoption of the whole prior
  round ( d2c4d5d : the opt-namespace + edgeless-view + docs work
  squashed and reformatted -- clang-format 's line wrapping differs ,
  zero_of_t renamed zero_transform_of_t and re-homed to base.hpp ,
  the prose comments trimmed ; 469e862 + 26b2501 + ed28368 the
  lox-branch edgeless rider + the merge + the .gitignore line ) ;
  the local four commits were SPENT ( every byte upstream ) -- the
  local fix reset to origin/fix with nothing lost . ( 2 ) the fetch
  at the close answered the u128 fix ( e3b2453 / 895a5e5 : every
  std::ranges::size seat in csr.hpp now casts uintlen_t -- some
  toolchain 's size answers a u128-ish type ) + the protocol line (
  f9ce4fe : " put every runner , like tests / selftests / compile /
  build in background " , now in IMPORTANT.md ) -- the vendors all
  moved to the new tip and the batteries re-ran ( the long runners
  backgrounded per the new line ) .
- the minijzc realign ( the ask 's payload ) : all three consumer
  trees re-vendored to f9ce4fe -- main 's nested clone at mjz_lib/ ,
  lox 's flat copy at src/mjz_lib/ , qhi 's nested clone at
  mjz_lib/ . the consumer call sites : main 's 43 moved-kernel
  reaches re-seated opt_ns::-qualified ( fuzz_graphs.hpp -- the lib
  's opt_ns is the same namespace the compiler 's own opt layer
  opens , one family ) ; the REQUIRED third forest ( the two-forest
  forwarding faces are GONE upstream ) rides
  make_edgeless_view_of at every absent-unpack seat -- ssa_generic 's
  condensed ride , the fuzz_kernels differential seats , the units
  TU 's seven seats on main ; lox 's three seats the same way ; qhi
  zero changes ( the lang already rides the two-range faces ) .
- the gates : main units 6495/0 + selftest 208/0 + demo 206/0 +
  --fuzz=100 0 + --fuzz=100 --fuzz-cfg=random 0 + --fuzz-kernels=8000
  clean + the vendored-copy AES battery ( seed 42 x 3000 = 54,028
  checks , 0 fails ) ; lox units 46/0 + corpus 10/0 + the REPL smoke
  + the book 's exit codes ( 64/65/70/0 ) ; qhi --test 57/0 +
  --ltest 127/0 + --lfuzz 57804/0 + --fuzz 2958/0 + the REPL both
  faces + the file modes ; the String pipeline battery + fuzz
  windows re-run green after the u128 fix , the strict face
  0 diagnostics .
- the stale-binary trap fired once ( the predicted way ) : the
  lox/qhi Makefiles track no vendor deps -- the first post-swap make
  answered " nothing to be done " with the pre-swap binaries ;
  ` make -f build/Makefile touch ` + rebuild + re-run is the cure .

## the round record ( the opt-realignment round -- the 0e14d05 line , the author 's 2a45464 / 098106c collect landed )

- the ask : the chat 's word -- " ur cirrent task is to realign the
  opt headers , for example the namespaces , the documents , the
  tests and more , also see if u can make an secondady edgeless
  graph view that [ ... ] " ( the sentence cut off ; the completion
  read off the repo 's own state -- every unpack seat was paying an
  OWNING make_edgeless_graph allocation just to spell " absent " ,
  so the view 's missing half is the allocation-free face ) .
- where the round stood at open : the author had landed his Dec-17
  collect on the fix branch -- 2a45464 ( idfscc.hpp REMOVED , the
  edgeless graph + the idf/ssa ABI round , the 20 non-author kernel
  files MOVED to opt/ ) + 098106c + the merge a7c67e9 + 5208ce7 /
  08f15d3 ( the .gitignore lines ) . the docs ( dated 2026-12-14 )
  predated ALL of it : the moved files still opened
  mjz::graph_ns , the guards still said MJZ_SRC_GRAPH_* , the docs
  still catalogued mjz_lib/graph/distances.hpp and an idfscc.hpp
  section , and the tests carried the owning-graph spelling at every
  secondary seat .
- what shipped ( three commits ) :
  - 04cc1e4 , THE NAMESPACE REALIGNMENT : the 20 moved files open
    mjz::graph_ns : : opt_ns ( the opt/ convention ) and guard as
    MJZ_SRC_OPT_*_FILE_ ; the opt-internal cross refs fixed
    style-faithfully ( mark / route / ipa 's dedup_worklist_t now
    opt_ns : : qualified ; distances.hpp includes rmas.hpp for its
    cycle-nodes contract check ; rmas.hpp forward-declares its own
    tail-side transitive_reduction_dag -- both were riding the
    root-namespace ADL crutch , the move killed it ) ; the five test
    files that call into the moved families gained the
    using-namespace-opt_ns line beside their existing
    using-namespace-graph_ns ( opt_kernels_test , ssa_opt_test ,
    instantiate_check , graph_kernels_test , s23 , s52 ) .
  - 54c6d0c , THE SECONDARY EDGELESS GRAPH VIEW ( the ask 's second
    half ) : csr.hpp now carries zero_transform_of_t / zeros_view_t ( a sized
    random-access CONSTANT-ZERO range -- iota | transform , the C++20
    spelling of a repeat , C++23 's repeat_view is off the table at
    -std=c++2a ) , edgeless_view_t =
    basic_forest_t<version_v , zeros_view_t> , make_edgeless_view
    ( node_count ) and make_edgeless_view_of ( primary ) -- BOTH
    members are the one zeros-view type ( the instance carries its
    own bound ) , so the whole view allocates NOTHING and is
    constexpr ( the static_asserts in the battery pin it ) . the 22
    transient " absent secondary seat " call sites across the tests
    + the fuzz now ride make_edgeless_view_of instead of the owning
    make_edgeless_graph ( which stays for clients that KEEP the
    empty graph ) . the battery 's csr-transform suite gained the
    edgeless_view_tests block ( the face-by-face agreement , the
    degenerate corners , the kernel seats through the plain AND the
    scc-condensed phi drivers ) and the s82 fuzz round gained the
    s82g differential ( view vs owning over random primaries ,
    n = 0 included ) . the s76d copy checks now USE their mut
    copies -- the strict face is back to 0 diagnostics .
  - 0e14d05 , THE DOCS REALIGNMENT : ALGO.md 's file map + group
    titles + the 20 section headers now carry the opt/ home ; the
    idfscc.hpp section is REMOVED and its four entries re-seated
    under idf.hpp ( the condensed kernel pair , lines 273 / 360 ) and
    ssa.hpp ( the condensed drivers , lines 127 / 161 ) -- the ask the
    author 's own commit message named ( " remove and realocate
    idfscc content in docs " ) ; the stale " = empty " default claims
    corrected ( the third forest is REQUIRED , the absent seat rides
    the view / the owning graph ) ; the two GONE two-forest
    forwarding entries dropped ( the ABI round deleted those faces )
    ; the line refs re-anchored over csr / idf / ssa / rmas /
    distances ; the make_edgeless_graph + zeros_view_t +
    edgeless_view_t entries added . TODO.md 's ledger re-pathed +
    the idfscc items re-seated ( the nothing-beyond item left the
    list ) . TESTS.md 's corpus lists + per-file map on the opt/
    home , the idfscc rows reallocated . COVERAGE.md header notes
    the reallocation ( the measurements stay ) . three stale
    idfscc comments in the fuzz tree fixed .
- the gates this round : the one-call pipeline green at every step
  ( the final run : battery + 3 fuzz windows x 30 iterations ,
  172,972 checks / 0 fails , div magic 653,256 / 0 ) ; the strict
  face ( g++ -O2 -fsyntax-only , the IMPORTANT.md warning set ,
  the gcc spelling ) : 0 diagnostics ; the upstream loop answered
  nothing at every checkpoint ( session start , both commits , the
  pre-fuzz fetches , the session close ) .
- the honest notes : the two-forest forwarding faces are GONE from
  ssa.hpp ( the author 's ABI round ) -- every rider passes an
  explicit third forest now , which is exactly why the edgeless view
  pays ; mid_session_todo.txt still carries the old qhi spec text (
  the author 's own last touch left it -- the file is his box , not
  touched this round ) .

## the round record ( the lang round -- the 15e2a59 line , the docs commit )

- the ask : the chat 's word -- " i gave a new spec to impl , also ,
  make a sane basic lang , i dont wanna write IR by hand with
  basicblocks " -- riding the author 's mid-session refill of
  mid_session_todo.txt ( the compiler design notes + the newest
  dominance-based-unwind section , the 15e2a59 landing ) .
- where the round stood at open : String at 15e2a59 ( the author 's
  " pull all repos and all branches " commits -- the local clones
  were BEHIND , the sync + the workspace sibling mjz_lib clone were
  the first task ) ; minijzc 's qhi branch at e07797b ( the qhi core
  from the earlier round -- verified alive this round : 57/0 +
  4026/0 + the TUI , answering the author 's d18e389 question : yes
  , it is executable , it has the fuzzing + the testing + the easy
  TUI ) .
- what shipped ( ALL on the qhi branch -- the 703968d round , zero
  String-side code : the new spec is a frontend ask and the kernels
  already carried everything ) :
  - THE SANE BASIC LANG ( lang.hpp , ~1100 lines ) : the scanner +
  the parser + the lowering with the qualifier-state walk . the
  surface : fn ( the DAG inlining , the scoped names , the returns
  writing the receptacle so the ORDINARY SSA merges them , the inout
  copy-backs ) ; var ( the fresh-init-requires-uninit ) ; the assign
  ( requires init , the req_init qualifier read ) ; drop / init (
  THE QUALIFIER CALLS -- the spec 's ordinary functions ) ; print /
  if / else-if / while ( the head-state fixpoint ) / return ; the
  try calls with the catch binding the EDGE-DEFINED error value (
  the one-arg unpack phi + the slot override per origin edge -- the
  inlined fns inherit the caller 's catch ) .
  - THE QUALIFIER STATE MACHINERY ( the spec 's sections 1 + 2 ) :
  the two-lattice check over the constructed SSA ( maybe_uninit =
  some-uninit-operand , def_uninit = all -- the init face 's
  requires-uninit query ) + the extended reports ( the drop-defined
  reaches + the kind-3 init violations ) ; the two views ( the
  lowering 's must/maybe walk + the SSA face ) must agree -- the
  tests assert it , the fuzzer gates it on thousands of programs .
  THE INOUT THROW CONTRACT : on throw the inout args become
  uninitialized -- materialized as a REAL drop at the catch top (
  so init(b) is legal in the arm and the SSA agrees ) , and on the
  uncaught path the caller 's var drops exactly once inside the
  combined cleanup chain .
  - THE DOMINANCE-BASED CLEANUP GENERATION ( the spec 's newest
  section ) : every propagating call records an UNWIND POINT ( the
  call block + the must-init list at the call ) ; the chains = a
  SUFFIX TRIE over the lists in INIT ORDER -- the shared prefix (
  the vars initialized before both points -- what the dominators
  below the origins still owe ) becomes ONE drop block entered from
  every owing path ( the merge node , pinned in the tests with
  children == 2 ) ; the trie 's root = the ONE unwind exit ( the
  UNWOUND termination ) . a clean qualifier check PROVES the whole
  cleanup region valid on every path ( the check sees the drops as
  ordinary Drop reads ) .
  - THE BLOCK-ARGS ANSWER ( the spec 's section 5 ) : the MLIR-style
  edge-carried block arguments ARE the edge-defined vars + the
  unpack phis at a different spelling ; this repo keeps the phi
  spelling because the kernels already provide the whole chain , and
  the destruct 's TO-HEAD home is exactly where a block argument
  would materialize -- the answer lives in the qhi README .
  - the driver : --ltest ( 127 checks : the mid-session example , the
  throw path , the uncaught + the propagating-fn cleanup chains ,
  the inout normal/throw paths , the dominance-merge shape , the
  drop/init cycles , the loops + the loop-carried unpack , the 16
  reject faces ) + --lfuzz ( 5000 programs x the two-views
  agreement + the three-way oracle + the broken twins , 57804
  checks / 0 fails ) + THE TUI ( :lang ... :end + the .ql file
  mode + the :list display of the minted IR with the cleanup chain
  blocks ) .
  - the build fix : graph_lib.hpp 's author-741e232 spelling missed
  the nested-layout clone by a level ( the 909c66d lesson again --
  a draft that did not compile ) -- the __has_include chain takes
  both layouts at both homes .
- the docs ( this commit ) : CONTINUE.md 's round state , this
  record , mid_session_todo.txt EMPTIED ( the standing protocol ) .
- the gates : qhi --test 57/0 , --ltest 127/0 , --fuzz 4026/0 ,
  --lfuzz 5000/57804/0 , the REPL ( both faces ) + both file modes
  clean ; lox ( the cad2edf re-vendor round ) units 46/0 + corpus
  10/0 + the REPL smoke against this tip ; String inherited ( no
  lib change -- the one-call pipeline 's 359829/0 stands as last
  measured ) .

the file 's shape : one record per session , NEWEST FIRST -- the ask ,
where the round stood at open , what shipped , the gates , the docs ;
the prior records follow unedited below ( their numbers are the facts
as measured in their own rounds -- the CURRENT gates and the verdict
the next session should inherit live in CONTINUE.md 's head ) .

## the ask

- the chat 's word : " first remove ur repo folder and reclone to
  establish a baseline ... then do the stuff in todo and mid session ,
  then replace mid session with an empty file , also i wanna know if
  our new edge definition type of shit ( a dummy phi , like a phi
  with just one arg ) is actually correct in ssa renamer , and
  callback thingy , also ssa destruction , the ssa destruction i
  think needs some adjusments , or does it , both already hanndles
  phi with one arg , and phi on non iterated dominance frontier ,
  right ? " -- riding the author 's own mid-session landings ( the
  3d2d58e " prove that phi placed anywhere , even non idf will work
  for rename and destroy ... also dont forget to make the qhi idea
  in this session " , the b6ea8ec arc-cost ruling , the 79deb7b
  MUST READ header ask ) .

## where the round stood at open

- the fresh-clone baseline : the local String ( the unpushed f11cb13 /
  7b08870 line ) bundled to scripts and REPLACED by a fresh clone at
  the author 's 7fd3e36 ( the two-range IDF faces -- the re-face line
  re-committed upstream as 86d551c earlier ) ; the local minijzc
  replaced at 309534d ( the qhi branch fetched alongside ) . the
  author 's message commits ( f0fe882 's phi-qualifier question ,
  d80718f 's unpack impl ask -- both paid by the 7fd3e36 round ) read
  from the log .

## what shipped

- THE PROOF ( the head of the ask ) : the new battery suite
  ssa_unpack_test.hpp -- the qhi-shaped CFG ( the multi-exit BF , the
  single-pred unpack homes Un / Ut , the merge BM ) whose hand phi
  forest carries ONE-ARG dummy phis at blocks NO IDF ever reaches ,
  verified end to end : the two-range placement ( x -> [ Un , Ut , BM
  ] , the discovery order -- the unpacks first , the u U term
  load-bearing : a single-pred block is in NO block 's DF , so
  without the U range the homes are unreachable to placement ) ; the
  rename seats ( the one-arg phi fires set_phi_slot EXACTLY once ,
  its own source becomes the reaching def below its home , the
  unpack phis feed the merge phi -- the chain B0 -> unpack -> merge )
  ; the uninit face ( only the conservative merge-entry report , the
  B1-v2 precedent ; the unreachable pred edge INVISIBLE to the dom
  walk ) ; the destruct ( the one-arg phis resolve as single-pair
  copies on their own edges , no cycles no temps ; the critical gate
  SILENT on the unpack edges -- the classical rule is correct : the
  single-pred home 's copies have the safe TO-HEAD home ) ; the
  unreachable-pred sub-case ( the unseeded -1 operands carried by
  the never-executing edge , the destructed form still equal ) ; the
  SSA-vs-destructed semantic equality on every path ; the pre-split
  pin ( calculate_edge_splits mints the BF->Un / BF->Ut blocks -- the
  conservative fan-out+phi rule , the adapter discipline the lox
  tree never needed but the qhi frontend does ) .
- THE ANSWER the round pins : NO kernel adjustment in ssa_destruct.hpp
  -- the kernel is placement- and arity-agnostic ( the per-edge walk +
  the single-pair resolver answer both ) . the ONE real hazard is an
  ADAPTER discipline : placing unsplit-edge moves at the FROM 's end
  ( the lox habit -- sound for placement-derived forests because a
  phi-bearing block there is always multi-pred , so the fan-out+phi
  edge IS critical and splits ) breaks for unpack homes -- such an
  adapter must pre-split ( calculate_edge_splits ) or place at the
  to 's head . documented in the destroy_ssa + calculate_edge_splits
  ALGO entries .
- THE ARC-DISCIPLINE SWEEP ( the TODO 's head item , paid under the
  author 's b6ea8ec ruling -- " if making a bi edge argument needs
  non O(1) additional work , then normal edge arg is suffient " ) :
  run_constant_propagation 's phi seat + on_edge_state seat and
  for_each_source_live_range 's phi seat now ride the BI arc ( the
  kernels hold the bijection , the inverse built once -- both sides
  ok to give ) ; make_phi_user_lists + both bits.hpp engines ride
  the NORMAL edge argument ( the pred-side edge_id_t , O(1) from the
  row 's own edge_range walk ) . the first draft paid log(v) per arc
  ( get_edge_from in the const-prop pass-through ) -- the author 's
  mid-session ruling killed it , the rework rides the O(1) inverse
  table + the pred-arc conversion .
- the riders updated : s08 ( both seats ) , s10a , s23 ( both engines )
  , s42 , s61 , ssa_opt_test ( three adapters ) , opt_kernels_test ,
  instantiate_check -- the adapters key on edge.pred_index /
  pred_arc.index exactly as before ( zero behavior change , the
  tables ' own keying unchanged ) .
- THE MUST READ header ( the 79deb7b ask ) : TODO.md , CONTINUE.md and
  this file 's head now open with the IMPORTANT.md MUST READ note .
- mid_session_todo.txt EMPTIED ( the asks paid : the qhi branch , the
  two-range machinery + the proof ) .
- the consumers : minijzc lox re-vendored to this tip , gates green
  ( below ) ; minijzc main 's units green against the new lib ; the
  qhi branch carries its first work ( the edge-defined-var core
  prototype + the design README -- the author 's " make the qhi idea
  in this session " ) .

## the gates

- the one-call pipeline PASSED ( battery + 4 fuzz windows x 60 iters ,
  359829 checks , 0 fails -- the 13-suite battery includes the new
  unpack suite ) .
- the strict -O2 -fsyntax-only face clean .
- the lox units 46/0 + the corpus 10/0 + the REPL smoke + the book 's
  exit codes ( 65 / 70 ) against the re-vendored tip .
- minijzc main 's units 6495/0 against the re-vendored tip .
- the qhi prototype 's own checks green ( its README carries the
  numbers ) .

## the docs

- ALGO.md : the make_phi_user_lists / run_known_bits / run_demanded_
  bits / for_each_source_live_range / run_constant_propagation /
  destroy_ssa / calculate_edge_splits entries updated to the arc
  discipline + the placement notes .
- TESTS.md : the 13-suite battery line + the new suite 's row .
- TODO.md : the paid head item left ; the MUST READ header added .
- CONTINUE.md rewritten for this round .

# the session summary ( fix branch , 2026-12-14 , the unpack-seeded placement round : the two-range IDF faces -- IDF ( D u U ) u U , the qhi unpacks as ordinary index ranges , the many-var families ' optional unpack forest , the s89 fuzz round )

the file 's shape : one record per session , NEWEST FIRST -- the ask ,
where the round stood at open , what shipped , the gates , the docs ;
the prior records follow unedited below ( their numbers are the facts
as measured in their own rounds -- the CURRENT gates and the verdict
the next session should inherit live in CONTINUE.md 's head ) .

## the ask

- " hmm , the calculate_blocks_of_phis ect.. optional second only
  needs to be ?? idk , implement the one thats best and give zip of
  both repos ( fuzz testing is required btw ) , o also , idea , u
  can make the IDF take two ranges , one for the seeds , one for the
  unpack writes , so they r just ordinary index ranges , btw pull
  the repos before this " -- riding the author 's own 0b214ee
  upstream landing ( " ur last massage was this for context " : the
  design reply -- the edge-def / unpack machinery over the b7b49ab
  round 's tables-adapter analysis -- pasted into this file as the
  round 's brief ) .

## where the round stood at open

- the String fetch answered 0b214ee : the author had RE-COMMITTED the
  re-face line as his own 86d551c ( the f11cb13 round 's content on
  his history , the riders ' small tweaks , the view seat generalized
  to the transform-view type ) + the context paste commit -- the
  tree compiled clean , the local fix branch fast-forwarded onto it .
- the minijzc fetch answered the lox branch at b7b49ab ( the author
  had pushed it upstream ) and main at de8a25c ( the ssa_ns table
  face riding the re-faced engine , the lost-session round ) .

## what shipped

- THE TWO-RANGE IDF KERNELS ( the user 's plain-ranges refinement ,
  not the design reply 's pair entries -- and NOT the tagged-index
  encoding the reply voted against , which would have re-interpreted
  every existing rider 's rows ) : the answer is IDF ( D u U ) u U .
  the plain + vector kernels ( idf.hpp ) grew a DEFAULT-EMPTY
  `unpack_range_t` template param ( a defaulted forwarding reference
  , single body , the old calls compile unchanged ) ; the callbacked
  kernel grew the 5-param two-range body + the 4-param one-range
  forwarding overload ( the trailing found_idf forbids a defaulted
  middle param -- the unpacks emit FIRST , then the walk 's frontier
  hits , the discovery order deterministic ) ; the unpack loop is
  the frontier-hit body verbatim ( `work_que[node] |= 2; enq_work;` )
  so the out-of-range skip , the duplicate bit-dedup and the walk 's
  own re-hit all ride the existing packed-arena discipline .
- the SCC-CONDENSED twin ( idfscc.hpp ) : the two-range face rides
  the EXISTING ( node , included ) seam -- the unpack blocks map
  through scc_indices_of_node with included = true ; the cyclic-scc
  force-include stays consistent with the seeds ' own cycle rule ;
  the member expansion answers the same SET ( the condensed == plain
  equality holds for any seed set -- the SCC-closure argument -- and
  the s89 oracles re-pin it with unpacks ) .
- THE MANY-VAR FAMILIES ( " implement the one thats best " -- the
  answer : a SECOND FOREST , not pair rows and not parallel arrays )
  : `calculate_blocks_of_phis` / `calculate_phis_of_block` / both
  `..._scc_condensed` twins take `unpack_blocks_of_var = {}` ( the
  default-constructed EMPTY `basic_forest_t` -- node_count 0 = no
  unpacks , the pre-unpack behavior byte-identical for every existing
  call site ) ; the for_each pair ( the callback rides last ) grew
  the 4-param body + 3-param forwarder . the alignment contract
  asserted at each entry : the unpack forest 's node_count equals
  the write forest 's or is 0 ; the per-var rows zip through the
  forests ' own range views ( `std::ranges::range_value_t` for the
  empty row -- the default-constructed subrange , no pair
  materialization anywhere ) . the write-family ( calculate_write_
  blocks_of_var and its six faces ) UNTOUCHED -- the frontend builds
  the unpack forest ( it knows the multi-exit call sites ) .
- THE TESTS : the battery 's frontier block ( graph_kernels_test.hpp )
  grew the unpack case on the two-level loop graph -- the
  distinguishing shape U = { 3 } ( NOT in IDF ( { 2 } ) -- the u U
  part actually pinned , want { 1 , 3 } != the one-range { 1 } ) +
  the in-closure twin U = { 1 } + every kernel face ( plain buffer /
  vector / callbacked count-rides / condensed member expansion ) +
  the families with the aligned forest + the duplicates +
  out-of-range tolerance + the empty-U identity + the default-empty
  back-compat pin .
- THE FUZZ ( required by the ask ) : the new s89 round
  ( graph_fuzz/idf/s89_unpack_seeded_placement.hpp , the monolith
  order after s88 ) -- per var on the live cfg : D = the func 's own
  write rows , U = random blocks with duplicates + out-of-range
  entries sprinkled ( the -1 and n+1 discipline ) ; TWO oracles :
  ( a ) the definition closure -- the brute DF rows off the
  reference dominance ( s03 's own shape ) walked from D u U (
  brute_idf 's seeds-walk-never-emit discipline ) , u U ; ( b ) the
  algebraic identity -- the ONE-RANGE callbacked kernel over concat
  ( D , U ) , u U ; the oracles-disagree check first , then every
  face against both : the plain two-range , the vector twin , the
  callbacked twin ( the set + the count == the callback rides ) ,
  the condensed twin , the two blocks-of-phis families , the
  for_each pair , the default-empty back-compat identity . the
  round 's own mid-wire bug , caught by the oracles-disagree check
  on the very first run ( 728 fails ) : the first closure oracle
  pre-seeded the visited set with D ( the seeds must never emit ) --
  fixed , then green .
- the docs : ALGO.md 's idf / idfscc / ssa entries re-written at the
  new line numbers ( the two-range faces , the forwarders , the
  alignment contract , the s89 + battery verified fields ) ;
  TESTS.md 's s89 row + the per-file map ( idf / idfscc / ssa ) ;
  this SESSION_SUMMARY record ; CONTINUE.md rewritten for the round .
- the consumers : minijzc lox + main -- the nested gitignored vendor
  re-synced to the new tip ( it rides the archives , as standing ) ,
  the lox gates ( units 46/0 , corpus 10/0 , the REPL smoke , the
  book 's exit codes 65 / 70 ) and main 's units 6495/0 re-run green
  against the new lib .

## the gates

- the one-call pipeline PASSED : the battery + 4 fuzz windows x 60
  iters , 359829 checks , 0 fails ( the corpus grew from the re-face
  round 's 351530 -- the s89 round 's ~8.3k checks ride ) ; the div
  magic 1355864 checks / 0 fails .
- the strict face clean : g++ -std=c++2a -O2 -fsyntax-only over the
  pipeline TU .
- the lox gates : units 46/0 , corpus 10/0 , the REPL smoke clean ,
  the exit codes 65 / 70 ; main 's units 6495/0 .
- the mid-wire fuzz failure ( the oracle bug above ) was caught and
  fixed BEFORE the gates were taken -- the recorded numbers are the
  post-fix green state .

## the docs

- ALGO.md : the idf.hpp trio + the callbacked forwarder , the
  idfscc.hpp pair + the driver + the forwarder , the ssa.hpp family
  quartet -- the entries carry the two-range semantics , the
  IDF ( D u U ) u U contract , the alignment discipline and the
  s89 / battery verified fields .
- TESTS.md : the s89 row ( the corpus list , in run order after
  s88 ) + the per-file map ( idf.hpp , idfscc.hpp , ssa.hpp ) .
- CONTINUE.md : rewritten for this round ( the state above , the
  next steps , the protocol unchanged ) .
- TODO.md : unchanged -- the head action item ( the ssa_opt /
  ssa_debug scalar-edge remainder ) still stands , nothing this
  round paid on it .

---

# the session summary ( fix branch , 2026-12-14 , the rename-engine re-face round : the author 's 108aed6 draft completed -- every rename seat view-first , the edge seats on the bi_edge_id_t , both consumers re-gated green )

the file 's shape : one record per session , NEWEST FIRST -- the ask ,
where the round stood at open , what shipped , the gates , the docs ;
the prior records follow unedited below ( their numbers are the facts
as measured in their own rounds -- the CURRENT gates and the verdict
the next session should inherit live in CONTINUE.md 's head ) .

## the ask

- " fix the rename_ssa_callbacks signature ( requires , args ,
  requires every callback accept std::views::iota_view as its first
  arg ) , and its call sights , also make edge specific callbacks
  ( e.g observe_edge_view , set_phi_slot ) pass bi_edge_id_t " --
  with the mid-session " pull the upstream !! , also read
  importnt .md " : the author had landed his OWN draft of exactly
  this re-face upstream ( 108aed6 , ssa.hpp -- the body rewired , the
  seat list left behind ) , so the ask was to complete his draft
  style-faithfully , not design a new one .

## where the round stood at open

- the String fetch answered 1da45a6 -> 108aed6 : the author 's draft
  had every callback call in the rename body already handing
  var_top_view ( the live current-defs pipeline over the scratch
  arena ) as the first argument , plus three NEW observer seats --
  observe_node_event_begin_view / observe_node_event_end_view /
  observe_edge_view -- called but never declared , and the requires
  clause + the parameter list still carried the old 9-seat scalar
  face : the tree did not compile ( the drafts-may-not-compile
  pitfall , its own IMPORTANT.md entry ) .
- the minijzc fetch answered the lox branch 's 2fd37f7 + 909c66d :
  the latter edited graph_lib.hpp 's vendor include to the direct
  "../../mjz_lib/alllib_import.hpp" spelling -- which misses the
  nested-layout clone by a level ( the second draft of the day that
  did not compile ) .

## what shipped

- the engine 's seat list grew 9 -> 12 : the three observers declared
  , documented and requires-checked ( observe_node_event_begin_view /
  observe_node_event_end_view ( view , block ) bracket each block 's
  event stream ; observe_edge_view ( view , edge , pred_slot ) fires
  per succ edge before the phi-slot seeding ) .
- EVERY seat takes the live current-defs view first ; the requires
  clause stands the view in as std::ranges::iota_view<uintlen_t ,
  uintlen_t> -- the nameable representative of the view family , the
  same stand-in trick const-prop 's query functor uses ; the
  callbacks take the seat generically ( auto&& first param ) .
- THE EDGE SEATS RIDE ONE bi_edge_id_t : set_phi_slot ( view , phi ,
  edge , pred_slot , reach , var ) and observe_edge_view -- the four
  edge scalars ( succ_edge , pred_edge , from , succ ) collapsed into
  succ_edge.with_pred ( bij [ succ_edge.index ] ) , the 3b40b19 id
  discipline destroy_ssa already rode . the uninit faces ' operand
  report ( both the arena and the vector adapter ) rides the bi arc
  too : on_uninitialized_phi_operand ( phi , edge , slot , var ) .
- push_log 's firing moved BEFORE the top flip ( the author 's own
  draft order kept -- the live view still shows the pre-push tops
  when the client looks ) .
- the riders : ssa_test.hpp ( the slot stream asserted off the bi
  fields -- byte-identical values -- plus the two bracket streams
  pinned to the start stream and the edge stream pinned exactly :
  ( succ edge , pred edge , from , to , pred slot ) x 5 ) ,
  ssa_pipeline.hpp , the s56 rename-tables fuzz adapter , the s06
  uninit differential , the ssa_destruct uninit report , and the s61
  empty-face smoke ( 9 -> 12 generic seats ) .
- the consumers : minijzc lox @ b7b49ab -- the tables adapter
  updated ( recs [ phi ] . in [ slot ] semantics unchanged , the
  entry 's pred slot IS the bi edge 's positional meaning ) , the
  vendored nested clone reset to f11cb13 , graph_lib.hpp restored to
  the bridge include ( the bridge carries the libc++ atomic_ref shim
  and adapts to BOTH clone layouts -- main 's own graph_lib still
  rides it ) ; minijzc main @ de8a25c -- the ssa_ns table face 's
  one engine call updated ( local main first fast-forwarded to
  origin/main 4be5282 ) .
- the docs : ALGO.md 's rename family re-written at the new line
  numbers ( the 12-hook face , the view stand-in noted as a
  named-representative contract in the weaknesses ) ; TODO.md 's head
  action item = the ssa_opt / ssa_debug scalar-edge remainder ; this
  CONTINUE.md rewritten for the round .

## the gates

- String : the one-call pipeline PASSED ( battery + 4 fuzz windows x
  60 iters , 351530 checks , 0 fails -- the count identical to the
  lox round 's baseline ) ; the strict -O2 -fsyntax-only face clean .
- lox : units 46/0 , corpus 10/0 , the REPL smoke clean , the book 's
  exit codes verified live ( 65 syntax / 70 runtime ) .
- main : units 6495/0 ( the direct g++ -std=c++20 -O0 -w -I src
  tests/unit_tests.cpp build against the new vendored lib ) .
- the post-correction fetches on BOTH repos answered nothing ; the
  archive delivered AS 7Z per the standing form .

# the session summary ( fix branch , 2026-12-13 , THE LOX ROUND : the b8f2b92 ask PAID -- the Lox compiler built on minijzc 's lox branch , every CFG fact riding the String kernels )

# the session summary ( fix branch , 2026-12-13 , the todo-hygiene round : the author 's 62a4d12 republication answered + the 8516cdd checklist made true to the only-not-done rule , 202 boxes -> 168 )

the file 's shape : one record per session , NEWEST FIRST -- the ask ,
where the round stood at open , what shipped , the gates , the docs ;
the prior records follow unedited below ( their numbers are the facts
as measured in their own rounds -- the CURRENT gates and the verdict
the next session should inherit live in CONTINUE.md 's head ) .

## the ask

- THE LOX COMPILER ( the b8f2b92 ask , the 86e380d ruling -- " the
  Lox compiler ( the crafting-interpreters thing ) USING SSA and in
  the mjz_lib style " , the fresh no-base lox branch prepared last
  session ) , concretized by the author 's minijzc-side directive
  ( 0a89215 , verbatim ) : " btw dont forget to make a lox copiler ,
  preferably in c++20 and with good writing , and good error massages
  and no magic constraint constants like code size or jump limit " .
  plus his 52e26a0 offer ( " i wonder if u can use my parser design ,
  tho its c++26 , wanna see it ? ( answer in chat mid session )" ) --
  the design never landed ; the answer went out with the reply : show
  it , a follow-up round ports it if it back-ports to the pinned C++20 .

## where the round stood at open

- the session-start fetch answered origin/fix dd3c3ed -> d932dfb ( the
  author 's "." republication of our two unpushed rounds -- the tree
  diff vs our tip was the two empty carriers HE deleted + a .gitignore
  mode bit ) : the branch was reset onto his tip , the one-call
  pipeline gate re-run green on the reset tree ( battery + 4 fuzz
  windows x 60 iters , 351530 checks , 0 fails ) , the post-correction
  fetch answered nothing . the minijzc fetch answered 60a9ca1 ->
  4be5282 : the three ask-landing .gitignore commits ( 0a89215 ,
  52e26a0 , cb725f3 ) -- the directives rode the commit messages .

## what shipped

- NO lib code changed on the String side this round ( docs only ) :
  the ask 's whole payload landed in the minijzc repo 's lox branch
  ( 40917dd , a fresh no-base tree , the vendored String clone riding
  it untracked as always ) .
- THE COMPILER : the crafting-interpreters Lox , chapters 4-13
  complete ( closures / classes / inheritance / super / methods as
  values / and-or as CFG branches with a phi at the join / for-loop
  desugar / clock native ) , C++20 , the minijz main tree 's arena
  discipline ( pools for names/lits/lists/fns , flat code vector with
  block ranges , per-file banners , every header includes what it
  uses ) .
- THE STRING KERNEL RIDE ( the whole point -- nothing CFG-shaped is
  hand-rolled ) : make_basic_forest + make_inv_bij ( the CSR pair ,
  the positional preds + the succ-to-pred bijection ) ,
  calculate_dominators_from_entry ( Lengauer-Tarjan ) ,
  make_dominator_forest_given_dominators ,
  calculate_dominance_frontiers_given_dominators , THE CONDENSED
  PHI PLACEMENT ( calculate_blocks_of_phis_scc_condensed -- the
  idfscc verdict 's amortized many-rows caller : ONE cacon prepass
  per df graph + the condensation-dag fifo walk per var row ; the
  lox side 's UNIT DIFFERENTIAL pins it == the plain
  calculate_blocks_of_phis twin over a diamond and a loop CFG -- the
  s87 discipline carried to the second consumer ) , THE CYTRON RENAME
  ( the lib 's rename_ssa callback engine ; lox 's ssa.hpp is ONE
  adapter -- the ssa_tables discipline , the walk exists once ) , and
  THE DESTRUCT ( destroy_ssa : the per-edge resolve_parallel_copies
  with the cycle-breaking temps + the critical-edge splits driving
  my split-block bookkeeping ) .
- THE MODEL ( the minijz tree 's own , carried ) : the IR 's vregs
  are the source variables ; def/use events with SITE ids ; the
  rebuild mints SSA values as the def sites themselves ( vreg 0 ==
  SSA value 0 == param 0 ) ; N-ARY PHIS BY DESIGN ( no merge chains
  -- a 3-pred join gets a 3-entry record as naturally as a 2-pred
  one ) ; the destructed final code gives every value its own slot
  ( the register file IS the slot space -- the 0a89215 no-magic rule
  holds end to end : no code caps , no jump-distance limits , no
  arity caps , no fixed frames , no string ceilings ) .
- the closure model ( the SSA-compatible design ) : a CAPTURED local
  's vreg holds one mutable CELL ( a single-def opaque value -- the
  single-assignment analysis never sees through it ) ; upvalue
  chains thread the cells through every intermediate closure ; the
  super-using method closures get ONE appended upvalue ( the
  superclass value , bound at class-load ) ; `this` is param slot 0 .
- GOOD ERROR MESSAGES ( the author 's ask , one renderer for every
  phase ) : multi-error scan/parse/resolve , each with
  name:line:col: + the offending source line + a caret span under
  the exact bytes ; the panic-mode parser reports EVERY syntax fault
  in one run ; the runtime errors carry the FAILING INSTRUCTION 's
  source position and render through the same caret face ( better
  than the book 's bare line numbers ) .
- the machine : a FLAT frame stack , no C++ recursion ( deep lox
  recursion grows the frame vector -- 10000-deep calls run clean ) ;
  the REPL keeps its per-line modules alive in a deque with every
  closure owning its Fn table through the module pointer ( later
  lines call earlier lines ' closures ) ; the exit codes the book 's
  ( 0 / 65 compile / 70 runtime ) .
- the tree : scanner , parser ( Pratt ladder + panic-mode ) , the
  jlox resolver ( locals/cells/upvalue chains + the classic checks :
  own-initializer , duplicates , this/super placement , top-level
  return ) , codegen ( the pre-SSA CFG emitter -- blocks sealed with
  one terminator each , cbr t==f canonicalized to br so the
  positional-pred machinery never sees duplicate slots ) , ssa.hpp ,
  destruct.hpp , the refcounted value family , vm.hpp , printer.hpp
  ( --dump-ir shows the phis + the kernel 's tables ,
  --dump-final the resolved edge moves ) , program.hpp ( the
  pipeline + the REPL + the corpus runner ) , the CLI . README.md
  carries the design / build / gates / known limits ( refcounts
  without cycle collection -- a mark-sweep collector is the
  follow-up ; clock-only natives ) .

## the gates

- String side ( the reset tree ) : the one-call pipeline PASSED (
  battery + 4 fuzz windows x 60 iters , 351530 checks , 0 fails ,
  the div-magic 1287088 riding the touched check_exactness ) ;
  post-correction fetch answered nothing . inherited gates stand as
  last measured .
- lox side : units 46/0 ( scanner/parser/resolver/ssa/destruct
  sections , the condensed-vs-plain placement differential , the
  e2e exact-output runs -- closures/classes/super/deep recursion ,
  the diagnostics face ) ; corpus 10/10 ( the language coverage :
  literals/arith/control/scope/functions/closures/classes/inherit/
  logical/return ) ; the full-feature file clean ; the REPL smoke
  clean .

## the docs

- CONTINUE.md : the lox-round state ( the reset , the compiler 's
  record , the parser-design answer note , the lox-side gate + build
  protocol , the vendor re-sync note ) .
- TODO.md : the LOX action item PAID and LEFT the list ( the
  only-not-done rule ) -- the action items carry the fetch loop only .
- this record .

## the ask

verbatim : " whats the todo list content give a summary , btw specify
in important that only the non done items will stay in todo list ,
..... for example what is [ the quoted search.hpp + ssa.hpp /
ssa_rename.hpp ledger entries ] " . three parts : the summary (
answered in the round 's reply ) , the rule ( IMPORTANT.md now
carries it ) , and the two example entries explained ( the origin
tags , the PAID / RETIRED markers , the one-line truncation ) .

## where the round stood at open

- the session-start fetch answered upstream movement : origin/fix
  66209ff -> 62a4d12 -- the author REPUBLISHED our five unpushed
  rounds as his four "." commits ( the archive 's .git rides the
  messenger pattern he himself named ) . the tree diff vs our local
  tip was FORMATTING-ONLY ( his clang-format touch-ups : the include
  order , the line joining , the lambda-brace spelling -- 7 files ,
  87+/98- ) ; the branch was RESET onto his tip , the one-call
  pipeline re-run green ( PASSED , the battery + 4 fuzz windows x 60
  iters , 351530 checks , 0 fails ) , the post-correction fetch
  answered nothing .
- the minijzc fetch answered nothing new ( our 7de3373 round simply
  unpushed ; the stray .clang-format mode bit left untouched ) .

## what shipped

- THE RULE ( IMPORTANT.md , the TODO.md file-map bullet ) : ONLY
  NOT-DONE ITEMS STAY -- a paid / fixed / retired todo LEAVES the
  list ( the record lives in the round records + the ALGO entries )
  ; a partially-paid item keeps ONLY its still-open remainder ; a
  done-but-unmarked item gets checked against the code before the
  list is trusted . the ledger 's own header carries the mirror .
- THE HYGIENE PASS ( TODO.md , 202 boxes -> 168 ) : removed -- the
  two RETIRED sections ( ssa_rename.hpp : the table face lives in
  minijzc 's ir/ssa_tables.hpp now , the debt moved with the code ;
  inverse.hpp : the 3d92d24 emptying ) ; the retired inv-forest
  family block ( the RETIRED note + 16 stale checkboxes targeting
  DELETED code -- only TODO.md still named those functions ) ; tier
  C whole ( the six doc-vs-code mismatches , all resolved ) ; the
  resolved-but-unmarked quartet the code-truth sweep found ( equi
  refine_by_keys RE-FACED , shape collect_exit_edges ->
  for_each_exit_edge with the flat edge id , census
  innermost_first_headers on the stable sort , mst kruskal 's
  v >= n guard ) ; tier B 's paid records ( sccp run FIXED , the
  worklist family ALL RIDDEN , the duplicates ' three-of-four
  CLOSED ) . trimmed to the still-open remainder -- the 8 PAID
  lines ( semicolor repair , cfg splice , hoist x 2 , inv , ipa ,
  liveness , route ) and mst kruskal 's guard clause . tier A
  keeps ONE item ( the deps family 's divergent error policy ,
  code-verified open : rdeps void vs udeps bool ) ; tier B keeps
  TWO ( the euler + biconnect twin-rescan remainder , rmas ) .
- THE FIRST GUARD TRANCHE ( the dd3c3ed ask started -- " try to do the todo list " ) : rmas.hpp 's transitive-reduction junk-target guard ( the target lambda hoisted , `e < nedges && target ( e ) < n` -- the row-merge OOB died ) + the min-equivalent junk-endpoint guards in BOTH condensation passes ( the keep pass 's own spelling ) ; schedule.hpp 's recurrence-mii junk-target guards in the core scan and the fill walk ; ssa_debug.hpp 's remap asserts ( the house spelling ) ; opt/divcert.hpp 's check_exactness s >= 128 rejection ; layout.hpp 's block_layout item resolved-by-banner noted ( the tier-C banner fix had already delivered it -- one more stale remnant ) . the landed clauses left the checklist , the remainders stay ( the arcs scratch , the C^2 seen table , the three-tables pack , the D >= 2^63 rejection , the critical-path guarded-transpose route ) .
- THE ALGO CATCH-UP ( the group verdicts that had drifted against
  the landed code ) : census ( canon -- the stable sort ) , equi (
  canon -- the RE-FACED round ) , shape ( the re-faced exit-edge
  walk , exit_edge_t RETIRED ) -- the per-function entries already
  carried their resolved notes .
- the gates : the one-call pipeline PASSED on the author 's tip
  ( above ) re-run AFTER the tranche edits ( the battery + 4 fuzz
  windows x 60 iters , 351530 checks , 0 fails , the div-magic
  1287088 checks / 0 fails riding the touched check_exactness ) ; the
  strict face clean on the whole-lib include ( the five pre-existing
  s76 mut warnings the only standers ) ; the touched kernels ' fuzz
  ( s55 rmas / s18 schedule / s43 remap / s24 div magic ) all inside
  the green windows .
- the docs : IMPORTANT ( the rule ) , TODO ( the hygiene + the
  header mirror ) , ALGO ( the three verdicts ) , CONTINUE ( the
  state re-anchored to 62a4d12 ) , this record .

## the prior round ( 2026-12-12 , the corrected pipeline round + the third messenger wave : the testing pipeline + the tests organization + the docs concision + the idfscc-in-minijzc ride + the lox branch + the watcher , the archive as 7z )

## the ask

verbatim : " give the 7z , and analizing this , make a simple pipeline
( btw add this file to algo ) , in test , and make the minijzc side
use the new pipeline " . the first draft read it as an ANALYSIS
pipeline ( the one-call analysis bundle ) -- the round landed it ,
committed , and the post-commit fetch answered the author 's SEVEN
task commits ( the mid-session landing , the 8a63759 lesson live ) ,
158f1cc the re-read verbatim : " btw by pipeline in test i emant a
testing of the graph lib , and idfscc should b added to algo , and
use idfscc in the minijzc " -- the round was RE-TARGETED : the
simple TESTING pipeline , the idfscc-to-ALGO ( already the earlier
round 's entry ) , the IDFSCC ride in minijzc , 8954087 no test
files in ALGO , 3071087 the tests organization + the docs
readability , 3695ba4 / 49562b0 the IMPORTANT concision ( the
frequent-only list ) , 8a63759 the upstream scolding + his-drafts
lesson , 3ad56a5 lessons.md . the local trio was rebased on his tip
and the correction landed as the follow-up commit .

## where the round stood at open

- origin/fix @ 8a773d8 ( the open fetch answered nothing ) under the
  two local rounds ; the author 's seven commits landed DURING the
  first draft 's fuzzing -- caught by the post-commit fetch ( the
  loop discipline held ) .
- the minijzc side : main @ 3c933e3 ( the CLI round ) , the vendored
  mjz_lib ABSENT ( the fresh-clone-first task standing ) .

## what shipped

- THE FIRST DRAFT ( the analysis pipeline , kept as green test
  material ) : graph/test/analysis_pipeline.hpp -- the one-call
  analysis bundle ( preds -> idoms , the from_entry / from_entries
  pair -> dom forest -> intervals -> loops + nesting -> frontiers )
  , the shared tail stated once ; the battery 's analysis_pipeline
  block + the s88 fuzz round ( the delegation identity , the
  independent idom reference , the definition oracles , the entries
  twin , the degenerates ) . the round 's two oracle catches (
  the textbook loop flood vs the kernel 's interval-filtered
  contract -- the self-loop seed + the unreachable outside pred )
  moved to lessons.md with the rework . gates : battery 12/0 , fuzz
  60x4 clean , strict clean on the new files , ASAN+UBSAN focused
  clean , the file 100.00 % of 42 line-instances in the fuzz TU .
  its ALGO exception entry was REMOVED at the re-read ( 8954087 :
  no test files in algo , the rule restored verbatim ) .
- THE TESTING PIPELINE ( the corrected ask ) :
  graph/test/pipeline.hpp -- THE SIMPLE TESTING PIPELINE of the graph
  lib , the one-call face that runs the whole runtime testing in
  order ( the battery suites -> K fuzz windows off a seed base ->
  ONE verdict ) , the --iters / --seeds / --seed / --quiet knobs
  riding the cmdline face , the plain-call + argv forms ; the
  build-time gates ( strict / ASAN / coverage ) stay the box
  protocol 's business . the alllib.hpp banner carries the face
  next to the fuzz / AES runners .
- THE ORGANIZATION ( 3071087 ) : TESTS.md -- the mechanical
  test-location index ( every round + suite scanned for the KERNEL
  SYMBOLS it calls , mapped to the declaring lib file -- the include
  graph is useless here , every TU rides the aggregate import ; the
  per-file reverse map + the per-round family list + the gap audit :
  0 TRUE gaps -- the retired carriers / printers / aggregators hand
  -noted , the non-canonical-name files hand-noted ) ,
  regenerable by scripts/gen_tests_md.py after any new round .
- THE DOCS CONCISION : IMPORTANT.md reworked to the FREQUENT SIX (
  compact -- the upstream check ( the 8a63759 scolding ) , the
  author 's drafts may not compile ( + the idfscc collect merged ) ,
  the square-bracket aggregate order , the CSR N vs N+1 , the stale
  binary , the doc-readability requirement ) , 116 lines ; the 26
  uncommon traps + their full stories moved to lessons.md ( the
  3ad56a5 ask -- lessons.md joined the files list , the uncommon
  pitfalls + lessons archive ) ; CONTINUE.md compacted ( the state
  first , the one-line todo ledger -- 184 todos , the 16 -item
  improvement ledger one line each , the form never the content ) ;
  this record .
- THE MINIJZC RIDE ( the corrected ask -- see the minijzc tree 's
  own CONTINUE / SUMMARY ) : the vendor re-synced to the round 's tip
  ; ssa_generic 's calculate_phi_placements now rides the CONDENSED
  calculate_blocks_of_phis_scc_condensed ( the idfscc verdict 's
  amortized caller -- ONE prepass , MANY rows ) with the plain twin
  kept as the differential ; the ported gates green , the placement
  -order change ( the condensed rows ' fifo order ) re-baselined .
- THE 7Z : String_fix_<tip>.7z ( the repo incl .git ) + the minijzc
  side ( the vendored tree + build/ ) -- the archive protocol
  resumed in 7z form per the ask , the form recorded in the
  protocol line .

- THE THIRD WAVE ( 361eeaf..66209ff -- the author landed TEN more
  prompt commits DURING the corrected round , the git-as-messenger
  pattern he himself named in 89fb722 : git as the message TX , the
  fetch loop as the RX ) , answered : 361eeaf " did algo.md have an
  entry for idfscc.hpp saying its fix born ? " -- YES , verified : "
  ### idfscc.hpp -- origin: fix ( the author 's collect of the idfex
  round , moved out of test/ , the pq dropped ) " ; 34b5eb8 -- the
  note 's delivery line now says 7z ; 8516cdd -- TODO.md created ( the
  checklist : the action items first , the 184-todo per-file ledger +
  the 16-item improvement ledger moved in AS CHECKBOXES -- 202 boxes )
  , the IMPORTANT file map split ( CONTINUE = the state + the protocol
  , TODO.md = the todos ) , CONTINUE trimmed to 109 lines ; b8f2b92 +
  86e380d -- the fresh no-base lox branch created in minijzc ( the
  empty initial commit 5cc0a91 , no base , empty content ) , the LOX
  COMPILER itself ruled NEXT SESSION ( the checklist 's head entry :
  the crafting-interpreters Lox USING SSA in the mjz_lib style ) ;
  bd71a03 -- the not-checking-upstream pitfall : already the round 's
  frequent entry ; 89fb722 / 982ac7d / 66209ff -- the upstream ALERT
  ask answered with the scheduler ( a watcher job polling both repos
  -- the platform caps it at ~3 triggers / day so it rides every 8h ;
  the intra-session checks ride the fetch loop at every commit / gate
  , and the author 's messenger pattern ( the empty prompt commits )
  IS the interrupt channel -- the fetch is the RX ) .
- the minijzc ride gates re-stated ( the ported tree ) : units 6495/0
  , selftest 208/0 , demo 206/0 , the fuzz windows + kernels + THE
  STRONG GATE clean ( the native byte-compare -- the condensed ride
  changes nothing observable ) .

## the prior round ( 2026-12-12 , the idfscc landing round + the wrap-up : the author 's collect examined / landed / fuzzed , the condense verdict answered with numbers , the docs-quality pass )

## the ask

two turns , riding the standing protocol ( the upstream loop at open /
per-commit / close , the four docs , one last loop check ) : the
standing " examine the upstream , test it and more " turn -- the fetch
answered origin/fix moved 490d5e7 -> 8a773d8 : the author 's collect
of our idfex round ( the experiment moved out of test/ as
graph/idfscc.hpp , the pq dropped , the _scc_condensed names , the
two caller faces , the s86 fuzz + the battery 's idfex block + the
four docs re-taken , scc.hpp 's has-cycle build line adjusted ) plus
his one-line IMPORTANT.md edit ( the before-each-fuzz-round loop
point ) . then the wrap-up ask , verbatim the round closed on : " so
does condence help -- btw omit the zip -- i want this session to
improve the quality of continue md , algo md and session md , also
improve the pitfall part of important md " .

## where the round stood at open

- origin/fix @ 8a773d8 -- the collect landed the experiment under
  its new name but HALF-SPELLED : the tree did NOT COMPILE ( the fifo
  loop referencing an undeclared queue_count -- the work_tail bound
  was always the spelling ) , the same face defined TWICE with the
  second body recursing into ITSELF ( the self-recursive duplicate
  calculate_phis_of_block_scc_condensed ) , the stale test/-relative
  includes , the s86 / battery call sites still speaking the
  _experiment names against the collect 's _scc_condensed ones .
- the author 's SEMANTIC core stood as authored : the cacon prepass
  once per df graph , the seed emission through the scc_has_cycle bit
  , the fifo walk with the plain kernel 's own bit-packing discipline
  ( bit 0 = enqueued , bit 1 = emitted , the records |= node << 2 ) .
  the pq deletion was his own verdict call -- the probe 's numbers
  had already shown the pq buys nothing ( below ) .

## what shipped

- THE LANDING ( 900dd08 , one commit , the round folded ) : the four
  landing fixes style-faithfully ( the queue_count -> the work_tail
  bound , the duplicate deleted , the includes repointed at
  graph/idfscc.hpp , the call sites renamed to the collect 's
  _scc_condensed faces ) ; the s87 caller round re-applied on the
  collected API ( the blocks-of-phis / phis-of-block condensed faces
  vs the plain family on the live cfg-derived dfs + the random
  forests , the random write rows , the rows compared as sets --
  plus the returned emission-count oracle : the count = the callback
  rides ) ; the s86 round adapted to the collected names .
- THE GATES : battery 12/0 ; the fuzz TU 60 iters x 4 seeds 0 fails ;
  ASAN+UBSAN clean on the focused s87 TU ( 3 seeds x 40 iters ) ;
  COVERAGE : idfscc.hpp 100.00 % of 119 line-instances + 100 % of 64
  branches , scc.hpp 100.00 % of 518 + 100 % of 124 ( the has_cycle
  branch pair lit ) , the s86 section 94.81 % of 77 and the s87
  section 92.59 % of 81 ( the untripped fail-arms ) ; the post-commit
  loop : behind 0 , clean .
- THE DOCS : the ALGO entries ( the idfscc family + the pq-gone note ,
  the collect 's landing fixes in the entries ) ; the COVERAGE idfscc
  round ; the commit message carries the full record .
- THE WRAP-UP ( this continuation , the ask above ) : the verdict
  re-measured and answered ( the block below ) ; the battery re-run
  12/0 ; THE DOCS QUALITY PASS -- ALGO ( the file map 54 fix files ,
  the group heading , the re-anchored scc + idf line refs 209 / 224 /
  249 / 288 / 231 , the idfex -> idfscc mentions ) , CONTINUE ( the
  head restated to the landed state , the zip protocol 's waiver
  recorded , the ledger anchors fixed , the idfscc todo section
  added ) , SESSION_SUMMARY ( this preamble + the record ) , IMPORTANT
  ( the pitfalls ' preamble + the blank-line layout + two new entries
  ) ; the zip omitted per the author 's ask .
- THE VERDICT , THE LOWER-BOUND ANSWER ( " so does condense help " ,
  measured twice -- the idfex round and this wrap-up 's fresh 3-seed
  re-run , 400 trials x 8 rows each : 0 set mismatches , 0 reuse
  breaks ) : the reads of a worklist IDF walk are a SET question ,
  not an order question -- the entered-row set is order-independent (
  the pq twin read EXACTLY the fifo 's entries , 3200 / 3200 per seed
  on both runs ) , so the fifo sits ON the read lower bound and no
  ordering buys reads back ; the only lever is what the ROWS carry --
  the condensation cuts the intra-scc entries ( 53-57 % of the plain
  kernel 's per-query reads on these shapes ) and collapses the
  parallel arcs , the per-query units drop ~2x ( 47-50 entries / 18
  visits -> 12-14 / 7-8 ) , but the cacon prepass pays n + 3m up
  front ( ~277 units on n ~= 27 , m ~= 83 ) . the arithmetic : a
  COLD one-shot query loses ~4x ; the break-even is ~7-8 rows per
  prepass ( the fat per-var frontier -- the ssa.hpp shape : 8 rows
  measured 667 / 696 / 679 plain vs 596 / 608 / 580 condensed units ,
  the 10-15 % win ) ; the pq 's ~15-16 heap ops per query would have
  halved the win . ANSWER : the condensation helps ONLY the amortized
  caller -- ONE prepass , MANY rows ( the blocks-of-phis /
  phis-of-block faces ARE that caller ) ; the one-shot caller loses ,
  and the priority queue always loses .

## the prior round ( 2026-12-12 , the idfex round : the author 's 490d5e7 experiment examined , fixed , fuzzed , and the pq verdict measured )

## the ask

two turns , riding the standing protocol ( the upstream loop at open /
per-commit / close , the four docs , the zip with .git , one last loop
check ) : first " examine the upstream , test it and more " -- the
fetch answered origin/fix 78bd15a ( the author 's squash-re-take of
our last session 's tree : byte-identical by the diff , no contract
drift -- the re-run gates proved it : battery 12/0 , the fuzz TU 60
iters x 4 seeds 0 fails at 345,459 / 347,790 / 346,177 / 347,289
checks ) ; then " i mean pull , and see my preosed thing , with or
without pq , i think pq makes it so that we avoid visiting unwanted
edges " -- the fetch answered 490d5e7 " fuzz test and examine " :
idfex.hpp ( the author 's OWN draft of the proposed condensed idf
experiment ) + scc.hpp 's scc_has_cycle field . the round : examine it ,
make it work , test the pq claim with numbers , fuzz it , document it .

## where the round stood at open

- origin/fix @ 490d5e7 -- the experiment landed ORPHAN ( no TU
  includes it ) and mid-edit : the file DID NOT COMPILE ( the
  emission counter used inside enq_work before its declaration ) ;
  past that , the queue mechanics were broken five ways : the
  enqueue mark bit never set ( duplicate pushes forever ) , the
  record slots stored RAW ids while the closing sweep still read
  `>> 2` ( the family 's packed-payload discipline broken by the
  low-bit collision ) , deq_work popped the heap but returned the
  fifo record head AND never shrank queue_count ( the while never
  terminates , the heap dead weight ) , the seed mapping was
  unguarded ( the plain kernel 's junk tolerance lost ) , and the
  asserts demanded scc_count-sized buffers while the caller passed
  the 2n halves .
- the author 's SEMANTIC core was RIGHT : the cacon prepass once per
  df graph , the seed components mapped through scc_indices_of_node ,
  the scc_has_cycle emission bit is the exact cycle rule ( a
  component on a cycle throws its whole member row into the answer ,
  an acyclic seed component emits nothing , an entered component 's
  members all enter ) -- the derived rule and the landed bit agree .

## what shipped

- THE FIXES ( six , style-faithful , the structure and the
  greater{} spelling kept as authored ) : the counter declaration
  moved above the lambdas ; `work_que[node] |= 1` before the record
  write ; the record slots re-packed `|= node << 2` ( the sweep 's
  `>> 2` correct again ) ; deq_work re-shaped `pop_heap` +
  `return uninit_buffer[--queue_count]` ( the heap IS the queue , the
  work_que slots become the zero-out record alone ) ; the seed loop
  guarded `scc_member < scc_indices_of_node.size()` ; the asserts
  relaxed to `>=` for both halves ( the 2n buf : the mark half + the
  uninit heap arena ) . the packing-discipline comment added ( the
  ALGO ledger itself flags the uncommented trick as the family 's
  weakness ) .
- THE VERDICT ( the pq claim , measured ) : the probe
  ( scripts/idf_pq_probe.cpp , three seeds x 400 trials x 8 rows )
  runs the plain kernel , a no-pq fifo twin and the fixed experiment
  over the same condensations -- the member SETS equal on every
  query ( 0 mismatches x 9600 queries , the twin 's own entered-bit
  hole found and fixed on the way : a seed component reachable via a
  crossing edge must count as entered , the repo 's included flag
  already handled it ) ; **pq-reads == fifo-reads on 3200 / 3200
  queries per seed** -- the priority queue reads EXACTLY the same
  dag-row entries as the plain fifo ( the visited-skip is already the
  plain kernel 's own bit 0 guard ; the order buys nothing in reads ,
  it only pays the ~15-16 heap ops per query ) ; the REAL saving is
  the condensation 's : 53-55 % of the plain kernel 's per-row entry
  reads are intra-scc entries the canonical dag rows never carry (
  plus the collapsed parallel arcs ) , and the visits drop from
  ~17 node rows to ~8 component rows -- but the cacon prepass pays
  n + 3m ( ~277 units on these shapes ) before the first row , so
  COLD the experiment is ~4x the plain kernel and the break-even sits
  at ~7-8 rows per prepass on fat random frontiers ( the ssa.hpp
  per-var shape : 8 rows give V1 567 vs V0 637 total units -- the
  ~10 % win ; with the pq on top : 596 + the heap ops = the win
  halves ) . the order note : the reverse-topological ids walk DOWN
  the dag rows , so greater{} pops a topologically-EARLIEST component
  first -- the opposite of the stated " topologically last first "
  ( a less{} would match the intent ; either order reads the same
  rows , so it is a spelling note , not a correctness one ) .
- THE TESTS : the s86 fuzz round ( graph_fuzz/idf/s86_idfex_round.hpp ,
  appended after s85 , the stream stays put ) -- the plain kernel 's
  answer-set oracle per row ( the live cfg-derived df rows with the
  family 's own junk faces -1 / past-the-end , the random forests '
  richer scc structure , the degenerate shapes : the empty forest with
  junk defs , the lone node , the self loop , the 2-cycle ) , the
  has_cycle bit vs the brute intra-arc scan , the mark-half zero-out
  + the SAME-buf reuse discipline ( the heap arena is UNINIT scratch
  by its own name -- the zero-out contract covers the mark half
  alone , the fuzz 's whole-buf check was the round 's own landing
  bug , fixed to the first fn words ) . the battery 's idfex block
  ( graph_kernels_test.hpp , the numbers probe-verified before the
  pins ) : the condensation KAT ( the hand 2-cycle + self-loop +
  crossing shape , sccs { 3 } / { 2 } / { 0 , 1 } , has_cycle { 0 ,
  1 , 1 } , dag rows { } / { 0 } / { 1 } ) , the emission counts
  3 / 2 / 0 , the blocks-of-phis and phis-of-block faces vs the
  plain family ( the phis rows pinned verbatim ) .
- THE GATES : battery 12/0 ; the fuzz TU 60 iters x 4 seeds ( 1 / 2 /
  3 / 4 ) 0 fails at 350,063 / 350,297 / 345,939 / 347,496 checks ;
  ASAN+UBSAN clean on the focused s86 TU ( 3 seeds x 40 iters ) ;
  COVERAGE : idfex.hpp 100.00 % of 35 line-instances , scc.hpp
  100.00 % of 518 / 100 % of 124 branches ( the has_cycle branch pair
  lit ) , the s86 section itself 94.81 % of 77 ( the untripped
  fail-arms ) .
- THE DOCS : the ALGO entries ( the idfex family + the scc_has_cycle
  field , the four scc re-anchors 211 / 225 / 251 / 290 ) ; the
  COVERAGE idfex round ; this summary + the CONTINUE re-statement .
  the commit : 6fff517 ( one commit , the round folded ) ; the
  post-commit loop : behind 0 , clean .

## the prior round ( 2026-12-12 , the contract-migration round + the semicolor hoist : the author 's 2c586a8 rework examined , tested , the consumers migrated )

## the ask

one turn , riding the standing protocol ( the upstream loop at open /
per-commit / close , the four docs , the zip with .git , one last loop
check ) : " examine the upstream , test it and more " . the fetch
answered origin/fix moved 76ba63e -> 2c586a8 "." -- the author 's
re-take of OUR scc-analysis round ( the reset to it was the first
correction : the local 38c81aa was superseded , the mode-bit noise
retired with core.fileMode false ) , and the " more " read against
the ledger 's open threads ( the semicolor family 's allocation debt
) .

## where the round stood at open

- upstream at open : origin/fix @ 2c586a8 -- the author 's rework
  of the scc-analysis round : the compaction folded into the struct 's
  own canonicalize() member , the condensation build re-spelled as the
  transform / filter view pipeline ( the ( from-scc , to-scc ) pairs ,
  the crossing filter ) , the verbose banners dropped .
- the tree DID NOT PASS ITS OWN GATES : the rework silently moved the
  mechanical condensation to the CROSSING-ONLY contract ( the intra-scc
  arcs drop AT THE BUILD ) while every consumer still spoke the old
  self-loop-preserving contract -- the battery TU did not COMPILE ( the
  KAT 's static_assert mech_edges 3 vs the code 's 1 ) and the fuzz
  failed 11 checks on the first 12-iteration seed-7 run .

## what shipped

- THE EXAMINE : the 2c586a8 diff audited in full ( scc.hpp 's -94/+43
  the real change ; the test files pure clang-format alignment ) , the
  local superseded commit retired via the reset to origin/fix .
- THE MIGRATION ( the author 's code is the newest authority -- the
  filter view is deliberate , the ruling : the crossing-only contract
  is THE contract , the middle-face question with it ) :
  - the battery 's mechanical block ( edge_count 3 -> 1 , row { 1 , 1 ,
    0 } -> { 0 } , the banner re-stated to the crossing-only voice ) ;
  - the all-intra shape ( 4 -> 0 : every arc intra , nothing enters
    the dag ) ;
  - the compile-time KAT RE-SHAPED ( {{ 1 , 2 , 2 } , { 0 , 3 } , { } ,
    { } } -- the parallel pair keeps the two faces discriminated under
    the new contract : mech 3 ( both crossings kept ) vs cacon 2 ( the
    pair collapsed ) , scc_count 3 , scc_of = { 2 , 2 , 1 , 0 } -- the
    numbers PROBE-VERIFIED before the static_asserts were written , the
    13-line probe_kat_scc ) ;
  - the s85 fuzz 's mechanical multiset oracle ( the crossing filter
    added -- the oracle now appends per CROSSING edge ) ;
  - the ALGO family entries ( all four re-stated in the
    current-contract voice , the history and the landing-bug prose
    retired , line numbers re-anchored 209 / 224 / 248 / 284 , the
    canonicalize() member documented in the struct 's entry ) ;
  - the ledger : the self-loop ruling CLOSED , the two-walks fold
    resolved ( the author 's view pipeline ) , the unique+erase note
    re-stated ( the self-loop concern is gone -- the build filters
    them ) .
- THE SEMICOLOR HOIST ( the " and more " , the ledger 's open
  allocation debt on the KMS family ) : repair_monochromatic_edges 's
  per-conflicted-vertex used bitmap ( O ( #conflicts ) allocations )
  retired for ONE epoch-stamped scratch row per call -- stamp [ c ] ==
  the bumping counter marks c taken by the in-flight vertex , the
  epochs unique across the belt-and-braces rounds ( the equivalence to
  the cleared bitmap verbatim -- the naive v + 1 stamp would collide
  across the re-check rounds and could skip a live-free color , the
  counter avoids it ) , the resize-only growth rides the palette 's own
  growth . byte-identical by construction and by the gates .
- THE GATES : the battery 12/0 post-migration ; the fuzz 60 iters x 4
  seeds ( 424242 / 31337 / 7 / 7001 ) 0 fails , the CHECK COUNTS
  BYTE-IDENTICAL to the pre-hoist runs ( 342,016 / 349,079 / 348,959 /
  344,325 -- the hoist changed nothing observable ) ; ASAN+UBSAN on
  the focused s85 TU ( 3 seeds x 40 iters ) AND the focused s84
  semicolor TU ( 3 seeds x 40 iters ) clean ; the strict face 0
  warnings on every file the round touched ; COVERAGE : scc.hpp 100.00
  % of 516 line-instances / 100 % of 120 branches EXECUTED ( the
  canonicalize member lit , the retired skip arms took the branch count
  122 -> 120 with them ) ; semicolor.hpp holds its bar post-hoist (
  96.43 % / 99.20 % branches executed on the focused s84 TU ) .
- THE DOCS : the ALGO entries above + the repair entry 's hoist
  re-statement ; the COVERAGE scc + semicolor notes ; the CONTINUE
  head / ledger / shipped sections ; IMPORTANT.md +1 pitfall ( the
  SILENT CONTRACT DRIFT -- a green-looking upstream push can carry a
  contract change the battery still contradicts ; the first gate IS the
  battery , the static_asserts are the tripwire ) .
- THE SESSION 'S OWN LESSON : " examine the upstream " is not a fetch
  and a log read -- the fetch that answers " behind 1 " carries a
  rework that must be RUN ( the battery + a short fuzz FIRST ) before
  any correction ; the author 's "." commits carry semantics , the KAT
  static_asserts are the tripwire that names them .

## the prior round ( 2026-12-12 , the scc-analysis round : the author 's 76ba63e additions verified / fixed / fuzzed / documented -- the record below )

### the ask ( the scc-analysis round )

one turn , riding the standing protocol ( the upstream loop at open /
per-commit / close , the four docs , the zip with .git , one last loop
check ) : " add kms coloring to the graph lib -- varify , fuzz test ,
document and analize the newly added components in commits " . the KMS
coloring ( opt/semicolor.hpp , the semicolor + seeded-ramp rounds )
was already IN the lib -- the " newly added components in commits "
read against the author 's 76ba63e "." : FOUR components he landed
with ZERO tests , none of which had ever compiled .

### where the round stood at open ( the scc-analysis round )

- upstream at open : origin/fix @ 76ba63e "." -- the author 's re-take
  of the seeded-ramp round ( verified intact first thing : the battery
  12/0 + the 4-seed fuzz 0 fails on the pristine tree after the ONE
  compile fix the round had to make ) PLUS the new components :
  scc.hpp 's with_index / analysis / cacon_analysis family , csr.hpp 's
  joined_edge_range + the named-edge remove_duplicate_edges knob .
- the PRISTINE tree did not build : the analysis face 's `return
  ret_;` against a declared `ret` fails the whole include chain -- the
  battery TU dies at the first template instantiation .

### what shipped ( the scc-analysis round )

- THE VERIFICATION ORDER ( the round 's own lesson , now a pitfall ) :
  build FIRST , read the count / fill KEY AGREEMENT second . the
  battery gate caught the compile break ; the count/fill audit caught
  the OOB ( the analysis count keyed on edge.to -- row sizes = the
  component in-degrees -- while the fill buckets by edge.from -- the
  out-degrees : any component with in != out writes OOB , the 3-node
  hand shape already does ) ; the cacon audit caught the missing
  return ( UB at runtime , a hard error under constexpr ) riding a
  DISCARDED `std::ranges::remove` result kept alive only by the
  accidental in-place compaction + the -1 sentinel fill .
- THE FIXES ( scc.hpp ) : the ret_ typo ; the count re-keyed on
  edge.from ( matching the fill -- the count / prefix / fill now rides
  the make_basic_inv_forest_callbacked discipline verbatim ) ; the
  cacon re-spelled as the clean in-place compaction -- per row sort ,
  the write cursor ( never passing the read cursor -- the skipped
  slots are exactly the self loops and the duplicates ) , the row 's
  BEGIN slot rewritten ahead of its fill , the trailing resize -- the
  self loops DROP ( the ruling : " cacon " = the CANONICAL
  condensation , the mathematical object : sorted , duplicate-free ,
  self-loop-free ; the mechanical face keeps the multigraph rows
  including the intra-scc arcs ) ; banners on all four faces ( THE
  CONTRACT / COMPLEXITY , the clean-rows contract stated , the
  cursor-as-index discipline explained where it lives ) .
- THE TESTS : the battery 's scc_analysis_tests block -- the
  with_index pair ( the forest-vs-plain + the partition labeling ) ,
  the mechanical multiset rows on the hand shape , the canonical
  condensation ( the self-loop drop , the parallel-arc collapse , the
  csr invariant on the compacted dag ) , the all-intra + the
  parallel-crossing + the empty shapes , the compile-time KAT ( the
  constexpr-vector trap honored -- one lambda , the scalar verdicts
  static_asserted out ) , the joined_edge_range flat-triple pins , the
  dedup knob 's kept-pair face ( the lowest-index keeper rule , the
  dropped duplicates never fire the mapping , the kept table ) .
- THE FUZZ : the s85 round ( appended after s83 , the stream stays
  put ) -- the brute mutual-reachability partition oracle ( the
  with_index map answers exactly it ) , the slot-for-slot mechanical
  multiset oracle ( the dag rows == the per-edge appends in original
  order ) , the canonical set oracle + the row discipline pins (
  sorted / unique / self-loop-free ) + the DOWN-THE-ROWS pin ( every
  crossing edge walks down the row ids -- the reverse topological
  partial order ) , the degenerate rides ( the empty graph + the lone
  node through the SAME lambdas as the live draw -- the empty-dead
  instantiation lesson ) , the joined_edge_range triple-vs-per-row
  oracle , the named-edge dedup knob 's first-of-pair oracle with BOTH
  arms ( the plain face unchanged , the knob 's count / kept ids /
  var universe / invariant ) .
- THE GATES : the battery 12/0 ; the fuzz 60 iters x 4 seeds ( 1 / 2
  / 7 / 42 ) , 0 fails each ; ASAN+UBSAN on the focused s85 TU , 3
  seeds x 40 iters , 0 fails ; the strict warning face clean in every
  file the round touched ; COVERAGE : scc.hpp 100.00 % of 512
  line-instances / 100 % of 122 branches EXECUTED in the fuzz TU ( the
  named components all lit -- the degenerate rides are what light the
  empty arms ) .
- THE DOCS : ALGO 's four new scc.hpp entries + the joined_edge_range
  + the dedup-knob entries ( the landing bugs told in the entries --
  the count-key and the missing return are now part of the record ) ,
  the csr.hpp section re-anchored for the 76ba63e drift ( the hunk
  map : +4 past 248 , +6 past 898 , +13 past 922 -- the joined_edge
  insert , the ctor re-format , the dedup block ) , the COVERAGE note
  , IMPORTANT.md +2 pitfalls ( the cursor-as-index lesson , the
  untested-addition lesson ) , the CONTINUE head + the scc.hpp ledger
  section ( the bucket-sort alternative , the with_index
  materialization note , the missing middle face ) .
- THE PROBE DISCIPLINE paid twice : the exchange-prefix hand-trace
  was wrong twice in a row ( the fill 's cursor increments morph the
  starts into the ends -- the pop_back 's dropped total is what makes
  the BEGIN-only canon ) -- the 12-line probe_exchange settled it in
  seconds ( the pitfall now tells the story ) .

## the prior round ( 2026-12-11 , the seeded-ramp round : the greedy-initialized low_to_high knobs on the exp colorer -- the record below )

### what shipped ( the seeded-ramp round )

- THE KNOBS ( opt/semicolor.hpp , the exp colorer ) :
  - exp_init_e : sphere_v ( the existing random draw , d = n , the
    full Gram rank ) OR greedy_one_hot_v -- the graph 's OWN DSATUR
    labels , one axis per greedy color , d = k_g ( the rank-k_g
    embedding the reference 's " dimension at most k_g " spells ) ;
    every edge dot starts EXACTLY zero so F0 == | E | whatever the
    alpha ( pinned at compile time and in the fuzz ) ; the optional
    init_noise Irwin-Hall dispersion ( <= 0 draws NOTHING off the
    stream -- the noiseless bits stay exactly the one-hot ) .
  - exp_alpha_schedule_e : fixed_v ( the existing face , the live
    quiet-round gate ) OR low_to_high_v / high_to_low_v -- the
    linear blend of alpha_low ( 2.0 ) into alpha_high ( 20.0 )
    across the round cap , frac = round / max ( cap - 1 , 1 ) , the
    reference 's exact formula ; the ramped objective is
    time-varying so the quiet gate is OFF ( the full cap runs , the
    ramps never report converged ) and the potential fields tell the
    story at each round 's OWN alpha ( the end alpha lands EXACTLY
    on 20.0 / 2.0 -- the integral fracs , pinned ) .
  - the DSATUR seed kernel ( semicolor_detail_ns :
    greedy_saturation_color_ ) : the saturation-largest-first greedy
    , the pick by max ( saturation , clean degree ) with the lowest-id
    tie , the smallest free slot via the first zero bit of ONE
    presence-bit row per vertex -- PARALLEL ARCS IDEMPOTENT on the
    bits ( the row holds the neighborhood color SET , the family 's
    parallel-arc lesson answered structurally -- no epoch stamps
    needed ) , junk targets and self loops skipped outright ( the
    greedy-reads-raw-rows OOB lesson honored in-kernel ) , the
    palette ceiling maxdeg + 1 sizing the presence matrix exactly .
    O ( n^2 + E ) .
  - the k_g palette default : color_count = 0 on the seeded path
    answers the DSATUR count ( <= the degree bound , already
    computed junk-tolerant ) -- the reference 's k_max = k_g ; the
    sphere path keeps the degree bound .
- THE DIFFERENTIAL : the knobs are defaulted tail params -- every
  pre-existing call compiles unchanged and answers the SAME bits (
  the old-header shadow build : the four shapes ' colors byte-identical
  , the single-edge F0 / F / rounds to 17 digits , 505 rounds ) .
- THE TESTS : the battery 's semicolor_tests grew the
  greedy-seeded ramped knob faces on the four live shapes ( the
  F0 == | E | pin , the full-cap + end-alpha + k_g-dimension pins ,
  the high_to_low walk , the noise face , the determinism pair ) and
  the DSATUR kernel block ( the hand-traced C5 labels { 0 , 1 , 0 , 1
  , 2 } / count 3 , the K33 count 2 , the empty graph , the junk +
  parallel rows ) ; the compile-time KAT grew the seeded verdicts (
  F0 == 2.0 exactly , the 8-round cap , the end alpha == 20.0 , d ==
  the DSATUR count ) .
- THE FUZZ : the s84 round grew the seeded-ramp sweep -- the init x
  schedule matrix ( 2 x 3 faces , the legality oracle on each ) , the
  noise face , the determinism pair on the ask 's own face ( now with
  the noise draws -- the stream 's every bit decides the answer ) ,
  the DSATUR kernel 's own labels oracle + the k_g dimension
  differential ( the seeded descent 's d must equal the kernel 's
  count ) , the junk rows on the seeded face , the DSATUR empty guard
  . the ramp pins ride the pairs gate ( the edgeless draw
  early-returns the descent -- the first smoke run failed exactly
  there , the pin now gated ) .
- THE GATES : the battery 12 suites / 0 failed ; the fuzz 60 iters x
  4 seeds ( 1 / 2 / 7 / 42 ) , 0 fails each ; ASAN+UBSAN on the
  focused s84 TU , 40 seeds , 0 fails ; the strict face clean ( the
  lib TU + the instantiating probe TU ) ; COVERAGE : 96.53 % lines /
  99.19 % branches executed / 86.97 % taken in the fuzz TU ( two
  60-iteration runs ) -- THE NEW CODE 100 % LIT ( zero dark lines in
  the DSATUR kernel + the seed / schedule blocks ) , the residual
  the same classified defensive guards . the round re-learned the
  EMPTY-DEAD INSTANTIATION one more way : the on_progress closure 's
  descent instantiation never saw a greedy-seeded call ( the sweep
  faces all rode the dummy ) -- the noise face now rides the NAMED
  closure and the determinism pair carries the noise so BOTH
  closures light the draw loop .
- TWO TEST BUGS caught in flight ( the round 's own lessons , now
  pitfalls ) : the KAT AGGREGATE-ORDER SWAP ( the sixteen-field
  braced initializer cross-wired the verdicts -- " seed legality "
  reported the sphere descent 's non-convergence ; fixed by counting
  the fields against the initializers at the same time ) and the
  EDGELESS-DRAW pin gate ( the ramp pins failed on the zero-edge
  graphs before the pairs gate landed ) .
- THE DOCS : ALGO 's semicolor section fully RE-ANCHORED ( the drift
  rule -- every citation re-pointed at the delivered file ) + the new
  greedy_saturation_color_ entry + the descend / faces / structs
  entries rewritten for the knobs ; IMPORTANT.md +2 pitfalls ( the
  aggregate-order swap , the ramped-schedule gates + the edgeless
  draw ) ; the COVERAGE note ; the CONTINUE ledger ( the
  rank-constrained face marked PAID -- the greedy seed IS the k_g-rank
  embedding ; the greedy-count palette default marked PAID on the
  seeded path ) .


## the mid-loop landing ( 59a0c2e "." , absorbed the same session )

- the post-commit loop fetch answered ONE new upstream commit : 59a0c2e
  "." -- the "." -message trap AGAIN carrying real content : the
  author 's own RE-TAKE of the semicolor round ( the same files , the
  same shapes : semicolor.hpp + the s84 fuzz + the battery tests + the
  five docs ) . the token-stream comparison answered IDENTICAL -- his
  tree is MY 465d349 round RE-FORMATTED ( the clang-format line-wraps
  , ~100 lines of joins and splits in semicolor.hpp alone ) , and the
  five doc files ride BLOB-IDENTICAL . published-beats-regenerated :
  the rebase --onto took his re-take as the base and replayed the
  seeded-ramp round over it ( five small conflicts , every one the
  new-content side winning , his re-wrapped old lines underneath ) .
- the re-anchoring lesson paid AGAIN ( the drift rule ) : his re-format
  shifted the file 's lines -- every ALGO / CONTINUE citation re-measured
  against the MERGED tree ( the +1s and -2s above ) .
- the post-rebase gates ALL re-run : the battery 12/0 , the fuzz 4
  seeds x 60 iters 0 fails , ASAN+UBSAN 0 fails , the strict face
  clean , and the DEFAULT-path differential still bit-identical (
  the four shapes ' colors , the single-edge F0 / F / 505 rounds to
  the last digit ) -- his formatting is semantics-free , exactly as
  the token comparison claimed .

## the prior round ( 2026-12-11 , the semicolor round : the author ’s KMS paste restyled + the exponential SDP relaxation + the hang hunt -- full record below )

### the ask

one turn , riding the standing protocol : " make the new color algorithm author style make it a header constexpr and more if possible try to improve its algorithmic complexity and such do fuzzing and coverage and doc for it " -- the 94731e8 paste PLUS the exponential-potential variant spec’d in full .

### where the round stood at open

- upstream at open : origin/fix @ 94731e8 " make this work and author
  style " -- the author 's own landing of the paste . the tree 's
  semicolor.hpp was ( 1 ) SYNTACTICALLY BROKEN ( the destructured
  binding at l.483 lost its bracket -- the display-eaten-bracket
  pitfall , confirmed AGAIN , this time in the landed file ) , ( 2 )
  not the repo 's style at all ( namespace kms , <random> , no
  version_v , no CSR , a KMS_NO_MAIN-guarded main ) , ( 3 ) NOT
  included anywhere ( the opt/alllib.hpp umbrella never got the guard
  -- the silent-absence trap the __has_include family carries ) , and
  ( 4 ) documented NOWHERE ( the ALGO catalog never heard of it ) .
- the four docs carried the AES round 's state ( the cipher at the
  mjz_lib root , the minijzc vendor re-synced ) -- nothing about the
  coloring family .

### what shipped

- THE REWRITE ( opt/semicolor.hpp , 1160 lines , the whole family in
  the repo 's own voice ) : every double SELF-COMPUTED ( cx_sqrt_ by
  Newton off the exponent-halving bit seed with the parity rescale ,
  cx_exp_ by the 2^k-reduced 18-term Taylor pair with the two-part
  ln2 , cx_floor_ by mantissa masks -- no libm face anywhere , so the
  pipeline is constexpr on every box and BIT-IDENTICAL across boxes )
  ; the splitmix64 rng with the Irwin-Hall-12 normal stand-in ( one
  stream threads the whole pipeline , the rng passes BY REFERENCE ) ;
  the cyclic Jacobi eigensolver over TWO FLAT n*n arenas ; the POCS
  kernel ( find_vector_coloring ) with the paper 's over-relaxation
  and the best-iterate factoring ; the KMS engine ( kms_engine_t --
  the Wigderson splits , the random-center capture , the Lemma-5.1
  recursion ) ; THE EXPONENTIAL RELAXATION (
  descend_exponential_potential -- the spec 's exact box : g_v =
  alpha sum_u e^alpha<x_v,x_u> ( x_u - <x_v,x_u> x_v ) , the capped
  sphere step x_v <- normalize ( x_v - eta g_v min ( 1 , 1/||g_v|| ) )
  , the quiet-round exit , the report CARRYING the vectors ) ; the
  shared rounding tail ( k random centers , argmax , the first-fit
  repair , the compaction ) ; the six-phase on_progress events face +
  the plain pair faces ( color_graph_sdp / color_graph_sdp_exponential
  ) . wired into opt/alllib.hpp .
- THE HANG HUNT ( the fuzz 's own find , three real bugs ) : ( 1 ) the
  ONE-PASS degree init merged the mark pass into the count pass --
  the not-yet-marked neighbors under-counted , the removal decrements
  underflowed uintlen_t-huge , and the Wigderson loop never satisfied
  its break ( 29 MILLION iterations , the s84 fuzz caught it at
  iteration 2 -- the instrumented-loop hunt with per-iteration
  counters , the SIGTERM phase tracker refused to build , the
  input-dump probe finally pinned it ) ; fixed by the two-pass init .
  ( 2 ) the PARALLEL-ARC Nv multiset -- a row with duplicate targets
  put a vertex twice in the neighborhood , the per-arc decrement loop
  double-decremented the hub degree to -2 ( the probe : n=3 , row 0 =
  [ 2 , 2 ] , row 2 = [ 1 , 0 , 0 ] , |S|=1 , maxdeg=4294967294 )
  ; fixed by the epoch-stamped DISTINCT-neighbor walks ( the
  layout.hpp trick , now in the family ) . ( 3 ) the greedy-default
  palette call read the junk rows RAW ( color.hpp 's greedy is
  main-born and indexes colors [ j ] for raw targets -- the ASAN
  heap-buffer-overflow on the fuzz 's junk-target face ) ; fixed by
  computing the degree upper bound in-kernel ( max clean out-degree +
  1 ) instead of calling the greedy at all . TWO MATH BUGS the
  validation sweep caught before any of it landed : the log2e literal
  0x1.71547652B82FEp+1 was the DOUBLED constant ( exp off by 6e-8 at
  x=1 -- p+0 is the correct spelling ) and the ln2_hi mask literal
  carried 17 hex digits ( silently truncated ) ; the floor 's
  positive path also added a spurious mantissa increment ( every
  positive non-integral floored UP one ) -- the 2-ulp validation
  sweep vs libm over [ -60 , 60 ] x 120k points now reads sqrt 1 ulp
  / exp ~ 12 ulp worst .
- THE EXPONENTIAL VARIANT 's own bug : the fixed-eta first-round
  overshoot could RAISE the potential ( the monotone gate failed at
  seed 1000006 ) -- the capped step ( the per-vertex gradient rescaled
  when its own norm exceeds one , the angular step stays <= eta
  radians ) keeps the descent non-exploding while the small gradients
  ride unscaled .
- THE GATES : the battery ( graph_kernels_test.hpp 's new
  semicolor_tests -- the 2-ulp math pins , the splitmix same-bits pin ,
  the COMPILE-TIME KAT : both pipelines run INSIDE the constant
  evaluation and the static_asserts pin legality + counts + tau +
  the descent 's monotone verdict ( the transient-vector discipline
  -- a constexpr vector VARIABLE cannot persist , the verdicts must
  be scalars out of the evaluation ) , the runtime shapes C5 / K4 /
  Petersen / K33 / K8 with the singleton-fallback pin and the
  single-edge convergence pin ( 505 rounds to the 1e-6 tolerance ,
  the potential under 0.01 near the e^-5 floor ) ) -- 12 suites / 0
  failed . the s84 fuzz round ( ONE instantiation for the degenerate
  and live shapes alike , the legality oracle , the count bounds , the
  determinism gate , the events stream , the junk-target tolerance ,
  the k / alpha / eta knob sweep , the kernel faces directly -- the
  empty guard , the C5 tau contract ( NOT the clique : the 4-simplex
  bound -1/3 is above the -1/2 + eps target , the SDP honestly
  infeasible there -- the first fuzz draft failed exactly this ) ,
  the broken-coloring repair oracle ) : 60 iterations x 4 seeds
  ( 1 / 2 / 7 / 42 ) , 346k+ checks per run , 0 fails ; the named
  shapes extended with K8 ( the unaccepted-capture singleton site )
  , K16 and the 20-cycle ( the wide t_cap branch ) . ASAN+UBSAN on
  the focused s84 TU : 40 seeds , 13k checks , 0 fails , and it
  CAUGHT the greedy-OOB above . the strict warning face clean .
  COVERAGE : 96.18 % lines / 99.32 % branches executed in the fuzz
  TU alone ( the battery covers the convergence + empty-events +
  singleton paths on top ) -- the residual dark is the defensive
  guards ( nan / inf / denormal / the paranoia slot ) and the
  probabilistic unaccepted-capture tail , documented as such .
- THE DOCS : ALGO.md 's new semicolor section ( 11 entries , every
  line citation anchored to the delivered file , the complexity lines
  with the typical / worst / amortized split the ledger demands ) ;
  IMPORTANT.md +6 pitfalls ( the one-pass underflow , the
  parallel-arc set , the constexpr-vector KAT , the hex-literal
  trap , the clique-is-not-vector-3-colorable , the greedy-reads-raw
  ) ; the CONTINUE ledger carries the family 's open todos .

## the prior round ( 2026-12-11 , the 635b3d6 absorption : the cipher 's root-home re-restore + the AES gate + the minijzc vendor re-sync )

## the ask

one turn , riding the standing protocol ( the upstream loop at open /
per-commit / close , the four docs , the zip with .git for BOTH repos ,
one last loop check ) : the session-start nudge carried the minijz
collatz audit terminal ( --print-ir --emit=c on
examples/audit/aa11_collatz.mjz , oracle 118 9232 305643 == compiled ,
the SSA/destroy dumps green ) plus " also pull
https://github.com/Mjz86/minijzc " and " also test the new AES " .

## where the round stood at open

- upstream at open : origin/fix @ 635b3d6 " updated algo " -- the
  author 's re-land of the u128 round . the commit absorbed the whole
  doc+test payload ( ALGO re-anchored to the u128 face , aes_test.hpp
  u128-rewired , SESSION_SUMMARY/CONTINUE/IMPORTANT reshaped ) but the
  aes.hpp FILE ITSELF was dropped : graph/opt/aes.hpp deleted ( -317 )
  , its opt/alllib.hpp guard removed , and a NEW ` #if
  __has_include("aes.hpp") ` include added to the ROOT
  mjz_lib/alllib.hpp -- a MOVE whose new-home file never landed ( the
  git-add-u shape , the FOURTH drop , and the first that was a move )
  . the tree built green ( the guards hide the absence ) while
  aes_test.hpp 's ` #include "../opt/aes.hpp" ` pointed at nothing and
  ALGO documented a file the tree did not carry .
- the minijzc side : main @ 26ab350 ( the author 's own vendor re-sync
  note -- the vendored mjz_lib " mirrors the String fix branch @
  0a90f1d " , a hash our rebuilt history does not carry ; content is
  the u128 face , so classify by CONTENT per the round-TEN pitfall )
  . the vendor itself is gitignored and rides the zip -- a fresh clone
  has NO mjz_lib , so the re-vendor is always the first minijzc task .

## what shipped

- THE ROOT-HOME RE-RESTORE ( the absorption debt ) : mjz_lib/aes.hpp
  rebuilt at the home the author 's umbrella edit names -- his own
  8d76c6f text ( blob 43b50cc , the u256 face ) as the base , the
  u128 reface re-applied exactly per the ALGO contract ( the 12
  exact-byte replacements , each refusing a zero-match ) : the two
  faces take the block as uintN_t<version_v,128> and answer a u128
  ( the key stays the full u256 ) , u256_from_le_bytes generalized to
  u_from_le_bytes<version_v, n_bits, n_bytes> ( static_assert
  n_bytes <= n_bits/8 ) , the banner restated ( nothing rides a wider
  carrier ) , the include + guard re-homed ( "uintN.hpp" ,
  MJZ_SRC_aes_FILE_ ) . the namespace STAYS graph_ns::opt_ns ( the
  author kept aes_test.hpp 's ` using opt_ns::... ` spellings in his
  re-land , and the all-non-test-in-graph_ns ruling stands -- the
  FILE moved , the namespace did not ) .
- the two companions : aes_test.hpp 's include repointed ( ../opt/
  aes.hpp -> ../../aes.hpp , the banner line updated ) and
  scripts/aes_runner.cpp recreated ( the -lcrypto TU the docs claim
  -- it was lost with the never-pushed trio ; the doc-claims-vs-tree
  check caught both ) .
- ALGO 's aes section re-anchored to the re-homed file : the section
  retitled " aes.hpp ( the mjz_lib root ) " , the family banner names
  the root-umbrella ride , every line citation re-anchored ( 62 / 71 /
  88-102-114 / 128-135-143-151-153 / 165 / 196..236 / 262 / 287 -- the
  rebuilt file drifted +2/+3 from the banner reface , the re-anchor
  rule applied ) .
- THE AES GATES ( " also test the new AES " ) : the compile-time KAT
  battery fires in the runner build itself ( both word orders ) ;
  runtime seed 1 x 2,000 = 12,028 checks 0 fails ; seeds 2/3/4 x
  20,000 = 3 x 120,028 checks 0 fails ; ASAN+UBSAN 2,000 iters clean
  ; the strict warning face clean on gcc ( the full -W set ,
  -fsyntax-only ) ; the root-umbrella face proven by a live-call TU
  through mjz_lib/alllib.hpp ( the include the author added now finds
  its file ) ; AND the same battery against the VENDORED copy ( the
  minijzc-side mjz_lib , seed 42 x 3,000 = 18,028 checks 0 fails --
  the vendor is the tested face , not a copy of faith ) .
- THE MINIJZC VENDOR RE-SYNC : the vendored mjz_lib rebuilt as the
  byte-mirror of the restored String tree , cmake obtained ( pip
  wheel -- the box had none ) , the FULL build green on the vendor
  ( minijz + minijz_unit_tests , the header-only TU = the second
  instantiation oracle ) , and the gates re-run : units 6495/0 ,
  selftest 208/0 , demo 206/0 , --fuzz=100 window 0 mismatches ,
  --fuzz-kernels=8000 clean . no consumer-code changes ( the vendor
  is gitignored -- it rides the zip , exactly the author 's 26ab350
  shape ) ; the minijzc CONTINUE/SUMMARY carry the vendor-re-sync
  note .
- the graph gates on the String side : battery 12/0 , graph fuzz
  smoke 60 iters ( 344,386 + 1,261,658 div-magic checks , 0 fails ) .

## the landmines

- THE MOVED-FILE RE-LAND ( the new pitfall , logged in IMPORTANT ) :
  an umbrella include edit that names a NEW home is the signature of a
  move the re-land dropped -- restore at the NEW home ( the umbrella
  names it ) , repoint the direct includers , and re-anchor the docs ;
  restoring at the OLD home leaves the author 's own edit dark and
  quietly reverts his move . AND THE MID-LOOP PAYOFF : the author
  landed his own root file TWENTY MINUTES after his re-land ( 41766ef
  " Create aes.hpp " ) -- a full REDESIGN ( the struct faces ) , not
  the restore 's content . published-beats-regenerated again : the
  merge took his file ( --theirs ) , the restore retired as the base
  , and the rewire rode his faces . the restore 's value was holding
  the home + the gates , never the bytes .
- the aes.hpp line drift after the reface is NON-UNIFORM ( +2 before
  the byte faces , +3 past the u_from_le_bytes insertion -- the
  extra template param line ) -- the ALGO re-anchor rule exists for
  exactly this and was applied rather than trusted .

## the mid-loop landing ( 41766ef , absorbed the same session )

- upstream moved MID-LOOP ( the post-commit fetch ) : origin/fix @
  41766ef " Create aes.hpp " -- the author 's OWN root file , a
  complete redesign : ` mjz::aes_state_t<version_v> ` , the explicit
  ctor takes the 32-byte key and expands the 240-byte schedule ONCE
  ( the schedule-reuse contract the free-function faces never had ) ,
  ` encrypt_block ` / ` decrypt_block ` take and return the 16-byte
  byte arrays , the whole thing in the C++20 ranges voice ( views::
  iota index walks , ranges::transform/for_each/rotate/copy_n ) ,
  namespace mjz , guard MJZ_SRC_OPT_aes_FILE_ kept . the merge took
  his file over our restore ( --theirs , published-beats-
  regenerated ) ; the probe against FIPS C.3 + OpenSSL PASSED on his
  faces before any rewire ( the constexpr KAT fires in the compiler )
  .
- THE REWIRE : aes_test.hpp rewritten to the struct faces -- the KAT
  table kept verbatim ( the same seven vectors ) , the byte builders
  ( le_bytes_of ) replace the uintN_t limb faces , the two VERSION
  instantiations replace the two word orders ( the struct is
  version-templated ; the byte faces carry no word order ) , the
  fuzz draws THREE blocks per key through ONE cipher object ( the
  schedule-reuse contract pinned by construction ) , the OpenSSL
  differential + the roundtrip kept . ONE API lesson : the block
  faces are MUTATING members ( they write the state scratch ) -- the
  cipher local is NOT const ( the first draft 's const cipher died
  at the qualifier check ) .
- ALGO 's aes section rewritten for the struct design ( the nine
  entries : the struct + the GF five + the tables + the six
  primitives + the schedule + the ctor + the two faces ) with the
  honest complexity lines ( everything fixed-size , the once-per-key
  schedule , the mutating-member note , the dead rcon slot 0 ) .
- THE GATES on the author 's faces : compile-time KATs both version
  instantiations ; seed 1 x 2,000 = 36,028 + seeds 2/3/4 x 20,000 =
  3 x 360,028 checks 0 fails ; ASAN+UBSAN clean ; the strict warning
  face clean ; battery 12/0 ; graph fuzz smoke 30 iters 177,631 +
  652,474 div-magic checks 0 fails .
- THE MINIJZC TASK COMMITS ( the same fetch ) : 5c3969b added the
  emitted aa11_collatz.c then fb112e3 removed it with the task line
  " the string upstream has tasks to do , such as AES , but this
  upstream also has task of minimizing gotos in emitted C " -- the
  collatz audit C is the reference target for the goto-minimization
  round ( the open threads : try_if 's terminal-arm ladder behind the
  j == NONE bail , the && double-test recovery ) .

## the second mid-loop landing ( 6287a17 , absorbed the same session )

- upstream moved AGAIN ( the post-commit fetch ) : 6287a17 " updated
  algo " -- the author 's own refinement of his cipher : every member
  moved to MJZ_CX_AL_FN ( the always-inline constexpr flavor ) , and
  the public faces became CONST wrappers ( encrypt_block /
  decrypt_block copy the struct and run the private mutating
  encrypt_block_impl / decrypt_block_impl over the copy -- the
  thread-safety note the ALGO section carried as a weakness , PAID by
  the author himself ) . the merge was clean ; ONE compile stop on
  his side : decrypt_block 's body passed ` plaintext ` ( the encrypt
  parameter ) to decrypt_block_impl -- a copy-paste typo , the fix is
  the one token ` ciphertext ` .
- the gates re-run on the refined faces : the compile-time KAT battery
  ( both version instantiations ) , seed 1 x 2,000 = 36,028 + seed 5
  x 20,000 + seed 9 x 3,000 = 54,028 checks 0 fails , ASAN+UBSAN
  clean , the strict warning face clean , battery 12/0 .
- the test rode the new contract : the cipher locals are CONST now (
  the faces are ) ; ALGO re-anchored again ( the impl pair entry , the
  const-face entry , the retired mutating note , the copy-per-call
  weakness stated ) .
- THE MINIJZC TASKS ( the same fetch ) : 798e060 the Ghidra-O3 note (
  " idk how gcc+ghidra O3 produced so much less gotoes " -- the O3
  dump 's maxalt tests carry NO copy chains : the coalescing lever )
  and 624b91c the CLI ask ( emit plain unstructured C + create and
  fuzz-test the C emitter ) -- BOTH landed the same session on the
  minijzc side : the goto-minimization round ( the short-circuit
  recovery , the terminal-arm no-join form , the entry-first arm
  walks , the label sweep 's brace pass , the size-gated
  shared-suffix cut -- the collatz 34 -> 22 gotos , the corpus
  159 -> 142 , every gate green incl the strong native gate ) and
  the CLI round ( --emit=c-plain , --fuzz-c-emitter , the selftest
  riding K=4 of it ) .

## the prior round ( 2026-12-11 , the 99bcd55+22d1969 absorptions : the AES file re-restore then the u128 block&ret task + the short-circuit theory round )

## the ask

two turns , riding the standing protocol ( the upstream loop at open /
per-commit / close , the four docs , the zip with .git for BOTH
repos , one last loop check ) :

" whats the reason for an empty else block just to have it block
another blocks structure via a goto , is this what structure.hpp
gave ??! " ( with the minijz-generated fz3.c pasted ) , then " read
important.md , also , is a short circuit a structured program ? " ,
then the session-end nudge ( " why no zip ? " ) .

## where the round stood at open

- upstream at open : origin/fix @ 99bcd55 -- the author 's dot
  re-land of the AES round , and the round-NINE apply shape a THIRD
  time : the commit carried the round 's DOC edits ( ALGO +67 ,
  IMPORTANT +26 , SESSION_SUMMARY +90 , CONTINUE reshaped , the two
  alllib __has_include guards ) but NOT the three NEW files (
  opt/aes.hpp , test/aes_test.hpp , scripts/aes_runner.cpp ) -- the
  tree built green ( the guards hide the absence ) while ALGO
  documented functions the tree did not carry . the pitfall is
  logged ( the green-build lying-docs trap ) .
- the previous session 's local commits and the delivered zips were
  lost with the sandbox ( re-cloned from origin ) -- the only
  surviving spec was the ALGO.md the author himself landed .
- the minijzc side : main @ d53baa0 ( the silent-arm round , the
  fz3.c ask 's answer ) , one ahead of origin/main @ 7f42bec ,
  unpushed .
- MID-LOOP ( the per-commit fetch ) : upstream landed TWO more --
  22d1969 the author 's own completion of the re-land ( his
  opt/aes.hpp + test/aes_test.hpp , the ORIGINALS with the original
  six pinned vectors ) and 8d76c6f " make the algo use 128 uint
  block&ret " ( a .gitignore-only diff -- the empty-commit-as-prompt
  pattern : the message IS the task ) .

## what shipped

- THE ANSWERS ( pure analysis , no code ) : the empty-else/goto
  shape is NOT structure.hpp 's doing -- the SESE engine only
  classifies ( the dom/pdom/loop tables + the removed cross /
  irreducible list ) ; the visible artifacts are the C emitter 's
  own ladder falling to the routed form , verified end to end by
  repro ( sc5-sc8 : guard-goto + bare labeled merge + the label
  squatting inside else braces ) and by --print-ir traces . the
  anatomy : the && lowering is a DOUBLE test with a SHARED false
  merge ( left-test b0 / right-test b1 -> merge b3 -> join b4 ) ;
  with the result dead the merge empties ( phi-DCE ) ; try_if( b0 )
  refuses on arm OVERLAP ( the true-arm flood runs through the
  merge -- " the arms re-converge before the join " ) ; the
  right-test 's false edge ( b1->b3 ) is a genuine step-4 CROSS
  edge ( none of a dom b / b dom a / b pdom a -- the true path
  skips the merge ) ; TAILDUP deletes joins outright on small
  tails ( both arms return , pdom NONE , the line-856 bail ) .
  the THEORY answer : a short circuit IS structured control flow
  ( Boehm-Jacopini selection -- the diamond , SESE by
  construction ; a program built from pure && is exactly as
  structured as its nested-if desugaring ) ; the fz3.c artifacts
  are the boundary , not the counterexample ( Kosaraju 1974 : the
  escape family -- &&/||/?: conditionals , break/continue/return
  scoped jumps , goto the unstructured remainder ) .
- THE RE-RESTORE ( the absorption debt , the round 's code work ) :
  the three dropped files REBUILT from the ALGO.md contract ( the
  author accepted the doc -- it IS the spec ) + FIPS-197 + an
  OpenSSL-backed python oracle ( scripts/aes_reference.py on the
  delivery side ) : opt/aes.hpp verbatim to the ALGO entries (
  le_byte_of / u256_from_le_bytes / the GF(2^8) trio / the three
  computed tables / make_schedule256 / the seven round primitives /
  the two constexpr faces , the byte contract kept -- key = the
  full u256 's 32 LE bytes , block = the low 16 , answer
  zero-extended , everything through nth_word ) ; test/aes_test.hpp
  ( the FIPS C.3 vector + SIX REGENERATED pinned vectors -- every
  answer verified against OpenSSL EVP when generated , the six
  originals were lost with the sandbox -- the published-table pins
  sbox[0..15] + rcon[1..8] + the C.3 schedule row 32..63 , the
  COMPILE-time static_assert battery on BOTH word orders , the
  runtime re-check , the 12-check live EVP differential per draw ,
  the carry contracts , the roundtrip , the typed cmdline spec
  --iters/--seconds/--seed/--quiet ) ; scripts/aes_runner.cpp ( the
  -lcrypto TU ) . TWO landmines on the way , both the old flavor :
  the schedule-row pin typed from the display split 1a5da4c1 as 1a
  a5 da 4c ( the eyeball trap -- the mechanical python diff caught
  it , byte 25 ) , and gf_inv first spelled as the 15-mul
  square-and-multiply loop where the ALGO contract pins the 13-mul
  chain ( a^127 by 6 squarings + 6 muls , then the final square )
  -- the complexity line IS the contract .
- THE ABSORPTION + THE u128 TASK ( the loop 's second half ) : the
  merge resolved --theirs on both files ( his originals are the
  base , our rebuilt pair retired -- published-beats-regenerated ,
  exactly the contingency the CONTINUE note carried ) ; then the
  task on his base : the two faces now take the block as
  uintN_t<version_v,128> and answer a u128 ( the key stays the
  full u256 ) -- u256_from_le_bytes generalized to
  u_from_le_bytes<version_v, n_bits, n_bytes> ( static_assert
  n_bytes <= n_bits/8 ) , the banner byte contract restated ( the
  block IS the full u128 , nothing rides a wider carrier ) ; the
  test rewired in place : the KAT table 's pt/ct rows dropped
  their zero high limbs , the u128_limbs builder + the
  dump_answer128 face , the fuzz draw 's block a random u128 ,
  and the old u256 carry contracts retired with the wider carrier
  ( no high half to ignore , no zero-extension to check -- the
  remaining contracts : enc-vs-openssl , dec-vs-openssl , the
  roundtrip , both word orders ) .
- THE BYPRODUCT FINDING ( minijzc 's next round , logged in its
  CONTINUE ) : try_if 's terminal-arm ladder ( emit_c_impl.hpp
  ~964 ) sits BEHIND the j == NONE bail ( ~856 ) -- a branch whose
  arms both return ( the taildup 'd guard shape , fz3 's L73 ) can
  never take the terminal then-only form even when it exists ;
  fz3 's ` if ( r1 >= 0 ) goto L6 ; ` could be ` if ( r1 < 0 ) {
  ... } ` .

## the gates

- the AES TU ( the u128 face ) : seed 1 x 2,000 : 12,028 checks 0
  fails ; seeds 2/3/4 x 20,000 each : 3 x 120,028 checks 0 fails ;
  ASAN+UBSAN 2,000 iters clean ; strict face clean under the full
  -W set on gcc ( the runner TU ) .
- battery 12/0 ( aes.hpp rides the aggregate again through the
  __has_include guard ) ; graph fuzz smoke 60 iters : 349,151
  checks + 1,290,054 div-magic , 0 fails .
- ALGO 's aes.hpp section re-anchored to the refaced file ( the
  u_from_le_bytes entry for the retired u256_from_le_bytes , the
  face entries ' key-u256 / block-u128 split , the verified-by
  lines restated for the u128 battery ) .
- the earlier rebuilt-pair gates ( the u256 face , before the
  author 's originals landed ) : the same battery shape all green
  ( 24,016 + 3 x 240,016 checks , ASAN , both strict faces ) --
  the pair retired unmerged into the author 's files .

## the prior round ( 2026-12-11 , the e22497a absorption + the constexpr AES-256 round )

## the ask

" write a constexpr AES256 algo ( one encrypt one dycrypt , both
taking 2 u256 and outputing one u256 ) compile ans test it seperately
( the file in grapg/opt and graph.test) from the fuzzing of graph ,
the u256 should use the existing lib big ints , and the fuzz should
compare the result to the real deal " -- riding the standing
protocol ( the upstream loop at open / per-commit / close , the four
docs , the zip with .git for BOTH repos , one last loop check ) .

## where the round stood at open

- upstream at open : origin/fix @ e22497a -- the author re-landed
  our delivered 3bb0282 state behind a clang-format pass ( the
  fifteen rewrapped files , the diff line-wrapping ONLY -- verified
  tree-vs-tree before judging ) ; no new task rode the commit ( the
  message is the empty dot ) .
- the baseline on our side : eight commits ahead , battery 12/0 ,
  the 95.21 % coverage numbers standing .

## what shipped

- THE ABSORPTION ( 1140025 ) : ` git merge -X theirs e22497a ` --
  his format pass becomes the base ; the post-merge diff vs
  upstream over mjz_lib/ is EMPTY ( the whole lib byte-identical to
  his tree ) .
- THE CIPHER ( opt/aes.hpp ) : the constexpr AES-256 single-block
  pair , FIPS-197 exactly -- aes256_encrypt_block<version_v> ( key ,
  block ) / aes256_decrypt_block<version_v> ( key , block ) , both
  uintN_t<version_v,256> in and out over the lib 's own fixed big
  ints . the byte contract : the key IS the full u256 ( its 32
  little-endian bytes = the FIPS key bytes ) , the block rides the
  LOW 128 bits ( high half ignored , stated at the face + fuzzed ) ,
  the answer zero-extended the same way -- every byte view spelled
  through nth_word so the version 's word storage order never leaks .
  the tables are COMPUTED by their constexpr factories ( the GF ( 2^8
  ) inverse by a^254 squaring + the affine map -- no hand-copied byte
  in the lib ) , the 240-byte schedule + the 14 rounds run equally
  at compile time and at runtime .
- THE STANDALONE TEST ( graph/test/aes_test.hpp + scripts/
  aes_runner.cpp , linked -lcrypto , NEVER part of
  run_all_graph_tests -- the battery stays OpenSSL-free , the
  alllib.hpp NOT-part block documents it ) : the known-answer
  battery ( the FIPS-197 appendix C.3 vector + six pinned vectors ,
  generated + verified against an independent OpenSSL-backed python )
  at COMPILE time ( static_assert , both directions ) and again at
  runtime ; the two word orders ( the default version AND a
  big-endian-words flavor -- the uintN_t storage face no lib
  consumer had ever instantiated ) ; THE REAL DEAL differential (
  the fuzz draws random full-width keys + blocks and compares both
  faces byte-for-byte against OpenSSL 's own AES-256-ECB single
  block , EVP , padding off ) ; the carry contracts ( junk in the
  block 's high 128 bits ignored , the answer 's high 128 bits zero
  ) ; the roundtrip . the CLI is the fuzz 's own typed-spec route (
  --iters / --seconds / --seed / --quiet , the same cmdline.hpp
  machinery ) .
- THE DEBUG ARC ( the pitfall pair , see IMPORTANT.md ) : the KAT
  failed on the FIRST clean build -- the inv_mix_columns matrix rode
  two wrong rows ( 11 14 9 13 / 9 13 11 14 where the FIPS inverse
  circulant wants 9 14 11 13 / 11 13 9 14 -- typed from memory ) ,
  and the first python " reference " itself lied ( pow ( a , 254 ,
  256 ) is INTEGER modpow , not GF ( 2^8 ) exponentiation -- the
  sbox it built had every even entry 0x63 ) . the round-by-round
  probe ( the named step functions made it cheap : schedule ,
  ark0 , rd1 , rd2 , output each dumped + compared ) localized it
  in minutes : encrypt was right everywhere , decrypt wrong
  everywhere , compile-time and runtime agreeing on the wrong
  answer ( a real constexpr-vs-runtime divergence was ruled OUT by
  the constexpr-variable dump probe ) .
- THE STRICT-FACE FIND ( the BE-first-instantiation ) : the AES
  test is the FIRST consumer ever to instantiate uintN_t under a
  big-endian-words version -- and the strict warning face fired
  -Wsign-conversion INSIDE uintN.hpp 's own internals ( the
  `(word_count - 1) - i` BE branch of nth_word under int-literal
  calls ) . the call sites now ride uintlen_t ( the repo rule :
  never int literals into nth_word ) ; the uintN.hpp internals
  themselves stay untouched ( the warning only exists under the
  int-arg spelling , which nothing in the lib spells ) .
- THE GATES : the AES test itself ( seed 1 : 12,028 checks 0 fails
  ; seeds 2/3/4 x 20,000 iters each : 720,084 checks 0 fails
  total ; ASAN+UBSAN 2,000 iters clean ; strict face clean under
  the full -W set on gcc -- no clang on this box ) ; battery 12/0
  ( the aes.hpp include chain rides the aggregate now ) ; graph
  fuzz 60 iters 346,784 + 1,280,316 div-magic checks 0 fails (
  the post-absorption smoke ) .

## the prior round ( 2026-12-11 , the 7e0b5e1 absorption + the coverage increase )

## the ask

" also give the minijzc side if u changed it and try to increse ur
coverage " -- riding the standing protocol ( the upstream loop at
open / per-commit / close , the four docs , the zip with .git for
BOTH repos now , one last loop check ) .

## where the round stood at open

- upstream at open : origin/fix @ 7e0b5e1 -- the author applied our
  delivered state behind a CLANG-FORMAT pass ( the four docs +
  ALGO byte-identical to our tip fe37e26 , the lib + test edits all
  in ) , BUT the apply was a git add -u shape : the NINE untracked
  NEW files rode past it ( COVERAGE.md , s45f , s77 , s78 , s79-s83 )
  -- and graph_fuzz.hpp still carried their __has_include-guarded
  includes , so his tree compiled clean without them .
- the baseline on our side : six commits ahead , battery 12/0 , fuzz
  40 iters 0 fails , the 7cfc78b coverage numbers standing ( 92.77 %
  by line-instance , 1,571 dark ) .

## what shipped

- THE ABSORPTION ( b32b8b4 ) : ` git merge -X theirs origin/fix ` --
  his format pass becomes the base , the nine files restored whole ;
  one merge artifact ( loop.hpp 's doubled ` #include "search.hpp" `
  ) fixed in the amend ; the delta vs upstream after the merge =
  exactly the nine A-files .
- THE COVERAGE INCREASE ( the seven corpus edits , no lib changes ) :
  the discovery -- the " experimental arms " story was wrong ; the
  big dark blocks were EMPTY-DEAD INSTANTIATIONS ( degenerate faces
  riding their own inline lambdas whose kernel instantiation can
  never see a live input ) . the fix pattern : hoist ONE closure set
  , feed the same instantiation BOTH the empty and a live shape :
  s18 ( schedule 's zero-node faces + a live chain / a live self
  loop : 253 -> 28 ) , s19 ( the empty-face closure + a live
  zero-weight system : 82 -> 45 ) , s63 ( the two walk closures
  merged to ONE + the balanced triangle through the path face 's
  circuit fallback + the two-starts bail : 95 -> 12 ) , s59 ( the
  empty-board bipartite closures + a live 2x2 board ; the junk-entry
  dag closures + a live clean chain : matching 113 -> 75 ,
  distances 31 -> 9 ) , s26 ( the always-true entry closure now
  reads a live flag , the same instantiation walks the full pass :
  92 -> 57 ) , s36a ( ONE one-shot dataflow closure over empty +
  live chain ; the zero-range scan / greedy / bucket closures over
  live ranges : lcm 71 -> 58 , regalloc+color+optimize 82 -> 30 )
  , s34 ( the k-sweep widened past its k<9 bound -- the wave-phase
  arms of the scc events kernel ) . one landmine on the way : the
  live dag call with junk targets segfaulted ( the kahn face 's
  clean-rows contract , the pitfall logged ) .
- THE NUMBERS : 92.77 % -> 95.21 % ( 21,928 line-instances , 1,051
  missed , -520 dark lines ) ; 23 files at 100 % ( was 16 ) ; the
  metric stated exactly this time ( the gcov -f -b per-instantiation
  ##### count , 73 counter-carrying graph files ) .
- THE REPORTS : COVERAGE.md re-faced in the test tree ;
  graph_lib_coverage_analysis.md + graph_lib_missed_lines_detail.txt
  refreshed in the download ; the ranked next-step list re-cut ( the
  s61 armed family first , then deps ' failure schedules , the
  ssa_opt+ssa arms , rmas , the matching blossoms , the lcm tails ) .
- THE MINIJZC SIDE : the vendored mjz_lib/ ( gitignored , rides the
  zip ) synced to the String tip ( the format pass + the factory
  move + the nine test files + COVERAGE.md ) ; the hand-rolled
  build/Makefile repaired ( spaces-for-tabs ) and re-run -- units
  6495/0 , demo OK on the new vendor ; the minijzc zip joins the
  delivery per the ask .
- THE GATES : battery 12/0 ( post-merge ) ; fuzz 2x200 seeds
  2,297,590 checks 0 fails ( -O1 gate ) + the same pair on the
  instrumented -O0 build ; ASAN+UBSAN 25 iters clean ; minijzc
  units 6495/0 + demo OK .

## the prior round ( 2026-12-10 , the canonicalization round + the namespace flip )

### the ask

" now ur session is about caconicolizing and stuff " -- the user 's
examples : the need for inverse.hpp ( unclear ) , run_hoist_rounds
should take CSR and be more canonical , the
std::vector<std::vector<uintlen_t>> families to CSR , the memory
complexity in ALGO.md often incorrect ( must state O average / worst
/ amortized / typical / best , together when similar ) , 100% fuzz
coverage -- plus the three upstream prompt commits ( 3d92d24 the
backward inversion + non-graph_ns namespaces + aliases are not
authors style , make all non test be in graph_ns and graph_ns::opt_ns
; ab0eabc structure.hpp is suboptimal , especially the unnecessary
return values ; 47168d7 remove wrapper/redundant functions -- ssa
rename 's non-callback version is bureaucracy minijzc can do on its
own ) -- the standing protocol riding along ( upstream loop at open /
per-commit / close , commit , summary + continue files , the zip with
.git , one last loop check ) .

### where the round stood at open

- upstream at open : origin/fix @ 3d92d24 -- the author 's re-land
  ( 22f4606 " fix " , the WHOLE HISTORY rebuilt : 179 files , 51221
  insertions -- the round-ten pitfall paid again , classify by
  content not hashes ) + 68e71a0 ( the file-origins coherent , ALGO.md
  ) + THREE EMPTY PROMPT COMMITS ( ab0eabc / 47168d7 / 3d92d24 ) .
  per the empty-commit rule the messages were the brief .
- baseline on the author 's tree : battery 12 suites 0 failed , fuzz
  30 iters 0 fails .

### what shipped ( the canonicalization round )

- THE NAMESPACE FLIP ( 3d92d24 ) : every opt-family file now opens
  `namespace mjz::graph_ns::opt_ns {` -- all non-test lib code in
  graph_ns / graph_ns::opt_ns exactly as asked . The twelve feature
  sub-namespaces ( split / hoist / edge / divcert / fix / ai / iv /
  apply / region / linform / structure / census ) FLATTENED into
  graph_ns::opt_ns ; every `gns = ::mjz::graph_ns` alias DELETED (
  opt code reaches the enclosing graph_ns unqualified-ly , the
  qualified graph_ns:: spelling where names needed ) . The fuzz files
  re-qualified ( opt_ns::X ) . The licm/sccp/splice/taildup/regalloc/
  structurize unit+kernel faces ported on the minijzc side .
- THE BACKWARD INVERSION RETIRED : inverse.hpp ( the sixteen-axis
  inverse family : square/universe x backward/forward x plain/data/
  bijection/both , plus four graph-taking members ) is EMPTY per the
  unreachable-file protocol -- NOTHING in either tree called it ( the
  census before the emptying : only CONTINUE.md and ALGO.md mentioned
  the members ) , the canonical transpose members are csr.hpp 's own
  ( make_basic_inv_forest_callbacked -- the callback-driven kernel --
  make_basic_inv_forest , the map_ data/bijection pair , the make_inv
  / make_inv_bij members , forward-filled ascending rows ) , and the
  backward-fill axis was not the author 's style . The universe/graph
  -taking tests died with the family on both sides ( minijzc 's
  fz_invfam component + the unit-test sextet + the universe blocks ) .
- THE TABLE FACE MOVED TO THE CONSUMER ( 47168d7 ) : ssa_rename.hpp (
  the ssa_ns table face -- rename_ssa as tables , ssa_event_t , the
  reflow plan , the merge chain plan ) is EMPTY per the protocol --
  the non-callback version is minijzc 's own bureaucracy , and it now
  lives there ( src/minijz/ir/ssa_tables.hpp , wired through
  ssa_generic.hpp 's own mjz::ssa_ns ) . The String fuzz re-anchored :
  s56_rename_tables drives the CALLBACK ENGINE with a test-local
  table adapter ( the same adapter shape minijzc carries -- the
  differential value kept : tables vs the independent recursive
  reference , every table ) , s61 's degenerate call is the engine 's
  own empty face ; the reflow + merge-chain rounds retired with the
  functions ( the consumer 's own gates carry them now ) .
- STRUCTURE.HPP 'S UNNECESSARY RETURN VALUES ( ab0eabc ) : the four
  DUPLICATED tables died -- structure_plan_t.interval_begin/_end/
  loops/pdom were copies of plan.sese 's own tables ( four whole-graph
  allocations per plan ) ; the struct now holds the sese answer
  WHOLE and dominates/is_header read straight through . The driver 's
  copies died with the fields ( local references ride the sese
  tables ) .
- THE CSR CANONICALIZATION SWEEP ( the user 's list ) :
  - hoist : calculate_hoist_plan + run_hoist_rounds take
    basic_forest_t rows for sites_of_block/args_of_site ( the same
    face the whole opt family speaks ) ; hoist_plan_t::dup_args is a
    traversal_result_t ( ONE nodes_index + edges , the
    count-prefix-fill ) instead of a per-site vector family ; inv.hpp
    's calculate_first_invariant_site re-faced identically ( one row
    shape across the LICM family ) .
  - liveness : calculate_interference_rows RETURNS the CSR ( the
    regalloc caller re-packed a forest out of the old shape every
    call -- that died ) ; the build is one flat pair stream , sort +
    unique ( ascending duplicate-free rows ) , count-prefix-fill --
    O(P log P) time replacing the O(P x avg-deg) per-insert linear
    dedup ( cubic on dense graphs as the worst ) .
  - route : calculate_route_needs 's bvals is a CSR now , first-
    appearance order kept ( the merge contract ) , the dedup a seen
    bitmatrix ( O(1) a hit , the linear row scans died ) .
  - ipa : the census 's sites_of/callers_of are CSRs ( the counting-
    sort the banner always claimed , now the build too -- the
    callers pack is the honest two-pass count-prefix-fill ) .
  - sccp : the engine 's three row families ( succs / sites_of_block
    / uses ) are traversal_result_t fields ; the clients pack them
    with make_basic_forest .
  - cfg : calculate_splice_plan takes basic_forest_t preds ; the
    kernel 's own mutated copy is ONE flat edges buffer over the
    forest 's nodes_index ( the rekey rides the array windows , the
    last row 's end = the edges count -- the BEGIN-only discipline ) .
- THE ALGO.MD COMPLEXITY DISCIPLINE ( the user 's format ) : the
  entries this round touched now state the O faces honestly -- TYPICAL
  = WORST where they match , the AMORTIZED face where a buffer rides (
  the idf callbacked entry : the row-after-row reuse makes the ONE
  buffer O(n) amortized across the phi-block family ) , the BEST face
  where it differs ( route_needs ' fresh-source walk , the liveness
  one-round chain ) . The user-pinned idf entry fixed ( the O(n +
  total DF) claim was the typical face stated as the whole truth --
  the honest bound is the closure 's members ' DF rows , O(n x DF-row)
  on dense frontiers as the worst ) . The retired files ' sections
  replaced with retirement notes ; every changed kernel 's entry re-
  faced ( cfg / hoist / inv / ipa / liveness / route / sccp /
  structure ) .
- THE S77 FUZZ ROUND ( the coverage gaps ) : calculate_dead_stores (
  dse.hpp -- unfuzzed ) vs an INDEPENDENT value-observability replay
  ( unobserved-overwrite + no-op-write rules , 60-iter windows clean )
  and region_uses_escape ( cfg.hpp -- unfuzzed ) vs a set-based
  reference + the boundary shapes ( empty / full-range / junk ) .
  THE FIRST DRAFT 'S LESSON : the output order check was wrong ( the
  dead list is NOT sorted by construction -- a same-value row answers
  the NEW site while a following overwrite answers the OLD remembered
  one ; the banner 's " ascending " names the ordinals , not the
  output ) -- dropped the bogus check , kept the differential .
- THE STRUCTURE + MINIJZC PORTS : minijzc rides the whole face --
  graph_ns::opt_ns , the flattened sub-namespaces , the CSR re-faces
  ( licm 's per-round pack inside build_fn -- THE REFRESH CHANNEL
  lesson below , regalloc 's forest-is-the-answer , taildup 's bvals
  rows , sccp 's packed engine fields , splice 's forest preds ) , the
  ssa_ns table face in its own tree , the vendored clone at the new
  tip .

### the two landmines this round ( both caught by the ASAN probe ,
the OOM-safe pattern again )

- THE BEGIN-ONLY nodes_index DISCIPLINE : make_basic_forest builds
  nodes_index with NB entries ( BEGINs only -- the last row 's end IS
  the edges count ) . The first drafts of all five CSR builds made
  n+1-sized arrays ( a phantom row -- node_count ( ) would miscount )
  and the cfg rekey read nodes_index [ t + 1 ] OOB at the last row .
  THE CANON : count into [id+1] , prefix , fill , then POP_BACK the
  trailing total ( exactly make_basic_inv_forest_callbacked 's own
  closing move ) .
- THE REFRESH CHANNEL : the old licm contract reads " build_fn
  recomputes the tables ; the kernel reads sites_of_block AFTER
  build_fn ran , the mutation is the refresh channel " . A snapshot
  pack ( sites_f = make_basic_forest ( rows ) BEFORE the driver call )
  captured the EMPTY rows -- the first round walked a 0-row forest .
  THE CANON : the pack lives INSIDE build_fn ( the forests are its
  output , rebuilt per round , read through the const refs ) .
- THE DUP-STREAM PHANTOM ORDINAL : the flat dup stream must ride the
  SUCCESS only -- a failed site 's recorded dups keep an ordinal that
  never materializes and the count pass writes past the array ( the
  ASAN heap-buffer-overflow ) . The dups buffer per site , flush to
  the stream only when ok .

### the verification

- String battery : 12 suites , 0 failed ( after every phase ) .
  Fuzz : 3 fresh 60-iter windows ( seeds 90210 / 777333 / 4242 ) 0
  fails , + the 40-iter ports ' windows . Strict face ( -O2
  -fsyntax-only -Wall -Wextra -Wsign-conversion -Wcast-qual -Wshadow
  -Wcast-align ) : clean except the five PRE-EXISTING s76 `mut`
  copy-probe warnings ( the author 's own round , untouched ) .
- minijzc gates on the ported tree : units 6495/0 ( the inverse/
  table-face tests died with the members they tested -- the checks
  dropped from 6507 ) , demo 206/0 , selftest 208/0 ( the full 200-
  seed window , 0 mismatches ) , fuzz=100 from seed 1 clean ,
  fuzz-kernels 59 components x 30000 seeds clean ( 61s wall ) , the
  ASAN unit-tests round clean ( the focused-TU pattern -- it caught
  both landmines above ) .
- ALGO.md re-faced per change ( the eight kernel entries + the two
  retirement notes + the group headers ) .

### the crx round ( the loop ran TWICE )

- the FIRST post-commit fetch on the String side answered TWO NEW
  upstream commits ( the fetch line names only the tip -- the
  0f4fd3a ride-along was found by ` git log 3d92d24..origin/fix ` ,
  the pitfall standing ) :
  - 0f4fd3a " check this out , u may use it , or use
    graph_from_sparse_id_edges_t for ur csr issues " -- the author added
    make_basic_undirect_forest_from_directed ( the callbacked
    undirected-mirror kernel + its two wrapper faces ) and pointed
    at graph_from_sparse_id_edges_t for the CSR work . WEIGHED : the
    named-edge builder is the SPARSE-NAME face ( filter + remap +
    build over arbitrary node names ) -- the dense-id count-prefix-
    fill stays the canon for the canonicalization round 's packs
    ( sites / vars / callees all ride dense spaces , no remap to
    do ) .
  - 51b4242 " make every interval check in the graph lib ue the
    superset interval function factory , and every void returning
    no-op lambda b the dummy_lambda_t " -- BOTH TASKS DONE :
    loop.hpp 's natural-loop kernel , opt/inv.hpp 's invariant test ,
    opt/hoist.hpp 's plan kernel and opt/structure.hpp 's dominates /
    post_dominates methods now ride is_superset_interval_of_fn ( no
    hand-rolled bracket test survives outside the factory ; the
    includes extended -- loop.hpp now pulls search.hpp , no cycle ) ;
    every void no-op lambda across search / ssa / ssa_destruct / csr
    / opt/structure / opt/escape is graph_ns::dummy_lambda_t ( the
    BOOL-returning predicates are a different kind -- a real
    filter -- and keep their spelling ) . Rebased the canonicalization
    commit on top ( one conflict : IMPORTANT.md 's stale-o note ,
    merged ) , gates redone : battery 12/0 , fuzz 60 iters 0 fails ,
    strict 0 , minijzc units 6495/0 + demo 206/0 + kernels + fuzz
    windows clean .
- the SECOND post-correction fetch answered NOTHING on both repos
  ( origin/fix at 51b4242 under the two local commits , minijzc 's
  origin/main at 1bc656e under the one ) . The loop converged .

### the dcrx round ( the loop ran a THIRD time -- the 4f729ed + 9371a89 pair )

- the resumed session 's fetch answered TWO MORE prompt commits ( both
  .gitignore-noise commits , the tasks live in the messages ) :
  - 4f729ed " u may move the interval checker to base.hpp , also i
    think reach.hpp also has one site " -- BOTH PARTS DONE :
    is_superset_interval_of_fn moved search.hpp -> base.hpp ( the
    substrate floor , right after range_bijective_inv ; search.hpp
    carries the direct base.hpp include now -- the repo 's
    include-what-you-use discipline ) ; reach.hpp held TWO sites ( the
    author said one ) : is_dominator_impl_ is the factory spelling now ,
    and structured_may_reach 's DFS-ancestor arm ( the df_u_valid /
    df_v_valid bracket pair ) rides it too -- the factory 's zero
    guard folds exactly the pair 's conjunction , semantics identical .
  - 9371a89 " did u write an entry/fuzz for
    make_basic_undirect_forest_from_directed " -- nobody had ( the
    29f4789 round only " noted " the wrappers ) : the s45f fuzz entry
    written on the shared s45 graph ( self loops + multi edges in the
    corpus ) pinning the WHOLE contract -- the param pair ( n , 2E ) ,
    the per-node size walk , the row multisets ( sorted compare
    against the succs + preds union ) , the three-slot edge map (
    old_e the scan ordinal , fwd_e holds to in from 's row , inv_e
    holds from in to 's row -- slot ownership read off get_edge_from 's
    upper_bound ) , and the two wrapper faces byte-identical to the
    callbacked answer .
  - the ALGO follow-through : the undirect family CATALOGUED ( the
    kernel + both plain faces , the 0f4fd3a landing + 51b4242 faces
    attributed ) and the csr.hpp section 's line refs RE-ANCHORED to
    the current file -- the standing "+13" note was three rounds
    stale ( the id family + the undirect family had drifted the
    refs +103 .. +226 non-uniformly ) ; every csr / search / base /
    reach entry now cites its true line .
- gates after the rebase onto 9371a89 : battery 12/0 , fuzz 200 iters
  x3 seeds 0 fails ( s45f live in every run ) , strict face clean
  ( my files 0 directives ; the pre-existing base-lib warnings --
  versions.hpp 's bitfields , unordered_vector 's recycle conversion
  -- unchanged ) , minijzc units 6495/0 + demo 206/0 ( after the
  Makefile runtests fix : the gate spelled ` demo ` where the CLI
  wants ` --demo ` -- the typo predates this session and only showed
  once runtests actually ran ) , selftest 208/0 .

### the ecx round ( the loop ran a FOURTH time -- dc7b7df + 98b73ba )

- the post-commit fetch answered TWO MORE prompt commits :
  - dc7b7df " did u write an entry/fuzz for csr::invariant " -- the
    ENTRY rode the catalog since the first pass ; the FUZZ was
    missing ( nothing in the corpus ever called invariant ( ) ) :
    the s78 round written -- the constructive guarantee ( the
    canonical builder 's output answers true always ) + a brute
    twin of the four checks ( the empty arm , the row-0 begin , the
    tail bound , the sortedness ) against a mutation battery ( the
    row-0 arm , the tail arm , the adjacent-swap arm , the interior
    bump ) and the two empty faces -- every answer twin-identical ,
    appended at the stream 's end so the earlier sections ' draws
    stay put . ALGO 's invariant entry carries the verified field
    now .
  - 98b73ba " did u do the original # IMPORTANT.md ## note ... " --
    the author re-posted the WHOLE original session contract as the
    prompt . CHECKED ITEM BY ITEM : the pull + fix branch + the
    step-loop ( running ) , the four docs ' contracts ( ALGO
    function-doc only + per-change updates -- held ; SESSION_SUMMARY
    self-descriptive -- held ; IMPORTANT pitfalls -- held ;
    CONTINUE next-session state -- held ) , the canonicalization
    ask ( the inverse retirement , the CSR sweep , the hoist re-face
    , the complexity discipline with the O faces , the fuzz coverage
    pushes -- all shipped in this session 's rounds ) , " no
    data-only structs " ( held ) , and the session-END protocol :
    the zip with .git + the final loop-context check in the four
    docs -- THE ONE REMAINING ITEM , done at this session 's close .
- gates : battery 12/0 , fuzz 3x200 iterations 0 fails ( s78 live
  in every run ) .

### the fcx round ( the loop ran a FIFTH time -- aaf57dd , the 100 % coverage ask )

- the ask : " i asked u to make fuzz coverage 100% in a meaningfull
  way across non test graph lib tho " -- THE AUDIT ran ( the
  scripts/coverage_audit.py cross-reference : 549 catalog entries vs
  the corpus by name ) , then the real gaps closed in FIVE new
  rounds ( all appended at the stream 's end , the earlier sections '
  draws stay put ) :
  - s79 ( opt/value_faces ) : the interval lattice ( iv_equal /
    iv_join / iv_narrow / the three excludes ) , lin_scale + lin_cost
    ( the wraparound + the emission price ) , sccp_meet ( the
    exhaustive 3x3 lattice ) , vn 's mixed_sort_key , divcert 's
    check_exactness ( the certificate verified by the sampled
    boundary dividends in u128 math ) , ai 's solve_forward ( the
    fixpoint-is-a-fixpoint recompute + edge_state_at 's B4 twin +
    the junk TOP rows ) , alias 's resolve_single_ids ( the
    fixpoint verification ) , constraints ' inf sentinel .
  - s80 ( opt/table_faces ) : calculate_block_liveness ( the
    ascending brute fixpoint twin ) + calculate_interference_rows
    ( the naive set-pair twin + the CSR discipline ) , the shape
    pair ( header preds + the loop form -- the arm failure KEEPS
    pre/latch ) , the layout pair ( the recursive RPO twin + the
    naive trace replay ) , make_branch_face +
    calculate_sese_structure ( the removed-list discipline + the
    cleaned multiset + the canonical reducible family + the pdom
    table vs dom.hpp ) , cfg 's splice plan ( the naive replay ) ,
    inv 's find_unique_outside_pred .
  - s81 ( csr/csr_faces ) : the bijection twins ( make_inv_bij /
    ibij / fbij + the two map faces -- the permutation + the slot
    semantics + the inverse closure ) , the data map family ( the
    identity-data trick ) , transform_node_only / inv_transform /
    filter_edges ( the rekey + the new-slot trace ) , the whole view
    plumbing ( begin_of_node family , toes family , edge_of family ,
    rrange / range_re / rrange_re , batchy / cyclic / acyclic -- the
    PARTIAL PIPELINES pipe through the node index range , a first
    compile lesson ) .
  - s82 ( csr/leftovers ) : the ssa transpose family + the trivial
    pick + the edge-class grouped forest ( the slot/class closure )
    , the two eliminations ( the BFS + no-pred fixpoint twins , the
    compress targets in NEW ids ) , the scc with-order thin faces (
    the iota layout -- edges_index IS the row starts , a probe
    lesson ) , node_to_scc_map , the structured-edge classifier (
    the given-both face vs the idom/ipdom chain brute ) ,
    bijective 's original_order_transform ( the piped view ) , the
    word-call-stack machine ( the frames/objects round-trip ) .
  - s83 ( csr/events_twins ) : the events twins -- euler ( the walk
    stream IS the tour ) , the mst trio ( the totals + the
    picked-weight sums ) , the flow trio ( the augmentation sum ==
    the flow ) , the matching pair ( kuhn + blossom , the re-pair
    streams ) , the biconnect pair ( the flag twins + the stream
    counts ) , the cut trio ( greedy + gomory-hu + the closure pair
    , the flip RATCHET bound ) , the rmas pair ( the FAS streams )
    , the distances trio .
- the INPUT-CONTRACT LESSONS the round paid for ( all now in
  IMPORTANT ) : the undirected-input families ( mst / cut /
  matching / biconnect ) ride the undirect twin WITH pair-keyed
  weights ( the mirror arcs agree -- s51 's own discipline ) ; the
  reducible family 's back edges target DOMINATORS ( the
  ancestor-rule construction is NOT enough -- the 2-entry cycle
  hangs the reducible kernel , reproduced + fixed ) ; the events
  faces take the CALLABLE weight ( prvalue probes ) while the
  plain faces take the RANGE -- mixed spellings fail the requires
  clauses .
- gates : battery 12/0 , fuzz 5 seeds x 200 iterations 0 fails ( all
  six new rounds live ) , strict face clean ( the new files 0
  directives ) . the s45f/s78 oracle lessons ( bounds() is
  (begin,end) not (begin,length) , the k-cores settle order is the
  peel order ) -- three oracle bugs fixed on the way , zero kernel
  bugs found ( the prim "divergence" was my own contract violation ,
  the standalone probes cleared it ) .

### the gcx round ( the loop ran a SIXTH time -- 7cfc78b , the coverage analysis )

- the ask : " give the line/code coverage analysis in the download ,
  every non-consteval line should run prefarably " -- THE ANALYSIS
  RAN : the fuzz TU instrumented ( g++ --coverage at -O0 , two
  200-iteration seeds ) , gcov over the 73 counter-carrying graph
  files , the report written ( COVERAGE.md in the test tree ,
  graph_lib_coverage_analysis.md + graph_lib_missed_lines_detail.txt
  in the download ) .
- the numbers : 25,089 executable lines , **93.3 % ran** under the
  fuzz corpus alone ; 16 files at 100 % ; 1,572 missed lines
  ( 6.3 % ) all inside INVOKED functions ( error arms , early-exit
  callback paths , defensive fallbacks ) ; the battery TU could not
  be instrumented ( cc1plus OOMs past 3.6 GB ) so the fuzz numbers
  are the floor .
- the ranked next-step list ( the reachable-but-unrun arms :
  sequence 's early exits ~150 , constraints ' witness ~80 , euler 's
  twin corners ~90 , deps ' failure schedules ~110 , matching 's
  blossom contractions ~110 , schedule 's soft-constraint fallbacks
  ~250 ) rides CONTINUE.md .

### what stays open ( the ledger after this round )

- structure.hpp 's deeper debts : the if-form flood should ride
  region.hpp 's calculate_skip_region ( the hand-rolled work-stack
  disease , the ledger 's own tier-B note ) ; the per-guard barrier
  rebuild ( an O(nb) clear-and-fill per two-arm guard ) .
- the census 's nested row families ( sites_of / callers_of as CSRs
  landed THIS round -- the CONTINUE 's older census todo is paid ) ;
  vn 's linear scans + the taint rescan + the mixed-sort-key ; rmas '
  member_id_of + the O(depth) dominates ( ) ; regalloc 's O(T^2)
  sweep ; route_needs ' cross-read closure memoization .
- euler + biconnect 's twin rescans ( tier-B #4 's last member ) .
- the ALGO complexity-discipline sweep : the entries touched this
  round carry the O faces now ; the untouched older entries still
  state single-O claims ( the sweep continues per-file as the rounds
  touch them ) .




You're asking exactly the right question at exactly the right seam, and since I have your kernels locally, let me ground the answer in the actual code before answering. Give me a moment to re-read the relevant signatures:
Now the SCC-condensed kernel — I can see the exact `enq_work(node, included)` seam you're describing. Let me also read the `write_blocks_of_var` families and the rename seats in `ssa.hpp`:
I read the actual kernels (`idf.hpp`, `idfscc.hpp`, `ssa.hpp`) to answer this against the real code, and there's a very satisfying answer: **you've already built 90% of it, and your `(node, included)` instinct is exactly the right seam.** In order:

## What "block args" are — and why you don't need to add them to renaming

A block arg (MLIR spelling) is just a phi spelled from the producer side: instead of "at B, x = phi[(a, pred0), (b, pred1)]", the terminator says "on this edge, B receives v for slot p". Now look at your walk, `ssa.hpp:393-406`: for each succ edge, `observe_edge_view(view, edge, pred_slot)` fires, then for each phi in the successor you call `set_phi_slot(view, phi, edge, pred_slot, var_top(var), var)` — **the terminator-time, per-edge slot write IS the block-arg write.** Your n-ary phi records with positional pred slots already are block args. Nothing goes into the engine.

The only new thing for qhi is *who chooses the slot value*: normally `reach` (the current def the walk hands you), but for the defining edge of an unpack-phi it's the edge's own minted value. That's an **adapter override**, not an engine change: your adapter knows which phis are unpacks (it placed them) and knows the edge (`bi_edge_id_t` is right there in the seat), so in `set_phi_slot` it writes the qhi value for (unpack, defining-edge) and passes through `reach` for every other slot. The unpack phi then seeds as an ordinary def at the successor (`set_phi_source` + `push_def`, `ssa.hpp:370-375` already do this) and everything downstream is classic. The walk exists once, the tables are the adapter — your own discipline, and it holds here.

## The X / A0 / A1 / B consistency worry, resolved

Your diagnosis is correct: an edge-def must **never** be materialized as a plain write at A0/A1 — a plain write defines x on *every* path through Ai, including paths entering via other preds, which is exactly the over-commit you smelled. It must be a forced phi record. Then the case analysis for any B dominated by X (B ≠ X):

- B dominated by A0 (or A1): every path to B enters through that edge, and B sees the unpack phi's result. Consistent by construction.
- B not dominated by either (a join below both): B ∈ IDF({A0, A1}, ...) — the classic walk places the merge phi there. That merge phi is your "selected between F's superx and k's x" — it's *the correct object*, not a problem: the control-dependence is real (the value really does depend on the edge) and the phi is precisely where it's resolved.
- Your F→A, F→B, K→B example: B is a direct successor of the call and multi-pred, so the unpack at B *is* the merge — slot(F→B) = the qhi value (adapter override), slot(K→B) = `reach` at K. One record does both jobs.

There is no fourth case: every path to B leaves X through some edge, so the unpack at that edge's head covers the path. `X.top` never needs to be "consistent" — consistency is restored at each unpack/merge before any use can see it.

## Placement: yes, `IDF(var) ∪ unpack(var)` — but unpack must *seed*, not just be unioned

The result you want is `IDF(D ∪ U) ∪ U` where D = ordinary def blocks, U = unpack points. Note the `∪ U` on the *inside* matters: a loop back-edge joining an unpack against an older def only gets its phi if U's frontiers are walked. So unpacks are defs that both seed the walk and are emitted as phi sites — which is *exactly* the two kinds you proposed.

## The kernel change — it's almost embarrassingly small

The seam you identified already exists: `idfscc.hpp:52-66` has `enq_work(uintlen_t node, bool included)` — `included` sets bit 2 + calls `found_idf` (emit as phi), otherwise walk-only. The only hardcoding is the seed loop at `idfscc.hpp:67-69`:

```cpp
for (uintlen_t scc_member : definion_range)
  if (scc_member < scc_indices_of_node.size())
    enq_work(scc_indices_of_node[scc_member], false);   // <- this false
```

Extend `definion_range_t` to your `auto&&[node, should_include]` pairs and pass it through:

```cpp
for (auto &&[block, unpack] : definion_range)
  if (block < scc_indices_of_node.size())
    enq_work(scc_indices_of_node[block], unpack);
```

Concretely, across the four kernels:

- **`idfscc.hpp:37` (condensed)**: the one-line change above. `included |= scc_has_cycle[node]` stays — the loop discipline is orthogonal and preserved.
- **`idf.hpp:232` (callbacked, non-condensed)**: give its `enq_work` the same `included` param, seeds pass the pair's bit, frontier hits stay `true`. Mirror the `if (included && !(work_que[node] & 2)) { set 2; found_idf(...); }` structure.
- **`idf.hpp:178` (plain)**: seeds set bit 2 (`work_que[node] |= 2`) when `unpack` — the final sweep at line 207-210 then emits them.
- **Old overloads forward** with `should_include = false` — zero-breakage for every rider (ssa_test, ssa_pipeline, the s56/s06/s61 faces), matching your re-face discipline.

One thing I'd vote against: encoding the flag *in the entry* (`block << 1 | tag`) to keep the range as plain `uintlen_t`. It silently reinterprets every existing caller's rows (a plain 5 becomes "block 2, include") — you'd break all riders for a cosmetic gain. The pair range with forwarding overloads is strictly safer and is what you proposed.

## The many-var families: a second forest, not new types

The friction you sensed is real: rows are `basic_forest_t` (CSR of `uintlen_t`), pairs don't fit, and tagging breaks riders. The clean fit:

- `write_blocks_of_var` and its whole family (`ssa.hpp:123-199`) stay **untouched** — ordinary writes keep producing plain rows.
- The frontend already knows the multi-exit call sites, so *it* builds a parallel `unpack_blocks_of_var` forest (per var: the successors whose edges mint a different value — for qhi that's typically just the throw edges and only for vars the contract changes).
- `calculate_blocks_of_phis` / `..._scc_condensed` / `for_each_phi_*_of_var` gain an **optional second forest, default empty**; the wrapper zips each row: `concat(write_row | pair(false), unpack_row | pair(true))` feeding the pair-eating kernel. Default-empty keeps every existing caller byte-identical.
- The **result face is unchanged** (plain block indices — the caller intersects the result with its U set to know which phis are unpacks; no new information needs to flow out of the kernel).

And since the result is plain phi blocks, `phis_of_block` records and the rename run need no changes at all beyond the adapter's slot override.

## Two design notes

1. **You don't need the "control" dummy write.** It was a fine modeling device to *think* with, but materializing superx as a real variable at X buys nothing: it's either forbidden to use directly (dead weight) or it's live and wrong (dominance would make it visible where the edge value should be). The unpack entries alone carry all the information — skip the intermediate pass, emit the tagged U rows straight from the frontend.
2. **Minimize U**: only edges whose value actually differs from the reaching def get an unpack. The normal edge of a call that doesn't touch x needs nothing — x's flow through it is ordinary Cytron, and `X.top` consistency there is genuinely correct. U is per-edge, not per-call.

The nice punchline: this composes directly with your qualifier SSA. `q_x` (the 1-bit state) gets an edge-def of constant `U` at each throw edge via the same tagged row — one entry per (call, inout-arg) throw edge — and the catch-entry merge, the loop-header phis, everything downstream all fall out of machinery that already exists, unchanged.