## [`SArraySortedIterator`]

Where a walk of a CArrayBlockSorted is: which of its arrays, and where in it.  [`CArrayBlockSorted::StartIteration`]
sets it and [`CArrayBlockSorted::Iterate`] moves it on.  [`SMapIterator`] and [`SSetBlockIterator`] are this, for
[`CMapBlock`]'s and [`CSetBlock`]'s walks.

### [`SArraySortedIterator::iArrayBlock`]

Which array the walk is in: 0 is the sorted array if it has elements, and the holding arrays follow in order; if the
sorted array is empty, 0 is the first holding array ([`CArrayBlockSorted::GetArrayBlock`]).

### [`SArraySortedIterator::iIndex`]

The index of the walk's element in that array.

## [`CArrayBlockSorted`]

A sorted array whose adds go to small sorted holding arrays, merged in later.  Its elements are all one size, given
to Init, and kept in the order a compare function gives ([`DataCompare`]).  It holds them in one big sorted array
and a few small holding arrays, each sorted by itself.  Inserting into the big array moves everything after the
insert; the holding arrays keep that cost to one merge for many adds.

An add goes into the first holding array that isn't full, at its place in that array.  When the last holding array
becomes full, InsertHoldingIntoSorted sorts the holding arrays' elements together and merges them into the big
array in one pass, moving each run of the big array once; then the holding arrays are emptied.  With no holding
arrays (Init given 0 of them, or 0 elements in each) an add goes straight into the big array.

A look-up (Get, Contains, Remove) is a binary search of the big array, then of each holding array.  Only the
holding array an element goes into is searched when it is added, so an element equal to one in the big array or in
another holding array is added again: the array then holds both, and Get finds the big array's.  Its callers stop
that themselves: [`CMapBlock::Put`] and [`CSetBlock::Put`] look for the key first, and [`CTrackingAllocator`] adds
only addresses it has just allocated.

A walk (StartIteration, Iterate) goes through the big array and then each holding array in turn, so it is in order
only once the holding arrays are empty.  Code that needs the order merges first, as [`CMapBlock::Pack`] does.

The users are [`CMapBlock`] and [`CSetBlock`], whose elements are pointers to their nodes (256 elements in each of 4
holding arrays), and [`CTrackingAllocator`], which keeps the addresses it has allocated.  Elements are copied in by
their bytes; nothing is constructed or destroyed.

### [`CArrayBlockSorted::maSortedArray`]

The big array, sorted by mfCompare.

### [`CArrayBlockSorted::maaHoldingArrays`]

The holding arrays, each sorted by mfCompare by itself and holding at most miHoldingBufferSize elements.  Their
count is set by Init or ReadHeader and doesn't change.

### [`CArrayBlockSorted::mfCompare`]

The compare function the elements are sorted by.  It is called with the element looked for first and an element of
the arrays second, so a key can be looked up by itself if the function reads only the key.

### [`CArrayBlockSorted::mpuiInsertionIndices`]

The index in the big array each merged element goes to, made by CalculateInsertionIndices.  It is allocated at the
first merge into a big array that isn't empty, big enough for every holding array full, kept until Kill, and NULL
before.

### [`CArrayBlockSorted::miElementSize`]

How many bytes an element has.

### [`CArrayBlockSorted::miHoldingBufferSize`]

The most elements a holding array holds.

### [`CArrayBlockSorted::mbOverwrite`]

Whether an add of an element equal to one in the array it goes into copies over that one; if not, the add is
refused.  Init clears it, SetOverwrite sets it, and Write and Read keep it.

### [`CArrayBlockSorted::_Init`]

Sets the fields empty, with no compare function, so that the array can be killed without having been initialised.
[`CMapBlock::_Init`] and [`CSetBlock::_Init`] call it.

### [`CArrayBlockSorted::Init`]

Initialises the array empty, with iHoldingBuffers empty holding arrays of up to iHoldingBufferSize elements each.
Given neither, it makes 4 of 256 elements; given no allocator, it allocates from [`gcSystemAllocator`].  Overwrite
is off.

- `pcMalloc`: the allocator for the arrays and the insertion indices.
- `iElementSize`: an element's size in bytes.
- `iHoldingBufferSize`: the most elements a holding array holds; 0 makes no holding arrays.
- `iHoldingBuffers`: how many holding arrays; 0 adds straight into the big array.
- `fCompare`: the order, as mfCompare says.
- Returns: from the form given pcMalloc, false if the holding arrays couldn't be allocated, and then there are none;
  the other forms return nothing.

### [`CArrayBlockSorted::Kill`]

Frees the insertion indices, every holding array, the list of them and the big array.

### [`CArrayBlockSorted::Add`]

Adds a copy of pv's bytes at its place in the first holding array that isn't full, or in the big array if there are
no holding arrays.  If that fills the last holding array, it merges the holding arrays into the big array
(InsertHoldingIntoSorted).  Equal elements elsewhere aren't looked for (see the class).

