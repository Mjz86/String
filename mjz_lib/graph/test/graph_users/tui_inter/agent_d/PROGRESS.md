agent_d COMPLETE -- all deliverables on disk, all gates run green.

projects ( one graph/opt family each , SYSTEMS-CONSOLE theme ):
  1. usage_linkops.hpp  -- LINKOPS  -- graph/opt/cut.hpp        ( Stoer-Wagner global min cut + Gomory-Hu tree/query )   : facts 32/32 , selffuzz 1317 checks 0 fail
  2. usage_gridflow.hpp -- GRIDFLOW -- graph/opt/flow.hpp        ( Dinic max flow + s-t min cut )                          : facts 33/33 , selffuzz 2100 checks 0 fail
  3. usage_depdoc.hpp   -- DEPDOC   -- graph/toposort_acyclic.hpp( Kahn order + waves , the self-loop disable trick )      : facts 37/37 , selffuzz 1500 checks 0 fail
  4. usage_busbank.hpp  -- BUSBANK  -- graph/opt/distances.hpp   ( Floyd all-pairs + BFS eccentricities )                 : facts 35/35 , selffuzz 1200 checks 0 fail
  aggregate agent_d_all.hpp: run_agent_d() exit 0 -- "4 projects ( linkops , gridflow , depdoc , busbank ) , all green" ( 137 facts , 6117 fuzz checks )

gates run live:
  - per-project standalone /tmp TUs ( absolute include , no -I ): facts (0) + selffuzz (0) each
  - scripted 24x80 audit TU ( independent byte checker ): all 4 projects ok , 3 frames each
  - two-TU ODR probe ( TU1 all four + aggregate , TU2 aggregate only ): LINKS CLEAN , exit 0
  - one host.run_piped pin per project ( linkops "3c" , gridflow "1un" , depdoc "5w" , busbank "kt" ): ok
  - >=3 different-scripts-different-frames pins per project: ok
  - warning-clean ( full 22-warning wall , -O3 -g -march=native ): g++ exit 0 ( 0 warnings from my code ) ; clang-19 exit 0 ( 0 warnings ) -- after one sign-cast fix in usage_depdoc.hpp
  - lib warnings ( never fixed ): g++ x2 memories.hpp:339:49 [-Warray-bounds=] ( verbatim in the report ) ; clang none

report: agent_d_report.md written ( per-project story + key map , verification block , lib warnings , weaknesses ).
