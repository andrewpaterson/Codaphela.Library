# Images and Drawing

An image is a [`CImage`]: a width and height of pixels whose channels (red, green, blue, opacity, or anything else)
are interleaved in a StandardLib [`CChannels`], each channel of any primitive type.  A cel ([`CImageCel`]) is a
rectangle of an image drawn as a unit: a glyph, a tile, a sprite, a button's border.  Cels are drawn onto images by
blitters, which each image keeps in a cache; shapes are drawn as vectors, filled by exact area coverage.  Canvases
draw maps of cels and shapes, and all of it is measured in rectangles.  How a window decides what to draw is [Drawing
and Speed](../windowlib/drawing.md); PNG is in [Deflate and PNG](../standardlib/compression.md).

## Images

A [`CImage`] is made by one of its `Init`s (a size and a list of channels, a colour format, or the channels of
another image), or changed between [`CImage::BeginChange`] and [`CImage::EndChange`]: add, remove or rename
channels and set the size, and the data is laid out again once, at the end.  Each channel has a purpose
([`EImagePurpose`]: diffuse colour, opacity, normals, masks, palettes) and a primitive type, down to bit sized
ones, so an image can be 8 bits a pixel (R3G3B2) or 64.  Pixels are read and written whatever their format through
an accessor ([`CImageAccessorCreator`], [`CImageAccessor`]).

Images are read by [`ReadImage`] (PNG, BMP, TGA, RAD) and [`LoadSFT`] (Andre's computer's format), written by
[`WriteImage`] (those, raw and SFT), and changed by modifiers on a [`CImageModifierStack`] (resampling,
recolouring, adding and renaming channels, drawing boxes) in place, so everything pointing at the image sees the
change.

[`CImageResampler`] resamples by nearest neighbour, bilinear, bicubic (Catmull-Rom), the smart filter (edges kept
sharp) or a box ([`EImageResample`]).  The box ([`ResampleBox`]) makes each pixel the average of the source area it
covers, a source pixel on a boundary split by how much of it is each side; shrinking by a whole number, 2048 to 256
say, averages each block, so no source pixel is skipped, as bilinear skips most of them when it shrinks by more than
half.  It is for shrinking: DRGShrink shrinks a scene's images with it.

### Change stamps

A copy of an image elsewhere, a GPU's texture of it, need only be made again when the image has changed.  Each image
has a change stamp ([`CImage::GetChangeStamp`]).  Every change takes the next of one count shared by all images, so a
stamp is never seen twice, even on an image made where a freed one was.  An image whose stamp is the same as when it
was copied has the same pixels, size and format.

Changes stamp themselves:

- making it;
- [`CImage::EndChange`];
- copying into it;
- [`CImage::Black`] and [`CImage::White`];
- [`CImage::SetData`];
- handing out its pixels to be written: [`CImage::GetData`], [`CImage::GetChannels`], and so an accessor made by
  [`CImageAccessorCreator::Init`] and a blitter drawing onto it.

Code that only reads uses what doesn't stamp: [`CImage::GetConstData`], [`CImage::GetChannelsToRead`],
[`CImageAccessorCreator::InitToRead`].  The blitters read their cels' images that way, and [`CImageCopier`] reads its
source that way, so drawing an image or a cel doesn't count as changing it.

Code that writes later, through a pointer it kept, says so with [`CImage::Changed`]: a raster target over the image
([`CSceneCanvasDraw::DrawRaster`]), for one, and a lazy font's glyphs ([`CFont::EnsurePixels`]).  A loaded image
takes a new stamp ([`CImage::Load`]), as the saved one was another run's.

WinRefLib counts any image or cel drawn again with other pixels but the same stamp
([`CWinRefWindowFactory::CheckDrawnSource`]).  TestWindowLib's windows and the IDE's checks require that count to be
none.

## Cels

