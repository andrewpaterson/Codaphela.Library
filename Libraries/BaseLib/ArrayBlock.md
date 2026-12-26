## [`SArrayNaturalSize`]

The size policy of the arrays counted in size.  A size policy is what an array counted in [`size`] (a natural array)
and one counted in [`lsize`] (a large array) differ in.  It is given to [`CArrayBlockBase`] as its SIZE, and the
templates over the block take it from there, so each array is written once for both.

Its Count typedef is the type of every count and index of the array: [`size`] here.  Its other members are constants
and functions that only forward, all static, which the compilers fold and inline.

Where [`size`] is 16 bits (the W65C816) a natural array holds at most [`MAX_SIZE`] bytes, and its memory functions
are the ordinary ones, which count in [`size`] there.

### [`SArrayNaturalSize::Max`]

The largest count: [`MAX_SIZE`].  [`CArrayBlockBase`] checks byte sizes against it.  [`CArrayBlockBase::ReadHeader`]
also takes it as a marker: given as the file's element size it accepts any size, and given as the size in memory it
takes the file's.

### [`SArrayNaturalSize::NotFound`]

The index the array's searches return when they find nothing: [`ARRAY_ELEMENT_NOT_FOUND`], which is [`MAX_SIZE`].

### [`SArrayNaturalSize::CheckSize`]

Whether a natural array must check that its bytes fit in a count: true where SIZE_16 is defined (a 16 bit
[`size`]), false elsewhere.  Where it is true, Add, AddNum, InsertAt and InsertBatch check it before they grow, and an
array that would need more than [`MAX_SIZE`] bytes is reported ([`CArrayBlockBase::Overflowed`]).
[`CArrayBlockBase::SetArraySize`] refuses such an array whatever CheckSize is.  It is a constant, so the checks cost
nothing where it is false.

### [`SArrayNaturalSize::Copy`]

Copies uiBytes bytes from pvSource to pvDest with `#!text memcpy`; the two must not overlap.

- Returns: pvDest.

### [`SArrayNaturalSize::Move`]

Copies uiBytes bytes from pvSource to pvDest with `#!text memmove`, which allows them to overlap.

- Returns: pvDest.

### [`SArrayNaturalSize::Set`]

Fills uiBytes bytes at pvDest with the byte iValue, with `#!text memset`.

- Returns: pvDest.

### [`SArrayNaturalSize::Compare`]

Compares uiBytes bytes at pv1 with those at pv2, with `#!text memcmp`.

- Returns: 0 if they are the same; less than 0 if the first byte that differs is lower at pv1, more than 0 if it is
  higher.

### [`SArrayNaturalSize::Swap`]

Swaps the uiBytes bytes at pv1 with those at pv2 ([`MemSwp`]).

## [`SArrayLargeSize`]

The size policy of the arrays counted in lsize, which can pass 64KB.  It is given to [`CArrayBlockBase`] as its SIZE
to make [`CArrayLargeBlock`], and so the large arrays over it.  Its Count typedef is [`lsize`], which is 32 bits
where [`size`] is 16 (the W65C816); on the hosts the two are the same type and the two policies behave alike.

Its memory functions are the ones suffixed 32 ([`Memory32.h`]), which count in [`lsize`] and so can pass 64KB.

### [`SArrayLargeSize::Max`]

The largest count: [`MAX_LSIZE`].

### [`SArrayLargeSize::NotFound`]

The index the array's searches return when they find nothing: [`ARRAY_LARGE_ELEMENT_NOT_FOUND`], which is
[`MAX_LSIZE`].

### [`SArrayLargeSize::CheckSize`]

False: only [`CArrayBlockBase::SetArraySize`] checks that a large array's bytes fit in a count, and a refusal isn't
reported.

### [`SArrayLargeSize::Copy`]

Copies uiBytes bytes from pvSource to pvDest with [`memcpy32`]; the two must not overlap.

- Returns: pvDest.

### [`SArrayLargeSize::Move`]

Copies uiBytes bytes from pvSource to pvDest with [`memmove32`], which allows them to overlap.

- Returns: pvDest.

### [`SArrayLargeSize::Set`]

Fills uiBytes bytes at pvDest with the byte iValue, with [`memset32`].

- Returns: pvDest.

### [`SArrayLargeSize::Compare`]

Compares uiBytes bytes at pv1 with those at pv2, with [`memcmp32`].

- Returns: 0 if they are the same; less than 0 if the first byte that differs is lower at pv1, more than 0 if it is
  higher.

### [`SArrayLargeSize::Swap`]

Swaps the uiBytes bytes at pv1 with those at pv2 ([`MemSwp32`]).

## [`SArrayHeaderBase`]

An array's element size, element count and chunk size, as a file keeps them.  It is two things.
[`CArrayBlockBase`] derives from it, so these three fields are the array's own; and
[`CArrayBlockBase::WriteHeader`] fills one in and writes it at the start of an array in a file, which
[`CArrayBlockBase::ReadHeader`] reads back.  SIZE is the array's size policy ([`SArrayNaturalSize`] or
[`SArrayLargeSize`]), and its Count the type of the three fields.

