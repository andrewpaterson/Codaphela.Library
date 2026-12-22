## [`CArrayFloat32`]

An array of float32 numbers, with a Dump.  It is [`CArrayTemplatePrimitive`]`<float32>`, whose members add, find,
compare and sort the numbers by value, and adds only Dump.  [`CVulkanFrame::SortFarFirst`] keeps depths in one,
[`CMeshCharts::Cut`] uses two, and [`CSculptNodes`] keeps its history's displacements in one.

The base's AddList ([`CArrayTemplatePrimitiveBase::AddList`]) isn't safe to call here: it reads each argument as a
float32, but a float passed through `...` arrives as a double, so the reads are undefined.

### [`CArrayFloat32::Dump`]

Prints the numbers in order between square brackets, each followed by a space, then a new line ([`FloatToString`], as
many decimals as it needs).  EngineOutput sends it to the debugger's output on Windows, standard output on Linux, and
nowhere on the 65 builds.  Nothing calls it: it is for looking at an array while debugging.
