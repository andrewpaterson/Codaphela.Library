## [`CBlockMap`]

A map of cels drawn with blitters made for its viewport and kept in a blitter cache.  Making a blitter is the costly
part of drawing a cel, so a block map keeps one for each cel it draws and takes it from the cache its viewport keeps
([`CImage::GetBlitterCache`]): whatever draws a cel onto that image uses the one blitter the cache has for it.
[`CSpriteMap`] and [`CTileMap`] are block maps, a tile map's blitters being its layers'.

[`CMaps`] drives a block map through [`CBaseMap::GetBlockMap`]: [`CBlockMap::SetBlitterCache`] when the map is added or
the cache changes, [`CBlockMap::ClearCelBlitters`] when the cache or the viewport changes, and, for a map that draws with
blitters ([`CBlockMap::UsesCelBlitters`]), [`CBlockMap::CreateCelBlitters`] and [`CBlockMap::HasCelBlitters`] before a
draw ([`CMaps::CreateCelBlitters`], [`CMaps::HasCelBlitters`]).

### [`CBlockMap::Init`]

The map, inactive, as [`CBaseMap::Init`] makes it: a block map keeps nothing of its own.

### [`CBlockMap::GetBlockMap`]

The map itself, through which CMaps finds the calls only block maps have.

### [`CBlockMap::CreateCelBlitters`]

Makes a blitter for each cel the map draws that hasn't one, from the map's cache for its viewport.

- Returns: false if one couldn't be made, or the map has no cache or viewport.

### [`CBlockMap::HasCelBlitters`]

Whether every cel the map draws has its blitter.

- Returns: true if each has one, made for the map's cache and viewport.

### [`CBlockMap::UsesCelBlitters`]

Whether the map draws with blitters at all: CMaps makes and checks blitters only for maps that do.  A sprite map always
does; a tile map does when one of its layers does.

### [`CBlockMap::ClearCelBlitters`]

Drops the map's blitters, to be made again on the next draw that ensures them.

### [`CBlockMap::TileMapAbstract`]

Does nothing.  [`CSpriteMap`] and [`CTileMap`] override it with an empty body, and CBlockMap's other pure virtual
functions make it abstract without it.

### [`CBlockMap::SetBlitterCache`]

The cache the map's blitters come from ([`CImageCelBlitterCache`]), its viewport's: whatever draws a cel onto that
image uses the one blitter the cache has for it.
