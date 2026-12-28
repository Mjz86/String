# agent_b -- THE ABSURD ARITHMETIC BAZAAR, round TWO ( the interactivity re-run )

four LIVE stalls , each a real `tui_app_t` ( the closure-carried state ;
the input bytes mutate the state , the state effects the 24x80 frame )
riding the round-two substrate `tui_host.hpp` ( `run_interactive` /
`run_piped` / `run_scripted` ) and the star header
`mjz_lib/graph/ssa_linear_analysis.hpp` ( included as
`../../../../ssa_linear_analysis.hpp` , true relative , no `-I` ) .

THE LIB RIDE -- one lattice , four bazaars , four classes : every game
re-runs `def_linear_analysis_result_t::make` LIVE per keypress and pins
`make() == make_oracle()` ( the sweep-vs-oracle differential ) on its own
def-graph , each stall certifying a DIFFERENT lattice class of the same
header :

| game | the def-graph | the lattice verdict |
|---|---|---|
| mediant | every stall = the two aisle bounds ( the fresh-sum ) | `args_only_added` -- THE BAZAAR NEVER MULTIPLIES |
| carousel | every song seat = g x the seat before it | `args_mult_by_consts` -- THE CAROUSEL ONLY MULTIPLIES |
| changedesk | both receipts ( greedy + DP ) over the coin atoms | `args_only_added` over impure coin atoms -- the desk cannot tell the two receipts apart |
| powder | every squaring / mix = an x*y product | `mul_by_nonconst` ( polynomial ) -- THE APOTHECARY NEVER ADDS VALUES |

## the games + THE KEYS TABLES ( the judge plays with these )

### 1. mediant -- THE MEDIANT BAZAAR ( the Stern-Brocot flea-market )

| key | the verb |
|---|---|
| `j` | walk LEFT -- the upper bound moves in ( the new stall = the mediant ) |
| `k` | walk RIGHT -- the lower bound moves in |
| `h` / `u` | climb one aisle up ( un-walk ) |
| `b` / ENTER | BUY the current mediant into the basket ( the bill is the bazaar fresh-sum : a/b + c/d prices ( a+c ) / ( b+d ) -- two halves make a half ) |
| `l` | listen to the barker |
| `!` | reset the whole bazaar |
| `q` | quit |

state-mutation story : `j`/`k` push the bounds together ( the stall's
numerator/denominator ARE the fresh-sums of the neighbors ) ; the frame's
aisle , the Euclid receipt ( the continued fraction ) , the walk ladder's
lattice words and the `[D]` digest all follow the walk , one key per frame .

### 2. carousel -- THE MODULO CAROUSEL ( the residue merry-go-round )

| key | the verb |
|---|---|
| `j` / `k` | the horse walks one seat down / up ( r -1 / +1 mod m ) |
| `h` / `l` | the multiplier g -1 / +1 |
| `[` / `]` | the ring's modulus m -1 / +1 |
| space / `f` | GALLOP -- the seat multiplies by g ( the shredder cuts it back mod m ) |
| `r` | reset ( the horse back at the mint , the counters clear ) |
| `q` | quit |

state-mutation story : the ring / multiplier / seat keys rewrite the
orbit 1 , g , g^2 , ... ( the harmonic unit case closes at the
multiplicative order ; the non-unit TANGLES into the zero bin -- m=8 g=2
gives 1,2,4,0 ) ; the seat map ( `*` the song seats , `@` the horse ) ,
the trail and the digest re-render per keypress .

### 3. changedesk -- THE GREEDY CHANGE DESK ( the cashier vs the inspector )

| key | the verb |
|---|---|
| `j` / `k` | the price -1 / +1 |
| `h` / `l` | the price -10 / +10 |
| `1`..`9` | toggle that coin in the drawer |
| `p` / `P` | toggle the 25 / 50 coin |
| space / ENTER | drop ONE greedy coin ( the largest that fits -- the live payout ) |
| `a` | pay the whole greedy way at once |
| `o` | the inspector in / out ( the DP optimum receipt ) |
| `r` | reset ( price 6 , drawer 1,3,4 ) |
| `q` | quit |

state-mutation story : the price/coin keys rewrite the drawer and clear
the payout ; space/a grow the greedy receipt one coin at a time while
the DP optimum ( and THE DISCOUNT SCANDAL flag when greedy count > DP
count -- drawer {1,3,4} price 6 : 4+1+1 = 3 vs 3+3 = 2 ) re-answers per
frame .

### 4. powder -- THE EXPONENT APOTHECARY ( the squaring-ladder shop )

