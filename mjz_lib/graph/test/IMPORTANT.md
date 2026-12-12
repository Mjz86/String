# IMPORTANT.md:



## note( DO NOT REMOVE):
pull the https://github.com/Mjz86/String , we work on the fix branch , after each session you: commit  , step-loop: and if theere is somthing in upstream , inspect that and then after the correction , redo the step-loop until no upstream changes  come after corrections,  finish session with, write a summary and continue file markdown , and zip everything in the repo including .git and zend zip  , after ziping do one last check of loop
context is in String/mjz_lib/graph/test/CONTINUE.md , IMPORTANT.md , SESSION_SUMMARY.md, ALGO.md

 - ALGO.md: 
 NOT SESSION NOTES NOT TODO LISTS, 
 IS FOR FUNCTION DESCRIPTION AND DOC,
 USE THE DIFFS TO UPDATE MUST KEEP UP TO DATE
 UPDATE PER CHANGE , DO NOT MENTION PAST HISTORY OR DIFF NAMES
 - SESSION_SUMMARY.md:
 self descriptive
 - IMPORTANT.md:
  important context , u must follow , u may add entiers to pitfals.
 - CONTINUE.md: 
  things to do/adress next session, and general notes for future.





 u have permission to change the structs, API and ABI in the fix branch ( the structs that originate outside the fix branch no)

 write the code in repositories own style  , modern , generic , version_v, callback driven, index , allocation optimization , constexpr ,c++20 ranges and views , ect ,
 also , when wanting to write a CSR use the existing one!

any change that is commited by you or author must be acconyed for in algo.md

a rutine  task is , revieing the non-test files and writing fuzzing covrage for 100% meaningful covrage of fuzz testing , in the graph file. and improve the quality of the code to match the authors style , the author style is the files from main branch ,
to effectively do this , first catalog ALL non test functions in graph lib  and put it in a ALGO.md file in the graph/test folder, write a descrptive summary , the time complexity , weaknesses and strenghth and author stule alignment , ( not all autjor written files are 100% alugned , somthimes they r just low levl)   and for the non test branch ones , things to do as improvment , such as style , time/memory complexity , using canonical CSR or stack or que and extracting sub algorithms or using existing ones


 when removing existing unreachable code files , replace the content with empty, do not remove the file itself

YOU MUST CHECK UPSTREAM LOOP AT:
 - session start
 - session end
 - each commit
 - before each fuzz round ( dont retry fuzz till integration)
 - optionally , when confused u can ask me somthing and go on your work.
 
 * i may respond with an empty commit with the diff massage as prompt

 * you may commit before vrification then ammend later

 * do extra stuff when doing long fuzz checks , and try to not do long(+5min) fuzz unless needed/told

 * write fuzz for every graph component u found not fuzzed
# commands:


 find mjz_lib -iname '*.hpp' -o -iname '*.cpp' | xargs clang-format -i  --style=LLVM

clang++ -std=c++2a -O3   -g   -fconstexpr-steps=55555555 -fexperimental-library  -march=native   -Wall -Wextra  -Walloca -Wcast-align -Wcast-qual -Wctor-dtor-privacy -Wdeprecated-copy-dtor -Wdouble-promotion -Wenum-conversion -Wfloat-equal -Wformat-signedness -Wformat=2 -Wmismatched-tags  -Wmultichar -Wnon-virtual-dtor -Woverloaded-virtual -Wpointer-arith -Wrange-loop-construct -Wshadow -Wuninitialized -Wvla -Wwrite-strings -Wsign-conversion -Wdelete-non-virtual-dtor  -ferror-limit=30       -lstdc++

