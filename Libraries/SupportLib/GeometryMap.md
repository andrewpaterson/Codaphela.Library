## [`CGeometryMap`]

A map of shapes drawn in colours, such as the lines under and through text and the traces and junctions of a circuit.
The commands ([`SGeometryCommand`]) are plain data, not objects, so a map can hold many.  A shape is blended onto the
viewport the way a translucent cel is: its colour is blended with what is there by its alpha, and where the viewport
has opacity the shape is added to it.  On a transparent canvas, cleared to nothing, that leaves premultiplied pixels
like a cel's.

### [`CGeometryMap::AddLine`]

A line from fX0, fY0 to fX1, fY1, fThickness wide, centred on the line, its ends capped as eCap says (square by
default).

### [`CGeometryMap::AddPolygon`]

A polygon of the uiNumPoints points, filled with the non-zero rule.

### [`CGeometryMap::AddSprite`]

A cel of premultiplied colours and opacity blitted over what is there, its image rectangle at x, y moved by the cel's
top left offset.  The map doesn't own the cel: it must last until the map is blitted.

### [`CGeometryMap::AddTile`]

A cel that covers what is under it: its pixels are copied, a row at a time when its image's pixels are laid out as the
viewport's.

## [`SGeometryCommand`]

A shape to draw.  The bounds are in map pixels, right and bottom exclusive, and hold every pixel the shape touches.  A
polygon is filled with the non-zero rule.  A polyline is stroked with mitred joins (bevelled past a mitre limit of
ten, as Java's BasicStroke) and square caps when it isn't closed.

Lines and circles are anti-aliased and placed by points where a whole number is the centre of a pixel; a square
capped line from (1, 2) to (5, 2) one pixel thick covers pixels 1 to 5 of row 2 exactly, a butt capped one covers
half of pixels 1 and 5.

A sprite is a cel of premultiplied colours and opacity (an atlas holds many), blitted over what is there.  Its image
rectangle is drawn at the bounds, which are the position it was added at moved by the cel's top left offset.  The map
doesn't own it: it must last until the map is blitted.  A tile is a cel that covers what is under it: its pixels are
copied, a row at a time when its image's pixels are laid out as the viewport's.

## [`SGeometryPixels`]

The viewport's pixels while a map blits onto it.  When its colours (and opacity) are bytes they are blended in place
at their offsets in each pixel, otherwise through the accessor.
