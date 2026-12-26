## [`SMemoryFreeListParams`]

One size class of a memory: the range of sizes that share a free list.  A [`CMemoryFreeListParams`] holds an array
of them in order of size, and [`CGeneralMemory`] and [`CDataMemory`] make a free list for a class the first time a
size in it is asked for.

Two kinds of size are in it.  A list size counts the memory's header before each allocation, and is what the free
list's elements are.  An element size is what a caller asks for, without the header.

### [`SMemoryFreeListParams::iMaxListSize`]

The size of the class's free list elements in bytes: the largest allocation of the class with the memory's header.

### [`SMemoryFreeListParams::iMaxElementSize`]

The largest size a caller can ask for that falls in this class: iMaxListSize less the header.

### [`SMemoryFreeListParams::iMinElementSize`]

The smallest size that falls in this class: one more than the class before's largest, or 1.  It and
iMaxElementSize are what [`CompareFreeListParam`] searches by, and what the memories' Grow checks to see whether a
new size stays in the allocation's class.

### [`SMemoryFreeListParams::iChunkSize`]

A count of elements for each node of the class's free list.  It is set, written and read, and nothing uses it: the
memories don't pass it to their free lists, which choose their own node sizes ([`CFreeList::AllocateNew`]).

### [`SMemoryFreeListParams::Init`]

Sets the class from list sizes, both counting the header.

- `iFreeListSize`: the class's list size.
- `iPrevSize`: the list size of the class before.  If that is no more than the header, the class starts at 1.
- `iChunkSize`: kept in iChunkSize, unused.
- `iHeaderSize`: the memory's header before each allocation.
- Returns: this, so the call can be an argument.

### [`SMemoryFreeListParams::Write`]

Writes the four fields with [`CFileWriter::WriteSize`], which writes four bytes each.

- Returns: false if a write failed.

### [`SMemoryFreeListParams::Read`]

Reads the four fields as Write wrote them.  It checks nothing: [`CMemoryFreeListParams::Read`] checks each class it
reads.

- Returns: false if a read failed.

## [`CMemoryFreeListParams`]

The size classes of a memory's free lists, and which class each size falls in.  [`CGeneralMemory`] has one of its own;
every [`CDataMemory`] made with its plain Init shares one, [`gcDataMemoryFreeListParams`], which [`DataMemoryInit`]
initialises, with its size indices, as threads share it.  A memory asks it three things: the largest size that goes in a
free list at all (GetMaxFreeListElementSize; anything larger is a large allocation), the class for a size
(GetFreeListParamsForSize), and that class's index (GetFreeListParamsIndexForSize), by which the memory keeps its free
lists.

Init makes the default classes: 31 of them, with list sizes from 24 bytes to 2,048
([`MEMORY_FREE_LIST_SIZE_LIMIT`]), 8 bytes apart at first and 128 apart at the end.  Since a list size counts the
header, what a class holds depends on the memory.  With the general memory's 24 byte header in a 64 bit build the
first class, 24 bytes, holds nothing at all, sizes 1 to 8 go in the 32 byte class, and the largest size in a free
list is 2,024.

A class is found through an array with an entry for every size up to the limit, built the first time it is asked
for and again after any change to the classes or the limit.  So finding a size's class is one read, not a search.
The index is 16 bits a size.

A caller can make its own classes instead: Init with bDefaultFreeListParams false, then AddParamBlock for each in
order of size.  The classes are written and read with the mallocators that own a memory
([`CMemoryAllocator::Write`], [`CDataMemoryAllocator::Write`]).

What isn't checked: that classes are added in order, and that a size given to GetFreeListParamsIndexForSize is within
the limit.  Read checks the classes it takes from a file.

### [`CMemoryFreeListParams::mcParams`]

The classes, in order of size.

### [`CMemoryFreeListParams::miHeaderSize`]

How many bytes the memory puts before each allocation, which is the difference between a list size and an element
size.  Init sets it.

### [`CMemoryFreeListParams::muiFreeListSizeLimit`]

The largest list size, header included.  It is 2,048 with the default classes; AddParamBlock raises it to a larger
class's size, and SetFreeListSizeLimit sets it.

### [`CMemoryFreeListParams::mcSizeIndices`]

For each element size from 0 to muiFreeListSizeLimit, the index in mcParams of the class it falls in.
BuildSizeIndices fills it.  The entry for 0 is 0, and a size too large for the last class has the count of classes,
which is no class's index.

### [`CMemoryFreeListParams::mbSizeIndicesValid`]

Whether mcSizeIndices matches the classes and limit.  Init, Kill, AddParamBlock and SetFreeListSizeLimit clear it,
and BuildSizeIndices sets it.

### [`CMemoryFreeListParams::Init`]

