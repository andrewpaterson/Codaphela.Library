## [`CBlockMap`]

A map of cels drawn with blitters made for its viewport and kept in a blitter cache.  A block map keeps a blitter for
each cel it draws, from the cache CMaps gives it ([`CBlockMap::SetBlitterCache`]).  The canvases pass the viewport's
own cache ([`CImage::GetBlitterCache`]) or one of their own.  That making a blitter is the costly part of drawing a
cel is the design's reason, not measured here.
[`CSpriteMap`] and [`CTileMap`] are block maps, a tile map's blitters being its layers'.

[`CMaps`] drives a block map through [`CBaseMap::GetBlockMap`]: [`CBlockMap::SetBlitterCache`] when the map is added
and at each [`CMaps::SetCacheAndViewport`], changed or not, [`CBlockMap::ClearCelBlitters`] when the cache or the
viewport changes, and, for an active map that draws with blitters ([`CBlockMap::UsesCelBlitters`]),
[`CBlockMap::CreateCelBlitters`] and [`CBlockMap::HasCelBlitters`] before a draw ([`CMaps::CreateCelBlitters`],
[`CMaps::HasCelBlitters`]).

### [`CBlockMap::Init`]

Initialises the map as [`CBaseMap::Init`] does, marking it active.  CBlockMap has no fields of its own, so there is
nothing more to set.

### [`CBlockMap::GetBlockMap`]

The map itself, through which CMaps finds the calls only block maps have.

### [`CBlockMap::CreateCelBlitters`]

Gives each of the map's cels a blitter from its cache, whether or not it has one: the cache gives back the one it
has and makes the ones it hasn't.

- Returns: false if one couldn't be made, if the map has no cache or viewport, or if its cache draws onto another
  image.

### [`CBlockMap::HasCelBlitters`]

Whether every cel the map draws has its blitter.

- Returns: true if each cel has a blitter and the map's cache draws onto its viewport; false with no cache or
  viewport.

### [`CBlockMap::UsesCelBlitters`]

Whether the map draws with blitters at all: CMaps makes and checks blitters only for maps that do.  A sprite map
always does; a tile map does when one of its layers does.

### [`CBlockMap::ClearCelBlitters`]

Drops the map's blitters, to be made again by [`CMaps::CreateCelBlitters`] or the next draw that ensures them.

### [`CBlockMap::SetBlitterCache`]

Keeps the cache the map's blitters are to come from ([`CImageCelBlitterCache`]).  It drops none already made:
[`CMaps::SetCacheAndViewport`] clears them when the cache changes.
