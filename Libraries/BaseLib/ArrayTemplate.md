## [`CArrayTemplateBase`]

An array of M in one block; BLOCK is CArrayBlock or CArrayLargeBlock.  [`CArrayTemplate`] (counted in [`size`], a
[`CArrayBlock`]) and [`CArrayLargeTemplate`] (counted in [`lsize`], a [`CArrayLargeBlock`]) are this class, written
once.  It derives from BLOCK, so everything an array does is [`CArrayBlockBase`]'s: the elements in one allocation,
copied by bytes, grown and shrunk by a chunk that gets larger with the array ([`CalculateChunkSize`]).

What this class adds is types.  Each member here passes sizeof(M) as the element size, or casts the block's
`#!text void*` to an M*, and otherwise does what the block's member of the same name does.  An index or a count is
a Count, BLOCK's: [`size`] for a CArrayTemplate and [`lsize`] for a CArrayLargeTemplate.  The block's members it
doesn't wrap (NumElements, RemoveAt, QuickSort and the rest) are inherited as they are, in bytes and
`#!text void*`.

The members that make an element without copying one in (Add with no argument, AddGetIndex, InsertAt with only an
index, InsertNumAt, Push with no argument) construct it in place with M's default constructor
([`CPostMalloc::PostMalloc`]), unless M is trivially constructible.  So a class with virtual functions gets its
table pointer.  Nothing else runs a constructor or a destructor: the members that take an M* copy its bytes, Kill
frees the block without destroying anything, and growing moves the elements by their bytes.  An M that owns memory
is killed element by element first ([`KillRecords`]), and an M that points into itself can't be kept here.

A pointer to an element lasts until the array next grows or shrinks: either may move the block.

Most of the libraries' arrays are one of these: [`CArrayTemplatePrimitive`], [`CArrayTemplatePtr`] and
[`CChars`]'s characters are made from them.  The large form is for arrays that can pass 64KB where [`size`] is 16
bits (the W65C816): ProceduralLib's isosurface arrays and SupportLib's meshes ([`CMeshConnectivity`]).

### [`CArrayTemplateBase::Init`]

Initialises the array empty, with no memory yet, for elements of sizeof(M) bytes.  Without pcMalloc the array
allocates from [`gcSystemAllocator`].  Given pvData, it then copies uiNumData elements from there in; if the memory
for them can't be had, the array is left empty.  Init frees nothing the array had: a second Init without a Kill leaks.

- `pcMalloc`: the allocator the array's block comes from.
- `iChunkSize`: the chunk the array first grows by; 1 if not given.  It only gets larger as the array does.

### [`CArrayTemplateBase::Fake`]

Makes the array a view of iNum elements at pvData, which it doesn't copy and doesn't own.  Its allocator becomes
[`gcNullAllocator`], so Kill frees nothing, and anything that would need more memory fails (an Add returns NULL).
[`CObjects::Adopt`] and [`CObjects::KillObjects`] use it to pass pointers they already hold to a function that takes
an array.

- `iChunkSize`: becomes the count of elements the array has room for ([`CArrayBlockBase::Fake`]), not a chunk size.
  Left at 1, a view of one element or more has no room to spare, so an Add tries to grow and fails; a view of no
  elements has room for one, which an Add puts at pvData.

### [`CArrayTemplateBase::TakeFrom`]

Initialises the array with pcSource's elements and allocator without copying them.  pcSource is left empty, still
usable, and must still be killed.  Like Init, it frees nothing this array had.  [`CChannelsAccessor::Init`] and
[`CVcxProject::ReadAgain`] use it.

### [`CArrayTemplateBase::Kill`]

Frees the array's block.  It destroys no element (see the class).

### [`CArrayTemplateBase::Add`]

Adds an element at the end, growing the array if it is full.  With pvData it copies pvData's bytes in; without, it
constructs the new element as the class says, leaving a trivially constructible M as the memory was.

- Returns: the new element; NULL if the array couldn't grow (then nothing has changed).

### [`CArrayTemplateBase::AddGetIndex`]

Adds an element at the end, constructed as Add with no argument does, and sets piIndex to its index.

- Returns: the new element; NULL if the array couldn't grow, and then piIndex is the block's not-found value.

### [`CArrayTemplateBase::AddIfUnique`]

Adds a copy of pvData at the end unless an element with the same bytes is already there (Find).

