## [`CArrayEmbeddedInt`]

Up to four ints held inside the object, and an array past that.  It is
[`CArrayTemplateEmbeddedPrimitive`]`<int, 4>`: while it holds four or fewer the ints are in the object itself, so
it allocates nothing, and the fifth moves them all into a [`CArrayTemplate`]`<int>` that takes the same room
([`CArrayTemplateEmbedded`]).  Its members add, find, compare and sort the ints by value; it adds a Dump and
FindUnusedInSorted.

It is for the many small lists of a mesh, most of which have only a few entries: a corner's faces and edges
([`CMeshCorner`]), a polygon's faces ([`CMeshPolygon`]), and a corner's edges to larger corners while a mesh's
connectivity is made ([`SCornerEdgesMap`]).  [`CTileCelType`] keeps its cel types in one.

### [`CArrayEmbeddedInt::FindUnusedInSorted`]

Finds the first index whose int isn't the index itself.  In an array sorted from the smallest, of ints that are each
there once and none below 0, that is the smallest int missing from it, counting from 0.  Nothing calls it.

- Returns: that index; the count of ints if every one matches its index, so 0 for an empty array.

### [`CArrayEmbeddedInt::Dump`]

Prints the ints in order, in decimal, between square brackets, each followed by a space, then a new line.
EngineOutput sends it to the debugger's output in a build by MSVC, to standard output in one by GCC, and nowhere on
the 65 builds.  Nothing calls it: it is for looking at an array while debugging.