A natural array's header is known as [`SArrayTemplateHeader`] and a large array's as
[`SArrayLargeTemplateHeader`].  [`ArrayBlock.cpp`] compiles both forms; no other file compiles their functions.

### [`SArrayHeaderBase::miElementSize`]

How many bytes an element has.  [`CArrayBlockBase::Init`] sets it, and nothing changes it until the array is
initialised or read again.

### [`SArrayHeaderBase::miUsedElements`]

How many elements the array holds: what [`CArrayBlockBase::NumElements`] returns.  The array's memory may have
room for more ([`CArrayBlockBase::miNumElements`]).

### [`SArrayHeaderBase::miChunkSize`]

How many elements the array grows and shrinks by: the memory it has is always a whole number of chunks.
[`CArrayBlockBase::Init`] sets it (1 unless it is given), and [`CArrayBlockBase::SetArraySize`] raises it as the
array gets larger ([`CalculateChunkSize`]) and never lowers it.

### [`SArrayHeaderBase::Write`]

Writes the element size, the element count and the chunk size, in that order, each with
[`CFileWriter::WriteSize`]: four bytes each, so twelve in all, the same in every build.

- Returns: false if a write failed, or a value doesn't fit in the four bytes.

### [`SArrayHeaderBase::Read`]

Reads the element size, the element count and the chunk size, as Write wrote them.

- Returns: false if a read failed, or a value doesn't fit in the field's type (a natural array's header reading a
  count past [`MAX_SIZE`] where [`size`] is 16 bits).

## [`CArrayBlockBase`]

An array of elements of one size, kept in order in one block of memory.  It is the untyped array under most of
BaseLib's collections: it knows its elements only as a size in bytes, copies and compares them as bytes, and hands
them out as `#!text void*`.  [`CArrayBlock`] (counted in [`size`]) and [`CArrayLargeBlock`] (counted in [`lsize`])
are this class, written once for either size policy; a Count here is the policy's.  [`CArrayTemplateBase`] derives
from one of them and adds the element's type, and [`CArrayBlockSorted`], [`CSafeArrayBlock`] and InputLib's chord
criteria hold one as it is.  [`ArrayBlock.cpp`] compiles the two forms; no other file compiles their functions.

Using one:

- Init gives it an element size, and optionally an allocator ([`gcSystemAllocator`] if none is given) and a first
  chunk size.  It allocates nothing until the first element is added.
- Elements are added at the end (Add, Push, AddNum), inserted (InsertAt, InsertNumAt, the InsertArray and
  InsertBlock members) and removed (RemoveAt, RemoveRange, Pop, RemoveAll).  An insert or a remove in the middle
  moves every element after it.
- An element is reached by its index (Get), counted from 0.  A pointer to an element lasts only until the array
  next grows or shrinks, since either may move the block; code that keeps an element across a change keeps its
  index.  [`CListBlock`] is for elements that must stay where they are, and [`CListVariable`] for elements of
  different sizes.
- Kill frees the block.  Nothing here constructs or destroys an element: a new element's bytes are whatever the
  memory held, unless the member says it copies or fills them.

The array keeps two counts: how many elements it holds (miUsedElements, what NumElements returns) and how many its
block has room for (miNumElements, what AllocatedElements returns).  The room is always a whole number of chunks.
Every change of size goes through SetArraySize, which works the chunk out from the element count
([`CalculateChunkSize`]: 1 element at first, 32 at 64, a third of the elements past 182,250), never making it
smaller, and reallocates the block when the room changes.  Removing elements one at a time gives a chunk back
each time a whole chunk is free (PrivateRemoveAt), and an array emptied by RemoveAll, RemoveRange or a resize to 0
frees its block.

When the array can't grow, because the allocator has no memory or, where [`size`] is 16 bits, a natural array would
need more than [`MAX_SIZE`] bytes, nothing changes: the elements, the counts and the block are as they were, and the
member that asked returns NULL, the policy's NotFound or false.  Several members don't pass that on: SetUsedElements,
Resize and RemoveNum return the old count whatever happened, and Push with an element returns nothing, nor does the
Init that copies elements in, which leaves the array empty.

Searching by value (Find, Contains, AddIfUnique, RemoveArray, Equals) compares elements byte for byte, padding
included.  The sorts and the sorted members take a [`DataCompare`], which is given pointers to two elements.

An array can be written to a file and read back (Write, Read): the name of its allocator, then a twelve-byte header
([`SArrayHeaderBase`]), then the elements' bytes as they are in memory.  Read fails for a header whose elements are of
no size, or whose bytes don't fit in a count.  The count isn't checked against the file's length, but the array grows
as the elements are read (ReadElements), so a damaged file doesn't make it ask for a very large block.  Read takes the
file's element size unless it is given the one the array needs, which a typed array's Read gives it
([`CArrayTemplateBase::Read`]); a plain [`CArrayBlock`] used as one type should give it too, or a file with smaller
elements leaves it reading past the end of its block.  The maps and sets, which write pointers, give the header an
element size of [`ARRAY_FILE_POINTER_SIZE`] so their files are the same in 32 and 64 bit builds, and check it when
they read.

