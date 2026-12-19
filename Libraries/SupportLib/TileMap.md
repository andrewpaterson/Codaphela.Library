## [`CTileMap`]

A map of tile layers, drawn one over another in the order they were added.  Each layer ([`CTileLayer`]) is a grid of
tiles; fixed width text is a tile map.

### [`CTileMap::AddLayer`]

Adds a layer, drawn over the layers added before it.

### [`CTileMap::GetTileLayer`]

The layer whose identifier is iIdentifier, NULL if the map has none.

### [`CTileMap::BlitClipped`]

Draws each layer in turn; false as soon as one can't be drawn.
