# THE MUSEUM OF SMALL MACHINES -- round two : the interactivity wing (agent_h)

Seat: `wt/mjz_lib/graph/test/graph_users/tui_live_comp/agent_h/` , branch
`sub/w9_h`. Four FRESH exhibits (round one's wing is a different lane -- this
wing is authored new). Every exhibit is a REAL app riding
`tui_host.hpp` : the closure carries the machine state , the step eats the
input chunk ( possibly empty ) , appends the 24x80 CSI-clean frame ( starts
`\x1b[2J` , 24 lines x 80 columns ) into the same io string , returns false
on `q`. The binary :

```
./main_h                                   # the four suites ( no args )
./main_h --game=<name> --live              # the tty face , 20 fps
./main_h --game=<name> --interact=<keys>   # alias --intract= : the piped face
./main_h --game=<name> --script=<keys>     # the direct scripted face
./main_h --game=nope                       # prints the four names , exit 1
```

Games: `camdrum` `elevator` `telegraph` `gumdispenser` .

---

## exhibit 1 -- THE PINNED DRUM ( `--game=camdrum` )

A music-box cylinder : 16 rotational steps x 8 tines. The motor cranks the
playhead one column per tick ; a pin at ( tine , column ) plucks that tine
as the head sweeps it. You re-pin the drum live.

### the keys
| key | effect on the state |
| --- | --- |
| `h` / `l` | move the pin cursor left / right ( wraps the 16 columns ) |
| `k` / `j` | move the pin cursor up / down a tine ( wraps the 8 tines ) |
| `space` , `x` | toggle the pin at the cursor -- the lattice itself mutates |
| `,` | crank the drum BACKWARD ( the pawl skips : no plucks ) |
| `.` | crank the drum forward one column ( plucks the pins there ) |
| `g` | motor on / off ( auto-crank each tick ) |
| `r` | randomize the whole pin field |
| `c` | clear every pin |
| `1`..`4` | load the exhibit tunes ( OCTAVE WALTZ / TICK TOCK / PIN STORM / SPARSE CHIME ) |
| `q` | quit |

**cause -> effect** : the toggle keys rewrite the pin lattice ; the crank /
motor keys move the playhead ; every swept column that carries a pin plucks
its tine , so the frame 's cylinder grid , comb mark , note-wire ticker and
pluck counters all move with each keystroke.

---

## exhibit 2 -- THE BRIDGEHOUSE ELEVATOR ( `--game=elevator` )

Six floors , a car of four , and a relay brain running SCAN : sweep the
calls in the running direction , stop , open the doors , board , deliver ,
reverse like a loom shuttle. The relay ladder 's def-use words ( from
`ssa_linear_analysis.hpp` ) are rendered live in the frame.

### the keys
| key | effect on the state |
| --- | --- |
| `0`..`5` | hall call -- a passenger appears on that floor ( LCG destination ) and the brain routes the car |
| `p` | pause / resume the brain ( a frozen car ) |
| `space` | crank ONE brain tick by hand while paused |
| `x` | fire drill -- clear every call , the riders evacuate |
| `q` | quit |

**cause -> effect** : the digit keys push riders into the hall queues ; the
SCAN brain then moves the car one floor per tick , opens the doors two ticks
, boards up to capacity and delivers ; the frame 's shaft , relay ladder ,
event log and served / waiting counters replay the mutation.

---

## exhibit 3 -- THE TELEGRAPH KEY ( `--game=telegraph` )

A sounder , a wire buffer and a paper tape. You key the morse in ; the gap
keys commit the wire through the decoder onto the tape ; the drill grades
your fist letter by letter.

### the keys
| key | effect on the state |
| --- | --- |
| `.` | send a DIT onto the wire ( the sounder arm clicks down ) |
| `-` | send a DAH onto the wire |
| `space` | letter gap -- commit the wire as ONE decoded tape letter |
| `/` | word gap -- commit the letter , then break the word on the tape |
| `b` | backspace the wire ; if the wire is empty , erase the last tape letter |
| `c` | clear the wire and the whole tape |
| `t` | the museum sends a fresh drill target word ( hits / misses reset ) |
| `m` | toggle the 36-glyph code-chart panel |
| `q` | quit |