Get, Set and Swap check no index: SafeGet and SafeSet do.

### [`CArrayBlockBase::miNumElements`]

How many elements the block has room for: at least miUsedElements, and 0 with no block.  AllocatedElements returns it.
SetArraySize sets it to a whole number of chunks, Finalise to exactly the elements held, and Fake to its iChunkSize
argument.

### [`CArrayBlockBase::mpvArray`]

The block the elements are in, one after another from element 0, or NULL while the array has room for none.  It
comes from the array's allocator, except after Fake, when it is the caller's memory.

### [`CArrayBlockBase::_Init`]

Sets the array to hold nothing: no block, the counts, the element size and the chunk size all 0.  It doesn't set
the allocator, so the array can't be added to until it is initialised with Init.  [`CArrayBlockSorted::_Init`],
[`CArrayChars::_Init`] and [`CCharsBase::_Init`] call it to make an object safe to look at before its Init, and
ReadAllocatorAndHeader so that a read that fails leaves an empty array.

### [`CArrayBlockBase::Init`]

Initialises the array empty, with no block, for elements of iElementSize bytes.  It frees nothing the array had: a
second Init without a Kill leaks the block.

- Init(iElementSize) takes its memory from [`gcSystemAllocator`].
- Init(pcMalloc, iElementSize) takes it from pcMalloc, with a first chunk of 1 element.
- Init(pcMalloc, iElementSize, iChunkSize) also sets the chunk the array first grows by.
- Init(pcMalloc, iElementSize, pvData, uiNumData) then makes the array uiNumData elements long and copies that many
  elements' bytes in from pvData.  If the memory can't be had the array is left empty, which nothing reports: compare
  NumElements afterwards.

### [`CArrayBlockBase::ReInit`]

Kills the array and initialises it again, empty, with the allocator, element size and chunk size it had.  The
chunk size kept is the one the array had grown to, not the one first given to Init.

### [`CArrayBlockBase::Finalise`]

Reallocates the array to exactly the elements it holds, giving back the room beyond them; an array with none is freed.
It is for an array that will have no more added: the next Add makes room for a chunk again.  If the block can't be
reallocated it is left as it is.  [`CArrayChars::Finalise`], [`CCharsBase::Minimize`] and
[`CSafeArrayBlock::Finalise`] call it.

### [`CArrayBlockBase::Fake`]

Makes the array a view of iNum elements of iElementSize bytes at pvData, which it doesn't copy and doesn't own.  Its
allocator becomes [`gcNullAllocator`], which frees nothing and allocates nothing, so Kill leaves pvData alone and a
member that needs more room fails.  [`CArrayTemplateBase::Fake`] is its only caller.

- `iChunkSize`: becomes the count of elements the array has room for (miNumElements), not the chunk size, which is
  set to 1.  Left at 1, a view of one element or more has no room to spare, so an Add tries to grow and fails; a view
  of no elements has room for one, which an Add puts at pvData.

### [`CArrayBlockBase::TakeFrom`]

Initialises the array with pcSource's allocator, element size, chunk size, block and counts, without copying an
element.  pcSource is left an empty array that can still be used and must still be killed.  Like Init, it frees
nothing this array had.

### [`CArrayBlockBase::Kill`]

Frees the block, sets the counts to 0 and forgets the allocator.  The element size and the chunk size stay as they
were, which ReInit relies on.  It destroys no element.

### [`CArrayBlockBase::SetAllocateSize`]

Sets the chunk size to iSize and nothing else; it allocates nothing, whatever its name says.  ReInit calls it to put
the chunk size back, and StandardLib's [`CArrayCommonUnknown::ReadArrayHeader`] to set the one its file has.

### [`CArrayBlockBase::FakeSetUsedElements`]

Sets the count of elements held to iUsedElements without touching the block or the room it has.  It is for cutting
an array short without giving memory back: [`CIndexTreeRecursor::Pop`] shortens its key and its parents this way so
the next push doesn't reallocate.  Nothing checks iUsedElements against the room; a count past it makes later
members read and write past the block.

### [`CArrayBlockBase::NumElements`]

How many elements the array holds.

### [`CArrayBlockBase::IsEmpty`]

Whether the array holds no elements.

### [`CArrayBlockBase::IsNotEmpty`]

Whether the array holds at least one element.

### [`CArrayBlockBase::AllocatedElements`]

How many elements the block has room for (miNumElements).

### [`CArrayBlockBase::ElementSize`]

How many bytes an element has.

### [`CArrayBlockBase::Add`]

Adds an element at the end, growing the block if it is full.  Add() leaves the new element's bytes as the memory
was; Add(pvData) copies an element's bytes in from pvData.

- Returns: the new element, or NULL if the array couldn't grow.

### [`CArrayBlockBase::AddGetIndex`]

Adds an element at the end, as Add() does, and sets *piIndex to its index, or to the policy's NotFound if the array
couldn't grow.

- Returns: the new element, or NULL.