## common pitfalls ( DO NOT REMOVE)( MAY ADD ENTRIES):
THE KAT AGGREGATE-ORDER SWAP ( the seeded-ramp round ) : a braced
  kat_t initializer with sixteen fields cross-wires SILENTLY -- the
  seeded legality verdict landed in kms_conv and the fixed-descent 's
  non-convergence flag landed in seed_legal , so the static_assert
  failed under the WRONG NAME ( " seed legality " reporting the sphere
  descent 's quiet flag -- the runtime answer was legal all along ) .
  count the FIELDS and the INITIALIZERS at the same time ( or use
  designated initializers -- C++20 has them for exactly this ) ; an
  aggregate never reorders itself for you , and a wrong-name failure
  points at the wrong kernel .
THE COUNT-PREFIX-FILL CURSOR-AS-INDEX ( the s85 round ) : reading the
  `edge_count += std::exchange(slot, edge_count)` prefix loop as
  "nodes_index[j] = start of row j" is HALF the story -- the fill then
  ADVANCES the same slots (`nds[edge]++`), morphing the starts into the
  ENDS, and the trailing `pop_back` drops the total : the final
  nodes_index[0..k) is [0, end_0, end_1, ...] = the BEGIN-only canon by
  construction , NOT by the prefix loop alone . a hand-trace that
  ignores the fill 's increments " proves " the array shifted ( it
  doesn't) -- trace the WHOLE kernel or run the probe ( the
  probe_exchange pattern : 12 lines answer in seconds what an hour of
  exchange-tracing muddles ) .
THE UNTESTED ADDITION LADEN ( the s85 round ) : the author 's 76ba63e
  landed FOUR new scc faces that had NEVER COMPILED ( a `return ret_;`
  against a declared `ret` -- the whole include chain fails , the
  battery TU dies at the first instantiation ) , plus the analisis
  count keyed on `edge.to` while the fill buckets by `edge.from` (
  row sizes = in-degrees , fills = out-degrees -- an OOB heap write on
  any graph whose component in-degree differs from its out-degree ,
  i.e. nearly every graph ) , plus a missing return in the cacon face
  kept alive only by a discarded `ranges::remove` and the -1 sentinel
  fill . the signature of the pattern : the commit 's diff ADDS
  template bodies with zero new tests -- instantiate FIRST ( the
  battery TU build is the gate ) , then read the count / fill KEY
  AGREEMENT before trusting any count-prefix-fill port .
THE RAMPED-SCHEDULE GATES ( the seeded-ramp round ) : a time-varying
  alpha makes the potential NON-COMPARABLE across rounds -- the
  quiet-round gate and every monotone pin ( potential <= the start )
  are the FIXED schedule 's own ; the ramped pins ride the full cap ,
  the end alpha , and the seed 's exact F0 == | E | instead . AND the
  EDGELESS draw : a fuzz graph with zero edges early-returns the
  descent before the seed block -- the ramp pins need the pairs gate
  or they fail on the empty draw ( the first s84 smoke run failed
  exactly there ) .
THE ONE-PASS DEGREE-INIT UNDERFLOW ( the semicolor round ) : merging
  the two-pass subset init ( mark every member , THEN count the
  degrees ) into one pass under-counts the not-yet-marked neighbors ,
  the later per-arc removal decrements underflow past uintlen_t-huge ,
  and the max-degree loop NEVER satisfies its break -- a silent
  29-million-iteration hang the fuzz caught only at iteration 2 . the
  two passes stay two passes ( or the epoch stamp below ) .
THE PARALLEL-ARC NEIGHBOR SET ( the semicolor round ) : a CSR row with
  DUPLICATE targets makes the neighborhood a MULTISET -- every
  per-neighbor accounting ( the degree decrement , the parity DFS )
  fires the duplicate twice and the bookkeeping goes negative . the
  epoch-stamped walk ( hit [ x ] == epoch dedups inside the loop , the
  counter++ per user ) is the family 's own answer ( layout.hpp 's
  trick , now in semicolor.hpp too ) .
