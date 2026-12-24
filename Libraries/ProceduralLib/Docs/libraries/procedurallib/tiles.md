# Tiles

A tile is a flat square slice of a material, for an image that is to be laid side by side with no seam. It has two
parts: [`CMeshTile`], a generator whose settings say where the slice is, and [`CSolidTile`], the texture that reads
the material there and makes its opposite edges the same.

A slice of a solid texture has a seam unless everything the texture is made of repeats after the tile's size. So the
material is first asked whether it does, and the parts that can are made to; what's left is blended at the edges.

## Repeating

[`CSolidTexture::Repeats`] is given a period ([`SSolidPeriod`]): how far on along each axis the texture is to be the
same again, 0 along an axis it needn't be. The period is taken into the texture's own space first, so a noise a quarter
of a unit in scale repeats after four of its own units to one of the world's. The answer is an [`ESolidRepeats`]:

- [`SRS_AsItIs`]: it's the same already. What's the same everywhere is (a flat colour, a slope, a cavity of no shape),
  and so is a checker after an even number of cubes and a gradient's bands after a whole number of them.
- [`SRS_Wrapped`]: it's the same if it's sampled with its lattice wrapped ([`CSolidTexture::SampleWrapped`]). Noise,
  cells and bricks are, after a whole number of their own units. Bricks need as many rows as move them along by whole
  bricks as well: an even number, for a wall's.
- [`SRS_Never`]: rings round an axis, shells round a point, a cavity of a shape, and anything whose units don't go
  into the period. A texture turned between the axes the period is along never repeats, unless it's the same
  everywhere.

A length within a thousandth of a whole number counts as one ([`CSolidTexture::IsWhole`]).

An operator says it repeats as it is, as it does if its inputs do. Each input is then asked in turn, with the period in
the operator's space, by whoever has the graph: HCP65-Sculpt's node graph is what knows a texture's inputs.

[`CSolidRepeated`] stands in a graph for a texture that is to be sampled wrapped. The texture itself isn't changed and
no file says it repeats, as the period is the tile's and not the material's. One read by two operators placed
differently has one of these for each.

## The slice

[`CSolidTile`] is a square about the origin of its own space, facing z, with x to its right and y up. It reads its
material where that square would be turned to face up, to the front or to the side ([`ESolidTileFacing`]), a depth out
from the material's origin. A depth of 0 is often a bad place to cut: a wall's bricks start there, so the slice would be
all mortar. So [`CMeshTile`]'s is a twentieth of a unit to begin with.

Its opposite edges are always the same, if it has any blend. In a strip along its right edge the material is blended
with the material a tile's width to the left, which is what carries on past the left edge. All of it is that at the edge
itself, so what's there is what is at the left edge. The top is blended with the bottom in the same way. The share
rises smoothly, so no crease shows where a strip starts.

A material that repeats is the same in both places, so its strip is as it was. In one with only some parts that repeat,
only the others are seen twice in the strip. With no blend a seam shows wherever something doesn't repeat.

## The image

[`CMeshTile::MakeImageMesh`] is the square facing z with UVs that cover the whole image, and
[`CMeshTile::MakeImageTexture`] what to bake on it. Baked so, the image has no gutter, and its normals are x to the
right of it, y up it and z out of it, whichever way the tile faces: a normal map in tangent space, as other programs
read one with its green up.

On the tile's own mesh the texture is the same one, turned as the tile is ([`CMeshTile::PlaceTexture`]), so what's
seen of the tile is what its image will be.

## Tests

[`TestProceduralLib/TestMeshTile.cpp`]: each texture's answer for periods that go into it and ones that don't, and that
one sampled wrapped is the same a period on where it wasn't before; a tile's opposite edges the same with a blend,
different without, and nothing changed outside the strips; the square each facing makes; and an image's rows and
normals.

## Not done

- A texture's scale isn't changed to go into a tile it nearly goes into. A noise of 0.35 in a tile of 1 is blended,
  where 0.333 would repeat.
- The strip's blend is an average of two places, so a pattern with sharp edges looks doubled there. A blend that chooses
  by height, or a cut along the line where the two differ least, would hide it better.
