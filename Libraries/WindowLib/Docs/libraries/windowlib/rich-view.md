# Rich View

[`CRichView`] shows a formatted page, read only: headings; paragraphs with bold, italic, code and links; lists;
tables; code blocks; quotes; admonitions; collapsibles; pictures; rules; and diagrams.  It is what the IDE's Markdown
preview draws with.  The view doesn't read Markdown: it shows a [`CRichDocument`], a tree of [`CRichBlock`]s that
whatever reads the page builds (the IDE converts IndexLib's Markdown parse into one).

## Document

A [`CRichBlock`] has a kind ([`ERichBlockKind`]), the source lines it was made from (first and last, -1 for none) and,
by kind, its text, children and details:

- a paragraph, heading (its level 1 to 6), table cell (its column span as the level) or image (its path as the title,
  its alternative text as the text) has text in runs ([`SRichRun`]): a run's style is any of RRS_Bold,
  RRS_Italic, RRS_Code and RRS_Superscript, with a link (an index into the document's link targets,
  [`CRichDocument::AddLink`]) and a colour of its own ([`CRichBlock::AddColouredText`]);
- a list (its start number as the level, 0 for bullets) has items, and an item, a quote, an admonition ([`RBK_Box`],
  its kind and title) and a collapsible ([`RBK_Collapsible`], open or closed) have blocks;
- a table has rows, a heading row marked, and rows have cells;
- a code block has its text, its language as the title and colours over ranges of it ([`CRichBlock::AddColour`]);
- a diagram has nodes (an id and a label, a line feed between its lines), edges and a direction ([`EGraphDirection`]),
  or a diagram model its maker made whole, as a class diagram is ([`CRichBlock::AddDiagram`]); one with neither is
  its source text.

[`CRichBlock::Equals`] says whether two blocks show the same, whatever their lines and whether a collapsible is open.

## Layout

The view is a [`CFillContainer`] of a background and a [`CScrollPane`] holding a grid, the body, of the blocks one
under another.  The body is sized by its content ([`CContainer::SetSizedByContent`]) and fitted to the view's width,
so the text wraps to it and the page scrolls down.  Each block is made from existing components:

- text is a read only, word wrapped [`CTextArea`] in the block's style, its runs as spans: a code run in the code
  family ([`STextStyleOverride::SetFamily`]) on a background, a link in the link colour.  A heading is bold, at the
  family's size times 1.9, 1.5, 1.25, 1.1, 1.0 or 0.9;
- a list is a grid of markers and items, a bullet ("•", "◦" in a nested list, "*" and "-" if the font hasn't them) or
  the item's number;
- a table is a grid, a column weighted by its longest text so the columns share the width as their text needs it.
  A column of short text (20 characters or fewer) is unweighted and its text unwrapped, as wide as its text; a table
  of only those is as wide as its columns.  The heading row is bold on a background, with a rule under each row;
- a code block is an unwrapped, tiled [`CTextArea`] in the code family, in a [`CScrollPane`] that scrolls sideways
  only, on a background;
- a quote is its blocks beside a bar; an admonition its title and blocks beside a bar on a background; a collapsible
  the same, its title an arrow ("▸", "▾"; "+", "-") and its blocks shown only while it is open;
- a picture is a [`CCanvas`] drawing the file ([`ReadImage`]), its alternative text in italics if it can't be read;
- a rule is a one pixel canvas; a diagram is a flowchart (below), or its source as a code block if it has no nodes
  and no model.

The colours ([`SRichViewColours`]) come from the window's theme until they are set ([`CRichView::SetColours`]): the
editor's background, text, bright headings and accent links.

## Flowcharts

A diagram is drawn by a [`CRichDiagram`], in a [`CScrollPane`] that scrolls sideways when it is wider than the
view, as the website draws it: the preview and the page match box for box.

The flowchart holds SupportLib's diagram model ([Diagrams](../supportlib/diagrams.md)).  Each node is a box of its
label's lines ([`CDiagram::AddLabelBox`]), and each edge a flow line with a filled arrowhead.  It is laid out by
[`CDiagramLayout`] to the site's column ([`SDiagramBudget::InitSite`]), and turned top to bottom if it doesn't fit
left to right.  A block's own model, a class diagram's, is copied in ([`CDiagram::Copy`]) and laid out as it is,
bases above, never turned.  The diagram is measured with the site's fonts, which the view is given
([`CRichView::SetDiagramFonts`]; the IDE loads them from its `Resources`).

A [`CCanvas`] with a [`CRichDiagramDraw`] paints it with [`PaintDiagram`], the walk the SVG writer makes.  Each path
is filled in its part's colour, scaled from the diagram's units to the page's text size (an em is the text's pixel
size), and the text is drawn as its glyphs' outlines ([`CDiagramFonts::AddTextPath`]).

The colours are the theme's, each where the site's stylesheet has its own ([`SRichViewColours`]):

- boxes are the panel colour, and borders the accent;
- lines are the text colour;
- the centre box is the selection colour;
- a minor border is the dim text;
- a folded group is the editor's colour.

A view with no diagram fonts shows a diagram's source.

A diagram can be laid out by whatever fills it, as the HCP65 IDE's class diagram popup lays out a ring diagram with
[`CDiagramRingLayout`].  [`CRichDiagram::Placed`] then says it is placed, so it isn't laid out again until it changes.
The draw finds what a point in pixels hits ([`CRichDiagramDraw::HitTest`]), for a diagram that is pressed on.
[`CRichDiagram::Select`] draws a selected box round.  Given a hover colour ([`CRichDiagram::SetHoverColour`]) the
diagram is found under the pointer as a whole, not its canvas, and draws the box under the pointer round, under the
selected one.

Both outlines ask the window to paint when they change ([`CComponent::Invalidate`]).  The draw only throws away
its picture ([`CCelCanvasDraw::Repaint`]), and a pointer moving within one component paints nothing by itself.

[`CRichDiagram::SetPadding`] puts pixels of the diagram's background round it, so a box at the edge has room for its
outline and the diagram has space round it in whatever holds it.

### Sliding to a new diagram

Given a slide time ([`CRichDiagram::SetSlideTime`]), a diagram its maker replaces slides to the new one, so its reader
keeps their place.  The maker calls [`CRichDiagram::StartSlide`] before changing the diagram: the draw keeps a copy of
it, and where its canvas was in the window ([`CRichDiagramDraw::StartSlide`]).  [`CRichDiagram::Placed`] starts the
slide, posting a step to the window every 15 milliseconds until its time is up ([`CWindow::PostAfter`]).

- A box in both diagrams, matched by its symbol, moves from where it was in the window to its new place, eased in and
  out ([`CRichDiagramDraw::PaintSlide`]).  It is painted with its new text all the way.
- A box only in the old diagram fades out, and one only in the new fades in: its colours are mixed with the
  background.
- The old lines and their labels fade out over the first four tenths of the slide, and the new ones in over the last
  four.  Lines aren't moved with their boxes: the layout's routes would cross the boxes on the way.
- While it slides the canvas is as big as both pictures, the new one centred in it, so the old boxes aren't cut off
  where the new picture is smaller.  The box under the pointer and the selected one aren't drawn round until it ends.

The layout itself is left alone: what keeps the reader's place is the movement, not where the new layout puts the
boxes.  [`CRichDiagram::FinishSlide`] ends a slide at once, as starting another does.

Until the diagram model, the flowchart was a box for each label of read only [`CTextArea`]s placed by
[`CGraphLayout`] directly: its boxes were not the page's.  WindowLib's node editor ([`CNodeEditor`]) was the other way
to draw them: it was left for what it is, an editor (boxes with sockets, dragging, panning, a [`CNodeBox`] object for
each).

## Links and selection

Each text area with a link has plain links ([`CTextArea::SetPlainLinks`]): a press and release without a drag on a
character calls its link event, as a link in a page is followed, while a drag still selects.  The link's text is a
link range ([`CTextArea::AddLinkRange`]), so the pointer is a hand over it.  The view finds the run pressed and calls
its own link event ([`CRichView::GetLinkEvent`]) with the run's target; what a target means is the owner's.  The right
button on a link opens the owner's link menu, if it has given one ([`CRichView::SetLinkMenu`]), whose items ask for the
link's target ([`CRichView::GetMenuLink`]); beside a link the press goes on to the window's text menu.  A press
on a collapsible's title opens or closes it, and the view is made again at the next tick ([`CWindow::Post`]), as the
press came from a text area that making the view again takes away.

Text is selected and copied within one block, each text area having its own selection.

## Showing a document again

[`CRichView::SetDocument`] takes the document and owns it.  A document that [`CRichDocument::Equals`] the one shown, as
after an edit that only moved lines, gives that one its lines and is killed: nothing is made again, the view stays
scrolled where it was and collapsibles stay as the reader left them.  Any other is made again, scrolled where the
last was.

## Source lines

Each block made into a component is a place: the block, its component and its depth.  [`CRichView::FindLineY`] is
the height in the body a source line is at, within the innermost place whose lines include it, by its share of the
block's lines; a line no block was made from (a blank line) is at the next block's top.
[`CRichView::FindLineAtY`] is the reverse, and [`CRichView::ScrollToLine`] and [`CRichView::GetTopLine`] use them to
keep a source editor and the view scrolled together.

## Tests

[`TestWindowLib/TestRichView.cpp`] lays out a page of every kind of block at two widths and checks that each block's
line maps to its height and back and that a narrower view wraps; it also checks scrolling to a line, a plain click on
a link, a drag that selects instead, opening a collapsible, a document shown again and the compiler page's flowchart
(turned top to bottom to fit the site's column, each box's text painted inside it, its source without the fonts).
With `RICH_VIEW_PICTURE` or `RICH_VIEW_FLOWCHART_PICTURE` set to a file name in the environment, the test saves the
page or the flowchart there as a picture to look at.
[`TestWindowLib/TestTextAreaEdit.cpp`] checks plain links and link ranges in a text area.
