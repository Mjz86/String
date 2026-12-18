# CONTINUE -- next-session state ( fix branch , THE BINARY-INSPECTION round paid : the codegen catalog + the prettified artifacts + his promotion review )

> **IMPORTANT.md IS A MUST READ -- EXAMINED FULLY , not a glance or a
> 100-line view** ( the author 's 79deb7b ruling + his 404349a reminder ) :
> every session starts there , every line of it -- the pitfalls + the
> loop + the archive contract + the command blocks are not optional .

read this first , then ` git log --oneline -8 ` to see where we are .
the shape ( the 3071087 ask ) : the state first , the next steps ,
the protocol , then the compact one-line ledger .

## where the work stands

- repo : https://github.com/Mjz86/String , branch fix , local commits
  past the author 's 46388b4 ; NO push credentials on this box -- the
  7z archive IS the delivery vehicle ( the author pulls from it ,
  squashes , and lands ) .
- THE BINARY-INSPECTION ROUND : PAID -- a codegen paragraph in EVERY
  ALGO.md section ( 79/79 , gcc-14 -O3 + clang-19 -O3 , both compilers '
  shapes + the honest verdict ) . the harnesses + the stats spell +
  the ghidra suite + the agreement probes live in the session archive
  at scripts/bininspect/ ; THE DECOMPILE PROCESS is documented
  EXTENSIVELY in lessons.md ( the six stations + the traps -- the 60s
  budget that silently drops kernels , the multi-MB files that kill
  agents , the verification station ) .
- THE PRETTIFIED DECOMPILED ARTIFACTS : decompiled/ ( 135 kernels , 10
  C11 files + README , audited kernel-by-kernel ) -- GITIGNORED by the
  author 's own ruling ( he strips it from history , he wants the
  artifacts ) ; they ride the 7z ONLY .
- HIS e4644fa PROMOTION : the two new faces land entries in ALGO 's
  ssa.hpp section -- calculate_live_defs agrees EXACTLY with
  opt/mark.hpp 's calculate_live_sites ( promotable as-is ) ;
  make_copy_rename is the version-honest rename but NOT a drop-in for
  build_copy_rename ( the capture-then-redefine disagreement class --
  the old conflates SSA versions ) ; the open author-calls live in
  TODO 's head item ( the s65 oracle migration , the junk-dest
  meaning , the result-domain widening ) .
- THE REAL LIB FIXES this session : opt/structure.hpp + ../idf.hpp +
  opt/escape.hpp + ../search.hpp ( the lone-include wall class ) ; the
  free vformatln_to / vformatlna_to newline loss ( print.hpp -- the
  bakery checks now pin the FIXED behavior ) ; all_users.hpp 's
  patchbay-FIRST order restored ; the author 's make_copy_rename
  compile fix ( bool -> auto ) .
- the standing state : the box 's g++ 14.2 OOMs the AGGREGATE TU ( the
  per-family split is the g++ spell , the clang-19 aggregate is the
  full gate -- the re-bootstrap spell is in lessons.md ; /tmp dies
  with the box ) ; the aes TU needs -lcrypto and stays separate by
  contract ; NO push credentials .
- the author 's RULINGS to carry forever : opt/*.hpp is not his
  responsibility yet ( promotion opt->graph = passed his bar ) ; no NEW
  graph/*.hpp files from me ( change existing only , he reviews ) ; the
  usage files include ONLY their component headers via true-relative
  paths ; comments in lib files are the LAST resort ( ALGO.md carries
  the graph catalog , the six test_users reports carry the non-graph
  catalog ) ; the unsafe-uni base is unsafe BY DESIGN ( his 7f85367 --
  do not re-raise ) ; THE SUBAGENT-LAUNCH FETCH RULE ( before + after
  every fleet launch ) .

## the tools on this box ( the full pathways live in lessons.md )

- clang-19 : the apt.llvm.org deb route ( rootless dpkg-deb -x ; the
  llvm-19 PACKAGE carries llvm-objdump -- the other four debs do NOT ) .
- ghidra 12.2 + JDK 25 ( Temurin tarball ) : the release-zip +
  adoptium spells in lessons.md ; ~2 min per 5 MB binary ALONE .
- gcov : ships with the gcc package ( the --coverage spell + the
  stale-.gcda trap in lessons.md ) .
- pip route ( no root ) : cmake , clang-format , py7zr ( the 7z spell ) .
- the driver pattern : the three-line .cpp wrapper ( lessons.md +
  IMPORTANT.md ) .

## the next steps

1. the post-archive loop check -- the author lands task commits
   MID-SESSION ( this round alone : fourteen ) ; re-fetch until a
   post-correction fetch answers nothing .
2. the TODO.md head items : the e4644fa open seams ( his three calls )
   + the non-graph author-call ledger ( the vformatln PAID note rides
   the byte_str line ; the rest stand ) + the all-graph-lib remainders
   -- all author-call items ; the UX verdicts + the reports + the ALGO
   entries are the supporting records .
3. a gcov coverage refresh stays a standalone ask ( COVERAGE.md still
   carries the 95.21 % snapshot ; the spell is now in lessons.md ) .
4. the minijzc side : fetch his repo before touching it again ( the 7z
   delivery is the vehicle ) .

## the standing protocol ( unchanged + the rulings )

- fetch origin PERIODICALLY mid-round ; ALWAYS before any long compile
  ; AND IMMEDIATELY BEFORE + AFTER EVERY SUBAGENT LAUNCH ( the
  5dc1465/b9ce9e8/8c5738b rule -- IMPORTANT.md ) ; if upstream moved ,
  inspect the diff , fix , redo the batteries , RE-FETCH -- the loop
  only ends when a post-correction fetch answers nothing .
- WORK IN PARALLEL while agents run -- the docs , fixes , fuzz writing
  + gates all ride the agents ' window , never idle-wait .
- THE COMMENT RULE : in the lib files the comment is the LAST resort
  ; the test headers ( graph/test + test_users ) are exempt .
- THE 9973b94 RULINGS : no NEW graph/*.hpp files from me ; opt/*.hpp
  promotion is his bar .
- THE USAGE-FILE SHAPE : TRUE RELATIVE includes ( the no-I contract )
  ; the first-time-user discipline ; the reports land in reports/ .
- THE GATES ( this box ) : the clang-19 strict aggregate ( 0/0 is the
  bar ) + the users suite ( mjz_lib/test_users/all_users.hpp ->
  run_test_users_suite ) + the graph battery ( graph/test/alllib.hpp
  -> run_all_graph_tests ) + a fuzz window ( run_graph_fuzz ) + the
  aes TU ( -lcrypto , separate ) .
- IMPORTANT.md 's checklist discipline : TODO.md keeps ONLY not-done
  items ( paid / fixed / retired items LEAVE the list ) .
- finish : commit , the fetch loop until it answers nothing ,
  SESSION_SUMMARY.md + CONTINUE.md rewritten , the 7z archive (
  everything incl .git + the gitignored decompiled/ artifacts ) , one
  last loop check .
