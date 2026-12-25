## [`CArrayUint16`]

An array of uint16 numbers, with a Dump.  It is [`CArrayTemplatePrimitive`]`<uint16>`, whose members add, find,
compare and sort the numbers by value, and adds only Dump.  It holds UTF-16 text: [`CUnicodeWriter`] writes into
one, [`CTextBuilderUTF16Short`] builds text in one, and [`CWinGDIClipboard::SetText`] passes one to the clipboard.

The base's AddList ([`CArrayTemplatePrimitiveBase::AddList`]) isn't safe to call here: it reads each argument as a
uint16, but a uint16 passed through `...` arrives as an int, so the reads are undefined.

### [`CArrayUint16::Dump`]

Prints the numbers in order between square brackets, each followed by a space, then a new line (in decimal, unsigned).
EngineOutput sends it to the debugger's output in a build by MSVC, to standard output in one by GCC, and nowhere on
the 65 builds.  Nothing calls it: it is for looking at an array while debugging.