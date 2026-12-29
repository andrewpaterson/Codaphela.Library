# Leaves

A leaf is a real shape, a few triangles, and not a picture of one on a rectangle. Neither renderer here can cut a shape
out of a picture.

- [`CLeaf`] is one leaf: an outline from a few settings, folded and bent.
- [`CMeshLeaves`] puts copies of a few leaves on a mesh, and makes the image they share.
- [`CMeshFlowers`] puts flowers on a mesh, whose petals are leaves.
- [`CMeshFoliage`] is what the two share: where they go on a growth's stems, and how many are kept.
- [`CMeshPart`] is what both leaves and [wood](wood.md) are added to a mesh through.

## A leaf's outline

A leaf is 1 long, from its foot along y, and faces z. [`SLeaf`] is its settings.

A blade's edge is so far from the middle at each place along it ([`CLeaf::Edge`]): a hump, 1 at its widest place and
nothing at its ends. One setting says where it's widest and another how pointed its ends are. As the edge is one
distance for each place, it never crosses itself, whatever the settings.

Lobes take a share off that distance between them. A few deep ones are an oak's and many shallow ones are teeth. The
rows of faces then fall at the lobes' ends and between them, so a leaf with lobes has two rows for each at least.

With leaflets it's a stalk with pairs of narrow blades along it, as a rowan's leaf, a fern's, or a sprig of a fir's
needles. Each pair reaches where a blade's edge would be there. They all lean the same way and each fills most of its
room on the stalk, so none lies over the next. The stalk has a row for every 20 degrees it's bent.

Then it's bent. Each half is turned up about the middle by the fold, and the whole is bent back along an arc by the
curl. Neither changes a length along the leaf.

There are [`LEAF_VARIANTS`] of a kind, four, a little unlike in width, lobes, fold and curl.

## Leaves on a mesh

Each leaf added is a copy of one variant, with its own foot, way, face and size ([`SMeshLeaf`]).

It has its faces once, and is seen from both sides. The generator says that its sheet is two sided
([`CMeshGenerator::IsSheetTwoSided`]), and whoever draws it gives it a
[two sided material](../supportlib/scenes.md#two-sided-materials). A program that doesn't sees half the leaves.

The other way is to give each leaf its faces twice, once for each side. A trial of both on the same leaves, in Release
x64 on a quiet machine, took these milliseconds a frame (2026-12-24, the second of two runs):

| Triangles seen from one side | Rasteriser, twice | Rasteriser, both sides | Vulkan, twice | Vulkan, both sides |
|---|---|---|---|---|
| 100,000 | 24 | 20 | 14 | 13 |
| 300,000 | 54 | 39 | 23 | 18 |
| 1,000,000 | 153 | 106 | 51 | 33 |
| 3,000,000 | 446 | 298 | 130 | 70 |

So with many leaves a material drawn from both sides is faster in both renderers, by a fifth to nearly a half, and the
mesh has half the leaves' faces. The trial lit the backs by the fronts' normals.

### One image

All of them share one image, a sheet ([Generators](generators.md#sheets)), with each variant in it once, pressed flat.
So the image is as large for fifty thousand leaves as for one.

A leaf narrower than [`MESH_LEAVES_NARROWEST`], a blade of grass, has as much of the image across as one that wide. With
its own width it would be a texel across or less, and none of them would be its own.

The sheet's mesh is where the leaf's material is read. Each variant is there 1 long, with its foot at the origin, along
y, and its middle at x 0. So a material says what a leaf is like and not how large it is, and can tell where the leaf's
middle and edges are. The variants are [`MESH_LEAVES_APART`] apart in z, so no two are of the same part of a texture.

### On a growth's stems

[`CMeshFoliage::AddFoliage`] puts leaves on a [growth](growth.md)'s stems, on those that grew in the last so many years:

- So many are evenly round each joint, and an end has one more that goes on from it.
- Each leans out from its stem by an angle and is turned down by a droop.
- It faces between up and the way its stem goes.

A limit says how many faces all of them have at most. If there'd be more, each leaf is kept or not by a number of its
own, and those kept are larger to cover as much, up to [`MESH_FOLIAGE_LARGER`] times. So a tree allowed fewer leaves has
some of those it had, and not others.

A [tree](wood.md#the-tree) has 50,000 as its limit to start with, and a quarter of its limit when it's made coarsely.

## Flowers

A flower ([`SFlower`]) is rings of petals round a centre. A petal is a leaf of another shape, added as any leaf is, so
it has its faces once and a sheet with [`LEAF_VARIANTS`] kinds.

- A ring's petals are evenly round the flower, their feet on the centre's edge. Each ring is turned half a petal from
  the one outside it.
- From the outer ring to the inner one, how far the petals lean out goes from one angle to another, and so does their
  size. A daisy is one ring that lies nearly flat. A rose is five, the inner ones closed.
- Petals aren't kept apart. In a flower with many they pass through each other.
- The centre is a low dome of 32 triangles, closed underneath. A flower may have none.

A flower's length is an outer petal's. It's placed as a leaf is, and faces the way a leaf there would go. So blossom is
put on a tree's young stems by the same code its leaves are, with a limit of faces in the same way.

Leaves are on every young shoot, and blossom only on some: 40 in 100, each chosen by its number, with flowers at every
joint or at none. A shoot is what a stem grew in one year. Until 2026-12-29 every young shoot had flowers, and they
hid the leaves.

The petals and the centre each have a slot, and so a material and a sheet, of their own. The centre's sheet
([`CMeshFlowers::MakeCentreSheet`]) is a disc of radius 1 about the origin, facing z, where its material is read.

## Adding to a mesh

What makes wood and leaves knows each corner's normal. [`CMeshPart`] takes corners with their normals and faces with
their UVs, and gives the faces the normals once everything is added ([`CMeshPart::Finish`]).

It waits until then because a mesh keeps its corners' normals after its faces' own, so each face added after them would
move them all.

## Not done

- A leaf has no thickness and isn't seen through: light from behind doesn't show in it.
- There's no less detail with distance. Leaves far away cost as much as near ones.
- Leaves aren't kept apart: two may pass through each other or through a twig.
- A leaf has no stalk of its own, unless it has leaflets.

Its tests are `TestProceduralLib/TestMeshLeaves.cpp`.
