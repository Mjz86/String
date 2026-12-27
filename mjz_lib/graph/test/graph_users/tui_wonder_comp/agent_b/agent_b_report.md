# agent_b -- THE ABSURD ARITHMETIC BAZAAR ( the wonder fleet )

four original interactive TUI projects , one .hpp each , all over the repo 's
own graph kernels , the linear-analysis lattice ( `ssa_linear_analysis.hpp` )
as the star of every stall . the dom 's judge TU compiles
`agent_b_all.hpp` ( the four games in ONE translation unit ) and calls
`run_<gamename>()` + `tui_<gamename>_frame(idx, out)` ( 12 frames each ,
exactly 24 rows x 80 cols , deterministic ) .

## the four games

### 1. fracsplits -- THE FRACTION FLEA-MARKET ( `usage_fracsplits.hpp` )
every stall trades one unit-fraction coin 1/n for the pair 1/(n+1) +
1/(n(n+1)) ( the greedy split , exact rational arithmetic : cross products ,
gcd/lcm ) . the market mints 1/2 -> (3,6) (4,12) (7,42) (5,20) (13,156)
(8,56) (43,1806) over three rounds ; the books balance at 1/2 at every level ;
the 15 minted denominators are distinct . the lattice : every +1-stall reads
`args_only_added` IN its parent , every n(n+1)-stall reads `mul_by_nonconst`
IN its parent ; the reseller stalls are aliases and the SECOND-hand resale
compresses past the middleman to the original owner . **18 facts ,
1419 self-fuzz checks ( 0 fails )** -- fuzz : LCG split trees ( random roots
2..7 , depths 1..3 , random reseller cameos ) , the criterion
make == make_oracle , the exact identity , the words , the level sums .
frames : the mint banner , the three level boards , the whole tree , the
ledger , the word table , the reseller cameo , the ticker , the certificate ,
the fuzz alley , the curtain .

### 2. funicular -- THE CONTINUED-FRACTION FUNICULAR ( `usage_funicular.hpp` )
the climb [a0; a1..a5] hangs on two cables , p and q , each the convergent
recurrence p_k = a_k p(k-1) + p(k-2) . cargo cable [2;3,1,4,2,5] : p =
2,7,9,43,95,518 over q = 1,3,4,19,42,229 ; det p_k q(k-1) - p(k-1) q_k =
(-1)^(k-1) alternating ; gcd(p_k,q_k)=1 ; the top station 518/229 IS the
exact nested value ( tail-folded brute oracle ) . golden cable [1;1,1,1,1,1]
: p = F(k+2) , q = F(k+1) , Cassini holds , the swing 1/(q_k q(k+1))
shrinks . the lattice : EVERY station is a linear word -- the p cable
( const valley floor ) roots at the boarding platform ( t=1 ) , the q cable
( both bases unknown ) hangs from nothing ( t=none ) -- VALUE-BLINDNESS :
identical dependency shapes , different words . an SCC cameo certifies the
funicular never loops ( 16 singleton components ) . **16 facts , 1000
self-fuzz checks ( 0 fails )** -- fuzz : 200 LCG cables ( lengths 4..9 ,
partials 1..9 ) : criterion , det identity , gcd , words , tail-fold value .
frames : the recurrence banner , the cargo stations , the swing , the
certificate , the golden/Fibonacci stations , Cassini , the word tables ,
the value-blindness pair , the SCC cameo , the criterion , the fuzz alley ,
the curtain .

### 3. modring -- THE MODULO CAROUSEL ( `usage_modring.hpp` )
12 seats spin by k=8 mod 12 : the SCC family sees gcd(m,k) = 4 rings of
m/gcd = 3 seats ( contents = residues mod 4 , agreeing with brute orbits ,
partition exact , all scc_has_cycle set ) ; a spin of k=5 winds all 12 seats
into ONE ring . the lattice : the CLOSED loop ( the wrap edge rides the rows )
still terminates -- every seat reads `args_only_added` IN its predecessor --
SCC sees rings , the lattice sees a queue , the seats cannot tell . the
mixed-seat carousel trades +2 , x3 , a copy , a sum , a nonconst product :
the words pin added / mult / alias / added / polynomial , and THE COPY-SKIP
LAW : the seat reading copy+boarder is added IN THE SOURCE ( the copy stall
is invisible ) . **20 facts , 780 self-fuzz checks ( 0 fails )** -- fuzz :
130 LCG carousels ( m in 4..24 , k in 1..m-1 ) : ring count == gcd , ring
contents == brute orbits , partition , cycle bits , the queue words , the
criterion . frames : the carousel seen from above ( animated : the occupants
spin +8 per frame ) , the k=5 single ring , the queue view , the closed-loop
termination , the mixed seats , the copy-skip law , the SCC certificate ,
the criterion , the fuzz alley , the curtain .

