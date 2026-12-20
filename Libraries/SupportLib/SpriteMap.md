## [`CSpriteMap`]

A map of cels at positions, such as the glyphs of text.  The sprites are plain data ([`SSprite`], not objects) so a
map can hold many: a position and the index of the cel it draws.  Each cel is held once, in the map's cels, with one
blitter made for it; a hash map from the cel's [`OIndex`] to its place in the cels finds it when a sprite is added.
So laid out text has a cel and a blitter for each character it uses, however many glyphs it has, and [`CMapFontDraw`]
writes text as sprites.

Drawing takes the part of the map in the viewport rectangle: each sprite is blitted with its cel's blitter at its
position less the rectangle's top left, clipped.  The blitters come from the cache [`CMaps`] gives the map, for its
viewport.  Without bEnsureBlitters a cel without a blitter fails the draw; with it each missing one is made when its
first sprite is drawn.

[`CSpriteMap::WriteToImage`] draws the whole map into a new image instead, for a picture of laid out text.  It draws
with a cache of its own and drops the map's blitters before and after: a later draw that ensures blitters, or
[`CSpriteMap::CreateCelBlitters`], gives them back from the cache, and one that doesn't fails.  A sprite map is saved
with its cels, which are objects and so saved once however many maps draw them, and its sprites, which
[`CSpriteMap::Save`] writes itself; its blitters are transient and load as NULL, made again on the next draw that
ensures them.  Its viewport is saved with it, as an image: an owner that doesn't want it saved takes it away first
([`CMaps::SetCacheAndViewport`] with NULLs).  That changes with StandardLib's TransientObjectsPlan.txt (step 3): the
viewport becomes a transient pointer, and a window's canvas, a transient image, then saves as NULL.

### [`CSpriteMap::masSprites`]

The sprites, in the order they were added and are drawn.

### [`CSpriteMap::maCels`]

Each cel a sprite has drawn since the map was last cleared, once, in the order first added.  A cel stays after its
sprites are taken out.  A sprite names its cel by its index here.

### [`CSpriteMap::maBlitters`]

The blitter for each cel, at the cel's index: NULL until [`CSpriteMap::CreateCelBlitter`] sets it (from
[`CSpriteMap::CreateCelBlitters`], or a draw that ensures blitters), and again after [`CSpriteMap::ClearCelBlitters`].
The cache holds them too, so another map with the same cache (CMaps gives its maps one) uses the same blitter.

### [`CSpriteMap::mcCelIndices`]

Each cel's index in maCels, by the cel's [`OIndex`], so adding a sprite finds its cel without a search.  It is keyed
by the index rather than the cel's address because a loaded cel can be a hollow until it is used, and a hollow and the
cel it becomes have one index.  It isn't saved: the first cel added after loading makes it again ([`AddImageCel`]).

### [`CSpriteMap::mpCache`]

The blitter cache the cels' blitters come from, given by [`CSpriteMap::SetBlitterCache`].

### [`CSpriteMap::mpViewport`]

The image the map draws onto, given by [`CSpriteMap::SetViewport`].

### [`CSpriteMap::Init`]

Initialises the map as [`CBlockMap::Init`] does, marking it active, then empties its sprites, cels, blitters and cel
lookup.  It has no viewport or cache until it is given them: [`CMaps`] gives them when the map is added
([`CMaps::AddMap`]) and at each [`CMaps::SetCacheAndViewport`].

### [`CSpriteMap::SetBlitterCache`]

Sets the cache the cels' blitters come from.  It drops no blitters already made: [`CMaps::SetCacheAndViewport`]
clears them when it changes the cache or the viewport; [`CMaps::AddMap`] doesn't.

### [`CSpriteMap::SetViewport`]

Sets the image the map draws onto.  It drops no blitters already made: [`CMaps::SetCacheAndViewport`] clears them
when it changes the cache or the viewport; [`CMaps::AddMap`] doesn't.

### [`CSpriteMap::GetViewport`]

The image the map draws onto, NULL until one is given.

### [`CSpriteMap::Clear`]

Takes out every sprite, cel and blitter.  The viewport and cache are kept.

### [`CSpriteMap::AddSprite`]

Adds a sprite drawing the cel with its alignment point at x, y (its top left for a cel aligned left and top, the
default), adding the cel to the map's cels if it isn't one of them yet,
without a blitter.  The map holds the cel.

- Returns: false, adding nothing, for a NULL cel.

### [`CSpriteMap::RemoveSprites`]

Takes out the sprites from uiFirst on, the last added, as text laid out again from a line on does.  The cels they
drew, and their blitters, are kept.

### [`CSpriteMap::NumSprites`]

How many sprites the map has.

### [`CSpriteMap::GetSprite`]

The sprite at uiIndex, in the order added; NULL past the last.

### [`CSpriteMap::NumCels`]

How many cels the map holds: each one a sprite has drawn since the map was last cleared.

### [`CSpriteMap::GetCel`]

The cel at uiCel, the index a sprite's [`SSprite::uiCel`] holds.

### [`CSpriteMap::BeginChange`]

