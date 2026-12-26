## [`CSafeArrayBlock`]

A CArrayBlock any thread may use: each call that changes it takes a mutex.  It holds a [`CArrayBlock`] and a
[`CMutex`], and each member locks the mutex, calls the array's member of the same name and unlocks it.  The
elements are untyped, all one size, given to Init.

It hands out copies, never pointers: Get, Tail and Pop copy an element out while the lock is held, since another
thread's add may move the array as soon as it is released.  The calls that only read a count (NumElements, IsEmpty,
ByteSize and the like) don't take the lock, so their answer may already be out of date when it is used.

The mutex isn't recursive, and no member calls another that locks while it holds it.  A run of calls isn't one step:
a NumElements then a Get can see another thread remove the element between them.

Nothing in the libraries uses it.  TestBaseLib tests it on one thread, and TestThreadLib's thread and thread pool
tests use it as a queue the threads share.

### [`CSafeArrayBlock::m`]

The mutex each changing call holds while it runs.

### [`CSafeArrayBlock::c`]

The array of elements.

### [`CSafeArrayBlock::Init`]

Initialises the mutex, then the array empty for elements of iElementSize bytes ([`CArrayBlockBase::Init`]).
Without pcMalloc the array allocates from [`gcSystemAllocator`].

- `pcMalloc`: the allocator the array's memory comes from.
- `iElementSize`: an element's size in bytes.
- `iChunkSize`: the chunk the array first grows by; 1 if not given.

### [`CSafeArrayBlock::ReInit`]

Empties the array and frees its memory, keeping its allocator and chunk size.  Nothing calls it.

### [`CSafeArrayBlock::Finalise`]

Trims the memory to the elements held ([`CArrayBlockBase::Finalise`]).  Nothing calls it.

### [`CSafeArrayBlock::Kill`]

Frees the array, then the mutex.  No other thread may be using the array.

### [`CSafeArrayBlock::NumElements`]

How many elements the array holds, read without the lock.

### [`CSafeArrayBlock::IsEmpty`]

Whether the array holds no elements, read without the lock.

### [`CSafeArrayBlock::IsNotEmpty`]

Whether the array holds an element, read without the lock.

### [`CSafeArrayBlock::AllocatedElements`]

How many elements the array has room for, read without the lock.

### [`CSafeArrayBlock::ElementSize`]

How many bytes an element has.

### [`CSafeArrayBlock::Add`]

Adds a copy of pvData's bytes at the end.  It doesn't say if the array couldn't grow.

### [`CSafeArrayBlock::AddGetIndex`]

Adds a copy of pvData's bytes at the end ([`CArrayBlockBase::AddExistingGetIndex`]).  Only a test calls it.

- Returns: the new element's index, or [`ARRAY_ELEMENT_NOT_FOUND`] if the array couldn't grow.

### [`CSafeArrayBlock::AddIfUnique`]

Adds a copy of pvData at the end unless an element has the same bytes.

- Returns: the index of the element already there, or [`ARRAY_ELEMENT_NOT_FOUND`] when it added one
  ([`CArrayBlockBase::AddIfUnique`]).

### [`CSafeArrayBlock::AddIfUniqueKey`]

Adds a copy of pvData at the end unless an element's key, iKeySize bytes at iKeyOffset, has the same bytes as
pvData's.

- Returns: the index of the element with that key, or of the one added; [`ARRAY_ELEMENT_NOT_FOUND`] if the array
  couldn't grow.

### [`CSafeArrayBlock::Copy`]

Makes the array a copy of another's elements.

- [`CSafeArrayBlock::Copy(CArrayBlock*)`]: copies pcTemplateArray under this array's lock only; nothing stops
  another thread changing pcTemplateArray meanwhile.
- [`CSafeArrayBlock::Copy(CSafeArrayBlock*)`]: copies pcTemplateArray's elements out under its lock (Copy into a
  [`CStackMemory`]), then into this array under this one's.  The element sizes must be the same.  If there is
  no memory for the elements this array is left as it was.
- [`CSafeArrayBlock::Copy(CStackMemory<>*)`]: initialises pcTemp with room for the elements and copies them there,
  under the lock.  The caller kills pcTemp.  Returns how many elements were copied, or
  [`ARRAY_ELEMENT_NOT_FOUND`] if there is no memory for them.

### [`CSafeArrayBlock::Get`]

Copies the element at iIndex into pvDest, under the lock.

- Returns: false, copying nothing, if iIndex is past the end.

