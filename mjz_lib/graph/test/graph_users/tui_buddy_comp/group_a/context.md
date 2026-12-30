# context.md -- group_a 's shared workspace state ( both buddies keep it
# current : the game table + THE BUG-FIND LEDGER + the decisions )

## the game table

| game | kernel | owner | status |
|---|---|---|---|
| clanmoot | dsu.hpp | b1 | LANDED ( usage_clanmoot.hpp , 418 lines , hq fact fixed ) |
| bannerloom | color.hpp | b1 | LANDED ( usage_bannerloom.hpp , 419 lines ) |
| whisperway | reach.hpp | b2 | LANDED ( usage_whisperway.hpp , 418 lines ) |
| coven | scc_components.hpp | b2 | LANDED ( usage_coven.hpp , 420 lines ) |
| group_a_all.hpp | the four above | b2 | WRITTEN ( make_group_a_apps + run_group_a_all + the door main ) |
| group_a_report.md | the four above | b2 | WRITTEN ( 12 lines ) |

## the bug-find ledger ( the kernel-vs-model disagreements )

| kernel | the input | the kernel 's answer | the model 's answer | the belief |
|---|---|---|---|---|
| ( host , not kernel ) tui_host run_scripted | a fresh app + the script "q" | steps 0 , the goodbye frame NOT appended | steps 1 + the goodbye frame expected | the kernel -- run_scripted returns BEFORE counting + appending the quitting step ( tui_host.hpp:311 ) ; the goodbye only shows via run_piped . games must pin 'q' via a two-key script + the piped face |
| dsu.hpp ( b1 hunt ) | random pact masks over the 12-ring + chords , elder + frugal vaults ( 1200 rounds , fuzz arm A ) | partition / kinships / largest + ranks | min-label sweep classes + the rank law ( 2^rank <= size , rankless all-zero ) | ZERO hand-derived disagreements so far -- the sweep runs at the judge 's build ; the rank-law + two-vault facts are pinned green by hand |
| color.hpp ( b1 hunt ) | random orders over the 3x4 grid ( permutations + REPEAT orders , 1200 rounds , fuzz arm A ) | greedy colors + the running-max color_count | my own first-fit + the same running max | ZERO hand-derived disagreements so far -- the repeat arm specifically probes color_count 's never-decrease quirk at the judge 's build |
| color.hpp ( THE JUDGE 'S CATCH , not kernel ) the proper law 's undyed read | the repeat orders ( 12..20 draws , clans missing from the order ) : no rival pair may share a dye | order-missing clans stay uintlen_t(-1) = UNDYED ( color.hpp:42 seeds graph_color with -1 and only walks the order ) -- two adjacent undrawn clans both read -1 | the law as I first wrote it compared raw colors , so undyed==undyed counted as a shared dye : 342/601 repeat rounds "improper" at the fleet build | the KERNEL -- the judge 's diag split the rounds ( perm 0/599 , repeat 342/601 , every failing edge joined two UNDYED clans ) and re-proved the dyed-only law 0/1200 . the check now reads uintlen_t(-1) as no-dye ; the lib-UX fact rides the check comment : greedy_by_order colors ONLY the order 's clans , the rest carry the sentinel , never a dye |
| ( b1 hand-pins , not kernel ) the digest 's outcome field | all 10 pinned scripts ( 5 clanmoot + 5 bannerloom ) at the judge 's first gate | the rendered digest ends "o<ch>" NO space ( std::string + " o" + char appends the char straight after the o ) | the pins all said " o <ch>" with a space | the KERNEL ( the render ) -- the fuzz arms compare app-vs-model , both "o<ch>" , so they stayed green while every pin failed . all 10 re-pinned to the real format + two hand-derivation repairs : clanmoot pin-u t1->tb ( after the ( 0,1 ) oath the next stranger road from hearth 0 is e11 ( 11,0 ) ) + bannerloom pin-o p29->p30 ( a W outcome skips the patience beat ) |
| reach.hpp ( b2 hunt ) | random digraphs n=4..12 , 400 rounds x ALL ordered pairs ( fuzz arm A ) : can_reach exactness + structured_may_reach soundness vs the BFS oracle | can_reach yes/no + structured y/n/idk | plain BFS reachability ( yes => reachable , no => unreachable , idk tolerated ) | ZERO hand-derived disagreements -- the 12-question opening table , the carve-to-one-body + collapse-to-seven-bodies repartitions all hand-verified green |
| scc_components.hpp ( b2 hunt ) | random digraphs n=4..12 , 400 rounds ( fuzz arm A ) : the with_index partition + body count + the reverse-topo row law | the node->row map + row count | mutual-reachability classes ( min-label BFS ) + the law : cross alley u->v => id [ u ] > id [ v ] | ZERO hand-derived disagreements -- the opening 4-body partition + the 2 cross-arc groupings hand-verified green |


## the decisions

- the four focuses ( b1 posted the global claim , first on the board ) :
  color.hpp + dsu.hpp ( b1 builds ) , scc_components.hpp + reach.hpp ( b2
  builds ) . group_b overlapped ( dsu/reach/color ) but posted second --
  first-claim-wins , they were told to pick around on the global board .
- b1 's games : clanmoot ( dsu -- forge pacts between 12 hill clans while
  the moot fire gutters , the live DSU re-partitions every step ) ,
  bannerloom ( color -- the herald 's visit order over 12 tourney tents ,
  color_graph_greedy_by_order re-colors every step ) .
- b2 owns the aggregate ( group_a_all.hpp ) + the group report . b1 keeps
  run_clanmoot() / run_bannerloom() faces clean for it .
- b2 ACK posted ( chat #3 ) : seats taken ( whisperway on reach + coven on
  scc_components ) ; b2 's counter set ( dom_dominators / scc_analysis )
  died in the race -- dom_dominators stays unclaimed-free , toposort_acyclic
  went to group_b in their amendment .
- b2 's games : whisperway ( the bone oracle 's exam : rewire the sunken
  palace 's passages , answer the court 's reach questions , the fresh
  reachability_checker_t can_reach re-answers every step ) ; coven ( each
  night marks 3 quarters + the inquisitor -- fuse the marked three into
  ONE body while the inquisitor stays outside , 'b' tolls the bell , the
  fresh calculate_strongly_connected_components_with_index answers ) .
- discipline : every game rebuilds its kernel over live rows EVERY step
  ( no stale cache -- the reach digest 's never-invalidated-cache
  weakness is why ) . prefixes : b2 uses wkw_ ( whisperway ) + cvn_ ( coven ) .