A cel is a [`CSubImage`] of a source image: the rectangle its pixels come from, and offsets around it to the cel's
full size, so a sprite whose transparent border was cropped ([`CImageCel::CropTransparentBorders`]) still lines up
with its neighbours.  The full size is what a cel occupies; the image rectangle is what is drawn.  Its alignment
puts its origin at its top left, centre or bottom right.  Many cels share a source image: a font's glyphs, a tile
set, an atlas.  [`CImageCelGroup`] holds cels found by index; [`CImageDivider`] cuts an image into cels: by
rectangles, by a grid ([`CImageDividerNumbers`]), or by a border colour between them
([`CImageDivider::GenerateFromBorder`]).

[`CImageCelsSource`] reads image files ([`CImageSource`]) and cuts them into cels, packing each image's cels into a
new image when it packs on load.  It, the divider and the combiner ([`CImageCombiner`]) are tools, made again each run,
so they are [transient](../standardlib/objects.md#tools-that-are-transient).  What they make is as their caller
says: [`CImageCelsSource::Load`], [`CImageSource::LoadImage`] and [`CImageDivider::Init`] take the lifetime of the
images and cels they make, which may be the UI's or images a program saves.

A cel is saved with what its fields hold, its sub image and its source image (a masked cel its mask, a transparent cel
its colour), so cels saved together share their image again when loaded.  It writes nothing of its own
([`CImageCel::Save`]).  A glyph ([`CGlyph`]) is never saved: it is a font's, and fonts are
[transient](../standardlib/objects.md#transient-objects).

## Blitters

A [`CImageBlitter`] draws one cel onto one destination image.  It is made once for the pair
([`CImageBlitter::Configure`]) and then blits wherever it is told, clipped to the destination and to a rectangle.
Making it reads the formats of the cel's image and the destination and cuts each row of the cel into runs, each run
drawn by a row blitter suited to it:

| Source | Row blitter | Does |
|---|---|---|
| Opaque, same layout | [`CImageRowBlitterContiguous`] | copies the row's bytes |
| Opaque, different layout | [`CImageRowBlitterByteAlignedOpaque`] | copies each channel |
| 8 bit opacity, 24 bit colour | [`CImageRowBlitterRGBByteAlphaByteTranslucent`] for translucent runs, the opaque one for opaque runs | blends by the source's opacity; fully transparent runs are skipped |

Each has a variant that also writes the destination's opacity when it has one (`DestAlpha`), and a sizing variant
that stretches the cel to a width and height ([`CImageDraw::DrawCel`]'s second overload,
[`CImageBlitter::EnableSizing`]).  The row blitters are stateless and shared: every blitter points at the ones in
[`gcImageRowBlitterFactory`].  A pair of formats with no row blitter has no blitter: [`CImageDraw::DrawCel`] logs
that the formats don't match and draws nothing.

Blends round exactly, dividing by 255 to the nearest, all in one place ([`ColourBlend.h`]):
[`BlendOverByte`] adds opacity, [`BlendLerpByte`] mixes a colour by a coverage, [`BlendStraightOverPixel`] draws a
straight alpha pixel over another, and [`BlendPremultipliedByte`] is what a window's transparent canvases are copied
with.  They are integer, worked in [`size`], so they are 16 bits on the W65C816.

## Copying

A [`CImageCopier`] copies a rectangle of one image into another whatever their layouts: the channels of the source's
that the destination has, in the destination's types, the destination's other channels left as they were.  The image
readers and writers use it (a PNG's decoded rows into the image, a row a call), and the canvases' backends.

It copies a row at a time where it can.  [`CImageCopier::MapBytes`] pairs the channels the two accessors reach: if
each pair is whole bytes of one type in both images, the copy is a map of bytes, each byte of the destination's pixel
a byte of the source's, backwards for a channel whose bytes are reversed in one image only (a PNG's 16 bit samples).
A map that is the whole pixel in place is copied by [`CImageRowBlitterContiguous`], any other by
[`CImageRowBlitterByteMapped`].  Otherwise (a channel of another type, or of bits) each pixel is got through the
source's accessor and set through the destination's, as it is when the two images' data overlap: an image copied
into itself goes a pixel at a time from the first, and what that does to pixels still to be read is kept.

The row copy was measured on 2026-12-11, the same sources but the change, Release x64: TestSupportLib's instructions
(callgrind) went from 46.4G to 37.8G and [`CImageCopier::Copy(SImageCopy*)`]'s share of them from 10.1G to 1.4G; on the
W65C816, reading a 512 by 287 RGBA font went from 1,733M cycles to 956M, its copy from over half of that to 64M.

## Blitter cache

Making a blitter is far dearer than using it, so blitters are kept.  Each destination image owns its blitters: a
[`CImageCelBlitterCache`] made the first time it is asked for ([`CImage::GetBlitterCache`]), with one blitter per
cel ([`CImageCelBlitterCache::CreateImageBlitter`], [`CImageCelBlitterCache::GetImageBlitter`]).  The blitters were
made for the image as it was, so the image lets go of its cache whenever its format or size can change:
[`CImage::EndChange`], [`CImage::ReInit`] and [`CImage::CopyIntoInitialised`].

The cache is a field on the image, which isn't clean: it will need rework if another cache needs attaching to
images.  A global lookup of caches, if one is added, must keep nothing alive.

The lifetimes:

- **The destination goes first.**  The image holds its cache, the cache its blitters, each blitter the image: an
  unreachable cycle, freed together when nothing else holds the image.  No global map of caches exists to keep
  them.
- **The cel goes first.**  Cels can be freed while their destination lives on: a window's canvas image outlives the
  cels of child canvases made again on a resize.  So a blitter holds its cel weakly
  ([`CImageBlitter::mwSourceCel`], [Weak References](../standardlib/weak-references.md)): whoever draws with a
  blitter keeps its cel, and once the cel is freed the blitter's cel is NULL.  The cache drops such blitters the
  next time it is used, never while something is being freed.

[`CImageDraw::DrawCel`], WindowLib's image and maps canvas draws, and the maps below all take their blitters from
the destination's cache.  Before the cache, [`CImageDraw::DrawCel`] made a blitter for every draw.

A cache and its blitters are [transient objects](../standardlib/objects.md#transient-objects): never saved.  A saved
image, or a map, holding one is saved with NULL in its place and makes a new one when it is next asked for, and a
blitter made for a stored image doesn't mark the image dirty (`TestImageDrawBlitterCacheNotSaved`).

### A destination that isn't an image of colours

A blitter can only draw into an image whose colours it knows.  A canvas of palette entries (the HCP65's) is drawn
into through a [`CImageBlitterDestination`] instead: its owner gives the two row blitters that make a cel's pixels its
own (one for translucent runs, one for opaque ones) and the colour order they read, and points it at the pixels to
draw into before each blit ([`CImageBlitterDestination::SetPixels`]): their address, width, height and bytes a pixel.
A cache given one ([`CImageCelBlitterCache::SetDestination`]) makes blitters that draw there
([`CImageBlitter::SetDestination`]): each reads the destination's pixels and size when it blits, so one cache's
blitters serve every set of pixels the destination is pointed at, made once for all of them.  The cache's image is
then only the viewport the maps that use it are drawn through.  Only cels of a byte of each colour and a byte of
opacity, in the destination's colour order, are drawn, at their own size: anything else has no blitter.

## Drawing on an image

[`CImageDraw`] draws on an image it is given (a raw pointer: it isn't an object).  Its old calls set pixels in one
colour without blending: [`CImageDraw::DrawPixel`], [`CImageDraw::DrawBox`] (filled or outlined),
[`CImageDraw::DrawLine`].  A box is cut to the image once and filled a row at a time; where the colour is all of a
pixel its rows after the first are copies ([`CImageDraw::FillBox`]).  Its anti-aliased calls fill a vector path and
blend it with straight alpha ([`BlendStraightOverPixel`]); the image must have an opacity channel:

- [`CImageDraw::DrawPath`]: any [`CVectorPath`], in pixels y down or placed by an origin, a scale and which way y
  goes;
- [`CImageDraw::DrawCircle`], [`CImageDraw::DrawSector`], [`CImageDraw::DrawRing`], [`CImageDraw::DrawStroke`],
  [`CImageDraw::DrawPolyline`], [`CImageDraw::DrawPolygon`], [`CImageDraw::DrawRectangle`],
  [`CImageDraw::DrawRoundedRectangle`]: paths made for you.  Angles are degrees, 0 right and 90 up, anticlockwise.

Each call is one path, blended once.  A line of several pieces (a chevron, a tick, a flowchart's edge, a node
editor's link) is drawn as one path, a [`CImageDraw::DrawPolyline`] or a [`CImageDraw::DrawPath`] of several
strokes, never a stroke a piece: where pieces drawn one by one overlap, their edges are blended twice, darker, and
with a translucent colour visibly so.  The flowchart's edges and the node editor's links have round joins, keeping
the look their dots and round ended steps had.

[`CImageDraw::DrawSemicircle`] is a [`CImageDraw::DrawRing`] (a filled one has no hole): WindowLib's jewel buttons
and scroll bars are drawn with it.

## Vector drawing

One vector path and one coverage rasteriser draw every 2D shape: GerberLib's apertures and regions,
[`CImageDraw`]'s shapes and [`CGeometryMap`]'s lines, circles and polygons.  New 2D drawing goes through
[`CVectorPath`] and [`CImageDraw::DrawPath`] too.

```mermaid
flowchart TB
    accTitle: How shapes become pixels: the shape builders, CVectorPath and the rasterisers
    draw["CImageDraw<br>strokes, polylines, circles,<br>rings, polygons, paths"] --> shapes["VectorShapes.h<br>the stroke builder, arc strokes,<br>rings, sectors, rectangles"]
    geometry["CGeometryMap<br>lines, polylines,<br>circles, polygons"] --> shapes
    gerber["GerberLib<br>apertures and regions"] --> shapes
    shapes --> path["CVectorPath<br>lines, arcs, cubics"]
    draw --> path
    geometry --> path
    gerber --> path
    path --> vector["CVectorRasteriser<br>places the path in pixels,<br>flattens arcs"]
    vector --> coverage["CCoverageRasteriser<br>lines and quadratics<br>to integer coverage"]
    truetype["CTrueTypeRasteriser<br>glyph outlines"] --> coverage
```

- A [`CVectorPath`] is parts, each a set of closed contours of straight edges and circular arcs filled by the
  non-zero rule.  A part with exposure on adds to what the parts before it drew; exposure off erases it (Gerber's
  clear polarity).  Cubic Béziers ([`CVectorPath::CubicTo`]) are flattened to lines as they are added, by
  [`FlattenVectorCubic`], to a tolerance in the path's units, not in pixels as arcs are; every path with a cubic is
  drawn in pixels.  [`VectorShapes.h`] adds the stroke
  builder (below), arc strokes, obrounds, regular polygons, rectangles, rounded rectangles, sectors and rings.
- A [`CVectorRasteriser`] places a path in pixels (an origin, a scale and y up or down,
  [`CVectorRasteriser::SetTransform`]) and fills it into a grid of coverage, 0 to 255.
- A [`CCoverageRasteriser`] does the filling, as font-rs and FreeType do: each pixel cell accumulates the cover and
  area of the edges crossing it, and a sweep along each row turns them into exact area coverage.  Positions are
  1/256 of a pixel ([`SCoverageSubpixel`]) and every sum is integer, so every build and target makes the same
  pixels.  The TrueType rasteriser uses it too ([Fonts](fonts.md)).

Arcs are flattened onto a grid of angles shared by every arc of a circle: a multiple of 8 steps a turn, chosen from
a tolerance of 0.05 pixels (at most 65,536), the cosines and sines worked out for one octant and mirrored, so the
grid is exactly symmetric about the axes and diagonals.  Vertices sit at r·sqrt(a/sin a) from the centre so the
flattened arc has the circle's area, and an arc ending on a grid angle gets that grid vertex.  So a quarter circle
covers exactly the pixels of the half it is part of, and mirrored shapes cover mirrored pixels; quarter turns can
still differ by 1 in 255, as the rasteriser cuts rows and columns differently.

Floating point is software on the 65s, where an [`atan2`] is over 100,000 cycles, so arcs are drawn with as little of
it as gives the same pixels.  A path's bounds ([`CVectorPath::CalculateBounds`]) need no angles: an arc reaches past
its ends only straight right, up, left or down of its centre, and which of those it passes is told by the signs of
products of its ends.  The steps to a circle are kept from one arc to the next and worked out again only for a radius
that may have others ([`CVectorRasteriser::SetArcSteps`]), and each point is put in the grid once.

### Strokes

Every thick line is built by one function, [`AddVectorPolylineStroke`]: a line through points, a radius either
side, with butt, square or round caps ([`EVectorCap`]) and mitred, round or bevelled joins ([`EVectorJoin`]).  It
adds a quadrilateral for each segment, a piece filling the outside of each join (a mitre to ten times the radius,
then a bevel, as Java's BasicStroke), and a cap at each end of an open polyline, every one winding counterclockwise
in the one path, so the non-zero rule fills where they overlap once.  Round caps and joins are arcs, flattened on
the shared grid of angles.  A point repeating the one before is dropped, as is a closed polyline's repeated end; a
polyline that goes nowhere is a dot (a circle when round, a square when square, nothing when butt).
[`AddVectorStroke`] is its two point, round capped case, a stadium of one contour; [`CImageDraw::DrawPolyline`],
[`CImageDraw::DrawStroke`] and [`CGeometryMap`]'s lines and polylines are built with them.  The strokes were built
from StrokePlan.txt, finished and deleted 2026-12-12; 3599e795e is the last commit that has it.

Curves are flattened in one place each, never by another flattener: circular arcs by [`CVectorRasteriser`], cubics
to points by [`FlattenVectorCubic`] (Wang's formula, the points [`VectorCubicPoint`] gives), and an arc of an ellipse,
which a path can't hold, to points by [`VectorEllipseArcPoints`] (enough edges that none strays more than a tolerance
from the circle of the larger radius).  A node editor's link is a level cubic flattened and stroked as one polyline.

## Maps

A canvas draws [`CMaps`]: an ordered list of maps blitted onto a viewport image at a viewport position
([`CMaps::Blit`]).  A map is a [`CBaseMap`]; the maps of cels are [`CBlockMap`]s, which make blitters from the
viewport's cache ([`CBlockMap::CreateCelBlitters`]).

| Map | Holds | Used for |
|---|---|---|
| [`CTileMap`] | layers of tiles in a grid ([`CTileLayerCel`]) | fixed width text, tile sets |
| [`CSpriteMap`] | cels at positions | proportional text, icons |
| [`CGeometryMap`] | shapes in colours, and borrowed cels | text decorations, LogiCim's circuits |

Each has a page of its own, made from the description beside its header: [CBaseMap](classes/CBaseMap.md),
[CBlockMap](classes/CBlockMap.md), [CSpriteMap](classes/CSpriteMap.md), [CTileMap](classes/CTileMap.md) and
[CGeometryMap](classes/CGeometryMap.md).

[`CTileMapGenerator`] generates a tile map's tiles from patterns, brushes of cels and grid sources
([`CTileCelGenerator`], [`CTileCelBrush`], [`CTileGridSource`]).  It is a transient tool too, and
[`CTileMapGenerator::Init`] takes the lifetime of the map it generates; the map's layers are made as the map is.

### Sprite maps

A sprite is plain data, an [`SSprite`]: a position and the index of its cel.  The map keeps each cel it draws once
(its cel table) with one blitter for it, and finds a cel's index through a hash map, so laid out text has a cel and
a blitter for each character it uses, however many glyphs it has.  [`CSpriteMap::AddSprite`] adds one;
[`CSpriteMap::RemoveSprites`] cuts the list.  A NULL cel isn't added.  The map keeps every cel it has drawn until
its owner clears it ([`CSpriteMap::Clear`]): [`CSpriteMap::EndChange`] doesn't take out the cels no sprite uses, so
a label's changing digits find their cels again.

Sprites were objects (CSprite, deleted 2026-10-24): one object per glyph made the object system's distance walks the
cost of laying text out ([Fonts](fonts.md#what-text-costs)).  So sprite maps are made like geometry maps, plain
sprites and a table of cels, rather than the cels being made plain data.  The cels stay objects: they are shared
between maps, polymorphic (transparent and masked cels), and weakly held by their blitters.

Every map saves (2026-12-20): [`CMapViewport`], [`CMaps`], each map, a tile map's layers and the cels they draw.  A
map's own Save writes what isn't an object (sprites, rows and tiles, a boolean layer's bits, a geometry map's commands
and points); its cache and blitters are transient, so load as NULL and are made again on the next draw that ensures
them.  The sprite map, the tile layer and the geometry map find a cel's index through one lookup ([`AddImageCel`],
[`CMapImageCelIndex`]), keyed by the cel's [`OIndex`] (a loaded cel can be a hollow) and made again on the first cel
added after loading ([`IndexImageCels`]), as Load runs before the cels are pointed to.  The viewport image is still
saved with the maps ([Not done](#not-done)); the test takes it away before saving.

### Geometry maps

A [`CGeometryMap`] is a list of plain commands ([`SGeometryCommand`]), each with its bounds in map pixels (right
and bottom exclusive) and a colour:

- rectangles ([`CGeometryMap::AddRectangle`]), filled without anti-aliasing, and rows of dots
  ([`CGeometryMap::AddDots`]): a rectangle filled as dots and gaps across it, which is a dotted line in one command;
- lines with square, round or butt caps ([`EGeometryLineCap`]), circles, filled circles, polygons (non-zero) and
  polylines (mitred joins, square capped when open), anti-aliased through [`CVectorRasteriser`]; lines and
  polylines are [`AddVectorPolylineStroke`]'s.  Lines meeting end to end are one polyline, so a corner is blended
  once.  Points are pixel centres: a whole number is the middle of a pixel;
- sprites ([`CGeometryMap::AddSprite`]): a cel of premultiplied colour blitted over what is there, and tiles
  ([`CGeometryMap::AddTile`]): a cel copied over what is there.  The map holds these cels, each once
  ([`CGeometryMap::maCels`]), and a command names its cel by its index, so the commands stay plain data.

A shape is blended as a translucent cel is: its colour is mixed with what is there by its alpha
([`BlendLerpByte`]), and where the viewport has opacity the shape adds to it ([`BlendOverByte`]), which on a canvas
cleared to nothing leaves premultiplied pixels like a cel's.  [`CImageDraw`] couldn't be used for this: its boxes
overwrite and its shapes blend straight alpha.  So [`CImageDraw`]'s coverage walk and [`CGeometryMap`]'s are two
loops, their blends different on purpose (straight alpha, and a cel's lerp and over); only their double loop is
shared.

LogiCim's component outlines, brackets and selection boxes are polylines, blended once at their corners.  Its wires
stay a command a segment, as grouping them by shared ends would be a pass on every paint.  Lines meeting in a T (one
ending on the middle of another) stay a command each, their overlap only a line's square end.

## Rectangles

A rectangle is the header-only template [`CRectangle`]`<V, M, N>`: V a 2D vector type, M its component and N a type
twice as wide, so [`CRectangle::GetArea`] can't overflow (as [`SVec2`]'s N).  Right and bottom are exclusive: left
0 to right 1 is a width of 1.  [`CRectangle::SetPos`] says where its top left goes and [`CRectangle::Move`] how far it
moves, into another's space say; its size stays.  The concrete rectangles are named after their vector:

| Class | Vector | For |
|---|---|---|
| [`CInt32Rect`] | [`SInt32Vec2`] | pixels: images, cels, clips, damage |
| CFloat64Rect ([`Float64Rect.h`]) | [`SFloat64Vec2`] | real units: GerberLib's bounds in millimetres |

The methods that treat a point as the pixel below and right of it are on [`CInt32Rect`] only, not the template:
[`CInt32Rect::GrowToContain`] (which grows by one past the point) and the texture coordinate getters.  A new kind
is a subclass named after its vector, `C<Type>Rect`.

## Tests

| Test | Covers |
|---|---|
| [`TestSupportLib/TestImage.cpp`] | the copier over pairs of layouts against a copy a pixel at a time, and which way each is copied; a source whose data moves between rows; an image into itself |
| [`TestSupportLib/TestImageResampler.cpp`] | the filters: bilinear's integer and float maths, bicubic's overshoot and its rows over 64 KB, the smart filter's edges, the box's averages (halving, an eighth, thirds) and flat images staying flat, the modifier keeping the channels |
| [`TestSupportLib/TestImageCel.cpp`] | cropping a cel's transparent border (by its alpha, a mask and a colour); cels of each kind saved and loaded through a Codabase and a named object file, plain and described, sharing their image |
| [`TestSupportLib/TestImageDraw.cpp`] | boxes (the whole image's outline too), lines, shapes, a translucent polyline blended once at its corners and each cap's and join's pixels, semicircle symmetry, cels onto every format, sizing, the blitter cache's lifetimes (cel freed first, destination first, shared cels, freed together) and that it isn't saved; with `STROKE_PICTURES` set it saves a picture of its strokes, to look at |
| [`TestSupportLib/TestVectorPath.cpp`] | cubic flattening and its area, [`FlattenVectorCubic`]'s points; each cap and join of a stroke, closed and open, a doubled point, a turn back, a dot, measured by the area its coverage adds up to; ellipse arcs' points, edges and ends |
| [`TestSupportLib/TestMaps.cpp`] | tile and sprite maps, shared cels, clipped blits; a destination's blitter drawing its runs into pixels pointed at anew, clipped, and refused for another colour order or sizing; a view of every kind of map saved and loaded through a Codabase and a named object file, drawing the same pixels again |
| [`TestSupportLib/TestGeometryMap.cpp`] | every command, opacity, viewports, colour orders, bounds, the cels it holds; with `STROKE_PICTURES` set a picture of its lines and polylines |
| [`TestSupportLib/TestRectangle.cpp`] | clipping, area, points, 16 bit and float rectangles |

## Not done

- A global map of blitter caches (by destination, or destination and cel), which would make the sprite and tile
  layers' blitter pointers and [`CBlockMap::ClearCelBlitters`] unnecessary.  Its design isn't finished; eviction and
  lifetimes come first.
- Formats without a row blitter have no blitter at all: an accessor based fallback is a stub in
  [`CImageBlitter::CreateImageRowBlitters`].
- Saving maps' viewports: a saved map saves the image it draws onto, its viewport, with it, and whether it should
  isn't confirmed yet; an owner that doesn't want it saved gives the maps NULL first.  The maps' contents save
  (2026-12-20).
- Whether plain sprites made laying text out faster wasn't measured.
- A cubic segment flattened by the rasteriser, in pixels as arcs are: it waits for a path with a cubic that isn't
  drawn in pixels.
- The IDE's pictures on the site show its jewels' ticks, chevrons and arrows as drawn before one path each, a few
  pixels different at their joins; they are drawn again when the IDE's look next changes.
