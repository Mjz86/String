# CONTINUE -- next-session state ( fix branch , THE OTHER-COMPONENTS round paid : the build repair + the six non-graph usages + the minijzc vendor )

> **IMPORTANT.md IS A MUST READ -- EXAMINED FULLY , not a glance or a
> 100-line view** ( the author 's 79deb7b ruling + his 404349a reminder ) :
> every session starts there , every line of it -- the pitfalls + the
> loop + the archive contract + the command blocks are not optional .

read this first , then ` git log --oneline -8 ` to see where we are .
the shape ( the 3071087 ask ) : the state first , the next steps ,
the protocol , then the compact one-line ledger .

## where the work stands

- repo : https://github.com/Mjz86/String , branch fix , local commits
  past the author 's 404349a ; NO push credentials on this box -- the
  7z archive IS the delivery vehicle ( the author pulls from it ,
  squashes , and lands ) .
- THE BUILD REPAIR : the author 's 9e57c9d regalloc retirement left
  11 errors + 35 warnings on his clang build -- ALL paid ( the four
  callers migrated to the current faces , the registers usage
  recomposes the retired greedy allocator from build_interference_
  undirected_graph + color_graph_greedy + the packed spill pass ) . a
  PORTABLE CLANG-19 NOW LIVES ON THIS BOX at /tmp/clang19/root/usr/
  lib/llvm-19/bin/clang++ ( the apt.llvm.org debs , dpkg-deb -x --
  rootless ; NOTE : /tmp dies with the box , re-bootstrap from
  apt.llvm.org/bookworm/pool/main/l/llvm-toolchain-19/ if needed :
  clang-19 + libclang-cpp19 + libllvm19 + libclang-common-19-dev ) --
  THE FULL STRICT AGGREGATE TU COMPILES UNDER IT ( g++ still OOMs ) ,
  that is the new standing full-gate spell .
- THE OTHER-COMPONENTS ROUND ( the non-graph side ) : SIX first-time-
  user programs -- slotcar ( allocs ) , dumbwaiter ( threads ) ,
  bakery ( byte_str + formatting ) , observatory ( uintN/uintdyn/
  uintconv/maths ) , patchbay ( the tuple family ) , aquarium (
  containers + lifetime + id ) -- 290/290 facts PASS , zero warnings
  on g++ AND clang-19 strict , the reports + the aggregate in
  mjz_lib/test_users/reports/ , the aggregator all_users.hpp ( THE
  INCLUDE ORDER IS LOAD-BEARING -- patchbay first , the lifetimes
  trace knobs before any lib include ) . eight compile/safety lib
  riders paid ( page_alloc_base x3 , pool_alloc , the uintN/uintdyn
  swaps , the mjz_cos fwd-decl , lock_guard declval , two
  standalone-include fixes ) ; the semantic findings are pinned
  author-call in TODO.md + the reports .
- THE MINIJZC VENDOR ( his 50fd18a ) : PAID on all three branches (
  main/lox/qhi ) against the String tip -- the three rename riders +
  the missing src/mjz_lib bridge on lox ; all five gates green ; the
  whole minijzc repo ( incl .git + the vendored clone ) in the 7z in
  the delivery dir . minijzc lives at /home/z/my-project/minijzc_repo
  on this box ( the clone is gitignored in String 's archive -- it
  has its own 7z ) .
- the standing state : the box 's own g++ is 14.2 ( the aggregate TU
  OOMs under g++ -- the per-header split remains the g++ spell , the
  clang aggregate is the full gate ) ; NO push credentials ; the aes
  TU needs -lcrypto and stays separate by contract ; the author 's
  RULINGS to carry forever : opt/*.hpp is not his responsibility yet
  ; no NEW graph/*.hpp files from me ( change existing only ) ; the
  usage files include ONLY their component headers via true-relative
  paths ; comments in lib files are the LAST resort ( ALGO.md carries
  the graph catalog , the six test_users reports carry the non-graph
  catalog ) .

## the tools on this box ( the fc9357f + db45b5a summary -- the full pathways live in lessons.md )

- clang-19 : /tmp/clang19/root/usr/lib/llvm-19/bin/clang++ ( the
  apt.llvm.org deb route , rootless dpkg-deb -x -- /tmp DIES WITH THE
  BOX , the re-bootstrap spell is in lessons.md , the float.h trap
  rides it : libclang-common-19-dev is NOT optional ) . THE FULL
  STRICT AGGREGATE RUNS UNDER IT ( g++ still OOMs the aggregate --
  the clang aggregate is the standing full gate ) .
- pip route ( no root ) : cmake ( the minijzc build ) , clang-format
  ( the binary ) , py7zr ( the 7z archives -- no p7zip on this box ) .
- the driver pattern ( the 0066d10 mandate ) : the three-line .cpp
  wrapper , the recipe in lessons.md + IMPORTANT.md .

## the PREPARED next-session round ( the author 's 58abc2a , held back
per his b054428 -- the agent-running part , ready to launch )

- THE BINARY-INSPECTION ROUND : using ghidra / pdb / similar ,
  inspect the compiled binary of the graph lib functions in
  graph/*.hpp ( BOTH the gcc build AND the clang build ) , and add a
  NEW ENTRY IN EVERY algo.md SECTION : the memory-access pattern ,
  predictability , performance expectation vs the theoretical best ,
  + an HONEST assessment of good-or-not -- the constraint : do NOT
  lose the generic-ness of the library by microoptimization of the
  codegen ( the author 's own words ) . the tool installation for
  ghidra / the disassembler suite is the FIRST task of that session
  ( the mandate applies -- document the pathway in lessons.md ) .
- the shape : the per-file ALGO entries gain a " codegen : " line
  ( the access pattern + predictability + vs-theoretical verdict )
  ; the agent fleet : one agent per graph-file family ( the same
  split as the usage rounds ) , each compiling its kernels +
  disassembling + writing its entries -- the main session runs the
  spot-checks ( the objdump ground truth vs the entries ) .

## the next steps

1. the post-archive loop check -- the author lands task commits
   MID-SESSION ; re-fetch until a post-correction fetch answers
   nothing .
2. the TODO.md head items -- the non-graph author-call ledger ( the
   vformatln newline loss , the consteval/runtime sin-cos
   disagreement , the allocs default-upstream escape , the
   mutex_ref RAII underflow , the aggregate knob-ON hard errors ,
   the id story ... ) + the all-graph-lib remainders ( the
   placeholder-clause cure , the toposort twins , the is_undirected
   complexity ... ) are all author-call items ; the UX verdicts +
   the reports + the ALGO entries are the supporting records .
3. a gcov coverage refresh stays a standalone ask ( COVERAGE.md still
   carries the 95.21 % snapshot ) .
4. the minijzc side : the author may land his own fixes on the 3
   branches ( the 7z delivery is the vehicle ) -- fetch his repo
   before touching it again .

## the standing protocol ( unchanged + the rulings )

- fetch origin PERIODICALLY mid-round ( the author watches + answers
  mid-session -- the git-as-messenger commits ) ; ALWAYS before any
  long compile ; if upstream moved , inspect the diff , fix , redo
  the batteries , RE-FETCH -- the loop only ends when a
  post-correction fetch answers nothing .
- WORK IN PARALLEL while agents run -- the docs , fixes , fuzz
  writing + gates all ride the agents ' window , never idle-wait .
- THE COMMENT RULE : in the lib files the comment is the LAST resort
  ; the test headers ( graph/test + test_users ) are exempt .
- THE 9973b94 RULINGS : no NEW graph/*.hpp files from me ; opt/*.hpp
  promotion is his bar .
- THE USAGE-FILE SHAPE : TRUE RELATIVE includes ( the no-I contract ,
  now verified on BOTH sides of the lib ) ; the first-time-user
  discipline ( hand-derivation + independent oracle + honest friction
  notes ) ; the reports land in the reports/ dir of their tree .
- THE GATES ( this box ) : the clang-19 strict aggregate ( 0/0 is the
  bar ) + the users suite ( mjz_lib/test_users/all_users.hpp ->
  run_test_users_suite ) + the graph battery ( graph/test/alllib.hpp
  -> run_all_graph_tests ) + a fuzz window ( run_graph_fuzz ) + the
  aes TU ( -lcrypto , separate ) .
- IMPORTANT.md 's checklist discipline : TODO.md keeps ONLY not-done
  items ( paid / fixed / retired items LEAVE the list ) .
- finish : commit , the fetch loop until it answers nothing ,
  SESSION_SUMMARY.md + CONTINUE.md rewritten , the 7z archive (
  everything incl . git ) , one last loop check .
