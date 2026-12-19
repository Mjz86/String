# CONTINUE -- next-session state ( fix branch , THE NEW-COMPONENTS-FUZZ round paid : the two e4644fa faces fuzzed + the copy-prop verdict )

> **IMPORTANT.md IS A MUST READ -- EXAMINED FULLY , not a glance or a
> 100-line view** ( the author 's 79deb7b ruling + his 404349a reminder ) :
> every session starts there , every line of it -- the pitfalls + the
> loop + the archive contract + the command blocks are not optional .

read this first , then ` git log --oneline -8 ` to see where we are .
the shape ( the 3071087 ask ) : the state first , the next steps ,
the protocol , then the compact one-line ledger .

## where the work stands

- repo : https://github.com/Mjz86/String , branch fix , local commits
  past the author 's c2eef5b ; NO push credentials on this box -- the
  7z archive IS the delivery vehicle ( the author pulls from it ,
  squashes , and lands ) .
- THE NEW-COMPONENTS-FUZZ ROUND : PAID -- his e727fcb + 1d333b1 asks
  ( the two graph/ssa.hpp faces ) . the s94 round
  ( graph_fuzz/ssa/s94_copy_rename_live_defs.hpp , appended-only ) :
  make_copy_rename vs the value-table interpreter + the
  single-version differential vs the old build_copy_rename ( the
  agreement domain hard-pinned ) ; calculate_live_defs vs the brute
  BFS closure + the identity bridge vs calculate_live_sites ( the
  promotion probe in-tree ) . his 1467f77 copy-prop question
  ANSWERED ( the verdict rides the ALGO entry : correct copy prop ,
  the probe 's shapes recorded ) . his c2eef5b pitfall ask landed
  ( IMPORTANT.md 's THE BACKGROUND-PROCESS KILL ) .
- THE GATE REPAIR this round : all_users.hpp 's patchbay-FIRST
  reorder -- the previous session 's fix landed upstream as the
  comment only ( the 4b616e9 squash lost the reorder -- the ROOT
  CAUSE : clang-format 's include SORTING ate it , see IMPORTANT.md 's
  pitfalls ) ; restored here BEHIND the ` // clang-format off/on `
  guard , the users suite green again .
- the standing state : the box 's g++ 14.2 OOMs the AGGREGATE TU ( the
  clang-19 aggregate is the full gate -- the re-bootstrap spell is in
  lessons.md ; /tmp dies with the box ) ; the aes TU needs
  -fconstexpr-steps=55555555 + -lcrypto and stays separate by
  contract ; THIS sandbox kills background processes between tool
  calls ( the IMPORTANT.md pitfall -- launch + wait inside one call ) ;
  NO push credentials .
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
- pip route ( no root ) : cmake , clang-format , py7zr ( the 7z spell ) .
- gcov : ships with the gcc package ( the --coverage spell + the
  stale-.gcda trap in lessons.md ) .
- the driver pattern : the three-line .cpp wrapper ( lessons.md +
  IMPORTANT.md ) -- launch + wait INSIDE one tool call ( the
  background-kill pitfall ) .

## the next steps

1. the post-archive loop check -- the author lands task commits
   MID-SESSION ( this round : two ) ; re-fetch until a post-correction
   fetch answers nothing .
2. the TODO.md head items : the e4644fa open seams ( his three calls :
   the s65 oracle migration , the junk-dest meaning , the
   result-domain caller contract ) + the non-graph author-call ledger
   + the all-graph-lib remainders -- all author-call items .
3. the author 's next asks ride his git-as-messenger commits ( the
   empty .gitignore-# commits with the message as the prompt ) .
4. a gcov coverage refresh stays a standalone ask ( COVERAGE.md still
   carries the 95.21 % snapshot ; the spell is in lessons.md ) .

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
  run_test_users_suite , patchbay FIRST ) + the graph battery (
  graph/test/alllib.hpp -> run_all_graph_tests ) + a fuzz window (
  run_graph_fuzz ) + the aes TU ( -lcrypto + -fconstexpr-steps
  , separate ) .
- IMPORTANT.md 's checklist discipline : TODO.md keeps ONLY not-done
  items ( paid / fixed / retired items LEAVE the list ) .
- finish : commit , the fetch loop until it answers nothing ,
  SESSION_SUMMARY.md + CONTINUE.md rewritten , the 7z archive (
  everything incl .git ) , one last loop check .
