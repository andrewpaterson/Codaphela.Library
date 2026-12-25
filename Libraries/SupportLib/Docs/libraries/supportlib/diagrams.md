# Diagrams

A diagram is boxes of text joined by lines: a flowchart, or a class with its neighbours.  [`CDiagram`] holds one,
knowing nothing of Mermaid or of where it is drawn, and [`CSVGWriter`] writes what it is drawn as for the website.
Both are made for the website's pages and for the IDE's class explorer from the start: what the explorer needs is in
the model already, though the site uses little of it.

## Model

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
  ([`EDiagramBoxStyle`]), its border solid, dashed or dotted ([`EDiagramBorder`]); a line a flow, a base, a class
  held by pointer or by value, one used in declarations or only in bodies, an ancestor whose virtuals are overridden,
  or one a step further out ([`EDiagramLineStyle`]); a text line a title, a label, a member, a field (its type and
  name in two columns), a separator or a note ([`EDiagramTextKind`]), in the text or the code font, regular, bold or
  small, or the code font italic for what is abstract ([`EDiagramFont`]).  The website maps them to CSS classes
  styled with Material's colours, so dark mode works; the IDE maps them to its theme.
- **A line's label** is rows one above another, in a font of its own; a layout may place it
  ([`SDiagramLine`]'s `bLabelPlaced`), else it is at the line's middle.  A **key** ([`CDiagram::AddKey`]) lists
  what the lines mean, under the diagram where its layout puts it.  [`CDiagram::AddClassLinesKey`] adds the rows for a
  class diagram's lines, which the website's ring diagrams and the IDE's class explorer both show.
- **Arrowheads** at either end: none, open, a triangle or a diamond, filled or hollow ([`EDiagramArrow`]), enough
  for flowcharts and UML's inheritance, composition and aggregation.  Each is 13 pixels long at the site's 16 pixels
  an em ([`DIAGRAM_ARROW_LENGTH`]), flowcharts' and class diagrams' alike.
- **A class's box** ([`CDiagram::AddClassBox`]) is its annotation (`«interface»`, small), if it has one, and its
  name in the code font, bold, italic too if it is abstract; [`CDiagram::AddMember`] adds its fields and methods as
  written, a rule above the first and another between the fields and the methods (a method is a member with
  brackets, as Mermaid tells them apart).  A static member's text is underlined, as UML draws it
  ([`SDiagramText`]'s `bUnderline`, painted as the part [`DP_Underline`] in the text's colour).
- **Hit testing**: [`CDiagram::HitTest`] says what a point is on: a shown line of a box's text, else the box, else a
  line within a quarter em ([`DIAGRAM_HIT_DISTANCE`]).  Boxes added later are over those before them.
- **A layout can start from the last one**: [`CDiagram::KeepPlaces`] gives each box the place the box for the same
  symbol had in the diagram before, so moving to a neighbour in the explorer keeps what stays where it was.
  [`CDiagram::Copy`] copies a whole diagram, as WindowLib's rich view takes one a page's maker made.

## SVG

[`CSVGWriter`] writes paths ([`CVectorPath`]) and text, on [`CXMLWriter`] without its XML declaration: an SVG goes
into a page's HTML.

- **Size in em.**  The view box is the diagram's units; the width and height are em, and the font size one em, so a
  diagram scales with the page's text and its labels stay the size they were measured at.  The font size is on a
  group inside the `<svg>`, not on it: there it made the size's em its own 64, and the site's first build drew the
  compiler's flowchart at twice the page's text, shrunk to the column.
- **Paths as they are.**  Each part of a path that draws is a `<path>` of its own, filled by the non-zero rule as the
  path's parts are; arcs stay arcs (SVG's `A`, a full circle as two halves).  A part that erases (exposure off) is
  left out: diagrams don't use them.
- **Nothing active.**  Text is escaped, control characters written as spaces; there are no scripts, styles or
  foreign objects.  The only links are site paths ([`CSVGWriter::IsSafeHref`]: letters, digits and `/ . _ - #`, no
  scheme or query), which the caller makes from symbol keys, never from a page's text: a box's
  [`SDiagramBox::szLink`] puts it inside an `<a>`, and an unsafe one is left unlinked.
