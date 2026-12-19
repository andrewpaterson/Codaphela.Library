## [`CBaseMap`]

What [`CMaps`] draws: a map draws itself onto its viewport image, the part of the map in the viewport rectangle.  Maps
of cels (tiles and sprites) are [`CBlockMap`]s; a [`CGeometryMap`] draws shapes.  A map is an object, so a canvas's
[`CMaps`] holds its maps by [`Ptr`] and a map can be saved with what holds it.

### [`CBaseMap::Blit`]

Draws the map's part in pcViewportRect onto its viewport, with nothing cut away: [`CBaseMap::BlitClipped`] without a
clip.

### [`CBaseMap::BlitClipped`]

Each map's own drawing: the part of the map in pcViewportRect (map pixels) drawn onto the viewport, the rectangle's top
left at the viewport's, only inside pcClip (map pixels too; NULL for all of it).  bEnsureBlitters makes the blitters a
block map draws with first, if they aren't made.  False if something couldn't be drawn.

### [`CBaseMap::SetViewport`]

The image the map draws onto.  A block map's blitters are made for its viewport's pixels.
