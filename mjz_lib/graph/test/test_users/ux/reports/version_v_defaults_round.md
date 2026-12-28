# UX report — the version_v-default round ( the author 's a700ac9 + e906867 asks )

The ask : " fix every non-defaulted version_v complaint in the graph headers ,
especially the opt header , also , see if you rate UX " ( the author 's own
commit messages : " try to reduce the complaints in UX ( about the graph lib ,
ESPECIALLY the opt header ) " ) . The vehicle : THE version_v LOTTERY ( the
UX round 's every-agent #1 pain , TODO.md 's own top item ) -- most algorithm
faces took the `version_t version_v` NTTP with NO default and NO deduction ,
so every first-time call had to spell `mjz::graph_ns::version_t{}` ( or
declare a local `ux_v` constant ) on every single call .

## The sweep ( what changed )

` = version_t{}` defaulted on **266 of the 317** non-defaulted `version_v`
seats across **53 headers** ( 22 root + 31 `opt/` ) , mechanically classified
and applied seat-by-seat :

| area | seats defaulted |
|---|---|
| root headers ( csr , dom , idf , loop , cd , scc , toposort , reach , color , ssa , ssa_destruct , search , the queries family , dijkstra , dot , optimize , base , algo , deps family , bijective ... ) | 120 |
| `opt/` headers ( liveness , vn , use_lists , route , bits , semicolor , matching , euler , biconnect , mst , distances , flow , cut , rmas , schedule , lcssa , pressure , hoist , lcm , shape , structure , sccp , ai , shrinkwrap , dependence , constraints , cfg , inv , layoutb , ssa_opt ... ) | 146 |

Rules the sweep had to obey ( each learned the hard way , each now a lesson ) :

- **The default rides the FIRST declaration only** -- a repeated identical
  default on a later re-declaration is a GCC hard error ( csr.hpp 's forward
  declarations now carry it , their definitions stay clean ) .
- **Out-of-line member restatements never carry it** ( the `basic_forest_t::
  make_inv` family , the `edge_id_t::with_pred/with_weight` twins ) -- the
  class 's own primary declaration owns the default ; a restatement with one
  is ill-formed .
- **Multi-param CLASS/ALIAS templates can only carry it when every following
  param has a default** ( the C++ trailing-default rule ) -- single-param
  result structs ( `vn_site_t` , `route_plan_t` , `dedup_worklist_t` ,
  `reachability_checker_t` , the `*_result_t` singletons ... ) and 1-param
  aliases got it ; the `<version_v, payload_t>` result structs
  ( `weighted_edge_id_t` , `gomory_hu_tree_t` , `max_flow_result_t` ,
  `minimum_feedback_arc_set_result_t` , `basic_forest_t` itself , the
  2-param aliases ... ) CANNOT -- that would need a payload default or a
  param reorder , both the author 's call .
- **`opt/apply.hpp` 's versioned twin stays explicit on purpose** : the
  unversioned twin is an abbreviated function template , so a defaulted
  version_v makes every bare `calculate_row_shifts(...)` call AMBIGUOUS ( the
  compile gate caught exactly this -- the sweep reverted that one seat ) .
  The twin keeps its explicit arg as the family-convention statement it was
  born to be .

The 51 honest skips , by reason : 23 class templates + 5 aliases with a
non-defaulted trailing param , 9 concepts ( lib-internal , never user-facing
spelling ) , 8 out-of-line member restatements , 5 re-declarations ( their
first declarations already carry the default ) , 1 dot.hpp internal variable
template .

## The proof ( the new 17th ux program )

`usage_version_v_plain.hpp` ( wired into ux_all.hpp ) calls one complained-about
face from THIRTEEN families -- csr / dom / idf / cd / scc / reach / color /
opt-liveness / opt-vn / opt-use_lists / opt-route / opt-bits / opt-semicolor --
with NO version spelling anywhere : plain calls on every function face , bare
`<>` on every defaulted class template . 15/15 checks pass , zero warnings ,
the two-TU ODR probe green . If any seat loses its default again , this TU
stops compiling -- the probe is the regression pin .

## The re-rating ( the version_v dimension , before -> after )

| family report | the round-0 complaint | after the sweep |
|---|---|---|
| loops.md ( P1 ) | no default on every face of both headers , `<ux_v>` spelled on every call | **resolved** -- plain calls |
| dominance.md ( P1 ) | no default on every dom/idf face ( 19 seats ) | **resolved** -- plain calls |
| ordering.md ( P1 ) | every algorithm template , "must write `<version_t{}>`" | **resolved** |
| queries.md | version_v first arg "( mostly ) no default" | **resolved** |
| ssa.md | "most faces have no default" | **resolved** |
| substrate.md ( pitfall 3 ) | make_forest_given_parents ' leading non-deducible non-defaulted param | **resolved** -- plain call pinned by the probe |
| traversal.md | "spelled explicitly on nearly every call" | **resolved** |
| color_misc.md | color.hpp faces non-defaulted | **resolved** -- greedy face plain-pinned |
| opt_analysis.md ( liveness ) | "NO default and nothing can deduce it" | **resolved** -- plain-pinned |
| opt_layout.md ( bits ) | "must pass `<ux_v>`" | **resolved** -- n_bits_v rides its own 64 default , fully plain |
| opt_control.md ( P7 ) | vn_site_t / vn_result_t / route_plan_t no default | **resolved** -- `vn_site_t<>` |
| opt_memory.md | dedup_worklist_t "no default here , unlike siblings" | **resolved** -- the whole family now uniform |
| opt_abstract.md ( constraints ) | no default AND dist_t non-deducible | **partial** -- the default landed , but a non-deducible TRAILING param still forces the positional `<version_t{}, int64_t>` spelling ( a param reorder or a dist_t default is the author 's call ) |
| opt_cfg.md / opt_analysis.md ( base.hpp ) | marks_t positioned after version_v , not deducible | **partial** -- same positional-bind residue , same author call |
| opt_cfg.md ( apply twin ) | the versioned twin only reachable via explicit arg | **kept by design** -- defaulting it makes bare calls ambiguous ( the twin IS the distinguisher ) |
| the result-struct families ( cut / flow / mst / rmas / stated_query / deps_query ... ) | `<version_v, payload_t>` spellings | **structural residue** -- the C++ trailing rule , unfixable without an API change |

Verdict : the version_v dimension drops from "every agent 's #1 pain ,
missable + invisible + repeated on every call" to **free at 266 of 317
seats , residue documented at the remaining 51** -- and every residue is a
C++ structural fact ( trailing rule , positional binding , concept rules ) ,
not a convention the author forgot to write down . The remaining UX costs the
round-0 reports named ( interval encodings , orientation derivations ,
out-param sizing ) are untouched -- those are contract problems , not
spelling problems .

## Gates ( this box , gcc-14 )

strict aggregate ( -Wall -Wextra -Wshadow -Wcast-align -Wformat=2 ... ) 0
errors / 0 warnings ; battery 15 suites / 0 failed ; users 6 programs / 0
failed ; **ux 17 programs / 0 failed** ( the probe included ) ; the two-TU
ODR probe green ; fuzz 150 iterations @ seed 20261219 = 895,255 checks / 0
fails ; the AES TU 300 iterations = 5,428 checks / 0 fails .
