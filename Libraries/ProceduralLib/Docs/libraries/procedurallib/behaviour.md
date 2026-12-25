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

## Items

Every item is a thing of its own, kept in 6 bytes ([`SItem`]): its kind, its state, and where it is. It's in one place
at a time: lying at a place, in something that holds items, or carried by someone. [`CItemStore`] has them all.

- What holds items has room for so many ([`SItemHolder`]), and nobody carries more than a number that's the store's.
  What doesn't fit stays where it was, and [`CItemStore::PutIn`] and [`CItemStore::PickUp`] say so.
- The kind and the state are numbers that mean something to the layers above. Kind 0 is an item there isn't.
- The items in one place are a linked list in the order of their numbers. The lists aren't saved: they're made from the
  items when a store is loaded, and come out the same.
- An item that's used up leaves its number to the next one made.
