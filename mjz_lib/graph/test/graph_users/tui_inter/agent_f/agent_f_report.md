# agent_f -- the four TEXT-WORKBENCH TUI projects (keylattice / gramfold / wordloom / cipherloom)

driver: `agent_f_all.hpp` -> `run_agent_f()` ( each project 's `run_<name>()()`
= its facts | its self-fuzz , all inline , the aggregate ORs the four ; the
22-line MIT banner is byte-verbatim from `spsc_ring.hpp` , the guard
`MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_f_agent_f_all_FILE_` follows
the agent_a..agent_e convention ) . compile any single header ALONE in a
/tmp TU with the absolute include , no `-I` flags .

state -- **aggregate verdict : all green** , exit 0 ( this finish pass ) :
**140 pinned facts , 0 failed** ; self-fuzz at the aggregate 's 10,000 iters
per project ( seeds 0x6b65796c31 / 0x6772616d3166 / 0x776f726431 /
0x6369706831 ) : **350,000 checks , 0 fails** . predecessor-run ( PROGRESS.md ,
the four usage files DONE+VERIFIED ) : keylattice 34/0 + 10,000 fuzz checks ,
gramfold 36/0 + 80,000 , wordloom 34/0 + 90,000 , cipherloom 36/0 + 80,000
-- all 0 fails , scripted 24x80 audits ok , run_piped pins ok , g++ and
clang-19 clean from their code .

| project   | family header                    | facts | predecessor fuzz | fuzz @ aggregate (10k iters) |
|-----------|----------------------------------|-------|-----------------|-------------------------------|
| keylattice | `graph/search_depth_first.hpp`  | 34/0  | 10,000/0        | 100,000/0                     |
| gramfold   | `graph/fold.hpp`                 | 36/0  | 80,000/0        | 80,000/0                      |
| wordloom   | `graph/toposort_acyclic.hpp`     | 34/0  | 90,000/0        | 90,000/0                      |
| cipherloom | `graph/scc_analysis.hpp`         | 36/0  | 80,000/0        | 80,000/0                      |

---

## 1. usage_keylattice.hpp -- the edit-distance lattice walker ( depth-first )

WHAT IT DOES: the target word is "lattice" , the query is TYPED -- and every
keystroke re-prices the whole ( n+1 ) x ( m+1 ) cell DAG with a fresh
Wagner-Fischer pass , then the lib 's `calculate_depth_first_intervals`
kernel RE-WALKS the lattice from the source cell : the DFS tree edges ARE
the greedy edit script ( diag-first rows : match preferred over
insert/delete ) , every lattice arc is classified live ( tree / forward /
cross / back -- a DAG answers zero back edges , pinned ) and the pre-order
the walk answers IS the desk 's walk , which ',' and '.' step the cursor
along . the app state rides the std::function 's captures ( cause : the
keys ; effect : the frame ) .

KEY MAP: a-z ( not q ) = type a query letter ( seat caps at 12 letters ) ,
`-`=erase the last letter ( the query falls back a column ) , `.`=step the
walker on along the walk , `,`=step it back , `[`=teleport home to the
source cell , `]`=teleport to the sink cell , `/`=burn the script-path
overlay into the digest ( o1 ) , `0`=reset the desk bare , `q`=quit .

INTERACTIVE STORY ( the facts run live ) : the bare lattice is 7 deletes ,
the 8-cell column one pure DFS chain ; typing 'l' re-prices the 16-cell DAG
to 15 tree + 14 cross edges at distance 6 ; typing 'lattice' letter by
letter drains the distance to 0 while the DFS tree spans all 64 cells with
zero back edges ; 'latxice' prices exactly one substitution ; '.' steps the
walker one cell along the diagonal dive , ']' teleports it to rank 7 on the
dive , `[` walks it home ; '/' burns the script-path overlay ( o1 ) ; the
13th letter finds the seat full ; the greedy script path for 'lattice' is
the pure diagonal , 8 cells source -> sink ; 'q' quits on the first step .

