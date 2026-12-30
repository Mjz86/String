# dot.hpp -- 2 main-born entries
### directed_graph_to_dot_styled<version_v>  ( dot.hpp:44 )
- task: Renders a basic_forest_t directed graph as Graphviz dot text — header, style, node declarations, edge lines; for anyone who wants to eyeball a graph's structure.
- summary: One format() call emits `digraph {name} {{ ... }}`: the style line, one `label;` declaration per node over iota(node_count), and per node one `label -> label;` line per child, labels read as edge_name_array[+i]; constexpr noexcept, returns basic_str_t.
- contract: Input: edge_of_node_ a basic_forest_t whose per-node rows are the child lists; edge_name_array indexable at every node id — the requires-clause proves only `{ edge_name_array[+node_index] }`, so formattability errors surface deep inside format. Output: a basic_str_t whose text round-trips the node set and the edge multiset; inputs untouched; the result string is the only allocation.
- weaknesses: The R"RAW(...)RAW" literal bakes large whitespace runs into the output text; the requires-clause checks indexability, not formattability; one global style only — no per-node or per-edge attributes.

### directed_graph_to_dot<version_v>  ( dot.hpp:80 )
- task: Plain-face dot dump with numeric node labels — the one-call visualization of any basic_forest_t.
- summary: Delegates to the styled variant with std::views::iota(uintlen_t()) — the unbounded, O(1)-indexable iota — as the name array, forwarding name and style defaults.
- contract: Input: the forest contract of the styled variant; the iota name array supplies each node's index as its label. Output: identical digraph text with numeric labels.
- weaknesses: Numeric labels only — no name array; inherits every styled-variant limitation.
