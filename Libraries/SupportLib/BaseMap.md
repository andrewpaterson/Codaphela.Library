## [`CBaseMap`]

One layer of what a canvas shows.  A canvas's [`CMaps`] lists its maps, and at each blit ([`CMaps::Blit`]) it hands
every map the same rectangle of map pixels: from its viewport position, as wide and high as the viewport image.  It
calls the maps in the order they were added ([`CMaps::AddMap`]), so later maps paint over earlier ones, and it stops at
the first one that fails.  CMaps turns a clip it is given in viewport pixels into map pixels.

A map does two things.  [`CBaseMap::SetViewport`] tells it which image to draw on, and CMaps calls it when the map is
added or the viewport changes ([`CMaps::SetCacheAndViewport`]).  [`CBaseMap::BlitClipped`] draws: the rectangle's
top-left corner lands on the image's top-left corner, its right and bottom edges excluded, and nothing is drawn
outside the clip.  [`CBaseMap::Blit`] is BlitClipped with no clip.

Maps of cels ([`CTileMap`] and [`CSpriteMap`], through [`CBlockMap`]) draw with blitters made for the viewport's pixel
format and kept in a shared cache.  CMaps reaches them through [`CBaseMap::GetBlockMap`], which returns NULL for other
maps.  Through it, CMaps gives block maps the cache, clears their blitters when the cache or viewport changes, and
makes them before drawing when asked to (bEnsureBlitters).  [`CGeometryMap`] draws shapes and needs no blitters.

A map starts active.  [`CBaseMap::Deactivate`] hides it without taking it out of its CMaps: CMaps doesn't draw it, nor
make or check its blitters, until [`CBaseMap::Activate`].  It is still given the viewport and cache, so it draws as
soon as it is active again.

### [`CBaseMap::mbActive`]

Whether CMaps draws the map: set by Init and Activate, cleared by Deactivate.

### [`CBaseMap::Init`]

The map, active.  Each map class's Init calls its base's first.

### [`CBaseMap::Activate`]

Shows the map again: CMaps draws it, and makes and checks its blitters.

### [`CBaseMap::Deactivate`]

Hides the map without taking it out of its CMaps: CMaps doesn't draw it, nor make or check its blitters.

### [`CBaseMap::IsActive`]

Whether CMaps draws the map.

### [`CBaseMap::Blit`]

Draws the map's part in pcViewportRect onto its viewport, with nothing cut away: [`CBaseMap::BlitClipped`] without a
clip.

### [`CBaseMap::BlitClipped`]

Each map's own drawing: the part of the map in pcViewportRect drawn onto the viewport image, only inside pcClip.

- `pcViewportRect`: map pixels, right and bottom exclusive; its top left lands on the image's top left.
- `pcClip`: map pixels too; NULL for all of pcViewportRect.
- `bEnsureBlitters`: whether a block map first makes the blitters it hasn't made yet.  Without it a sprite map fails
  at a cel with no blitter.
- Returns: false if something couldn't be drawn.

### [`CBaseMap::SetViewport`]

The image the map draws onto.  CMaps calls it when the map is added and when its viewport changes; a block map's
blitters are made for this image's pixels.

### [`CBaseMap::GetBlockMap`]

The map as a block map, so CMaps can reach the cache and blitter calls only block maps have without knowing their
classes.

- Returns: the map itself if it draws cels ([`CBlockMap::GetBlockMap`]), else NULL.
