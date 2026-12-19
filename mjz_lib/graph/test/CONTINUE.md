# CONTINUE -- next-session state ( fix branch , THE BROKEN-FACE-MIGRATION + UX round paid : the old renamer removed + the minijzc call sites migrated + the sixteen-agent UX fleet + the coverage refresh )

> **IMPORTANT.md IS A MUST READ -- EXAMINED FULLY , not a glance or a
> 100-line view** ( the author 's 79deb7b ruling + his 404349a reminder ) :
> every session starts there , every line of it -- the pitfalls + the
> loop + the archive contract + the command blocks are not optional .

read this first , then ` git log --oneline -8 ` to see where we are .
the shape ( the 3071087 ask ) : the state first , the next steps ,
the protocol , then the compact one-line ledger .

## where the work stands

- repo : https://github.com/Mjz86/String , branch fix , local commits
  past the author 's 45a0002 ; NO push credentials on this box -- the
  7z archive IS the delivery vehicle ( the author pulls from it ,
  squashes , and lands ) .
- THE BROKEN-FACE-MIGRATION ROUND : PAID -- his 2d806e3 + 4eb19b6
  asks . opt/ren.hpp is EMPTY ( the unreachable-file protocol ) :
  build_copy_rename + resolve_capped removed ( the version-conflating
  face , the one that could not serve the non-SSA streams it
  supposedly supported ) ; the sole rename face is graph/ssa.hpp 's
  make_copy_rename . s65b retired with the old contract ; s94a 's
  old-face differential retired ( the value-table oracle stays ) .
- THE MINIJZC FIX : PAID + DELIVERED -- the vendored clone re-synced
  to the String tip ; copyprop/fz_ren/unit_tests 17h migrated to
  gns::make_copy_rename ( the -1 kill keeps the original name , the
  crossed-cycle knot resolves structurally -- the seed-7406 hang
  class is gone by construction ) . gates per branch : main units
  6497/0 + selftest 208/0 + demo 206/0 + fuzz 200/0 + random-cfg 0
  + fuzz-kernels 59 x 30000 0 + the vendored AES 18028/0 ; lox units
  46/0 + corpus 10/0 + REPL + exit codes 65/70 ; qhi --test 57/0 +
  --ltest 127/0 + --fuzz 2958/0 + --lfuzz 4370/0 . the whole
  minijzc repo rides minijzc-fixed-c0d955e.7z in the delivery dir
  ( incl .git + the vendor , the archive test green ) .
- THE UX ROUND : PAID -- his 2d806e3 + 45a0002 asks . SIXTEEN
  contextless agents ( 8 graph + 8 opt , every non-test header ) ,
  the UX-purity rule held ( ONLY public headers read , never the test
  trees ) . the deliverables : mjz_lib/test_users/ux/ ( 16 usages +
  16 reports + ux_all.hpp , 1,082 checks 0 failed , the two-TU ODR
  probe green ) . the easy fixes landed per his a748ce2 ( the typo
  renames inludes->includes + cacon->canon , the bijective include ,
  the basic_index_range_t re-export , the idf/ssa_destruct clause
  truths , the escape row guard , the inv mask guard , the csr
  junk-target guards + the keep-none edge , the mst twin-convention
  line ) ; the expensive ones ( the placeholder-clause cures , the
  version_v sweep , the mst kernel divergence ) are TODO 's UX ledger
  -- all author-call items .
- THE COVERAGE REFRESH : PAID -- his 04f91f0 ask . 95.34 % of 26,205
  line-instances ( was 95.21 % / 21,928 ) ; alias.hpp 63.64 % ->
  87.50 % ( the caller-seeded table + the topological draw -- the
  fixpoint-oracle-validity lesson rides lessons.md ) ; sccp.hpp ->
  100 % ( the disjoint value pools shared a value ) . the dark map
  rides COVERAGE.md .
- the standing state : the box 's g++ 14.2 OOMs the AGGREGATE TU ( the
  clang-19 aggregate is the full gate -- the re-bootstrap spell is in
  lessons.md ; /tmp dies with the box ) ; the aes TU needs
  -fconstexpr-steps=55555555 + -lcrypto and stays separate by
  contract ; THIS sandbox kills background processes between tool
  calls ( the IMPORTANT.md pitfall -- launch + wait inside one call ) ;
  NO push credentials . cmake rides the venv ( ` pip install cmake ` ,
  /home/z/.venv/bin/cmake ) .
- the author 's RULINGS to carry forever : opt/*.hpp is not his
  responsibility yet ( promotion opt->graph = passed his bar ) ; no NEW
  graph/*.hpp files from me ( change existing only , he reviews ) ; the
  usage files include ONLY their component headers via true-relative
  paths ; comments in lib files are the LAST resort ( ALGO.md carries
  the graph catalog , the test_users reports carry the rest ) ; the
  unsafe-uni base is unsafe BY DESIGN ( his 7f85367 -- do not re-raise )
  ; THE SUBAGENT-LAUNCH FETCH RULE ( before + after every fleet launch )
  ; the typo faces are NOW fixable ( his a748ce2 supersedes the
  e35025c name-tax retirement for the easy class ) .

## the tools on this box ( the full pathways live in lessons.md )

- clang-19 : the apt.llvm.org deb route ( rootless dpkg-deb -x ; the
  llvm-19 PACKAGE carries llvm-objdump -- the other four debs do NOT ) .
- pip route ( no root ) : cmake ( the venv -- /home/z/.venv/bin/cmake ,
  the fresh-box spell rides lessons.md ) , clang-format , py7zr ( the
  7z spell ) .
- gcov : ships with the gcc package ( the --coverage spell + the
  named-.o trap + the -p path-preservation spell in lessons.md ) .
- the driver pattern : the three-line .cpp wrapper ( lessons.md +
  IMPORTANT.md ) -- launch + wait INSIDE one tool call ( the
  background-kill pitfall ) .

## the next steps

1. the post-archive loop check -- the author lands task commits
   MID-SESSION ( this round : five ) ; re-fetch until a
   post-correction fetch answers nothing .
2. the TODO.md head items : the UX round 's author-call ledger ( the
   version_v lottery , the format_* faces , the dot string UX , the
   mst kernel divergence , the contracts-in-bodies class , the
   QUICKSTART location ) + the e4644fa remainders ( the junk-dest
   meaning , the result-domain contract ) + the non-graph ledger .
3. the author 's next asks ride his git-as-messenger commits ( the
   empty .gitignore-# commits with the message as the prompt ) .
4. the coverage dark map ( COVERAGE.md ) : edge/ai/divcert/constraints
   deep arms -- the extreme-value + callback-exit classes , a focused
   fuzz pass if he asks .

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
  run_graph_fuzz ) + the ux suite ( test_users/ux/ux_all.hpp ->
  run_ux_suite ) + the aes TU ( -lcrypto + -fconstexpr-steps
  , separate ) .
- IMPORTANT.md 's checklist discipline : TODO.md keeps ONLY not-done
  items ( paid / fixed / retired items LEAVE the list ) .
- finish : commit , the fetch loop until it answers nothing ,
  SESSION_SUMMARY.md + CONTINUE.md rewritten , the 7z archive (
  everything incl .git ) , one last loop check .
