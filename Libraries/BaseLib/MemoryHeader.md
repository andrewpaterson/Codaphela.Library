## [`SDataMemoryAllocation`]

The header before each allocation of a data memory: its size and its node.  [`CDataMemory`] puts one straight
before the bytes it hands out, in a free list's element or in a large allocation, and finds it again from the
pointer it is given back ([`DATA_MEMORY_GET_ALLOCATION`]).

[`MemoryHeader.h`] holds what [`CDataMemory`] and [`CGeneralMemory`] share: the two allocation headers, the entries of
their ordered lists of free lists with the functions that order them ([`CompareFreeListDesc`],
[`CompareAlignedFreeListDesc`]), and what their walks use and return.  It also defines [`MEMORY_FREED_FILL`], the
byte (0xef) a debug build fills an allocation with when it is freed into a free list: all of the allocation but
uiSize, which is each header's first field.

### [`SDataMemoryAllocation::uiSize`]

How many bytes were asked for, not counting this header.  The memory tells a free list's allocation from a large
one by it, and [`CDataMemory::Grow`] changes it when an allocation grows or shrinks within its size class.

### [`SDataMemoryAllocation::psFreeListNode`]

The free list node the allocation's element is in, from which the memory finds the free list
([`SFNode::pcList`]) to free it.  It is NULL for a large allocation.  A data memory's free lists aren't slabbed, so
the node can't be found from the address as [`CGeneralMemory`] finds it.

## [`SGeneralMemoryAllocation`]

The header before each allocation of a general memory: size, number and label.  [`CGeneralMemory`] puts one
straight before the bytes it hands out and finds it again from the pointer ([`GENERAL_MEMORY_GET_ALLOCATION`]).  It
is 24 bytes in a 64 bit build and 16 in a 32 bit one, where a last field, uiUnused, pads it to a multiple of 8: an
element aligned to 8 bytes then has the bytes after its header aligned to 8 too.

It has no pointer to the allocation's free list node.  A general memory's free lists are made of 64KB slabs, so the
node is found from the allocation's address ([`CFreeList::GetSlabNode`]).

### [`SGeneralMemoryAllocation::uiSize`]

How many bytes were asked for, not counting this header.  The memory tells a free list's allocation from a large
one by it.

### [`SGeneralMemoryAllocation::uiAllocCount`]

The allocation's number: how many times the memory's Add had been called before this one.
[`CGeneralMemory::BreakOnAdd`] breaks on a number, and a walk returns it ([`SMemory::uiAllocCount`]), so an
allocation left over in one run can be caught being made in the next.

### [`SGeneralMemoryAllocation::szDebug`]

Four characters to label the allocation, with no terminating zero.  The memory sets all four to -1.
[`CMemoryAllocator::Malloc`] hands their address to a caller that asks for it, and StandardLib's [`CUnknowns`]
writes four characters of an object's class name there.  [`CGeneralMemory::SetDebugName`] sets them too.

## [`SFreeListDesc`]

An entry of a data memory's ordered list of free lists: a stride and its list.  [`CDataMemory`] keeps an array of
them sorted by stride ([`CompareFreeListDesc`]) and searches it when a size class has no free list yet in its index
by class ([`CDataMemory::GetOrAddFreeList`]).

### [`SFreeListDesc::pcFreeList`]

The free list, or NULL in an entry made only to search with.

### [`SFreeListDesc::iStride`]

What the array is sorted by: the size class's largest element size rounded up to the memory's alignment.

### [`SFreeListDesc::Init`]

Sets the stride and the free list; Init(iStride) sets the list to NULL, for an entry to search with.  Nothing calls
Init(pcFreeList, iStride): the memories set pcFreeList on the searched entry and insert that.

## [`SAlignedFreeListDesc`]

A general memory's free list entry: a stride, alignment and offset and its list.  [`CGeneralMemory`] keeps an array
of them sorted by all three ([`CompareAlignedFreeListDesc`]: stride, then alignment, then offset, the larger offset
first), since it has a free list for each alignment and offset asked for within a size class.

A memory that uses the plain [`SFreeListDesc`] still aligns its elements: they all have the one alignment and
offset, so the entry needn't say which.

### [`SAlignedFreeListDesc::iAlignment`]

The alignment asked for, in bytes.  It is 8 bits; [`CGeneralMemory::GetOrAddFreeList`] refuses one that isn't
a power of two up to 128.

### [`SAlignedFreeListDesc::iOffset`]

The offset asked for, in bytes.  It is 8 signed bits; [`CGeneralMemory::GetOrAddFreeList`] refuses one outside -128
to 127.

### [`SAlignedFreeListDesc::Init`]

Sets the stride, alignment, offset and free list, cutting the alignment and offset to 8 bits.
Init(iStride, uiAlignment, iOffset) sets the list to NULL, for an entry to search with.  Nothing calls the form
with pcFreeList.

## [`SMemoryIterator`]

Where a walk over a memory's allocations has got to.  The caller declares one and passes it to
[`CGeneralMemory::StartIteration`] and [`CGeneralMemory::Iterate`], or to [`CDataMemory`]'s, which keep their place
in it.  A walk goes through each free list's used elements, list after list, and then through the large
allocations.

### [`SMemoryIterator::bInFreeLists`]

Whether the walk is still in the free lists; false once it has moved on to the large allocations.

### [`SMemoryIterator::sFreeListIterator`]

The place within the present free list ([`CFreeList::Iterate`]).

### [`SMemoryIterator::pcFreeList`]

The free list the walk is in, or NULL once it is in the large allocations.

### [`SMemoryIterator::pvLarge`]

The large allocation the walk last returned, as its header's address, or NULL while it is in the free lists.

## [`SMemory`]

One allocation as a walk over a memory returns it, or the end of the walk.  StartIteration and Iterate of
[`CGeneralMemory`] and [`CDataMemory`] return one by value.

### [`SMemory::bValid`]

Whether this is an allocation; false means the walk has ended and the other fields say nothing.

### [`SMemory::pvMem`]

The allocation's bytes, as the memory handed them out.

### [`SMemory::uiAllocCount`]

The allocation's number in a general memory ([`SGeneralMemoryAllocation::uiAllocCount`]); always 0 from a data
memory, which doesn't number them.

### [`SMemory::uiSize`]

How many bytes were asked for.

### [`SMemory::Init`]

Sets it to the end of a walk: not valid, with NULL and zeros.

### [`SMemory::Set`]

Fills it in from an allocation's header: valid, the bytes after the header, and the header's size.  The form for a
general memory's header copies the allocation's number; the form for a data memory's sets it to 0.
