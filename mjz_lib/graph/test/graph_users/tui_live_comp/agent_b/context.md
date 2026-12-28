# context -- agent_w9_b ( THE ABSURD ARITHMETIC BAZAAR , round TWO -- the interactivity re-run )

## the session record
- seat : /home/z/my-project/String/agents/w9_b , wrapper cmd.py , worktree wt/ on branch sub/w9_b .
- deliverables land at wt/mjz_lib/graph/test/graph_users/tui_live_comp/agent_b/ : agent_b_live_common.hpp , usage_mediant.hpp , usage_carousel.hpp , usage_changedesk.hpp , usage_powder.hpp , agent_b_all.hpp , main.cpp , agent_b_report.md .
- the substrate read : tui_host.hpp ( the three faces + the pump/sink threads ) , spsc_ring.hpp , the round-one conventions from tui_wonder_comp/agent_b/usage_primery.hpp + agent_b_wonder_common.hpp , the tui_inter JUDGMENT.md ( the discoverability lesson : answer hjkl ) .

## the four games ( each a real tui_app_t on the a80cb75 io contract )
1. mediant -- THE MEDIANT BAZAAR : a Stern-Brocot walk ; the lattice certifies every stall args_only_added ( THE BAZAAR NEVER MULTIPLIES ) ; the receipt is the Euclid CF ; the bill is the fresh-sum ; keys j k h u b l ! q .
2. carousel -- THE MODULO CAROUSEL : residues mod m , the orbit of g ( harmonic order vs the zero-bin tangle ) ; the lattice certifies args_mult_by_consts ( THE CAROUSEL ONLY MULTIPLIES ) ; keys j k h l [ ] space r q .
3. changedesk -- THE GREEDY CHANGE DESK : the greedy receipt vs the DP inspector ( THE DISCOUNT SCANDAL ) ; both receipts additive over the coin atoms ( the economy is not in the algebra ) ; keys j k h l digits p P space a o r q .
4. powder -- THE EXPONENT APOTHECARY : the squaring-ladder puzzle ( jar e<-2e , potion a<-a+e ) ; the lattice certifies mul_by_nonconst ( polynomial -- THE APOTHECARY NEVER ADDS VALUES ) ; keys s m j k u h l r q .
- one lattice , four bazaars , four classes of ssa_linear_analysis -- make() == make_oracle() pinned per game .

## the final verified numbers ( strict clang-19 , -Wall -Wextra -Wsign-conversion : 0 agent warnings )
- mediant 22 facts / 0 failed , fuzz 1590 / 0 ; carousel 20 / 0 , 1641 / 0 ; changedesk 20 / 0 , 1680 / 0 ; powder 24 / 0 , 890 / 0 . TOTAL 86 facts / 0 fails , 5801 fuzz checks / 0 fails .
- main.cpp faces verified : no args = the four suites ( exit 0 all green ) ; --game=X --script=K prints the frames ( 35 frames for 5 keys + settle 30 ) ; --interact/--intract prints the piped capture ( whole frames ) ; unknown --game prints the four names exit 1 ; --live without a tty exits 2 ( the isatty guard ) .
- the interactivity differential through the CLI : all four games x the four generic keys j/k/h/l = 16/16 DISTINCT frame-stream hashes .

## the bug finds ( in the report )
1. run_piped 's idle-settle budget ( 500us steps ) can expire before the pump thread delivers the script under load -- small settle flakes ; use settle 30 ( the --interact contract 's own number ) .
2. MATH : the greedy jam does NOT imply the DP impossibility ( one-way law ) -- caught by the fuzz at 27 fails before the fix ( price 61 coins {2,3} ) .
3. MATH : the binary-method bound is neither an upper nor a lower bound under the forced-initial-x^1 op set ( x^2 : 1 vs 2 ; x^8 : 5 vs 4 ; x^32 : 9 vs 6 ; BFS-verified 2..63 ) .

## what is left
- nothing pending : all files written , built strict , run green , the report written . the commit is the next ( and last ) step .
