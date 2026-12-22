## [`CSlabAllocator`]

A mallocator of whole 64KB slabs, each starting on a 64KB boundary.  Every allocation is one slab of
[`SLAB_SIZE`] bytes, whatever size was asked for, so the slab that holds any address inside one is found by
masking the address ([`GetSlab`]).  There is one, [`gcSlabAllocator`].

A [`CFreeList`] initialised with slabs gives it to its list of nodes, so each node is a slab and the node an
element is in is found from the element's address ([`CFreeList::GetSlabNode`]); [`CGeneralMemory`]'s free lists
are such.  64KB is what Windows hands out addresses in, so a slab from there wastes no address space.

The slabs come from the operating system, in a file for each platform:

- Windows: `VirtualAlloc`, which returns memory on a 64KB boundary, and `VirtualFree`.
- Linux: `posix_memalign` and `#!text free`.
- The 65C64 and the W65C816: Libc65 has no aligned allocation, so a slab is the aligned part of a 128KB
  `#!text malloc`, with the pointer `#!text malloc` returned kept in the bytes just before it.

It isn't registered with [`CMallocators`], so a collection that uses it can't be read back from a file.  It keeps
no fields and no count of the slabs it has handed out.

### [`CSlabAllocator::Kill`]

Does nothing: it holds nothing, and slabs still allocated stay allocated.

### [`CSlabAllocator::Malloc`]

Allocates one slab, for any uiSize up to [`SLAB_SIZE`].

- Returns: the slab; NULL if the operating system has none, or, with an error logged, if uiSize is more than a
  slab.

### [`CSlabAllocator::Realloc`]

Returns pv as it is when uiSize still fits a slab: a slab is always whole, so there is nothing to change.  A NULL
pv is Malloc.

- Returns: pv or a new slab; NULL, with an error logged and pv still allocated, if uiSize is more than a slab.

### [`CSlabAllocator::Free`]

Gives the slab pv back to the operating system.

- `pv`: the slab's start, as Malloc returned it.
- Returns: true; false for a NULL pv.

### [`CSlabAllocator::IsLocal`]

Returns false: the one slab allocator is global.

### [`CSlabAllocator::SizeOffset`]

Returns 0: a slab has no header.

### [`CSlabAllocator::ShortName`]

Returns "Slab".

### [`CSlabAllocator::AllocateSlab`]

Asks the operating system for [`SLAB_SIZE`] bytes on a [`SLAB_SIZE`] boundary.  Each platform's file has its own.

- Returns: the slab, or NULL if there is none.

### [`CSlabAllocator::FreeSlab`]

Gives pvSlab back to the operating system.  Each platform's file has its own.
