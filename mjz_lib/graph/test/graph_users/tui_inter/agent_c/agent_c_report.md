# agent_c -- the four TURN-BASED TUI projects (ringwar / bridgesiege / tollroad / matchlock)

driver: `agent_c_all.hpp` -> `run_agent_c()` ( each project 's `run_<name>()`
= its facts | its self-fuzz , all inline , the aggregate ORs the four and
prints one line per project + one summary ). compile any single header ALONE
in a /tmp TU with the absolute include , no `-I` flags . state: all four
green -- **135 pinned facts , 0 failed** ; self-fuzz at the aggregate 's 300
iters : **29,995 checks , 0 fails** ( at the full 1,000 iters : **100,080
checks , 0 fails** ). the three predecessor projects ( ringwar , bridgesiege ,
tollroad ) were re-verified this session end-to-end under g++ ( the
aggregate run : compile + all facts + their per-project 24x80 audit pins +
the two-TU ODR probe ) and compile-audited under clang-19 ( both ODR TUs
at the full 20-flag set -- plus the matchlock run green under it ) ;
matchlock is the new work -- the matching family , distinct from the
siblings ' scc / biconnect / mst .

| project     | family header                | facts | fuzz @ 300 | fuzz @ 1000 |
|-------------|------------------------------|-------|------------|-------------|
| ringwar     | `graph/scc_components.hpp`   | 31/0  | 15,174/0   | 50,666/0    |
| bridgesiege | `graph/opt/biconnect.hpp`    | 32/0  | 4,980/0    | 16,768/0    |
| tollroad    | `graph/opt/mst.hpp`          | 31/0  | 1,500/0    | 5,000/0     |
| matchlock   | `graph/opt/matching.hpp`     | 41/0  | 8,341/0    | 27,646/0    |

the theme discipline : every project is TURN-BASED , the board IS a graph ,
and EVERY move re-runs the family kernel from scratch over the live board --
the app state rides the `tui_app_t::step` closure 's captures ( cause : the
keys ; effect : the frame ) , no function pointers , `q` quits , idle ticks
still render .

---

## 1. usage_ringwar.hpp -- the territory duel ( scc_components )

WHAT IT DOES: a 6x9 field of 54 nodes ; amber ( keep A at (1,1) ) and cobalt
( keep B at (4,7) ) alternate turns , every turn crowns ONE directed arrow
( bit-packed pair arrays `he`/`vs` ) or shatters one ( `x` ) -- and the board
IS the digraph : EVERY action re-runs the lib Tarjan
`calculate_strongly_connected_components_with_index` over the live arc set ,
and a cell is a player 's land exactly when it sits in the same strongly
connected component as that player 's keep -- closing a directed ring
re-labels a whole territory in one settle . first side to 12 land cells ( or
the larger land at round 40 ) takes the field .

KEY MAP: `hjkl`=ride the bow cursor , `wasd`=crown a directed arrow at the
cursor , `x`=shatter the faced arrow , `o`=scc overlay ( the partition as
digits ) , `r`=reset , `q`=quit .

INTERACTIVE STORY: `d` crowns an eastward `>` glyph and the turn flips ;
`dla` closes a 2-cycle and the keep pair merges to `oo` land ( 53 sccs ,
2 amber land ) ; `x` shatters the pair back apart ; `o` digits the whole
partition ; the 24-key ring script `dldldlsjsjsjahahahwkwkwk` walks the
cursor around the keep and closes the 12-arrow ring -- `AMBER TAKES THE
FIELD` with `[D] turn A curs 2,1 fw a12 n43 la12 lb1 t12 o0 cA` .

FACTS/FUZZ: 31 facts , 0 failed ( the pinned 6-node Tarjan digraph , the
opening / move / crown / shatter digests , the live 2-cycle recompute , the
ring-script win + banner + the independent model replay , the overlays ,
determinism , the 24x80 audit , the piped goodbye ) . self-fuzz : arm A the
lib SCC vs a mutual-reachability BFS oracle on random digraphs , arm B
random key scripts vs the independent model -- 15,174 checks @300 / 50,666
@1,000 , 0 fails .

DIGEST: `[D] turn <mover> curs <r>,<c> f<face> a<arcs> n<comps> la<landA>
lb<landB> t<turn> o<overlay> c<outcome>` .

WEAKNESSES: the overlay digits wrap at 10 ( `comp % 10` ) and the free-ring
letters wrap at 23 ; the mover letter flips even after the outcome is
called ( cosmetic -- the facts pin it ) ; every frame ( idle too ) re-runs
Tarjan -- the pure-render price .

