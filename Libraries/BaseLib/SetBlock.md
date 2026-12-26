## [`SSetBlockIterator`]

Where a walk of a [`CSetBlock`] is: which of its arrays, and the index in it.  It declares nothing of its own: it is
an [`SArraySortedIterator`], whose iArrayBlock counts the set's sorted array first and then each holding array, and
whose iIndex is the element in that array.  [`CSetBlock::StartIteration`] fills it in and [`CSetBlock::Iterate`]
moves it on.

## [`CSetBlock`]

A sorted set of elements of any size, each copied into a node of its own.  An element is a run of bytes, up to
[`MAX_KEY_SIZE`] (4 KB, or 260 bytes on the W65C816), and is its own key: there is no value beside it.
[`CSetBlock::Put`] allocates a node from the set's mallocator, an [`SSNode`] header (the element's size and compare
function) with the bytes after it, and adds a pointer to the node to a [`CArrayBlockSorted`]
([`CSetBlock::mapArray`]).  The set owns the nodes: [`CSetBlock::Remove`] and [`CSetBlock::Kill`] free them.

Elements are compared one of two ways, chosen by Init.  Without a compare function the array compares nodes
with [`CompareSNodeData`]: their bytes, as [`MemCmp`] does, a shorter element that starts like a longer one coming
first.  With one ([`CSetString`] passes [`StringCompare`] or [`StringInsensitiveCompare`]) it compares them with
[`CompareSNode`], which calls the first node's function on the two elements' bytes.

The sorted array adds in bulk.  An element goes first into one of four holding arrays of 256, each kept sorted, and
the holding arrays are merged into the sorted array when the last of them fills.  A look-up searches the sorted array
and then each holding array, so it costs up to five binary searches.  A walk goes through the sorted array and then
through each holding array: it is in key order only when nothing is held, after [`CSetBlock::Pack`] or
[`CSetBlock::Sort`] (Write merges too).

Two callbacks change what is done with a node.  A [`CDataFree`] given to SetDataFreeCallback is called as each node
is freed; a [`CDataIO`] given to SetDataIOCallback writes and reads each element, the set itself by default (its
WriteData and ReadData write the bytes).  Both are handed the node, an SSNode pointer, not the element's bytes.

[`CSetString`] and [`CSetTemplate`] are its typed forms.  Nothing outside BaseLib's tests uses any of the three.
BaseLib's Collection Choice page names [`CHashSetString`] and
[`CHashSetTemplate`] for new code.

### [`CSetBlock::mapArray`]

The sorted array of pointers to the nodes: its elements are SSNode pointers, compared through the nodes as above.

### [`CSetBlock::miLargestDataSize`]

The size of the largest element allocated since Init, Kill or Read.  AllocateNode sets it; nothing reads it.

### [`CSetBlock::mbOverwrite`]

Whether Put replaces an element that is already there (true) or refuses it (false).  Init sets it.  The file doesn't
hold it, so Read sets it to true, as an Init that isn't told does.

### [`CSetBlock::mpcDataFree`]

What is told of each node as it is freed, or NULL for nothing.

### [`CSetBlock::mpcDataIO`]

What writes and reads each element: the set itself unless SetDataIOCallback or Read sets another.

### [`CSetBlock::mfCompare`]

The function comparing two elements' bytes, or NULL to compare the bytes themselves.  AllocateNode copies it into
each node, and GetNode into the node it looks for.

### [`CSetBlock::_Init`]

Sets every field empty without allocating anything: no mallocator, no compare function, no callbacks, the set itself
as its writer, and overwrite off.  Only the tests call it.

### [`CSetBlock::Init`]

Initialises the set empty: the mallocator, the compare function and whether Put overwrites.  The sorted array gets
four holding arrays of 256.  The callbacks are cleared, the set itself writing and reading its elements.  The forms
without a mallocator use [`gcSystemAllocator`].  Without fCompare the array compares bytes ([`CompareSNodeData`]);
with it, through the nodes ([`CompareSNode`]).

- `pcMalloc`: allocates the nodes and the arrays.
- `fCompare`: compares two elements' bytes; NULL to compare the bytes themselves.
- `fNodeCompare`: compares two node pointers in the array; the other forms choose it.
- `bOverwrite`: whether Put replaces an element that is already there.

### [`CSetBlock::Kill`]

Frees every node, in the sorted array and in the holding arrays, telling the free callback of each first, and then frees
the arrays.  It merges nothing, as there may be no memory to merge in.

### [`CSetBlock::ReInit`]

Empties the set: kills it and initialises it again with the same mallocator, compare functions, overwrite and
callbacks.

### [`CSetBlock::Get`]

Finds the element equal to pvData's iDataSize bytes.

- Returns: the element's bytes in the set, or NULL if it isn't there or is longer than [`MAX_KEY_SIZE`].

### [`CSetBlock::GetNode(const void*, size)`]

Finds the node of the element equal to pvData's iDataSize bytes.  It builds a node to compare with on the stack,
copying the bytes into a buffer of [`MAX_KEY_SIZE`], and searches the array for it.