THE CONSTEXPR-VECTOR KAT ( the semicolor round ) : a constexpr
  VARIABLE of std::vector type cannot persist ( the constant
  initializer 's operator new is the error ) -- run the whole
  pipeline INSIDE a constexpr lambda and static_assert the SCALAR
  verdicts out of the evaluation ( every vector dies inside it ,
  the transient-allocation rule ) . the AES KATs return scalars for
  exactly this reason .
THE HEX-LITERAL CONSTANTS TRAP ( the semicolor round ) : two ways a
  hex float lies . one : 0x1.71547652B82FEp+1 is the DOUBLED log2 ( e )
  ( the correct spelling is p+0 ) and the exp built on it was off at
  1e-7 . two : a mask literal with SEVENTEEN hex digits truncates
  silently under -w ( the ln2_hi mask ) . every hex float constant
  must be validated against a known decimal BEFORE the math that
  rides it ( the published-wins rule , now for math constants too ) .
THE CLIQUE-IS-NOT-VECTOR-3-COLORABLE ( the semicolor round ) : the
  vector ( 3 + eps ) -coloring SDP feasibility contract only holds
  for 3-colorable inputs -- a K4 's simplex bound is -1/3 , ABOVE the
  -1/2 + eps target , and the tau check on a clique fails LEGITIMATELY
  ( the first fuzz draft did exactly this with K4 ) . the tau gates
  ride the 3-colorable shapes ( C5 , the bipartite family ) .
THE GREEDY-READS-RAW-ROWS ( the semicolor round ) : color.hpp 's
  greedy is MAIN-BORN and indexes colors [ j ] for the RAW row targets
  -- junk targets OOB ( the ASAN catch ) . a fix-branch face that
  wants a junk-tolerant palette bound computes the degree upper bound
  in-kernel ( max clean out-degree + 1 ) instead of calling the
  greedy at all .
GCC ASAN+UBSAN make the constexpr path pointer math not work
MSVC RARELY MISCOMPILES with BIG binaries
the square braket is not rendered in ANSI display ( <- MUST READ ,
  confirmed AGAIN by the 16a2fed round : the phantom ` in] = 1; ` --
  od the bytes before believing a syntax break -- and AGAIN by this
  session , TWICE : census.hpp 's ` inner[h] ` / ` nest[headers[j]] `
  ate their brackets in every non-od face -- the display eats them
  INTERMITTENTLY , python repr included ; every patch this session
  went through exact-byte python with loud misses )
the fetch line names only the TIP -- a multi-commit move hides
  behind it ( the ed3b6c3 round : 2d1f48d rode in unseen ) -- always
  list ` git log old..origin/fix ` before judging
the author 's re-takes : the docs stay blob-identical ( seven rounds
  now ) , but the CODE re-take broke THREE times ( the insert probe +
  the transform_view operator[] + the MJZ_AL_LM keyword ) -- build his
  exact tree BEFORE choosing , every time . round NINE ( this session )
  : the re-take MOVED the opt family to graph/opt/ without fixing the
  hook or base.hpp 's include -- the family was silently
  unreachable ; probe the include chain compiles before anything
  else , every time . round TEN : the WHOLE HISTORY was rebuilt
  ( 4f11852 ) -- ` git merge-base --is-ancestor <old-tip> origin/fix `
  answers NO on a rebuild ; classify by CONTENT ( the port sites )
  , not by hashes
THE GCOV -T CWD TRAP : the gcov source paths are relative -- a parse
  run from the wrong cwd answers VACUOUS EMPTY reports . the gcov_lib
  parser also hardcodes the build at /home/z/cov -- keep cov_report.sh 's
  default outdir .
the 4GB box OOM trap : a full strict -O1 build of the whole test
  tree in one TU gets cc1plus KILLED -- build the runnable battery
  at -O0 -w , and do the strict warning face as -fsyntax-only . the
  ASAN face on the full TU OOMs the same way -- a focused standalone
  probe TU ( include graph_fuzz.hpp , call the one section with the
  failing seed ) is the sanitizer pattern that fits the box
a TEMPLATED half-port only breaks at INSTANTIATION : the 883c987
  re-take left inverse.hpp 's inv_forest_fill_ firing the 2-arg
  edge-id place while 12 of its own riders kept the stale 3-arg
  spelling -- the String battery instantiates less than minijzc
  does , so the break surfaced only in the consumer 's build (
  two sessions of green gates between ) . keep the minijzc build
  green as a second instantiation oracle , and probe deep
  instantiation ( instantiate_check.hpp ) when a re-take touches
  templated callback families .
the reference-walk filter lesson ( the s76c round ) : a
  differential 's independent walk must start from the KERNEL 's
  own root filter ( idom == self || idom == -1 here ) , never a
  walk-every-node face -- the first draft mis-pinned both the
  intervals and the depths , and the standalone focused-TU probe
  settled it in minutes ( the OOM-safe pattern again )
