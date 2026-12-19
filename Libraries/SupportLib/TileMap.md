## [`CTileMap`]

A map of tile layers, drawn one over another in the order they were added.  Each layer ([`CTileLayer`]) is a grid of
tiles; fixed width text is a tile map ([`CTextAreaTiles`] lays a text area's characters out on one).  The map keeps
nothing but its layers: each call a map gets (its viewport, its cache, making, checking and dropping blitters, drawing)
is passed on to every layer.  So it holds no viewport or cache of its own, and [`CTileMap::AddLayer`] can't give a new
layer them: a layer added after the map was given its viewport has none until [`CMaps::SetCacheAndViewport`] gives them
again.

### [`CTileMap::maTileLayers`]

The layers, in the order they were added and are drawn.

### [`CTileMap::Init`]

An empty map: no layers.

### [`CTileMap::AddLayer`]

Adds a layer, drawn over the layers added before it.  It isn't given the viewport or cache the map's layers have.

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

Gives each layer the cache its blitters come from.

### [`CTileMap::SetViewport`]

Gives each layer the image it draws onto.

### [`CTileMap::GetTileLayer`]

The first layer whose identifier is iIdentifier ([`CTileLayer::IsIdentifier`]), NULL if the map has none.
