## [`CScratchPadAllocator`]

A mallocator over a scratch pad: nothing is freed until the pad is reset.  It makes a [`CScratchPad`] usable
wherever a [`CMallocator`] is asked for, so a collection can be built in scratch memory and simply dropped.  Malloc
takes the next piece of the pad, Realloc takes a new piece and copies, and Free only marks the piece's header: no
memory comes back until the pad is reset or recycled, which the pad's owner does through GetScratchPad.

So it suits a pass that builds things and is then done with all of them, and doesn't suit anything long-lived
that grows: every Realloc of an array leaves the old block behind in the pad.  The C++ compiler works this way.
Its unit workspace allocates a unit's syntax nodes' arrays in one and recycles the pad before the next unit
([`CCPP65UnitWorkspace`]), and its W65C816 back end does the same with its working arrays and strings.

Once the pad is reset or recycled, every block from it is gone, and a collection that still holds one must not be
used or killed through it.  Killing a collection before then costs nothing but the marks.

It is a [`CLocalMallocator`]: Write writes the pad's chunk size and Read makes a pad of the same.
[`LocalMallocatorsInit`] registers the class.

### [`CScratchPadAllocator::mcScratchPad`]

The pad every allocation comes from.

### [`CScratchPadAllocator::Init`]

Initialises the pad with no chunks.  Init() takes the default chunk size ([`SCRATCH_PAD_CHUNK_SIZE`]).

- `uiChunkSize`: the size of each chunk in bytes.

### [`CScratchPadAllocator::Kill`]

Kills the pad, which frees every chunk and with them every block allocated.

### [`CScratchPadAllocator::Malloc`]

Returns a new piece of the pad of uiSize bytes ([`CScratchPad::Add`]).  A debug build breaks first if the size is
over [`guiMaxDebugAllocatorSize`].  A size of 0 still takes a header's bytes and returns a pointer.

### [`CScratchPadAllocator::Realloc`]

Returns a new piece of uiSize bytes holding pv's contents, up to the smaller of the two sizes, and marks pv's
piece unused.  It never grows a block in place, and the old piece's bytes stay taken.  With a NULL pv it is
Malloc, which is how an array asks for its first block.

- Returns: the new block; NULL, with the old piece still in use, if there is no memory for it.

### [`CScratchPadAllocator::Free`]

Marks pv's piece unused in its header.  No memory is given back, and nothing reads the mark.

- Returns: false for NULL, otherwise true.

### [`CScratchPadAllocator::GetScratchPad`]

Returns the pad, for its owner to reset or recycle it and to read how much it holds.

### [`CScratchPadAllocator::GetName`]

Returns "CScratchPadAllocator".  It overrides nothing and nothing calls it.

### [`CScratchPadAllocator::Read`]

Initialises the pad with the chunk size Write wrote.  It must be called on an allocator that hasn't been
initialised.  A chunk size over 64MB, or 1MB on the W65C816 ([`SCRATCH_PAD_MAX_CHUNK_SIZE`]), is refused, as a damaged
file's could be more memory than there is.  So a pad made with a larger one can be written and not read back.

- Returns: false if the read failed, or the chunk size is 0, negative or too large.  The pad isn't initialised then.

### [`CScratchPadAllocator::Write`]

Writes the pad's chunk size as an [`SScratchPadParams`].  No block is written.

- Returns: false if the write failed.

### [`CScratchPadAllocator::SizeOffset`]

Returns the size of the header before each block ([`SSPNode`]), whose first field is the block's size.

### [`CScratchPadAllocator::Create`]

Allocates an allocator, initialises it and returns it in a [`CLifeInit`] that says it is to be killed and freed
by whoever takes it ([`LifeAlloc`]).  Create() initialises it with Init(), and the other with Init(uiChunkSize).
Nothing calls either.