a "." COMMIT MAY CARRY REAL CONTENT : f81c50a 's message was the
  empty dot but the diff was the whole re-take ( s54 's dcount line
  died in the re-format , the build broke ) -- " the empty commit is
  a prompt " means read the DIFF , never assume the tree is unchanged
the born-ness trap ( the s74b round ) : a route VALUE cannot tell a
  born block from an inherited one ( both engines inherit born ids
  into the same 2+k space ) -- the identity of a routing answer is
  its recursive birth tuple , and a seen-row indexed by block must
  be SIZED by the block count ( the site-count-sized row OOB 'd and
  poisoned the sibling checks -- two hours of segfault bisecting
  before the classification rethink )
THE BEGIN-ONLY nodes_index CANON ( the canonicalization round ) :
  make_basic_forest builds nodes_index with NB entries -- BEGINs
  only , the last row 's end IS the edges count . A hand-rolled CSR
  pack that leaves the trailing total in place is a PHANTOM ROW (
  node_count ( ) miscounts by one ) and any nodes_index [ t + 1 ]
  read at the last row is OOB -- count into [ id+1 ] , prefix ,
  fill , then POP_BACK the total ( make_basic_inv_forest_callbacked 's
  own closing move ) . AND THE REFRESH CHANNEL : when a driver 's
  contract says " build_fn recomputes the tables , the kernel reads
  them AFTER build_fn ran " , a snapshot pack outside the call
  captures the EMPTY rows -- the pack lives INSIDE build_fn . AND :
  the stale .o trap is REAL on this box ( the make build segfaulted
  on stale objects while the fresh ASAN TU was green ) -- ` make -f
  build/Makefile touch ` after ANY header edit , before judging .
  ( the author 's own note , the 51b4242 round : the minijzc unit-tests
  TU is HEADER-ONLY -- no MJZ_MULTI_CPP there , the umbrella defines
  everything inline , exactly the cmake face )
THE ALGO LINE-REF DRIFT ( the dcrx round ) : the catalog 's "-- line NNN"
  citations go stale EVERY upstream landing , and the drift-NOTE
  convention ( " refs below drift by +13 " ) only holds for ONE
  insertion -- two landings at different depths drift the file
  NON-UNIFORMLY ( the csr.hpp refs sat +103 .. +226 off , three
  rounds ) . RULE : when a round touches a file 's ALGO section ,
  RE-ANCHOR every citation in that section to the current file ( the
  rep ( ) counter in the re-face script refuses a stale pattern --
  a zero-match is a missing entry or a moved member , never
  " close enough " ) .
THE GATE-COMMAND TYPO ( the dcrx round ) : minijzc 's build/Makefile
  runtests spelled ` ./build/minijz demo --quiet ` -- the CLI wants
  ` --demo ` , so the gate printed " cannot read 'demo' " and failed
  EVERY time it ran . a gate that was NEVER green quietly rots :
  the fix rides the Makefile now , and any " gate command " that
  predates a CLI change must be re-run , not assumed .
THE UNDIRECTED-INPUT CONTRACT ( the fcx round ) : the mst / cut /
  matching / biconnect families are UNDIRECTED-input algorithms --
  feeding them the one-direction CSR is malformed input ( the
  blossom kernel HANGS on it ) . build the symmetric twin with
  make_basic_undirect_forest_from_directed ( the s45f-fuzzed kernel )
  AND key the weights per ENDPOINT PAIR ( the mirror arcs of an
  undirected edge must agree -- per-SLOT weights break the mst /
  gomory-hu contract and the faces legitimately diverge on them ) .
THE REDUCIBLE-INPUT CONTRACT ( the fcx round ) : the rmas reducible
  family assumes a REDUCIBLE graph -- a back edge to a REACHABLE
  ancestor is NOT enough ( a forward edge into the cycle 's body
  makes a 2-entry cycle and the reducible kernel loops forever ,
  reproduced on rows [3][2][3,1][2] ) . the back edge must target a
  DOMINATOR of its source -- the fuzz builds them via the
  brute-avoidance dominance test ( nb is tiny ) .