### [`CArrayBlockBase::AddExistingGetIndex`]

Adds an element at the end and copies its bytes in from pvData.  [`CSafeArrayBlock::AddGetIndex`] is its only caller.

- Returns: the new element's index; the size policy's `NotFound`, and nothing added, if the array couldn't grow.

### [`CArrayBlockBase::AddIfUnique`]

Looks for an element with the same bytes as pvData's (Find) and, if there is none, adds a copy of pvData at the end.

- Returns: the index of the element found; the policy's NotFound if pvData was added, not the new element's index.

### [`CArrayBlockBase::AddIfUniqueKey`]

Looks for an element whose key has the same bytes as pvData's (FindWithKey) and, if there is none, adds a copy of
pvData at the end.

- `pvData`: a whole element; its key is read from it at iKeyOffset.
- `iKeyOffset`: where the key starts in an element, in bytes.
- `iKeySize`: how many bytes the key has.
- Returns: the index of the element found, or of the one added; the policy's NotFound if the array couldn't grow.

### [`CArrayBlockBase::Copy`]

Makes this array hold a copy of pcOtherArray's elements, replacing its own.  The array must be initialised already,
with the same element size: the bytes copied are the other's element count times this array's element size.  If
the array can't grow, it returns without copying and without saying so.

### [`CArrayBlockBase::Get`]

Returns the address of element iIndex: the block's start plus iIndex element sizes.  It checks nothing, so an index
at or past the count gives an address past the elements.

### [`CArrayBlockBase::SafeGet`]

Returns the address of element iIndex, or NULL if the array holds no such element.

### [`CArrayBlockBase::GetData`]

Returns the block: the address of element 0, or NULL while the array has no memory.

### [`CArrayBlockBase::GetHeader`]

Copies the array's element size, element count and chunk size into psHeader.  Only TestBaseLib calls it.

### [`CArrayBlockBase::GetIndex`]

Works out which element is at the address pvData.

- Returns: its index; the policy's NotFound if pvData is outside the elements held or isn't where an element
  starts.

### [`CArrayBlockBase::Tail`]

Returns the last element, or NULL if the array is empty.

### [`CArrayBlockBase::InsertArrayAfterEnd`]

Adds copies of all of pcOtherArray's elements at the end, growing once.  The other array must have the same element
size.

- Returns: the first of the copies; NULL if the array couldn't grow.

### [`CArrayBlockBase::InsertArrayAt`]

Inserts copies of all of pcOtherArray's elements before element iIndex, moving the elements from there on up
(InsertNumAt).  The other array must have the same element size.

- Returns: the first of the copies; NULL if the array couldn't grow or iIndex is past the element count.  With an
  empty pcOtherArray it checks nothing and returns the address of element iIndex.

### [`CArrayBlockBase::InsertArrayBeforeStart`]

Inserts copies of all of pcOtherArray's elements before element 0, moving every element up.

- Returns: the first of the copies, which is the block's start; NULL if the array couldn't grow.

### [`CArrayBlockBase::InsertAt`]

Makes room for one element at iIndex by moving the elements from there on up by one, growing the block if it is
full.  InsertAt(iIndex) leaves the new element's bytes as they were (those of the element that was there);
InsertAt(pvData, iIndex) copies an element's bytes in from pvData.

iIndex is at most the element count, which adds at the end.

- Returns: the new element; NULL if iIndex is past the count or the array couldn't grow.

### [`CArrayBlockBase::InsertBlockAfterEnd`]

Adds copies of iLength elements from pvElements at the end, growing once.

- Returns: the first of the copies; NULL if the array couldn't grow.

### [`CArrayBlockBase::InsertBlockAt`]

Inserts copies of iLength elements from pvElements before the element at iIndex, moving the elements from there on up
(InsertNumAt).  [`CArrayTemplateBase::InsertBlockAt`] is its only caller.

- Returns: the first of the copies; NULL if the array couldn't grow or iIndex is past the element count.  With an
  iLength of 0 it checks nothing and returns the address of element iIndex.

### [`CArrayBlockBase::InsertBlockBeforeStart`]

Inserts copies of iLength elements from pvElements before element 0, moving every element up.

- Returns: the first of the copies, which is the block's start; NULL if the array couldn't grow.

### [`CArrayBlockBase::InsertIntoSorted`]

Inserts a copy of pvData where it belongs in an array already sorted by fCompare, found by a binary search
(FindInSorted).  If an element that compares equal is there already, it is overwritten when bOverwriteExisting is
true; otherwise the copy is inserted before it, so the array holds both.

- Returns: the index the copy went to; the policy's NotFound if the array couldn't grow.

### [`CArrayBlockBase::InsertNumAt`]

Makes room for iNumElements elements at iIndex by growing the array by that many and moving the elements from
iIndex on up.  The new elements' bytes are left as they were.

- Returns: the first new element; NULL if iNumElements is 0, iIndex is past the element count, or the array couldn't
  grow.

### [`CArrayBlockBase::InsertBatch`]

