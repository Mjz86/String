# the wonder fleet : agent_c -- THE TELEGRAPH SIGNAL OFFICE

four original TUI projects under tui_wonder_comp/agent_c/ , the theme
the messaging machinery : morse relays , cipher switchboards , multiplex
schedulers , error-correcting wires . every project = one usage_*.hpp
( MIT header , true relative includes 4 levels up , namespace
mjz::graph_ns::test_ns ) with run_<game>() ( pinned facts + a
deterministic LCG self-fuzz vs an independent brute oracle , 0 fails )
and tui_<game>_frame ( 12 frames , exactly 24 lines x 80 columns ,
pure ASCII ) , plus the aggregate agent_c_all.hpp /
run_agent_c_all(). the whole fleet compiles in ONE translation unit
0-warning under the strict gate line and runs green under MALLOC_CHECK_=3.

| # | the project | the story | facts | fuzz checks | frames |
|---|---|---|---|---|---|
| 1 | morserelay | the night relay cascade | 31 | 3,266 | 12 |
| 2 | switchyard | the cipher switchboard tracer | 18 | 2,018 | 12 |
| 3 | tickertape | the multiplex scheduler | 12 | 700 | 12 |
| 4 | sparewire | the storm and the strongholds | 10 | 520 | 12 |
| - | agent_c_all | the aggregate | 71 | 6,504 | 48 routed |

## 1 -- usage_morserelay.hpp : THE MORSE RELAY

the night cascade : one message down 12 relay stations , every station
one lattice word of the star header ( target << 3 | op ) : STATIC (
the impure noise floor ) , DOT ( adds ) , DASH ( mults ) , MIXED (
linear ) , REPEAT ( the copy ) , SWITCH ( the select ) , HARMONIC (
polynomial ) , GARBLE ( general pure function ). the relay handbook IS
def_t::join_op ( join(dot,dash) = mixed , a repeat joins into every
class , a copy of a const IS the const , the switchboard past the
trivial classes garbles ) and the arrival word IS
def_linear_analysis_result_t<>::make() over the 12-station board.
pinned seats : the criterion ( make_oracle == make , also on the
three-cycle board where one late DASH ride needs the full closure ) ,
the eager + sweep no-ops at the fixpoint , the copy-pass fixpoint ,
the echo loop folding to the dependent hum , the split cord answering
UNINIT , dominance_depth = my chain + 1 ( the virtual-root offset ) ,
total_nonconst_count = 10 , the join algebra ( 64 pairs vs my
expectation table , commutative , idempotent ) , the 256-cell
join_lattice fold , the byte_str HUD seat.
the fuzz : the 64-pair + 512-triple handbook sweep , then 150 random
cascade draws x ( my dom-set oracle's idoms + my in-place jacobi
classifier's words vs make() + the criterion + the PUBLIC
calculate_dominators_from_entries wiring + the depths + the no-ops +
the sweep/eager/staged counts ) -- 3,266 checks , 0 fails.

## 2 -- usage_switchyard.hpp : THE CIPHER SWITCHYARD

the night tracer walks a 9-socket board of patch cords back to the
source batteries : make_copy_targets() is the traced fold -- after the
pass no cord targets another cord ( the compression ruling pinned on
the 3-deep cord ladder , all pointing at BAT-A ) , the live TAP word's
target rides the chain to the source , get_def_alias is the tracer (
idempotent , every cord to its non-copy source ). the authority seat :
only the hot ( impure ) battery anchors the trace -- the cord off the
cold const battery folds to the dependent hum. the two-plug cord
answers UNINIT ( the 1-arg copy contract ). the count seat :
update_opeartions() == update_opeartion_oracle() == the staged op-diff
== 1 ( exactly SELX lifts select -> garble through the traced
subgraph ). the fuzz : 160 random cord boards x ( the brute words +
the criterion + the compression end-state + the trace laws + the
count seat + the no-ops ) -- 2,018 checks , 0 fails.

## 3 -- usage_tickertape.hpp : THE TICKER TAPE

