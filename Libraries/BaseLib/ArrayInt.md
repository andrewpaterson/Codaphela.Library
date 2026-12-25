## [`CArrayInt`]

An array of int, sorted and searched with no compare function of your own.  It is
[`CArrayTemplatePrimitive`]`<int>`, whose members add, find, compare and sort the numbers by value
([`CArrayTemplatePrimitiveBase`]), and adds FindUnusedInSorted and Dump.  It is the most used of the number arrays:
indices, counts and IDs are kept in one all over the libraries, and [`CCharsBase::Difference`] fills two with the
indices that map a string to an older one and the older one back.

[`CArrayLargeInt`], a typedef this header declares, is the same array counted in [`lsize`]
([`CArrayLargeTemplatePrimitive`]`<int>`), for ints that pass 64KB where [`size`] is 16 bits: SupportLib keeps
one for each face of a mesh in them, and ProceduralLib its isosurfaces' indices.  It has neither of the two members
added here.

### [`CArrayInt::FindUnusedInSorted`]

Finds the smallest number from 0 up that the array doesn't hold, in an array sorted smallest first with no number
twice: the first index whose element isn't its own index.  InputLib's device descriptions pick the next free ID
this way, after sorting the IDs in use.  In an array that isn't sorted, or holds a number twice or a negative one,
the answer means nothing.

- Returns: that number; the element count if the array holds every number below it, so 0 if it is empty.

### [`CArrayInt::Dump`]

Prints the numbers in order between square brackets, each followed by a space, then a new line (in decimal).
EngineOutput sends it to the debugger's output in a build by MSVC, to standard output in one by GCC, and nowhere on
the 65 builds.  Nothing calls it: it is for looking at an array while debugging.