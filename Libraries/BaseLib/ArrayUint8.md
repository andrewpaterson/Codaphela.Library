## [`CArrayUint8`]

An array of bytes; CArrayLargeUint8 is the form to pass 64KB on the W65C816.  It is
[`CArrayTemplatePrimitive`]`<uint8>`, whose members add, find, compare and sort the bytes by value
([`CArrayTemplatePrimitiveBase`]), and adds only Dump.  It is a buffer of bytes that grows: the C++ compiler decodes a
string literal's bytes into one, a linker returns its lazy image in one ([`CAsmLinker::GetLazyImage`]), and the
X11 and Windows clipboards convert text through one.

[`CArrayLargeUint8`], a typedef this header declares, is the same array counted in [`lsize`]
([`CArrayLargeTemplatePrimitive`]`<uint8>`), for bytes that pass 64KB where [`size`] is 16 bits: what
[`CInflater::Inflate`] decompresses, a PNG's data, and the bytes of an [`SIntelHexSegment`].  It has no Dump.

The base's AddList ([`CArrayTemplatePrimitiveBase::AddList`]) isn't safe to call here: it reads each argument as a
uint8, but a uint8 passed through `...` arrives as an int, so the reads are undefined.

### [`CArrayUint8::Dump`]

Prints the bytes in order between square brackets, each followed by a space, then a new line (in decimal,
unsigned).  EngineOutput sends it to the debugger's output in a build by MSVC, to standard output in one by GCC, and
nowhere on the 65 builds.  Nothing calls it: it is for looking at an array while debugging.