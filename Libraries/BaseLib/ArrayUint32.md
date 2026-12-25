## [`CArrayUint32`]

An array of uint32 numbers, with a Dump.  It is [`CArrayTemplatePrimitive`]`<uint32>`, whose members add, find,
compare and sort the numbers by value ([`CArrayTemplatePrimitiveBase`]), and adds only Dump.  A uint32 is 32 bits on
every build, so it is the array for addresses and for numbers a file keeps: the assembler's debug records and line
table hand addresses back in one ([`CAsmLineTable::FindLineAddresses`], [`CAsmDebugRecords`]).

[`CArrayLargeUint32`], a typedef this header declares, is the same array counted in [`lsize`]
([`CArrayLargeTemplatePrimitive`]`<uint32>`), for uint32s that pass 64KB where [`size`] is 16 bits: SupportLib's
mesh colours ([`CMeshColours`]) and its smoothing groups, one for each face of a mesh.  It has no Dump.

### [`CArrayUint32::Dump`]

Prints the numbers in order between square brackets, each followed by a space, then a new line (in decimal,
unsigned).  EngineOutput sends it to the debugger's output in a build by MSVC, to standard output in one by GCC, and
nowhere on the 65 builds.  Nothing calls it: it is for looking at an array while debugging.