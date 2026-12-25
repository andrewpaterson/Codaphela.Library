## [`CGlobalMemoryAllocator`]

The mallocator over the program's global general memory.  There is one, [`gcMemoryAllocator`], and it holds
nothing: its Malloc, Realloc and Free are the Add, Grow and Remove of [`gcMemory`], the [`CGeneralMemory`] that
[`MemoryInit`] initialises and [`MemoryKill`] kills.  [`CMallocators`] registers it under the name "GMA", so a
collection written to a file names it and gets the same object back when it is read.  The programs give it to their
window factories and other objects that live as long as the program.

It is a global mallocator, not a local one: nothing of it is written or read, and killing it does nothing.  The
memory must be initialised before the first Malloc and outlive everything allocated from it; [`MemoryKill`] frees
every block still allocated.

It has no lock, as the memory has none, so one thread at a time may use it.  Malloc of 0 returns NULL.

[`GlobalMemoryAllocator.h`] declares both globals, [`gcMemory`] and [`gcMemoryAllocator`].

### [`CGlobalMemoryAllocator::Kill`]

Does nothing: the memory is [`MemoryKill`]'s to kill.

### [`CGlobalMemoryAllocator::Malloc`]

Returns a block of uiSize bytes from [`gcMemory`] at its default alignment ([`CGeneralMemory::Add`]).  A debug
build breaks first if the size is over [`guiMaxDebugAllocatorSize`].

- Returns: the block; NULL for a size of 0, or if there is no memory.

### [`CGlobalMemoryAllocator::Realloc`]

Changes pv's block to uiSize bytes, keeping its contents up to the smaller size ([`CGeneralMemory::Grow`]).  A NULL pv
is a Malloc, which is how an array asks for its first block ([`CArrayBlockBase::SetArraySize`]).  A debug build breaks
first if the size is over [`guiMaxDebugAllocatorSize`].

- Returns: the block, which may have moved; NULL if uiSize is 0, when the block has been freed, or if there is no
  memory, when it is as it was.

### [`CGlobalMemoryAllocator::Free`]

Frees pv's block ([`CGeneralMemory::Remove`]).

- Returns: true; false for a NULL pv, which does nothing.

### [`CGlobalMemoryAllocator::IsLocal`]

Returns false: a file names this mallocator and doesn't hold its settings.

### [`CGlobalMemoryAllocator::SizeOffset`]

Returns the size of the header before each block ([`SGeneralMemoryAllocation`]), whose first field is the block's
size.

### [`CGlobalMemoryAllocator::ShortName`]

Returns "GMA", the name a file names this mallocator by.