- Returns: false if the array the element goes into already holds an equal one and overwrite is off, or can't grow.  If
  there is no memory to merge the holding arrays they stay full, and each Add after tries again first: it returns false
  while there is none.

### [`CArrayBlockSorted::Get`]

Finds an element equal to pv: in the big array first, then in each holding array.

- Returns: the element in its array, valid until the array next changes; NULL if there is none.

### [`CArrayBlockSorted::Contains`]

Whether an element equal to pv is in the array (Get).

### [`CArrayBlockSorted::Remove`]

Removes an element equal to pv: from the big array if one is there, else from the first holding array that has one.
Only one is removed if there are several.

- Returns: false if there was none.

### [`CArrayBlockSorted::StartIteration`]

Starts a walk of the elements at the first: the big array's, then each holding array's.

- Returns: the first element, or NULL if there are none.

### [`CArrayBlockSorted::Iterate`]

Moves the walk on to the next element, past arrays that are empty.  The walk is in order only if the holding arrays
were empty (see the class).  An add or a remove during a walk can make it miss or repeat elements: a merge moves
them, and emptying or filling the big array changes which array psIter's iArrayBlock names.

- Returns: the next element, or NULL at the end.

### [`CArrayBlockSorted::GetIterated`]

Returns the element the walk is at, or NULL if it has gone past the end of its array.

### [`CArrayBlockSorted::ByteSize`]

How many bytes the array uses: the elements held in every array, the list of holding arrays, and the insertion
indices if they have been made.  It counts the elements held, not the memory allocated for them.
[`CMapBlock::ByteSize`] and [`CSetBlock::ByteSize`] add it to their own.

### [`CArrayBlockSorted::WriteHeader`]

Writes the array's settings: the holding array size, the element size, how many holding arrays there are, and
overwrite.  It writes no elements.  [`CMapBlock`] and [`CSetBlock`] write it, then the big array's own header, and
then their nodes themselves.

- `uiFileElementSize`: written in place of the element size; the map and the set write
  [`ARRAY_FILE_POINTER_SIZE`] for their pointers, so the file is the same on 32 and 64 bit builds.
- Returns: false if a write failed.

### [`CArrayBlockSorted::Write`]

Writes the allocator, the settings (WriteHeader) and the elements.  It merges the holding arrays into the big array
first, so it writes only the big array, and the array is left merged.

- Returns: false if a write failed, or, with an error logged, if there is no memory to merge them.

### [`CArrayBlockSorted::ReadHeader`]

Initialises the array from settings WriteHeader wrote, with empty holding arrays and overwrite as written.  The big
array is left empty: the caller reads that ([`CArrayBlockBase::ReadHeader`] or Read).

It refuses settings that can't be right: elements of no size, more than 1,024 holding arrays ([`MAX_HOLDING_ARRAYS`]),
holding arrays of no elements, or so many elements in them that the insertion indices' size would wrap round.

- `pcMalloc`: the allocator to use.
- `pcFileReader`: the file.
- `fCompare`: the order; it isn't written.
- `uiFileElementSize`: the element size the file must have, or [`MAX_SIZE`] to take the file's.
- `uiElementSize`: the element size in memory, when the file's is given.
- Returns: false if a read failed, the settings were refused, the file's element size isn't uiFileElementSize, or the
  holding arrays couldn't be allocated.  The array holds nothing then.

### [`CArrayBlockSorted::ReadSortedHeader`]

Reads the big array's own settings, as [`CArrayBlockBase::WriteHeader`] wrote them, and hands back how many elements
follow.  The array itself stays as it was, with no room made.  [`CMapBlock`] and [`CSetBlock`] call it after
ReadHeader and add each node as they read it, so that a damaged count takes no memory.

- `uiFileElementSize`: the element size the file must have.
- `puiNumElements`: gets the number of elements.
- Returns: false if the read failed or the file's element size is another.

### [`CArrayBlockSorted::Read`]

Reads an array Write wrote, in place of an Init: the allocator, the settings and the elements, which go in the big
array.  The big array's elements must be the size the settings say.  The big array's own header names the mallocator
again: it is read past, a second local one ended at once, and the big array has the first.

- `pcMallocLife`: given the life of the mallocator read, which the caller ends after the array.  Without it a file with
  a local mallocator is refused ([`ReadMallocator`]).
- Returns: false if the array couldn't be read or the allocator isn't known.  It holds nothing then and needn't be
  killed.

### [`CArrayBlockSorted::SetOverwrite`]

Sets whether an add of an element equal to one already in its array copies over it (mbOverwrite).

### [`CArrayBlockSorted::NumElements`]

How many elements the array holds, in the big array and the holding arrays together.

### [`CArrayBlockSorted::GetSortedSize`]

How many elements the big array holds.

### [`CArrayBlockSorted::GetHoldingSize`]

How many elements the holding arrays hold together.

### [`CArrayBlockSorted::GetInSorted`]

