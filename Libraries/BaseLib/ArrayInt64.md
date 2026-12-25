## [`CArrayInt64`]

An array of int64 numbers, with a Dump.  It is [`CArrayTemplatePrimitive`]`<int64>`, whose members add, find, compare
and sort the numbers by value ([`CArrayTemplatePrimitiveBase`]), and adds only Dump.  The C++ compiler keeps 64 bit
values in them: the labels of the function bodies [`CCPPParser`] is parsing, and the values [`CCPPDeduction`] has
deduced.

### [`CArrayInt64::Dump`]

Prints the numbers in order between square brackets, each followed by a space, then a new line (in decimal,
signed).  EngineOutput sends it to the debugger's output in a build by MSVC, to standard output in one by GCC, and
nowhere on the 65 builds.  Nothing calls it: it is for looking at an array while debugging.