Opens gaps of iNumInBatch new elements at regular steps, in one pass.  The first gap starts at iFirstIndex; each gap is
followed by iStrideToNextBatch of the elements that were there, then the next gap, iNumBatches gaps in all.  The array
grows by iNumInBatch times iNumBatches, and the elements after the last gap move up by all of that.  The gaps' bytes
are left as they were.  So inserting 3 gaps of 2 at index 1 with a stride of 1 into the elements 0 to 9 leaves 0, a
gap, 1, a gap, 2, a gap, then 3 to 9.  It does nothing if either count is 0 or the array can't grow.  Only TestBaseLib
calls it.

### [`CArrayBlockBase::Pop`]

Removes the last element.  Pop(pvDest) first copies its bytes to pvDest, and fills pvDest with zeros if the array is
empty; Pop() only removes it (RemoveTail).

- Returns: false if the array was empty.

### [`CArrayBlockBase::Push`]

Adds an element at the end, as Add does.  Push(pvData) copies an element's bytes in from pvData and returns nothing,
so it can't say that the array couldn't grow; Push() returns the new element, its bytes as the memory was, or NULL.

### [`CArrayBlockBase::PushCopy`]

Adds an element at the end and copies the element that was last into it.

- Returns: the new element; NULL if the array was empty or couldn't grow.

### [`CArrayBlockBase::PopFirst`]

Removes element 0, moving every other element down by one.  PopFirst(pvData) first copies its bytes to pvData, and
fills pvData with zeros if the array is empty; PopFirst() only removes it (RemoveFirst).  Taking the front of a
long array this way costs a move of the whole array each time: [`CQueueTemplate`] is the queue.

- Returns: false if the array was empty.

### [`CArrayBlockBase::AddNum`]

Adds iNumElements elements at the end, their bytes as the memory was.  If the block has room it only raises the count;
otherwise it grows once.

- Returns: the index of the first new element (the count before); the policy's NotFound, the array left as it was, if
  it couldn't grow or the count would be more than the policy's Max.

### [`CArrayBlockBase::RemoveNum`]

Cuts iNumElements elements off the end (SetUsedElements).  It doesn't check that the array holds that many: a
larger number wraps round to a huge count, which the array then fails to grow to.

- Returns: the element count before.

### [`CArrayBlockBase::GrowToAtLeastNumElements`]

Makes the array at least iNumElements long.  If it holds fewer, it grows to exactly that many, and with bClear fills
the new elements' bytes with uiClear; without, they are as the memory was.  It never shortens the array.  It is for an
array indexed by a number that may be past its end, as [`CDataMemory::GetOrAddFreeList`] does.

- Returns: element iNumElements less one, the last one asked for; NULL if iNumElements is 0 or the array couldn't
  grow.

### [`CArrayBlockBase::Resize`]

Sets how many elements the array holds to iNumElements, growing or shrinking the block (SetUsedElements).  Elements
gained have the bytes the memory had; a resize to 0 frees the block.  A grow that fails changes nothing and isn't
reported: compare NumElements afterwards.

- Returns: the element count before.

### [`CArrayBlockBase::Sort`]

Sorts the elements into fCompare's order with TimSort.

### [`CArrayBlockBase::BubbleSort`]

Sorts the elements into fCompare's order with the bubble sort in [`BubbleSort.h`].

### [`CArrayBlockBase::QuickSort`]

Sorts the elements into fCompare's order with the quick sort in [`QuickSort.h`].  The form with pvContext passes it
to every call of fCompare, for a compare that needs more than the two elements.

### [`CArrayBlockBase::TimSort`]

Sorts the elements into fCompare's order with the merge sort in [`TimSort.h`].  The form with pvContext passes it to
every call of fCompare.  With no memory to merge in, or a compare that contradicts itself, it logs an error and leaves
the elements part sorted.

### [`CArrayBlockBase::IsSorted`]

Whether the elements are in fCompare's order: no element compares greater than the one after it.  An array of
fewer than two elements is sorted.

### [`CArrayBlockBase::Reverse`]

Reverses the order of the elements, swapping them in pairs from the two ends.

### [`CArrayBlockBase::Shuffle`]

Puts the elements in a random order: it swaps each element in turn with one picked at random from itself to the
end.

- `pcRandom`: the source of the random numbers.  With NULL it makes one of its own, seeded from the clock
  ([`CRandom::Init`]), so the order differs from run to run; a test that must repeat passes a seeded one.

### [`CArrayBlockBase::Contains`]

Whether an element has the same bytes as pvData's (Find).

### [`CArrayBlockBase::Equals`]

Whether pcOtherArray holds the same number of elements and their bytes are all the same.  It doesn't compare the
two element sizes: it compares this array's count times its element size in bytes.

### [`CArrayBlockBase::Find`]

Looks from element 0 for the first element with the same bytes as pvData's.

- Returns: its index, or the policy's NotFound.

### [`CArrayBlockBase::FindInSorted`]

Looks for an element that compares equal to pvData in an array sorted by fCompare, by a binary search.  With
several equal elements it finds whichever the search reaches first, not the first of them.

