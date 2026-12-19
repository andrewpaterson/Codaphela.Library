## [`CBlockMap`]

A map of cels drawn with blitters made for its viewport and kept in a blitter cache.  Making a blitter is the costly
part of drawing a cel, so a block map makes one for each cel it draws ([`CBlockMap::CreateCelBlitters`]) and takes
it from the cache its viewport keeps ([`CImage::GetBlitterCache`]).  [`CSpriteMap`] and [`CTileMap`] are block maps.

### [`CBlockMap::SetBlitterCache`]

The cache the map's blitters come from ([`CImageCelBlitterCache`]), its viewport's: whatever draws a cel onto that
image uses the one blitter the cache has for it.

### [`CBlockMap::CreateCelBlitters`]

Makes a blitter for each cel the map draws that hasn't one.  False if one couldn't be made.

### [`CBlockMap::ClearCelBlitters`]

Drops the map's blitters, to be made again on the next draw that ensures them.