---

## 2. usage_bridgesiege.hpp -- the bridge siege ( biconnect )

WHAT IT DOES: the hold is a 6x8 moor of 48 nodes and the board IS the
undirected graph . every turn raises ( `wasd` ) or saps ( `x` ) ONE bridge
and the whole board re-runs the lib low-link biconnectivity
( `calculate_biconnectivity` over the symmetric rows ) -- the bridges , the
articulation points and the bcc count on the HUD are the fresh
computation , the `o` overlay stars ARE the fresh articulation set . every
third round the rams burn the first standing bridge in row-major order , so
the hold only survives inside cycles ( a closed ring owns no bridge and the
rams find no timber ) . win : all three villages sit 2-edge-connected to the
keep ( no lib bridge is critical ) ; lose : round forty audits you first .

KEY MAP: `hjkl`=walk , `wasd`=raise a bridge at the walked cell , `x`=sap ,
`o`=articulation overlay , `r`=reset , `q`=quit .

INTERACTIVE STORY: a raise draws `=` / `|` in the gap and the HUD bridge /
artic / bcc counts move at once ; `s` then `w` closes a cell pair and the
fresh articulation set stars a new cell ; every third round a standing
bridge burns ( the digest `b` drops ) -- ring-closing is the only safe
storage ; the 8-key ring script owns no bridge and the ram banner fires ;
the win script pins `cW` with the 2-edge-connected banner .

FACTS/FUZZ: 32 facts , 0 failed . self-fuzz : the lib biconnectivity vs an
independent bridge/articulation oracle + random key scripts vs the model --
4,980 checks @300 / 16,768 @1,000 , 0 fails .

DIGEST: `[D] round <turn> curs <r>,<c> f<face> b<bridges> a<artic> k<bccs>
c<comps> s<safe villages> o<overlay> c<outcome>` .

WEAKNESSES: the rams burn strictly row-major ( deterministic but mechanical
-- a smarter siege would pick a critical bridge ) ; the villages ' safety is
only checked at the settle , so a burn that dooms a village shows up one
frame late ; every frame re-runs the full low-link sweep ( pure-render
price ) .

---

## 3. usage_tollroad.hpp -- the guild toll audit ( mst )

WHAT IT DOES: the guild board is a 4x5 ledger of 20 towns and every turn
lays ( `wasd` ) or tears ( `x` ) ONE priced road -- then ALL THREE lib
engines re-price the minimum spanning forest from scratch ( kruskal + prim
+ boruvka over the symmetric rows , the three totals on the HUD must agree
) . every fifth round the tariff storm raises the toll on every road
crossing the col-3 line , and the re-pricing rides immediately . win : all
twenty towns connected with the msf at or under 90 ; lose : round forty
audits you first .

KEY MAP: `hjkl`=ride , `wasd`=pave a priced road , `x`=tear , `o`=weights
overlay ( the tariff digits ) , `m`=msf-trace overlay ( the chosen roads )
, `r`=reset , `q`=quit .

INTERACTIVE STORY: a pave draws `=` / `|` and all three engine totals move
together ( the k/p/b triple agreement is the visible contract ) ; the
tariff storm bumps the col-3 digits and the totals climb under your eyes ;
`o`/`m` render the weights / the chosen msf roads ; the scripted win pins
the `W` ledger outcome with the totals agreeing at or under 90 .

FACTS/FUZZ: 31 facts , 0 failed . self-fuzz : the three lib engines vs
independent oracles + random key scripts vs the model -- 1,500 checks @300 /
5,000 @1,000 , 0 fails ( 5 checks per round -- the smallest of the four ,
still over the 1,000-check bar at both iters ) .

DIGEST: `[D] round <turn> curs <r>,<c> f<face> r<roads> n<comps>
k<kruskal> p<prim> b<boruvka> x<tax> o<overlay> c<outcome>` .

WEAKNESSES: the vertical weight face `tr_w_s` ignores its `tax` parameter
( vertical roads never feel the tariff storm -- gcc AND clang both flag the
unused parameter verbatim below ; the file is the predecessor 's and does
not fail , so it stays untouched per the resume mandate ) ; three full
engines run per frame ( the triple-agreement price ) ; the storm is fixed
to col-3 rather than a moving front .

---

## 4. usage_matchlock.hpp -- the pairing duel ( matching ) -- NEW

