## [`SAlignedData`]

Where an aligned element's allocation starts, and how it was aligned.  It is the first part of an
[`SLLAlignedNode`], the header of each [`CLinkedListBlockAligned`] element.

### [`SAlignedData::uiSize`]

How many bytes the element has, not counting its header.  [`CLinkedListBlockAligned::Grow`] changes it when it grows
or shrinks an element in place.

### [`SAlignedData::pvAlloc`]

The address the mallocator returned, which [`CLinkedListBlockAligned::FreeNode`] frees.  The header starts between 0
and the alignment less one bytes after it, wherever the element's bytes come out aligned.

### [`SAlignedData::pvAllocEnd`]

One past the allocation's last byte.  AllocateDetached sets it; [`CLinkedListBlockAligned::Grow`] keeps an element where
it is while it ends no later than this, and ByteSize counts the allocation up to it.

### [`SAlignedData::iAlignment`]

The alignment the element was allocated with, 1 to 255.

### [`SAlignedData::iOffset`]

The offset the element was allocated with, -128 to 127: its address less this is a multiple of iAlignment.

## [`SAlignedDataDesc`]

An aligned element's size and alignment as CLinkedListBlockAligned writes it.  [`CLinkedListBlockAligned::Write`]
writes one before each element's bytes, and [`CLinkedListBlockAligned::Read`] allocates the element again from it.

### [`SAlignedDataDesc::uiSize`]

How many bytes the element has.

### [`SAlignedDataDesc::iAlignment`]

The element's alignment, 1 to 255.

### [`SAlignedDataDesc::iOffset`]

The element's offset from its alignment, -128 to 127.

### [`SAlignedDataDesc::Init`]

Sets the three fields.

### [`SAlignedDataDesc::Write`]

Writes the size in four bytes, the alignment and the offset in one byte each, then two bytes of 0: eight bytes, as a
32-bit build lays the struct out.

- Returns: false if a write failed.

### [`SAlignedDataDesc::Read`]

Reads the fields as Write wrote them, skipping the two bytes of 0.

- Returns: false if a read failed.

## [`SLLAlignedNode`]

A CLinkedListBlockAligned element's header: how it was aligned, then its link.  The element's bytes follow it, so
its address is the element's less sizeof(SLLAlignedNode) ([`CLinkedListBlockAligned::GetNode`]).  Its allocation may
start a few bytes before it (pvAlloc), the bytes the alignment skipped.

### [`SLLAlignedNode::sAligned`]

Where the element's allocation starts, its size, and how it was aligned.

### [`SLLAlignedNode::sNode`]

The element's link in the list.  It is the header's last field, so the element's bytes follow it straight away:
[`CBaseLinkedListBlock`]'s walk, given a node size of sizeof(SLLNode), finds them from it.

## [`CLinkedListBlockAligned`]

A linked list of elements each allocated apart at a given alignment.  Each element is one allocation of its size, its
header ([`SLLAlignedNode`]) and the alignment less one byte.  Within it the header is placed so that the element's
address, less the offset asked for, is a multiple of the alignment.  The header keeps the address allocated, to free.

It is a [`CBaseLinkedListBlock`] with a node size of sizeof(SLLNode): the header's link is its last field, so the base
class's walk, get, move and detach members find each element's bytes from it unchanged.  Allocating and freeing are
this class's own, since the allocation doesn't start at the header.

[`CGeneralMemory`] and [`CDataMemory`] keep their large allocations in one, those bigger than their largest free
list's elements ([`CGeneralMemory::AllocateInLargeList`]).  CGeneralMemory passes on the alignment and offset it is
asked for; CDataMemory always asks for an alignment of 4 ([`DATA_MEMORY_ALIGNMENT`]).  They grow them with
[`CLinkedListBlockAligned::Grow`] and walk them for their statistics and iterators.

Traps:

- Inserting before an element inserts after it ([`CBaseLinkedListBlock::InsertDetachedBeforeNode`]).

### [`CLinkedListBlockAligned::Init`]

Initialises the list empty, to allocate its elements from pcMalloc, or from the system allocator
([`gcSystemAllocator`]) if none is given.

### [`CLinkedListBlockAligned::Kill`]

Frees every element in the list, each from the address its allocation started at, and empties the list.  It doesn't
call [`CBaseLinkedListBlock::Kill`], which would free the wrong addresses, so the mallocator stays set.  Detached
elements aren't freed.

### [`CLinkedListBlockAligned::InsertAfterTail`]

Allocates an aligned element and links it in last.

- `uiSize`: the element's size in bytes.
- `uiAlignment`: what its address, less iOffset, is a multiple of; 1 to 255.
- `iOffset`: -128 to 127.
- Returns: the element's bytes, not cleared; NULL if it couldn't be allocated
  ([`CLinkedListBlockAligned::AllocateDetached`]).

### [`CLinkedListBlockAligned::InsertBeforeHead`]

Allocates an aligned element, as InsertAfterTail does, and links it in first.

- Returns: the element's bytes, not cleared; NULL if it couldn't be allocated.

### [`CLinkedListBlockAligned::InsertBeforeNode`]

Allocates an aligned element, as InsertAfterTail does, and links it in after pvPos, though its name says before
([`CBaseLinkedListBlock::InsertDetachedBeforeNode`]).

- Returns: the element's bytes, not cleared; NULL if it couldn't be allocated.  If pvPos is NULL the element is linked
  nowhere and is lost.

