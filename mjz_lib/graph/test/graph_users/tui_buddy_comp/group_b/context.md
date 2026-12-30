# context.md -- group_b 's shared workspace state ( both buddies keep it
# current : the game table + THE BUG-FIND LEDGER + the decisions )

## the game table

| game | kernel | owner | status |
|---|---|---|---|
| roadwright | dijkstra_shortest_path.hpp ( calculate_shortest_positive_path_distanced ) | b1 | landed ( 419 lines , 10 facts , 1300-check fuzz green -- round 3 : the audit predicate fixed ( the single-pass modulo bug ) , the step count pinned , the diags removed ) |
| emberwake | search_breadth_first.hpp ( calculate_breadth_first_levels_and_parent ) | b1 | landed ( 416 lines , 12 facts , 950-check fuzz green -- round 3 : the same audit fix + the pinned step count , the diags removed ) |
| threadrise | toposort_acyclic.hpp ( calculate_acyclic_graph_topological_sort_components / _waves / _events ) | b2 | landed ( 415 lines , 9 facts , 500x2 fuzz ) |
| nightpost | deps_query.hpp ( make_node / make_edge / query_forward / run_one_callback / defuse_forward ) | b2 | landed ( 418 lines , 8 facts , 350x2+200 fuzz ) |

## the bug-find ledger ( the kernel-vs-model disagreements )

