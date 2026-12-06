
#if __has_include("deps.hpp")
#include "deps.hpp"
#endif

#if __has_include("udeps.hpp")
#include "udeps.hpp"
#endif
#if __has_include("rdeps.hpp")
#include "rdeps.hpp"
#endif
#if __has_include("algo.hpp")
#include "algo.hpp"
#endif
#if __has_include("stated.hpp")
#include "stated.hpp"
#endif
#if __has_include("reach.hpp")
#include "reach.hpp"
#endif
#if __has_include("dot.hpp")
#include "dot.hpp"
#endif
#if __has_include("ssa_destruct.hpp")
#include "ssa_destruct.hpp"
#endif
#if __has_include("regalloc.hpp")
#include "regalloc.hpp"
#endif
#if __has_include("ssa.hpp")
#include "ssa.hpp"
#endif
#if __has_include("cd.hpp")
#include "cd.hpp"
#endif
//////////
// the following may contain  non-author syle and unvarified code, or suboptimal
// algorithms
/////////
#if __has_include("use_lists.hpp")
#include "use_lists.hpp"
#endif
#if __has_include("ssa_opt.hpp")
#include "ssa_opt.hpp"
#endif
#if __has_include("ssa_debug.hpp")
#include "ssa_debug.hpp"
#endif

#if __has_include("constraints.hpp")
#include "constraints.hpp"
#endif
#if __has_include("lcm.hpp")
#include "lcm.hpp"
#endif

#if __has_include("lcssa.hpp")
#include "lcssa.hpp"
#endif
#if __has_include("dependence.hpp")
#include "dependence.hpp"
#endif
#if __has_include("schedule.hpp")
#include "schedule.hpp"
#endif
#if __has_include("layout.hpp")
#include "layout.hpp"
#endif
#if __has_include("pressure.hpp")
#include "pressure.hpp"
#endif
#if __has_include("shrinkwrap.hpp")
#include "shrinkwrap.hpp"
#endif
#if __has_include("bits.hpp")
#include "bits.hpp"
#endif
// the ported families ( the graph algo set carried in from the
// minijzc generic tree , upgraded and fuzz-pinned here ) :
// flow / cut ( Dinic , the SSP min-cost flow on Dijkstra
// potentials , Stoer-Wagner , Gomory-Hu , max-cut , closure ) ,
// matching ( Hopcroft-Karp , Kuhn , Koenig , blossoms ) , mst
// ( Kruskal , Prim , Boruvka ) , biconnect ( bridges ,
// articulation , BCCs , k-cores ) , euler , distances ( Bellman-
// Ford , Floyd , DAG-SP , eccentricities ) , rmas ( the exact
// feedback arc set sweep , the bitset transitive reduction , the
// minimum equivalent arc set ) , the table-driven SSA rename
// tables ( the ssa_ns face folded INTO ssa.hpp -- the callback
// driven graph_ns face and the table face are one family now ) ,
// and the SSA destruction 's own split plan and split graph ( the
// edge-split faces folded INTO ssa_destruct.hpp beside its
// resolver and destroy_ssa -- the family was always here ) .
#if __has_include("ssa_rename.hpp")
#include "ssa_rename.hpp"
#endif
#if __has_include("flow.hpp")
#include "flow.hpp"
#endif
#if __has_include("cut.hpp")
#include "cut.hpp"
#endif
#if __has_include("matching.hpp")
#include "matching.hpp"
#endif
#if __has_include("mst.hpp")
#include "mst.hpp"
#endif
#if __has_include("biconnect.hpp")
#include "biconnect.hpp"
#endif
#if __has_include("euler.hpp")
#include "euler.hpp"
#endif
#if __has_include("distances.hpp")
#include "distances.hpp"
#endif
#if __has_include("rmas.hpp")
#include "rmas.hpp"
#endif
