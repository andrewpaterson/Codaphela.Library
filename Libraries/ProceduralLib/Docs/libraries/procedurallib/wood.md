# Wood

A grown skeleton ([Growth](growth.md)) is points and radii. This is how it becomes a tree's mesh, with bark that runs
along every branch.

- [`CStems`] strings the skeleton's points into stems, and gives a trunk its flare and its roots.
- [`CShapeStems`] is the thick stems as one solid, each branch blended into the one it grows from.
- [`CMeshWood`] makes the mesh: that solid as an isosurface, and a tube round every thinner stem.
- [`CSolidStems`] reads a texture along the stems, so its grain follows them.
- [`CMeshGrown`] is a [generator](generators.md) that puts them together, and [leaves](leaves.md) on them. It's what a
  tree and a [climber](climbers.md) share.
- [`CMeshTree`] is the tree.

## Stems

A stem is a line of joints from its foot to its end: a trunk, a root or a branch. A branch's first joint is on the axis
of the stem it's from, with the branch's own radius, so it starts inside. A stem's parent is always before it.

The growth says which way a stem goes on where it forks, so a stem follows that and each side branch starts another.

Two things are added that a skeleton hasn't. A trunk widens towards the ground ([`SStemRoots`]'s `fFlare`), and roots go
out from its foot and down.

## Thick stems are one solid

Each length between two joints is a round one, tapering, with a ball at each end. A stem is the nearest of its lengths.
Stems are blended one after another in their order, each over a share of its own thickness at its foot, so a twig barely
marks a trunk and a limb runs into it smoothly.

The blend is a parabola between the two distances. Where they're equal it's nearer than either by a quarter of how far
the blend reaches. Its slope is always a mix of the two slopes, so blending any number of distances gives one that
changes no faster than a point moves. That makes it a bound, which is what the [mesher](isosurface.md) needs.

The lengths are in a tree of boxes. Only those near a point are asked, since one further than the nearest by more than a
blend reaches can't change it.

## Thin stems are tubes

A solid has to be meshed with cells about as small as its thinnest stem, so every twig in it would make the whole trunk
finer. So the solid is only of stems at least a share of the trunk's thickness (the tree's Solid setting), and the rest
are tubes.

- A tube has a ring of corners at each joint. The rings turn no more than the stem does, so the tube isn't twisted.
- It's closed: flat at its foot, which is inside what it grows from, and to a point at its end.
- A stem that's thick enough only part of the way has a tube from where the solid ends, with a ring as wide.
- A thinner tube has fewer sides, three at least.

The solid and the tubes are separate closed parts of one mesh. They pass through each other where a tube starts.

## Bark

### On the solid

Bark's texture has its grain up and down. [`CSolidStems`] reads a point where it would be if its stem stood upright at
the origin: how far along the stem it is becomes its height, and the way the stem goes is turned to straight up.

Where stems blend, the texture is read on each and what's read is mixed by the shares the solid was. So the grain turns
from the trunk's to the branch's through the join. Each stem reads the texture somewhere of its own, so no two match.

### On the tubes