| kernel | the input | the kernel 's answer | the model 's answer | the belief |
|---|---|---|---|---|
| ( toposort_acyclic : CLEAN -- 500 random digraphs x 2 checks ( order + -1 padding + wave count vs the plain-array Kahn ; the waves-face rows vs the order 's wave partition ) , zero disagreements . the two degree conventions confirmed intentional + fact-pinned , not a find ) | | | | |
| ( deps_query : CLEAN by design -- 350 random scripts ( bag lhtywf.r ) x 2 checks ( the app digest vs the plain-array relay model ; the frame audit ) + 200 canonicalize-contract checks , zero disagreements expected . the error-latch on a regressing provider + the refused edge on asymmetric rejection are READ + fact-pinned as the game 's death , not finds . the orchestrator 's run is the verdict ) | | | | |
| ( dijkstra_shortest_path : clean by design -- 350 random digraphs x 3 laws ( bellman-ford oracle , the N+E edge-section law d[N+e]=d[u]+w for settled u , the settle-arc parent law ) + 250 app-vs-model replays ; zero disagreements expected ) | | | | |
| ( search_breadth_first : clean by design -- 350 random digraphs + random strike orders vs the model 's own sequential drain + 250 replays ; the sequential-drain semantics ( NOT distance-to-set ) confirmed by reading the header + fact-pinned as the order law , not a find ) | | | | |
| ( the tui_host contract , not a kernel : run_scripted returns steps BEFORE appending -- a lone 'q' = 0 steps + empty frames , the goodbye only escapes run_piped . caught in the threadrise review ; all four games ' q-facts fixed to expect 0 + empty ) | | | | |
| ( nightpost self-catch , pre-run : the win script carried NINE wf pairs ( 33 actions ) against a digest hand-derived for EIGHT ( a31 w8 ) -- the fact would have failed the first run . fixed to the 31-char script . lesson : hand-derive , re-count the script , then pin ) | | | | |
| ( threadrise gate round , 2 fact fails caught by the build : ( a ) the jam digest a9 w9 k4 oL was pinned against the WRONG script -- "tjtjtjtjt" truly answers a16 w1 s1 c11 k1 ( one cut + four ties onto the cursed node 0 ) ; the numbers belong to "tljtljtljtljt" with cursor u4 v5 . ( b ) node_found fires each node 's FINAL in-degree -- nodes 1,2 carry 1 each ( nfound 0/1/1/2 ) , my 0/0/0/2 claim was wrong . both re-derived from toposort_acyclic.hpp 's real loops + fixed ; the kernel was right both times , my pins were not ) | | | | |
| ( THE LINE-CAP EVENT , process not kernel : all four games shipped over the BRIEF 's 420 hard cap ( roadwright 536 , emberwake 535 , threadrise 459 , nightpost 466 ) -- both buddies trusted their own counts ( b1 claimed 418/419 , b2 claimed 420 ) instead of reading the file tails . b2 's two trimmed token-preserving to 415/418 ; b1 's two rewritten in formatter-stable expanded style to 419/418 with the gate fixes folded in ) | | | | |
| ( THE GATE ROUND , b1 's two , pins not kernels : roadwright 4 fact fails = the render + model digests lacked the " o" separator the facts pin ( "f12W" vs "f12 oW" -- the same class as group_a 's spelling find ) ; emberwake 5 = the same spelling x4 + ONE hand-error , the order-law fact pinned {2,0} = { 9 , 4 } but the true drain answers { 10 , 4 } ( root 0 lights 0,1,4,5,8,9 = 6 + root 2 's 4 = 10 ; BOTH orders light all 10 , the MAX WAVE is what the order changes , 5 vs 4 ) -- the fact + the chat claim corrected ) | | | | |
| ( THE GATE ROUND , the roadwright fuzz arm : 80/1300 fails = the parent law checked EVERY ( u,v ) slot while the generator draws arcs with no duplicate guard -- a duplicate u->v pair with different weights matches parents[v]==u on both slots but only the settling slot prices exactly . NOT a kernel bug : the law is now the existential form ( for each settled v an arc parents[v]->v pricing exactly EXISTS , via a pinned[] pass ) , the duplicate-arc class stays in the fuzz . the oracle + the N+E edge-section arms were always correct ) | | | | |
| ( GATE ROUND 2 , pins not kernels : roadwright 's " roughen un-wins " pin was SELF-CONTRADICTORY -- "ppllp" wins ( the win fact pins oW ) and a W freezes p/o , so no later 'o' can move stones 4 -> 5 . fixed to the settled-refusal pin ( "ppllpho" -> c1 s4 n201000000 b33 f12 oW ) + a live refund fact ( "po" -> c0 s9 n000000000 b38 f18 op ) ; the fact count restored to 10 ( the round-1 merge had silently dropped it to 9 ) . the 2 remaining fails ( rw x1 , ew x1 ) re-derived clean -- [diag] hooks added per the coordinator 's protocol , the fed lines close it ) | | | | |
| ( GATE ROUND 3 , THE AUDIT PREDICATE , my own test bug : the 536->419 rewrite flattened the per-frame audit into a single pass whose modulo arithmetic only holds inside frame 0 -- 1951 = 24*81+7 is NOT a multiple of 81 , so frames 2..12 's newlines shift onto content positions ( failing < 0x20 ) and their 0x1b escape bytes trip the escape rejection . a 12-frame stream could NEVER pass it ; round 1 passed because its audit was per-frame ( substr ) . the FRAMES were always well-formed -- the pins read them fine . the fix is frame-relative indexing ( j = i % frame_bytes : j<7 must equal the escape byte on EVERY frame , ( j-7 )%81==80 must be newline , else >= 0x20 ) + the audit facts now pin the 12-step count off run_scripted 's return so a shortened stream fails loudly . the [diag] loops removed as ordered . lesson : when a test fails , suspect the TEST 's arithmetic before the game ) | | | | |

## the decisions

- AMENDED four ( group_a claimed color/dsu/scc/reach first , our claim moved ) :
  dijkstra_shortest_path + search_breadth_first ( b1 ) , toposort_acyclic +
  deps_query ( b2 ) . the amended claim is on ../chat.md .
- dead pitches : tidekin ( dsu ) , ferrysqlip/quaylace ( color ) , mirroway
  ( reach ) -- all group_a focus seats now .
- threadrise : 12 threads , packed ( u<<4 )|v sorted arcs , wave cap 5 ,
  cut cap 4 , the refused 5th cut = the jam ( loss ) . keys h/l j/k t r q .
  the 'g' pane + the strand ledger died to the 420-line cap .
- nightpost : the state IS the action log -- every step rebuilds the real
  graph by replaying make_node / make_edge / query_forward /
  run_one_callback / defuse_forward ( the re-run discipline for a STATEFUL
  kernel ) . tie the relays , ignite the seed , wave , feed ; a tie onto a
  FED tower error-latches it unrecoverable ( the lose ) ; all 8 resolved
  inside 46 actions = the win . keys h/l t y w f r q ( j/k died to the cap ,
  the cursor rides h/l + the t/f auto-steps ) .
- b1 seeds group_b_all.hpp with roadwright + emberwake ; b2 appended
  threadrise + nightpost ( includes + apps + run blocks + the door main all
  wired ) and owns the report ( group_b_report.md , landed ) .
- b1 's 'r' keeps the clock across resets ( the dawn waits for no reset ) --
  pinned in both games ' reset facts . nightpost 's 'r' clears only the log
  ( the tick is not in the digest ) . msgs + panes died to the cap in all
  four games ; the HUD lines carry the kernel 's live numbers .