Returns the big array's element at iIndex, or NULL past its end.  Elements still in the holding arrays aren't
counted: a caller wanting them all merges first (InsertHoldingIntoSorted).

### [`CArrayBlockSorted::GetInHolding`]

Returns holding array iArray's element at iIndex, or NULL if either is past its end.  Only tests use it.

### [`CArrayBlockSorted::InsertHoldingIntoSorted`]

Merges every holding array's elements into the big array and empties the holding arrays.  The holding arrays'
elements are sorted together (with only one holding array, copied).  If the big array is empty they are copied
into it; otherwise each one's place in it is found by a binary search, and then the big array is grown and its
elements moved up from the end, each moved once.
[`CMapBlock`] and [`CSetBlock`] call it before writing and through Pack; Add calls it when the last holding array
fills.

- Returns: how many elements were merged; 0, with every element where it was, if there isn't the memory.

### [`CArrayBlockSorted::GetSortedArray`]

Returns the big array.  [`CMapBlock`] and [`CSetBlock`] write its header through it, and add each node they read from
a file straight to its end: the file has them in order.

### [`CArrayBlockSorted::Print`]

Appends to psz a line for each holding array and one for the big array, each saying how many elements it holds.

### [`CArrayBlockSorted::Dump`]

Prints what Print makes to the debug output ([`CChars::DumpKill`]).

### [`CArrayBlockSorted::Sort`]

Sorts the big array and each holding array again, then merges the holding arrays in (InsertHoldingIntoSorted).
[`CMapBlock::Sort`] and [`CSetBlock::Sort`] call it.

- Returns: how many elements were merged.

### [`CArrayBlockSorted::IsSorted`]

Whether the big array and each holding array are each sorted by the compare function.  It doesn't check the
holding arrays against the big array.

### [`CArrayBlockSorted::GetCompare`]

Returns the compare function the elements are sorted by.

### [`CArrayBlockSorted::AddIntoHoldingArrays`]

Adds pv to the first holding array that isn't full (InsertIntoArrayBlock).

- `pbUpdateSortedArray`: set to whether the add filled the last holding array, so the caller merges; false
  if the element wasn't added.
- Returns: false if the element wasn't added.

### [`CArrayBlockSorted::ClearHoldingArrays`]

Empties every holding array and frees its memory.

### [`CArrayBlockSorted::MergeHoldingArrays`]

Puts every holding array's elements in paMergedArray, sorted: a copy of the one holding array, or SortMerge.

- Returns: false if paMergedArray couldn't grow.

### [`CArrayBlockSorted::SortMerge`]

Appends every holding array's elements to paMergedArray, then quick sorts it.

- Returns: false if paMergedArray couldn't grow.

### [`CArrayBlockSorted::InsertHoldingIntoSorted(size*, size, CArrayBlock*)`]

Moves the big array's elements up and copies paSourceArray's in among them, working from the end.  The big array
must already have room for both at its end.

- `paiInsertionIndices`: each source element's index in the big array before the merge.
- `uiLength`: how many elements the big array had before it grew.
- `paSourceArray`: the merged holding arrays' elements, sorted.

### [`CArrayBlockSorted::InsertMergedIntoSorted`]

Puts paMergedHoldingArrays' elements, already in order, in the big array, for InsertHoldingIntoSorted: copies them if
the big array is empty, and otherwise finds their places (CalculateInsertionIndices), grows the big array and moves its
elements up between them.

- Returns: false, with the big array as it was, if there isn't the memory.

### [`CArrayBlockSorted::CalculateInsertionIndices`]

Finds, by a binary search of the big array, the index each element of paMergedHoldingArrays goes to, and writes it
in mpuiInsertionIndices, which it allocates the first time.

- Returns: mpuiInsertionIndices; NULL if it couldn't be allocated.

### [`CArrayBlockSorted::FindInHoldingArrays`]

Returns the first element equal to pv found in a holding array, searching each in turn, or NULL.

### [`CArrayBlockSorted::FindInSortedArray`]

Returns an element equal to pv in the big array, or NULL.

### [`CArrayBlockSorted::RemoveFromHoldingArrays`]

Removes the first element equal to pv found in a holding array.

- Returns: false if none was found.

### [`CArrayBlockSorted::RemoveFromSortedArray`]

Removes an element equal to pv from the big array.

- Returns: false if none was found.

### [`CArrayBlockSorted::GetArrayBlock`]

Returns the array a walk's iArrayBlock names, as [`SArraySortedIterator::iArrayBlock`] says, or NULL past the
last.

### [`CArrayBlockSorted::IterateFromCurrent`]

Returns the element at psIter, or if its array has no more the first element of the next array that isn't empty,
moving psIter there.  Holding arrays can be empty with ones after them that aren't: removing empties them.

- Returns: the element, or NULL at the end.

### [`CArrayBlockSorted::InsertIntoArrayBlock`]

Inserts a copy of pv at its place in paBlock; if paBlock already holds an equal element, copies over it if
overwrite is on.

- Returns: false if an equal element was there and overwrite is off.
