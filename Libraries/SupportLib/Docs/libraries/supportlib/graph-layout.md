# Graph Layout

[`CGraphLayout`] lays out a directed graph in layers, as a flowchart or a node graph is drawn: the nodes' sizes and
the edges go in, each node's position and each edge's line come out.  It knows nothing of what the nodes are or how
they are drawn.  It is the one copy of graph arranging in the libraries; anything that arranges boxes joined by
arrows uses it.

## Using it

[`CGraphLayout::AddNode`] adds a node of a width and height and returns its index; [`CGraphLayout::AddEdge`] adds an
edge from one node to another.  [`CGraphLayout::SetDirection`] says which way the layers go ([`GD_LeftToRight`],
[`GD_RightToLeft`], [`GD_TopToBottom`], [`GD_BottomToTop`]), [`CGraphLayout::SetGaps`] the gap between layers and
between a layer's nodes, and [`CGraphLayout::SetRanking`] how the layers are counted (below).
[`CGraphLayout::Layout`] then works it out:

- [`CGraphLayout::GetPosition`] is a node's top left, the layout's top left being 0, 0, and
  [`CGraphLayout::GetLayoutSize`] the size of the whole;
- [`CGraphLayout::GetLayer`] and [`CGraphLayout::GetOrder`] are its layer and where it is in it;
- an edge's line is [`CGraphLayout::NumEdgePoints`] points ([`CGraphLayout::GetEdgePoint`]): from the middle of its
  from node's side facing the next layer, straight across each layer it passes (a point either side of the layer), to
  the middle of its to node's side facing it: it bends only between layers, so it never cuts a corner of a node.  A
  line always goes from the edge's from node to its to node, so the arrowhead is drawn at its last point.  An edge
  from a node to itself has no points.

A layout can be done again after its settings change; adding a node or an edge clears what was worked out.

## How

The layout is the usual layered (Sugiyama) one, kept simple, for graphs of tens of nodes:

1. **Cycles.**  A depth first search from each node in the order they were added finds the edges that go back to a
   node still being searched from; those are laid out the other way ([`CGraphLayout::IsReversed`]).
2. **Layers.**  With [`GR_FromSources`] a node's layer is its longest path from a source, then each source is pulled
   on to the layer just before the nearest node it feeds, so a side input sits beside what it feeds instead of in
   the first layer with a long edge from it.  With [`GR_FromSinks`] the sinks are all in the last layer and a
   node's layer counts back by its longest path to one, as a node graph with one output wants.
3. **Dummies.**  An edge crossing layers gets a dummy node, no wider than a point, in each layer it passes, half a
   node gap from its neighbours.  A dummy is as thick as its layer, so the line crosses the layer straight and bends
   in the gaps either side; bent at the layer's middle it cut the corners of the nodes beside it (SupportLib's vector
   drawing flowchart did, 2026-12-18).
4. **Order.**  Sweeps down and up the layers sort each layer's nodes by the mean order of what they link to in the
   layer before (the barycentre heuristic, a stable sort); the order with the fewest crossings is kept
   ([`CGraphLayout::CountCrossings`]).  Four sweeps by default ([`CGraphLayout::SetSweeps`]).
5. **Positions.**  Each layer is as thick as its thickest node, the nodes centred in it.  Across the layers each
   layer's nodes are stacked in order, then, for eight rounds down and up, each node is put level with the middle of
   what it links to, pushed on past the node before it, and the layer moved as a whole so it is on average where its
   nodes wanted to be.  Dummies keep half the gap.
6. **Direction.**  The layers' axis and the axis across them are turned to the direction asked for.

Crossings are counted pair by pair and neighbours found by scanning the edges: fine for a flowchart or a node graph,
not for thousands of nodes.

## Tests

[`TestSupportLib/TestGraphLayout.cpp`] lays out a chain in each direction, a fan out and in, two edges that would
cross in the order they were added, a cycle with an edge to itself, the two rankings, and the compiler page's
flowchart (compiler/index.md): nothing crosses or overlaps and every source sits beside what it feeds.