- Returns: the node, or NULL if it isn't there.  An element longer than MAX_KEY_SIZE logs an error and returns NULL.

### [`CSetBlock::GetNode(SSetBlockIterator*)`]

Returns the node the walk is at, or NULL if the walk is past the end.

### [`CSetBlock::Put`]

Copies pvData's iDataSize bytes into a new node and adds it to the set.  If the element is there already, an
overwriting set puts the new node in the old one's place and frees the old one, so a pointer to the old copy is left
dangling; a set that doesn't overwrite logs an error and returns NULL.  pvData may point at the element the set holds.

- Returns: the copy's bytes in the set; NULL if it is longer than [`MAX_KEY_SIZE`] (an error is logged), already there
  in a set that doesn't overwrite, or there is no memory for it, when the set is left as it was.

### [`CSetBlock::Remove`]

Takes the element equal to pvData's iDataSize bytes out of the array and frees its node, telling the free callback
first.

- Returns: false if it wasn't there.

### [`CSetBlock::Has`]

Whether an element equal to pvData's iDataSize bytes is in the set.

### [`CSetBlock::NumElements`]

How many elements the set holds, sorted and held.

### [`CSetBlock::GetSortedSize`]

How many elements are in the sorted array, leaving out the holding arrays.

### [`CSetBlock::GetHoldingSize`]

How many elements are in the holding arrays, waiting to be merged into the sorted array.

### [`CSetBlock::GetArray`]

Returns the sorted array of node pointers ([`CSetBlock::mapArray`]).

### [`CSetBlock::SetDataFreeCallback`]

Sets what is told of each node as it is freed; NULL for nothing.  It is handed the node, not the element's bytes.

### [`CSetBlock::SetDataIOCallback`]

Sets what writes and reads each element's bytes in Write and Read.  It is handed the node, not the element's bytes.

### [`CSetBlock::StartIteration`]

Starts a walk at the first element of the sorted array, or of the first holding array with one if the sorted array
is empty.

- `psIterator`: the walk, filled in here.
- `ppvData`: set to the element's bytes; NULL if not wanted.
- `piDataSize`: set to the element's size; NULL if not wanted.
- Returns: false if the set is empty.

### [`CSetBlock::Iterate`]

Moves the walk on to the next element: the next in its array, or the first of the next array that has one.  The
holding arrays come after the sorted array, so the order is the keys' only when nothing is held.

- `psIterator`: the walk.
- `ppvData`: set to the element's bytes; NULL if not wanted.
- `piDataSize`: set to the element's size; NULL if not wanted.
- Returns: false past the last element.

### [`CSetBlock::GetIterated`]

Gives the bytes and size of the element a walk has come to, for StartIteration and Iterate.

- `ppsNode`: the element's node in its array; NULL when the walk has ended.
- `ppvData`: set to the element's bytes; NULL if not wanted.
- `piDataSize`: set to the element's size; NULL if not wanted.
- Returns: false when ppsNode is NULL, with nothing set.

### [`CSetBlock::Write`]

Writes the set: its header (WriteSetBlockHeader), then its elements (WriteSetBlockElements).

- Returns: false if a write failed.

### [`CSetBlock::Read(CFileReader*, CLifeInit<CMallocator>*)`]

Reads a set Write wrote, comparing its elements' bytes ([`CompareSNodeData`]), with the set itself reading them and no
free callback.  The set must not be initialised: Read initialises it.  Only its test calls it.

- `pcMallocLife`: given the life of the mallocator read, which the caller ends after the set.  Without it a file with a
  local mallocator is refused ([`ReadMallocator`]).
- Returns: false if the file couldn't be read.

### [`CSetBlock::Read(CFileReader*, DataCompare, CLifeInit<CMallocator>*)`]

Reads a set Write wrote, comparing its elements with fCompare, with the set itself reading them and no free
callback.  The set must not be initialised: Read initialises it.

- `pcMallocLife`: given the life of the mallocator read, which the caller ends after the set.  Without it a file with a
  local mallocator is refused ([`ReadMallocator`]).
- Returns: false if the file couldn't be read.

### [`CSetBlock::Read(CFileReader*, DataCompare, CDataIO*, CDataFree*, CLifeInit<CMallocator>*)`]
### [`CSetBlock::Read(CFileReader*, DataCompare, CDataIO*, CDataFree*, size, CLifeInit<CMallocator>*)`]

Reads a set Write wrote: its header (ReadSetBlockHeader), then its elements (ReadSetBlockElements).  The set must not
be initialised: Read initialises it.  Whether Put overwrites isn't in the file, so Read sets it to true.

- `pcFileReader`: the file.
- `fCompare`: compares two elements' bytes, or NULL to compare the bytes themselves; it must be the order the set was
  written in, since the elements aren't sorted again.
- `pcDataIO`: reads each element.
- `pcDataFree`: told of each node as it is freed; NULL for nothing.
- `uiDataSize`: the bytes each element must have, as ReadSizes takes it.  A set of a type gives its type's size.  The
  shorter forms take any.
