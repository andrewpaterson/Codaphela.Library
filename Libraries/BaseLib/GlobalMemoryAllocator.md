## [`CGlobalMemoryAllocator`]

The mallocator over the program's global general memory.  There is one, [`gcMemoryAllocator`], and it holds
nothing: its Malloc, Realloc and Free are the Add, Grow and Remove of [`gcMemory`], the [`CGeneralMemory`] that
[`MemoryInit`] initialises and [`MemoryKill`] kills.  [`CMallocators`] registers it under the name "GMA", so a
collection written to a file names it and gets the same object back when it is read.  The programs give it to their
window factories and other objects that live as long as the program.

It is a global mallocator, not a local one: nothing of it is written or read, and killing it does nothing.  The
memory must be initialised before the first Malloc and outlive everything allocated from it; [`MemoryKill`] frees
every block still allocated.

What it inherits from the memory: no lock, so one thread at a time; Malloc of 0 returns NULL; and NULL isn't
accepted by Free or Realloc, which read the header before the pointer.

[`GlobalMemoryAllocator.h`] declares both globals, [`gcMemory`] and [`gcMemoryAllocator`].

### [`CGlobalMemoryAllocator::Kill`]

Does nothing: the memory is [`MemoryKill`]'s to kill.

### [`CGlobalMemoryAllocator::Malloc`]

Returns a block of uiSize bytes from [`gcMemory`] at its default alignment ([`CGeneralMemory::Add`]).  A debug
build breaks first if the size is over [`guiMaxDebugAllocatorSize`].

- Returns: the block; NULL for a size of 0.

### [`CGlobalMemoryAllocator::Realloc`]

Changes pv's block to uiSize bytes, keeping its contents up to the smaller size ([`CGeneralMemory::Grow`]).  pv
mustn't be NULL: it isn't checked, and the header is read from before it.  An array asks for its first block with
a Realloc of NULL ([`CArrayBlockBase::SetArraySize`]), so an array can't be given this mallocator.

- Returns: the block, which may have moved; NULL if uiSize is 0, when the block has been freed.

### [`CGlobalMemoryAllocator::Free`]

Frees pv's block ([`CGeneralMemory::Remove`]).  pv mustn't be NULL: it isn't checked, and the header is read from
before it.

- Returns: true.

### [`CGlobalMemoryAllocator::IsLocal`]

Returns false: a file names this mallocator and doesn't hold its settings.

### [`CGlobalMemoryAllocator::SizeOffset`]

Returns the size of the header before each block ([`SGeneralMemoryAllocation`]), whose first field is the block's
size.

### [`CGlobalMemoryAllocator::ShortName`]

Returns "GMA", the name a file names this mallocator by.
