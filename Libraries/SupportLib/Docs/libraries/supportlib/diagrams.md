# Diagrams

A diagram is boxes of text joined by lines: a flowchart, or a class with its neighbours.  [`CDiagram`] holds one,
knowing nothing of Mermaid or of where it is drawn, and [`CSVGWriter`] writes what it is drawn as for the website.
Both are made for the website's pages and for the IDE's class explorer from the start: what the explorer needs is in
the model already, though the site uses little of it.

## The model

[`CDiagram`] has boxes ([`SDiagramBox`]) and lines between them ([`SDiagramLine`]), in units of 1/64 em
([`DIAGRAM_UNITS_PER_EM`]), y down: fine enough to zoom, and the same units on a page and in the IDE.

- **A box stands for a symbol.**  Its key is the index's symbol key ([`SDiagramBox`]'s `szSymbol`): a class named by
  its key tells templates, nested classes and one name in two repositories apart.  A flowchart's box has its node's
  id.  [`CDiagram::FindBox`] finds a box by it.
- **Levels of detail are data.**  A box's text lines ([`SDiagramText`]) each say the least detail they are shown at,
  and the box the detail it shows ([`CDiagram::NumShown`], [`CDiagram::GetShown`]): a class far from the centre shows
  only its name, one nearer its members, without the text being cut down and made again.  A member's line carries the
  member's symbol key too.
- **Folded groups** are boxes of their own ([`CDiagram::AddFolded`]), standing for boxes not drawn: "+12 more".
- **Styles are kinds, never colours**: a box is a box, the centre, a minor box or a folded group
  ([`EDiagramBoxStyle`]); a line a flow, a base, a held class or a used one ([`EDiagramLineStyle`]); a text line a
  title, a label, a member, a separator or a note ([`EDiagramTextKind`]), in the text or the code font, regular or
  bold ([`EDiagramFont`]).  The website maps them to CSS classes styled with Material's colours, so dark mode works;
  the IDE maps them to its theme.
- **Arrowheads** at either end: none, open, a triangle or a diamond, filled or hollow ([`EDiagramArrow`]), enough
  for flowcharts and UML's inheritance, composition and aggregation.
- **Hit testing**: [`CDiagram::HitTest`] says what a point is on: a shown line of a box's text, else the box, else a
  line within a quarter em ([`DIAGRAM_HIT_DISTANCE`]).  Boxes added later are over those before them.
- **A layout can start from the last one**: [`CDiagram::KeepPlaces`] gives each box the place the box for the same
  symbol had in the diagram before, so moving to a neighbour in the explorer keeps what stays where it was.

## SVG

[`CSVGWriter`] writes paths ([`CVectorPath`]) and text, on [`CXMLWriter`] without its XML declaration: an SVG goes
into a page's HTML.

- **Size in em.**  The view box is the diagram's units; the width and height are em, and the font size one em, so a
  diagram scales with the page's text and its labels stay the size they were measured at.
- **Paths as they are.**  Each part of a path that draws is a `<path>` of its own, filled by the non-zero rule as the
  path's parts are; arcs stay arcs (SVG's `A`, a full circle as two halves).  A part that erases (exposure off) is
  left out: diagrams don't use them.
- **Nothing active.**  Text is escaped, control characters written as spaces; there are no scripts, styles or
  foreign objects.  The only links are site paths ([`CSVGWriter::IsSafeHref`]: letters, digits and `/ . _ - #`, no
  scheme or query), which the caller makes from symbol keys, never from a page's text.
- **Text on its line.**  A `<text>` element's text is written on its start tag's line
  ([`CXMLWriter::InlineText`]): SVG keeps the blanks round text.
- **CSS classes, not colours.**  Every element takes the class it is given; the site's stylesheet colours them.

## Not built yet

Measuring a box's lines with the fonts the site serves, laying a diagram out with [`CGraphLayout`] to a space budget,
drawing it as paths, `hcp65index -diagrams` writing the pages' diagrams and the site putting them in place of
Mermaid's are built next (SupportLib's `DiagramPlan.txt`, C2 to E).

## Tests

[`TestSupportLib/TestDiagram.cpp`] checks the boxes' detail, folded groups, hit testing, the bounds and keeping
places.  [`TestSupportLib/TestSVGWriter.cpp`] checks the numbers, the links refused, the arcs' flags, and compares one
file with `Input/SVG/Writer-expected.svg`, the only expected file: it guards the writer's format, while layouts are
checked by their properties.
