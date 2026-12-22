## [`SLinkedListBlockDesc`]

The count and node size a CLinkedListBlock writes before its elements.  [`CLinkedListBlock::Write`] and
[`CLinkedListBlockAligned::Write`] both write one after their mallocator's name, and their Reads read it back and
check its node size before reading the elements.

### [`SLinkedListBlockDesc::iNumElements`]

How many elements follow it in the file.

### [`SLinkedListBlockDesc::uiNodeSize`]

The size of the node header the list was written with, as a 32-bit build has it:
[`LINKED_LIST_BLOCK_FILE_NODE_SIZE`] for a [`CLinkedListBlock`], [`LINKED_LIST_FILE_NODE_SIZE`] for a
[`CLinkedListBlockAligned`].  It is the 32-bit size whatever the build, so a file is the same from 32- and 64-bit
builds; a Read fails on any other.

### [`SLinkedListBlockDesc::Init`]

Sets both fields.

### [`SLinkedListBlockDesc::Write`]

Writes the element count, then the node size, four bytes each ([`CFileWriter::WriteSize`]).

- Returns: false if a write failed.

### [`SLinkedListBlockDesc::Read`]

Reads the element count and the node size, as Write wrote them.

- Returns: false if a read failed.

## [`SLinkedListTemplateDesc`]

The header CLinkedListTemplate writes before its elements.  [`CLinkedListTemplate::Write`] writes it after its
mallocator's name; [`CLinkedListTemplate::Read`] reads it back and fails if its node or element size isn't the one
the reading build has.

### [`SLinkedListTemplateDesc::iNumElements`]

How many elements follow it in the file.

### [`SLinkedListTemplateDesc::uiNodeSize`]

The size of the node header, [`LINKED_LIST_FILE_NODE_SIZE`]: a 32-bit build's sizeof(SLLNode), whatever the build.

### [`SLinkedListTemplateDesc::uiDataSize`]

The size of each element, sizeof(M) in the build that wrote it.  A struct holding a pointer or a size is a different
size in 32- and 64-bit builds, so such a list written by one isn't read by the other.

### [`SLinkedListTemplateDesc::Init`]

Sets the three fields.

### [`SLinkedListTemplateDesc::Write`]

Writes the element count, the node size and the element size, four bytes each ([`CFileWriter::WriteSize`]).

- Returns: false if a write failed.

### [`SLinkedListTemplateDesc::Read`]

Reads the three fields, as Write wrote them.

- Returns: false if a read failed.

## [`CBaseLinkedListBlock`]

A linked list that allocates each element with its node header in front.  Each element is one allocation from the
list's mallocator ([`CMalloc`], its base): a header of muiNodeSize bytes, starting with the [`SLLNode`] that
[`CBaseLinkedListBlock::mcList`] links, then the element's own bytes.  Callers are given and give back pointers to
the element's bytes, never to its header.  An element stays where it was allocated until it is freed, whatever is
added or removed around it.

It isn't used on its own: its subclasses choose the header.

- [`CLinkedListTemplate`]`<M>`: the header is an SLLNode and every element an M.
- [`CLinkedListBlock`]: the header ([`SLLBlockNode`]) also keeps the element's size, so elements can be of any size
  and the list can be written to a file.
- [`CLinkedListBlockAligned`]: each element is aligned, its header ([`SLLAlignedNode`]) keeping where its
  allocation starts.

An element can be detached: unlinked but not freed.  [`CBaseLinkedListBlock::Detach`] takes one out of the list,
the InsertDetached members link one in again, and [`CBaseLinkedListBlock::FreeDetached`] frees one.  [`CFreeList`]
keeps the last chunk it emptied detached, to reuse; [`CThreadPool`] detaches a thread that has stopped, kills it and
then frees it.

No count is kept: [`CBaseLinkedListBlock::NumElements`], [`CBaseLinkedListBlock::Get`],
[`CBaseLinkedListBlock::IndexOf`] and [`CBaseLinkedListBlock::IsInList`] walk the list.  Nothing checks that an
element passed in is in this list.  The list never constructs or destructs an element; Kill only frees them.

Inserting before an element inserts after it: [`CBaseLinkedListBlock::InsertDetachedBeforeNode`] calls
[`CLinkedList::InsertAfterNode`].  So do [`CBaseLinkedListBlock::InsertBeforeNode`] and every subclass's
InsertBeforeNode, which reach it.

### [`CBaseLinkedListBlock::mcList`]

The links: each element's header starts with a node of it.

### [`CBaseLinkedListBlock::muiNodeSize`]

The size of each element's header: how far its bytes are from the start of its allocation.  Each subclass's Init sets
it: sizeof(SLLBlockNode) for [`CLinkedListBlock`]; sizeof(SLLNode) for [`CLinkedListTemplate`], and for
[`CLinkedListBlockAligned`], whose header ends with its SLLNode.

### [`CBaseLinkedListBlock::Init`]

Initialises the list empty, to allocate its elements from pcMalloc, or from the system allocator
([`gcSystemAllocator`]) if none is given.

- `uiNodeSize`: the size of each element's header, [`CBaseLinkedListBlock::muiNodeSize`].

### [`CBaseLinkedListBlock::Kill`]

Frees every element in the list and forgets the mallocator.  It doesn't free detached elements, and it doesn't
destruct the elements it frees.  [`CLinkedListBlockAligned::Kill`] frees its own, without calling it.

### [`CBaseLinkedListBlock::InsertAfterTail`]

Allocates an element of uiDataSize bytes, its header in front, and links it in last.  The subclasses hide it with
their own, which set their headers.

- Returns: the element's bytes, not cleared.

### [`CBaseLinkedListBlock::InsertBeforeHead`]

Allocates an element of uiDataSize bytes and links it in first.

