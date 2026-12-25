#!/usr/bin/env python3
"""sweep_show.py -- the sweep-vs-eager slideshow ( the 3643e77 ask )

    " can u write a python script i can run on wsl , to merge a random
    graph with tunable levels of dominance-ness and back-edge-having ,
    in a slide show gui ? so i can see how the alogithm evolves the
    graph step by step "

STDLIB ONLY ( tkinter -- WSLg or any X server ) . the knobs :

    --nodes N        the node count ( default 14 -- keep it readable )
    --dominance D    0..1 -- the dominator-tree shape knob :
                     0 = the wide flat star ( everything reads the
                     shallow anchors , low dominance ) ,
                     1 = the deep chain-y tree ( high dominance ,
                     the staircase-like floors ) .
    --backedge B     0..1 -- the fraction of extra BACK edges ( the
                     reader reaching back up an ancestor -- the
                     natural loops , the cycles ) .
    --seed S         the draw 's seed ( 0 = time based )
    --selftest [I]   headless : I random draws across the knob grid ,
                     the mini-sweep 's words == the mini-eager 's
                     words on every draw ( the equivalence check ,
                     no GUI ) .

THE MODEL ( the faithful mini of update_opeartion_egare_sweep ) :

    the dep rows ( d reads its args ) -- the roots at depth 1 ,
    every node reads an OLDER node so the graph is always reachable ;
    the dominance over the flow ( the args feed the readers ) , the
    iterative dominator algorithm ; the word-target = the deepest
    common dominator of the args ( the dom-LCA , the floor 's
    parameter ) ; the join lattice = the bit-OR of the 3-bit op
    codes ( the library 's own bit lattice , the mini table ) .

THE SLIDES : the setup -- then per level ( max depth descending to 0 )
the ARRIVALS slide ( the class- ( L+1 ) nodes seed their masks -- the
not-yet-arrived args read the EMPTY byte ) , the DRAIN slide ( the
bit-gain relaxations over the users -- only the ARRIVED users gain ,
the ring closes the cycles ) , the QUERIES slide ( the floor-L defs
fold the presence into the words ) -- then the DONE slide ( the
words + the eager cross-check ) . the level line on the canvas is
THE CUT : above it the empty ( not-yet-arrived ) masks , below it the
joined region -- the eager 's own depth rule drawn live .

the keys : < / > the steps , space the PLAY button ( the 9e11e04 +
5503303 asks -- too many steps , the autoplay walks the slideshow ) ,
t the LABEL toggle ( the current word alone , + the original seed 's
name , none -- the big-crowd setting ) , r the fresh draw , q the
quit ; the sliders redraw on the next draw .

THE COLORS ( the 5503303 ask : " using graphviz colors we color the
things , natually joing the two things mixes the color " ) : every op
code carries the additive light of its bits -- add = red , mult =
green , linear ( add | mult ) = the YELLOW mix , poly = the cyan mix ,
general = the white of everything -- so the node fill SHOWS the join
law : the two arguing parents literally mix their lights into the
child 's fill when the query lands the joined word .
"""

import argparse
import random
import sys
import time

# ---------------------------------------------------------------- model

IMPURE = 0            # the barrier op ( the root 's own class )
OP_NAMES = {0: "impure", 1: "add", 2: "mult", 3: "linear",
            4: "alias", 5: "select", 6: "poly", 7: "general"}
LIVE_OPS = (1, 2, 5, 6)
# THE 8 COLORS ( the 9e11e04 + 5503303 asks : " using graphviz colors we
# color the things , natually joing the two things mixes the color " ) :
# the ADDITIVE mixing over the op code 's bits -- bit0 = the red light ,
# bit1 = the green light , bit2 = the blue light -- so the join ( the
# bit-OR ) IS the color mix : add ( 1 ) = red , mult ( 2 ) = green ,
# linear ( 3 ) = the red+green YELLOW , poly ( 6 ) = the cyan-y green-blue
# mix , general ( 7 ) = the white of everything . the pastel blend keeps
# the canvas readable while the mix law stays visible .
_OP_RGB = {0: (0.30, 0.30, 0.30), 1: (1.00, 0.00, 0.00),
           2: (0.00, 0.85, 0.00), 3: (1.00, 0.85, 0.00),
           4: (0.15, 0.25, 1.00), 5: (1.00, 0.30, 0.90),
           6: (0.00, 0.80, 0.95), 7: (0.95, 0.95, 0.95)}