FACTS/FUZZ: 34 facts , 0 failed ( predecessor-run : 34/0 , self-fuzz 10,000
checks 0 fail , scripted 24x80 audit ok , run_piped pin ok ) . self-fuzz
( mine , aggregate ) : 100,000 checks / 0 fails -- arm A the lattice DP vs
the recursive Levenshtein oracle on random queries ( plus the DP vs the
walk 's sink price ) , arm B the lib DFS kernel vs a naive recursive DFS
oracle on random digraphs ( order , the four edge classes , begin/end/
parent intervals ) , arm C random key scripts vs the independent model +
the frame audit .

DIGEST FIELD MAP: `[D] d<distance> q'<query>' t<tree> f<fwd> c<cross>
b<back> h<row>,<col> u<walk-rank> o<overlay>` .

---

## 2. usage_gramfold.hpp -- the n-gram match desk ( fold )

WHAT IT DOES: a live n-gram match desk over the fixed corpus
"mississippi" . the expressions ARE strings : every window of the corpus is
an expression , the TYPED pattern rides as one more expression , and every
keystroke re-runs `calculate_equal_expression_gropus` over the whole window
set -- the comparator is a plain lexicographic string compare ( the fold 's
documented sweet spot : identities that do NOT fit 64 bits ) . the fold 's
CSR IS the suffix-ish graph : one node per equal window class , the
pattern 's row IS the match list , and the repeat rows ( size >= 2 ) are
the corpus 's repeated n-grams . typing grows the pattern , the window
length follows the pattern , the classes re-fold live .

KEY MAP: a-z ( not q ) = type a pattern letter ( seat caps at 8 ) , `-`
=erase the last pattern letter , `.`=jump the desk to the next match ,
`,`=wrap it back , `[` / `]`=shrink / grow the browse window ( refused
while the pattern owns the window ) , `/`=light the whole group table ,
`0`=reset the fold bare , `q`=quit .

INTERACTIVE STORY ( the facts run live ) : ten bigram windows over
'mississippi' fold to 7 classes ; typing 'ss' joins the ss class at seats
2 and 5 , 'issi' matches at seats 1 and 4 ; '.' jumps to the second ss
seat then wraps back , ',' wraps backward ; '-' leaves the bare 's'
unigram matching 4 seats ; `[` is refused while the pattern owns the
window ( "erase it first" ) but bare it shrinks the browse window to 1
( four unigram classes ) and ']' grows it to 3 ( seven trigram classes ) ;
'x' and 'y' fold to their own singleton classes ( g5 , g8 ) ; the 8-letter
seat caps at 'mississi' which still matches seat 0 ; the fold 's rows
equal the std::map brute classes ; the independent std::map model
reproduces the script digest ; the 12-frame stream audits clean .

FACTS/FUZZ: 36 facts , 0 failed ( predecessor-run : 36/0 , self-fuzz
80,000 checks 0 fail , scripted audit ok , run_piped pin ok -- after the
predecessor fixed 3 real draft defects : the strong_ordering operator< x2
-- gf_render table sort + selffuzz bridge ; the match-row detection that
assumed the pattern was its row 's FIRST member while members ride
ascending so the pattern is last -- the gf_row_holds scan now ; the dead
( void ) size draft cruft -- and corrected 10 hand-pinned fact values the
draft never ran ) . self-fuzz ( mine , aggregate ) : 80,000 checks / 0
fails .

DIGEST FIELD MAP: `[D] w<window> p'<pattern>' g<groups> m<matches>
c<match-pos> o<overlay> b<browse>` .

---

## 3. usage_wordloom.hpp -- the sentence-assembly constraint desk ( toposort )

WHAT IT DOES: a live sentence-assembly constraint desk . the graph IS made
of strings : the nodes are the eight WORDS of the scrambled pangram bag (
the / quick / brown / fox / jumps / over / lazy / dog ) , the arcs are
TYPED precedence constraints ( word a must step before word b ) , and every
keystroke re-runs the lib 's layered Kahn kernel over the whole word graph
-- `calculate_acyclic_graph_topological_sort_components` answers the drain
order ( the sentence the desk says ) with uintlen_t( -1 ) padding for
EXACTLY the cycle members and their downstream ( the honest -1 tail the
catalog pins ) , and the waves face (
`calculate_acyclic_graph_topological_sort_waves` ) partitions the same
drain into parallel tiers . a cycle anywhere on the sentence 's head and
the whole line falls off the desk -- live .

KEY MAP: `,` / `.`=step the from-cursor back / on a word , `[` / `]`=step
the to-cursor back / on , `i`=impose from -> to ( refused on self-arcs and
duplicates ) , `x`=pull the constraint back off , `/`=light the wave
tiers , `0`=reset the bag unordered , `q`=quit .

INTERACTIVE STORY ( the facts run live ) : the opening board has no
constraints -- all eight words drain in one wave ; ']i' imposes
the -> quick : two waves , still all drained ; the FIFO drain walks 'the'
first and parks 'quick' at the tail ; the seven-step chain sorts the whole
bag in eight waves and the desk says the pangram sentence top to bottom ;
quick -> the closes the loop : zero waves , zero drained words , the
blocked desk says nothing ; the <-> quick loop blocks only the pair -- six
words still drain in one wave ; 'i' with both cursors on one word is
refused ( no self-arc ) and again on the same pair ( no duplicate arc ) ;
'x' pulls the constraint back off , 'x' with no such constraint changes
nothing ; the overlay renders the eight wave tiers down to 'dog' ; the
independent FIFO + brute oracles reproduce 8 fixed scripts ; the 14-frame
stream audits clean .

FACTS/FUZZ: 34 facts , 0 failed ( predecessor-run : 34/0 , self-fuzz
90,000 checks 0 fail -- arm A the lib Kahn vs an independent FIFO + brute
blocked-set on random digraphs ; arm B the -1-tail / permutation /
arc-respect / waves-partition invariants ; arm C random scripts vs the
model + the frame audit ; scripted 24x80 audit ok , run_piped pin ok ) .
self-fuzz ( mine , aggregate ) : 90,000 checks / 0 fails .

DIGEST FIELD MAP: `[D] e<edges> k<ordered> w<waves> a<from-cur> b<to-cur>
c<blocked> o<overlay>` .

---

## 4. usage_cipherloom.hpp -- the substitution-cipher bench ( scc )

WHAT IT DOES: a live substitution-cipher bench . the workbench text is the
ciphertext ( a ROT13 scramble of "the slow brown fox jumps over the lazy
dog" , 22 letter seats ) and the graph IS the evolving key : one node per
alphabet letter , one arc cipher -> plain per binding , so the key is a
functional graph the keyboard edits letter by letter . every keystroke
re-runs `calculate_strongly_connected_components_canon_analysis` over the
whole key graph -- the SCC rows with scc_has_cycle ARE the key 's closed
orbits ( solve a reciprocal ROT13 pair and the orbit panel lights a 2-loop
; bind a letter to itself and a 1-loop burns in ) , the condensation DAG
is the chain forest the key carries , and the decoded line re-letters live
( '?' for the silent seats ) . collisions ( two cipher seats claiming one
plain ) are counted live too .

KEY MAP: a-z ( not q ) = bind the focused cipher seat to that plain letter
, `-`=silence the seat , `,` / `.`=step the focus back / on a seat , `I`
=whisper the seat 's true letter ( the oracle crutch ) , `/`=light the
orbit panel , `0`=reset every seat silent , `q`=quit .

INTERACTIVE STORY ( the facts run live ) : the opening decode line is all
question marks ( 42 glyphs ) ; typing 'n' binds the 'a' seat -- still a
chain forest ; binding 'a'->n and 'n'->a closes the first 2-loop orbit and
the orbit panel spells the reciprocal pair 'a n' ; binding 'a' to itself
burns a one-letter orbit in ( L1 m1 ) ; seats 'a' and 'b' both claiming
plain 'n' is a live clash ( C1 ) ; retyping the same plain letter changes
nothing ; '-' silences the seat and the orbit dissolves , '-' on a silent
seat changes nothing ; 'I' whispers seat 'a' 's true letter ( n , the same
binding ) ; solving all 22 seats leaves nine 2-loop orbits ( the ROT13
pairs ) and the fully-solved key decodes the cipher to the plain sentence
; the independent brute-oracle model reproduces 9 fixed scripts ; the
13-frame stream audits clean .

FACTS/FUZZ: 36 facts , 0 failed ( predecessor-run : 36/0 , self-fuzz
80,000 checks 0 fail -- arm A the lib SCC canon vs a brute BFS
mutual-reach oracle ( partition + cycle bits + condensation arcs ) ; arm B
degenerate keys ( empty / identity / 26-rotation / 3-orbits ) ; arm C
random scripts vs the model + the frame audit ; scripted 24x80 audit ok ,
run_piped pin ok ) . self-fuzz ( mine , aggregate ) : 80,000 checks / 0
fails .

DIGEST FIELD MAP: `[D] b<bound> s<focus> L<loops> C<clashes> m<biggest>
o<overlay>` .

---

## the verification block ( every gate below was actually run this finish pass )

drivers live in /tmp/agent_f/ , each a plain `#include "<absolute
path>.hpp"` TU + a main , compiled with NO `-I` flags .

```bash
# gate 1 -- the aggregate : all four projects , one line per project + summary
g++ -std=c++2a -O3 -g -march=native -Wall -Wextra -Walloca -Wcast-align \
    -Wcast-qual -Wctor-dtor-privacy -Wdeprecated-copy-dtor -Wdouble-promotion \
    -Wformat-signedness -Wformat=2 -Wmismatched-tags -Wmultichar \
    -Wnon-virtual-dtor -Woverloaded-virtual -Wpointer-arith \
    -Wrange-loop-construct -Wshadow -Wuninitialized -Wvla -Wwrite-strings \
    -Wsign-conversion -Wdelete-non-virtual-dtor -o tu_all tu_all.cpp
./tu_all ; echo EXIT=$?
#   keylattice: 34 facts, 0 failed        keylattice self-fuzz: 100000 checks, 0 fails
#   agent_f: keylattice ( depth-first ) ... ok
#   gramfold: 36 facts, 0 failed         gramfold self-fuzz: 80000 checks, 0 fails
#   agent_f: gramfold ( fold ) ... ok
#   wordloom: 34 facts, 0 failed         wordloom self-fuzz: 90000 checks, 0 fails
#   agent_f: wordloom ( toposort ) ... ok
#   cipherloom: 36 facts, 0 failed       cipherloom self-fuzz: 80000 checks, 0 fails
#   agent_f: cipherloom ( scc ) ... ok
#   agent_f: 4 projects ( keylattice , gramfold , wordloom , cipherloom ) , all green
#   EXIT=0

# gate 2 -- the two-TU ODR probe ( g++ )
#   tu_odr1.cpp : all four usage headers + agent_f_all.hpp , main calls
#                 run_agent_f() then tu2_f() ( the suite runs TWICE )
#   tu_odr2.cpp : agent_f_all.hpp only , tu2_f() calls run_agent_f()
g++ <the same 22 flags> -c tu_odr1.cpp -o tu_odr1.o   # exit 0
g++ <the same 22 flags> -c tu_odr2.cpp -o tu_odr2.o   # exit 0
g++ tu_odr1.o tu_odr2.o -o odr_probe                 # link : exit 0
./odr_probe ; echo EXIT=$?
#   link clean -- NO multiple-definition / redefinition noise ( every run
#   function inline , the keylattice_/gramfold_/wordloom_/cipherloom_
#   detail namespaces unique per project ) , the suite runs twice ,
#   "all green" x2 , 8x "facts, 0 failed" , EXIT=0

# gate 3 -- the warning-clean gate on TU1 under BOTH compilers
g++ <the same 22 flags> -c tu_odr1.cpp -o tu1_g.o    # exit 0
#   -> ZERO warnings from any agent_f file ; the only diagnostics are the
#      lib 's pre-existing pair ( verbatim below )
/tmp/clang19/root/usr/lib/llvm-19/bin/clang++ <the same 22 flags> \
    -fconstexpr-steps=55555555 -ferror-limit=30 -c tu_odr1.cpp -o tu1_c.o
#   -> exit 0 , ZERO-byte stderr ( not even the lib warns under clang-19 )
#   ( bonus : the clang-19 two-TU ODR probe -- both TUs 0-byte stderr ,
#     link clean , the binary runs the suite twice , "all green" x2 , exit 0 )
```

the fix this finish pass : clang-19 flagged
`usage_keylattice.hpp:746:28 -Wunused-lambda-capture : lambda capture
'rows' is not used` ( the arm-B on_tree callback -- a leftover capture the
predecessor 's g++-only keylattice gate could not see ; PROGRESS.md pins
clang-19 runs for P2/P3/P4 but only the g++ full-flag build for P1 ) .
fixed in place with the smallest change : the unused `&rows` fell off the
capture list , leaving `[&lib_classes, &lib_tree]` -- behavior-neutral ,
output byte-identical , all gates re-run green after it .

warning-clean verdict : **zero warnings from any agent_f file under g++-14
AND clang-19** ( after the one-capture fix ) . the only diagnostics in the
g++ builds are the lib 's own pre-existing pair ( below ) -- never fixed ,
recorded verbatim .

---

## lib warnings ( verbatim , never fixed )

the byte_str format machinery 's pre-existing gcc pair ( g++ only ;
clang-19 emits nothing at all -- ZERO-byte stderr on every TU ) :