- Returns: the index of the element already there, or the not-found value ([`ARRAY_ELEMENT_NOT_FOUND`] for a
  CArrayTemplate) when it added one.  So it doesn't give the new element's index, unlike AddIfUniqueKey.

### [`CArrayTemplateBase::AddIfUniqueKey`]

Adds a copy of pvData at the end unless an element's key, iKeySize bytes at iKeyOffset in it, has the same bytes as
pvData's.

- Returns: the index of the element with that key, or of the one added; the not-found value if the array
  couldn't grow.

### [`CArrayTemplateBase::Copy`]

Makes the array a copy of pcOtherArray's elements, by their bytes.  Both must have been initialised.  If the array
can't grow to hold them it is left as it was.

### [`CArrayTemplateBase::Get`]

Returns the element at iIndex, without checking iIndex: past the end it points past the elements.  The array's
`#!text operator[]` returns the same element as a reference, unchecked too.

### [`CArrayTemplateBase::SafeGet`]

Returns the element at iIndex, or NULL if iIndex is past the end.

### [`CArrayTemplateBase::GetData`]

Returns the first element, from which the rest follow; NULL if the array has no memory.

### [`CArrayTemplateBase::GetIndex`]

Finds the index of the element pvData points to: it compares addresses, not values.

- Returns: the index; the not-found value if pvData isn't the start of one of the array's elements.

### [`CArrayTemplateBase::Tail`]

Returns the last element, or NULL if the array is empty.

### [`CArrayTemplateBase::InsertArrayAfterEnd`]

Adds a copy of every element of pcOtherArray at the end.

- Returns: the first element copied in; NULL if the array couldn't grow.

### [`CArrayTemplateBase::InsertArrayAt`]

Inserts a copy of every element of pcOtherArray at iIndex, moving the elements from there along.

- Returns: the first element copied in; NULL if the array couldn't grow or iIndex is past the count.  With nothing to
  insert it checks nothing and returns the address of element iIndex.

### [`CArrayTemplateBase::InsertArrayBeforeStart`]

Inserts a copy of every element of pcOtherArray before the first.

- Returns: the first element; NULL if the array couldn't grow.

### [`CArrayTemplateBase::InsertAt`]

Inserts an element at iIndex, moving the elements from there along by one.  With pvData it copies pvData's bytes in;
without, it constructs the element as Add with no argument does.  An iIndex equal to the count adds at the end.

- Returns: the new element; NULL if the array couldn't grow or iIndex is past the count.

### [`CArrayTemplateBase::InsertBlockAfterEnd`]

Adds a copy of iLength elements from paElements at the end.

- Returns: the first element copied in; NULL if the array couldn't grow.

### [`CArrayTemplateBase::InsertBlockAt`]

Inserts a copy of iLength elements from paElements at iIndex, moving the elements from there along.

- Returns: the first element copied in; NULL if the array couldn't grow or iIndex is past the count.  With nothing to
  insert it checks nothing and returns the address of element iIndex.

### [`CArrayTemplateBase::InsertBlockBeforeStart`]

Inserts a copy of iLength elements from paElements before the first.

- Returns: the first element; NULL if the array couldn't grow.

### [`CArrayTemplateBase::InsertIntoSorted`]

Inserts a copy of pvData where fCompare puts it in an array already sorted by fCompare, found by a binary search
(FindInSorted).  An element that compares equal is overwritten if bOverwriteExisting; if not, pvData is inserted
before it, so the array then holds both.

- Returns: the index pvData went to; the not-found value if the array couldn't grow.

### [`CArrayTemplateBase::InsertNumAt`]

Inserts iNumElements elements at iIndex, moving the elements from there along, and constructs them as Add with no
argument does.  A trivially constructible M's new elements aren't cleared: they hold the bytes that were moved out
of them, or what the memory held.

- Returns: the first new element; NULL if iNumElements is 0, the array couldn't grow, or iIndex is past the count.

### [`CArrayTemplateBase::RemoveArray`]

Removes, for each element of pcOtherArray, the first element with the same bytes, searching the whole array each
time.

- `bPreserveOrder`: false lets each removal move the last element into the hole, which is quicker.
- Returns: how many were removed.

### [`CArrayTemplateBase::RemoveArrayFromSorted`]

Removes, for each element of pcOtherArray, an element fCompare says is equal, found by a binary search in an array
sorted by fCompare.  The order is kept.

