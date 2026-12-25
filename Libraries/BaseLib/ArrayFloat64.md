## [`CArrayFloat64`]

An array of float64 numbers, with a Dump.  It is [`CArrayTemplatePrimitive`]`<float64>`, whose members add, find,
compare and sort the numbers by value, and adds only Dump.  [`CDiagramRingLayout`] places a ring's angles in one,
[`CRichDiagramPainter`] takes each box's fade and shift in two, and [`CSculptModifiers`] keeps its modifiers'
parameters in two.  [`ArrayFloat64.h`] also names the large form, CArrayLargeFloat64
([`CArrayLargeTemplatePrimitive`]`<float64>`), for a solver's vectors that can pass 64KB where [`size`] is 16 bits.

### [`CArrayFloat64::Dump`]

Prints the numbers in order between square brackets, each followed by a space, then a new line ([`DoubleToString`], as
many decimals as it needs).  EngineOutput sends it to the debugger's output in a build by MSVC, to standard output in
one by GCC, and nowhere on the 65 builds.  Nothing calls it: it is for looking at an array while debugging.