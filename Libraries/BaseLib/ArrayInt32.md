## [`CArrayInt32`]

An array of int32 numbers, with a Dump.  It is [`CArrayTemplatePrimitive`]`<int32>`, whose members add, find,
compare and sort the numbers by value, and adds only Dump.  It is for numbers that must be 32 bits wide on every
build, as an int is 16 bits on the W65C816: [`CTrueTypeVariations`] reads a font's packed points and deltas into
them, [`CSizingImageBlitterSize`] keeps pixel columns and rows in them, and [`CImageBlitter`] its rows' starts.

### [`CArrayInt32::Dump`]

Prints the numbers in order between square brackets, each followed by a space, then a new line (in decimal).
EngineOutput sends it to the debugger's output in a build by MSVC, to standard output in one by GCC, and nowhere on
the 65 builds.  Nothing calls it: it is for looking at an array while debugging.