THE WEIGHT-FACE SPELLING ( the fcx round ) : the _events faces probe
  the weight callback with PRVALUE ids ( they need a CALLABLE --
  a lambda ) while the plain faces take the RANGE ( the vector ) .
  mixed spellings fail the requires clauses ; and bounds ( ) on a
  basic_index_range_t answers ( BEGIN , END ) -- not ( begin , len ) .
THE BUFFERED-OUTPUT TRAP ( the fcx round ) : a piped fuzz run is
  BLOCK-buffered -- the tail of a killed run shows the last FLUSHED
  line , not the current section ( a "hang" can be a truncated
  200-iter run ; the sNN sections after the last print simply print
  nothing ) . judge hangs with stdbuf -oL + per-section markers ,
  and check the CLI arg meaning first ( ` runner 1 5 ` is NOT
  1 iteration -- the flags are --seed / --seconds ) .
THE EMPTY-DEAD INSTANTIATION ( the coverage-increase round ) : a fuzz
  round 's degenerate face ( the empty graph , the zero ranges , the
  empty board ) rides its OWN inline lambdas -- that closure set 's
  kernel instantiation only ever sees the early return and its whole
  body sits dark forever ( the 7cfc78b report mis-read this as
  " experimental arms that never fire " -- schedule 's 253 dark
  lines were two EMPTY-FOREST instantiations , not dead code ) . the
  fix : HOIST the closures to named locals and feed the SAME
  instantiation BOTH the degenerate and a live shape ( s18 / s19 /
  s26 / s34 / s36a / s59 / s63 all carry the pattern now ) . a NEW
  lambda at a new source line is a NEW closure type -- a fresh
  " live " call with fresh lambdas lights nothing .
THE GCOV FILE FORMS ( the coverage-increase round ) : ` gcov -t `
  prints to stdout and writes PLAIN .gcov files ( no function
  sections ) -- the per-instantiation analysis needs ` gcov -f -b `
  . and a one-step ` g++ --coverage x.cpp -o x ` loses the named
  .gcno ( temp-object naming ) -- compile to a NAMED .o in the run
  directory , then link , or the gcda answer is "stamp mismatch" .
THE CLEAN-ROWS CONTRACT , THE HARD WAY ( the coverage-increase round
  ) : the dag-shortest-paths kernel rides the shared kahn face whose
  contract is CLEAN rows -- a "live entry" call with junk targets (
  4 , 9 >= n ) walks the in_degree row OOB and SEGFAULTS ( the
  degenerate round 's junk-g face was only ever safe behind the junk
  ENTRY that settles everything unreached BEFORE the rows are
  touched ) . the junk targets ride the OTHER distances faces only .
THE MAKEFILE TABS ( the minijzc round ) : the hand-rolled
  build/Makefile is UNTRACKED ( build/ is gitignored -- it rides the
  zip ) ; a spaces-for-tabs corruption dies at "missing separator"
  with NO line number that helps ( sed -n 18p | cat -A shows the 8
  spaces ) . the touch target exists BECAUSE make tracks no header
  deps -- a vendor swap with unchanged .cpp files answers " nothing
  to be done " with STALE .o files .
THE TYPED-FROM-MEMORY CONSTANTS TRAP ( the aes round ) : two ways a
  " reference " lies . one : constants typed from MEMORY ( the
  inv_mix_columns rows were typed 11 14 9 13 / 9 13 11 14
  -- the FIPS inverse circulant is 9 14 11 13 / 11 13 9 14 ) ;
  every nontrivial constant MUST come from a generated or published
  source , and the published one wins ties . two : the reference
  ITSELF must be verified first -- python 's pow ( a , 254 , 256 )
  is INTEGER modpow , NOT GF ( 2^8 ) exponentiation , and the
  sbox it " derived " had every even entry 0x63 ( a plausible-looking
  wrong table -- row 0 read 63 7c 63 96 63 67 ... ) . pin the
  reference against a PUBLISHED table ( the FIPS sbox row , the
  C.3 ciphertext ) before trusting anything downstream of it . the
  localization pattern that paid : the named-step debug probe (
  schedule / ark0 / rd1 / rd2 / output each dumped + compared
  against a second , now-verified reference ) -- and a
  constexpr-variable dump tells compile-time and runtime answers
  apart in one run .
