## [`CTileMap`]

A map of tile layers, drawn one over another in the order they were added.  Each layer ([`CTileLayer`]) is a grid of
tiles; fixed width text is a tile map ([`CTextAreaTiles`] lays a text area's characters out on one).  Each call a map
gets is passed on to its layers: the viewport, the cache, dropping blitters and drawing to each in turn (drawing stops
at the first layer that fails), and making and checking blitters only to the layers that draw with them.  The map
keeps the viewport and cache it was given too, so a layer added later ([`CTileMap::AddLayer`]) is given them at once.

### [`CTileMap::maTileLayers`]

The layers, in the order they were added and are drawn.

### [`CTileMap::mpCache`]

The blitter cache the map was last given, which a layer added later is given too.

### [`CTileMap::mpViewport`]

The image the map was last given to draw onto, which a layer added later is given too.

### [`CTileMap::Init`]

Initialises the map as [`CBlockMap::Init`] does, marking it active, with no layers.  It has no viewport or cache until
it is given them: [`CMaps`] gives them when the map is added ([`CMaps::AddMap`]) and at each
[`CMaps::SetCacheAndViewport`].

### [`CTileMap::AddLayer`]

Adds a layer after the others, so [`CTileMap::BlitClipped`] draws it over them, and gives it the map's viewport and
cache if the map has them.

### [`CTileMap::BlitClipped`]

Draws each layer in turn, each given the same rectangle and clip.

- Returns: false as soon as one layer can't be drawn.

### [`CTileMap::CreateCelBlitters`]

Makes the blitters of each layer that draws with them.

- Returns: false as soon as one layer's can't be made.

### [`CTileMap::HasCelBlitters`]

Whether each layer that draws with blitters has all of them.

### [`CTileMap::UsesCelBlitters`]

Whether any layer draws with blitters: a layer of cels does, a boolean layer ([`CTileLayerBoolean`]) doesn't.

### [`CTileMap::ClearCelBlitters`]

Drops every layer's blitters.

### [`CTileMap::SetBlitterCache`]

Keeps the cache and gives it to each layer, for its blitters.

### [`CTileMap::SetViewport`]

Keeps the image and gives it to each layer to draw onto.

### [`CTileMap::GetTileLayer`]

The first layer whose identifier is iIdentifier ([`CTileLayer::IsIdentifier`]), NULL if the map has none.
