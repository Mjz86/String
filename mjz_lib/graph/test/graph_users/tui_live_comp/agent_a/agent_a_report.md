# agent_a -- THE CLOCKWORK ORRERY (round TWO: the interactivity re-run)

fleet: **agent_a -- THE CLOCKWORK ORRERY**, four live TUI consoles over the
graph lib, one per family. driver: `agent_a_all.hpp` -> `run_agent_a_all()`
(each game's `run_<name>()` = its facts | its self-fuzz differential), plus
`make_agent_a_apps()` -- the four app factories in judge order. the playable
front door `main.cpp`: no args runs the four suites; `--game=<name> --live`
is the tty face (20 fps); `--game=<name> --interact=<keys>` (alias
`--intract`) is the piped end-to-end face (both queues, settle 30, the
capture prints); `--game=<name> --script=<keys>` prints the frames; an
unknown `--game` prints the four names and exits 1.

state: **all four green -- 109 pinned facts, 0 failed; self-fuzz 24,200
checks, 0 fails** (every game also carries the 12-frame 24x80 CSI-clean
audit + the piped goodbye pin). round one's fleet "took NO INPUT" was a DNF
by report; this round every console answers every byte -- the io chunk in
mutates the closure state, the state effects the 24x80 frame out.

| game          | family header                    | facts | self-fuzz checks |
|---------------|----------------------------------|-------|------------------|
| planetlattice | `graph/ssa_linear_analysis.hpp` (the round's bonus seat) | 31/0 | 11,300/0 |
| fuseewind     | `graph/dijkstra.hpp`            | 25/0  | 5,300/0          |
| tidebell      | `graph/dsu.hpp`                  | 22/0  | 3,800/0          |
| syzygy        | `graph/scc_components.hpp`      | 31/0  | 3,800/0          |

---

## 1. usage_planetlattice.hpp -- the gear-class lattice console (the linear sweep)

WHAT IT IS: the orrery's drive train is one SSA def graph riding
`ssa_linear_analysis.hpp` (the round's BONUS seat). the barrel is the impure
world input, every other gear is one def whose args are the gears that drive
it, and every step re-runs `def_linear_analysis_result_t::make` (the sweep)
over the live train. win: keep the criterion `sweep == make_oracle` PASS
while you re-dye gears and cut clutches; the sky band redraws the planets at
their class speeds (CPY 5, SUM 4, MUL 3, LIN 2, SEL 2, POLY 1, SAGE 1,
constlike 0).

### THE KEYS TABLE

| key      | the answer                                                        |
|----------|-------------------------------------------------------------------|
| `h` / `j`| cursor to gear d-1 (walks the train)                              |
| `l` / `k`| cursor to gear d+1                                                |
| `1`      | re-dye the cursor gear CPY (the transparent link)                  |
| `2`      | re-dye it SUM (additive)                                          |
| `3`      | re-dye it MUL (mult-by-consts)                                    |
| `4`      | re-dye it LIN (linear transformation)                              |
| `5`      | re-dye it SEL (select merge)                                      |
| `6`      | re-dye it POLY (mul-by-nonconst)                                  |
| `7`      | re-dye it SAGE (the general-pure crown)                            |
| `8`      | stamp it CONST (a const hand -- it cannot ride)                    |
| `c`      | cut / re-engage the gear's clutch (the args row empties / returns) |
| `w`      | wind the mainspring -- a three-beat tick jump                      |
| `g`      | lift the oracle pane (THE CRITERION `sweep == flash`, live)        |
| `r`      | reset the train to the pinned opening                             |
| `q`      | quit (the goodbye frame, step returns false)                       |
| other    | "the key 'x' is not on the bench" -- no state change               |

CAUSE-AND-EFFECT: the keys mutate the seed table + the arg graph (a cut
clutch empties a row, a re-dye stamps a new op); the re-run lattice join
re-dyes every gear downstream and the sky band redraws the two planets at
their new class speeds -- the frame IS the fresh sweep.

FACTS/FUZZ: 31 facts / 0 failed (the 13-arc train census, the opening dye
ASH SUM MUL SAGE CPY LIN SAGE SAGE SAGE SUM, THE CRITERION oracle identity,
the freewheel freeze under a cut clutch, the 256-mask almanac fold vs the
brute join ladder, the moon-cut locking both planets, the 12-frame audit,
the piped goodbye). self-fuzz 11,300 checks / 0 fails: arm A random trains
(sweep vs oracle + fixpoint + join laws), arm B 400 random key scripts
through the real app vs the independent shadow model.

---

## 2. usage_fuseewind.hpp -- the chain-barrel balance duel (dijkstra)

WHAT IT IS: the mainspring's torque T decays one tooth per beat; the fusee's
six rings re-price the line; the escape wheel's beat stays TRUE only while
the amplitude T*10/L rides the band [7,15]. every step re-runs the lib
dijkstra `calculate_shortest_positive_path_distanced` over the live 8-node
CSR (the chain head's arc, the maintaining power at 12). win: bank 16 true
beats before the amplitude errs thrice in a row.

### THE KEYS TABLE

| key             | the answer                                              |
|-----------------|---------------------------------------------------------|
| `h` / `a` / `j` | slide the chain head to ring k-1 (the heavy end)        |
| `l` / `d` / `k` | slide the chain head to ring k+1 (the fine end)         |
| `w`             | wind -- T back to 20, the train stands 3 beats          |
| `g`             | lift the distance pane (the kernel's own name)          |
| `r`             | reset the duel                                           |
| `q`             | quit (the goodbye frame)                                 |
| other           | not on the duel -- no state change                       |

CAUSE-AND-EFFECT: the keys move the chain head (which ring rides) and the
torque; the fresh dijkstra re-prices the line L, the amplitude T*10/L
answers, the beat column re-draws true/err -- the frame IS the fresh
shortest-path answer.

FACTS/FUZZ: 25 facts / 0 failed (the line table 12 9 8 8 8 8, the path law
at the great ring, the opening amplitude 16 erring, the 19-key win script
banking 16 true beats, the 12-frame audit, the piped goodbye). self-fuzz
5,300 checks / 0 fails: arm A random rings/torques (the lib dijkstra vs a
brute Bellman-style relax), arm B random key scripts vs the independent
model.

---

## 3. usage_tidebell.hpp -- the harbor tide lock (the DSU)

WHAT IT IS: a 8x10 harbor of six coves, each mouthed by a sluice; six bells
(A..F) at their stair heights. the tide climbs one tooth per beat and the
water wets a cell when the tide reaches its height while it is joined to
the sea root -- the join comes from a FRESH lib DSU
(`disjoint_set_union_t` over the live channel graph, rebuilt every step).
the almanac demands the reading order A B C D E F; the water's own order is
A D B E C F -- your gates must re-sequence it. win: all six strikes in
order before the spring tide's 24th tooth; the lock-keeper needs gold (6
shuts) and a dry sluice (height 9 -- reachable only before tide 9).

### THE KEYS TABLE

| key        | the answer                                            |
|------------|-------------------------------------------------------|
| `h` / `a`  | cursor west (column-1)                                 |
| `l` / `d`  | cursor east                                           |
| `k` / `w`  | cursor north                                          |
| `j` / `s`  | cursor south                                          |
| `x`        | SHUT the sluice under the cursor (spends one gold)     |
| `o`        | OPEN the shut sluice under the cursor                 |
| `g`        | lift the DSU pane (joined-to-sea + the live unions)   |
| `r`        | reset the lock to the opening state                    |
| `q`        | quit (the goodbye frame)                               |
| other      | "not on the lock" -- the tide still climbs             |

CAUSE-AND-EFFECT: `x`/`o` toggle a sluice in the gate byte array; the fresh
DSU re-partitions the coves (a shut sluice cuts a cove's union), the wet
cells re-draw, the next strike to land re-sequences the almanac verdict --
the frame IS the fresh union-find partition.

FACTS/FUZZ: 22 facts / 0 failed (the harbor census 6/6/36/20, the open lock
all bells joined, the D-cove cut, the stair table A2 D3 B4 E5 C6 F9, the
24-key win script striking F at the last tooth, the x...o...x reopen
break, the 12-frame audit, the piped goodbye). self-fuzz 3,800 checks / 0
fails: arm A random harbors (the DSU partition vs a brute flood-fill + the
union-count law), arm B random key scripts vs the independent model. (the
recovery fixed the previous incarnation's last-tooth strike order -- the
guard now ends the cycle only when the almanac is already broken or already
satisfied, so the spring tide's final strike CAN land; also the fuzz's
self-pair probe on a dead cell no longer counts as a partition break; and
the piped facts' settle window widened 2 -> 30 beats across all four games --
a settle of 2 could starve the stdin pump under load and flake the goodbye
pin.)

---

## 4. usage_syzygy.hpp -- the eclipse train (the SCC) -- the fourth game, new this round

WHAT IT IS: the dial carries eight wheels on the ecliptic ring joined by TEN
seats (eight rim arcs + the two crossing wires venus<->jove); every seat is a
three-phase mesh: none / cw / ccw. every step re-runs the lib SCC kernel
`calculate_strongly_connected_components_with_index` over the live seat arcs
-- the wheels of one closed circuit turn together (one SCC body), the
scattered singles stand still. THE SYZYGY: fold ONE grand mesh over all
eight wheels before the shadow (20 beats) swallows the dial. two ways to win:
the uniform rim (all clockwise / all counterclockwise) or the split rim --
a non-uniform rim riding the crossing wire home.

### THE KEYS TABLE

| key  | the answer                                                 |
|------|------------------------------------------------------------|
| `h`  | cursor to the neighbor seat (seat-1, wraps the ring)       |
| `l`  | cursor to the neighbor seat (seat+1)                        |
| `j` / `k` | jump ACROSS the dial (seat+5, mod 10)                 |
| `x`  | rotate the seat's mesh: none -> cw -> ccw -> none          |
| `g`  | lift the SCC pane (the kernel's own name + the live comps) |
| `r`  | reset the dial to the pinned opening                       |
| `q`  | quit (the goodbye frame)                                   |
| other| "not on the dial" -- the shadow still crawls                |

CAUSE-AND-EFFECT: `x` rotates one seat's phase; the fresh SCC re-partitions
the eight wheels (who turns `*`, who stands `o`, the component ids on the
dial), the mesh line answers comps/largest, and the verdict fires the moment
the partition folds to ONE body -- the frame IS the fresh strongly-connected
partition.

FACTS/FUZZ: 31 facts / 0 failed (the opening half-train of 6 turning + 2
still, the grand mesh cw AND ccw, THE SHATTER LAW -- one flipped seat
shatters the dial into eight singles, a dropped seat leaves no circuit at
all, THE SPLIT RIM -- the non-uniform rim + the venus->jove wire folding ONE
body over nine arcs, the wires-alone two-wheel body, the kernel classic
triangle + 2-cycle + singletons = 5 comps, the three-key split-rim win
`llx` at beat 3, the eight-key grand win `lllxxlxx` at beat 8, the 20-beat
shadow loss, the frozen dial after the verdict, the 12-frame audit, the
piped goodbye). self-fuzz 3,800 checks / 0 fails: arm A random digraphs
(the SCC partition vs the brute reachability closure, pair by pair, + the
component-count law), arm B random key scripts through the real app vs the
independent model.

---

## the aggregate + the playable door

`agent_a_all.hpp`: `run_agent_a_all()` runs the four suites (facts + fuzz +
frames per game) and ORs the verdicts; `make_agent_a_apps()` returns the
four factories in judge order (planetlattice, fuseewind, tidebell, syzygy)
-- the closure carries the state, THE CAUSE-AND-EFFECT LAW holds in each:
the input bytes mutate the state, the state effects the frame.

`main.cpp`: (no args) -> `run_agent_a_all()`; `--game=<name> --live` ->
`tui_host_t{}.run_interactive(app, 20)`; `--game=<name> --interact=<keys>`
(alias `--intract`) -> `run_piped(app, keys, 30, capture)`, the capture
prints, exit 0; `--game=<name> --script=<keys>` -> `run_scripted(app, keys,
30, frames)`, the frames print; unknown `--game` prints the four names,
exit 1.

the judged axes, short: (a) interactivity -- every game's frames change
under different key scripts (pinned per game: "three DIFFERENT scripts render
three DIFFERENT frame streams"); (b) facts + self-fuzz + frames -- 109/0 +
24,200/0 + the 12-frame 24x80 audits; (c) originality -- four original
consoles over four different lib families incl. the round's bonus seat;
(d) lib riding -- every step re-runs the family kernel live; (e) the bug
finds land in the tidebell notes above (the last-tooth strike order + the
fuzz self-pair probe).
