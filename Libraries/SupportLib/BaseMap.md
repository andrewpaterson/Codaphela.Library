## [`CBaseMap`]

One layer of what a canvas shows.  A [`CMaps`] lists the maps a widget shows ([`CLabel`] and [`CTextArea`] each hold
one), and a canvas draws it ([`CNativeCanvas::DrawMaps`]).  At each blit ([`CMaps::Blit`]) it hands every map the same
rectangle of map pixels: from its viewport position, as wide and high as the viewport image.  It calls the maps in the
order they were added ([`CMaps::AddMap`]), so later maps paint over earlier ones, and it stops at the first one that
fails.  CMaps turns a clip it is given in viewport pixels into map pixels.

A map does two things.  [`CBaseMap::SetViewport`] tells it which image to draw on: CMaps calls it when the map is
added ([`CMaps::AddMap`]) and at each [`CMaps::SetCacheAndViewport`], changed or not, which every canvas calls before
it draws.  [`CBaseMap::BlitClipped`] draws: the rectangle's top-left corner lands on the image's top-left corner, its
right and bottom edges excluded, and nothing is drawn outside the clip.  [`CBaseMap::Blit`] is BlitClipped with no
clip.

Maps of cels ([`CTileMap`] and [`CSpriteMap`], through [`CBlockMap`]) draw with blitters made for the viewport's pixel
format and kept in a shared cache.  CMaps reaches them through [`CBaseMap::GetBlockMap`], which returns NULL for other
maps.  Through it, CMaps gives block maps the cache, clears their blitters when the cache or viewport changes, and
makes them in [`CMaps::CreateCelBlitters`].  [`CMaps::Blit`] passes bEnsureBlitters on to every map, and a block map's
own BlitClipped makes the blitters it lacks.  [`CGeometryMap`] draws shapes, and cels too, with its own pixel code: it
needs no blitters.

A map starts active.  [`CBaseMap::Activate`] and [`CBaseMap::Deactivate`] only mark it; neither draws anything.
[`CMaps::Blit`] draws the maps active when it runs and skips the rest, and [`CMaps::CreateCelBlitters`] and
[`CMaps::HasCelBlitters`] look only at the active block maps.  An inactive map stays in its CMaps and is still given
the viewport and cache.  Once it is active again, CMaps::Blit draws it as soon as its blitters are made: by
CMaps::CreateCelBlitters, which the canvases call before Blit when [`CMaps::HasCelBlitters`] says one is missing, or
by a Blit that ensures them.

### [`CBaseMap::mbActive`]

Whether the map is marked to be drawn: set by Init and Activate, cleared by Deactivate.

### [`CBaseMap::Init`]

Initialises the map and marks it active ([`CBaseMap::mbActive`]).  Each map class's Init calls its base class's Init
first.

### [`CBaseMap::Activate`]

Marks the map to be drawn: [`CMaps::Blit`] draws it from then on, once its blitters are made, and they are made and
checked with the other active maps' ([`CMaps::CreateCelBlitters`], [`CMaps::HasCelBlitters`]).  It draws nothing
itself.  Init marks a map, so Activate is needed only after Deactivate.

### [`CBaseMap::Deactivate`]

Marks the map not to be drawn, leaving it in its CMaps: [`CMaps::Blit`] skips it, and its blitters aren't made or
checked, until Activate.  It erases nothing itself: what an earlier Blit drew stays on the viewport until drawn over.

### [`CBaseMap::IsActive`]

Whether the map is marked to be drawn: [`CMaps::Blit`] draws it only if so.

### [`CBaseMap::Blit`]

Draws the map's part in pcViewportRect onto its viewport, with nothing cut away: [`CBaseMap::BlitClipped`] without a
clip.

### [`CBaseMap::BlitClipped`]

Draws the part of the map in pcViewportRect onto the viewport image, only inside pcClip.  It is pure virtual: each map
class draws in its own way.

- `pcViewportRect`: map pixels, right and bottom exclusive; its top left lands on the image's top left.
- `pcClip`: map pixels too; NULL for all of pcViewportRect.
- `bEnsureBlitters`: whether a block map first makes the blitters it hasn't made yet.  Without it a sprite map fails
  at a cel with no blitter, and a tile map leaves that tile undrawn.
- Returns: false if something couldn't be drawn.

### [`CBaseMap::SetViewport`]

Sets the image the map draws onto; it is pure virtual, each map class keeping the image itself.  CMaps calls it
when the map is added and at each [`CMaps::SetCacheAndViewport`],
changed or not; a block map's blitters are made for this image's pixels.

### [`CBaseMap::GetBlockMap`]

The map as a block map, so CMaps can reach the cache and blitter calls only block maps have without knowing their
classes.

- Returns: the map itself if it draws cels ([`CBlockMap::GetBlockMap`]), else NULL.