- Returns: how many were removed.

### [`CArrayTemplateBase::Pop`]

Removes the last element.  With pvData it first copies the element's bytes into pvData; if the array is empty it
sets pvData's bytes to 0 instead.

- Returns: false if the array was empty.

### [`CArrayTemplateBase::Push`]

Adds an element at the end: with pvData a copy of it, as Add(pvData); without, a constructed one, as Add.  Push
with pvData doesn't say whether it could.

- Returns: (no argument) the new element; NULL if the array couldn't grow.

### [`CArrayTemplateBase::PushCopy`]

Adds a copy of the last element at the end.

- Returns: the new element; NULL if the array was empty or couldn't grow.

### [`CArrayTemplateBase::Contains`]

Whether an element has the same bytes as pvData.  It compares with each element in turn.

### [`CArrayTemplateBase::Equals`]

Whether pcOtherArray has as many elements as this one, with the same bytes.

### [`CArrayTemplateBase::Find`]

Finds the first element with the same bytes as pvData, comparing with each in turn.  Padding in M is compared too.

- Returns: its index, or the not-found value.

### [`CArrayTemplateBase::FindInSorted`]

Searches an array sorted by fCompare for an element fCompare says equals pvData, by a binary search.

- `piIndex`: set to the element's index if found, otherwise to the index pvData would be inserted at to keep the
  order.
- Returns: whether it was found.

### [`CArrayTemplateBase::FindWithKey`]

Finds the first element whose key, iKeySize bytes at iKeyOffset in it, has the same bytes as pvData's key at that
offset.

- Returns: its index, or the not-found value.

### [`CArrayTemplateBase::Set`]

Copies pvData's bytes over the element at iIndex, without checking iIndex.

### [`CArrayTemplateBase::SafeSet`]

Copies pvData's bytes over the element at iIndex.  If iIndex is past the end, it first grows the array to hold it
and clears the elements added before it.

- Returns: false if the array couldn't grow.

### [`CArrayTemplateBase::Read`]

Reads an array that Write wrote, whose elements must be sizeof(M) bytes in the file ([`CArrayBlockBase::Read`]).  An
array of a struct that is another size in a 32 and a 64 bit build can so be read only by the kind of build that wrote
it.

- `pcMallocLife`: given the life of the mallocator read, which the caller ends after the array.  Without it a file with
  a local mallocator is refused ([`ReadMallocator`]).
- Returns: false if the array couldn't be read, and then it holds nothing.

### [`CArrayTemplateBase::ReadInts`]

Reads an array that WriteInts wrote on any target, whose elements are `int`s or structs of nothing else, sizeof(M)
bytes in memory ([`CArrayBlockBase::ReadInts`]).

- `pcMallocLife`: given the life of the mallocator read, which the caller ends after the array.  Without it a file with
  a local mallocator is refused ([`ReadMallocator`]).
- Returns: false if the array couldn't be read, and then it holds nothing.

### [`CArrayTemplateBase::ReadAllocatorAndHeader`]

Reads the allocator and the header of an array ([`CArrayBlockBase::ReadAllocatorAndHeader`]), which leaves the array
initialised and empty.  The caller then adds and reads the elements one by one.  They are sizeof(M) bytes in memory
whatever the file's size is.

- `puiNumElements`: is set to how many elements the file says follow.
- `pcMallocLife`: given the life of the mallocator read, which the caller ends after the array.  Without it a file with
  a local mallocator is refused ([`ReadMallocator`]).
- Returns: false if the header couldn't be read.

## [`CArrayTemplate`]

An array of M counted in size, a CArrayBlock whose elements are M.  It is [`CArrayTemplateBase`] with BLOCK a
[`CArrayBlock`], and adds nothing.  It is a class, not a typedef, so it can be declared ahead.  Where [`size`] is 16
bits (the W65C816) it holds at most 64KB; past that an add fails, and debug builds say to make it a
CArrayLargeTemplate.

## [`CArrayLargeTemplate`]

An array of M counted in lsize, to pass 64KB where size is 16 bits.  It is [`CArrayTemplateBase`] with BLOCK a
[`CArrayLargeBlock`], whose counts are [`lsize`] and whose copies use the 32 bit memory functions.  Elsewhere
[`lsize`] and [`size`] are the same width, and the two arrays behave alike.
