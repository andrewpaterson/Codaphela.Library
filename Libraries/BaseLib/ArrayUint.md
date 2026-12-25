## [`CArrayUint`]

An array of uint numbers, with a Dump and FindUnusedInSorted.  It is [`CArrayTemplatePrimitive`]`<uint>`, whose
members add, find, compare and sort the numbers by value.  Only TestBaseLib declares one.

### [`CArrayUint::FindUnusedInSorted`]

Finds the first index whose number isn't the index itself.  In an array sorted from the smallest, of numbers that
are each there once, that is the smallest number missing from it, counting from 0.  Nothing calls it.

- Returns: that index; the count of numbers if every one matches its index, so 0 for an empty array.

### [`CArrayUint::Dump`]

Prints the numbers in order, in decimal, between square brackets, each followed by a space, then a new line.
EngineOutput sends it to the debugger's output in a build by MSVC, to standard output in one by GCC, and nowhere on
the 65 builds.  Nothing calls it: it is for looking at an array while debugging.