```
/home/z/my-project/String/mjz_lib/memories.hpp:339:49: warning: 'void* memcpy(void*, const void*, size_t)' forming offset 16 is out of the bounds [0, 16] of object 'buf' with type 'std::array<char, 16>' [-Warray-bounds=]
  339 |       return reinterpret_cast<T *>(::std::memcpy(
      |                                    ~~~~~~~~~~~~~^
```

and the companion notes ( the huge-header column-tracking cutoff ) :

```
/home/z/my-project/String/mjz_lib/byte_str/formatting/opt_formatters.hpp:101: note: '-Wmisleading-indentation' is disabled from this point onwards, since column-tracking was disabled due to the size of the code/headers
  101 |       if (!arg)
```

```
/home/z/my-project/String/mjz_lib/byte_str/formatting/opt_formatters.hpp:101: note: adding '-flarge-source-files' will allow for more column-tracking support, at the expense of compilation time and memory
```

```
/home/z/my-project/String/mjz_lib/byte_str/traits.hpp:1034:39: note: 'buf' declared here
 1034 |       std::array<char, sizeof(T) * 2> buf{};
      |                                       ^~~
```

---

## shared weaknesses / honest margins

- all four desks re-run their kernel inside the RENDER ( the pure-render
  discipline : the overlays are renders of the fresh fields ) -- correct
  and visible , but an idle tick pays the full recompute ( the Wagner-
  Fischer + DFS pass , the fold , the Kahn + waves pair , the SCC canon
  pass ) -- trivial at these sizes , not the incremental face .
- the fixed corpora ( 'lattice' , 'mississippi' , the 8-word pangram bag ,
  the ROT13 sentence ) are constants -- the keyboards edit the graph (
  query , pattern , constraints , key bindings ) , never the text itself .
- the 24x80 frames are monochrome ASCII ( the CSI-clean rule ) -- no
  colors , no double-width glyphs ; the seats cap ( 12 query letters ,
  8 pattern letters ) and silent caps are pinned in the facts .
- gramfold 's '[' / ']' are refused while the pattern owns the window ;
  wordloom 's blocked desk says nothing ( the honest -1 tail ) ;
  cipherloom 's 'I' oracle key is a demo crutch ( the bench solves itself
  if you type it 22 times ) and its collisions are counted , not refused .
- the tui_host pump/sink use fixed microsecond sleeps ( the host 's own
  design , untouched here ) ; `run_piped` needs a fresh host per ride ( the
  stop flags stay set after a shutdown ) -- pinned in the facts .