WHAT IT DOES: the dancefloor is a 6x7 bipartite board -- six houses ( the
left posts , the rows ) against seven guilds ( the right posts , the
columns ) -- and the board IS the bipartite graph : every cell is one
potential staple-thread . amber and cobalt alternate turns , every turn
staples ONE thread ( `m` ) or cuts one ( `x` , a cut spends a round too ) ,
and EVERY action re-runs the lib Kuhn maximum bipartite matching from
scratch ( `calculate_maximum_bipartite_matching_kuhn` over the live
ascending-slot thread rows ) -- a pair BELONGS to the house whose thread the
recompute picks , so a late staple can RIP the whole pairing apart and
re-form it in one settle ( the augmenting path re-route ) . konig 's
minimum vertex cover re-reads the same matching for the third overlay .
first side to own FOUR of the live matched pairs ( or the larger share at
round forty ) locks the match .

KEY MAP: `hjkl`=ride the cursor ( free ) , `m`=staple the mover 's thread
at the cursor ( refused on an occupied pair ) , `x`=cut the thread at the
cursor ( refused on empty ) , `o`=cycle the overlays ( 0 plain floor , 1
the matching trace -- matched pairs ride `<>` , 2 the konig cover -- the
cover posts star ) , `r`=reset , `q`=quit .

INTERACTIVE STORY: `m` staples an amber `o` at (0,0) and the HUD pair /
match / konig counts move together ; `lm` staples cobalt at (0,1) ; the
third amber staple `hjm` at (1,0) RIPs the pairing -- kuhn re-routes L0 to
R1 and hands COBALT a pair ( `[D] turn B curs 1,0 tA2 tB1 m2 sa1 sb1 k2
r3 o0 cp` , pinned ) , the visible live recompute ; `x` cuts the cobalt
thread and the pairing shrinks back ; `o` `oo` `ooo` cycle the three
overlays ( the `<>` trace , the konig stars , back to plain ) ; the 51-key
lock script `mjjjjllllmkkkkhhhhljmjjjllllmkkkhhhhljmjjllllmkhhhm` walks
amber up the diagonal and cobalt across row 4 -- the 7th round closes
`[D] turn B curs 3,3 tA4 tB3 m5 sa4 sb1 k5 r7 o0 cA` with the `AMBER LOCKS
THE MATCH` banner .

FACTS/FUZZ: 41 facts , 0 failed ( the pinned 3x2 Kuhn pairing + the HK
size twin + the konig cover pins + validity ; the blossoms on the pinned
C5 / triangle / C4 ; the dilworth path covers on the chain / bare / diamond
dags ; the opening / move / staple / cut digests ; the refusals ; the
rip-and-reroute ; the 51-key lock script + banner + the independent model
replay ; the overlay cycle ; determinism ; the 10-frame 24x80 audit ; the
piped goodbye ) . self-fuzz , 4 arms : ( A ) the lib Kuhn vs the recursive
first-fit oracle -- sizes AND the full `right_of_left` assignment equality ,
the HK twin 's size , the konig cover duality + edge validity + identity
with the hand-rolled Z-sweep , every matched pair a real edge ; ( B ) the
lib blossoms `calculate_maximum_matching` vs a bitmask brute force + the
symmetric-mate contract ; ( C ) the lib `calculate_minimum_path_cover_dag`
vs the dilworth oracle ( n - split-matching ) + every node walks exactly
once ; ( D ) random key scripts through the real app vs the independent
model ( digest byte-for-byte + frame audit ) -- 8,341 checks @300 /
27,646 @1,000 , 0 fails .

DIGEST FIELD MAP: `[D] turn <mover> curs <r>,<c> tA<amber threads>
tB<cobalt threads> m<matching size> sa<amber pairs> sb<cobalt pairs>
k<konig cover size> r<round> o<overlay 0|1|2> c<outcome p|A|B|D>` .

WEAKNESSES ( matchlock ) : the scoring rides Kuhn 's specific maximum
matching -- a different max matching could trade pair owners , so the
winner is engine-tie-breaking-dependent by design ( the fuzz pins the
full assignment equality against the oracle , so the tie-break is at
least a pinned contract ) ; the konig overlay depends on the same
matching ( identity also pinned ) ; a cut spends a full round even when
it cannot change anything ( deliberate pricing of indecision , debatable
) ; the win threshold 4-of-6 means one lucky rip can shut the opponent
out in 7 rounds ( the scripted win proves it ) ; `k` duplicates the
matching size on empty boards ( k == m always -- the duality , but the
digest reads redundant ) ; every frame re-runs Kuhn + konig from
scratch -- the pure-render price , trivial at 6x7 ; arm B 's brute force
is exponential ( n <= 9 keeps it honest but it is not a scalable oracle ) .

