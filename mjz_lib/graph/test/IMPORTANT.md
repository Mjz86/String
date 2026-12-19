# IMPORTANT.md:



## MUST FOLLOW( DO NOT REMOVE):
pull the https://github.com/Mjz86/String , we work on the fix branch , after each session you: commit  , step-loop: and if there is something in upstream , inspect that and then after the correction , redo the step-loop until no upstream changes  come after corrections,  finish session with, write a summary and continue file markdown , and archive everything in the repo including .git as 7z ( the standing form , the 34b5eb8 ask ) , after archiving do one last check of loop
context is in String/mjz_lib/graph/test/CONTINUE.md , IMPORTANT.md , SESSION_SUMMARY.md, ALGO.md , TESTS.md , lessons.md , TODO.md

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
  the next-session STATE + the protocol ( where the work stands , the gates , the standing rules ) .
 - TODO.md:
  the checklist of things to do ( the 8516cdd split -- the todo responsibility moved out of CONTINUE.md ) : the action items first , then the per-file ledger as checkboxes .
  ONLY NOT-DONE ITEMS STAY : a paid / fixed / retired todo LEAVES the list ( the record lives in the round records + the ALGO entries ) ; a partially-paid item keeps ONLY its still-open remainder ; a done-but-unmarked item gets checked against the code before the list is trusted .





 u have permission to change the structs, API and ABI in the fix branch ( the structs that originate outside the fix branch no)

 write the code in repositories own style  , modern , generic , version_v, callback driven, index , allocation optimization , constexpr ,c++20 ranges and views , ect ,
 also , when wanting to write a CSR use the existing one!

any change that is commited by you or author must be accompanied for in algo.md

a routine  task is , reviewing the non-test files and writing fuzzing coverage for 100% meaningful coverage of fuzz testing , in the graph file. and improve the quality of the code to match the authors style , the author style is the files from main branch ,
to effectively do this , first catalog ALL non test functions in graph lib  and put it in a ALGO.md file in the graph/test folder, write a descrptive summary , the time complexity , weaknesses and strenghth and author stule alignment , ( not all author written files are 100% aligned , somthimes they r just low levl)   and for the non test branch ones , things to do as improvment , such as style , time/memory complexity , using canonical CSR or stack or que and extracting sub algorithms or using existing ones


 when removing existing unreachable code files , replace the content with empty, do not remove the file itself

YOU MUST CHECK UPSTREAM LOOP AT:
 - session start
 - session end
 - each commit
 - before each fuzz round ( dont retry fuzz till integration)
 - optionally , when confused u can ask me something and go on your work.
 
 * i may respond with an empty commit with the diff massage as prompt

 * you may commit before verification then ammend later

 * do extra stuff when doing long fuzz checks ( put every runner , like tests/selftests/compile/build in background) , and try to not do long(+5min) fuzz unless needed/told

 * write fuzz for every graph component u found not fuzzed

 * TOOL INSTALLATION IS A MANDATE ( the 0066d10 ruling ) : every tool
   a session bootstraps gets its install pathway + workarounds written
   into lessons.md THE SAME SESSION ( the summary rides CONTINUE.md ) --
   the future session must find the spell , not rediscover it . the
   DRIVER PATTERN rides the same ruling : the repo keeps .hpp only --
   the run shape is the three-line .cpp wrapper ( the recipe in
   lessons.md ) , include via a true-relative-or-absolute path , NO -I
   flags , call the suite 's run function .
# commands:


 find mjz_lib -iname '*.hpp' -o -iname '*.cpp' | xargs clang-format -i  --style=LLVM

clang++ -std=c++2a -O3   -g   -fconstexpr-steps=55555555 -fexperimental-library  -march=native   -Wall -Wextra  -Walloca -Wcast-align -Wcast-qual -Wctor-dtor-privacy -Wdeprecated-copy-dtor -Wdouble-promotion -Wenum-conversion -Wfloat-equal -Wformat-signedness -Wformat=2 -Wmismatched-tags  -Wmultichar -Wnon-virtual-dtor -Woverloaded-virtual -Wpointer-arith -Wrange-loop-construct -Wshadow -Wuninitialized -Wvla -Wwrite-strings -Wsign-conversion -Wdelete-non-virtual-dtor  -ferror-limit=30       -lstdc++