### [`CSafeArrayBlock::Tail`]

Copies the last element into pvDest, under the lock.

- Returns: false, copying nothing, if the array is empty.

### [`CSafeArrayBlock::InsertAt`]

Inserts a copy of pvData at iIndex, moving the elements from there along ([`CArrayBlockBase::InsertAt`]).

### [`CSafeArrayBlock::InsertIntoSorted`]

Inserts a copy of pvData where fCompare puts it in an array sorted by fCompare
([`CArrayBlockBase::InsertIntoSorted`]): over an equal element if bOverwriteExisting, else before it.

- Returns: the index it went to; [`ARRAY_ELEMENT_NOT_FOUND`] if the array couldn't grow.

### [`CSafeArrayBlock::Pop`]

Removes the last element, first copying it into pvDest if given; an empty array sets pvDest's bytes to 0.

- Returns: false if the array was empty.

### [`CSafeArrayBlock::Push`]

Adds a copy of pvData's bytes at the end, as Add does.

### [`CSafeArrayBlock::PopFirst`]

Removes the first element, moving the rest down, first copying it into pvData if given; an empty array sets pvData's
bytes to 0.  With Push it makes the array a queue, first in first out.

- Returns: false if the array was empty.

### [`CSafeArrayBlock::Resize`]

Sets how many elements the array holds, growing or shrinking it.  New elements aren't cleared.

- Returns: how many it held before.

### [`CSafeArrayBlock::BubbleSort`]

Sorts the elements by fCompare with a bubble sort.

### [`CSafeArrayBlock::QuickSort`]

Sorts the elements by fCompare with a quick sort.

### [`CSafeArrayBlock::Reverse`]

Reverses the elements' order.

### [`CSafeArrayBlock::Contains`]

Whether an element has the same bytes as pvData.

### [`CSafeArrayBlock::Find`]

Finds the first element with the same bytes as pvData.

- Returns: its index, or [`ARRAY_ELEMENT_NOT_FOUND`].

### [`CSafeArrayBlock::FindInSorted`]

Searches an array sorted by fCompare for an element equal to pvData, by a binary search.

- `piIndex`: set to its index if found, else to where it would be inserted.
- Returns: whether it was found.

### [`CSafeArrayBlock::RemoveAt`]

Removes the element at iIndex; past the end it does nothing.

- `bPreserveOrder`: false moves the last element into the hole, which is quicker.

### [`CSafeArrayBlock::RemoveRange`]

Removes the elements from iStartIndex up to, but not including, iEndIndexExclusive.

- `bPreserveOrder`: false lets the last elements fill the gap, which is quicker.

### [`CSafeArrayBlock::RemoveTail`]

Removes the last element.

- Returns: false if the array was empty.

### [`CSafeArrayBlock::Set`]

Copies pvData's bytes over the element at iIndex, without checking iIndex.

### [`CSafeArrayBlock::Swap`]

Swaps the elements at iIndex1 and iIndex2, without checking either.

### [`CSafeArrayBlock::Zero`]

Sets every byte of the elements to 0.

### [`CSafeArrayBlock::ByteSize`]

How many bytes the elements take, read without the lock.

### [`CSafeArrayBlock::ChunkSize`]

The chunk the array grows by, read without the lock.

### [`CSafeArrayBlock::SetUsedElements`]

Sets how many elements the array holds, as Resize does.

- Returns: how many it held before.

### [`CSafeArrayBlock::SetChunkSize`]

Sets the chunk the array grows by, if the new size is a multiple or a factor of the old one.

- Returns: false, changing nothing, if it is neither.

### [`CSafeArrayBlock::Write`]

Writes the array's allocator, header and elements ([`CArrayBlockBase::Write`]), under the lock.

- Returns: false if a write failed.

### [`CSafeArrayBlock::Read`]

Reads an array Write wrote, in place of an Init: it initialises the mutex, then reads the array.

- `pcMallocLife`: given the life of the mallocator read, which the caller ends after the array.  Without it a file with
  a local mallocator is refused ([`ReadMallocator`]).
- Returns: false if a read failed.  The array holds nothing then, its mutex too, and mustn't be used or killed before
  an Init or another Read.

### [`CSafeArrayBlock::MemcpyDestAndUnlock`]

Copies an element's bytes from pvSource to pvDest, unless pvSource is NULL, then unlocks the mutex: the end of Get
and Tail, which lock it.

- Returns: false if pvSource was NULL.