def op_color(op, pastel=0.42, bg=(1, 1, 1)):
    """the node fill for an op code : the additive mix pasteled onto the
    background ( readable + the mix law intact )"""
    r, g, b = _OP_RGB.get(int(op) & 7, (0.5, 0.5, 0.5))
    out = tuple(p * pastel + c * (1 - pastel) for p, c in zip((r, g, b), bg))
    return "#%02x%02x%02x" % tuple(int(round(255 * c)) for c in out)


def join_op(a, b):
    """the mini join table : the bit-OR of the 3-bit codes ( the library
    's own lattice -- 1|2 = 3 linear , 2|6 = 6 poly absorbs mult )"""
    return a | b


class Draw:
    """one random def-graph with the tunable shape knobs"""

    def __init__(self, n, dominance, backedge, rng):
        self.n = n
        self.args = [[] for _ in range(n)]
        self.seeds = [0] * n
        self.seeds[0] = IMPURE                      # the ashhead
        for d in range(1, n):
            # the parent pick : the dominance knob biases the depth --
            # high dominance = attach deep ( long idom chains , the
            # staircase floors ) , low = attach shallow ( the flat star )
            pool = list(range(1, d)) or [0]
            weights = [(1.0 + a * (1.0 if dominance >= .5
                                    else 0.05)) for a in pool]
            parent = rng.choices(pool, weights=weights)[0]
            self.args[d].append(parent)
            # the second arg : the dom-LCA-ish join partner ( a cousin )
            if d > 3 and rng.random() < 0.35:
                self.args[d].append(rng.randrange(1, d))
            # the BACK edge : the reader reaches back up an ancestor
            # ( the natural loop , the cycle in the rows )
            if d > 2 and rng.random() < backedge:
                back = rng.randrange(1, d)
                if back not in self.args[d]:
                    self.args[d].append(back)
            self.seeds[d] = rng.choice(LIVE_OPS)

    # ---- the dominance over the flow ( the args feed the readers )

    def compute_dominance(self):
        """the set-based iterative dominators ( the classic CKK-lite ,
        n <= a few dozen ) : dom ( v ) = { v } U the intersection of
        the preds ' doms -- the root 0 is the flow 's single entry (
        every node reads an older node ) ; the idom = the deepest
        strict dominator ( the one with the largest dom-set )"""
        n = self.n
        preds = [[] for _ in range(n)]              # the flow preds
        for reader, row in enumerate(self.args):
            for arg in row:
                preds[reader].append(arg)
        allset = frozenset(range(n))
        dom = [allset] * n
        dom[0] = frozenset((0,))
        changed = True
        while changed:
            changed = False
            for v in range(1, n):
                inter = None
                for p in preds[v]:
                    inter = dom[p] if inter is None else (inter & dom[p])
                if inter is None:
                    inter = frozenset()
                new = inter | {v}
                if new != dom[v]:
                    dom[v] = new
                    changed = True
        idom = [0] * n
        for v in range(1, n):
            strict = [x for x in dom[v] if x != v]
            idom[v] = max(strict, key=lambda x: len(dom[x]))
        self.idom = idom
        depth = {0: 1}                              # the roots at depth 1

        def walk_depth(v):
            if v not in depth:
                depth[v] = walk_depth(idom[v]) + 1
            return depth[v]

        for v in range(n):
            walk_depth(v)
        self.depth = [depth[v] for v in range(n)]
        self.max_depth = max(self.depth)

    def dom_lca(self, a, b):
        while a != b:
            if self.depth[a] > self.depth[b]:
                a = self.idom[a]
            elif self.depth[b] > self.depth[a]:
                b = self.idom[b]
            else:                       # the equal-depth non-equal case
                a = self.idom[a]        # steps BOTH up ( the classic LCA )
                b = self.idom[b]
        return a

    def target_of(self, d):
        """the word-target : the deepest common dominator of the args
        ( the dom-LCA -- the floor 's parameter )"""
        if not self.args[d]:
            return None
        t = self.args[d][0]
        for a in self.args[d][1:]:
            t = self.dom_lca(t, a)
        return t


def make_draw(n, dominance, backedge, seed):
    rng = random.Random(seed)
    d = Draw(n, dominance, backedge, rng)
    d.compute_dominance()
    return d


# ------------------------------------------------------- the mini-sweep

