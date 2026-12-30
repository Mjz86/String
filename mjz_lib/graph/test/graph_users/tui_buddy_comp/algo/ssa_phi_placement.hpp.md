# ssa_phi_placement.hpp -- 6 main-born entries
### for_each_phi_blocks_of_var  ( ssa_phi_placement.hpp:35 )
- task: Per variable, the phi-block set (iterated DF of its write blocks with unpack blocks joined) delivered as sorted rows; the var-major phi-placement driver.
- summary: Per var: the plain (sorted) iterated-DF kernel writes the row in-place into one reused n-scratch with (write row, unpack row); the callback sees a span of the sorted members; the span is then re-filled with zeros (exact minimal clear). Returns the total (var, block) pair count.
- contract: Input: dominance_frontiers forest (n rows); write_blocks_of_var rows = write block ids (junk ids dropped by the kernel); unpack_blocks_of_var with node_count == the write forest's (asserted; an edgeless view make_edgeless_view_of or owning make_edgeless_graph fills the absent seat); phi_blocks_callback(var_index, span<block>) noexcept (requires-clause). Output: pair count; each span is valid only until the next callback.
- weaknesses: The callback's span is scratch -- copying it out is the caller's job; junk write ids silently drop (invisible omissions).

### for_each_phi_block_of_var  ( ssa_phi_placement.hpp:70 )
- task: Flat per-(var, block) stream for callers collecting pairs directly, without row storage.
- summary: Rides the callbacked iterated-DF kernel with one n-buffer shared across the whole var loop (the kernel's zero-out cleans it per row); each found member fires phi_block_callback(var, block) in discovery order (unpack blocks first, then frontier hits in walk order). Returns the pair count.
- contract: Input: forests as the plural face (aligned node counts asserted); phi_block_callback(var_index, block_index) noexcept (requires-clause). Output: pair count; callbacks in deterministic discovery order, unsorted.
- weaknesses: Stream order is discovery order, not the plural face's sorted rows -- order-sensitive consumers collect and sort.

### calculate_blocks_of_phis  ( ssa_phi_placement.hpp:102 )
- task: Materializes the var -> phi-blocks CSR; for consumers wanting a persistent forest instead of a stream.
- summary: Callback-to-CSR adapter: per var, push the row offset, then the callbacked kernel streams members straight into edges (discovery order in-row; NOT the sorted order of the plural face). Reserve heuristic node_count + DF edge count; one n-scratch for the whole loop.
- contract: Input: as the plural face (three forests, unpack aligned, junk ids drop). Output: traversal_result_t -- rows per var, members = phi blocks; in-row order is observable and differs from the sorted face.
- weaknesses: Reserve heuristic can under/over-shoot; the in-row order change is observable to order-sensitive consumers.

### calculate_phis_of_block  ( ssa_phi_placement.hpp:180 )
- task: Inverted face -- block -> vars rows, for block-major consumers (which vars need a phi at this block).
- summary: calculate_blocks_of_phis(...).make_inv(node_count): the block-indexed CSR.
- contract: Input: as calculate_blocks_of_phis (unpack forwards verbatim). Output: traversal_result_t with node_count rows indexed by block, members = var indices.
- weaknesses: The inversion is a full extra materialization (fresh CSR).

### calculate_blocks_of_phis_scc_condensed  ( ssa_phi_placement.hpp:132 )
- task: Condensed variant: SCC prepass once per DF graph, then per-var condensation walks -- cheaper row after row when DF rows share big components.
- summary: Canon SCC analysis of the DF forest once; ONE component-count buffer rides every row; per var the scc_condensed kernel walks (write row, unpack row) and each emitted component expands its member row (sccs.range()[scc]) into the CSR. Same member SET as the plain family, different in-row order.
- contract: Input: as the plain family (three forests, unpack aligned, junk ids drop). Output: traversal_result_t rows per var; the kernel's component count is discarded -- no pair count is returned.
- weaknesses: No pair count anywhere (the driver discards the kernel's count); in-row order differs from the plain family (observable); a one-shot call wastes the prepass.

### calculate_phis_of_block_scc_condensed  ( ssa_phi_placement.hpp:167 )
- task: Inverted condensed face -- block -> vars rows via the amortized driver.
- summary: calculate_blocks_of_phis_scc_condensed(...).make_inv(node_count): block-indexed CSR over the condensed driver.
- contract: Input: as the condensed driver (unpack forwards verbatim). Output: node_count rows indexed by block, members = var indices.
- weaknesses: Full extra inversion materialization.
