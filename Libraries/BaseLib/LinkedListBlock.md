## [`SLLBlockNode`]

A CLinkedListBlock element's header: its links and its size.  It is the [`SLLNode`] that links the element, with the
element's size after it; the element's bytes follow the header.

### [`SLLBlockNode::uiSize`]

How many bytes the element has, not counting the header.  [`CLinkedListBlock::AllocateDetached`] sets it.
[`CLinkedListBlock::ByteSize`] and [`CLinkedListBlock::Write`] read it.

## [`CLinkedListBlock`]

A linked list of elements of any size, each allocated apart.  It is a [`CBaseLinkedListBlock`] whose header is an
[`SLLBlockNode`]: each element is one allocation, a header that links it and keeps its size, then the element's
bytes.  An element never moves while it is allocated, and the caller says each element's size when adding it.

Because each element knows its size, the list can be written to a file and read back ([`CLinkedListBlock::Write`],
[`CLinkedListBlock::Read`]); [`CLinkedListTemplate`] does the same for elements all one type.

It is used where elements differ in size or are made in place:

- [`CFreeList`] keeps its chunks in one, each a header and a bit array then the elements, and keeps the last chunk it
  emptied detached, to reuse.
- [`CClass`] (StandardLib) keeps its fields' descriptions in one ([`CClass::macFields`]).
- [`CTileMapGenerator`] keeps its tile sources, and [`CFatInfoSectorCache`] its cached sectors.
- [`CLogFile`] keeps its commands in one, a write's bytes after its command.
- [`CSafeLinkedListBlock`] wraps one in a mutex.

Inserting before an element inserts after it, as for every [`CBaseLinkedListBlock`]
([`CBaseLinkedListBlock::InsertDetachedBeforeNode`]).

### [`CLinkedListBlock::Init`]

Initialises the list empty, to allocate its elements from pcMalloc, or from the system allocator
([`gcSystemAllocator`]) if none is given.

### [`CLinkedListBlock::Kill`]

Frees every element in the list ([`CBaseLinkedListBlock::Kill`]).  Detached elements aren't freed.

### [`CLinkedListBlock::Add`]

Allocates an element of uiDataSize bytes and links it in last: InsertAfterTail.

- Returns: the element's bytes, not cleared; NULL if the allocation failed.

### [`CLinkedListBlock::ByteSize`]

How many bytes the elements in the list take, headers included, adding up each one by walking the list.  It counts
the bytes asked for, not what the mallocator spends on each allocation.

### [`CLinkedListBlock::Write`]

Writes the list to a file: the mallocator's name ([`WriteMallocator`]), then an [`SLinkedListBlockDesc`], then each
element from the head, its size in four bytes and then its bytes.  The bytes are written as they are: an element
holding pointers is written with them, and they mean nothing when read back.

- Returns: false if a write failed.

### [`CLinkedListBlock::Read`]

Reads a list Write wrote, into this one, which must not have been initialised: Read initialises it, with the
mallocator named in the file, once the header has been read.  If it fails, the list holds nothing and needn't be
killed.

- `pcMallocLife`: given the life of the mallocator read, which the caller ends after the list.  Without it a file with
  a local mallocator is refused ([`ReadMallocator`]).
- Returns: false if a read failed, the mallocator's name isn't known ([`ReadMallocator`]), or the file's node size
  isn't [`LINKED_LIST_BLOCK_FILE_NODE_SIZE`].

### [`CLinkedListBlock::InsertDetachedAfterTail`]

Links a detached element in last.  It takes the element's bytes, where the base class's takes its header.

### [`CLinkedListBlock::InsertAfterTail`]

Allocates an element of uiDataSize bytes, records its size, and links it in last.

- Returns: the element's bytes, not cleared; NULL if the allocation failed.

### [`CLinkedListBlock::InsertBeforeHead`]

Allocates an element of uiDataSize bytes, records its size, and links it in first.

- Returns: the element's bytes, not cleared; NULL if the allocation failed.

### [`CLinkedListBlock::InsertBeforeNode`]

Allocates an element of uiDataSize bytes, records its size, and links it in after pvPos, though its name says before
([`CBaseLinkedListBlock::InsertDetachedBeforeNode`]).  If pvPos is NULL the element is linked nowhere and is lost
unless freed.

- Returns: the element's bytes, not cleared; NULL if the allocation failed.

### [`CLinkedListBlock::InsertAfterNode`]

Allocates an element of uiDataSize bytes, records its size, and links it in after pvPos.  If pvPos is NULL the element
is linked nowhere and is lost unless freed.

- Returns: the element's bytes, not cleared; NULL if the allocation failed.

### [`CLinkedListBlock::GetNodeSize`]

Returns how many bytes pvData's element takes, its header included.

### [`CLinkedListBlock::GetDataSize`]

Returns how many bytes pvData's element has, not counting its header.

### [`CLinkedListBlock::AllocateDetached`]

Allocates an element of uiDataSize bytes, in no list, and records its size in its header.

- Returns: the element's header; NULL if the allocation failed.

### [`CLinkedListBlock::DataGetNode`]

Returns the header of the element whose bytes pvData points at; NULL for NULL.

### [`CLinkedListBlock::WriteHeader`]

Writes an [`SLinkedListBlockDesc`]: how many elements there are, and [`LINKED_LIST_BLOCK_FILE_NODE_SIZE`].

- Returns: false if a write failed.

### [`CLinkedListBlock::WriteData`]

Writes each element from the head: its size in four bytes, then its bytes.

- Returns: false if a write failed.

### [`CLinkedListBlock::ReadHeader`]

Reads an [`SLinkedListBlockDesc`], checks its node size, and initialises the list with pcMalloc.

- `piNumElements`: set to how many elements follow.
- Returns: false if the read failed or the node size isn't [`LINKED_LIST_BLOCK_FILE_NODE_SIZE`]; the list isn't
  initialised then.

### [`CLinkedListBlock::ReadData`]

Reads iNumElements elements as WriteData wrote them, adding each last.

- Returns: false if a read or an allocation failed, or an element's size is so large that its node's would wrap round;
  the elements read so far stay in the list, for Read to free.
