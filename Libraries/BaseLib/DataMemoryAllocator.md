## [`CDataMemoryAllocator`]

A mallocator over a data memory of its own.  It makes a [`CDataMemory`] usable wherever a [`CMallocator`] is asked
for: Malloc, Realloc and Free are the memory's Add, Grow and Remove.  [`CMarkup`] has one, from which a document's
tags, text and attributes are allocated and with which they are all freed.

It is a [`CLocalMallocator`], but [`LocalMallocatorsInit`] doesn't register the class, so a file that names it can't be
read unless the program registers it.

It has no lock, as the memory has none.  Malloc of 0 returns NULL.

### [`CDataMemoryAllocator::mcMemory`]

The memory every allocation comes from.

### [`CDataMemoryAllocator::mcReadParams`]

The size classes Read read from a file, which the memory then uses.  They are this allocator's own, so that reading
one doesn't change the classes other memories share.  Only Read initialises them, and Kill frees them if the memory
uses them.

### [`CDataMemoryAllocator::Init`]

Initialises the memory.  Init() uses the program's size classes ([`gcDataMemoryFreeListParams`]), which
[`DataMemoryInit`] must have initialised.

- `pcFreeListParams`: the size classes to use instead, which must outlive the allocator.

### [`CDataMemoryAllocator::Kill`]

Kills the memory, which frees every allocation still made from it.

### [`CDataMemoryAllocator::Malloc`]

Returns a block of uiSize bytes from the memory ([`CDataMemory::Add`]).  A size of 0 gives NULL.  A debug build
breaks first if the size is over [`guiMaxDebugAllocatorSize`].  Given a place for a label it does the same, and gives
none ([`CMallocator::Malloc`]).

### [`CDataMemoryAllocator::Realloc`]

Changes pv's block to uiSize bytes, keeping its contents up to the smaller size ([`CDataMemory::Grow`]).  A NULL pv is
a Malloc, which is how an array asks for its first block ([`CArrayBlockBase::SetArraySize`]).  A debug build breaks
first if the size is over [`guiMaxDebugAllocatorSize`].

- Returns: the block, which may have moved; NULL if uiSize is 0, when the block has been freed, or if there is no
  memory, when the block is as it was.

### [`CDataMemoryAllocator::Free`]

Frees pv's block ([`CDataMemory::Remove`]).

- Returns: true; false for a NULL pv, which does nothing.

### [`CDataMemoryAllocator::FreeMultiple`]

Frees every block in pav together ([`CDataMemory::RemoveMultiple`]).

- Returns: how many were freed.

### [`CDataMemoryAllocator::GetName`]

Returns "CDataMemoryAllocator".  It overrides nothing and nothing calls it.

### [`CDataMemoryAllocator::Read`]

Reads size classes from the file into mcReadParams ([`CMemoryFreeListParams::Read`]) and initialises the memory with
them.

- Returns: false if a read failed or the classes were refused.

### [`CDataMemoryAllocator::Write`]

Writes the size classes the memory uses ([`CMemoryFreeListParams::Write`]), which are the program's shared ones
unless Init was given others or Read read some.  No block is written.

- Returns: false if a write failed.

### [`CDataMemoryAllocator::GetMemory`]

Returns the memory.  Only tests call it.

### [`CDataMemoryAllocator::SizeOffset`]

Returns the size of the header before each block ([`SDataMemoryAllocation`]), whose first field is the block's
size.

### [`CDataMemoryAllocator::Create`]

Allocates an allocator, initialises it and returns it in a [`CLifeInit`] that says it is to be killed and freed
by whoever takes it ([`LifeAlloc`]).  Create() initialises it with Init(), and the other with
Init(pcFreeListParams).  Nothing calls either.
