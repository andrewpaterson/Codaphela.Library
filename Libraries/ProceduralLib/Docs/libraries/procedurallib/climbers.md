# Climbers

[`CMeshClimber`] makes a plant that holds on to what's about it: ivy up a wall, over a rock, or hanging from a ledge. It
is a [generator](generators.md), and it's made as the [tree](wood.md) is: a [growth](growth.md) with wood round its
stems, and [leaves](leaves.md) and flowers at its joints. What's its own is how it grows.

What it climbs are its [surroundings](growth.md#surroundings), and the ground. With none it creeps along the ground.

## Holding on

A climber's shoot either holds or it doesn't, all along ([`SGrowthClimb`]). How many hold is a setting (`fCling`).

### A shoot that holds

Each length of it ends on a surface, as far off it as the plant's thinnest stem is thick ([`CGrowth::StepHeld`]):

1. It turns to what's near to hold. On the ground, or on top of something, it looks eight ways along the level for what
   stands there, as far as its reach (`fReach`). In the air it turns to the nearest place on any surface.
2. Its direction is the last length's, bent to the light, up or down (`fRise`) and at random as any stem's is. The part
   of it into the surface, or off it, is taken away.
3. A length on that way, it's put on the nearest surface to there ([`CGrowth::RestOn`]).

The special places come of that, and of three rules:

- A length that would go into something turns along that, and up it. That's how one on the ground starts up a wall.
- Past an edge the nearest place is the edge itself. From there, with little of its direction left along the surface, it
  goes on the way it faced: over the top.
- A length that would cut through a corner is made shorter until it doesn't. One that hardly gets anywhere ends the
  shoot, and the buds behind it take over.

So no point of it is inside what it climbs, and no length between two goes through it.

### A shoot that doesn't

It turns off what its stem holds and bends down as it goes (`fHang`). The light doesn't hold it up. It goes round
what's in its way as a tree's branch does, and stops at the ground.

## Where it starts

It starts at the object's place, several stems together, each its own way.

- On top of something, within a joint's length, it stands on that. Its ground is then the lowest of what's about it, so
  it can go down from there.
- Anywhere else it stands on the ground, at the height it was put.
- Inside something there's no light, so it doesn't grow at all.

## Light

A climber needs less light than a tree. A wall hides half the sky, and what's left is counted as its square root.

A stem along the ground grows less than one in the air by the same light. When there is something to climb, its light
also counts for less against those that climb, so most of a plant's growth goes up. Without that nearly all of it went
out over open ground, where it's brightest.

## Leaves

A leaf's side of the stem is to its left and its right by turns, along the surface ([`SGrowthPoint::sOff`]). One that
would point into the surface is turned to the other side. Each stands off it a little and faces away from it.

## Kinds

The generator's presets are three kinds ([`ClimberKinds.h`]): ivy, which holds nearly everywhere, creeper, which goes
straighter up with red leaves, and a climbing rose, a quarter of whose shoots go off into the air, in flower. A kind is
settings and materials, as a plant's kind is ([Plants](plants.md#kinds)). Choosing one keeps the age, the seed, the sun
and the limits of faces.

Release x64, one run on a machine busy with other work (2026-12-24). The wall is 2.4 across and 1.8 high and the rock is
about 2 across, with joints of 0.08 (0.1 the creeper's):

| Kind | By | Years | Points | Faces | Seconds to grow | Seconds to make |
|---|---|---|---|---|---|---|
| Ivy | a wall | 8, 16 | 405, 1,783 | 14,660, 50,832 | 0.01, 0.08 | 0.01, 0.05 |
| Ivy | a rock | 8, 16 | 231, 1,651 | 6,892, 53,488 | 0.02, 0.13 | 0.01, 0.03 |
| Ivy | nothing | 8, 16 | 6,148, 59,409 | 147,666, 557,926 | 0.02, 0.35 | 0.12, 0.50 |
| Creeper | a wall | 8, 16 | 779, 3,560 | 30,980, 117,396 | 0.02, 0.12 | 0.05, 0.12 |
| Climbing rose | a wall | 8, 16 | 449, 5,373 | 155,074, 328,116 | 0.01, 0.18 | 0.15, 0.41 |

## Not done

- A stem that thickens is half inside what it holds, as its middle stays where it grew. It shows from behind through
  something thinner than the stem.
- At a far edge, where up is back the way it came, stems stop and heap up. One with `fRise` below 0 goes on down.
- Leaves aren't kept out of what the plant climbs, or off each other.
- It can't be told where to go by hand.
- It holds only what it's given as surroundings. It doesn't climb itself or its own older stems.

Its tests are `TestProceduralLib/TestMeshClimber.cpp`, which prints the table's measures when `CLIMBER_REPORT` is set.