## common pitfalls ( DO NOT REMOVE)( MAY ADD ENTRIES):

THE FORMAT-SORT EATS LOAD-BEARING INCLUDES ( the new-components-fuzz
round , the all_users.hpp story ) : clang-format --style=LLVM SORTS
INCLUDES -- a load-bearing include order ( the patchbay knob ) gets
silently re-sorted by the author 's own format command , and a
worktree fix " vanishes " between the edit and the commit ( the
previous session 's patchbay-FIRST reorder was eaten EXACTLY so --
upstream kept the comment , the order itself reverted ) . the rule :
an order-sensitive include block gets the ` // clang-format off/on `
guard ( all_users.hpp carries it ) -- verify a format pass did not
reorder your includes before committing .

THE BACKGROUND-PROCESS KILL ( the new-components-fuzz round , the
author 's c2eef5b ask ) : this sandbox kills background processes
between tool calls -- it can occur sometimes when multiple tools run
or under backend load ( the nohup+& chain and the long fuzz both died
mid-run this round : the gates chain vanished with no log , the fuzz
stopped ~650 iters in ) . the rule : launch + wait INSIDE one tool
call with a generous timeout ( each long gate -- compile , battery ,
fuzz window -- rides its own call ) ; a background runner 's output
is only trustworthy from the call it ran in .

THE SUBAGENT-LAUNCH FETCH RULE ( the author 's 5dc1465 + b9ce9e8 asks ,
enforced after his 8c5738b scolding -- " i told u to pull upstream before
and after agent launch , why did u ignore me :( " ) : FETCH ORIGIN
IMMEDIATELY BEFORE EVERY SUBAGENT LAUNCH AND AGAIN RIGHT AFTER THE FLEET
RETURNS -- the author watches the sessions live and lands task commits
DURING the agents ' window ; a fleet that launches stale answers asks that
arrived before it started , and the scolding was earned by exactly that
( the binary-inspection round 's first four agents ran while 13 upstream
commits sat unread ) . the gate fetches ( session start / end / each
commit / before fuzz ) do NOT cover the fleet 's window -- the launch +
return fetches are their own separate obligation .

THE ABSOLUTE-INCLUDE BAN ( the author 's 12582f7 ask ) : a quoted
include must be a TRUE RELATIVE path from the including file --
`graph/csr.hpp` from a test header only resolves with an -I flag ( the
author 's standalone TU died on exactly that ) . every header is now
reachable by its own relative path ( from graph_users/ that is
`../../csr.hpp` , from graph_fuzz/<fam>/ that is `../../../csr.hpp` ) ;
a TU anywhere can include any header with NO -I flags -- keep it that
way , and verify with a no-I standalone compile when adding headers .

THE PERIODIC UPSTREAM VISIT ( the author 's bf23a82 + fa23f27 asks ) :
fetch origin PERIODICALLY mid-round , not only at the gates -- and
ALWAYS before any long compile ( a multi-minute build is exactly the
window the author 's next ask lands in ) -- the author lands task
commits DURING a round ( this round alone : four at the start , two
mid-round , four more at the protocol ) and the fetch is the only RX .
a long round that never fetches answers the author hours late .

THE PARALLEL-WHILE-AGENTS-RUN WAY ( the author 's c4a1ef1 ask ) :
work in PARALLEL while the agents run -- the docs , the fixes , the
fuzz writing , the gates all happen during the agents ' window ( this
round : ALGO.md + the library fixes landed while five usage agents
ran ) . this is THE WAY now : never idle-wait an agent , always carry
the next own-work item into the window .

THE AUTHOR CAN SEE + ANSWER MID-SESSION ( his cc686a1 + 552fc6b notes )
: the author views the session 's text box and answers DURING the
round ( the git-as-messenger commits arriving mid-session are that
channel ) -- fetch often , answer everything , expect him to be
watching the long compiles too .

THE OUTPUT-DISPLAY ARTIFACT ( the all-graph-lib round ) : the tool
output pipeline can EAT a literal `[h` sequence ( `wave_que[head++]`
rendered as `wave_queead++]` ) -- the bytes are FINE ( od proves it )
but the display lies . verify suspected file corruption with the Read
tool or `od` , NEVER with a plain cat/grep echo -- a " corrupted "
line in tool output is a display artifact until od says otherwise .

the list 's shape ( the 2026-12-12 rework , the author 's asks ) : the
FREQUENT traps live HERE , compact and low-effort to read ; the
UNCOMMON traps and their full stories live in lessons.md ( the archive
-- a trap that repeats gets promoted back ) . newest at the top ; the
CAPS title names the trap , the round tag names the session that hit
it , the body is the trap and the rule .

THE COMMENT-MINIMAL RULING ( the author 's 53b628a ) : " i dont like
comments , i like minimal , and names being the explanation , but ,
algo.md is where i have a catalog of the things comments would do " --
in the graph lib files the comment is the LAST resort : the name states
it , the requires-clause states the contract , ALGO.md carries the
catalog . the comments the 31ea88a round added ( the sized-range notes ,
the tuple-face banner , the apply twin note ) were trimmed the same
hour -- write the explanation into the name or the catalog , never the
comment .

THE UPSTREAM CHECK ( frequent -- the author 's 8a63759 scolding ) :
" just rn u fuzzed without checking upstream and thats annoying " --
the loop is NOT optional : session start , session end , each commit ,
BEFORE each fuzz round ( dont retry fuzz till integration ) , and
after any correction -- re-fetch until a post-correction fetch
answers nothing . the author lands task commits MID-SESSION ; the
fetch is how you see them .

THE AUTHOR 'S DRAFTS MAY NOT COMPILE ( the author 's own 8a63759 note
+ the idfscc collect ) : " i can make mistakes , especially in my
initial draft of code , so dont be suprized if it doesnt compile " --
a collect can arrive mid-rename ( an undeclared local inside the
loop , the same face defined TWICE with the second body recursing
into ITSELF , stale relative includes , the riders still speaking the
old names ) . three of the four breaks fire only at INSTANTIATION --
the build gate IS the tripwire ; grep the tree for includes of every
NEW file before trusting a green build ( an orphan draft hides from
every gate ) . fix style-faithfully , never a redesign of your own .

THE SQUARE-BRACKET AGGREGATE-ORDER SWAP ( the seeded-ramp round ) : a
braced aggregate initializer with many fields cross-wires SILENTLY --
the seeded legality verdict landed in the descent 's non-convergence
flag and the static_assert failed under the WRONG NAME . count the
FIELDS and the INITIALIZERS together ( or use designated
initializers -- C++20 has them for exactly this ) ; an aggregate never
reorders itself for you , and a wrong-name failure points at the wrong
kernel .

THE CSR N vs N+1 ( the canonicalization round ) : make_basic_forest
builds nodes_index with N entries ( BEGINs only -- the last row 's
end IS the edges count ) . the first drafts of every hand-rolled CSR
build made n+1-sized arrays ( a phantom row -- node_count ( )
miscounts ) and read nodes_index [ t + 1 ] OOB at the last row . THE
CANON : count into [id+1] , prefix , fill , then POP_BACK the
trailing total .

THE STALE BINARY ( the minijzc round ) : the hand-rolled
build/Makefile tracks NO header deps -- a vendor swap with unchanged
.cpp files answers " nothing to be done " with STALE .o files ( and a
spaces-for-tabs corruption dies at " missing separator " with no
helpful line ) . TOUCH src/tu/*.cpp after header edits ; re-run the
binary , never trust the timestamp .

THE DOC-READABILITY REQUIREMENT ( the 3071087 ask ) : CONTINUE.md and
IMPORTANT.md are read EVERY session at the START -- a hazard-to-read
doc costs every future session . keep them concise and low-effort :
short bullets , the state first , the ledger compact ; DONT reduce
the requirements tho -- compact the FORM , never the content ;
lessons.md carries the long stories .

THE NO-FETCH,LONG-WAIT pattern:
not following the rules specified in must follow, waiting for long periords of time on tasks, some of which have infinite loops. 