THE BE-WORDS FIRST INSTANTIATION ( the aes round ) : nothing in the
  repo had ever instantiated uintN_t under a big-endian-words
  version before the AES test did -- and the strict warning face
  fired -Wsign-conversion INSIDE uintN.hpp 's own BE branch (
  `(word_count - 1) - i` under an INT argument ) . the trigger is
  the int-literal nth_word call ( nth_word ( 0 ) / nth_word ( 2 ) )
  -- always pass uintlen_t into nth_word ; the lib 's own
  internals stay clean ( they spell uintlen_t ) , and the warning
  dies at the call site without touching uintN.hpp .
THE GREEN-BUILD LYING-DOCS TRAP ( the 99bcd55 round ) : a re-land
  can carry the round 's DOC edits but DROP its NEW FILES ( the
  git-add-u shape , now THREE for three : the nine corpus files ,
  the aes trio ) -- and the tree still BUILDS GREEN because the
  __has_include guards hide the absence , while ALGO documents
  functions the tree does not carry . a green build is NOT an
  absorbed round : grep every file the docs CLAIM against the tree
  ( the doc-claims-vs-tree check ) before the loop closes . and
  when a re-restore must be rebuilt from the docs : the ALGO
  complexity line IS the contract ( the 13-mul gf_inv chain , not
  the 15-mul loop ) , and every pin rides a generated or published
  source -- the display-split pin typing ( 1a5da4c1 mis-split as
  1a a5 da 4c ) is caught only by a MECHANICAL diff against the
  oracle 's bytes , never by eyeballing .
THE MOVED-FILE RE-LAND ( the 635b3d6 round , the FOURTH drop ) : a
  re-land can DELETE a file from its old home while its companion
  umbrella edit names a NEW home the commit never adds -- the
  deletion rides git-add-u , the new path needs a fresh git-add and
  dies . the signature : an include REMOVED from one umbrella and
  ADDED ( same spelling , __has_include-guarded ) to another , plus
  an all-minus file deletion in the stat . the remedy : restore at
  the home the UMBRELLA names ( not the old one -- restoring at the
  old home quietly reverts the author 's own move and leaves his
  edit dark ) , repoint the direct includers , re-anchor the docs .
  AND the mid-loop payoff : the author may land his OWN new-home file
  minutes later -- possibly a full REDESIGN , not the restore 's
  content ; merge it in ( --theirs ) and rewire the companions to HIS
  faces ( published-beats-regenerated ) . the restore 's value is
  holding the home + the gates , never the bytes .
  and the vendor corollary : a fresh minijzc clone carries NO
  mjz_lib ( it is gitignored , it rides the zip ) -- the re-vendor
  from the restored tree is always the first minijzc task , and the
  AES battery must be re-run against the VENDORED copy too ( the
  vendor is the face minijzc compiles , not the String tree ) .
THE SILENT CONTRACT DRIFT ( the 2c586a8 round ) : an upstream push
  can carry a SEMANTIC change in a kernel with no commit message to
  say so ( the "." bodies ) -- the author 's canonicalize() refactor
  also moved the mechanical condensation to the crossing-only contract
  ( the intra-scc arcs now drop AT THE BUILD ) while every consumer
  ( the battery 's KAT , the fuzz oracle , the ALGO entries ) still
  spoke the retired self-loop-preserving contract . the signature :
  the battery fails to COMPILE on a clean upstream state ( the KAT 's
  static_asserts are the tripwire -- mech_edges 3 vs the code 's 1 ) ,
  the fuzz fails checks on the FIRST seed . the remedy : the author 's
  CODE is the newest authority ( the filter view is deliberate ) ,
  migrate every consumer to the ruling , probe-verify any new KAT
  numbers BEFORE writing the static_asserts , and re-state the ALGO
  entries in the current-contract voice ( no history ) . the
  step-loop 's " inspect that " means RUN the gates first -- a fetch
  that answers " behind 1 " is not a no-op .
