## [`CGeometryMap`]

A map of coloured shapes, such as the lines under text or a circuit's wires.
A text area has three, which its [`CMaps`] draws: its backgrounds under the selection, its selection under the text,
and the lines along its text over it ([`CTextAreaLayout::GetGeometryMap`]); and [`CMapFontDraw`] adds the underlines
and strikeouts [`CTextLayout`] gives it to one.  LogiCim draws its circuits' wires, junctions and component shapes in
them, and its grid as tiles.  The commands ([`SGeometryCommand`]) are plain data, not objects, so a map can hold many.
A polygon's or polyline's points are kept in one array for the whole map, each command naming its run of them.

Each command keeps its bounds, in map pixels, from when it was added.  Drawing walks the commands in the order they
were added and skips each whose bounds miss the part being drawn.  A rectangle is filled pixel by pixel; a line,
circle, polygon or polyline is made into a path ([`CVectorPath`]) and rasterised ([`CVectorRasteriser`]), so its edges
are anti-aliased.  Points are pixel centres: a whole number is the middle of a pixel.

A shape is blended onto the viewport the way a translucent cel is: its colour is blended with what is there by its
alpha, and where the viewport has opacity the shape is added to it.  On a transparent canvas, cleared to nothing, that
leaves premultiplied pixels like a cel's.  When the viewport's colours (and opacity) are bytes they are blended in
place; otherwise through an accessor, which costs two virtual calls a pixel ([`SGeometryPixels`]).

A geometry map draws cels too: a sprite is blitted over what is there and a tile copied over it.  It does that from
the cel's pixels itself, without blitters, so it isn't a block map, has no cache, and ignores bEnsureBlitters.  A
cel's image must have pixels, of byte colours (and a sprite byte opacity): one that hasn't isn't drawn, and the draw
logs an error and fails.  The map holds each cel its sprites and tiles draw, once however many draw it
([`CGeometryMap::maCels`]), so a cel lasts at least as long as a map drawing it does and the commands stay plain data,
naming their cel by its index.  Geometry maps are saved with their cels, which are objects, and their commands and
points, which [`CGeometryMap::Save`] writes itself.  [`CGeometryMap::Load`] checks that each sprite and tile names a
cel the map has and each command's points are in the map's points, and fails, logging it, if not.

### [`CGeometryMap::masCommands`]

The shapes, in the order they were added and are drawn.

### [`CGeometryMap::masPoints`]

The points of every polygon and polyline, each command's run of them from its [`SGeometryCommand::uiFirstPoint`].

### [`CGeometryMap::maCels`]

Each cel a sprite or tile draws, once, in the order first added; a command names its cel by its index here
([`SGeometryCommand::uiCel`]).

### [`CGeometryMap::mcCelIndices`]

A cel's index in [`CGeometryMap::maCels`], by the cel's [`OIndex`], so a cel drawn again isn't added again.  It is
keyed by the index rather than the cel's address because a cel loaded from a database can be a hollow until it is
used, and a hollow and the cel it becomes have one index.  It isn't saved: the first cel added after loading makes it
again ([`AddImageCel`]).

### [`CGeometryMap::mpViewport`]

The image the map draws onto, given by [`CGeometryMap::SetViewport`].

### [`CGeometryMap::Init`]

Initialises the map as [`CBaseMap::Init`] does, marking it active, then empties its commands, points, cels and cel
lookup.  It has no viewport until it is given one: [`CMaps`] gives it when the map is added ([`CMaps::AddMap`]) and at
each [`CMaps::SetCacheAndViewport`].

### [`CGeometryMap::Clear`]

Takes out every shape and point, and lets go of the cels.  The viewport is kept.

### [`CGeometryMap::AddRectangle`]

Adds a rectangle filled with sColour, its top left pixel at iLeft, iTop.  It isn't anti-aliased: its edges lie
on pixel edges.  Nothing is added if iWidth or iHeight isn't more than nought.

### [`CGeometryMap::AddDots`]