- Returns: the element's bytes, not cleared.

### [`CBaseLinkedListBlock::InsertBeforeNode`]

Allocates an element of uiDataSize bytes and links it in after pvPos, though its name says before
([`CBaseLinkedListBlock::InsertDetachedBeforeNode`]).  If pvPos is NULL the element is linked nowhere: it is returned
all the same, and is lost unless it is freed (FreeDetached).

- Returns: the element's bytes, not cleared.

### [`CBaseLinkedListBlock::InsertAfterNode`]

Allocates an element of uiDataSize bytes and links it in after pvPos.  If pvPos is NULL the element is linked
nowhere, as for InsertBeforeNode.

- Returns: the element's bytes, not cleared.

### [`CBaseLinkedListBlock::GetHead`]

Returns the first element's bytes, or NULL if the list is empty.

### [`CBaseLinkedListBlock::GetTail`]

Returns the last element's bytes, or NULL if the list is empty.

### [`CBaseLinkedListBlock::GetNext`]

Returns the bytes of the element after pvData, or NULL if pvData is the last.  pvData must not be NULL.

### [`CBaseLinkedListBlock::GetPrev`]

Returns the bytes of the element before pvData, or NULL if pvData is the first.  pvData must not be NULL.

### [`CBaseLinkedListBlock::RemoveTail`]

Unlinks and frees the last element; nothing if the list is empty.  [`CLinkedListBlockAligned`] doesn't hide it, so
on an aligned list it frees the wrong address (the element's link, not its allocation): it calls this class's
Remove, not the aligned list's.  Only [`CSafeLinkedListBlock::RemoveTail`] calls it, on a [`CLinkedListBlock`].

### [`CBaseLinkedListBlock::Remove`]

Unlinks pvData's element and frees it.  It doesn't check that the element is in this list.

### [`CBaseLinkedListBlock::SafeRemove`]

Unlinks and frees pvData's element, but only if it is in this list, found by walking from the head.

- Returns: whether it was in the list.

### [`CBaseLinkedListBlock::MoveToHead`]

Moves pvData's element to the front of the list.  It must be in this list.

### [`CBaseLinkedListBlock::MoveToTTail`]

Moves pvData's element to the end of the list.  It must be in this list.  The name's double T is in the code.

### [`CBaseLinkedListBlock::InsertDetachedAfterTail`]

Links a detached element in last.

- `psNode`: the element's header, as [`CBaseLinkedListBlock::AllocateDetached`] returns it.
- Returns: the element's bytes.

### [`CBaseLinkedListBlock::InsertDetachedBeforeHead`]

Links a detached element in first.

- `psNode`: the element's header.
- Returns: the element's bytes.

### [`CBaseLinkedListBlock::InsertDetachedBeforeNode`]

Links a detached element in after psPos, though its name says before: it calls [`CLinkedList::InsertAfterNode`].  It
does nothing if either is NULL.

- `psData`: the detached element's header.
- `psPos`: the header of the element it goes beside.
- Returns: the element's bytes, whether or not it was linked.

### [`CBaseLinkedListBlock::InsertDetachedAfterNode`]

Links a detached element in after psPos.  It does nothing if either is NULL.

- `psData`: the detached element's header.
- `psPos`: the header of the element it goes after.
- Returns: the element's bytes, whether or not it was linked.

### [`CBaseLinkedListBlock::Detach`]

Unlinks an element without freeing it.  It stays where it is, and can be linked in again (InsertDetachedAfterTail and
the rest) or freed (FreeDetached).  One overload takes the element's header, the other its bytes.

### [`CBaseLinkedListBlock::FreeDetached`]

Frees an element that isn't in the list; NULL does nothing.  Freeing one that is still linked leaves the list
pointing at freed memory.

### [`CBaseLinkedListBlock::NumElements`]

How many elements are in the list, counted by walking it.  Detached elements aren't counted.

### [`CBaseLinkedListBlock::Get`]

Returns the bytes of the element at iNum, 0 being the head, walking from the head; NULL past the end.

### [`CBaseLinkedListBlock::IndexOf`]

Finds pvData's element by walking from the head.

- Returns: its position, 0 being the head; ARRAY_ELEMENT_NOT_FOUND (MAX_SIZE) if it isn't in the list.

### [`CBaseLinkedListBlock::IsInList`]

Whether pvData's element is in the list, found by walking from the head.

### [`CBaseLinkedListBlock::BubbleSort`]

Sorts the list by fCompare, which is given two elements' bytes ([`CLinkedList::BubbleSort`]).  It moves links, not
elements, so a pointer to an element stays good.  [`CInputDeviceValues::Sort`] sorts its values with it.

### [`CBaseLinkedListBlock::InsertDetachedIntoSorted`]

Links a detached element in before the first element fCompare says is greater, or last
([`CLinkedList::InsertIntoSorted`]).  It fails on an empty list, as CLinkedList::InsertIntoSorted does.  Only
[`CSafeLinkedListBlock::InsertDetachedIntoSorted`] calls it, and nothing calls that.

### [`CBaseLinkedListBlock::AllocateDetached`]

Allocates an element of uiDataSize bytes with a header of muiNodeSize bytes in front, its links cleared and in no
list.  It doesn't check that the allocation succeeded.

- Returns: the element's header.

### [`CBaseLinkedListBlock::Swap`]

Exchanges the places of two elements in the list ([`CLinkedList::Swap`]); the elements don't move.  Nothing calls
it.

### [`CBaseLinkedListBlock::NodeGetData`]

Returns the bytes of the element psNode heads, muiNodeSize bytes after it; NULL for NULL.

### [`CBaseLinkedListBlock::DataGetNode`]

Returns the header of the element whose bytes pvData points at, muiNodeSize bytes before it; NULL for NULL.