class SweepRun:
    """the faithful mini of update_opeartion_egare_sweep -- the slides
    ride every phase ( the arrivals , the drain events , the queries )"""

    def __init__(self, draw):
        self.d = draw
        self.n = draw.n
        self.masks = [0] * self.n
        self.words = list(draw.seeds)
        self.arrived = [False] * self.n
        self.slides = []
        self.query_done = [False] * self.n
        self.cur_level = None

    def mask_of(self, v):
        return self.masks[v]

    def is_barrier(self, v):
        return self.d.seeds[v] == IMPURE

    def record(self, kind, lvl, title, detail):
        self.slides.append((kind, self.cur_level, title, detail,
                            list(self.masks), list(self.words),
                            list(self.arrived), list(self.query_done)))

    def run(self):
        d = self.d
        self.record("setup", None, "the draw",
                    "%d nodes , max depth %d ( the knobs : dominance / "
                    "back-edge )" % (self.n, d.max_depth))
        for lvl in range(d.max_depth, -1, -1):
            self.cur_level = lvl
            # ( 1 ) the ARRIVALS : the class- ( L+1 ) nodes seed
            arrivals = []
            for v in range(self.n):
                if d.depth[v] == lvl + 1 and not self.is_barrier(v):
                    m = 1 << d.seeds[v]
                    for a in d.args[v]:
                        m |= self.mask_of(a)     # the empty byte = 0
                    self.masks[v] = m
                    self.arrived[v] = True
                    arrivals.append(v)
            if arrivals:
                self.record("arrivals", lvl,
                            "level %d : the class-(%d) arrivals" % (lvl, lvl + 1),
                            "%s seed%s their masks ( own op | the args ' "
                            "current masks -- the not-yet-arrived read the "
                            "EMPTY byte )"
                            % (", ".join(map(str, arrivals)),
                               "s" if len(arrivals) > 1 else ""))
            # ( 2 ) the DRAIN : the bit-gain relaxations over the users
            events = []
            ring = list(arrivals)
            inring = set(ring)
            while ring:
                v = ring.pop(0)
                inring.discard(v)
                for user in range(self.n):
                    if v not in d.args[user]:
                        continue
                    if not self.arrived[user] or self.is_barrier(user):
                        continue                    # the empty mask IS the cut
                    gain = self.masks[v] & ~self.masks[user]
                    if not gain:
                        continue
                    self.masks[user] |= self.masks[v]
                    events.append((v, user, gain))
                    if user not in inring:
                        ring.append(user)
                        inring.add(user)
            if events:
                self.record("drain", lvl,
                            "level %d : the drain settles the bit-gains" % lvl,
                            "; ".join("%d -> %d (+%s)" %
                                      (v, u, fmt_bits(g)) for v, u, g in events))
            # ( 3 ) the QUERIES : the floor-L defs fold the presence
            queries = []
            for v in range(self.n):
                if self.query_done[v] or self.is_barrier(v):
                    continue
                t = d.target_of(v)
                floor = d.depth[t] if t is not None else 0
                if floor != lvl or d.depth[v] == 0:
                    continue
                presence = 1 << d.seeds[v]
                for a in d.args[v]:
                    presence |= self.mask_of(a)
                word = 0
                for bit in range(8):
                    if presence >> bit & 1:
                        word = join_op(word, bit)
                self.words[v] = word
                self.query_done[v] = True
                queries.append(v)
            if queries:
                self.record("queries", lvl,
                            "level %d : the floor-%d queries fold" % (lvl, lvl),
                            "%s -- the presence ( own seed | the args ' "
                            "settled masks ) joins into the words"
                            % ", ".join(map(str, queries)))
        self.cur_level = None
        ok = self.cross_check_eager()
        self.record("done", None,
                    "the done slide : the words + the eager cross-check",
                    "the words : %s -- the eager cross-check : %s"
                    % (fmt_words(self), "IDENTICAL" if ok else "DIVERGED"))
        return ok

    # ---- the mini-eager ( the driver 's valve + the depth cut )

    def cross_check_eager(self):
        """the Gauss-Seidel valve : the bounded repetition until the
        words stop moving -- the eager 's own driver shape"""
        d = self.d
        eager = list(d.seeds)
        for _ in range(2 * self.n + 8):
            moved = False
            for v in range(self.n):
                if self.is_barrier(v):
                    continue
                w = self.eager_walk_of(v, eager)
                if eager[v] != w:
                    eager[v] = w
                    moved = True
            if not moved:
                break
        return eager == self.words

    def eager_walk_of(self, v, words):
        d = self.d
        t = d.target_of(v)
        floor = d.depth[t] if t is not None else 0
        cur = d.seeds[v]
        once = {v}
        stack = [v]
        while stack:
            x = stack.pop()
            if x != v:
                cur = join_op(cur, words[x])
            for a in d.args[x]:
                if a in once or self.is_barrier(a) or d.depth[a] <= floor:
                    continue
                once.add(a)
                stack.append(a)
        return cur


