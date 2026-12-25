## [`CListBlock`]

Elements of one size that stay where they are, found by index.  Index 0 is the first.  Every element has the size
given to Init; [`CListVariable`] is the list for elements whose sizes differ.

The elements are kept in a [`CFreeList`] ([`CListBlock::mcFreeList`]), which allocates them in chunks and never moves
one, and an array ([`CListBlock::mapIndices`]) holds a pointer to each, in the list's order.  Finding an element by
index is one array read more than an array of the elements would be.  Inserting, removing, swapping or reversing
moves the pointers, never the elements: a pointer to an element stays good until it is removed.  Removing gives the
element's place back to the free list, which frees a chunk once it is empty, keeping one to reuse.

It is untyped: the caller gives the element size, and gets and gives element addresses.  [`CListTemplate`] is it typed,
and the only way it is used outside its tests: [`CIndexedFiles`] keeps its [`CIndexedFile`]s in a [`CListIndexedFile`].
The Collection Choice page names the two for elements that must stay at their address.

What it doesn't do:

- It doesn't construct, clear or destruct elements; [`CListTemplate`] constructs some.
- It can't be written to a file.
- The free list keeps the element size in 16 bits, so an element is at most 65,535 bytes.  A larger size isn't refused:
  only its low 16 bits are used.

### [`CListBlock::mcFreeList`]

Where the elements are: a free list of elements of the list's size, allocated in chunks.

### [`CListBlock::mapIndices`]

A pointer to each element in the free list, in the list's order.  An element's index is its place here.

### [`CListBlock::Init`]

Initialises the list empty, for elements of iElementSize bytes.

- `iElementSize`: at most 65,535; it isn't checked.
- `uiAlignment`: what each element's address is a multiple of, once iOffset is taken off; 4 if not given.  It is kept
  in 8 bits, so it is 1 to 255; it isn't checked.
- `iOffset`: 0 if not given.

### [`CListBlock::Kill`]

Frees the elements and the array of pointers to them.  It doesn't destruct the elements.

### [`CListBlock::NumElements`]

How many elements the list has.

### [`CListBlock::IsEmpty`]

Whether the list has no elements.

### [`CListBlock::IsNotEmpty`]

Whether the list has an element.

### [`CListBlock::ElementSize`]

Returns the size of an element, as Init was given it.

### [`CListBlock::NumBlocks`]

How many chunks of the free list have elements in them.  The empty chunk it keeps to reuse isn't counted.  Only the
tests ask.

### [`CListBlock::NumElementsFromFreeList`]

How many elements the free list holds.  It is NumElements, counted by the free list; the tests compare the two.

### [`CListBlock::Add`]

Allocates an element at the end of the list.  The overload given pvData copies an element's size of bytes from it
into the new element.

- Returns: the new element, not cleared unless copied into; NULL, and nothing added, if there is no memory.

### [`CListBlock::AddGetIndex`]

Allocates an element at the end of the list and says its index.  If the array of pointers can't grow, it frees the
element again.

- `piIndex`: set to the new element's index.
- Returns: the new element, not cleared; NULL if it couldn't be added.

### [`CListBlock::Get`]

Returns the element at iIndex, 0 being the first, or NULL if iIndex is past the end.

### [`CListBlock::SafeGet`]

Returns the element at iIndex, or NULL past the end: Get, which checks the index too.

### [`CListBlock::GetIndex`]

Finds pvElement among the list's elements by its address, looking at each in turn.

- Returns: its index; ARRAY_ELEMENT_NOT_FOUND (MAX_SIZE) if it isn't one of them.

### [`CListBlock::Tail`]

Returns the last element, or NULL if the list is empty.

### [`CListBlock::InsertAt`]

Allocates an element and puts it at iIndex, the elements from there on moving up one index.

- Returns: the new element, not cleared; NULL, and nothing inserted, if iIndex is more than the number of elements or
  the element couldn't be allocated.

### [`CListBlock::InsertAt(void*, size)`]

Puts a copy of the element at pvData at iIndex, the elements from there on moving up one index.

- Returns: the new element; NULL, and nothing inserted, where the other overload returns NULL.

### [`CListBlock::Pop`]

Takes the last element off the list and frees it.  The overload given pvData first copies the element into it.

- Returns: false if the list was empty; pvData is left as it was then.

### [`CListBlock::Push`]

Allocates an element at the end of the list, as Add does.  The overload given pvElement copies an element's size of
bytes from it into the new element.

- Returns: the new element, not cleared unless copied into; NULL, and nothing added, if there is no memory.

### [`CListBlock::Reverse`]

Reverses the list's order.  The elements don't move.

### [`CListBlock::Contains`]

Whether pvData is the address of one of the list's elements: GetIndex, comparing addresses, not contents.

### [`CListBlock::RemoveAt`]

Takes the element at iIndex off the list and frees it; nothing if iIndex is past the end.

- `bPreserveOrder`: true to move the elements after it down one index; false to move the last into its place.

### [`CListBlock::RemoveRange`]

Takes the elements from iStartIndex up to iEndIndexExclusive off the list and frees them.  It doesn't check the
range: it must be within the list.

- `bPreserveOrder`: true to keep the order of the elements after the range; false to move the last ones into it.

### [`CListBlock::RemoveTail`]

Takes the last element off the list and frees it; nothing if the list is empty.

### [`CListBlock::Set`]

Copies an element's size of bytes from pvData into the element at iIndex.

- Returns: false if iIndex is past the end.

### [`CListBlock::SafeSet`]

Copies an element's size of bytes from pvData into the element at iIndex: Set, which checks the index too.

- Returns: false if iIndex is past the end.

### [`CListBlock::Swap`]

Exchanges the places of the elements at iIndex1 and iIndex2 in the list.  The elements don't move.

### [`CListBlock::Dereference`]

Returns the pointer ppv points at, or NULL if ppv is NULL: the element an array place holds.
