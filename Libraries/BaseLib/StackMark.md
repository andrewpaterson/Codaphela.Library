## [`SStackMark`]

How much of a memory stack was used at one moment, to roll back to.  [`CMemoryStack::Mark`] returns one and
[`CMemoryStack::Rollback`] sets the stack back to it, which gives back every piece added in between.

### [`SStackMark::miUsedMemory`]

How many bytes of the stack's block had been handed out.

### [`SStackMark::miElements`]

How many pieces the stack counted.

### [`SStackMark::Init`]

Sets the two fields.

## [`CStackMarkExtended`]

A mark of an extended memory stack: one mark for each of its chunks.  [`CMemoryStackExtended::Mark`] fills one in
and [`CMemoryStackExtended::Rollback`] reads it.  The caller declares it, passes it to Mark, which initialises it,
and calls Kill when it no longer needs to roll back.  The C++ compiler's [`CPPTokenMemory::Mark`] and
[`CPPTokenMemory::Rollback`] take one and pass it on, but nothing calls them: only TestMemoryStack marks a stack.

Its fields are public: the stack reads them directly.

### [`CStackMarkExtended::mcMarks`]

A mark for each chunk the stack had, in the chunks' order.

### [`CStackMarkExtended::muiElements`]

How many pieces the whole stack counted.

### [`CStackMarkExtended::Init`]

Initialises the mark with a piece count and no chunk marks.  [`CMemoryStackExtended::Mark`] calls it, so a mark
used twice must be killed in between.

### [`CStackMarkExtended::Kill`]

Frees the array of chunk marks.

### [`CStackMarkExtended::Add`]

Adds a chunk's mark at the end.