def fmt_bits(m):
    return " ".join(OP_NAMES.get(b, str(b)) for b in range(8) if m >> b & 1)


def fmt_words(run):
    return " ".join("%d:%s" % (v, OP_NAMES.get(run.words[v], "?"))
                    for v in range(run.n))


# ------------------------------------------------------------ the GUI

def run_gui(args):
    try:
        import tkinter as tk
    except Exception as e:
        print("tkinter unavailable ( %s ) -- WSLg / an X server needed ; "
              "the --selftest lane runs headless" % e)
        return 1
    state = {"slide": 0, "playing": False, "after": None,
             "labels": 0}     # 0 = the current word , 1 = + the original ,
                              # 2 = none ( the 5503303 toggle )

    root = tk.Tk()
    root.title("sweep_show -- the level-descending arrival sweep")
    canvas = tk.Canvas(root, width=980, height=640, bg="white")
    canvas.pack(fill="both", expand=True)
    panel = tk.Frame(root)
    panel.pack(fill="x")

    def fresh_draw():
        state["draw"] = make_draw(args.nodes, dom_var.get() / 100.0,
                                  back_var.get() / 100.0,
                                  args.seed or int(time.time()))
        run = SweepRun(state["draw"])
        run.run()
        state["run"] = run
        state["slide"] = 0
        show()

    dom_var = tk.IntVar(value=int(args.dominance * 100))
    back_var = tk.IntVar(value=int(args.backedge * 100))
    tk.Label(panel, text="dominance-ness").pack(side="left")
    tk.Scale(panel, from_=0, to=100, variable=dom_var,
             orient="horizontal", length=180).pack(side="left")
    tk.Label(panel, text="back-edge-having").pack(side="left")
    tk.Scale(panel, from_=0, to=100, variable=back_var,
             orient="horizontal", length=180).pack(side="left")
    tk.Button(panel, text="redraw", command=fresh_draw).pack(side="left")
    lbl = tk.Label(panel, text="", font=("Helvetica", 10), anchor="w",
                   justify="left", wraplength=940)
    lbl.pack(side="left", fill="x", expand=True)

    def layout(draw):
        """the dominator-tree layout : y = the depth , x = the leaf
        order ( the post-order walk assigns the leaf slots then the
        parents take the middle of their kids )"""
        kids = [[] for _ in range(draw.n)]
        for v in range(1, draw.n):
            kids[draw.idom[v]].append(v)
        xs = {}
        leaf_i = [0]

        def place(v):
            if kids[v]:
                for c in kids[v]:
                    place(c)
                xs[v] = (xs[kids[v][0]] + xs[kids[v][-1]]) / 2
            else:
                xs[v] = 70 + leaf_i[0] * 8
                leaf_i[0] += 1

        place(0)
        # the affine rescale : the leaf slots stretch to the canvas width
        span = max(1.0, (leaf_i[0] - 1) * 8.0)
        for v in xs:
            xs[v] = 70 + (xs[v] - 70) * (840 / span)
        return {v: (xs[v], 40 + draw.depth[v] * 52) for v in range(draw.n)}

    def show():
        canvas.delete("all")
        run = state["run"]
        draw = state["draw"]
        kind, lvl, title, detail, masks, words, arrived, qdone = \
            run.slides[state["slide"]]
        pos = layout(draw)
        # the level cut line ( THE CUT -- the eager 's own depth rule )
        if lvl is not None:
            y = 40 + (lvl + 1) * 52
            canvas.create_line(20, y, 960, y, dash=(6, 4),
                               fill="#1565c0", width=2)
            canvas.create_text(930, y - 12, fill="#1565c0",
                               text="the level cut L=%d ( the eager 's floor "
                                     "rule -- above : empty masks )" % lvl,
                               font=("Helvetica", 8))
        # the dep edges ( the reader reads the arg ) -- the back edges red
        for reader, row in enumerate(draw.args):
            for arg in row:
                back = draw.depth[arg] >= draw.depth[reader]
                canvas.create_line(pos[arg][0], pos[arg][1],
                                   pos[reader][0], pos[reader][1],
                                   fill="#c62828" if back else "#999999",
                                   dash=(4, 3) if back else (),
                                   width=2 if back else 1)
        # the nodes : the fill = the op 's mixed color ( the join 's own
        # law -- the color mix ) , the labels ride the toggle
        for v in range(draw.n):
            x, y = pos[v]
            live = arrived[v]
            barrier = draw.seeds[v] == IMPURE
            fill = op_color(words[v]) if words[v] else (
                "#eeeeee" if barrier else "#ffffff")
            canvas.create_oval(x - 17, y - 17, x + 17, y + 17,
                               fill=fill, outline="#333333",
                               width=2 if qdone[v] else 1,
                               stipple="gray50" if barrier else "")
            canvas.create_text(x, y - 6, text=str(v),
                               font=("Helvetica", 9, "bold"))
            if state["labels"] == 2:
                pass                        # none : the ids alone
            elif state["labels"] == 0:
                canvas.create_text(x, y + 8, text=OP_NAMES.get(words[v], "?"),
                                   font=("Helvetica", 7), fill="#0d47a1")
            else:                           # both : the original + the current
                canvas.create_text(x, y + 6, text=OP_NAMES.get(words[v], "?"),
                                   font=("Helvetica", 7), fill="#0d47a1")
                if words[v] != draw.seeds[v]:
                    canvas.create_text(x + 2, y + 18,
                                      text="( was %s )"
                                           % OP_NAMES.get(draw.seeds[v], "?"),
                                      font=("Helvetica", 6), fill="#777777")
            if masks[v] and state["labels"] != 2:
                canvas.create_text(x + 20, y + 20,
                                   text="[%s]" % fmt_bits(masks[v]),
                                   font=("Helvetica", 7), fill="#2e7d32",
                                   anchor="w")
        canvas.create_text(20, 14, anchor="w", font=("Helvetica", 12, "bold"),
                            text="slide %d/%d : %s"
                                 % (state["slide"] + 1, len(run.slides), title))
        canvas.create_text(20, 30, anchor="w", font=("Helvetica", 9),
                            fill="#444444", text=detail)
        lbl.config(text=detail)

    def step(delta):
        state["slide"] = max(0, min(len(state["run"].slides) - 1,
                                    state["slide"] + delta))
        show()

    def toggle_labels():
        state["labels"] = (state["labels"] + 1) % 3
        show()

    def play():
        if state["playing"]:
            state["playing"] = False
            if state["after"]:
                root.after_cancel(state["after"])
        else:
            state["playing"] = True

            def tick():
                if not state["playing"]:
                    return
                if state["slide"] < len(state["run"].slides) - 1:
                    step(1)
                    state["after"] = root.after(650, tick)
                else:
                    state["playing"] = False
            state["after"] = root.after(650, tick)

    tk.Button(panel, text="<", command=lambda: step(-1)).pack(side="left")
    tk.Button(panel, text=">", command=lambda: step(1)).pack(side="left")
    tk.Button(panel, text="play", command=play).pack(side="left")
    tk.Button(panel, text="labels", command=toggle_labels).pack(side="left")
    root.bind("<Left>", lambda e: step(-1))
    root.bind("<Right>", lambda e: step(1))
    root.bind("space", lambda e: play())
    root.bind("t", lambda e: toggle_labels())
    root.bind("r", lambda e: fresh_draw())
    root.bind("q", lambda e: root.destroy())
    fresh_draw()
    root.mainloop()
    return 0