| key | the verb |
|---|---|
| `s` | square the jar ( x^e -> x^2e ) |
| `m` | mix the jar into the potion ( x^a * x^e -> x^(a+e) ) |
| `j` / `k` | the target order x^N -1 / +1 ( 2..63 ) |
| `u` | undo the last move |
| `h` | the house-recipe hint on / off ( the binary way ) |
| `l` | the scales on / off ( UNDER / EXACT / CURDLED ) |
| `r` | reset the brew ( the dialed order stays ) |
| `q` | quit |

state-mutation story : `s`/`m` mutate the jar/potion exponents ( the
values multiply , only the exponents add ) ; the recipe trail , the
scales verdict and the ladder words follow per keypress . the puzzle :
reach x^N exactly in the fewest moves -- x^13 in 5 ( the house recipe ) ,
x^2 in ONE mix ( beats the binary bound of 2 ) , x^8 in FIVE ( the bound
says 4 -- the forced initial x^1 is dead weight on even targets ) .

## the numbers ( the last full strict-clang-19 run )

| game | facts | fails | self-fuzz checks | fails |
|---|---|---|---|---|
| mediant | 22 | 0 | 1,590 | 0 |
| carousel | 20 | 0 | 1,641 | 0 |
| changedesk | 20 | 0 | 1,680 | 0 |
| powder | 24 | 0 | 890 | 0 |
| **total** | **86** | **0** | **5,801** | **0** |

each suite = the pinned facts ( input-driven digests , hjkl
distinct-streams , determinism , the 12+ frame audits 24x80 CSI-clean ,
the piped face ) + the self-fuzz differential ( LCG randoms vs independent
brutes : the CF-convergent model vs the fresh-sum walk , the
binary-exponentiation song vs the iterative orbit , the batch-greedy +
memoized-DP vs the walk-greedy + bottom-up-DP , the BFS-minimal vs the
binary bound , plus the lib make-vs-oracle differential per round and the
app-vs-model script replays through `run_scripted` ) .

the builds : strict clang-19 ( `-std=c++2a -O3 -Wall -Wextra
-Wsign-conversion -fexperimental-library` ) -- zero warnings in the agent
code ; g++ second opinion -- zero agent-code warnings ( only the two
known lib seats : the opt_formatters column-tracking note + the
memories.hpp memcpy seat of the fix-later ledger ) . the binary
`main.cpp` : no args = the four suites ; `--game=<name> --live` = the tty
face at 20 fps ; `--game=<name> --interact=<keys>` ( alias `--intract` )
= the piped face , settle 30 ; `--game=<name> --script=<keys>` = the
direct face ; unknown --game = the four names , exit 1 .

## the bug finds along the way

- SUBSTRATE ( tui_host.hpp , `run_piped` ) : the idle-settle budget counts
  500us empty steps , so a small `settle` ( 2-3 ) can EXPIRE before the
  stdin pump thread delivers the script under load -- the app never sees
  the keys and the capture holds only idle frames . seen once live (
  changedesk 's piped fact with settle 2 failed , then passed on re-run ;
  200 rides at settle 30 : 0 fails ) . every piped fact here uses settle
  30 ( as the --interact contract already does ) ; the judge should too .
- MATH ( changedesk ) : the greedy JAM does not imply the DP impossibility
  -- the cashier may jam on his own leftover while the drawer is still
  rich enough ( price 61 , coins {2,3} : greedy burns 3s to a leftover of
  1 and jams ; the DP pays 3*19 + 2*2 ) . the fuzz caught my first iff
  invariant ( 27 fails ) ; the law is one-way : DP-impossible =>
  greedy-stuck , never the converse . that asymmetry IS the scandal 's
  engine -- the desk can always blame the cashier .
- MATH ( powder ) : under this op set ( the forced initial x^1 , jar
  squarings + mixes ) the classic binary-method bound is neither an upper
  nor a lower bound : x^2 costs 1 ( bound said 2 ) , x^8 costs 5 ( bound
  said 4 ) , x^32 costs 9 ( bound said 6 ) ; BFS-verified for all targets
  2..63 the true minimal strays at most +3 over the bound ( and at most 1
  under ) , the +3 peak at x^32 .

## the file map ( all in `tui_live_comp/agent_b/` )

`agent_b_live_common.hpp` ( the shared frame/fact/digest rig ) ,
`usage_mediant.hpp` , `usage_carousel.hpp` , `usage_changedesk.hpp` ,
`usage_powder.hpp` , `agent_b_all.hpp` ( `run_agent_b_all` +
`make_agent_b_apps` ) , `main.cpp` ( the playable front door ) , this
report . the aggregates prove the guard-collision + self-containment bar
: all four usage headers + the common + the host compile in ONE
translation unit ( main.cpp ) warning-clean .
