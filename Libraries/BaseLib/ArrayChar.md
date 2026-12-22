## [`CArrayCharBase`]

What CArrayChar and CArrayLargeChar add to their arrays: AddList for char.  It is written once for both: PRIMITIVE
is [`CArrayTemplatePrimitive`]`<char>` for [`CArrayChar`] (counted in [`size`]) and
[`CArrayLargeTemplatePrimitive`]`<char>` for [`CArrayLargeChar`] (counted in [`lsize`]).  Everything else they do
is that base's.

It exists because the base's AddList ([`CArrayTemplatePrimitiveBase::AddList`]) reads its arguments as M.  A char
passed through `...` arrives as an int, so reading it as a char is undefined.  [`ArrayChar.cpp`] compiles the
class's two forms once; no other file compiles its functions.

### [`CArrayCharBase::AddList`]

Adds each char argument at the end, in order, up to the first that equals cStop, which isn't added.  It reads each
argument as the int a char becomes when passed through `...`.  Only TestBaseLib calls it.

- `cStop`: the value that ends the list; it must be passed last, or the reads go past the arguments.

## [`CArrayChar`]

An array of char counted in size: the characters of a CChars.  [`CChars`] keeps its text in one, with its zero at the
end, and many byte buffers are one: [`CDebugProfiler::End`] writes a profile's counts into one.  It is a class, not a
typedef, so it can be declared ahead.

## [`CArrayLargeChar`]

An array of char counted in lsize: the characters of a CLargeChars.  [`CLargeChars`] keeps its text in one, and
[`CMemoryFile`] its bytes, so either can pass 64KB where [`size`] is 16 bits (the W65C816).  [`CChannels`] keeps
its data in one for the same reason.
