# agent_a -- the four LIVE-ARCADE TUI projects (lavachase / gravmire / wyrmrace / tidelink)

driver: `agent_a_all.hpp` -> `run_agent_a()` ( each project 's `run_<name>()()`
= its facts | its self-fuzz , all inline , the aggregate ORs the four ).
compile any single header ALONE in a /tmp TU with the absolute include , no
`-I` flags . state: all four green -- **173 pinned facts , 0 failed** ;
self-fuzz at the aggregate 's 300 iters : **61,342 checks , 0 fails** ( at the
full 1,000 iters : **202,618 checks , 0 fails** ) . the three predecessor
projects ( lavachase , gravmire , wyrmrace ) were re-verified this session
end-to-end ( compile + run + 24x80 frame audit under gcc AND clang-19 ) ;
tidelink is the new work .

| project   | family header                    | facts | fuzz @ 300 | fuzz @ 1000 |
|-----------|----------------------------------|-------|------------|-------------|
| lavachase | `graph/search_breadth_first.hpp` | 38/0  | 8,358/0    | 28,051/0    |
| gravmire  | `graph/dijkstra_shortest_path.hpp` | 46/0 | 23,794/0   | 78,551/0    |
| wyrmrace  | `graph/dijkstra_A_start.hpp`     | 49/0  | 1,062/0    | 3,506/0     |
| tidelink  | `graph/dsu.hpp`                  | 40/0  | 28,128/0   | 92,510/0    |

---

## 1. usage_lavachase.hpp -- the burrow pursuit ( BFS )

WHAT IT DOES: the mole is steered by wasd through a volcanic burrow . EVERY
player move re-runs the lib BFS twice -- seeded at the mole ( the ember hound
re-routes on the fresh level field : the chase IS a live breadth-first search )
and at the vent ( the lava clock is the BFS level field ; a cell burns when its
level falls under the turn counter ) . light all 3 lanterns and reach E ; `x`
digs a tunnel so both fields re-route .

KEY MAP: `wasd`=run the mole , `h`=route overlay ( the hound 's fresh BFS line
) , `v`=wave overlay ( vent BFS levels as digits ) , `t`=trail overlay ,
`x`=dig the facing wall , `r`=reset , `q`=quit .

INTERACTIVE STORY: `w` climbs -- the mole glyph moves and the hound immediately
re-routes ( its reply step is the argmin over the fresh field ) ; `x` after a
move CRUNCHes the faced rock into floor , the whole board re-flows ( the dig is
refused with "no rock there to bite" on open floor ) ; `h`/`v`/`t` flip the
overlays ( route dots , wave digits , trail crumbs ) ; a blocked key is a free
stall ; the lava field creeps one level per 3 turns and the `*` burn glyphs
eat the board ; 3 lanterns + E flashes the ALL LANTERNS LIT banner .

FACTS/FUZZ: 38 facts , 0 failed ( the vent levels 1..18 , the parent tree ,
the 33-key win script , the dig arcs +2 , the overlays , 3 distinct-script
pins , the piped goodbye ) . self-fuzz : arm A the lib BFS vs a queue oracle
on random mazes , arm B random key scripts vs the independent model ; 8,358
checks @300 iters / 28,051 @1,000 , 0 fails .

---

## 2. usage_gravmire.hpp -- the weighted pursuit ( dijkstra )

