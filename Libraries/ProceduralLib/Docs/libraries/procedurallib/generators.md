# Generators

A generator makes something from a table of settings and a seed: a rock here, trees ([Wood](wood.md)) and
other [plants](plants.md).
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

A setting few will want to change says it's advanced (`bAdvanced`), and a panel shows it apart from the others.

### Presets

A generator can have a list to start from, as the [tree's species](wood.md#species). It says what the list is
([`CMeshGenerator::GetPresetsName`]) and each one's name. [`CMeshGenerator::UsePreset`] gives the generator that one's
settings, and any it doesn't say are their defaults. No note is kept of which it was, so the settings can be changed as
any others.

Some settings say which one of its kind this is and where it stands: the seed, a tree's age, the sun. A preset leaves
those alone ([`CMeshGenerator::KeepsSetting`]).

A preset has a material for each slot as well ([`CMeshGenerator::MakePresetMaterial`]). The generator doesn't use them.
They're for the holder to put in the slots, or not.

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

### What's about it

A generator that grows by what's about it says so ([`CMeshGenerator::UsesSurroundings`]) and is given the meshes there
([`CMeshGenerator::SetSurroundings`], [`CSurroundings`]). The tree is the only one so far
([surroundings](growth.md#surroundings)). They aren't kept with its settings, so whoever has it make its mesh gives them
each time.

### Several materials

A mesh keeps a material slot for each of its faces ([`CMeshMaterials`]). A generator says how many slots it has and
what each is called ([`CMeshGenerator::NumSlots`], [`CMeshGenerator::GetSlotName`]) and gives faces their slot as it
adds them ([`CMeshGenerator::GiveSlot`]). Once any face has been given one, a face given none is of the first. What
material is in a slot is the holder's to say.

### Sheets

Some faces are too many and too small to be unwrapped and baked each for itself, as a tree's twigs are. They share an
image, a sheet ([`CMeshSheet`]). The generator says how many sheets it has and which slot's material each is of
([`CMeshGenerator::NumSheets`], [`CMeshGenerator::GetSheetSlot`]).

- A face of the first sheet has the slot after the last, of the second the one after that, and so on.
- The generator gives such a face its UVs, in layer 0. The holder unwraps only the others.
- [`CMeshGenerator::MakeSheet`] makes the mesh the sheet's image is baked from, laid out over the whole image. The
  holder bakes it with the material of the sheet's slot.
- [`CMeshGenerator::IsSheetTwoSided`] says whether its faces are to be drawn from behind too, as leaves' and petals'
  are, whatever the slot's material says. The holder makes the sheet's material [two
  sided](../supportlib/scenes.md#two-sided-materials).
- [`CMeshSheet::GetImageSize`] says how large the image is for a number of texels a unit. A sheet is worth several times
  as many as other faces (`mfFiner`), since what it's on is small and it's one image for all of them.

A baked bump image holds normals in the mesh's space ([`CMeshBake`]), which say nothing on a face turned another way. So
a sheet is baked with its relief in its colour.

### A texture that follows the mesh

[`CMeshGenerator::PlaceTexture`] gives the texture a slot's is read through on the mesh, which is the texture itself
unless the generator has a way for its grain to go. A tree's bark runs along its branches so
([Wood](wood.md#bark)). A sheet's is read as it is.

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
- Plants and climbers.

Its tests are `TestProceduralLib/TestMeshGenerator.cpp` and `TestProceduralLib/TestMeshRock.cpp`; the times are printed
when `ROCK_REPORT` is set.
