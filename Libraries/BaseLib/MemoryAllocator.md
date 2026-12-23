## [`CMemoryAllocator`]

A mallocator over a general memory of its own.  It makes a [`CGeneralMemory`] usable wherever a [`CMallocator`] is
asked for: Malloc, Realloc and Free are the memory's Add, Grow and Remove.  A collection or a set of objects with
many small allocations of a few sizes is given one, and everything it allocated is freed together when the
allocator is killed.  StandardLib's [`CUnknowns`] makes one for its objects when it isn't given a mallocator.

It is a [`CLocalMallocator`]: Write writes the memory's default alignment and size classes, and Read makes a memory
with the same settings.  The blocks themselves aren't written.  [`LocalMallocatorsInit`] registers the class so that
a file naming it can be read.

What it inherits from the memory: no lock, and NULL isn't accepted by Free or Realloc, both of which read the
header before the pointer.  Malloc of 0 returns NULL, so a pointer from it can't be freed.

### [`CMemoryAllocator::mcMemory`]

The memory every allocation comes from.

### [`CMemoryAllocator::Init`]

Initialises the memory.  Init() takes [`CGeneralMemory`]'s defaults: an alignment of 4 and the default size
classes.

- `iDefaultAlignment`: the alignment of every allocation's header ([`CGeneralMemory::Add`]).
- `bDefaultFreeListParams`: false to start with no size classes, for the caller to add through GetMemory.

### [`CMemoryAllocator::Kill`]

Kills the memory, which frees every allocation still made from it.

### [`CMemoryAllocator::Malloc`]

Malloc(uiSize) returns a block of uiSize bytes from the memory ([`CGeneralMemory::Add`]).  A debug build breaks
first if the size is over [`guiMaxDebugAllocatorSize`].

Malloc(uiSize, pacDebugName) does the same and sets *pacDebugName to the four label characters in the block's
header ([`SGeneralMemoryAllocation::szDebug`]), for the caller to write a label there.  With a size of 0 there is
no block, and it sets *pacDebugName to an address worked out from NULL that mustn't be written to.

- `pacDebugName`: where to put the label's address; may be NULL.
- Returns: the block; NULL for a size of 0.

### [`CMemoryAllocator::Realloc`]

Changes pv's block to uiSize bytes, keeping its contents up to the smaller size ([`CGeneralMemory::Grow`]).  pv
mustn't be NULL: it isn't checked, and the header is read from before it.  An array asks for its first block with
a Realloc of NULL ([`CArrayBlockBase::SetArraySize`]), so an array can't be given this mallocator.  A debug build
breaks first if the size is over [`guiMaxDebugAllocatorSize`].

- Returns: the block, which may have moved; NULL if uiSize is 0, when the block has been freed.

### [`CMemoryAllocator::Free`]

Frees pv's block ([`CGeneralMemory::Remove`]).  pv mustn't be NULL: it isn't checked, and the header is read from
before it.

- Returns: true.

### [`CMemoryAllocator::FreeMultiple`]

Frees every block in pav together ([`CGeneralMemory::RemoveMultiple`]), which frees whole free list nodes where it
can.  The array is left sorted by address.

- Returns: how many were freed.

### [`CMemoryAllocator::GetName`]

Returns "CMemoryAllocator".  It overrides nothing and nothing calls it; a file names the class by ShortName.

### [`CMemoryAllocator::Read`]

Initialises the memory from what Write wrote: the default alignment, then the size classes
([`CMemoryFreeListParams::Read`]).  It must be called on an allocator that hasn't been initialised.  It takes the
header size and the classes from the file unchecked, which is a risk with a file that isn't trusted: see
[`CMemoryFreeListParams::Read`].

- Returns: false if a read failed.

### [`CMemoryAllocator::Write`]

Writes the memory's default alignment and its size classes ([`CMemoryFreeListParams::Write`]).  No block is
written.

- Returns: false if a write failed.

### [`CMemoryAllocator::GetMemory`]

Returns the memory, to count or walk its blocks or to change its size classes before the first Malloc.

### [`CMemoryAllocator::SizeOffset`]

Returns the size of the header before each block ([`SGeneralMemoryAllocation`]), whose first field is the block's
size, for [`CCountingAllocator`] to read it.

### [`CMemoryAllocator::Create`]

Allocates an allocator, initialises it and returns it in a [`CLifeInit`] that says it is to be killed and freed
by whoever takes it ([`LifeAlloc`]).  Create() initialises it with Init(), and the other with
Init(iDefaultAlignment, bDefaultFreeListParams).