WHAT IT DOES: the lamp wisp slogs by wasd through a sinking bog . EVERY move
re-runs the lib dijkstra once -- seeded at the wisp over the terrain-weighted
CSR ( arc weight = max of the two cells ' heights : moss 1 , peat 2 , bog 3 ) --
and the bog wraith glides one arc downhill on that fresh cost field . the wisp
winds the clock by the ENTERED cell 's height , so the moss detour often beats
the bog short-cut -- that is the whole game . `x` dries the facing tile one
grade so the cost field re-routes without touching the topology .

KEY MAP: `wasd`=run the wisp , `p`=route overlay ( the wraith 's descent line )
, `c`=cost overlay ( the fresh dijkstra digits ) , `x`=dry the facing tile ,
`r`=reset , `q`=quit .

INTERACTIVE STORY: `s` onto moss is cheap ( clock +1 ) , onto bog expensive --
the HUD clock and the wraith 's gap line tell you the price of the last step ;
`x` bakes peat into moss ( " 's','x' bakes the facing peat into moss" ) so the
wraith 's whole field visibly re-ranks ; `p`/`c` expose the recomputed field (
the descent line and the cost digits ) ; blocked keys are free stalls ; the
escape banner fires when the wisp reaches E .

FACTS/FUZZ: 46 facts , 0 failed . self-fuzz : the lib dijkstra vs an
independent model , 23,794 checks @300 iters / 78,551 @1,000 , 0 fails .

---

## 3. usage_wyrmrace.hpp -- the moving-goal hunt ( A* )

WHAT IT DOES: the lamplighter is steered by wasd through a cold crypt . three
braziers stand unlit ; the emberwyrm hunts the NEAREST unlit brazier -- EVERY
player move re-runs the lib A* kernel ( `calculate_A_start_path` ) once per
unlit brazier ( the wyrm 's target is the argmin over the fresh path sizes )
and the wyrm walks ONE hop along its chosen route : the hunt IS a live A* with
a MOVING goal . `x` raises a fuse-stone wall mid-hunt ( refused when it would
strand the hunt ) , `z` reclaims it .

KEY MAP: `wasd`=run the lamplighter , `x`=raise a stone , `z`=reclaim a stone
, `h`=the wyrm 's A* line , `v`=the manhattan heat digits , `t`=trail crumbs ,
`r`=reset , `q`=quit .

INTERACTIVE STORY: every step the wyrm re-picks its brazier ( the argmin over
three fresh A* runs ) and slides one hop -- cutting it off changes the hunt 's
target under your eyes ; `x` walls a tile and every field re-routes ( a raise
that strands all braziers is refused ) ; lighting a brazier retargets the wyrm
to the next one ; `h`/`v`/`t` render the A* line , the heat digits and the
trail .

FACTS/FUZZ: 49 facts , 0 failed . self-fuzz : the lib A* vs an independent
oracle , 1,062 checks @300 iters / 3,506 @1,000 , 0 fails .

---

## 4. usage_tidelink.hpp -- the drowning archipelago ( DSU ) -- NEW

WHAT IT DOES: the spanwright is steered by wasd across a 12x9 archipelago of
53 isles . the game IS the partition : EVERY action re-runs the lib DSU from
scratch over the live span set ( a fresh ranked `disjoint_set_union_t` over a
2n `std::span` store , every span one `find_and_unite_root` ) and the board 's
letters ARE the recomputed roots ( canonical row-major first-seen spelling ) --
knit two isles and a whole region flips its letter under your eyes . the tide
is the clock : every span toggle winds it ( `turn/10` plus forced surges ) and
the low isles drown , tearing their spans out of the partition -- components
SPLIT live ( removal is free in a from-scratch recompute , the thing an
incremental DSU can not answer ) . win : the home beacon H and the vault V end
in one component before the flood takes them ( the fastest channel route is
13 fresh spans + the prebuilt vault approach ; the north rim route is 18 spans
but locks the second gold on the way ) .

KEY MAP: `wasd`=step the spanwright ( free -- the cursor cell renders
lowercase ) , `hjkl`=turn the facing IN PLACE ( h west , j south , k north ,
l east -- bridging behind you is the whole point ) , `x`=toggle the span to
the faced isle ( build : "a fresh span knits two isles" ; remove : "a span
falls into the sea" -- BOTH wind the tide clock ) , `t`=force a surge ( the
tide line advances , low isles drown as `~` ) , `o`=elevation overlay ( the
depth digits , the cursor becomes `*` ) , `r`=reset , `q`=quit .

INTERACTIVE STORY: `d` steps east and the digest 's `w` field moves ; `x` with
no facing flashes "face a gap first ( hjkl or wasd )" ; after `d` , `x` builds
the (1,2)-(1,3) span -- the `=` glyph appears in the gap and BOTH cells '
letters merge ( the visible live recompute ) ; `j` then `x` bridges south ( a
`|` appears on the slab row under the gap ) ; `dxx` builds then removes -- the
board returns to 50 components but the digest still shows `t2` ( a removal
costs a turn : the tension ) ; `t` surges -- 16 elevation-1 isles drown to `~`
in one step , the south pocket vanishes ; `ttt` drowns the home beacon itself
and every span falls ( `b0 n5 cF` , the THE TIDE TAKES IT banner ) ; the
31-key channel script ends `[D] w5,10 fs b16 g0 n21 t13 e1 s0 o0 u1 cW` with
the THE SPAN HOLDS banner .

FACTS/FUZZ: 40 facts , 0 failed ( the DSU contracts -- init/find/unite/
compression/rankless on scratch stores -- the opening board , the build /
remove / facing / blocked-step digests , the span-square cycle ( the redundant
arc answers false ) and the live two-arc split , the gold lock , the three
surge pins , the win script + banner + the independent model replay , the
overlays , determinism , the 24x80 audit , the piped goodbye ) . self-fuzz :
arm A the lib DSU vs a naive parent oracle AND a stack flood-fill oracle on
random span sets ( ranked + rankless twins ) , arm B random key scripts
through the real app vs the independent flood-fill model ( digest
byte-for-byte ) -- 28,128 checks @300 iters / 92,510 @1,000 , 0 fails .

DIGEST FIELD MAP: `[D] w<r>,<c> f<face> b<spans> g<gold> n<comps> t<turn>
e<tide> s<surges> o<overlay> u<united> c<outcome>` -- the facing
canonicalizes hjkl to the wasd letter .

WEAKNESSES ( tidelink ) : the letter ring wraps at 26 ( early boards with ~50
components repeat letters across distinct components -- the HUD comps count
and the digest stay unambiguous ) ; a removal winds the tide exactly like a
build ( deliberate -- it prices indecision -- but debatable ) ; `t` is a demo
key with no strategic use ; every frame ( even idle ticks ) rebuilds the
partition from scratch -- the price of the pure-render discipline , trivial
at 12x9 but not the incremental face ; hjkl and wasd both write the same
canonical facing into the digest .

---

## the verification block ( every gate below was actually run this session )

drivers live in /tmp/agent_a/ , each a plain `#include "<absolute path>.hpp"`
TU + a main , compiled with NO `-I` flags .

```bash
# gate 1 -- tidelink alone : facts + self-fuzz + the scripted 24x80 audit
g++ -std=c++2a -O3 -g -march=native -Wall -Wextra -Walloca -Wcast-align \
    -Wcast-qual -Wctor-dtor-privacy -Wdeprecated-copy-dtor -Wdouble-promotion \
    -Wformat-signedness -Wformat=2 -Wmismatched-tags -Wmultichar \
    -Wnon-virtual-dtor -Woverloaded-virtual -Wpointer-arith \
    -Wrange-loop-construct -Wshadow -Wuninitialized -Wvla -Wwrite-strings \
    -Wsign-conversion -Wdelete-non-virtual-dtor -o tu_tidelink tu_tidelink.cpp
./tu_tidelink ; echo EXIT=$?          # EXIT=0
#   tidelink: 40 facts, 0 failed
#   tidelink self-fuzz: 92510 checks, 0 fails        ( 1,000 iters , seed 0x1234 )
#   tidelink audit: 34 frames x 24 lines x 80 cols ... ok
#   tidelink driver rc=0

# gate 2 -- the aggregate : all four projects
g++ <the same 20 flags> -o tu_all tu_all.cpp ; ./tu_all ; echo EXIT=$?
#   lavachase: 38 facts, 0 failed          gravmire: 46 facts, 0 failed
#   wyrmrace: 49 facts, 0 failed           tidelink: 40 facts, 0 failed
#   lavachase self-fuzz: 8358 checks, 0 fails    gravmire self-fuzz: 23794 checks, 0 fails
#   wyrmrace self-fuzz: 1062 checks, 0 fails      tidelink self-fuzz: 28128 checks, 0 fails
#   agent_a: lavachase ( bfs ) ... ok
#   agent_a: gravmire ( dijkstra ) ... ok
#   agent_a: wyrmrace ( A* ) ... ok
#   agent_a: tidelink ( dsu ) ... ok
#   agent_a: 4 projects ( lavachase , gravmire , wyrmrace , tidelink ) , all green
#   EXIT=0

# gate 3 -- the two-TU ODR probe ( g++ AND clang-19 )
g++ <flags> -c tu_odr1.cpp -o tu_odr1.o   # TU1 : the four headers + the aggregate
g++ <flags> -c tu_odr2.cpp -o tu_odr2.o   # TU2 : the aggregate only
g++ tu_odr1.o tu_odr2.o -o odr_probe && ./odr_probe ; echo EXIT=$?
#   link clean ( no duplicate-symbol , no ODR noise ) , runs green , EXIT=0
#   agent_a: 4 projects ( lavachase , gravmire , wyrmrace , tidelink ) , all green
```

clang-19 gate ( `/tmp/clang19/root/usr/lib/llvm-19/bin/clang++` , the same 20
flags PLUS `-fconstexpr-steps=55555555 -ferror-limit=30` ) : tidelink alone ,
the aggregate and both ODR TUs all compile with a ZERO-byte stderr , link
clean and run green ( tidelink 40/0 + 92,510/0 under clang too ) .

warning-clean verdict : **zero warnings from any agent_a file under g++-14 AND
clang-19** . the only diagnostics in every build are the lib 's own
pre-existing pair ( below ) -- never fixed , recorded verbatim .

---

## lib warnings ( verbatim , never fixed )

the byte_str format machinery 's pre-existing gcc pair ( g++ only ; clang-19
emits nothing at all ) , one instantiation per inlined format site ( 5 in the
tidelink-alone build , 2 in the aggregate build ) :

```
/home/z/my-project/String/mjz_lib/memories.hpp:339:49: warning: 'void* memcpy(void*, const void*, size_t)' forming offset 16 is out of the bounds [0, 16] of object 'buf' with type 'std::array<char, 16>' [-Warray-bounds=]
  339 |       return reinterpret_cast<T *>(::std::memcpy(
      |                                    ~~~~~~~~~~~~~^
```

and the companion note ( the huge-header column-tracking cutoff ) :

```
/home/z/my-project/String/mjz_lib/byte_str/formatting/opt_formatters.hpp:101: note: '-Wmisleading-indentation' is disabled from this point onwards, since column-tracking was disabled due to the size of the code/headers
  101 |       if (!arg)
```

---

## shared weaknesses / honest margins

- the three chase projects and tidelink all re-run their kernel inside the
  RENDER ( the pure-render discipline : the overlays are renders of the fresh
  fields ) -- correct and visible , but an idle tick pays the full recompute .
- the 24x80 frames are monochrome ASCII ( the CSI-clean rule ) -- no colors ,
  no double-width glyphs .
- the tide / lava / wraith clocks are coarse integer steps -- deliberate
  arcade legibility , not simulation .
- the tui_host pump/sink use fixed microsecond sleeps ( the host 's own
  design , untouched here ) ; `run_piped` needs a fresh host per ride ( the
  stop flags stay set after a shutdown ) -- pinned in the facts .