- **Text on its line.**  A `<text>` element's text is written on its start tag's line
  ([`CXMLWriter::InlineText`]): SVG keeps the blanks round text.
- **CSS classes, not colours.**  Every element takes the class it is given; the site's stylesheet colours them.

## Measuring

[`CDiagramFonts`] measures text with the fonts the site serves and the IDE draws with: Inter at weights 400 and 700,
JetBrains Mono NL Regular, Bold, Italic and Bold Italic ([`CDiagramFonts::LoadFolder`]).  A line's width is the sum
of its glyphs' advance widths at one em, with no kerning or ligatures: the site's stylesheet turns those off, so the
browser draws what was measured.  [`CDiagramFonts::Measure`] stacks each box's shown lines and sizes the box: its
widest line and [`DIAGRAM_PADDING_X`] each side.  The sizes ([`DIAGRAM_PADDING_X`], [`DIAGRAM_LAYER_GAP`],
[`DIAGRAM_RADIUS`] and the rest) are [`CRichDiagram`]'s too: it paints the same diagram, scaled.

## Laying out to a space budget

[`CDiagramLayout`] places a diagram with [`CGraphLayout`] in the space it has ([`SDiagramBudget`]): a width, a height
that is limited or free, a direction and whether it may turn.  The website is a column about 42 em wide
([`DIAGRAM_SITE_WIDTH`]) that scrolls down; the IDE's places differ.

- **The direction is chosen by shape.**  The direction wanted is tried first; if it doesn't fit and may turn, the
  one across ([`CDiagramLayout::GetTurned`]); if neither fits, the narrower.  The compiler's chain is left to right
  in a wide place, top to bottom on the site.
- **A layer too wide wraps.**  Top to bottom, a layer wider than the budget is split into rows in its order, each
  centred, a layer gap apart; layers that fit stay as the layout spaced them, centred if they stood out.  Every line
  is then routed again: down from its upper box's bottom, across in the channel above each row it passes to the gap
  in that row nearest its end, and down into its lower box's top.
- **Detail drops before anything shrinks.**  While it still doesn't fit, the least important box showing more than
  its name drops to its name and it is laid out again.  Only when nothing is left to drop does it stay too big: the
  website shrinks it to the column and enlarges it on a click.

A class diagram's lines (every line but a flowchart's) are routed again so each can be told apart
([`CDiagramLayout::RouteClassLines`]):

- **An end with something on it has a place of its own.**  A line's end with an arrowhead, or its labelled start,
  leaves or reaches the box at a place of its own, spread along the edge in the order of the boxes at the other
  ends; the other ends at that side of the box share one place, so lines with nothing to tell apart there join as
  one.  A box's owners' diamonds don't sit on one another.
- **A line crosses a channel at a height of its own**, those going right ranked by where they come down (the
  rightmost highest) and those going left the other way about, so two lines from one box don't cross; lines between
  the same two places share one height.  Lines down one gap in a row are side by side across it, unless they end at
  one place.
- **A label is beside its line's start**, at the box whose field or function it names, to the right of the line and
  clear of its arrowhead; it slides away from the box while it overlaps a box or a label before it.  A channel too
  short for its labels, arrowheads and heights pushes the rows below it down.

Not done yet: a flowchart's wrapped fan still shares the channels between rows, and its lines leave from the middle
of their boxes' sides (its pictures on the site stay as they were).

## Rings

The class explorer's and the class pages' diagrams are rings ([`CDiagramRingLayout`]).  The centre box is in the
middle, ring 1 on an ellipse round it and ring 2 beyond; each box's ring is in its `uiRing`.  The rules are the
prototype's (HCP65-IDE's `reports/Class explorer measurements/radial.py`), worked out class by class.

Ring 1 is packed round the ellipse by its boxes' sizes, from the top, then spread evenly.  The ellipse is wider than
tall, as names are.  Each ring 1 line's label slides along its line from six tenths of the way out, nearer and
further in turn, until it is clear of the boxes and the labels before it.  Only if a label has no clear spot does the
ellipse grow.