---

## the verification block ( every gate below was actually run this session )

drivers live in /tmp/agentc/ , each a plain `#include "<absolute path>.hpp"`
TU + a main , compiled with NO `-I` flags .

```bash
# gate 1 -- matchlock alone ( ONE bash call ): facts + self-fuzz + the
# scripted 24x80 audit , 5 scripts ("" / the 51-key lock / the rip / oo /
# a 16-key walk) , settle 4
g++ -std=c++2a -O2 mk_audit.cpp -o mk_audit && ./mk_audit ; echo EXIT=$?
#   matchlock: 41 facts, 0 failed
#   matchlock self-fuzz: 27646 checks, 0 fails     ( 1,000 iters )
#   matchlock audit: 5 scripts audited clean (24x80, prefix, CSI-clean),
#                    10 pairwise-distinct last frames
#   EXIT=0

# gate 2 -- the aggregate : all four projects
g++ -std=c++2a -O2 agg.cpp -o agg && ./agg ; echo EXIT=$?
#   ringwar: 31 facts, 0 failed        bridgesiege: 32 facts, 0 failed
#   tollroad: 31 facts, 0 failed       matchlock: 41 facts, 0 failed
#   ringwar self-fuzz: 15174 checks, 0 fails
#   bridgesiege self-fuzz: 4980 checks, 0 fails
#   tollroad self-fuzz: 1500 checks, 0 fails
#   matchlock self-fuzz: 8341 checks, 0 fails
#   agent_c: ringwar ( scc ) ... ok          ( 300-iter seeds 0x72696e6731 )
#   agent_c: bridgesiege ( biconnect ) ... ok ( 0x6272693731 )
#   agent_c: tollroad ( mst ) ... ok           ( 0x746f6c6c31 )
#   agent_c: matchlock ( matching ) ... ok     ( 0x6d6b6c6b31 )
#   agent_c: 4 projects ( ringwar , bridgesiege , tollroad , matchlock ) ,
#   all green
#   EXIT=0

# gate 3 -- the two-TU ODR probe ( g++ , one bash call )
g++ -std=c++2a -O2 -c odr1.cpp -o odr1.o   # TU1 : all four + the aggregate
g++ -std=c++2a -O2 -c odr2.cpp -o odr2.o   # TU2 : the aggregate only
g++ odr1.o odr2.o -o odr_probe && ./odr_probe ; echo EXIT=$?
#   link clean ( zero-byte stderr , no duplicate-symbol noise ) ; the
#   binary runs BOTH TUs ' aggregate calls green ; EXIT=0
#   agent_c: 4 projects ( ringwar , bridgesiege , tollroad , matchlock ) ,
#   all green

# gate 4 -- the full-flag warning audit ( g++ AND clang-19 , TU1 )
g++ -std=c++2a -O3 -g -march=native -Wall -Wextra -Walloca -Wcast-align \
    -Wcast-qual -Wctor-dtor-privacy -Wdeprecated-copy-dtor -Wdouble-promotion \
    -Wformat-signedness -Wformat=2 -Wmismatched-tags -Wmultichar \
    -Wnon-virtual-dtor -Woverloaded-virtual -Wpointer-arith \
    -Wrange-loop-construct -Wshadow -Wuninitialized -Wvla -Wwrite-strings \
    -Wsign-conversion -Wdelete-non-virtual-dtor -c odr1.cpp -o odr1_full.o
#   EXIT=0 ; stderr = 2 warnings : the lib memories.hpp -Warray-bounds one
#   ( verbatim below , with its notes ) + the predecessor 's tollroad
#   unused parameter
/tmp/clang19/root/usr/lib/llvm-19/bin/clang++ <the same 20 flags> \
    -fconstexpr-steps=55555555 -ferror-limit=30 -c odr1.cpp
#   EXIT=0 ; stderr = 1 warning : the predecessor 's tollroad unused
#   parameter only

# gate 5 -- the 1,000-iter fuzz sweep ( one off run , all four )
g++ -std=c++2a -O2 fuzz1000.cpp -o fuzz1000 && ./fuzz1000 ; echo EXIT=$?
#   ringwar self-fuzz: 50666 checks, 0 fails
#   bridgesiege self-fuzz: 16768 checks, 0 fails
#   tollroad self-fuzz: 5000 checks, 0 fails
#   matchlock self-fuzz: 27646 checks, 0 fails
#   EXIT=0
```