- `piIndex`: set to the index of the element found, or to the index pvData would be inserted at to keep the order.
- Returns: whether an equal element was found.

### [`CArrayBlockBase::FindWithIntKey`]

Looks from element 0 for the first element with the int iKey in it: FindWithIntKey(iKey) reads the int at the start
of each element, FindWithIntKey(iKey, iKeyOffset) the int iKeyOffset bytes into it.  Only TestBaseLib calls
either.

- Returns: its index, or the policy's NotFound.

### [`CArrayBlockBase::FindWithSizeKey`]

Looks from element 0 for the first element with the [`size`] iKey iKeyOffset bytes into it.  It is FindWithIntKey
for a key that is a size, which isn't an int's width everywhere.  StandardLib's [`CChannels`] and SupportLib's image
combiner find a channel by its number with it.

- Returns: its index, or the policy's NotFound.

### [`CArrayBlockBase::FindWithKey`]

Looks from element 0 for the first element whose iKeySize bytes at iKeyOffset are the same as pvData's bytes at
that offset.

- `pvData`: a whole element to compare with, not a pointer to the key alone.
- Returns: its index, or the policy's NotFound.

### [`CArrayBlockBase::RemoveAt`]

Removes elements by index.

RemoveAt(iIndex, bPreserveOrder) removes one.  With bPreserveOrder it moves every element after it down by one;
without, it copies the last element into its place, which is one copy but changes the order.  An index at or past
the count does nothing.  When the removal leaves a whole chunk free, the block gives it back.

RemoveAt(paiIndex, iNumElements, bPreserveOrder) removes the iNumElements elements whose indices are in paiIndex,
which must be sorted smallest first with none twice.  With bPreserveOrder it moves the runs of elements between
them down in one pass.  Without it, it removes them one at a time from the highest index down, the last element
filling each gap.  Only TestBaseLib calls this form.

### [`CArrayBlockBase::RemoveRange`]

Removes the elements from iStartIndex up to but not including iEndIndexExclusive.  With bPreserveOrder, or when at
least as many are removed as follow them, it moves the following elements down; otherwise it fills the gap with the
last elements of the array, which is fewer bytes moved.  An iEndIndexExclusive past the count removes the elements
there are.  A range that is empty, backwards or starts at or past the count does nothing.

### [`CArrayBlockBase::RemoveTail`]

Removes the last element.

- Returns: false if the array was empty.

### [`CArrayBlockBase::RemoveFirst`]

Removes element 0, moving every other element down by one.

- Returns: false if the array was empty.

### [`CArrayBlockBase::RemoveBatch`]

Removes runs of iNumInBatch elements at regular steps, in one pass: the reverse of InsertBatch.  The first run
starts at iFirstIndex; each run is followed by iStrideToNextBatch elements that are kept, then the next run,
iNumBatches runs in all.  The kept elements move down to close the gaps, and the array shrinks by what was removed.
A last run that reaches past the end of the array removes only the elements there are.  So removing 5 runs of 1 at
index 1 with a stride of 1 from the elements 0 to 9 leaves 0, 2, 4, 6 and 8.  Only TestBaseLib calls it.

### [`CArrayBlockBase::RemoveAll`]

Removes every element and frees the block.  The array stays initialised and can be added to again.

### [`CArrayBlockBase::Remove`]

Removes the element at the address pvData, as RemoveAt removes one by index.  pvData must point at an element in
the array (GetIndex); it isn't a value to look for.

- Returns: false if pvData isn't the address of an element held.

### [`CArrayBlockBase::RemoveArray`]

Removes, for each element of pcOtherArray, the first element here with the same bytes (Find, then RemoveAt).  It
searches the whole array for each one.

- Returns: how many elements it removed.

### [`CArrayBlockBase::RemoveArrayFromSorted`]

Removes, for each element of pcOtherArray, an element here that compares equal to it, found by a binary search
(FindInSorted).  This array must be sorted by fCompare; the order is kept.

- Returns: how many elements it removed.

### [`CArrayBlockBase::Set`]

Copies an element's bytes from pvData over element iIndex.  It doesn't check iIndex.

### [`CArrayBlockBase::SafeSet`]

Copies an element's bytes from pvData over element iIndex, first growing the array to reach it if it is past the
end.  The elements between the old end and iIndex are filled with zeros.

- Returns: false if the array had to grow and couldn't.

### [`CArrayBlockBase::Swap`]

Swaps the bytes of elements iIndex1 and iIndex2.  It checks neither index.

### [`CArrayBlockBase::Zero`]

Fills every element held with zero bytes.

### [`CArrayBlockBase::One`]

Fills every element held with 0xff bytes, so every bit is 1; the elements don't become the number 1.
[`CChannels::White`] calls it.

### [`CArrayBlockBase::ByteSize`]

How many bytes the elements held take: the element count times the element size.  The block may be larger.

### [`CArrayBlockBase::ChunkSize`]

How many elements the array grows and shrinks by at present (miChunkSize).

### [`CArrayBlockBase::SetUsedElements`]