Each ring 2 box goes round the ring 1 box its line comes from.  It faces away from the centre first.  Then it is
turned, at most 100 degrees so it stays on that box's outer side, and moved further out.  It stops at the nearest spot
where it overlaps no box or label, covers no line, and its own line crosses none.

If no spot is clear, the box takes the spot crossing least, and the whole of ring 2 is placed again with the boxes
that cross first, keeping the order that crosses least.  If no spot is even clear of the boxes and labels, the box
faces straight away from the centre.  A big fan may keep a few crossings.

The key, if the diagram has one, goes under it all.

## Drawing

[`PaintDiagram`] walks a laid out diagram for a painter ([`CDiagramPainter`]), everything as filled paths made by
[`VectorShapes.h`], each named by what it is ([`EDiagramPart`]): lines first, boxes over them.
[`WriteDiagramSVG`]'s painter writes them with [`CSVGWriter`]; WindowLib's [`CRichDiagramDraw`] fills them on an
image, the text as its glyphs' outlines ([`CDiagramFonts::AddTextPath`]), so the IDE's preview and the website draw
the same shapes.  A box is its border (a rounded rectangle) with its inside over it, a rule for each separator and
its shown lines of text, baselines at the font's ascent.  A line stops short of a filled arrowhead, and a used class's
line is dashed as separate pieces, so the SVG needs no stroke styles.  Every element's class names its kind
(`diagram-box-centre`, `diagram-uses`, `diagram-member`, `diagram-code`, `diagram-bold`); the site's stylesheet
colours them.

## On the website

Each ```` ```mermaid ```` flowchart in a page is drawn by this code when the site is built, not by mermaid.js in the
reader's browser.  `hcp65index -diagrams` (HCP65-IDE's [`CPageDiagrams`]) reads the pages' flowcharts with
[`CMermaidFlowchart`], makes each a [`CDiagram`], lays it out to the column ([`DIAGRAM_SITE_WIDTH`], its direction
turned if it doesn't fit) and writes it as an SVG named by a hash of the block's text.  The site's
`tools/diagrams.py` formats each mermaid fence as the SVG with that hash, inline, inside a link GLightbox enlarges it
from; its stylesheet colours the classes with Material's colours and pins the text (no kerning, ligatures or optical
sizing) to what was measured.  A block's `accTitle:` line is the SVG's title, read by screen readers; without one the
heading above it is.  A mermaid block that isn't a flowchart of nodes and `-->` edges fails the build.

## Tests

- [`TestSupportLib/TestDiagram.cpp`] checks the boxes' detail, folded groups, hit testing, the bounds, keeping
  places and copying.
- [`TestSupportLib/TestSVGWriter.cpp`] checks the numbers, the links refused and the arcs' flags.  It compares one
  file with `Input/SVG/Writer-expected.svg`, the only expected file: it guards the writer's format, while layouts are
  checked by their properties.
- [`TestSupportLib/TestDiagramLayout.cpp`] checks those properties.  It lays out the compiler's flowchart in the
  site's column and in a wide place, twelve derived classes wrapped, and detail dropped least important first, and
  checks the lines' dashes and arrowheads.  No boxes overlap, no line passes through a box, the compiler's lines
  don't cross, and every shown line of text fits its box.
  Its class diagram is SupportLib's maps (DiagramPlan.txt's CSpriteMap example).  Each base and owner is above what
  it derives or holds, the class boxes have their compartments, every label is placed clear of the boxes and the
  other labels, and no two arrowheads are at one place.
- [`TestSupportLib/TestDiagramRings.cpp`] lays out the prototype's ten ring diagrams: CSpriteMap, CImage, CCPPIndex,
  CW65C816 and CTrueTypeFont, out and in (`Input/Diagrams/Rings.txt`, written by the prototype's `export_rings.py`).
  Every box is placed, no boxes or labels overlap, each label touches its own line, each ring 2 box is on its ring 1
  box's outer side, and the key is under it.  No more ring 2 lines cross than the prototype's 17.
- [`TestSupportLib/TestDiagramPaint.cpp`] checks the parts a painter is given and their order, a flowchart's label
  box, and the glyph outlines' place against the measured widths.