clang-19 gate ( `/tmp/clang19/root/usr/lib/llvm-19/bin/clang++` , the same
20 flags PLUS `-fconstexpr-steps=55555555 -ferror-limit=30` ) : the
matchlock-alone TU compiles with a ZERO-byte stderr ( exit 0 -- not even
the lib warnings fire under clang ) and the matchlock gate-1 RUNS green
under the clang binary too ( 41/0 facts , 27,646/0 fuzz at 1,000 iters ,
the 5-script 24x80 audit clean ) ; both ODR TUs compile with exit 0 (
stderr = the one predecessor tollroad warning each , nothing from any
other file ) .

warning-clean verdict : **zero warnings from any of MY files (
usage_matchlock.hpp , agent_c_all.hpp ) under g++ AND clang-19 with the
full 20-flag set** -- and zero from the untouched ringwar and
bridgesiege as well . the ONLY agent_c warnings in either compiler point
at the third untouched sibling , the predecessor 's
`usage_tollroad.hpp:81` unused
parameter `tax` ( gcc AND clang flag it ; the file is complete and green ,
and the resume mandate says fix the older files ONLY if they fail -- it
does not fail , so it stays byte-untouched and the warning is recorded
here verbatim ) . the lib 's own pre-existing warnings are below , never
fixed , recorded verbatim .

---

## lib warnings ( verbatim , never fixed )

the byte_str format machinery 's pre-existing gcc warning ( g++ only under
the full flag set ; clang-19 emits nothing at all ) , via the
`hex_from_uint` / `from_integral_fill` chains -- 3 sightings in the
matchlock-alone build , 1 in the four-project TU1 build ( the shared
format sites dedupe the instantiations ) :

```
/home/z/my-project/String/mjz_lib/memories.hpp:339:49: warning: 'void* memcpy(void*, const void*, size_t)' forming offset 16 is out of the bounds [0, 16] of object 'buf' with type 'std::array<char, 16>' [-Warray-bounds=]
  339 |       return reinterpret_cast<T *>(::std::memcpy(
       |                                    ~~~~~~~~~~~~~^
```

with the companion notes ( gcc ) :

```
/home/z/my-project/String/mjz_lib/byte_str/traits.hpp:1034:39: note: 'buf' declared here
  1034 |       std::array<char, sizeof(T) * 2> buf{};
```

```
/home/z/my-project/String/mjz_lib/byte_str/formatting/opt_formatters.hpp:101: note: '-Wmisleading-indentation' is disabled from this point onwards, since column-tracking was disabled due to the size of the code/headers
  101 |       if (!arg)
```

and the predecessor-file warnings ( usage_tollroad.hpp , untouched , both
compilers ) :

```
g++:    /home/z/my-project/String/mjz_lib/graph/test/graph_users/tui_inter/agent_c/usage_tollroad.hpp:81: warning: unused parameter 'tax' [-Wunused-parameter]
   81 | inline uintlen_t tr_w_s(uintlen_t r, uintlen_t c, uintlen_t tax) noexcept {
clang:  /home/z/my-project/String/mjz_lib/graph/test/graph_users/tui_inter/agent_c/usage_tollroad.hpp:81:61: warning: unused parameter 'tax' [-Wunused-parameter]
```

---

## shared weaknesses / honest margins

- all four projects re-run their family kernel inside the RENDER ( the
  pure-render discipline : the overlays are renders of the fresh
  recomputation ) -- correct and visible , but an idle tick pays the full
  recompute ( trivial at these board sizes , the discipline 's price ) .
- the 24x80 frames are monochrome ASCII ( the CSI-clean rule ) -- no
  colors , no double-width glyphs ; the pulse char in the title is the
  only idle animation .
- every project gates input once the outcome is called ( only `o` / `r`
  answer ) -- a pinned uniform behavior , but it means no post-game
  exploration without a reset .
- the round caps are all 40 and the win thresholds are tuned for scripted
  demo wins ( 12 land cells / 3 safe villages / msf 90 / 4 pairs ) -- arcade
  legibility , not balance .
- the tui_host pump/sink use fixed microsecond sleeps ( the host 's own
  design , untouched ) ; `run_piped` needs a fresh host per ride -- pinned
  in every project 's facts .