A tree has thousands of twigs. Unwrapped, each would have a texel or two. They share an image instead, a sheet
([`CMeshSheet`], [Generators](generators.md#sheets)), which has [`MESH_WOOD_STRIPS`] strips of bark, each for tubes
twice as thick as the last.

Once round a tube is once across the strip nearest its thickness. Along the tube the UVs go up the strip and back down,
so they never jump. Which height a tube starts at is by its number, so twigs side by side differ.

The strips are baked from upright tubes of those thicknesses.

## The tree

[`CMeshTree`]'s settings are the growth's, then these:

| Setting | Does |
|---|---|
| Joint length | the tree's scale: longer joints make a larger tree of the same shape |
| Thickness | how thick a twig is, and so everything under it |
| Roots | how many each trunk has |
| Flare | how much wider a trunk is at its foot: 1 is twice as wide |
| Solid | how thick a stem of the solid is at least, a share of the trunk's thickness; 0 for tubes all through |
| Sides | how many sides the thickest tubes have |
| Trees | how many are planted, grown together so that each has what light the others leave |
| Spread | how far from the first the others may stand, in lengths of stem |
| Sun, Sun around, Sun height | the sun's share of the light and where it is ([growth](growth.md#light)) |
| Leaves, Leaf years | how many are round each joint, and how many years' stems have them |
| Leaf size | in joints' lengths, so a larger tree has larger leaves |
| Leaf angle, Leaf droop | how they lie |
| Leaf width to Leaf rows | a [leaf's outline](leaves.md#a-leafs-outline) and how it's bent |
| Leaf faces | how many triangles all the leaves have at most |

It has two slots, the bark and the leaf, and two sheets, the twigs' of the bark's material and the leaves' of the
leaf's. No face is of the leaf slot itself.

What's grown is kept until a setting of the wood's changes. So placing a texture on the tree, or giving it another kind
of leaf, doesn't grow it again. Coarse, it's grown the same and is tubes all through, with half as many sides and a
quarter as many leaves.

### Species

[`CMeshTree`]'s presets are ten species: oak, birch, fir, willow, bush, cherry, plane, poplar, pine and ginkgo
([`TreeSpecies.h`]). Each is an [`SPlantSpecies`]:

- the settings of its shape that aren't the tree's defaults;
- its needs ([`SPlantNeeds`]), kept apart from its shape: so far how little light a branch lives with, which becomes the
  tree's Shedding;
- its bark and its leaf ([`SSolidBark`], [`SSolidLeaf`]), as numbers that [`MakeSolidBark`] and [`MakeSolidLeaf`] make
  the materials from, and for one in blossom its petals' and centres' ([`SPlantFlower`]).

Choosing one leaves the tree's age, its seed, how many trees there are, the sun and the leaves' and blossom's limits as
they were.
The numbers were set by looking at the trees they make, at 10 to 30 years and with several seeds, not from measured
ones (2026-12-28). With each of 16 seeds a species grows on from 4 years to at least 20, and none dies back to a stump.
At 12 and 18 years, with seed 1:

| Species | Height | Spread | Branches |
|---|---|---|---|
| Oak | 5.1, 8.2 | 2.2, 3.9 | 232, 1,016 |
| Birch | 5.9, 11.1 | 1.8, 3.3 | 143, 854 |
| Fir | 7.6, 16.6 | 3.3, 6.6 | 1,476, 10,506 |
| Willow | 5.1, 8.5 | 2.6, 4.4 | 673, 2,604 |
| Bush | 0.9, 1.4 | 0.8, 1.2 | 1,998, 6,357 |
| Cherry | 3.8, 6.0 | 1.8, 2.9 | 313, 950 |
| Plane | 6.4, 10.6 | 2.5, 3.5 | 422, 1,227 |
| Poplar | 11.8, 22.2 | 2.0, 2.8 | 1,150, 4,994 |
| Pine | 7.5, 17.0 | 2.2, 3.8 | 484, 3,084 |
| Ginkgo | 7.4, 13.6 | 2.4, 3.7 | 452, 1,846 |

The cherry is in blossom, [flowers](leaves.md#flowers) round the joints that would have leaves, and has no leaves yet.
Any tree may be in blossom. A willow's leaf is a whole hanging twig: a long stalk with
[leaflets](leaves.md#a-leafs-outline) along it. Its branches go up, and only the twigs hang.

A bark is one of three kinds ([`ESolidBark`]): plates with furrows between, as an oak's; smooth with marks across it, as
a birch's and a cherry's; or in flakes, as a plane's. A plate slopes down to its furrows over a quarter of its shorter
side. Until 2026-12-28 it was a quarter of how far across it was, so a birch's flat plates were all slope and it came
out grey.

`SiberCity/Tools/TreeBuilder` draws the species with a path tracer, for a look at one with all its leaves.

### What it measured

Release x64, the default tree without its leaves (2026-12-24). Its leaves take 0.1 to 0.2 s more, 0.4 s at 30 years:

| Age | Points | Faces | Seconds | Coarse faces | Coarse seconds |
|---|---|---|---|---|---|
| 10 | 544 | 17,564 | 0.53 | 4,454 | 0.004 |
| 15 | 1,744 | 26,114 | 0.49 | 13,864 | 0.016 |
| 20 | 4,559 | 51,808 | 0.45 | 35,970 | 0.042 |
| 25 | 9,619 | 100,296 | 0.43 | 75,530 | 0.11 |
| 30 | 18,988 | 193,814 | 0.57 | 149,780 | 0.24 |

Nearly all of a whole tree's time is meshing the solid, which is 0.3 to 0.5 s whatever the age, because its cells are
sized by its thinnest stem. Thinner stems in the solid cost much more. With those a quarter of the trunk's thickness a
20 year old has 21 limbs in it; with an eighth it has 69, and takes 4 s.

## Not done

- A stem pointing straight down has a jump in its bark, as there's no one way to turn it upright.
- Where a tube leaves the solid the bark changes from the solid's texture to the strips', which don't line up.
- A tube passes into what it grows from with no blend, which shows on one just too thin for the solid.
- Two stems that grow through each other are blended if both are thick, as if one grew from the other.

- A bush has one short stem from the ground, and not several.

Its tests are `TestProceduralLib/TestShapeStems.cpp`, `TestProceduralLib/TestMeshTree.cpp` and
`TestProceduralLib/TestTreeSpecies.cpp`; the times are printed
when `TREE_REPORT` is set, and `TREE_FILE` names a file the trees' triangles are written to.
