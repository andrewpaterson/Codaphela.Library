## [`CLinkedListTemplate`]

A linked list of Ms, each allocated apart, that stay where they are.  M is the class template's parameter.  It is a
[`CBaseLinkedListBlock`] whose header is an [`SLLNode`]: each element is one allocation, the two links and then an M.
Elements can be added and removed anywhere in the list while pointers to the others are held, which is what the
Collection Choice page names it for; the cost is two pointers and an allocation for each element.

Many classes keep a list of their parts in one: [`CGeneralMemory`] and [`CDataMemory`] their free lists
([`CLinkListFreeList`]), the compiler its translation units, libraries, configurations and header files
([`CListTranslationUnit`], [`CListLibraries`], [`CListConfigs`], [`CHeadFileList`]), [`CWorkerThreadPool`] its
queued tasks.  The HCP65 IDE's ListByHand check ([`CListByHand`]) names it for a struct whose elements leave the
middle of a list linked by hand.

It doesn't construct or destruct its elements, though it derives from [`CPostMalloc`]`<M>`: the insert members return
an M's bytes as they were allocated, and Remove and Kill free them without calling a destructor.  The callers
initialise each element themselves (CGeneralMemory calls [`CFreeList::Init`] on each it adds).  An M with virtual
functions has no table set; it isn't clear whether that was meant.

Inserting before an element inserts after it, as for every [`CBaseLinkedListBlock`]
([`CBaseLinkedListBlock::InsertDetachedBeforeNode`]).

### [`CLinkedListTemplate::muiDataSize`]

The size of an element, sizeof(M).  Init sets it.

### [`CLinkedListTemplate::Init`]

Initialises the list empty, to allocate its elements from pcMalloc, or from the system allocator
([`gcSystemAllocator`]) if none is given.

### [`CLinkedListTemplate::Kill`]

Frees every element in the list without destructing it ([`CBaseLinkedListBlock::Kill`]).  Detached elements aren't
freed.

### [`CLinkedListTemplate::InsertAfterTail`]

Allocates an element and links it in last.

- Returns: the new M, not constructed or cleared; NULL if the allocation failed.

### [`CLinkedListTemplate::InsertBeforeHead`]

Allocates an element and links it in first.

- Returns: the new M, not constructed or cleared; NULL if the allocation failed.

### [`CLinkedListTemplate::InsertBeforeNode`]

Allocates an element and links it in after psPos, though its name says before
([`CBaseLinkedListBlock::InsertDetachedBeforeNode`]).  If psPos is NULL the element is linked nowhere and is lost
unless freed.

- Returns: the new M, not constructed or cleared; NULL if the allocation failed.

### [`CLinkedListTemplate::InsertAfterNode`]

Allocates an element and links it in after psPos.  If psPos is NULL the element is linked nowhere and is lost unless
freed.

- Returns: the new M, not constructed or cleared; NULL if the allocation failed.

### [`CLinkedListTemplate::Add`]

Allocates an element and links it in last: InsertAfterTail.

- Returns: the new M, not constructed or cleared; NULL if the allocation failed.

### [`CLinkedListTemplate::GetHead`]

Returns the first element, or NULL if the list is empty.

### [`CLinkedListTemplate::GetTail`]

Returns the last element, or NULL if the list is empty.

### [`CLinkedListTemplate::GetNext`]

Returns the element after pvData, or NULL if pvData is the last.  pvData must not be NULL.

### [`CLinkedListTemplate::GetPrev`]

Returns the element before pvData, or NULL if pvData is the first.  pvData must not be NULL.

### [`CLinkedListTemplate::Remove`]

Unlinks pvData and frees it, without destructing it.  It doesn't check that pvData is in this list.

### [`CLinkedListTemplate::SafeRemove`]

Unlinks and frees pvData, but only if it is in this list, found by walking from the head.

- Returns: whether it was in the list.

### [`CLinkedListTemplate::ByteSize`]

How many bytes the elements take, headers included: the count, found by walking the list, times the header's size
and sizeof(M).

### [`CLinkedListTemplate::Write`]

Writes the list to a file: the mallocator's name ([`WriteMallocator`]), then an [`SLinkedListTemplateDesc`], then
each element's bytes from the head.  The bytes are written as they are: pointers in an M mean nothing when read back.

- Returns: false if a write failed.

### [`CLinkedListTemplate::Read`]

Reads a list Write wrote, into this one, which must not have been initialised: Read initialises it, with the
mallocator named in the file, once the header has been read.  The elements' bytes are copied in, not constructed.
If it fails, the list holds nothing and needn't be killed.

- `pcMallocLife`: given the life of the mallocator read, which the caller ends after the list.  Without it a file with
  a local mallocator is refused ([`ReadMallocator`]).
- Returns: false if a read failed, the mallocator's name isn't known ([`ReadMallocator`]), or the file's node size or
  element size isn't this build's.

### [`CLinkedListTemplate::InsertDetachedAfterTail`]

Links a detached element in last.  It takes the M, where the base class's takes its header.

### [`CLinkedListTemplate::AllocateDetached`]

Allocates an element of sizeof(M) bytes in no list, its links cleared ([`CBaseLinkedListBlock::AllocateDetached`]).

- Returns: the element's header; NULL if the allocation failed.

### [`CLinkedListTemplate::DataGetNode`]

Returns the header of the element pvData; NULL for NULL.

### [`CLinkedListTemplate::WriteHeader`]

Writes an [`SLinkedListTemplateDesc`]: how many elements there are, [`LINKED_LIST_FILE_NODE_SIZE`] and sizeof(M).

- Returns: false if a write failed.

### [`CLinkedListTemplate::WriteData`]

Writes each element's bytes from the head, sizeof(M) each.

- Returns: false if a write failed.

### [`CLinkedListTemplate::ReadHeader`]

Reads an [`SLinkedListTemplateDesc`], checks its sizes, and initialises the list with pcMalloc.

- `piNumElements`: set to how many elements follow.
- Returns: false if the read failed, or the node size isn't [`LINKED_LIST_FILE_NODE_SIZE`] or the element size isn't
  sizeof(M); the list isn't initialised then.

### [`CLinkedListTemplate::ReadData`]

Reads iNumElements elements, adding each last and reading its bytes into it.

- Returns: false if a read failed or an element couldn't be allocated; the elements read so far stay in the list.
