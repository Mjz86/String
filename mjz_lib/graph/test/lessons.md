# lessons.md -- the uncommon pitfalls and lessons ( the 2026-12-12 split : the FREQUENT traps stay in IMPORTANT.md , the stories live here )

the shape : one entry per trap , the same caps-title + round-tag +
body form as IMPORTANT.md 's list -- these are the UNCOMMON ones ( a
trap that repeats gets PROMOTED back to IMPORTANT.md ) . the entries
below moved from IMPORTANT.md verbatim when the author asked for the
concise frequent-only list ( the 3695ba4 / 49562b0 / 3ad56a5 asks ) .

the list 's shape : one entry per trap , newest at the top ; the CAPS
title names the trap , the round tag names the session that hit it ,
the body is the trap and the rule ( what to do next time ) . entries
are never removed -- a trap 's value is its story , not its summary .

THE FIXPOINT-ORACLE VALIDITY ( the coverage-refresh round ) : a per-def
  fixpoint verification is only an oracle when the def graph HAS a
  fixpoint -- a random CYCLIC def set ( phi v1<-v3<-v5<-{v2,v4}<-v5 )
  oscillates forever and the round cap exits MID-STATE , so the
  " every def 's rule holds " check fails on healthy kernels ( the
  first two fixes -- duplicate vars , then cyclic refs -- both failed
  exactly here ) . the rule : the fuzz draws references STRICTLY
  LOWER than the def 's own var ( the topological draw ) and the
  oracle is honest again . the cousin trap in the same round : two
  " shared value " pools drawn disjoint ( av in {-3,4} vs vb in
  {-2,3} -- no shared value , so the meet 's equal arm never fired
  and sat dark ) -- when a coverage target is an EQUALITY arm , the
  two pools must intersect by construction .

THE OUTPUT-DISPLAY BRACKET-EATER ( the eight-user round ) : the tool
  reads of ` [[maybe_unused]] ` rendered `[aybe_unused]]` -- one bracket
  swallowed by the display layer , not the file -- and a WORKING fuzz
  header almost went into the record as " broken syntax " ( the file
  compiles clean , od -c shows both brackets ). the rule : a claimed
  syntax error in a file that the BUILD already accepts is a DISPLAY
  artifact until od -c ( or the raw byte read ) says otherwise -- never
  report a broken file the gate did not break on .

THE ORACLE-MUST-RIDE-THE-FACE ( the s90 round ) : the dirty-rows edge
  count was checked against the JUNK-DROPPED sum ( the oracle filtered
  , the face copies verbatim ) -- a fail that was the TEST 's bug , not
  the kernel 's . the rule : every oracle in a fuzz round must ride
  the SAME face it checks ( verbatim count for the verbatim builder ,
  filtered count for the filtered face ) -- a mismatch of filters
  between the two sides is always the oracle 's fault first .

## the tool pathways ( the other-components round -- the author 's
fc9357f / db45b5a + 0066d10 asks : every tool bootstrapped on this
box , its install pathway documented -- the future session must not
rediscover them )

### clang-19 ( the author 's own compiler -- THE strict-face tool )

the box : Debian bookworm , NO root , NO apt access ( the dpkg
frontend lock is root-only ) , network UP . the spell : the
apt.llvm.org bookworm pool carries the .debs -- download + rootless
extract :

  B="19.1.7~%2B%2B20250114103228%2Bcd708029e0b2-1~exp1~20250114103334.78"
  mkdir -p /tmp/clang19 && cd /tmp/clang19
  for p in clang-19 libclang-cpp19 libllvm19 libclang-common-19-dev; do
    curl -sLO "https://apt.llvm.org/bookworm/pool/main/l/llvm-toolchain-19/${p}_${B}_amd64.deb"
  done
  mkdir root && for d in *.deb; do dpkg-deb -x "$d" root/; done
  root/usr/lib/llvm-19/bin/clang++ --version

