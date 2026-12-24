# Generators

A generator makes something from a table of settings and a seed: a rock here, and trees, plants and climbers later.
Every generator is a [`CMeshGenerator`], which is a source modifier. So a mesh editor's stack makes its mesh, and a
panel shows its settings, as for a box. HCP65-Sculpt makes them with the mouse, as it does primitives.

## What a generator is

A class derived from [`CMeshGenerator`] gives three things:

- A table of its settings, an [`SMeshModifierParameter`] each: a name, a kind, a range and a default.
- Its mesh ([`CMeshSourceModifier::Generate`]), added to the editor it's given.
- Its solid ([`CMeshGenerator::MakeShape`]), if the mesh is of one. A holder uses it for the mesh's normals, to join
  and cut it with other solids, and for a material's dirt and wear. A mesh that isn't one solid's gives none.

### Settings

The settings are numbers, in the table's order, up to [`MESH_GENERATOR_SETTINGS`] of them. Each is kept to its range as
it's set, so what's made can't be more work than the range allows.

A holder keeps them as numbers too. A setting added at the table's end is its default for one kept before it was there,
so a new setting's default has to make what was made without it.

### The seed

The settings and the seed say everything about what's made. It's the same bytes each time, on any thread.

What's random is had from the seed and what it's for ([`GeneratorRandom`]), not from a sequence of numbers. The fifth
cut of a rock is the same whether it has five cuts or twenty, so moving a setting changes what it's about and leaves
the rest.

A seed's number says nothing about what it makes, so its units ([`MMPU_Seed`]) tell a panel to put a New button beside
it, which takes the next.

### Coarse, and stopped

[`CMeshGenerator::SetCoarse`] has it make something rougher in less time, for while a setting is dragged.

[`CMeshGenerator::SetStop`] gives it a flag that another thread sets to stop it. A generator looks at the flag as it
works ([`CMeshGenerator::IsStopped`]) and gives up once it's set. What it has made by then is none or part, and
whoever stopped it throws it away.

### Several materials

A mesh keeps a material slot for each of its faces ([`CMeshMaterials`]). A generator says how many slots it has and
what each is called ([`CMeshGenerator::NumSlots`], [`CMeshGenerator::GetSlotName`]) and gives faces their slot as it
adds them ([`CMeshGenerator::GiveSlot`]). Once any face has been given one, a face given none is of the first. What
material is in a slot is the holder's to say.

## Rocks

[`CMeshRock`] is a block with planes cut off it at random, its edges rounded and its surface roughened by noise. The
solid is [`CShapeRock`], and it's meshed as an [isosurface](isosurface.md).

| Setting | Does |
|---|---|
| Radius | half its longest side, before it's roughened |
| Flatness | 0 as high as it's wide, 0.9 a slab |
| Cuts | how many planes are cut off the block, up to 40 |
| Sharpness | 1 the planes meet in edges, 0 they're blended round |
| Roughness | how high the bumps are |
| Rough size | how far across a bump is, a share of the radius |
| Detail | how many of the smallest cells are across it |
| Seed | which rock |

- The block's sides lean a little, by up to a third. Each cut is across a direction even over a sphere, between 0.62
  and 0.97 of the way out to the block's ellipsoid.
- It stands on its pivot, and is scaled so its longest side is twice the radius.
- Every size but the radius is a share of it, and so are the cells it's meshed with. A pebble and a boulder of the same
  settings are the same rock with about as many faces.
- Coarse, its cells are two and a half times as large.

### One shape and not many

The rock could be SupportLib's half spaces in intersections with a [`CShapeDisplaced`] over them. It's one shape
instead, for three reasons:

- A displaced shape asks the shape under it for its gradient at every point, six distances where it isn't exact.
  [`CShapeRock`] finds the distance and the exact gradient in one pass over its planes and one noise.
- An intersection's planes meet in edges. Rounding needs them blended, which is a sum over them in turn.
- A half space has no end, so an intersection of them has none that the mesher can use. The rock finds its corners,
  every point three planes meet at that's outside none of the others, and its bounds are theirs, grown by the bumps.

Its distance is a bound, as the mesher needs: the noise's steepest slope is divided out.

### What it measured

Release x64, on a machine busy with other builds (2026-12-24), roughness 0.5:

| Detail | Faces | Seconds | Coarse faces | Coarse seconds |
|---|---|---|---|---|
| 24 | 1,958 | 0.06 | 478 | 0.02 |
| 48 | 5,388 | 0.20 | 1,450 | 0.05 |
| 96 | 13,480 | 0.44 | 3,954 | 0.14 |

## Not done

- Two bumps may meet within a cell, so a rough rock's mesh can have a corner or an edge where two parts of the surface
  touch (the isosurface's [known limits](isosurface.md#known-limits)). It's closed all the same.
- The trees, plants and climbers. What they'll be made of is grown ([Growth](growth.md)).

Its tests are `TestProceduralLib/TestMeshGenerator.cpp` and `TestProceduralLib/TestMeshRock.cpp`; the times are printed
when `ROCK_REPORT` is set.
