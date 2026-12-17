/*MIT License

Copyright (c) 2026 Mjz86

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/

#ifndef MJZ_SRC_OPT_base_FILE_
#define MJZ_SRC_OPT_base_FILE_
#include "../csr.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns::opt_ns {

// THE FAMILY. The optimization kernels, generic over index space --
// the graph_ns treatment applied to the compiler's own components
// (the founding rule: an ALGORITHM must not depend on the way any
// client works). Every family speaks the same conventions: uintlen_t
// ids, version_t-templated entry points, CSR rows and event streams
// as the only inputs, pure tables as the only outputs, MJZ_CX_FN
// noexcept, uintlen_t(-1) as NONE. The policies that drive the
// kernels (what is a root, what is eligible, what a transfer does)
// stay with the clients -- the std::sort-comparator rule: the
// algorithm is generic, the semantics is a callback.

inline constexpr uintlen_t none_v = uintlen_t(-1);

/* ===== the shared scoped dominator preorder ==============================
   THE MODEL: the scoped-table engines ( vn 's value numbering , mem '
   s store forwarding ) walk the dominator tree in preorder with a
   table whose entries die with their subtree: entering a block
   extends the table, leaving it restores the arena state the frame
   captured at entry. The walk is stated ONCE here -- the two files
   hand-rolled the same ( block , child cursor , marks ) frame stack
   twice ( the twin-frame finding ) . The client owns the table and
   its marks: capture_marks() snapshots the arena state at every
   frame push ( the root included ), on_enter(block) runs the block'
   s own scan once ( the first visit ), on_leave(block, marks)
   truncates the arenas back -- the marks travel by value inside the
   frame, so the subtree's own pushes cannot corrupt them. The
   dominator rows are the CSR children rows ( dominator_tree.range()
   ); a junk child ( out of range or none_v ) is skipped -- the
   family's junk rule.                                          */
template <version_t version_v = version_t{}, class marks_t, class DomRows,
          class FCapture, class FEnter, class FLeave>
MJZ_CX_FN void for_each_dom_scoped_block(const DomRows &dom_rows,
                                         FCapture &&capture_marks,
                                         FEnter &&on_enter,
                                         FLeave &&on_leave) noexcept requires
    requires(marks_t marks, uintlen_t block_index) {
  { capture_marks() }
  noexcept->std::same_as<marks_t>;
  { on_enter(+block_index) }
  noexcept;
  { on_leave(+block_index, marks) }
  noexcept;
}
{
  struct frame_t {
    uintlen_t block{};
    uintlen_t child_idx{};
    marks_t marks{};
  };
  const uintlen_t nb = uintlen_t(std::ranges::size(dom_rows));
  if (!nb)
    return;
  std::vector<frame_t> frames;
  frames.push_back({0, 0, capture_marks()});
  while (!frames.empty()) {
    frame_t &fr = frames.back();
    const uintlen_t b = fr.block;
    if (!fr.child_idx) // entering: the block's own scan, once
      on_enter(+b);
    const auto ch = dom_rows[b];
    if (fr.child_idx < uintlen_t(std::ranges::size(ch))) {
      const uintlen_t next = uintlen_t(ch[intlen_t(fr.child_idx++)]);
      if (next < nb) // junk child: skipped, never entered
        frames.push_back({next, 0, capture_marks()});
      continue;
    }
    // leaving b: its entries go out of scope
    on_leave(+b, fr.marks);
    frames.pop_back();
  }
}

};     // namespace mjz::graph_ns::opt_ns
#endif // MJZ_SRC_OPT_base_FILE_