THE TRAP : clang-19 alone is NOT enough -- the first compile dies at
cfloat:42 " float.h file not found " ( the resource headers :
stddef.h / stdarg.h / float.h wrappers live in
libclang-common-19-dev , NOT in the clang-19 package ) . extract all
four debs into ONE prefix . the LLVM 19 github releases have NO
x86_64-linux tarball ( only aarch64-linux / armv7a / x86_64-windows )
-- the deb route is the only one . clang works against the system
libstdc++ ( -lstdc++ like the author 's own line ) ; the aggregate TU
that OOMs g++ on this box compiles under it -- the full strict gate
now runs here .

### cmake + clang-format + 7z ( the pip route -- no root needed )

- cmake : ` pip install cmake ` -- the binary lands in the venv ( /home/z/.venv/bin/cmake
  , reachable as ` cmake ` on PATH ; ` python3 -m cmake --version ` also answers ) ;
  needed by the minijzc CMake build ( the fresh-box rediscovery : the venv survives ,
  the PATH may not -- spell the full path if ` which cmake ` answers nothing ) ; the
  hand-rolled lox/qhi Makefiles do not need it .
- clang-format : ` pip install clang-format ` -- the binary ; the box
  does not ship one ( minijzc 's cmake warns exactly this ) .
- 7z : NO p7zip binary on this box -- ` pip install py7zr ` ( 1.1.4 )
  then the python archive spell :
    import py7zr ; py7zr.pack_7zarchive ( "<name-withOUT-.7z>" , "<dir>" )
  ( the function APPENDS the .7z itself -- passing a name that already
  ends in .7z answers "<name>.7z.7z" , the new-components-fuzz round 's
  own stumble ) . verify the archive with SevenZipFile ( name ) .
  getnames ( ) + test ( ) before trusting it .

### the binary-inspection suite ( the 58abc2a round : ghidra + objdump + the stats spell )

- the disassembler floor : binutils objdump ships on the box ( the
  per-kernel stats spell : objdump -d -l --no-show-raw-insn + a
  python pass over the k_* symbols -- insns / loads / stores / jcc
  / backjumps / calls / vector / muldiv ; the spell lives at
  scripts/bininspect/extract_stats.py in the session archive ,
  the harness pattern at scripts/bininspect/g1_substrate.cpp :
  extern "C" noinline wrappers , an LCG so nothing folds , a
  volatile sink so nothing elides ) .
- llvm-objdump : rides the LLVM debs ( the llvm-19 PACKAGE is
  the one that carries it -- clang-19 + libclang-cpp19 +
  libclang-common-19-dev alone do NOT ; add llvm-19 to the
  four-deb spell ) .
- ghidra 12.2 ( the decompiler ) : the github release zip (
  570 MB ) + a JDK 25 ( ghidra 12 REQUIRES 25+ ; the box 's
  openjdk-21 is " unsupported " -- the Temurin 25 tarball via
  the adoptium API , rootless ) :

    curl -sL -o ghidra.zip "https://github.com/NationalSecurityAgency/ghidra/releases/download/Ghidra_12.2_build/ghidra_12.2_PUBLIC_20261016.zip"
    unzip -q ghidra.zip
    curl -sL -o jdk25.tar.gz "https://api.adoptium.net/v3/binary/latest/25/ga/linux/x64/jdk/hotspot/normal/eclipse"
    mkdir jdk && tar -xzf jdk25.tar.gz -C jdk --strip-components=1
    JAVA_HOME=$PWD/jdk ./ghidra_12.2_PUBLIC/support/analyzeHeadless <projdir> <name> \
      -import <binary> -scriptPath <dir> -postScript DecompK.java <out.c>

  ( DecompK.java decompiles every k_* kernel to C -- it rides
  the session archive at scripts/bininspect/DecompK.java ) .
  NOTE the box 's 3 GB RAM : headless analysis of a 5 MB binary
  takes ~2 min ALONE -- never alongside a compile ; the github
  /releases page is JS-rendered ( the asset URL comes from the
  expanded_assets/<tag> endpoint , not the page HTML ) .
- the honest tool verdict : objdump + the stats tables answered
  every codegen question the round asked ( the entries cite them )
  ; ghidra 's decompiler earned its keep on ONE spot-check per
  family at most -- install it for the decompiled-C view , not
  for the counts .

### the decompile PROCESS ( the 216cbe9 prettified-artifacts round -- the
full pipeline , end to end , so a future session can redo it )

THE PIPELINE ( six stations ) :

1. THE HARNESS ( per lib family ) : one .cpp per family in
   scripts/bininspect/ -- ` extern "C" __attribute__((noinline))
   uint64_t k_<name>(...) ` wrappers , each calling 1-2 lib faces
   with CONCRETE types ; the inputs built at RUNTIME by an LCG (
   ` lcg_s = lcg_s * 6364136223846793005ull +
   1442695040888963407ull ; return lcg_s >> 33 ` -- the compiler
   cannot fold them ) ; every result lands in a global
   ` volatile uint64_t ` sink ( nothing elides ) ; thin predicates
   looped rep 8+ . the k_ names ARE the symbol table handles --
   everything downstream keys off them .

2. THE BUILD ( both compilers ) : g++ -std=c++2a -O3 -g
   -march=native AND the clang-19 spell ( -fconstexpr-steps
   -fexperimental-library -lstdc++ ) . the -g IS the payload ( the
   DWARF feeds ghidra 's types + the objdump line info ) . the
   binaries must RUN exit 0 ( a parity exit 1 from the sink '
   s checksum is FINE -- it is data , not a crash ; do not let a
   ` && ` chain mistake it for a failure and skip the next build
   -- this exact slip once cost the gcc side a whole rebuild ) .

3. THE STATS PASS : python3 scripts/bininspect/extract_stats.py
   <binary> <outdir> -- the per-kernel table ( insns / loads /
   stores / jcc / backjumps / calls / vector / muldiv ) + one
   raw .asm per kernel . CAVEAT : the table counts only the
   k_ WRAPPER 's own body -- both compilers outline big template
   faces into weak bodies the wrapper calls ; when an entry needs
   the true kernel numbers , walk the call graph ( the agents '
   merge_outlined.py / face_stats.py shape ) or disassemble the
   outlined symbol directly .

4. THE GHIDRA PASS ( the raw C ) : analyzeHeadless per binary
   into a FRESH project dir ( mkdir it first -- analyzeHeadless
   aborts on a missing dir ) with DecompK.java as the postScript
   ( it decompiles every k_* function to C ) :
     rm -rf projX && mkdir projX && JAVA_HOME=/tmp/ghidra/jdk \
       ./ghidra_12.2_PUBLIC/support/analyzeHeadless /tmp/ghidra/projX pX \
       -import <binary> -scriptPath <the scripts dir> \
       -postScript DecompK.java /tmp/ghidra/gN_decomp.c
   THE 60-SECOND TRAP : DecompK decompiles with a 60s-per-function
   budget -- the WIDEST kernel of the round ( k_use_lists , 1382
   insns ) was silently LOST to it ( the file came back 12/13 ,
   no error ) ; the re-decompile with the budget raised to 900s
   recovered it . CHECK THE KERNEL COUNT against the harness 's
   k_ count -- a silent missing kernel is a missing kernel .
   RUN IT ALONE ( 3 GB box : ~2 min per 5 MB binary ; never
   alongside a compile ) .

5. THE SPLIT : the raw decomp .c is megabytes -- ONE FILE PER
   KERNEL or nothing downstream can read it :
     re.split(r'(?m)^// ==== (\w+) \(', text)  ->  <family>__<k>.c
   ( the split script rides scripts/bininspect/ ; the same split
   feeds the prettify agents AND any future re-pass ) .

6. THE PRETTIFY PASS ( the author 's actual ask : " fixing the
   naming and stuff , so its actual C " + comments ) : agents ,
   ONE FAMILY FILE PER AGENT , reading the SPLIT files one at a
   time ( the multi-MB unsplit files are what killed the first
   fleet -- an agent that reads a 2 MB file dies on its own
   context ) . the pass : rename the uVar/local junk to names
   derived from what each variable DOES + the harness 's own names
   + surviving DWARF names ; undefined -> uint64_t/int64_t/size_t
   ; int bools -> bool ; STL internals as /* comments */ ; gotos
   kept when the knot resists a clean spelling ; NOTHING invented
   ( uncertain names get /* name? */ ) . the agent ALSO writes the
   per-kernel header : what it measures , the lib faces , the
   one-line ALGO codegen verdict .

THE VERIFICATION STATION ( do not skip ) : the prettify pass is
generative -- it WRITES C , so it can mis-prettify . this round '
s audit pass found real defects in the prior agents ' files :
reserve-block sizes off by n+1 , wave-loop entry tests inverted ,
DSU union-by-rank tie directions flipped , an MCS bucket
off-by-one that wrote past the arena , a missing symmetric-mirror
store , a NULL-dereference spelling , wrong stack-frame arity .
the discipline : every file re-verified kernel-by-kernel against
the raw dump + the harness source + the lib header BEFORE it
ships ; the C files compile ( gcc -std=c11 -fsyntax-only ) as
the smoke test ; the folder README carries the provenance + the
kernel->face map . the artifacts ride the 7z UNCOMMITTED ( the
author 's own ruling : he strips them from history ; the folder
is gitignored ) .

### gcov ( the author 's 7f85367 ask : the install + usage tip )

- install : NOTHING to install -- the box 's g++ 14.2 SHIPS the
  gcov suite ( /usr/bin/gcov + gcov-dump + gcov-tool , the
  gcc-14 package carries them ; a rootless pip/apt fallback does
  not exist for gcov -- it rides the compiler ) . clang 's twin
  rides the llvm debs ( llvm-profdata + llvm-cov ) -- the same
  /tmp/clang19 prefix carries them .
- usage ( the header-only-lib spell , gcc side ) : compile the
  driver TU with ` --coverage ` at -O0 ( line attribution is
  honest there ; -O2 merges lines and the per-line counts lie ) ,
  run it once , then read the .gcda :

    g++ -std=c++2a -O0 -g --coverage /tmp/probe/agg.cpp -o /tmp/probe/agg
    /tmp/probe/agg                       # writes agg-agg.gcda next to the binary
    cd /tmp/probe && gcov agg-agg.gcda   # the TU 's own report ;
                                         # every included lib header gets its
                                         # own <header>.hpp.gcov line report

- the header-only caveat : the .gcov files land in the RUN
  directory named after the INCLUDED headers ( mjz_lib/graph/...
  paths in the notes file ) -- ` gcov -o . ` from the run dir
  picks them all up ; the COVERAGE.md snapshot ( 95.21 % ) came
  from exactly this spell over the aggregate TU .
- the no-clean-run trap : a stale .gcda from a PREVIOUS run
  silently merges into the next report ( --coverage APPENDS ) --
  ` rm -f *.gcda *.gcno ` between runs or the counts lie .

### the driver pattern ( the author 's 0066d10 : the repo keeps .hpp
only -- the tiny .cpp wrapper is never kept -- the minimal recipe )

every suite header carries a run function ( the shape the aggregate
documents ) ; the driver TU is THREE lines and lives OUTSIDE the
tree ( /tmp ) -- an absolute include keeps the repo clean :

  printf '#include "/path/to/repo/mjz_lib/graph/test/alllib.hpp"\nint main(){return mjz::graph_ns::test_ns::run_all_graph_tests();}\n' > /tmp/probe/agg.cpp
  clang++ -std=c++2a -O2 <the strict flag set> /tmp/probe/agg.cpp -o /tmp/probe/agg && /tmp/probe/agg

the same shape runs ONE usage header ( include the one you want ,
call its run function ) or the users aggregator (
mjz::users_ns::run_test_users_suite ) . the quoted include is a TRUE
RELATIVE path from the TU when the TU sits inside the repo , an
absolute path when it sits in /tmp -- either way NO -I flags ( the
no-I contract holds at the TU level too ) .


THE PARALLEL-AGENTS DIFF ( the eight-user round ) : eight contextless
  agents writing eight files in ONE folder is safe ( disjoint files ,
  no shared state ) , but the non-inline-definitions trap is the ONE
  thing every agent missed -- a header with a plain ` int run_x ( ) `
  is a single-TU program today and a multiple-definition link bomb the
  day a second TU includes it ( the battery is one TU ; the ODR probe
  with two TUs is what caught it ) . the rule : the integration gate
  for agent-written headers is the TWO-TU ODR probe ( include-everything
  TU x one-caller TU , link ) , not the single harness run .

THE ORDERING-INTUITION TRAP ( the idfex round , measured twice ) : " i
think pq makes it so that we avoid visiting unwanted edges " -- the
intuition is about ORDER , the cost is a SET : the entered-row set of
a worklist walk is order-independent ( the pq twin read EXACTLY the
fifo 's entries , 3200 / 3200 per seed , two separate probe runs ) ,
so the visited-skip bit is the guard that matters and the priority
order buys NOTHING in reads while paying ~15-16 heap ops per query .
the rule : an ordering claim about avoiding visits is a SET question --
measure the reads before paying the log factor ; the only lever that
cuts reads is cutting what the ROWS carry ( the condensation ) , never
the pop order .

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
  battery TU dies at the first instantiation ) , plus the analysis
  count keyed on `edge.to` while the fill buckets by `edge.from` (
  row sizes = in-degrees , fills = out-degrees -- an OOB heap write on
  any graph whose component in-degree differs from its out-degree ,
  i.e. nearly every graph ) , plus a missing return in the canon face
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

THE PURE-DEFINITION ORACLE TRAP ( the pipeline round ) : an oracle
  written from the TEXTBOOK definition can disagree with the kernel 's
  OWN contract on exactly the shapes the textbook never names -- the
  s88 natural-loop flood caught it twice in one window . one : the
  self-loop seed ( the textbook loop seeds u onto the stack , but
  u == h re-floods the header 's OUTSIDE preds into the loop -- the
  kernel 's `work_stack[u] & 1` skip is the discipline ) . two : the
  unreachable outside pred ( a node the entry never reaches but that
  hangs into the loop region floods in under the pure definition ,
  while the kernel 's interval filter walks only preds the header
  DOMINATES -- the flood IS the dominated world , the contract ) .
  the house already knew : the s12b round deliberately kept its
  natural-loop oracle WEAK ( every member reaches its header ) instead
  of exact -- read the existing round 's oracle strength BEFORE
  writing a stricter one , the weakness is often the recorded
  contract . and the first-draft hand pins died the same way ( the
  DF self-member , the timed-not-zero unreachable intervals , the
  loop-count-vs-node-count ) : pin against the brute oracle 's
  OUTPUT , never from memory .

## the diverse round 's lessons ( the eight non-toposort users )

- **the standalone-include discipline** : matching.hpp used `none_v`
  30 times but never included `graph/opt/base.hpp` ( its only include
  was csr.hpp ) -- every OTHER opt/ header either includes base.hpp or
  never names `none_v` . a header that uses a sibling's coin ALWAYS
  includes the sibling itself -- the battery 's aggregate TU can mask
  the gap for years ( it never failed there ) . the probe that catches
  it : compile the lone include , not the aggregate .
- **the opt_ns namespace wall** : five of the eight users hit
  ' calculate_X was not declared in this scope ; did you mean ...
  mjz::graph_ns::opt_ns::calculate_X ? ' -- the QUICKSTART preamble
  ( `using namespace mjz::graph_ns`) is honest for the core family
  and silently insufficient for the whole opt/ half of the lib . the
  doc line is paid ; the re-export question is the author 's call .
- **the caller-only mirror convention** : " undirected = both
  directions in the rows " lives in fuzz comments , not docs -- and
  a one-direction graph does not fail loudly , it answers a DIFFERENT
  ( plausible ) question . every undirected-consumer face is one
  bad-but-compiling call away from a wrong answer ; the cheap fix is
  the quickstart warning line , the honest one is the mirror builder
  riding the doc .

- **the stale-fuzz-oracle class ( the 12-18 round )** : when the
  author CHANGES a face 's semantics ( the 9973b94 canon flag --
  is_canon_graph now allows parallel arcs by default ) the fuzz
  pins written against the OLD semantics go stale the same minute .
  symptom : one fuzz window fails on a seed nobody touched . fix :
  the oracle mirrors the NEW contract ( two oracles -- canon =
  sorted-with-parallels , strict = sorted-AND-unique -- checked
  against their own faces ) , never one oracle against two faces .
- **the lying requires-clause ( the 12-18 round )** : a clause can
  name an argument type the body never passes -- a clause-typed
  callback passes the concept check and dies ~100 lines deep in the
  instantiation . you cannot fix it with a placeholder ( requires-
  expression parameters reject `auto` -- gcc says "placeholder type
  not allowed in this context" ) ; the only honest fix is making
  the BODY pass a spellable type ( the span-buffer ) so the clause
  can tell the truth . the tell : every in-tree caller spells
  `auto&&` because the documented type never worked .
- **the include-set blind spot of the aggregates** : a header that
  only ever compiled behind alllib_import.hpp ( the fuzz harness )
  hides its missing includes the same way the battery TU hides
  them -- the STANDALONE one-include TU is the only gate that
  catches the class ( dot.hpp , matching.hpp -- now two sightings ) .
  every new component gets the lone-include check in its round .
- **the subagent deadline discipline ( the 12-18 round )** : eight
  heavy contextless agents launched at once -- two finished in
  budget , six hit the wall with their CODE done and their REPORTS
  missing . the continuation pattern ( a focused agent inheriting
  the file : verify + mutation check + standalone check + write the
  report ) recovered all six honestly -- the discovery trail rides
  the file 's own comments . the budget lesson : one agent = one
  usage = one report ; split the session when the wall approaches .