Initialises the classes for a memory whose header is iHeaderSize bytes.  With bDefaultFreeListParams it sets the
limit to [`MEMORY_FREE_LIST_SIZE_LIMIT`] and adds the default classes (InitFreeListParams); without, it leaves no
classes and a limit of 0, for AddParamBlock to fill.

### [`CMemoryFreeListParams::Kill`]

Frees the classes and the index of sizes, and sets the header size and limit to 0.

### [`CMemoryFreeListParams::AddParamBlock`]

Adds a class at the end, and marks the index of sizes to be built again.

AddParamBlock(iFreeListSize, iPrevSize, iChunkSize) takes element sizes, without the header,
unlike [`SMemoryFreeListParams::Init`]: it adds the header to both before making the class.  It raises the limit to the
new class's list size if that is larger.

AddParamBlock(psParam) adds a copy of a class already made, and leaves the limit alone.

- `iFreeListSize`: the largest size a caller can ask for in this class.
- `iPrevSize`: the largest size of the class before, or 0 for the first.
- `iChunkSize`: kept and unused ([`SMemoryFreeListParams::iChunkSize`]).

### [`CMemoryFreeListParams::GetFreeListParams`]

Returns the class at iIndex, or NULL if there is none.

### [`CMemoryFreeListParams::Read`]

Replaces the classes with those Write wrote.  It must follow Init, which sets the header size.  The file's element
sizes are kept, and the list sizes and the limit are worked out from them with this memory's own header, so classes
written by a build with another size of header can be read.

It reads and checks every class before it changes anything.  Each must follow the one before (IsNextParams), the last
must reach the limit, and the limit may be at most 16,384 bytes ([`MEMORY_FREE_LIST_MAX_SIZE_LIMIT`]), so that every
class's elements fit in a slab ([`SLAB_SIZE`]).

- Returns: false if a read failed or the classes were refused, and then the classes there were are kept.

### [`CMemoryFreeListParams::Write`]

Writes the header size, the limit, the count of classes and each class.

- Returns: false if a write failed.

### [`CMemoryFreeListParams::SetFreeListSizeLimit`]

Sets the largest list size and marks the index of sizes to be built again.  Read calls it with the limit the file's
classes have with this memory's header.

### [`CMemoryFreeListParams::GetFreeListParamsForSize`]

Returns the class that uiElementSize falls in.

- Returns: the class; NULL for a size of 0 or one larger than the last class's largest, though it is within the limit,
  which counts the header.

### [`CMemoryFreeListParams::GetFreeListParamsIndexForSize`]

Returns the index of the class that uiElementSize falls in, building the index of sizes first if it isn't valid.  If
there is no memory for the index of sizes it searches the classes instead (FindFreeListParamsIndex).
The size must be no more than the limit: it isn't checked, and a larger one reads past the index.  A size of 0
returns 0.

### [`CMemoryFreeListParams::GetFreeListSizeLimit`]

Returns the largest list size, header included.

### [`CMemoryFreeListParams::GetMaxFreeListElementSize`]

Returns the largest size a caller can ask for that goes in a free list: the limit less the header.  The memories
compare every size with it to choose between a free list and their large allocations.  It is 0 when there are no
classes: every allocation is then a large one.

### [`CMemoryFreeListParams::NumParams`]

How many classes there are.

### [`CMemoryFreeListParams::InitFreeListParams`]

Makes the 31 default classes, the last one's list size being the limit.  If there is no memory for them all it leaves
none and makes the limit 0, so that every allocation is one too large for a free list.

### [`CMemoryFreeListParams::FindFreeListParamsIndex`]

Finds the class uiElementSize falls in by a binary search of the classes ([`CompareFreeListParam`]).
BuildSizeIndices calls it for every size when the classes aren't in order.

- Returns: the class's index, or where a class for the size would go if there is none.

### [`CMemoryFreeListParams::BuildSizeIndices`]

Fills mcSizeIndices for every size up to the limit.  If the classes are in order (AreParamsOrdered) it fills each
class's range of sizes in one pass; otherwise it searches for each size.  The default classes with a 24 byte header
count as not in order, because the first holds nothing, so they are searched.

- Returns: false if there is no memory for the index, when it stays not valid.

### [`CMemoryFreeListParams::AreParamsOrdered`]

Whether every class has a smallest size no larger than its largest, and starts after the class before ends.

### [`CMemoryFreeListParams::IsNextParams`]

Whether a class read from a file can follow one whose largest element is uiPrevElementSize bytes.  Its largest element
must be no more than [`MEMORY_FREE_LIST_MAX_SIZE_LIMIT`], and its smallest must be over uiPrevElementSize and no more
than its largest.  The first class may instead hold nothing, from 1 to 0, as the default classes' does when the header
fills it.
