## [`CDataMemoryAllocator`]

A mallocator over a data memory of its own.  It makes a [`CDataMemory`] usable wherever a [`CMallocator`] is asked
for: Malloc, Realloc and Free are the memory's Add, Grow and Remove.  [`CMarkup`] has one, from which a document's
tags, text and attributes are allocated and with which they are all freed.

It is a [`CLocalMallocator`], but writing and reading it isn't finished.  [`LocalMallocatorsInit`] doesn't register
the class, so a file that names it can't be read unless the program registers it.  And Read and Write go through to
the program's shared size classes, not to anything of the allocator's own: see Read.

What it inherits from the memory: no lock; Malloc of 0 crashes; NULL isn't accepted by Free or Realloc; and
FreeMultiple never returns if one of the blocks is a large one ([`CDataMemory::RemoveMultiple`]).

### [`CDataMemoryAllocator::mcMemory`]

The memory every allocation comes from.

### [`CDataMemoryAllocator::Init`]

Initialises the memory.  Init() uses the program's size classes ([`gcDataMemoryFreeListParams`]), which
[`DataMemoryInit`] must have initialised.

- `pcFreeListParams`: the size classes to use instead, which must outlive the allocator.

### [`CDataMemoryAllocator::Kill`]

Kills the memory, which frees every allocation still made from it.

### [`CDataMemoryAllocator::Malloc`]

Returns a block of uiSize bytes from the memory ([`CDataMemory::Add`]).  A size of 0 crashes there.  A debug build
breaks first if the size is over [`guiMaxDebugAllocatorSize`], in Malloc(uiSize) only.

Malloc(uiSize, pacDebugName) allocates the same way and doesn't touch *pacDebugName: a data memory's blocks have no
label, and unlike [`CMallocator::Malloc`] this doesn't set the caller's pointer to NULL to say so.

### [`CDataMemoryAllocator::Realloc`]

Changes pv's block to uiSize bytes, keeping its contents up to the smaller size ([`CDataMemory::Grow`]).  pv
mustn't be NULL: it isn't checked, and the header is read from before it.  An array asks for its first block with
a Realloc of NULL ([`CArrayBlockBase::SetArraySize`]), so an array can't be given this mallocator.

- Returns: the block, which may have moved.

### [`CDataMemoryAllocator::Free`]

Frees pv's block ([`CDataMemory::Remove`]).  pv mustn't be NULL: it isn't checked.

- Returns: true.

### [`CDataMemoryAllocator::FreeMultiple`]

Frees every block in pav together ([`CDataMemory::RemoveMultiple`]).

- Returns: 1 if all were freed and 0 if not, not the count [`CMallocator::FreeMultiple`] returns: the memory's
  function returns a bool.

### [`CDataMemoryAllocator::GetName`]

Returns "CDataMemoryAllocator".  It overrides nothing and nothing calls it.

### [`CDataMemoryAllocator::Read`]

Initialises the memory with the program's size classes and then reads size classes from the file into them
([`CMemoryFreeListParams::Read`]).  This is a bug: the classes it reads into are
[`gcDataMemoryFreeListParams`], which every other data memory in the program shares.  Reading replaces them, and so
gives every memory the file's classes, though their blocks were allocated by the old ones.

- Returns: false if a read failed or the classes were refused, and then the shared classes are as they were.

### [`CDataMemoryAllocator::Write`]

Writes the size classes the memory uses ([`CMemoryFreeListParams::Write`]), which are the program's shared ones
unless Init was given others.  No block is written.

- Returns: false if a write failed.

### [`CDataMemoryAllocator::GetMemory`]

Returns the memory.  Nothing calls it.

### [`CDataMemoryAllocator::SizeOffset`]

Returns the size of the header before each block ([`SDataMemoryAllocation`]), whose first field is the block's
size.

### [`CDataMemoryAllocator::Create`]

Allocates an allocator, initialises it and returns it in a [`CLifeInit`] that says it is to be killed and freed
by whoever takes it ([`LifeAlloc`]).  Create() initialises it with Init(), and the other with
Init(pcFreeListParams).  Nothing calls either.