Sets how many elements the array holds to iNumElements, growing or shrinking the block as SetArraySize does.  It
ignores SetArraySize's result, so a grow that failed leaves the count as it was without saying so.

- Returns: the element count before.

### [`CArrayBlockBase::SetChunkSize`]

Changes the chunk size to iChunkSize, but only if it divides the present chunk size or is a multiple of it; why
only those the code doesn't say.  It reallocates nothing: the next change of size uses it, and raises it again if
the array's length calls for a larger one.

- Returns: whether the chunk size was changed; false if iChunkSize is 0 or the array has no chunk size, never having
  been initialised.

### [`CArrayBlockBase::Write`]

Writes the array to a file: its allocator's name, its header, then the bytes of the elements held, as they are in
memory.  So an element's padding and pointers are written as they stand, and the file is only as portable as the
element's layout.

- Returns: false if a write failed.

### [`CArrayBlockBase::Read`]

Reads an array that Write wrote: finds the allocator named, reads the header and then the elements (ReadElements).  It
initialises the array itself and must not follow an Init, whose allocator and element size it would replace.
Read(pcFileReader) takes the file's element size, whatever type the array is used as (see the class).  When it fails,
the array holds nothing and needn't be killed.

- `uiElementSize`: the element size the file must have; the policy's Max accepts any.
- `pcMallocLife`: given the life of the mallocator read, which the caller ends after the array.  Without it a file with
  a local mallocator is refused ([`ReadMallocator`]).
- Returns: false if the allocator isn't known, the file's element size is 0 or isn't uiElementSize, a read failed or
  the elements couldn't be allocated.

### [`CArrayBlockBase::WriteInts`]

Writes an array whose elements hold nothing but `int`s, `int`s themselves or a struct of them, so that the file is the
same on every target: as Write does, but each `int` is four bytes, and so is its share of the header's element size.
Where an `int` is four bytes it calls Write.  It doesn't check what the elements hold: any other element is written as
though its bytes were `int`s.

- Returns: false if a write failed.

### [`CArrayBlockBase::ReadInts`]

Reads an array that WriteInts wrote on any target.  As with Read, it initialises the array itself and must not follow
an Init, and when it fails the array holds nothing and needn't be killed.  Where an `int` is two bytes it reads the
elements one at a time, so a damaged count takes no memory for elements that aren't there.

- `uiElementSize`: the size in memory of an element, which must be a whole number of `int`s.
- `pcMallocLife`: given the life of the mallocator read, which the caller ends after the array.  Without it a file with
  a local mallocator is refused ([`ReadMallocator`]).
- Returns: false if the allocator isn't known, the file's element size isn't as many `int`s of four bytes, a read
  failed, an `int` in the file is too big for the target's, or the elements couldn't be allocated.

### [`CArrayBlockBase::WriteAllocatorAndHeader`]

Writes the array's allocator's name ([`WriteMallocator`]) and then its header (WriteHeader): everything Write
writes but the elements.  WriteAllocatorAndHeader(pcFileWriter, uiFileElementSize) writes uiFileElementSize in place
of the element size, for an array whose elements are written one by one at a size of their own.

- Returns: false if a write failed.

### [`CArrayBlockBase::WriteHeader`]

Writes the array's element size, element count and chunk size as an [`SArrayHeaderBase`].
WriteHeader(pcFileWriter, uiFileElementSize) writes uiFileElementSize in place of the element size:
[`CMapBlock`] and [`CSetBlock`], whose elements are pointers, write [`ARRAY_FILE_POINTER_SIZE`] so the file is the
same in 32 and 64 bit builds.

- Returns: false if a write failed.

### [`CArrayBlockBase::ReadAllocatorAndHeader`]

Reads an allocator's name and finds the allocator ([`ReadMallocator`]), then reads the header with it (ReadHeader),
which leaves the array initialised and empty.  ReadAllocatorAndHeader(pcFileReader, puiNumElements) takes the file's
element size.

- `uiFileElementSize`: the element size the file must have, as ReadHeader takes it.
- `uiElementSize`: the element size in memory, as ReadHeader takes it.
- `puiNumElements`: is set to how many elements the file says follow.
- `pcMallocLife`: given the life of the mallocator read, which the caller ends after the array.  Without it a file with
  a local mallocator is refused ([`ReadMallocator`]).
- Returns: false if the allocator isn't known or the header couldn't be read.  The array holds nothing then and
  needn't be killed.

### [`CArrayBlockBase::ReadHeader`]

Reads a header and initialises the array, with the allocator pcMalloc and an element size, but with no elements.  It
hands back the header's count, for the caller to read that many, and takes no memory for them, since the count of a
damaged file can be any number.  The header's chunk size isn't used.

ReadHeader(pcFileReader, pcMalloc, puiNumElements) takes the element size from the file.  The five-argument form
checks it: the file's element size must be uiFileElementSize, and the array's elements are uiElementSize bytes in
memory.

- `uiFileElementSize`: the element size the file must have; the policy's Max accepts any.
- `uiElementSize`: the element size in memory; the policy's Max takes the file's.
- `puiNumElements`: is set to how many elements the file says follow.
- Returns: false if the header couldn't be read, its element size isn't the one asked for, or the size in memory is 0.

