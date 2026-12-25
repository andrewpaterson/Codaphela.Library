## [`CArraySize`]

An array of size numbers, with a Dump and FindUnusedInSorted.  It is [`CArrayTemplatePrimitive`]`<size>`, whose
members add, find, compare and sort the numbers by value ([`CArrayTemplatePrimitiveBase`]), and adds
FindUnusedInSorted and Dump.  A [`size`] is the width of a count on the build, 16 bits on the W65C816, so it is the
array for indices into other collections.  SupportLib's images pass their channel numbers about in one
([`CImage::GetAllChannels`], [`CImageAccessorCreator`]).

### [`CArraySize::FindUnusedInSorted`]

Finds the smallest number from 0 up that the array doesn't hold, in an array sorted smallest first with no number
twice: the first index whose element isn't its own index.  In an array that isn't sorted, or holds a number twice,
the answer means nothing.  Nothing calls it; [`CArrayInt::FindUnusedInSorted`] is the one in use.

- Returns: that number; the element count if the array holds every number below it, so 0 if it is empty.

### [`CArraySize::Dump`]

Prints the numbers in order between square brackets, each followed by a space, then a new line (in decimal).
EngineOutput sends it to the debugger's output in a build by MSVC, to standard output in one by GCC, and nowhere on
the 65 builds.  Nothing calls it: it is for looking at an array while debugging.