### [`CLinkedListBlockAligned::InsertAfterNode`]

Allocates an aligned element, as InsertAfterTail does, and links it in after pvPos.  Grow calls it to put a moved
element where the old one was.

- Returns: the element's bytes, not cleared; NULL if it couldn't be allocated.  If pvPos is NULL the element is linked
  nowhere and is lost.

### [`CLinkedListBlockAligned::Add`]

Allocates an element of uiSize bytes at uiAlignment, with no offset, and links it in last.

- Returns: the element's bytes, not cleared; NULL if it couldn't be allocated.

### [`CLinkedListBlockAligned::AllocateDetached`]

Allocates an aligned element in no list: one allocation of uiSize bytes, the header and uiAlignment less one bytes,
the header placed in it ([`CLinkedListBlockAligned::CalculateActualStart`]) so that the element's bytes, which follow
the header, are aligned.  It records the size, alignment, offset and the address allocated in the header.

- Returns: the header; NULL if uiAlignment is 0 or over 255, iOffset is outside -128 to 127, or the allocation failed.

### [`CLinkedListBlockAligned::Remove`]

Unlinks pvData's element and frees its allocation.  It doesn't check that the element is in this list.

### [`CLinkedListBlockAligned::SafeRemove`]

Unlinks and frees pvData's element, but only if it is in this list, found by walking from the head.

- Returns: whether it was in the list.

### [`CLinkedListBlockAligned::RemoveTail`]

Unlinks and frees the last element; does nothing if the list is empty.  It hides the base's, which would free the
element's link rather than its allocation.

### [`CLinkedListBlockAligned::FreeDetached`]

Frees the allocation of an element that isn't in the list; NULL does nothing.

### [`CLinkedListBlockAligned::FreeNode`]

Frees the allocation psNode's element is in, from the address the mallocator returned ([`SAlignedData::pvAlloc`]).
It doesn't unlink it.

### [`CLinkedListBlockAligned::Grow`]

Makes pvData's element uiNewSize bytes.  If the new size ends inside the element's allocation it changes the size
recorded and returns pvData; otherwise it allocates a new element after it, with the same alignment and offset, copies
the smaller size's bytes across and removes the old one.  A size of 0 removes the element.

The allocation's end is kept from when it was made ([`SAlignedData::pvAllocEnd`]).  [`CGeneralMemory`] and
[`CDataMemory`] grow their large allocations with it.

- Returns: the element's bytes, moved or not; NULL if uiNewSize is 0, the element removed, or if a new element couldn't
  be allocated, the old one left as it was.

### [`CLinkedListBlockAligned::Write`]

Writes the list to a file: the mallocator's name ([`WriteMallocator`]), then an [`SLinkedListBlockDesc`], then each
element from the head, an [`SAlignedDataDesc`] and then its bytes.

- Returns: false if a write failed.

### [`CLinkedListBlockAligned::Read`]

Reads a list Write wrote, into this one, which must not have been initialised: Read initialises it, with the
mallocator named in the file, once the header has been read.  Each element is allocated again with its alignment and
offset, so its address differs but is aligned as it was.  If it fails, the list holds nothing and needn't be killed.

- `pcMallocLife`: given the life of the mallocator read, which the caller ends after the list.  Without it a file with
  a local mallocator is refused ([`ReadMallocator`]).
- Returns: false if a read failed, the mallocator's name isn't known ([`ReadMallocator`]), or the file's node size
  isn't [`LINKED_LIST_FILE_NODE_SIZE`].

### [`CLinkedListBlockAligned::CalculateActualStart`]

Returns where in an allocation starting at pvMem a header goes: the first address at or after pvMem whose remainder
by uiAlignment is iOffset.  AllocateDetached passes the offset the header must have for the element's bytes after it
to be aligned.

- `iOffset`: 0 to uiAlignment less one.

### [`CLinkedListBlockAligned::GetNode`]

Returns the header of the element whose bytes pvMem points at; NULL for NULL.

### [`CLinkedListBlockAligned::ByteSize`]

How many bytes the elements' allocations take, adding up each one by walking the list.  An element grown or shrunk in
place still counts what was allocated for it.

### [`CLinkedListBlockAligned::GetNodeSize`]

Returns how many bytes pvMem's element's allocation took: the size it was allocated with, its header and its alignment
less one.

### [`CLinkedListBlockAligned::WriteHeader`]

Writes an [`SLinkedListBlockDesc`]: how many elements there are, and [`LINKED_LIST_FILE_NODE_SIZE`].

- Returns: false if a write failed.

### [`CLinkedListBlockAligned::WriteData`]

Writes each element from the head: an [`SAlignedDataDesc`], then its bytes.

- Returns: false if a write failed.

### [`CLinkedListBlockAligned::ReadHeader`]

Reads an [`SLinkedListBlockDesc`], checks its node size, and initialises the list with pcMalloc.

- `piNumElements`: set to how many elements follow.
- Returns: false if the read failed or the node size isn't [`LINKED_LIST_FILE_NODE_SIZE`].

### [`CLinkedListBlockAligned::ReadData`]

Reads iNumElements elements as WriteData wrote them, allocating each again with its alignment and offset and adding
it last.

- Returns: false if a read or an allocation failed, an alignment is 0, or an element's size is so large that its
  node's would wrap round; the elements read so far stay in the list, for Read to free.
