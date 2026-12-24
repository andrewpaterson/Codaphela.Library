# Plants

[`CMeshPlant`] is the generator of a plant that isn't a tree: grass, reeds, a fern, a palm. It's a
[generator](generators.md) as the tree is, with a slot each for its stems, leaves, petals and flowers' centres.

Nothing in it is grown. Each stem is a curve and each leaf's place on it a formula, so it takes a few milliseconds and
has no age.

## Stems

A plant is some stems, from one to 400. They're spread evenly over a circle and lean out from its middle, those further
out leaning more. A plant of one stem has it in the middle.

A stem is part of a circle, in the upright plane it leans in ([`SMeshPlantStem::GetPlace`]). It starts at its lean and
goes over by its bend by its end. It's made as a tube, as a tree's thin branches are ([`CMeshWood`]), and is thinner
towards its end by its taper.

A stem may have no height. Then no tube is made, and its leaves are straight from the ground:

- One stem of no height, with many leaves, is a fern.
- Many stems of no height, with a leaf each, are a tuft of grass. A field of grass isn't one plant.

Everything is measured in the plant's size, one setting. So a larger plant is the same one, larger.

What's random about a stem is by its number. A plant given more stems keeps those it had, where they were.

## Leaves

Leaves are the tree's ([Leaves](leaves.md)), with the same nine settings for their shape
([`MESH_LEAF_PARAMETERS`]). They're at joints up the stem, from one share of its height to another:

- So many are at each joint, evenly round it. One is leaves by turns, and two is pairs.
- Each joint is turned from the last. 137.5 degrees puts no leaf straight over another for many joints.
- The angle they lean out at, and their size, go from the lowest joint's to the top one's. New leaves at the top of a
  plant stand up and are small.

A fern's frond and a palm's are one leaf each, of many leaflets. A palm's leaves all come from the last of its stem,
which is its trunk.

A leaf's face is up, and turned a little towards its stem. So an upright blade curls outwards.

They have a limit of faces, as the tree's do ([`CMeshLeaves::ShareKept`]), and past it there are fewer and larger ones.

## Flowers

A stem may have [flowers](leaves.md#flowers). One alone is at the stem's end and goes on from it, as a daisy's. With
more, the top one is there and the rest are down the stem from it, leaning out all round, larger the lower they are, as
a foxglove's.

Each is on a stalk, a tube of the stem's material. On a stem of no height the stalk is from the ground.

## Kinds

The generator's presets are eight kinds ([`PlantKinds.h`]), each an [`SPlantSpecies`] as a tree's species is. They were
set by looking at the plants they make. With seed 1:

| Kind | Size | Height | Spread | Triangles |
|---|---|---|---|---|
| Grass, 70 blades | 0.35 | 0.23 | 0.45 | 2,240 |
| Reeds, 24 stems | 1.6 | 2.0 | 0.95 | 4,512 |
| Fern, 14 fronds | 0.7 | 0.35 | 0.70 | 2,212 |
| Leafy, 3 stems | 0.5 | 0.46 | 0.33 | 852 |
| Palm, 24 leaves | 4.0 | 4.8 | 2.7 | 5,242 |
| Daisy, 9 flowers | 0.35 | 0.35 | 0.20 | 4,410 |
| Foxglove, 2 stems of 26 flowers | 1.2 | 1.2 | 0.46 | 7,488 |
| Rose, 5 flowers | 0.6 | 0.60 | 0.39 | 4,350 |

Choosing one keeps the seed and the leaves' and flowers' limits.

Each says how much light it needs ([`SPlantNeeds`]). The generator has no use for that. It's for something that places
plants.

## Not done

- A plant has no use for what's about it, as a tree has. Its stems go through what's in their way.
- The tip of a leaf that curls far enough goes under the ground.
- A stem has no branches.
- A fern's leaflets are plain blades, where a real one's are often divided again.

Its tests are `TestProceduralLib/TestMeshPlant.cpp`; `PLANT_REPORT` prints what each kind measures.