# ------------------------------------------------------------ the selftest

def run_selftest(iters):
    fails = 0
    checks = 0
    grid = [(d, b) for d in (0.05, 0.3, 0.6, 0.95)
            for b in (0.0, 0.15, 0.4)]
    for i in range(iters):
        dom, back = grid[i % len(grid)]
        n = random.Random(i * 7919).randrange(6, 26)
        d = make_draw(n, dom, back, i * 104729 + 11)
        run = SweepRun(d)
        ok = run.run()
        checks += 1
        if not ok:
            fails += 1
            print("DIVERGED : nodes=%d dominance=%.2f backedge=%.2f seed=%d"
                  % (n, dom, back, i))
    print("selftest : %d draws ( the knob grid x the sizes ) , %d checks , "
          "%d divergences -- the mini-sweep words == the mini-eager words"
          % (iters, checks, fails))
    return 1 if fails else 0


def main(argv):
    p = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    p.add_argument("--nodes", type=int, default=32)
    p.add_argument("--dominance", type=float, default=0.6)
    p.add_argument("--backedge", type=float, default=0.2)
    p.add_argument("--seed", type=int, default=0)
    p.add_argument("--selftest", type=int, nargs="?", const=120,
                   default=None)
    args = p.parse_args(argv)
    if args.selftest is not None:
        return run_selftest(args.selftest)
    return run_gui(args)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