### [`CArrayBlockBase::ReadElements`]

Reads uiNumElements elements' bytes from the file and adds them at the end.  The count may be a damaged file's, so the
array grows as they are read: first by [`ARRAY_READ_BYTES`] and then by no more than it already holds.  Read calls it,
and so does code that has read the count itself, such as [`CCharsBase::ReadChars`].

- Returns: false if they couldn't all be read or the array couldn't grow, when it holds the elements it held before.

### [`CArrayBlockBase::BinarySearch`]

Searches the elements from iLeft to iRight, both included, of an array sorted by fCompare for one that compares
equal to pvData.  FindInSorted calls it over the whole array.

- `piIndex`: set to the index of the element found, or to the index pvData would be inserted at to keep the order.
- Returns: whether an equal element was found.

### [`CArrayBlockBase::CopyArrayInto`]

Copies all of pcOtherArray's elements over this array's elements from iIndex on.  The caller has made the room; it
grows nothing.  It takes the other array's element count and this array's element size, without checking that the
two arrays' element sizes are the same.

- Returns: element iIndex.

### [`CArrayBlockBase::CopyBlockInto`]

Copies iLength elements from pvElements over this array's elements from iIndex on.  The caller has made the room.

- Returns: element iIndex.

### [`CArrayBlockBase::PrivateRemoveAt`]

Removes element iIndex, as RemoveAt with one index says, and sets the new count.  If that leaves the count exactly
one chunk below the block's room, it shrinks the block by a chunk (SetArraySize).  An index at or past the count
does nothing.

- `iDataSize`: the element size in bytes.  RemoveAt, its only caller, passes the array's own.

### [`CArrayBlockBase::PrivateRemoveRange`]

Removes a range of elements, as RemoveRange says, and sets the new count through SetUsedElements, which shrinks the
block.

- `iDataSize`: the element size in bytes.  RemoveRange, its only caller, passes the array's own.

### [`CArrayBlockBase::RemoveAtNoDeallocate`]

Closes the gap element iIndex leaves, by moving the following elements down or, without bPreserveOrder, copying
the last element into it.  It changes neither the count nor the block: PrivateRemoveAt sets the count from what it
returns.

- Returns: the element count less one.

### [`CArrayBlockBase::SetArraySize`]

Gives the array room for iNumElements elements and makes that its element count.  Every member that grows or
shrinks the array comes here.

With 0 it frees the block.  Otherwise it works out the chunk size for that many elements ([`CalculateChunkSize`],
never less than the present one) and the room as the elements rounded up to whole chunks, and reallocates the block
if the room changes.  The elements kept keep their bytes; the block may move.

If it must grow and can't, it changes nothing: the block, the counts and the chunk size are as they were.  That
is when the allocator returns NULL, or when the room in bytes would pass the policy's Max, which it reports through
Overflowed where the policy's CheckSize is true.  If it is shrinking and the allocator returns NULL, it keeps
the larger block and only lowers the count.

- Returns: false if the array had to grow and couldn't.

### [`CArrayBlockBase::Overflowed`]

Reports that a natural array would need more than [`MAX_SIZE`] bytes: in a debug build it sets [`gcUserError`] to a
message that says to make it a large array, and in a release build it does nothing.  It changes nothing in the array.
SetArraySize, Add, AddNum, InsertAt and InsertBatch call it, only where [`size`] is 16 bits.

## [`SArrayTemplateHeader`]

The header of an array counted in size.  It is [`SArrayHeaderBase`] with the natural size policy, and adds
nothing: its three fields are [`size`].  It is a struct, not a typedef, so it can be declared ahead.  TestBaseLib
reads an array's counts into one ([`CArrayBlockBase::GetHeader`]).

## [`SArrayLargeTemplateHeader`]

The header of an array counted in lsize.  It is [`SArrayHeaderBase`] with the large size policy, and adds nothing:
its three fields are [`lsize`].  Nothing names it; a large array reads and writes its header as an
[`SArrayHeaderBase`].

## [`CArrayBlock`]

An untyped array counted in size: at most 64KB where size is 16 bits.  It is [`CArrayBlockBase`] with
[`SArrayNaturalSize`], and adds nothing.  It is a class, not a typedef, so it can be declared ahead.
[`CArrayTemplate`] derives from it, which is how a typed array can be passed as a CArrayBlock pointer.  Where
[`size`] is 16 bits (the W65C816) an array that would need more than [`MAX_SIZE`] bytes fails to grow, and a debug
build says to make it a [`CArrayLargeBlock`].

## [`CArrayLargeBlock`]

An untyped array counted in lsize, to pass 64KB where size is 16 bits.  It is [`CArrayBlockBase`] with
[`SArrayLargeSize`], and adds nothing: its counts are [`lsize`] and its copies use the 32 bit memory functions
([`Memory32.h`]).  [`CArrayLargeTemplate`] derives from it.  Where [`lsize`] and [`size`] are the same width it
behaves as a [`CArrayBlock`] does.
