## [`CListTemplateMinimal`]

A fixed number of elements of any size packed into one block, read by index.  The block is one allocation the
caller makes and frees; the list is laid over its start and is never constructed.  It holds, in order:

1. The list's own fields: how many elements and bytes it has room for and how many are used.
2. An offset for each element, from the start of the block to the element's bytes (maiFieldOffsets).
3. The elements' bytes, one element straight after another, in the order they were added.

It is driven in a fixed order.  The caller asks TotalSize how big the block must be for a number of elements and
for the bytes they come to in all, allocates that (`#!text malloc`), and calls Init on it with the same two numbers.
It then adds the elements in order with Add, each with its own size in bytes, and reads them back with Get.  The
block holds what Init sized it for and no more: an Add past either limit returns NULL and adds nothing.  Nothing is
removed, moved or resized, so a pointer to an element lasts as long as the block.  The caller frees the block
(`#!text free`); Kill only empties the list.

`M` is the type the elements are handed out as, and nothing else: sizes are in bytes, an element may be any number
of bytes long, and only the first element is sure to start where an `M` bigger than a char must be aligned.

Its users:

- [`CListCharsMinimal`] is the list of char, with strings as its elements.  [`CCSVFileImmutable`] packs each row of a
  delimited text file into one of those, a string a cell, which is where the names here come from: the elements are
  a row's fields, and miRowLength is the row's length.
- [`CIndexTreeFile::GetNodesKeys`] packs the keys of an index tree's deleted nodes into one, and
  [`CIndexTreeFile::FlushDeleted`] reads each key and its length back to remove the node from the file.

### [`CListTemplateMinimal::miNumElements`]

How many elements the block has room for.  Init sets it; Add adds nothing once this many are held, and
AllocatedElements returns it.

### [`CListTemplateMinimal::miRowLength`]

How many bytes of elements the block has room for, all the elements together.  Init sets it, and Add adds nothing
that would pass it.  For [`CListCharsMinimal`] it counts each string's terminating zero.

### [`CListTemplateMinimal::miTotalSize`]

How many bytes the whole block is, as TotalSize works it out.  Init sets it and nothing reads it.

### [`CListTemplateMinimal::miUsedElements`]

How many elements have been added.  Init and Kill set it to 0, Add adds one, and NumElements returns it.

### [`CListTemplateMinimal::miUsedLength`]

How many bytes the added elements take.  Init and Kill set it to 0 and Add adds each element's size.  The next
element goes this many bytes after the first one's start.

### [`CListTemplateMinimal::maiFieldOffsets`]

The offset of each element's bytes from the start of the block, an int an element.  It is declared with one entry
and runs on past the end of the class into the block: TotalSize leaves room for the rest, a pointer's size for each
element where an int's would do.  Init sets entry 0 to where the elements' bytes start, straight after that room,
before anything is added, and Add and Get(iIndex, piSize) take the start from it; Add sets the others.

### [`CListTemplateMinimal::TotalSize`]

Returns how many bytes a block must have to hold iNumElements elements of iRowLength bytes in all: the class, a
pointer's size for each element's offset, and the elements' bytes.  It is static, since it is asked before there is
a block.

- `iNumElements`: the most elements the list will hold.
- `iRowLength`: the bytes of all the elements together.

### [`CListTemplateMinimal::Init`]

Initialises the block as an empty list with room for iNumFields elements of iRowLength bytes in all, and sets where
the elements' bytes start.  The block must have TotalSize bytes for the same two numbers: Init doesn't know how big
it is.

- `iNumFields`: the most elements the list will hold.
- `iRowLength`: the bytes of all the elements together.

### [`CListTemplateMinimal::Kill`]

Sets the used elements and bytes to 0, which empties the list.  It doesn't free the block: the caller does.  The
list can be added to again afterwards.

### [`CListTemplateMinimal::Get`]

Returns the element at iIndex, in the block.  Get(iIndex, piSize) also sets piSize to how many bytes the element
has: up to where the next element starts, or for the last element up to the end of the bytes added.

- `iIndex`: the element, counted from 0 in the order added.
- `piSize`: set to the element's size in bytes; 0 if there is no such element.
- Returns: the element; NULL if iIndex isn't less than NumElements.

### [`CListTemplateMinimal::Add`]

Adds an element of iSize bytes after the last one in the block and records where it starts.  Given pv it copies the
bytes from there; without it the element's bytes are left for the caller to fill.  It adds nothing if the list already
holds as many elements as Init gave room for, or has fewer than iSize bytes left.

- `pv`: the bytes to copy.
- `iSize`: how many bytes, not how many `M`.
- Returns: the element in the block; NULL if it wasn't added.

### [`CListTemplateMinimal::NumElements`]

How many elements have been added.

### [`CListTemplateMinimal::AllocatedElements`]

How many elements Init gave the list room for.
