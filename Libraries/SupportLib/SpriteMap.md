## [`CSpriteMap`]

A map of cels at positions, such as the glyphs of text.  The sprites are plain data ([`SSprite`], not objects) so a map
can hold many; each cel they draw is held once, with one blitter made for it.  A cel's place in the map's cels is found
through a hash map, so laid out text has a cel and a blitter for each character it uses, however many glyphs it has.

### [`CSpriteMap::AddSprite`]

Adds a sprite drawing pCel with its top left at x, y, adding the cel to the map's cels if it isn't one of them yet.  A
NULL cel isn't added: false.

### [`CSpriteMap::RemoveSprites`]

Takes out the sprites from uiFirst on, the last added, as text laid out again from a line on does.  The cels they drew
are kept.

### [`CSpriteMap::Clear`]

Takes out every sprite, cel and blitter.

### [`CSpriteMap::WriteToImage`]

An image of the whole map: sized to its sprites' full bounds and drawn with a blitter cache of its own.  NULL if the
map has no sprites.  The map's viewport and cache are put back after.

## [`SSprite`]

A cel drawn with its top left at a position in the map.  The cel is the map's cel at uiCel ([`CSpriteMap::GetCel`]).
