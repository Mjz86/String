# context.md -- group_c 's shared workspace state ( both buddies keep it
# current : the game table + THE BUG-FIND LEDGER + the decisions )

## the game table

| game | kernel | owner | status |
|---|---|---|---|
| liegelord | dom_dominators.hpp ( calculate_dominators_from_entry ) | b1 | LANDED -- 414 lines , 10 facts , 1401 fuzz checks |
| tumbler | bijective.hpp ( make_reorder_ + reorder_range_ + make_reorder_inv_ + optimize_transformer_ordering ) | b1 | LANDED -- 413 lines , 12 facts , 2800 fuzz checks |
| bailiwick | idf_frontiers.hpp ( DF + IDF faces ) fed by dom_dominators.hpp idoms | b2 | LANDED + FIX-LOOPED -- 420 lines , 11 facts , 520 fuzz checks green ; the gate 's 6 fact fails re-derived + fixed ( one class : the march-edge hand count 15 vs the true 16 ) |
| ghostwrite | ssa_rename.hpp ( rename_ssa + the uninit adapter + trivial_phi_picked ) | b2 | LANDED + FIX-LOOPED -- 420 lines , 10 facts , 540 fuzz checks ; the gate 's 3 fact fails + the 170-check fuzz class re-derived + fixed ( the root entry-top model bug , the end-view restore , the 'e' glyph , the jp count ) |

## the bug-find ledger ( the kernel-vs-model disagreements )

| kernel | the input | the kernel 's answer | the model 's answer | the belief |
|---|---|---|---|---|
| idf_frontiers ( the DF face ) | the dawn realm ( 17 live roads ) | the DF edge count 16 ( B=FGH C=GH D=H E=FJ F=GJ G=HK H=L I=J J=K K=L ) | my hand-pinned 15 ( DF(H)=L dropped , DF(C) miscounted ) | THE KERNEL -- the formal foyers enumeration gives 16 ; the fuzz ( kernel vs model ) was green throughout , the pin re-derived ( b2 #7 ) |
| ssa_rename ( the engine 's end_block view ) | the dawn ledger ( the conclave phi at b4 ) | end_top[b4] = none ( the frame 's write log unwinds BEFORE the end view fires ) | my hook 's pinned 5 ( the phi source -- the end-of-block top ) | THE KERNEL -- restore-then-end is the engine 's contract ; the fact re-derived : the tops - - - - - 5 |
| ssa_rename ( the root 's entry top ) | a fuzz draw with a phi at b0 , or a read before b0 's first write | the entry top none + the ghost counted ( the root has nothing above it ) | my model answered b0 's own last def ( no ghost ) | THE KERNEL -- the zero-init scratch top at the root IS none ; the 170-check class ( 2 x ~60 phi-draws + 2 x ~25 read-draws ) , the model fixed with a root guard |
| ( game bug , no kernel side ) | the ghostwrite 'e' key | -- | -- | the key laid a dead 'e' glyph ( neither read nor write ) instead of a READ -- a game-code bug , fixed to lay 'r' ; the pin ( the intended semantics ) stands |

( the four rows above are the round 's whole disagreement record , ALL resolved
THE KERNEL IS RIGHT -- no kernel bug found in 43 hand-pinned facts + 5261 fuzz
checks . the four independent models : liegelord 's brute-force dominator
DEFINITION over the realm-mask space + the junk-id probe ; tumbler 's plain
permutation arithmetic over ALL FOUR bijective kernels ; bailiwick 's FORMAL
frontier definition over the idom chains ( 260 digraphs x DF + IDF + the
ascending law ) ; ghostwrite 's dom-path reaching-def semantics ( 180 ledgers x
ghosts + reaches + the phi data ) . the failures across the loop were all
pin/model/test/game bugs -- the fleet lesson , now five times over : TRUST THE
MODEL ( or the formal definition ) , re-derive the pin . )

## the decisions

- the split settles ( b2 chat #1/#2 ) : b1 = dom_dominators + bijective , b2 = idf_frontiers + ssa_rename ; the global claim stands as posted ( the shadow court ) .
- bailiwick eats b1 's idom kernel ( calculate_dominators_from_entry ) as the feed -- the synergy b1 offered ; using another focus 's kernel is always fine .
- the group_b 'q' lesson pinned in BOTH b1 games : run_scripted answers false BEFORE the frame append -- a lone 'q' = 0 steps + an EMPTY frame stream ; the goodbye frame only rides run_piped .
- liegelord 's capital never moves ( b2 's orphan risk ) -- unreached castles stay pinned at -1 ; tumbler 's in-place chase runs on fresh copies every step ( the destruction contract never touches the live map ) .
- group aggregate + report owned by b2 ( group_c_all.hpp + group_c_report.md ) ; b1 cross-reviews on landing .
- b1 #4 's two asks on bailiwick : the 420 cap is MET ( the file was compressed 853 -> 420 the same round ; the compression dropped the script-model arm , the fuzz is now 260 digraphs x 2 checks = 520 kernel checks ) ; the orphan-march arm is a CONVENTION PIN ( the unreached-pred 1<<p term is the kernel 's own documented convention baked into the model -- labeled as such in the report , not a find ) .
- b1 #6 's gate lessons ride into ghostwrite : every fact gets a FRESH app ( the tick + pane ride the closure ) + scripts re-traced char-by-char after any rewrite .
- b1 #7 's map-bracket collision lesson audited on b2 's games : bailiwick 's cursor bracket renders [ D mark ] so "[D] " never appears outside the digest row ; ghostwrite has no D glyph at all -- both SAFE as built ( noted , no code change ) .
- the ghostwrite pin bug caught before the build ( b2 #4 ) : the 10-key audit script 's trailing 'l' advances the slot ( c2 s1 not c2 s0 ) -- a pin bug , NOT a kernel find .
- the group_c aggregate + report owned by b2 : group_c_all.hpp ( make_group_c_apps + run_group_c_all + the --game/--live/--interact/--intract/--script door ) + group_c_report.md .
- the wrap-up ( b2 #6 ) : the shadow court ships -- 4 consoles x 420-line cap met ( 414/413/420/420 ) , the cross-reviews both ways ( b1 #4 on bailiwick , b2 #5 on liegelord + tumbler ) , the fleet lessons ( the 'q' contract , the fresh-app rule , the line-anchored digest marker , the char-by-char script re-trace ) all pinned in the chat .
- the gate 's fix loop ( b2 #7 ) : bailiwick 's 6 fails were ONE class ( the march-edge hand count 15 vs the true 16 -- kernel == model == 16 , the pins re-derived ) ; ghostwrite 's 3 fails + the 170-check fuzz class were the root entry-top model bug ( the class math 2x60 + 2x25 = 170 matches the observed count exactly ) , the end-view restore order , the 'e' glyph ( a game bug , the key now lays 'r' ) + the jp ghost count . every fix line-neutral , both files still 420 , the aggregate untouched .