Does nothing, nor does [`CSpriteMap::EndChange`].  [`CMapFontDraw`] (from [`CMapFontDraw::Begin`] and
[`CMapFontDraw::BeginAppend`] to [`CMapFontDraw::End`]), [`CTurnedLabel::LayoutText`] and the tests call them around
taking out and adding sprites.  Both are empty and their header says nothing, so what they are for isn't settled:
perhaps a place for a map to hold back work until the change ends.

The end of a change doesn't take out the cels no sprite uses any more.  The map keeps every cel it has drawn, and its
blitter, until its owner clears it ([`CSpriteMap::Clear`]): [`CLabel`] when its font changes,
[`CTextAreaLayout::ReadText`] each time it reads the text, [`CTurnedLabel::LayoutText`] on every layout.  So text a
label lays out again from glyphs it had gets none of their blitters again: a label whose digits change often, as
DRGView's rate on its status line does, finds them all.

### [`CSpriteMap::EndChange`]

Does nothing.  See [`CSpriteMap::BeginChange`].

### [`CSpriteMap::FindImageCels`]

Calls pSpriteFunction for each sprite whose cel's image rectangle (its pixels, without its transparent offsets)
overlaps pcRectangle, with the cel and the top left of its image rectangle less pcRectangle's top left.  Nothing
calls it.

### [`CSpriteMap::GetImageDestBounds`]

The smallest rectangle holding every sprite's pixels: each sprite's cel's image rectangle at its position, without the
transparent offsets around it.

- Returns: false, pcRect untouched, if there are no sprites or pcRect is NULL.

### [`CSpriteMap::GetFullDestBounds`]

The smallest rectangle holding every sprite's whole cel, its transparent offsets included: for text, every glyph's
advance and line height, not only its ink.

- Returns: false, pcRect untouched, if there are no sprites or pcRect is NULL.

### [`CSpriteMap::BlitClipped`]

Draws each sprite in the order added, at its position less pcViewportRect's top left, inside pcClip (turned into the
viewport's pixels) if it isn't NULL ([`CSpriteMap::BlitSprites`]).  The viewport image's own edges clip the rest.

- Returns: false at the first cel without a blitter when bEnsureBlitters is false, or if its blitters can't be made
  when it is true.

### [`CSpriteMap::WriteToImage`]

Makes an image of the whole map and draws the map onto it.  The image is sized to the sprites' full bounds
([`CSpriteMap::GetFullDestBounds`]), its width rounded up to a multiple of eight, and starts black and transparent
([`CSpriteMap::CreateViewportImage`]).  The map is drawn onto it with a blitter cache of its own; its viewport and
cache are put back after, but its blitters are dropped before and after: a later draw that ensures blitters gives them
back from the cache, and one that doesn't fails.

- Returns: NULL if the map has no sprites or a sprite couldn't be drawn.

### [`CSpriteMap::CreateViewportImage`]

Makes an image to draw the map onto, of opacity and red, green and blue bytes, and sets every one to zero
(transparent black).  It is as wide as pcBoundingRect, rounded up to a multiple of eight, and as high.  Without a
rectangle it uses the map's full bounds
([`CSpriteMap::GetFullDestBounds`]).

- Returns: NULL, without a rectangle, if the map has no sprites.

### [`CSpriteMap::CreateBlitterCache`]

Makes a new blitter cache for the map's viewport; the caller holds it.

- Returns: NULL if the map has no viewport.

### [`CSpriteMap::CreateCelBlitters`]

Gives each cel its blitter again ([`CSpriteMap::CreateCelBlitter`]), whether or not it has one: the cache's, else a
new one the cache makes.

- Returns: false if the map has no cache or viewport, the cache is for another image, or a blitter can't be made.

### [`CSpriteMap::ClearCelBlitters`]

Forgets each cel's blitter; the cache keeps them.

### [`CSpriteMap::HasCelBlitters`]

Whether every cel has its blitter and the map's cache is for its viewport.

### [`CSpriteMap::UsesCelBlitters`]

Returns true: a sprite map always draws with blitters, every sprite with its cel's.

### [`CSpriteMap::AddCel`]

Adds pcCel to the map's cels if it isn't there yet, with no blitter, and returns its index.  [`AddImageCel`] keeps
the cels and their lookup, as it does for the tile layer and the geometry map.

### [`CSpriteMap::CreateCelBlitter`]

Gives the cel at uiCel its blitter: the one the cache has for that cel, else a new one the cache makes and keeps.

- Returns: false if the map has no cache or viewport, the cache is for another image, or the blitter can't be made.

### [`CSpriteMap::BlitSprites`]

Blits each sprite at its position less iLeft, iTop, inside pcClip, in the viewport's pixels.

- Returns: false at the first cel without a blitter when bEnsureBlitters is false, or whose blitter can't be made when
  it is true.

## [`SSprite`]

A cel drawn with its alignment point at a position in the map.  The cel is the map's cel at uiCel
([`CSpriteMap::GetCel`]).

### [`SSprite::sPosition`]

Where the cel's alignment point goes, in map pixels: its top left for a cel aligned left and top (the default).

### [`SSprite::uiCel`]

The index of the cel in its map's cels.
