# Growth

[`CGrowth`] grows a plant's stems from settings and a seed, a year at a time. What comes out is a skeleton: points with
a position, a direction and a thickness. Wood and leaves are made of it by others.

The method is Palubicki and others' "Self-organizing tree models for image synthesis" (2009). A plant isn't drawn to a
rule for its shape. Each bud grows by the light it has, so its shape comes of where there was light: branches spread
out, the inside stays open, and one beside a wall grows away from it.

## A year

[`CGrowth::Grow`] does the same things for each year:

1. Every bud's light is found. A bud in the open has 1, less what the parts above it take ([below](#shade)).
2. The light is added up from the ends to the root, so each point knows how much all that's above it has.
3. A side branch with too little light for its size is shed, with all it carries (`fShed`).
4. The light becomes growth (`fVigour`), which goes up from the root and is shared at each fork by how much light each
   way has. A stem's own way on is given more than its sides, or less, by `fTrunk`.
5. A bud with growth for at least one length of stem grows a shoot of so many lengths. One with less waits, and dies
   when it's `iBudYears` old.
6. Each length of a shoot turns from the one before: towards the light (`fLight`), up or down (`fRise`) and a little at
   random (`fWander`). One that would go under the ground, the height of the lowest plant's foot, ends there.

All the buds of a year see the light there was at its start. So none has more for being looked at first.

### Trunk

`fTrunk` says most about what kind of plant it is. The numbers are close together, as the paper's are, since a small
advantage at every fork is a large one by the top:

| `fTrunk` | Makes |
|---|---|
| under 0.5 | a broad crown with no trunk above its first forks |
| 0.52 | a trunk that can be followed to the top, with heavy limbs |
| 0.58 and over | one straight trunk with thin branches, as a fir has |

A stem's end can die by chance (`fForks`), and the buds behind it take over. That's what makes an old oak crooked.

## Shade

[`CGrowthShade`] is a grid of cells as wide as a length of stem. Each point of the plant adds to the shade in its own
cell and in a pyramid of cells under it, each layer wider by a cell each way and half as strong, six layers down.

- Cells count in whole numbers. A branch shed takes its shade away again and leaves exactly what was there.
- Only blocks of cells that something has shaded are kept, so a plant has no box to stay inside.
- [`CGrowthShade::Lighter`] is the way it gets lighter from a place, from the 26 cells about it.

[`CGrowth::AddShade`] has something else shade the plant.

## Clipping

A plant may be clipped each year to a shape ([`SGrowthClip`]), as a hedge is (2026-12-31). It's a block over the ground,
so high and so far out from the outermost planted. It may be narrower at the top (`fTaper`) and have round edges
(`fRound`).

- A year begins with cutting it back to two lengths of stem inside the shape, or a quarter of the
  shape if that's less. The buds at each cut wake, and the shoots
  that year stop at the shape. So what's seen of a hedge is new growth, with leaves on it, however old it is.
- Shade is from above, and by that alone the sides are bare low down. So a clipped plant has four more grids, each
  looked at from one side. A joint has the light from above or from its lightest side, whichever is more.
- It grows 1.6 times as much in a year that it's cut ([`GROWTH_CLIP_VIGOUR`]). Otherwise there isn't enough for all the buds that wake.
- A branch with next to no light is shed, the end of a stem too, so dead wood doesn't fill the inside.
- What's cut doesn't count to how thick its stem is, as as much grows again each year.

A plant with few buds at a joint, or one that's too young to have reached the shape, doesn't fill it.

## Surroundings

[`CSurroundings`] holds meshes about the plant, placed in its space. A plant given them ([`CGrowth::SetSurroundings`])
has less light where they shade it, and grows round them and not through them.

### Light

Each joint's light is found once, when it's grown ([`CSurroundings::GetLight`]), as neither it nor what's about it
moves. Rays go from it to the sky and the sun, and what meets a face is lost.

