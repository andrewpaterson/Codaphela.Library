# Behaviour

What people and animals do, and why. It's in layers, each of which uses only those before it: support for decisions,
creatures, and people. The first is here. Whatever is particular to a town, such as its shops, is that town's.

- It includes nothing from the mesh code, has no floating point, and keeps what's worked with often in 8 and 16 bits,
  so it's compiled for the W65C816 as well.
- Its working classes are objects, saved as any objects are. What there are many of, such as items and offers, are plain
  structs of a fixed size in arrays that those objects own.
- A place ([`SPlace`]) is four bytes that only the world understands. The code here asks whether two are the same and
  how far one is from another.
- Time is a count of minutes in 16 bits. It begins again after 45 days, so a minute is past if it's in the half of them
  before now ([`IsMinutePast`]).

## Needs

A need is a level of 8 bits that says how well it's met: 255 when nothing's wanted, down to 0. So hunger growing is its
level falling. What a need is like is a row of a table ([`SNeedKind`]):

| Field | Is |
|---|---|
| Fall | how much its level falls in an hour, or 0 for one that's set from outside |
| Steep | how its urgency grows as its level falls: evenly, as the square of what's missing, or as the cube |
| Weight | its urgency at level 0 |

[`GetNeedFall`] gives how much falls in some minutes. The minute of the hour it starts from is one of the things it's
given, so falling minute by minute comes to the same as falling all at once, with no fraction kept for anyone.

[`GetNeedUrgency`] is how much it counts for in choosing. Squared, a low need counts for far more than a middling one:
half met, it has a quarter of its weight.

A scale is one way, the other, or neither, in 2 bits ([`EScaleSide`]). It changes an amount, such as how fast a need
falls ([`ScaleAmount`]).
