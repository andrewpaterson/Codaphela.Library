## [`CFreeListAllocator`]

A local mallocator over one free list: each allocation is one element.  It owns a [`CFreeList`] whose element
size is fixed when the allocator is initialised.  Malloc returns one element for any size up to that, so it suits
a user whose allocations are all one size, a tree's or a list's nodes say; a larger size gets NULL.  Free puts
the element back, and Kill frees them all with the list.

It is a [`CLocalMallocator`]: a file names it by its class name and holds its element size, alignment and offset
(an [`SFreeListParams`]), and [`CMallocators::Read`] makes a new, empty one from them.  [`LocalMallocatorsInit`]
registers the class for that.  Create makes one on the heap for an owner that takes a [`CLifeInit`].

Realloc can't move or grow an element, and has two traps, said under it: it doesn't allocate for a NULL pointer,
and it frees an element that is asked to grow past the element size.  An array allocates its first block with
Realloc of NULL ([`CArrayBlockBase::SetArraySize`]), so an array can't use this mallocator.

Only the tests make one.

### [`CFreeListAllocator::mcFreeList`]

The free list the elements come from.  Init or Read initialises it and Kill frees it.

### [`CFreeListAllocator::Init`]

Initialises the free list for elements of iElementSize bytes.  Init(iElementSize) aligns them to 4 bytes;
iAlignment and iOffset are passed to [`CFreeList::Init`], which keeps the element size in 16 bits and the
alignment in 8.

- `iElementSize`: the most bytes one Malloc can ask for.
- `iAlignment`: the elements' alignment, in bytes.
- `iOffset`: how far past a multiple of iAlignment each element starts: with 16 and 4, every element's address is
  4 more than a multiple of 16.  A negative one counts back from the multiple.

### [`CFreeListAllocator::Kill`]

Frees the free list and with it every element still allocated.

### [`CFreeListAllocator::Malloc`]

Returns a new element of the free list ([`CFreeList::Add`]), whose size is the list's element size whatever
uiSize is.  In a debug build it first breaks if uiSize is more than [`guiMaxDebugAllocatorSize`].

- Returns: the element; NULL if uiSize is more than the element size.

### [`CFreeListAllocator::Realloc`]

Returns pv unchanged when uiSize fits an element: every element is already the full size.

Two traps.  A NULL pv is returned as NULL: nothing is allocated, where the other mallocators' Realloc allocates.
And when uiSize is more than the element size it frees pv's element and returns NULL, so what was in it is lost,
where the other mallocators leave the allocation as it was.

- Returns: pv; NULL if uiSize is more than the element size.

### [`CFreeListAllocator::Free`]

Puts pv's element back in the free list ([`CFreeList::Remove`]), which looks through the list's nodes for the one
pv is in.

- Returns: false if pv is NULL, isn't in the list's memory, or isn't an allocated element.

### [`CFreeListAllocator::GetFreeList`]

Returns the free list, for its counts and settings; the tests read them.

### [`CFreeListAllocator::GetName`]

Returns "CFreeListAllocator", as ClassName does.  Nothing calls it.

### [`CFreeListAllocator::Read`]

Reads an [`SFreeListParams`] from pcFileReader, four bytes as Write wrote them, and initialises the free list
with its element size, alignment and offset.  It is called on an allocator that hasn't been initialised: Read
initialises the list itself, and the code says not to call Init before it.

- Returns: false if the bytes couldn't be read, the element size is 0, the alignment isn't a power of two, or an
  element with its offset and alignment might not fit the 16 bits a free list keeps its stride in.  The list isn't
  initialised then.

### [`CFreeListAllocator::Write`]

Writes the free list's element size, alignment and offset to pcFileWriter as an [`SFreeListParams`], its four
bytes as they are in memory.  The elements aren't written.

- Returns: false if the bytes couldn't be written.

### [`CFreeListAllocator::SizeOffset`]

Returns 0: an element has no header that holds its size.

### [`CFreeListAllocator::Create`]

Allocates a new CFreeListAllocator with [`NewMalloc`], initialises it as the Init of the same parameters does, and
returns it in a [`CLifeInit`] that says its receiver must kill and free it ([`LifeAlloc`]).  Nothing calls it.

- Returns: the allocator, as a [`CMallocator`], with both of the life's flags set.