- `pcMallocLife`: given the life of the mallocator read, which the caller ends after the set.  Without it a file with a
  local mallocator is refused ([`ReadMallocator`]).
- Returns: false if the file couldn't be read, or a size was refused.  The set holds nothing then and needn't be
  killed.

### [`CSetBlock::WriteSetBlockHeader`]

Merges the holding arrays into the sorted array, then writes the mallocator ([`WriteMallocator`]), the sorted array's
header (holding array size, pointer size, number of holding arrays, and the array's own overwrite flag, which isn't the
set's) and its inner array's header.

- Returns: false if a write failed, or, with an error logged, if there is no memory to merge them.

### [`CSetBlock::ReadSetBlockHeader`]

Reads what WriteSetBlockHeader wrote, initialising the set: the mallocator ([`ReadMallocator`]), the sorted array with
its compare ([`CompareSNode`], or [`CompareSNodeData`] without fCompare), and the number of elements that follow, with
no room made for them, then the callbacks and fCompare.

- `pcFileReader`: the file.
- `fCompare`: compares two elements' bytes, or NULL to compare the bytes themselves.
- `pcDataIO`: reads each element.
- `pcDataFree`: told of each node as it is freed; NULL for nothing.
- `puiNumElements`: gets how many elements the file says it has.  A damaged file can say any number.
- `pcMallocLife`: given the life of the mallocator read, which the caller ends after the set.  Without it a file with a
  local mallocator is refused ([`ReadMallocator`]).
- Returns: false if the mallocator isn't known or a read failed.  The set holds nothing then.

### [`CSetBlock::WriteSetBlockElements`]

Writes each element of the sorted array in order: its size (WriteSizes), then its bytes through the writer
([`CSetBlock::mpcDataIO`]).  It writes only the sorted array, so it is called after the holding arrays are merged, as
Write does.

- Returns: false if a write failed.

### [`CSetBlock::ReadSetBlockElements`]

Reads uiNumElements elements, as WriteSetBlockElements wrote them, adding each to the end of the sorted array: its
size and a new node (ReadSizes), then its bytes through the reader.  The array grows as they are read, so a file that
says it has more than it has costs no more memory than those it has.  It doesn't sort: the elements are taken to be in
order, as written.  If it fails part way it kills the set, so the set holds nothing and needn't be killed.  The node
it failed on is freed without telling the free callback, as its element isn't there.

- Returns: false if a read or allocation failed.

### [`CSetBlock::ByteSize`]

Returns how many bytes the set has allocated: the sorted array and its holding arrays and every element's node.  It
walks the whole set.

### [`CSetBlock::Dump`]

Prints how many elements each holding array and the sorted array hold ([`CArrayBlockSorted::Dump`]).

### [`CSetBlock::Pack`]

Merges the holding arrays into the sorted array, so that a walk is in key order.

### [`CSetBlock::WriteSizes`]

Writes the size of the element at iIndex of the sorted array.

- Returns: its node, or NULL if the write failed or iIndex is past the end.

### [`CSetBlock::ReadSizes`]

Reads an element's size and allocates a node for it.  It doesn't put the node in the set.

- `uiDataSize`: the bytes it must have, or [`MAP_ANY_SIZE`] for the file's, as [`CMapBlock::ReadSizes`] has them.
- Returns: the node, or NULL if the read or allocation failed, the size isn't what it must be, or it is so large that
  the node's would wrap round.

### [`CSetBlock::GetData`]

Returns a node's element: the bytes just after its header.

### [`CSetBlock::Sort`]

Sorts the sorted array and each holding array again, then merges the holding arrays into the sorted array.

- Returns: how many elements were merged from the holding arrays.

### [`CSetBlock::IsSorted`]

Whether the sorted array and each holding array are each in order.

### [`CSetBlock::AllocateNode`]

Allocates a node for an element of iDataSize bytes from the mallocator, setting its size and compare function.  The
bytes are left for the caller.

- Returns: the node, or NULL if it couldn't be allocated.

### [`CSetBlock::FreeNode`]

Tells the free callback of psNode, if there is one, then frees it.

### [`CSetBlock::GetInSorted`]

Gets the element at iIndex of the sorted array.

- Returns: false if iIndex is past the end; else ppvData is set to its bytes.

### [`CSetBlock::PutInSorted`]

Allocates a node of uiDataSize bytes and puts it at iIndex of the sorted array; the caller writes the bytes through
ppvData.  An iIndex just past the last place adds one; at any other the node goes over the pointer there, whose node
isn't freed.  The order isn't checked.

- Returns: false if iIndex is further past the end, or there isn't the memory.

### [`CSetBlock::InsertHoldingIntoSorted`]

Merges the holding arrays into the sorted array.

### [`CSetBlock::WriteData`]

Writes the element of the node pvData: its bytes, as many as its size.  It is the set's own writer.

- `pvData`: the node, not the element's bytes.
- Returns: false if the write failed.

### [`CSetBlock::ReadData`]

Reads the element of the node pvData: its bytes, as many as its size.  It is the set's own reader.

- `pvData`: the node, its size already set.
- Returns: false if the read failed.