- 24 rays go to the sky, in three rings. The sky is taken as overcast, brighter overhead, and the rays are spread so
  that each is of as much light as any other.
- One goes to the sun ([`SSurroundingsSun`]), whose share of the light is a setting. The sun matters only through what's
  in its way: a plant in the open doesn't lean to it.
- A joint's light is multiplied by what's left. So the buds beside a wall grow less, and branches there are shed.
- A shoot leans away from what hides the sky on one side, by how much of it is hidden. The lean is level: a roof dims
  what's under it and pushes nothing down.

A ray starts half a length of stem out, so what stands on the ground, or a little under it, isn't shaded by it.

### What's in the way

Before a length is grown, [`CGrowth`] looks for a face between its ends ([`CSurroundings::Meets`]) and for a surface
nearer than half a length to where it would end ([`CSurroundings::Nearest`]). Either turns it to go along the surface
and a little off it. After four turns with nowhere to go the shoot ends there, and so does its stem: the buds behind it
take over.

The first length of a plant may come out through a face's back, so it can be planted a little under the ground.

It's about the lines the stems follow. A limb that thickens later may press into a wall it grew along.

A climber ([`SGrowthClimb`]) holds on to its surroundings instead ([Climbers](climbers.md)).

## The skeleton

An [`SGrowthPoint`] is a joint and the length of stem that ends there.

- A point's parent is always before it. So one pass forwards goes from the root to the ends, and one back goes from the
  ends to the root.
- `iNext` is where its stem goes on. Any other point it's the parent of begins a side branch.
- `sSide` is across the stem, on the side of its first bud. That's where a leaf goes, and `iYear` says how old it is.
- A stem is as thick as what it has ever carried (the pipe model of Shinozaki and others, 1964): where one forks, the
  radii to the power `fThicken` add up to the one below's. A branch that's shed still counts, so no stem gets thinner,
  and none is thicker than its parent.

### The same each time

What's random about a point is had from the seed and the point's number, which counts every point there has been
([`GeneratorRandom`]). So the same settings and seed make the same plant.

A plant grown for 20 years passes through what one grown for 10 is, to the bit. Growing ten years and then ten more is
the same as growing twenty.

## What it measured

Release x64, on a machine busy with other builds (2026-12-24), the settings [`SGrowth::Init`] gives but for `fTrunk`:

| `fTrunk` | Years | Points | Height | Seconds |
|---|---|---|---|---|
| 0.46 | 20 | 5,974 | 6.3 | 0.14 |
| 0.46 | 40 | 56,323 | 14.3 | 1.2 |
| 0.52 | 20 | 4,861 | 8.1 | 0.07 |
| 0.52 | 40 | 55,884 | 18.2 | 1.8 |
| 0.58 | 20 | 19,599 | 22.8 | 0.23 |
| 0.58 | 30 | 148,375 | 40.4 | 3.4 |

Among surroundings, on the same day, with [`CMeshTree`]'s settings:

| Beside | Years | Points | Seconds | To place the mesh |
|---|---|---|---|---|
| nothing | 20 | 4,559 | 0.03 | |
| a wall of 12 faces | 20 | 1,526 | 0.04 | 0.00 |
| another tree, 137,800 faces | 20 | 1,256 | 0.12 | 0.18 |
| another tree, 137,800 faces | 30 | 6,804 | 0.29 | 0.16 |

Shade was most of the time at first. Adding it by rows of cells and not cell by cell made it about eight times faster.

## Not done

- It stops growing at [`GROWTH_MOST_POINTS`], wherever it is then, so a plant that reaches it may be fuller on one side.
- It grows through itself, and through what [`CGrowth::AddShade`] shades it with, which is only shade.

Its tests are `TestProceduralLib/TestGrowth.cpp` and `TestProceduralLib/TestSurroundings.cpp`. The times are printed
when `GROWTH_REPORT` and `SURROUNDINGS_REPORT` are set, and `GROWTH_FILE` names a file the skeletons are written to as
text.