Adds a rectangle filled as a row of dots, which is how a dotted line is drawn: from its left edge iDot pixels are
filled with sColour, the next iGap pixels are left, and so on across iWidth, the last dot cut off at the right edge.
It isn't anti-aliased.  Nothing is added if iWidth, iHeight or iDot isn't more than nought, or iGap is less than
nought.

### [`CGeometryMap::AddLine`]

Adds a line from fX0, fY0 to fX1, fY1, fThickness wide, centred on the line, its ends capped as eCap says (square by
default).  A square or round capped line with no length is a dot; a butt capped one, or one with no thickness, isn't
added.

### [`CGeometryMap::AddCircle`]

Adds the outline of a circle centred on x, y, fThickness wide and centred on fRadius.  An outline thicker than the
circle is wide fills it.  One with no thickness or a negative radius isn't added.

### [`CGeometryMap::AddFilledCircle`]

Adds a filled circle centred on x, y, such as the junction where traces meet.  One with no radius, or a negative one,
isn't added.

### [`CGeometryMap::AddPolygon`]

Adds a polygon of the uiNumPoints points, filled with the non-zero rule, so it may wind either way, and copies the
points.
One of fewer than three points isn't added.

### [`CGeometryMap::AddPolyline`]

Adds a line through the uiNumPoints points, fThickness wide, with mitred joins (bevelled past a mitre limit of ten, as
Java's BasicStroke).  A closed one joins its last point back to its first; an open one has square caps.  The points
are copied, and the line's bounds come from the stroke, as a mitre reaches further than the thickness.  One of no
points or no thickness isn't added.

### [`CGeometryMap::AddSprite`]

Adds a sprite command for pcSprite, a cel of premultiplied colours and opacity, its image rectangle at x, y moved by
the cel's top left offset, as a sprite map would place it; [`CGeometryMap::BlitSprite`] blits it over what is there.
The map holds the cel ([`CGeometryMap::IndexOfCel`]).  pcSprite mustn't be NULL.

### [`CGeometryMap::AddTile`]

Adds a tile command for pcTile, a cel that covers what is under it, placed as [`CGeometryMap::AddSprite`] places a
sprite; [`CGeometryMap::BlitTile`] copies it over what is under it.  The map holds the cel.  pcTile mustn't be NULL.

### [`CGeometryMap::GetBounds`]

The rectangle holding every shape's bounds, right and bottom exclusive: it holds every pixel any shape touches, and
may hold more (a line's bounds allow for its caps whatever their direction).

- Returns: false, pcBounds untouched, if the map has no shapes.

### [`CGeometryMap::AppendKey`]

Appends each command's fields that decide what it draws, and its points, to pauiKey: maps with the same key draw the
same pixels.  Padding isn't included.  A sprite's or tile's cel is its address, not its pixels.
[`CComponentSpriteCache::FindOrMakeSprite`] keys the sprites LogiCim draws components into by it, so a component
whose shapes are drawn the same again reuses its sprite.

### [`CGeometryMap::GetPoint`]

The point at uiIndex in the map's points: a polygon's or polyline's are from its command's uiFirstPoint on.

### [`CGeometryMap::NumCommands`]

How many shapes the map has.

### [`CGeometryMap::GetCommand`]

The shape at uiIndex, in the order added.

### [`CGeometryMap::GetCel`]

The cel a sprite or tile command draws, loaded if it was a hollow; NULL for any other command.

### [`CGeometryMap::NumCels`]

How many cels the map holds: each one its sprites and tiles draw, once.

### [`CGeometryMap::BlitClipped`]

Draws the part of each shape inside pcViewportRect, and pcClip if it isn't NULL, onto the viewport, the viewport
rectangle's top left at the viewport's top left.  The viewport image's edges clip too.  A shape that can't be drawn
doesn't stop the rest.  bEnsureBlitters is ignored: the map has no blitters.

- Returns: false if a shape couldn't be rasterised, or a cel's image has no pixels or isn't of bytes; true with no
  viewport or no shapes.

### [`CGeometryMap::SetViewport`]

Sets the image the map draws onto.  CMaps calls it when the map is added ([`CMaps::AddMap`]) and at each
[`CMaps::SetCacheAndViewport`].

### [`CGeometryMap::GetViewport`]

The image the map draws onto, NULL until one is given.

### [`CGeometryMap::AddCommand`]

Adds a command to the end of the map with its type and colour set and everything else nothing: no points, radius or
thickness, a butt cap, and the first cel.  Its bounds are left for the caller to set.  AddRectangle and AddShape call
it.

- Returns: the command, which moves when another is added.

### [`CGeometryMap::AddShape`]

Adds a command of eType and sColour, its other fields cleared, reaching from fLeft, fTop to fRight, fBottom in pixel
centre points.  Its bounds hold every pixel it touches: half a pixel is added to each edge, as a pixel's centre is a
whole number, then the left and top floored and the right and bottom rounded up.

- Returns: the command, for its caller to fill in.

### [`CGeometryMap::InitPixels`]

Fills in psPixels for the viewport: where its colour channels (and opacity, if it has one) are bytes on byte
boundaries, their offsets in a pixel, so pixels are blended in place; otherwise an accessor to red, green, blue and
opacity bytes.

### [`CGeometryMap::KillPixels`]

Frees the accessor InitPixels made, if it made one.

### [`CGeometryMap::FillRectangle`]

Blends sColour over each pixel from iLeft, iTop to iRight, iBottom, viewport pixels with the right and bottom
exclusive.  An opaque colour on byte channels is written straight over, its opacity 255, which is what the blend would
give.

### [`CGeometryMap::FillDots`]

Fills the dots of a row of dots that reach into pcPart, a rectangle of map pixels (right and bottom exclusive) that
BlitClipped has clipped to the row's bounds and the viewport; sViewport is the map pixel at the viewport's top left.
Each dot's part in there is filled with FillRectangle.  The dots are counted from the row's left edge, so a row drawn
in parts has its dots where the whole row would have them.

### [`CGeometryMap::FillShape`]

Rasterises the command's path, with pixel centres on whole numbers, over the part of pcBounds (viewport pixels) the
path reaches.  Then it blends the colour over each pixel it covers, by the colour's alpha times the pixel's coverage.

- Returns: false if the path couldn't be rasterised, logged as an error; true if it reaches no pixel in pcBounds.

### [`CGeometryMap::AddShapePath`]

Adds the outline of a line, circle, polygon or polyline command to pcPath, in map pixels with y down.  A circle's
outline is a ring between the radius plus and less half the thickness; a polyline and a line are stroked with mitred
joins, the line capped as its eCap says and an open polyline square.  A rectangle, row of dots, sprite or tile adds
nothing.

### [`CGeometryMap::AddPointsShape`]

Copies the uiNumPoints points to the end of the map's points and adds a command of eType naming them, its bounds
those of the points.

- Returns: the command, for its caller to fill in.

### [`CGeometryMap::BlendPixel`]

Blends sColour over the viewport pixel at x, y by uiAlpha rather than the colour's own alpha, so a partly covered
pixel of a shape gets less of it.  The colour is mixed with what is there; the opacity, if the viewport has one,
becomes uiAlpha over it.

### [`CGeometryMap::BlitSprite`]

Blits the part of the command's sprite in iLeft to iRight by iTop to iBottom, map pixels clipped to the viewport, over
the viewport: its premultiplied colours over what is there and, where the viewport has opacity, its opacity over the
viewport's.  Its pixels are its cel's rectangle of its source image.  A transparent pixel is skipped.

- Returns: false, logged as an error and drawing nothing, if the image has no pixels or its colours or opacity aren't
  bytes.

### [`CGeometryMap::BlitTile`]

Copies the part of the command's tile in iLeft to iRight by iTop to iBottom, map pixels clipped to the viewport, over
the viewport.  Laid out as the viewport is, each row is one copy; otherwise each pixel's colours, and opacity (255 if
the tile has none), are copied.

- Returns: false, logged as an error and drawing nothing, if the image has no pixels or its colours aren't bytes.

### [`CGeometryMap::AddCel`]

Adds a command of eType drawing pcCel, bounded by its image rectangle at x, y moved by its top left offset.  Its other
fields are nought.  The map holds the cel.

- Returns: the command.

### [`CGeometryMap::IndexOfCel`]

Adds pcCel to [`CGeometryMap::maCels`] if it isn't there yet, so the map holds it, and returns its index
([`AddImageCel`]).

## [`SGeometryCommand`]

A shape to draw.  The bounds are in map pixels, right and bottom exclusive, and hold every pixel the shape touches
(and may hold more).  A polygon is filled with the non-zero rule.  A polyline is stroked with mitred joins (bevelled
past a mitre limit of ten, as Java's BasicStroke) and square caps when it isn't closed.

Lines and circles are anti-aliased and placed by points where a whole number is the centre of a pixel; a square
capped line from (1, 2) to (5, 2) one pixel thick covers pixels 1 to 5 of row 2 exactly, a butt capped one covers
half of pixels 1 and 5.

A row of dots is a rectangle filled as dots and gaps across it, counted from its left, without anti-aliasing.

A sprite is a cel of premultiplied colours and opacity (an atlas holds many), blitted over what is there.  Its image
rectangle is drawn at the bounds, which are the position it was added at moved by the cel's top left offset.  The map
holds it.  A tile is a cel that covers what is under it: its pixels are
copied, a row at a time when its image's pixels are laid out as the viewport's.

### [`SGeometryCommand::eType`]

What the command draws.

### [`SGeometryCommand::cBounds`]

A rectangle holding every pixel the shape touches, in map pixels, right and bottom exclusive; it may hold more.  For a
sprite or tile, its image rectangle.

### [`SGeometryCommand::sColour`]

The shape's colour, its alpha how much of it covers what is under it.  A sprite or tile has none.

### [`SGeometryCommand::sStart`]

A line's start or a circle's centre.  For a row of dots, x is how many pixels wide a dot is and y how many the gap
after it.

### [`SGeometryCommand::sEnd`]

A line's end.

### [`SGeometryCommand::fRadius`]

A circle's radius; for an outline, the middle of the outline.

### [`SGeometryCommand::fThickness`]

A line's, polyline's or circle outline's width, centred on the line or the radius.

### [`SGeometryCommand::eCap`]

How a line's ends are drawn.

### [`SGeometryCommand::uiFirstPoint`]

Where a polygon's or polyline's points start in the map's points.

### [`SGeometryCommand::uiNumPoints`]

How many points a polygon or polyline has.

### [`SGeometryCommand::bClosed`]

Whether a polyline joins its last point back to its first.

### [`SGeometryCommand::uiCel`]

A sprite's or tile's cel, as its index in the map's cels ([`CGeometryMap::GetCel`]); nought for any other shape.

## [`SGeometryPixels`]

The viewport's pixels while a map blits onto it.  When its colours (and opacity) are bytes they are blended in place
at their offsets in each pixel, otherwise through the accessor.

### [`SGeometryPixels::pcAccessor`]

The accessor to the viewport's red, green, blue and opacity bytes, when they can't be reached in place; NULL when
the pixels are blended in place.

### [`SGeometryPixels::puiData`]

The viewport's first pixel.

### [`SGeometryPixels::uiPixelStride`]

Bytes from one pixel to the next.

### [`SGeometryPixels::uiRowStride`]

Bytes from one row to the next.

### [`SGeometryPixels::uiRed`]

The red byte's offset in a pixel.

### [`SGeometryPixels::uiGreen`]

The green byte's offset in a pixel.

### [`SGeometryPixels::uiBlue`]

The blue byte's offset in a pixel.

### [`SGeometryPixels::uiOpacity`]

The opacity byte's offset in a pixel, when the viewport has opacity.

### [`SGeometryPixels::bOpacity`]

Whether the viewport has opacity.
