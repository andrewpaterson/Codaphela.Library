## [`CArrayTemplateEmbedded`]

Up to I elements held inside the object, and an array past that.  It is for a list that is usually short and that many
objects hold: while it has I or fewer elements they are in the object itself and nothing is allocated.

The object is two bytes, a count and flags, then a union: the I elements (mam) and a [`CArrayTemplate`] of M (mcArray)
take the same room.  Adding element I + 1 moves the elements into the array (BecomeArray); removing down to I moves
them back and frees the array (BecomeEmbedded).  So a pointer to an element lasts only until the next add or remove,
and while the elements are embedded, moving or copying the object moves or copies them with it.

It has no constructor that sets it up: Init must be called before anything else, and Kill frees the array if there is
one.  After Kill it is neither embedded nor an array until Init is called again.

Elements are copied as bytes (`#!text memcpy`).  A new element from Add or InsertAt is passed through
[`CPostMalloc::PostMalloc`], which runs M's default constructor on it when M has one that does something (a class with
virtual functions gets its table); otherwise its bytes are whatever was there.  The elements AddNum and Resize add
aren't constructed.  Nothing destructs or kills an element: the caller does that before removing it.  The class
derives from [`CPostMalloc`], protected, only to call PostMalloc.

I is an int8 and the embedded count a uint8, so I is at most 127.

Who uses it:

- [`CArrayTemplateEmbeddedPtr`] is one of pointers, and [`CArrayTemplateEmbeddedPrimitive`] one of numbers
  ([`CArrayEmbeddedInt`]).
- The index trees' iterators keep the key they have reached in one of bytes ([`SIndexTreeMemoryIterator`],
  [`SIndexTreeFileIterator`], [`CIndexTreeIterator`]) and read it through GetData.
- SupportLib's mesh skin keeps a vertex's weights in one of four, InputLib's chords their overlapping inputs, and
  StandardLib's removal of objects the pointers it is walking.

What isn't done, or is wrong:

- The copy constructor and assignment copy the object's bytes.  A copy of one that has become an array shares the
  array's memory with the original, and killing both frees it twice.  The move constructor does nothing at all.
- Get returns NULL for an index that is out of range, and Set and Swap write through what Get returns without checking
  it.

### [`CArrayTemplateEmbedded::muiUsedElements`]

How many elements there are while they are embedded.  While they are in the array it is [`ARRAY_EMBEDDED_SIZE_UNUSED`]
(255) and the count is the array's; Kill sets it to that too.

### [`CArrayTemplateEmbedded::muiFlags`]

Where the elements are: [`ARRAY_EMBEDDED_FLAG_EMBEDDED`] or [`ARRAY_EMBEDDED_FLAG_ARRAY`], never both.  Init sets the
first, BecomeArray and BecomeEmbedded swap them, and Kill clears both.  Nothing sets the other six bits
([`ARRAY_EMBEDDED_FLAG_UNUSED_MASK`]); ReInit keeps them.

### [`CArrayTemplateEmbedded::mcArray`]

The array the elements are in once there are more than I.  It shares its bytes with mam, so it holds an array only
while the array flag is set: BecomeArray initialises it, and BecomeEmbedded and Kill kill it.

### [`CArrayTemplateEmbedded::mam`]

The elements while there are I or fewer.  It shares its bytes with mcArray.

### [`CArrayTemplateEmbedded::BecomeArray`]

Moves the embedded elements into the array and makes the array iUsedElements long.  The array's fields go where the
elements are, so it copies the elements to a local array of I, initialises mcArray, adds iUsedElements elements to it
and copies the old ones back into its start.  Then it sets the count to [`ARRAY_EMBEDDED_SIZE_UNUSED`] and swaps the
flags.