**cause -> effect** : the dot / dash keys grow the elements buffer ; the
gap keys decode it onto the tape ; each committed letter is compared with
the drill target ( `*` right , `x` wrong , `.` waiting ) so the hits /
misses counters , the tape and the marks row all move with the keys.

---

## exhibit 4 -- THE GUM DISPENSER ( `--game=gumdispenser` )

A brass vending automaton : three coin tubes , a selector arm , a crank and a
greedy change-maker that draws from the tubes actually stocked -- drain a
tube and the change degrades into an IOU. The change-gate ladder 's def-use
words render live in the frame.

### the keys
| key | effect on the state |
| --- | --- |
| `a` / `s` / `d` | insert a NICKEL / DIME / QUARTER ( the credit AND the tube both grow ) |
| `1`..`4` | point the arm at GUM 15c / MINT 25c / NUT BAR 40c / TOFFEE 60c |
| `k` | turn the crank -- vend + greedy change if credit covers the price , else a CLUNK |
| `r` | coin return -- drop the whole credit back as coins ( bank-constrained ) |
| `e` | the curator drains the DIME tube ( watch the change fall apart ) |
| `w` | drains the NICKEL tube |
| `f` | refill the tubes to the museum stock |
| `q` | quit |

**cause -> effect** : the coin keys raise the credit and fill the tubes ;
the crank converts credit into goods plus change drawn greedily from the
tubes ( an IOU grows if the tubes come up short ) ; the frame 's tubes ,
credit window , flap tray , counters and IOU line all move with the keys.

---

## the suite bar ( round one 's bar , held )

`./main_h` ( no args ) runs the four suites : pinned facts , the LCG
self-fuzz differentials , and the frame audits ( 12 frames via the
scripted face : 24 x 80 , CSI-clean , all distinct , and a DIFFERENT key
script streams a DIFFERENT frame reel -- the interactivity gate ) , plus a
piped-face smoke check ( both queues , both threads ) per game.

| game | facts | self-fuzz checks | fails |
| --- | --- | --- | --- |
| camdrum | 11 | 1200 | 0 |
| elevator | 22 | 1200 | 0 |
| telegraph | 12 | 1500 | 0 |
| gumdispenser | 23 | 1500 | 0 |
| **total** | **68** | **5400** | **0** |

The fuzz differentials :
- camdrum : sweep pluck-count vs an independent popcount ; cursor vs a
  count formula ; preset loads vs the source literals.
- elevator : the engine tick-log vs an independent hand-cranked SCAN brute
  ( flat arrays , its own loops ) , plus the hall-bookkeeping vs digit
  counts.
- telegraph : encode/decode round trips ; lib decode vs a hand-rolled brute
  decoder ; the backspace wire-length vs a counter law ; the drill grading
  invariants.
- gumdispenser : greedy change vs a DP oracle ( canonical {5,10,25} ) ; the
  engine vs an independent register brute ; the cents-conservation law
  ( bank + out + drained == stock + in + refilled ) after every op.

## the lib riding

- `tui_host.hpp` : all three faces ( `run_interactive` the tty face at
  20 fps , `run_piped` the deterministic pipes face with both queues and
  both threads , `run_scripted` the direct face ) ; the 16k atomic spsc
  ring under the stdin pump and the stdout sink.
- `ssa_linear_analysis.hpp` ( included as `../../../../ssa_linear_analysis.hpp`
  ) : the relay ladder of the elevator and the change-gate bank of the
  dispenser are def-use forests whose lattice words are pinned in the facts
  AND rendered live in the frames.

## the compile gate

The strict spell ( clang-19 , `-std=c++2a -O3 -Wall -Wextra
-Wsign-conversion` ) compiles `main.cpp` clean -- zero warnings. gcc 14.2
as the second opinion : compiles and runs the suites green too.
