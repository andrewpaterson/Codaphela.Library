## [`SPointerAndSize`]

Where a CListVariable element is and how many bytes it has.  [`CListVariable`] keeps one an element, in order, in an
array ([`CArrayTypedPointerAndSize`]).

### [`SPointerAndSize::pvData`]

The element's bytes, in the list's [`CDataMemory`].

### [`SPointerAndSize::iSize`]

How many bytes the element has.

## [`CListVariable`]

Elements of different sizes in order, each allocated apart, found by index.  Each element is an allocation from a
[`CDataMemory`] ([`CListVariable::mcFreeLists`]), which keeps a free list for each size of small allocation and
allocates larger ones apart.  An array ([`CListVariable::mcArray`]) holds each element's address and size, in the
list's order; an index is a place in it.

It is an ordered list, not a general memory manager: elements are reached by index, through the array, and the data
memory only holds their bytes.

An element stays where it is while others are added, inserted and removed, since only the array's entries move.
Changing its size moves it: [`CListVariable::Set`] with another size, [`CListVariable::Resize`] and
[`CListVariable::Grow`] may each return a new address.  Elements are bytes: nothing constructs or destructs them.

Many classes keep a list of things of mixed sizes in one: KicadLib's schematic classes ([`CKicadSchemFile`] and the
rest) their parsed items, GerberLib's `CGerberCommands` its commands, [`CLogFile`] its pending writes, and the
eviction callbacks ([`CIndexTreeEvictedList`], [`CIndexedDataEvictedList`], [`CMemoryCacheEvictedData`]) what was
evicted, emptied with ReInit for each pass.

Bugs and traps:

- [`CListVariable::Get(size, void**)`] reads the entry before checking it: an index past the end crashes it.
- [`CListVariable::InsertIntoSorted`] overwrites an element it should insert before; nothing calls it.
- The compare function given to the sorted members is passed [`SPointerAndSize`]s, not the elements' bytes.

### [`CListVariable::mcArray`]

Each element's address and size, in the list's order.

### [`CListVariable::mcFreeLists`]

Where the elements' bytes are allocated.

### [`CListVariable::Init`]

Initialises the list empty, with a data memory of the default free list sizes.

### [`CListVariable::ReInit`]

Empties the list, freeing every element: kills the array and the data memory and initialises them again.

### [`CListVariable::Kill`]

Frees every element and the array.

### [`CListVariable::Add`]

Allocates an element of iElementSize bytes at the end of the list.  The overload given pvElement copies iElementSize
bytes from it into the new element.

- Returns: the new element, not cleared unless copied into; NULL, and nothing added, if iElementSize is 0 or
  there is no memory.

### [`CListVariable::Get`]

Returns the element at iIndex, or NULL if iIndex is past the end.

- `puiElementSize`: if not NULL, set to the element's size; 0 past the end.

### [`CListVariable::Get(size, void**)`]

Sets ppvData to the element at iIndex.  It reads the entry before checking that there is one, so an index past the
end crashes it rather than setting ppvData to NULL.

- Returns: true, when it returns at all.

### [`CListVariable::Set`]

Copies iElementSize bytes from pvData into the element at iIndex.  If the element has another size it frees it and
allocates one of the new size, at another address, before copying.  It does nothing if iIndex is past the end or
iElementSize is 0.

### [`CListVariable::Resize`]

Frees the element at iIndex and allocates it again at iElementSize bytes, its contents lost: the new bytes aren't
cleared.  iElementSize's default of 0 makes it do nothing.

- Returns: the new element; NULL if iIndex is past the end or iElementSize is 0.

### [`CListVariable::Grow`]

Makes the element at iIndex iElementSize bytes, keeping its contents up to the smaller size ([`CDataMemory::Grow`]):
in place when the data memory can, else at a new address.  [`CLogFile`] grows a pending write
with it.

- Returns: the element, moved or not; NULL if iIndex is past the end, iElementSize is 0, or the data memory failed.

### [`CListVariable::RemoveAt`]

Frees the element at iIndex and takes it off the list; nothing if iIndex is past the end.

- `bPreserveOrder`: true to move the elements after it down one index; false to move the last into its place.

### [`CListVariable::IndexOf`]

Finds pvElement among the list's elements by its address, looking at each in turn.

- Returns: its index; ARRAY_ELEMENT_NOT_FOUND (MAX_SIZE) if it isn't one of them.

### [`CListVariable::Remove`]

Frees the element at pvElement and takes it off the list, keeping the others' order.

- Returns: false if pvElement isn't one of the list's elements.

### [`CListVariable::NumElements`]

How many elements the list has.

### [`CListVariable::FindInSorted`]

Finds where pvElement is, or would go, in a list kept sorted by fCompare, by a binary search of the array
([`CArrayBlockBase::FindInSorted`]).  fCompare is passed two [`SPointerAndSize`]s, not the elements' bytes: the one
for pvElement has a size of 0.  Only InsertIntoSorted calls it.

- `piIndex`: set to its index, or where it would be inserted.
- Returns: whether an equal element was found.

### [`CListVariable::InsertAt`]

Allocates an element of iElementSize bytes and puts it at iIndex, the elements from there on moving up one index.

- Returns: the new element, not cleared; NULL, and nothing inserted, if iElementSize is 0, iIndex is more than the
  number of elements or there is no memory.

### [`CListVariable::InsertIntoSorted`]

Finds pvElement's place in a list kept sorted by fCompare and puts a copy of it there, but it inserts only when no
equal element is there and bOverwriteExisting is false.  Otherwise it overwrites the element at that place: an equal
one even when bOverwriteExisting is false, and, when none is equal and bOverwriteExisting is true, the greater element
there, which is lost.  At the end of the list it adds the copy.  Nothing calls it.

- `fCompare`: passed two [`SPointerAndSize`]s, as for FindInSorted.
- Returns: the index it put the copy at.

### [`CListVariable::GetSize`]

Returns the size of the element at iIndex, or 0 if iIndex is past the end.

### [`CListVariable::PrivateFree`]

Frees psType's element in the data memory, leaving psType as it is.

### [`CListVariable::PrivateMalloc`]

Allocates iElementSize bytes from the data memory.

- Returns: the bytes, not cleared.