The local is an `M am[I]`: for an M with a constructor or a destructor it constructs I elements that are then
overwritten, and destructs the copies when it returns (the header's "Problem because slow and potentially calls
constructors").

- `iUsedElements`: how long the array is to be: the elements held and those being added.
- Returns: false, with the elements in the object as they were, if the array couldn't grow.

### [`CArrayTemplateEmbedded::BecomeEmbedded`]

Moves the array's first iUsedElements elements back into the object and frees the array: it copies them to a local
array of I, kills mcArray, copies them into mam, sets the count and swaps the flags.  The local array constructs and
destructs as BecomeArray's does.

- `iUsedElements`: how many elements to keep; the caller makes sure it is I or fewer.

### [`CArrayTemplateEmbedded::CArrayTemplateEmbedded`]

The constructor with no arguments does nothing: Init sets the array up.  The move constructor does nothing either, so
an object made by moving another holds whatever bytes were there, not the other's elements.  The copy constructor is
the compiler's: it copies the bytes, which is right while the elements are embedded and shares the array's memory once
they aren't.

The assignment operator declared beside them is the compiler's too: it copies the other object's bytes over this one
without freeing an array this one has, and an array the other has is then shared by both.

### [`CArrayTemplateEmbedded::Init`]

Makes the array empty, with its elements embedded.  It must be called before anything else.

### [`CArrayTemplateEmbedded::Kill`]

Frees the array if the elements are in one, and marks the object as neither embedded nor an array.  NumElements then
returns 0, but nothing else may be called until Init.  It doesn't touch the elements themselves.

### [`CArrayTemplateEmbedded::ReInit`]

Kills and initialises the array, so it is empty and embedded again, keeping the six flag bits nothing uses.

### [`CArrayTemplateEmbedded::Add`]

Add() adds an element at the end:

- With room in the object, it is the next embedded one.
- With the object full, BecomeArray moves the elements into an array one longer, and the new element is its last.
- Once the elements are in the array, the array adds it.

The new element is passed through PostMalloc.  In the last case the array's own Add has passed it through already, so
a class's constructor runs on it twice.

Add(pvData) adds an element and copies pvData's bytes into it.

- `pvData`: the element to copy; sizeof(M) bytes are read.
- Returns: the new element; NULL, and nothing added, if the array couldn't grow.

### [`CArrayTemplateEmbedded::AddPtr`]

Adds an element and stores pv in it as a pointer.  It is only right for an M that is a pointer: it writes a pointer's
bytes into the element whatever M is.  If the array can't grow it adds nothing.  [`CObject`] and [`CThread`] add to a
[`CArrayTemplateEmbeddedPtr`] with it; that class's own Add does the same.

### [`CArrayTemplateEmbedded::ByteSize`]

Returns how many bytes the elements take: how many there are times the size of M.

### [`CArrayTemplateEmbedded::Get`]

Returns the element at iIndex, wherever the elements are.

- Returns: the element; NULL if iIndex is the count or more.

### [`CArrayTemplateEmbedded::GetData`]

Returns the first element, the others following it in order: mam while they are embedded, the array's memory after.
It doesn't check that there are any.

### [`CArrayTemplateEmbedded::SafeGet`]

Returns the element at iIndex or NULL, exactly as Get does: Get already checks the index.

### [`CArrayTemplateEmbedded::Tail`]

Returns the last element.

- Returns: the last element; NULL if there are none.

### [`CArrayTemplateEmbedded::GetIndex`]

Works out which element pvElement points to, from its address.

- Returns: the index; [`ARRAY_ELEMENT_NOT_FOUND`] if pvElement isn't the start of one of the elements.

### [`CArrayTemplateEmbedded::Find`]

Looks for the first element whose bytes all equal pvElement's (`#!text memcmp` over sizeof(M), so padding counts).

- Returns: its index, or [`ARRAY_ELEMENT_NOT_FOUND`].

### [`CArrayTemplateEmbedded::Set`]

Copies pvData's bytes over the element at iIndex.  It doesn't check the index: for one out of range Get returns NULL
and the copy writes there.

### [`CArrayTemplateEmbedded::SafeSet`]

Copies pvData's bytes over the element at iIndex if there is one, and does nothing otherwise.  Only TestBaseLib calls
it.

### [`CArrayTemplateEmbedded::AddNum`]

Adds iNumElements elements at the end, moving the elements to the array if they no longer fit in the object.  The new
elements aren't constructed or cleared.

- Returns: the index of the first new element, which is the count before; [`ARRAY_ELEMENT_NOT_FOUND`], and nothing
  added, if the array couldn't grow.

### [`CArrayTemplateEmbedded::InsertAt`]

InsertAt(iIndex) makes room for an element at iIndex, moving the elements from there on up by one, and passes the new
one through PostMalloc.  iIndex may be the count, which adds at the end.  The elements go to the array first if the
object is full.

InsertAt(pvData, iIndex) does the same and copies pvData's bytes into the new element.

- Returns: the new element; NULL if iIndex is past the end or the array couldn't grow.

### [`CArrayTemplateEmbedded::Resize`]

Sets the count to iNumElements, adding elements at the end or cutting them off it.  The elements move to the array
when the new count is more than I and back into the object when it is I or fewer.  Added elements aren't constructed
or cleared.

- Returns: the count before.

### [`CArrayTemplateEmbedded::IsEmpty`]

Whether there are no elements.

### [`CArrayTemplateEmbedded::IsNotEmpty`]

Whether there is at least one element.

### [`CArrayTemplateEmbedded::IsEmbedded`]

Whether the elements are in the object: the embedded flag is set.

### [`CArrayTemplateEmbedded::IsArray`]

Whether the elements are in the array: the array flag is set.

### [`CArrayTemplateEmbedded::NumElements`]

How many elements there are: muiUsedElements while they are embedded, the array's count while they are in it, and 0
after Kill.

### [`CArrayTemplateEmbedded::Remove`]

Removes the first element whose bytes equal pvElement's, found as Find finds it.

- `bPreserveOrder`: as for RemoveAt.
- Returns: false if no element matched.

### [`CArrayTemplateEmbedded::RemoveAt`]

Removes the element at iIndex; an index out of range does nothing.  While the elements are embedded it moves the later
ones down by one, whatever bPreserveOrder says.  In the array, the array removes it, and if that leaves I or fewer
BecomeEmbedded moves them back into the object.

- `bPreserveOrder`: in the array only: false moves the last element into the gap rather than moving every later one
  down.

### [`CArrayTemplateEmbedded::RemoveTail`]

Removes the last element.

- Returns: false if there were none.

### [`CArrayTemplateEmbedded::RemoveFirst`]

Removes the first element, moving the others down.

- Returns: false if there were none.

### [`CArrayTemplateEmbedded::Copy`]

Adds a copy of each of the other array's elements, in order, to the end of this one.  It doesn't empty this one first,
so it only makes a copy when called on an empty array.  The other array may hold a different number in its object (J).

### [`CArrayTemplateEmbedded::TestInternalConsistency`]

Whether the count and the flags agree, for tests.  Embedded: the array flag is clear and the count is I or less.  In
the array: the embedded flag is clear, muiUsedElements is [`ARRAY_EMBEDDED_SIZE_UNUSED`] and the array's element size
is M's.  With neither flag, as after Kill, it is false.

### [`CArrayTemplateEmbedded::Zero`]

Fills the elements' bytes with zeros.  The count stays.

### [`CArrayTemplateEmbedded::Write`]

Writes the size of an M, the number of elements and then the elements' bytes as they are in memory, the same whether
they are embedded or in the array.  An M whose size or layout differs between builds, an `int` or a pointer, can only
be read by a build like the one that wrote it.

- Returns: false if a write failed.

### [`CArrayTemplateEmbedded::Read`]

Reads an array Write wrote, in place of an Init: it initialises the array itself, so one that holds an allocated array
must be killed first.  The elements are embedded if there are I or fewer, whatever the I of the array written.  The
count may be a damaged file's: a longer array grows as its elements are read ([`CArrayBlockBase::ReadElements`]).

- Returns: false if a read failed, the file's elements aren't sizeof(M) bytes or there wasn't the memory.  The array is
  empty then and needn't be killed.

### [`CArrayTemplateEmbedded::Swap`]

Swaps the elements at iIndex1 and iIndex2, by M's assignment through a local M.  It doesn't check the indexes: one out
of range reads or writes through NULL.

### [`CArrayTemplateEmbedded::QuickSort`]

Sorts the elements in place with [`QuickSort`], compared by fCompare.

### [`CArrayTemplateEmbedded::BubbleSort`]

Sorts the elements in place with [`BubbleSort`], compared by fCompare.  Equal elements keep their order.

### [`CArrayTemplateEmbedded::FindInSorted`]

Searches the elements, which must be sorted by fCompare, for one that compares equal to pvData: a binary search.

- `piIndex`: is given the element's index if it is found, and otherwise the index pvData would be inserted at to keep
  the order.
- Returns: whether it was found.

### [`CArrayTemplateEmbedded::Pop`]

Pop(pvDest) copies the last element's bytes to pvDest and removes it; with no elements it fills pvDest with zeros.
Pop() only removes the last element.

- Returns: false if there were no elements.

### [`CArrayTemplateEmbedded::Push`]

Push(pvData) adds an element at the end and copies pvData's bytes into it.  While the elements are embedded it doesn't
check that the element was added: when the object is full and there is no memory for the array, it copies to NULL.
Push() adds one and returns it, as Add() does.

### [`CArrayTemplateEmbedded::PushCopy`]

Adds an element at the end that is a copy of the one that was last.  It doesn't check that the element was added: if
the array couldn't grow it copies to NULL.

- Returns: the new element; NULL if there were no elements, when nothing is added.
