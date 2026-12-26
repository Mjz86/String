# agent_e -- THE GREENHOUSE CONSERVATORY ( the tui_wonder_comp fleet )

the theme : the conservatory 's own growth engines -- the lattice trainer ,
the sap irrigation , the grafting compiler , the bloom almanac . every game
is an original arena pinned on the library 's OWN answers ( the sweep + the
oracle + the copy-targets twin + the reach checker + the clup fold ) ; the
judge TU runs all four headers in ONE translation unit .

| # | game | the surface exercised | facts | self-fuzz |
|---|------|-----------------------|-------|-----------|
| 1 | espalier | the lattice words as training wires : the whole 64-cell join wall pinned + the semilattice laws ( idem , comm , assoc over all 512 triples ) + the 256-cell presence table + the graft wire = the join identity + a 12-node wall ( 3 SEL cordons , the SUM/MUL splice climbing to SAGE , the dead CPY wire ) | 18 | 1200 |
| 2 | phloemfeed | reach.hpp 's reachability_checker_t::can_reach vs a hand per-source flood ( open + closed sap systems , 200 pairs x2 ) + search.hpp 's BFS wetting wave vs a hand BFS ( the two-springs fact ) | 12 | 13386 |
| 3 | graftbench | the copy-target face : make_copy_targets + get_def_alias -- the soil chain flattens to ONE hop ( the compression law ) , the two-stock rule -> UNINIT , the const stock -> the dependent-const bench , the wire-crossing chain flattens onto the WIRE | 15 | 8450 |
| 4 | bloomwheel | scc.hpp 's calculate_strongly_connected_components_with_index -- the seasonal wheel ( 3 clumps + the almanac numbers 2 2 2 2 1 1 1 0 ) + the reverse-topological order law + the clump law ( same clump iff mutual wet ) + the solo law | 11 | 16392 |

the discipline : the lattice games pin THE CRITERION ( make ==
make_oracle ) + the count agreement + the valves on every arena ; the
reach game pins the checker against the hand flood ; the scc game pins
the partition against the hand flood + the order law ; the self-fuzz
re-runs the faces on every LCG draw ( alias-seeded benches included ).

the frames : 12 distinct frames a game ( 24 lines x 80 columns each ,
audited through idx 0..15 ) -- the wall trained wire by wire , the sap
climbing level by level , the chain pressed flat round by round , the
bloom wheel turning through the twelve months.

## the surfaces

- ssa_linear_analysis.hpp ( the star ) : es_ + gb_ -- join_op /
  join_lattice / make / make_oracle / make_copy_targets /
  update_opeartions / update_opeartion_oracle / get_def_alias /
  dominance_depth.
- reach.hpp + search_breadth_first.hpp : ph_ --
  reachability_checker_t::can_reach +
  calculate_breadth_first_levels_and_parent.
- scc.hpp ( scc_components.hpp ) : bw_ --
  calculate_strongly_connected_components_with_index.

## the bug finds

none -- the reach oracle answered the hand flood on 43k+ pair checks ,
the criterion held on every draw , the compression laws held on every
alias-seeded bench. one quirk pinned ( not a bug , the library is the
referee ) : the join folds from the impure bottom , so the LONE presence
of the graft wire folds back to impure ( join_lattice ( 1 << CPY ) ==
impure ) although CPY is the join identity against every word -- the
lattice carries two quasi-identities ( the compost and the graft wire ) ,
which is also the thing i wondered about most : who exactly is the bottom
of this wall , and why does the fold seed there.