### 4. primery -- THE PRIME-SIEVE SHOOTING GALLERY ( `usage_primery.hpp` )
the wall of 2..30 : shooters 2,3,5 fire 24 shots along their lanes ( 14 + 8
+ 2 ) , every composite falls to its smallest prime . the death chains
n -> n/spf(n) root at the ten impure atoms . THE LEDGER : every composite
reads `args_mult_by_consts` IN its cofactor and n == spf(n) * target -- the
lattice word IS the smallest-prime factorization ( the wall is one
multiplicative class ) . the Goldbach twin stalls : every even 4..30 splits
p + (n-p) with both halves prime ; 4 ( 2+2 ) and 6 ( 3+3 ) lean on ONE atom
twice , the other 12 on TWO atoms ( no single root ) ; THE DUALITY : 10 is
{ mult , t=5 } at the sieve stall and { added , t=none } at the twin stall
-- the bazaar has no single truth . the BFS echo waves over the users forest
count Omega(n) exactly ( 10 / 10 / 7 / 2 seats in waves 1..4 ) . **14 facts ,
330 self-fuzz checks ( 0 fails )** -- fuzz : 90 LCG galleries ( walls up to
90 ) : criterion , ledger , impure primes , twins ; 60 rounds of the
Goldbach brute ( evens below 4002 all split ) . frames : the intact wall ,
the three shooting stages ( composites knocked down one shooter at a time ,
the survivors = the primes ) , the death chains , THE LEDGER table , the
twin stalls , the duality , the echo waves , the certificate , the fuzz alley ,
the curtain .

## the surfaces used
- `ssa_linear_analysis.hpp` -- the star : `def_linear_analysis_result_t` ::
  make / make_copy_targets / make_oracle / update_operations /
  update_operation_oracle , the def_t word API , the criterion
  make() == make_oracle() pinned in every game and fuzzed on every round .
- `csr.hpp` -- make_basic_forest , traversal_result_t , make_inv , is_graph ,
  edge/node counts .
- `scc.hpp` / `scc_analysis.hpp` -- the carousel rings + the funicular 's
  no-loops cameo ( calculate_strongly_connected_components_canon_analysis ,
  scc_has_cycle , the condensation ) .
- `search_breadth_first.hpp` -- the gallery 's echo waves
  ( calculate_breadth_first_levels_and_parent , callback-driven ) .
- callback-driven builders throughout ( fs_split_each , fu_make_cable ,
  mr_make 's on_ring , pr_make_gallery 's on_shot , the BFS entry callback ) .

## the aggregate
`agent_b_all.hpp` -> `run_agent_b_all()` : sums the four run_ functions ,
prints "agent_b_all: 0 of 4 suites failed" . compiled in ONE translation
unit with the strict gate line ( clang 19 , -std=c++2a -O3 -Wall -Wextra
-Wshadow -Wsign-conversion -Wformat=2 -Wvla -Wcast-qual
-Wrange-loop-construct , MALLOC_CHECK_=3 ) : 68 facts total , 3529 self-fuzz
checks total , 0 failures , exit 0 . all 48 frames verified 24x80 ,
deterministic , 12 distinct per game .

## the bug hunt
no library bugs surfaced : the star kernel 's two faces ( the sweep and the
eager oracle ) agreed on every fixture and every one of the ~3.5k fuzz
draws -- the strongest statement I can make about `update_operations() ==
update_operation_oracle()` is that it never blinked . one display-only oddity
chased and dismissed : `search_breadth_first.hpp` line 62 renders oddly in
some pipelines ( the `[h` of `uninit_bfs_order[head++]` ) -- the bytes are
clean ( od -c verifies `uninit_bfs_order[head++]` ) , pure terminal artifact ,
nothing to pin .

## what I wondered about most
the DOMINATOR-in-the-users-graph semantics of the lattice 's target field :
why the funicular 's stations root at the boarding platform when the valley
floor is a const , but hang from nothing when both bases are unknown -- and
why the same law makes the second-hand fraction reseller skip the middleman
and the mixed-carousel seat read the SOURCE past the copy . the lattice is
reading dominance over the DEPENDANTS flow , and once I saw that , every
absurd word in the bazaar became a theorem .
