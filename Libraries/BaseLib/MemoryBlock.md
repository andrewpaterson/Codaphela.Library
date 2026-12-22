## [`CMemoryBlock`]

One block of memory from a mallocator, with its size, that can be resized.  Init gives it a [`CMallocator`], or
[`gcSystemAllocator`] when none is named, and no memory.  Allocate asks for a size: the first call allocates the
block and each later one reallocates it, keeping what fits.  GetMemory and GetSize say where the block is and
how big it was last asked to be.  Kill frees it.

Its base is [`CMalloc`], whose Malloc, Realloc and Free it declares again as protected, so a user reaches the
mallocator only through Allocate and Kill.

Only its test uses it.  Sizes are a size, not an lsize: on the W65C816 a block is at most 64KB.

### [`CMemoryBlock::mpvMem`]

The block, or NULL while there is none.  Allocate sets it and Kill frees it.

### [`CMemoryBlock::muiSize`]

How many bytes the block was last allocated with, or 0 while there is none.

### [`CMemoryBlock::Init`]

Initialises the block with no memory.  Init() takes [`gcSystemAllocator`] as its mallocator; Init(pcMalloc)
takes pcMalloc.

### [`CMemoryBlock::Kill`]

Frees the block with the mallocator, sets the pointer to NULL and the size to 0, and forgets the mallocator
([`CMalloc::Kill`]).  With no block it passes NULL to the mallocator's Free.

### [`CMemoryBlock::GetMemory`]

Returns the block, or NULL if there is none.  An Allocate can move it, so the pointer is good until the next one.

### [`CMemoryBlock::Allocate`]

Makes the block uiSize bytes: allocated if there is none, else reallocated by the mallocator, which keeps the
bytes that fit.  It records uiSize as the block's size.

This is a trap: when the mallocator returns NULL the block's pointer is set to NULL and its size to 0.  If the
mallocator left the old block in place, as [`gcSystemAllocator`]'s does, that block is lost and never freed.

- Returns: the block, or NULL if the mallocator had no memory.

### [`CMemoryBlock::GetSize`]

Returns how many bytes the block was last allocated with, or 0 if there is none.

### [`CMemoryBlock::Malloc`]

Returns uiSize bytes from the mallocator.  It hides [`CMalloc::Malloc`], doing the same thing, to make it
protected.

### [`CMemoryBlock::Realloc`]

Returns what the mallocator's Realloc returns for pv and uiSize bytes.  It hides [`CMalloc::Realloc`], to make it
protected.

### [`CMemoryBlock::Free`]

Frees pv with the mallocator.  It hides [`CMalloc::Free`], to make it protected.
