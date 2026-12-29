# agent_c ( THE ESTATE KEEPER ) -- the lib post-mortem
## 1. THE EXPERIENCE
smooth : make_basic_forest(rows) eats a raw vector-of-vectors neighbor table , color_timeline eats any range of basic_index_range_t , and pair_t returns destructure -- spillway and glasshouse never touch csr internals .
smooth : gatehall 's whole kernel call is one line -- calculate_dominators_from_entry(keep , forest , forest.make_inv()) -- the returning overload exists and just works .
friction : mothlamp must pre-size three out-arrays ( the zero-init contract hides in a parameter name ) and hand bfs three swallow-all dummies ( [](auto&&...){} ) -- there is no self-allocating " just levels " face , unlike dominators .
friction : spillway had to decode that _waves returns a forest whose nodes ARE the waves -- get_toes_of(k) is wave k 's roster , node_count() the wave count , the cyclic never appear -- the header never says so ; i had to read the events core to be sure .
friction : callback protocols differ per kernel -- toposort 's seven callbacks return bool ( true = early exit ) , bfs 's three return void , dominators takes none ; uintlen_t(-1) means uncolored / unreachable / cycle-leftover depending on the file .
my own fresh read : the requires-clauses are the only real docs ( callback arity IS readable there -- good ) , but csr.hpp is playful-opaque ( "toes" = out-edges ; range() vs edge_range() vs index_range() near-synonyms ) , and every call site spells version_t{} though it is already the default -- nobody trusts the default .
the sharpest tell : each game also hand-rolled a no-lib oracle ( swl_peel , gh_model , ml_model_levels , gt_oracle ) to fuzz the kernel -- and mothlamp 's own 15-line bfs needs no dummies and no out-arrays : the independent model was easier to call than the lib .
## 2. FIX-BORN vs MAIN-BORN
fix-born : toposort_acyclic.hpp + color.hpp -- an events core under thin returning wrappers , requires-clauses spelling all seven callback arities , ranges woven through ( sort projections , the views pipeline in build_interference_undirected_graph , the packed_keys knob ) .
main-born : dom_dominators.hpp -- one monolithic lengauer-tarjan , a hand-rolled bump arena packed into the return vector ( 8n grown then shrunk to n ) , manual *(begin+intlen_t(i)) walking , _impl/_and_ranges leaking into public names , a deprecated scc-era sibling , 15 functions under 10 names .
in between : search_breadth_first.hpp -- concept gates ( mutable_index_range_c ) over an out-param design : a main-born core wearing fix-born clothes .
the games prove the split : the two clean call sites ( spillway , glasshouse ) ride the modern faces ; the two that grew adaptation layers ( mothlamp 's dummies , gatehall 's make_inv + overload picking ) ride the old ones .
## 3. MEMORY ACCESS
every step rebuilds the world : rows ( n little heap vectors -- 64 in mothlamp ) -> make_basic_forest ( a second pass , 2 allocs ) -> gatehall 's make_inv() ( another whole csr ) -> kernel scratch ( toposort 2n+1 , dominators 8n , color 4t ) , all fresh heap per call ; spillway and mothlamp even run the kernel twice a frame ( render + outcome / beat ) .
csr itself is the good half : two flat arrays , linear scans , lovely locality -- the cost is the road to csr , not csr .
game scale ( n<=64 , e<=200 , human key rate ) : microseconds a frame -- recompute-every-step was the right architecture and i would ship it again . honest verdict : fine .
what hurts at scale : the rows idiom is o(n) allocations before the algorithm starts ; make_inv rebuilds preds every call with no way to hand them back or keep them ; the arenas die with each call , so a 60fps or compiler-hot-loop caller pays pure allocator traffic while the algorithms themselves are linear .
the fixable irony : zero-copy paths already exist ( fill_basic_forest + basic_forest_sizes , the _callbacked builders ) but hide behind the convenient allocating ones -- api gravity pulls interactive users onto the slow path . discoverability , not machinery .
## 4. THE ONE ASK
give every kernel the dominators treatment : one documented , self-allocating , returning face ( a plain level-per-node vector , not a forest-of-waves to decode ) with optional callbacks and reusable scratch -- so no caller ever writes a dummy lambda or rebuilds make_inv twice .