the multiplex scheduler : 11 dispatches name their prerequisites and
calculate_acyclic_graph_topological_sort_events ( the callbacked Kahn
, all seven callbacks ridden : edge_found , node_found , node_entry ,
node_exit , edge_remove , wave_entry , wave_exit ) runs the tape in
waves -- each wave is one tick of the mux. pinned : the intake degrees
, the exact tape order , the five ticks , the slot partition , the
tape law ( prerequisites print strictly earlier ) , the mux fairness (
no slot needs itself ) , the tick = 1 + last-prereq-tick law ( COPY on
the 5-station critical wire ) , the jam law ( the rumor cycle + the
PRESS behind it = the kernel's -1 tail , my needs-a-cycle oracle
agrees ) , the sequenced twin ( wave numbers + the -1 tail in one
call ) , the degree-0 push witness , the slot-size sum.
the fuzz : 140 random boards ( DAGs and rumor graphs ) x ( my
queue-exact Kahn's order + tick count + slots + the jam law + the
two tape laws ) -- 700 checks , 0 fails.

## 4 -- usage_sparewire.hpp : THE SPARE WIRE

the storm is loose and the warden chalks the 11 wires of the 9-tower
night map : a wire whose towers sit in one stronghold (
calculate_strongly_connected_components_with_index ) is a RING wire ,
a wire between strongholds is a LONELY trunk. pinned : the partition (
my mutual-reachability closure agrees on all 81 pairs ) , the two
rings and three lone towers , the duplex law ( every ordered pair
inside a stronghold mutually reaches -- the error correction ) , the
spare law ( cutting ANY of the 6 ring wires still leaves the return
route : a simple path home never needs the outgoing wire ) , the
trunk law ( cutting BAST->DESK darkens the bastion side ) , the chain
law ( one cut : the roundhouse's 9 ordered pairs become the k(k+1)/2 =
6 of a chain ) , the condensation DAG in the kernel's own
reverse-topological row order.
the fuzz : 130 random wire maps x ( the partition agreement + the
index consistency + the duplex law + the return law + the row order )
-- 520 checks , 0 fails.

## the surfaces driven

- the star : ssa_linear_analysis.hpp -- make / make_oracle /
  make_copy_targets / update_opeartions / update_opeartion_oracle /
  update_all_copy_targets / analysis_of_def / dominance_depth /
  dominance_max_depth / total_nonconst_count / get_def_alias , and
  def_t's join_op / join_lattice / make_lattice / get_lattice , the
  word-class predicates and the dependants CSR ( projects 1 + 2 ).
- dom_dominators.hpp : calculate_dominators_from_entries with the
  impure-only entry set over the dependants CSR ( projects 1 + 2 ).
- toposort_acyclic.hpp : the seven-callback wave Kahn + the sequenced
  twin ( project 3 ).
- scc.hpp / scc_components.hpp :
  calculate_strongly_connected_components_with_index ( project 4 ).
- csr.hpp : make_basic_forest + traversal_result_t rows ( all four ).
- byte_str/formatting/format.hpp : the HUD seat ( project 1 ).

## the bug finds ( one documented quirk )

- def_t::join_lattice ( 1 << value_alias_op ) answers
  impure_or_constlike_op , NOT value_alias_op : the 256-cell fold
  starts its accumulator at impure and join ( impure , alias ) =
  impure per the const-role ruling , so the REPEAT singleton mask
  folds back to the floor. benign in practice ( the sweep never
  queries an alias word -- the is_alias gate in queries_by_floor ) ,
  and it looks intended ( the 19th ruling's " a copy of a const IS
  the const " ) , but a singleton mask folding to a different op than
  its own bit is at least a surprising face of the table -- pinned
  honestly as a morserelay fact rather than fuzzed around.
- no wrong-answer repros : my dom-set + jacobi oracles agreed with
  the linear-analysis kernel on all 310 random draws , the
  queue-exact Kahn on all 140 boards , the SCC partition on all 130
  wire maps.

## the one honest line

what I wondered about most : the criterion itself -- that the eager
per-def walk and the level-descending packed-lattice sweep land the
IDENTICAL words on cyclic draws still felt like luck to me until my
own jacobi oracle stopped agreeing by accident ( my first transcribe
of the diving_min depth floor missed that every arg of a visited def
is provably deeper than its idom , which is WHY the eager's initial
args never need the floor ) -- the dominance guard is the whole
reason one sweep closes a cycle.
