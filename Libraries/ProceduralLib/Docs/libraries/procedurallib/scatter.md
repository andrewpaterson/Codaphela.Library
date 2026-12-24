# Scatter

[`CMeshScatter`] finds where copies of something go on a surface: trees on a hill, pebbles on a rock, tufts of grass
where a material is bright. It gives a list of places and makes no mesh. Whoever holds the things copied draws one at
each place, so a thousand trees are one mesh in memory.

It's a [`CMeshGenerator`] all the same, for the table of settings, the seed and the stop that every
[generator](generators.md) has. The mesh a mesh editor's stack has of it is empty.

## What it's given

[`CMeshScatter::Scatter`] is given:

- The surface, a mesh, and the matrix that puts it in the scatter's own space. Up is y there, and a height is from its
  origin.
- A texture, or none. It's read at points of the surface in the surface's own space, so the surface's own material can
  be the texture, and a place that looks bright is one that is.

It adds an [`SScatterPlace`] for each copy. That has a matrix, how the copy is sized and turned and where it is, and a
number from 0 up to 1 that says which of the things copied it's of, as a share of a list of them.

## Settings

| Setting | Does |
|---|---|
| Number | how many copies, up to 20,000, if there's room for them |
| Seed | which scatter |
| Least apart | no two are nearer than this |
| Size | how many times its own size a copy is |
| Size varies | 0.25 from 1.25 times smaller to 1.25 times larger, as often either way |
| Turn | the most it's turned about its own up |
| Lean | the most it leans, to any side |
| Along surface | 0 it stands straight up, 1 straight out of the surface |
| Flattest, Steepest | where the surface slopes between these: 0 is level, 90 a wall, 180 an underside |
| Lowest, Highest | only between these heights |
| Clump | 0 spread evenly, 1 only in clumps |
| Clump size | how far across a clump and the gap beside it are, about |

## How the places are found

Points are thrown at the surface one after another. A face is as likely to be hit as it is large, and any point of it as
likely as another, so the copies are as thick on small faces as on large ones. A face too flat or too steep isn't thrown
at.

A point is kept if:

- it's between the limits of height;
- it's in a clump, with a chance that's how thick the clump is there. The clumps are a gradient noise of the scatter's
  space ([`GradientNoise`]);
- it's no nearer than the least distance to one kept before. Points kept are in cells of that size, so only the ones in
  27 cells are looked at;
- the texture lets it be, with a chance that's how bright it is there ([`SSolidSample::Value`]). Black has none.

It goes on until there are as many as the Number, or 60 have been thrown for each of them. So a texture that's mostly
black still has as many copies as asked for, only closer together where it's bright, and a surface with no more room has
fewer.

Every random number is had from the seed and which throw it's for ([`GeneratorRandom`]):

- the same settings give the same places, on any thread;
- a greater Number adds to the copies there were and moves none of them;
- a least distance or a limit changed takes copies away and puts others in, and those there both times are where they
  were.

## What it measured

On a rock of 13,480 faces, 200 across, Release x64 on a machine busy with other builds (2026-12-24):

| Asked for | Least apart | Found | Seconds |
|---|---|---|---|
| 1,000 | 0 | 1,000 | 0.002 |
| 10,000 | 0 | 10,000 | 0.004 |
| 10,000 | 1 | 10,000 | 0.09 |
| 10,000 | 2 | 3,057 | 0.35 |

The last is the most it can take for that number, as every throw is used and there's no more room.

## Not done

- Which face a throw hits is had from the faces' areas. So a surface that's meshed again, even with the same shape, has
  its copies elsewhere.
- The least distance is between the points copies stand on, whatever the size of each.
- A copy stands on the flat of a face, and along the surface it follows the face and not the smooth normals.
