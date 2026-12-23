# Collection Types

BaseLib's collections are written once and compiled once.  A family of classes is a template over what varies (a size
policy, an element type, the class it derives from); its code is instantiated in one `.cpp` and declared
`extern template` in its header, so no other unit compiles it.  The classes people use are thin: a typed template
inlined into its caller over a block class that knows only sizes and offsets.  This keeps the W65C816's code small
and the compile time where it was, and it lets the HCP65 IDE index, rename and refactor all of it as ordinary
source.

## Size policies

Every array comes in two sizes: natural, counted in [`size`], and large, counted in [`lsize`].  On the hosts they
are the same type; on the W65C816 [`size`] is 16 bits, so a natural array holds at most [`MAX_SIZE`] bytes and a large
one is needed past 64KB.  What the two differ in is a size policy, a struct given to the templates as `SIZE`:

| | [`SArrayNaturalSize`] | [`SArrayLargeSize`] |
|---|---|---|
| Count | [`size`] | [`lsize`] |
| Max, NotFound | [`MAX_SIZE`], [`ARRAY_ELEMENT_NOT_FOUND`] | [`MAX_LSIZE`], [`ARRAY_LARGE_ELEMENT_NOT_FOUND`] |
| CheckSize | true where `SIZE_16` is defined, else false | false |
| Copy, Move, Set, Compare, Swap | [`memcpy`], [`memmove`], [`memset`], [`memcmp`], [`MemSwp`] | the 32 bit forms ([`Memory32.h`]) |

The functions only forward and are inlined everywhere.  Their counts are constants the compiler folds:
`if (SIZE::CheckSize && ...)` costs nothing where it is false.  Where [`size`] is 16 bits, an array that would need
more than [`MAX_SIZE`] bytes fails as if out of memory, and a debug build says why ([`CArrayBlockBase::Overflowed`]:
make it a large array).

## Array templates

Each family is a template whose second parameter is the class it derives from, with the old names kept by classes
that derive from it and add nothing:

| Template | Derives from | Natural | Large |
|---|---|---|---|
| [`CArrayBlockBase`]`<SIZE>` | [`CMalloc`], [`SArrayHeaderBase`] | [`CArrayBlock`] | [`CArrayLargeBlock`] |
| [`CArrayTemplateBase`]`<M, BLOCK>` | `BLOCK` | [`CArrayTemplate`]`<M>` | [`CArrayLargeTemplate`]`<M>` |
| [`CArrayTemplatePrimitiveBase`]`<M, TEMPLATE>` | `TEMPLATE` | [`CArrayTemplatePrimitive`]`<M>` | [`CArrayLargeTemplatePrimitive`]`<M>` |
| [`CArrayCharBase`]`<PRIMITIVE>` | `PRIMITIVE` | [`CArrayChar`] | [`CArrayLargeChar`] |
| [`CCharsBase`]`<STRING, TEXT>` | nothing: it holds a `TEXT` | [`CChars`] | [`CLargeChars`] |

The array classes were once made by including one text twice between macros (`ARRAY_BLOCK`, `CHARS` and the rest).
They are real templates so that the HCP65 IDE can index and refactor them: code a macro makes has no source of its
own.  sizeof every array class, and the cycles and bytes of every 65 test program, were the same before and after the
change.  The Class and Code `.inl` files were folded into the `.h` and `.cpp` that included them.

The second parameter is the base class, not the size policy, so that the hierarchy is what it always was: a
[`CArrayTemplate`]`<M>` is a [`CArrayBlock`] and a [`CArrayTemplatePrimitive`]`<M>` is a [`CArrayTemplate`]`<M>`,
which code relies on (calling [`CArrayBlockBase::QuickSort`] on a typed array, passing a [`CArrayTemplate`] pointer
as a [`CArrayBlock`] pointer).  With the policy as the parameter, [`CArrayBlock`] would be a sibling of
[`CArrayTemplate`]`<M>`, not its base.

The names are classes, not typedefs, because a typedef can't be declared ahead and `class CChars;` is declared ahead
in many headers.  The cost is that a function of the template that returns its own type returns the template's:
[`CCharsBase`] takes `STRING`, the class deriving from it, so that its functions take and return [`CChars`] or
[`CLargeChars`] (`return (STRING*)this;`).

[`CArrayBlockBase`], [`CArrayCharBase`] and [`CCharsBase`] are instantiated in [`ArrayBlock.cpp`],
[`ArrayChar.cpp`] and [`Chars.cpp`]; [`CArrayTemplateBase`] and [`CArrayTemplatePrimitiveBase`] are
in their headers, since their functions are short forwarders that take the element type.  Each template has a
`Count` typedef (`typename SIZE::Count`, repeated in each class because a dependent base isn't looked in), and its
members, parameters and locals are `Count`.  A typedef of a type doesn't conflict with the IDE's rule that instances
are named by deriving classes.  Members of a dependent base are named with `using` declarations in the class (or
`this->`), and dependent types with `typename`, so that both g++ and MSVC compile them.

The templates need the CPP65 compiler to honour `extern template`, explicit function template instantiation and
`static const` members as constants; the compiler was fixed to do so, not worked around.

On the 65 targets a function's label is the template's: `_CCharsBase__T_C6CChars_C10CArrayChar__Init`, not
`_CChars__Init`.  Hand-written assembly that calls one ([`FatVolumeW65C816.asm`]) names that label, and
TestCppCompiler65Lib's `TestCPP816AssemblyReplaces` checks that the labels it calls exist.

On the 65C64 the size policies make one difference: [`CCharsBase::AppendData`] inlines four callees fewer,
because the policy's forwarders each take one of the 32 calls the 65C64 inlines into a function.
TestIndexTreeEvicting takes 416 cycles more (+0.0007%), which isn't significant, so it is left.

### Growing and shrinking

An array's memory comes from its [`CMallocator`] ([`gcSystemAllocator`] unless it is given one).  It grows by a
chunk that gets larger as the array does ([`CalculateChunkSize`]): 1 element at first, 32 at 64, 486 at 1458, then a
third of the elements past 182,250, so a large array is copied a few times rather than once a chunk.  The chunk size
never gets smaller.  The array shrinks to the chunk that holds what is left as elements are removed, and frees its
memory when it is empty.

All of it goes through [`CArrayBlockBase::SetArraySize`].  When it can't grow (a realloc that fails, or more than
[`MAX_SIZE`] bytes where [`size`] is 16 bits) it changes nothing and returns false: the elements, the counts and the
memory are as they were.  Every function that grows passes the failure on as it already did for no memory: a NULL
pointer, a not found index, or false.  A shrink whose realloc fails keeps the bigger memory.  A failed grow once
emptied the array and leaked its memory; that was found on the W65C816, where memory runs out before [`MAX_SIZE`].

A pointer to an element lasts only until the array next changes.  [`CListBlock`] is for elements that must stay
where they are, [`CListVariable`] for elements of different sizes.

## Other arrays

These are arrays for one job each, beside the templates above:

| Class | What it is |
|---|---|
| [`CArrayInt`], [`CArrayUint8`], [`CArrayFloat32`] and the rest | A [`CArrayTemplatePrimitive`] of one type, a header each ([`ArrayInt.h`], [`ArrayInt32.h`], [`ArrayInt64.h`], [`ArrayUint.h`], [`ArrayUint8.h`], [`ArrayUint16.h`], [`ArrayUint32.h`], [`ArraySize.h`], [`ArrayFloat32.h`], [`ArrayFloat64.h`]). |
| [`CArrayTemplatePtr`]`<M>`, [`CArrayVoidPtr`] | An array of pointers to things owned elsewhere. |
| [`CArrayIntAndPointer`], [`CArrayNameIntAndPointer`] | An array of pointers, each with a number that says what it points at; the second adds a name. |
| [`CArrayTemplateEmbedded`]`<M, I>` | Up to `I` elements kept inside the object, an allocated array past that. |
| [`CArrayInt2D`] | A grid of ints, row after row in one [`CArrayInt`]. |
| [`CArraySparseTemplate`]`<M>` | Elements found by any index, kept as a binary tree: only the indexes set take memory. |
| [`CArrayDenseTemplate`]`<M>` | An array kept as a tree, so that an insert moves no element. |
| [`CArrayBlockSorted`] | An array kept in order: see [Sorted maps and sets](#sorted-maps-and-sets). |

[`ArraySizer.h`] has the chunk sizes of [Growing and shrinking](#growing-and-shrinking) and [`CalculateArraySize`],
which rounds a number of elements up to whole chunks, and
[`ArrayElementNotFound.h`] the two not found values of the size policies.

### Arrays of pointers

A [`CArrayTemplatePtr`]`<M>` is a [`CArrayTemplate`] of `M*`.  It adds members that take and return the pointer
([`CArrayTemplatePtr::Add`], [`CArrayTemplatePtr::GetPtr`], [`CArrayTemplatePtr::Push`]), where the array's own take
and return a pointer to the element, an `M**`.  Killing it frees the block of pointers and nothing they point at.
[`CArrayVoidPtr`] is the one of `#!text void*`.

Its sorts with no argument order the pointers by address ([`ComparePtrPtr`]), which means nothing by itself but lets
[`CArrayTemplatePtr::RemoveArrayFromSorted`] find each pointer by a binary search.  A sort given a [`DataCompare`]
is the array's own: the function gets pointers to two elements, so it must look through each to reach the object.

A [`CArrayIntAndPointer`] is a [`CArrayTemplate`] of [`SIntAndPointer`]: its members add, find and remove by the
pointer and hand the number back with it.  [`CArrayNameIntAndPointer`] is the same over [`SNameIntAndPointer`], found
by name with a linear search.

### Embedded arrays

A [`CArrayTemplateEmbedded`]`<M, I>` is for a list that is usually short and that many objects hold.  The object is
a count, a flags byte and a union of `I` elements and a [`CArrayTemplate`]`<M>`.  While it has `I` or fewer elements
they are in the object and nothing is allocated.  Adding element `I` + 1 moves them into the array, and removing down
to `I` moves them back and frees it.  `I` is at most 127.

So a pointer to an element lasts only until the next add or remove, and copying an object that has become an array
copies the pointer to its memory, not the memory.

Two forms type it:

- [`CArrayTemplateEmbeddedPtr`]`<M, I>` holds pointers and takes and returns them, as [`CArrayTemplatePtr`] does.
- [`CArrayTemplateEmbeddedPrimitive`]`<M, I>` holds numbers, added, found and sorted by value.
  [`CArrayEmbeddedInt`] is one of four ints.

The index tree's iterators keep the key they have reached in one of 16 bytes, so a walk over short keys allocates
nothing.

### Tree arrays

[`CArraySparseTemplate`]`<M>` is for a few elements at indexes far apart.  Each element set is an [`SSparseNode`]
with its bytes after it, a piece of a [`CFreeList`], and the nodes are a binary search tree by index.  Setting an
index the first time makes its node; getting an index never set returns NULL.  An element can't be removed and the
elements can't be walked or counted.  TestMicroprocessorLib keeps the bytes an instruction touches in one.

[`CArrayDenseTemplate`]`<M>` is read, inserted into and removed from by position as an array is, but each element
is its own piece of a [`CFreeList`] and stays at its address.  A binary tree of [`SDenseNode`] has the elements at
its leaves, each node counting the elements on its left, so a position is found by walking down from the root.  Only
its test uses it, and its removal is wrong (see Not done).

Both trees rebalance by rotations after an insert, and neither stays as shallow as a balanced tree would: the
classes' own descriptions have the measurements.

### Arrays of records

[`ArrayRecords.h`] is three function templates for an array whose elements are objects with a Kill, a Write and a
Read.  [`KillRecords`] kills each element and then the array.  [`WriteRecords`] writes the count and then calls each
element's Write.  [`ReadRecords`] reads the count and adds and reads each element into an array already initialised;
an element whose Read fails stays in the array, for the caller to kill with the rest.

## Strings

[`CChars`] is a string kept in a [`CArrayChar`], with a zero after its last character; [`CLargeChars`] is the same
over a [`CArrayLargeChar`], and also appends natural strings.  Counting a character is
[`CCharsBase::Occurrences(char)`]: the name `Count` is the count type's.  [`CArrayChars`] is an array of [`CChars`].

[Strings and Text](strings.md) has the strings whole: where their memory comes from, the three cases with no zero
at the end, borrowed text, and where a natural string stops on the W65C816.

## Lists

A list is for elements that must stay where they are while it changes, or that aren't one size.

| Class | Elements | Held in |
|---|---|---|
| [`CListBlock`], [`CListTemplate`]`<M>` | One size, never moved | A [`CFreeList`], with an array of pointers in the list's order |
| [`CListVariable`] | Any size each | A [`CDataMemory`], with an array of pointer and size |
| [`CListTemplateMinimal`]`<M>`, [`CListCharsMinimal`] | Any size each, a fixed number, never removed | One block the caller allocates |

### List of fixed size elements

A [`CListBlock`] is two things: a [`CFreeList`] that the elements are pieces of, and a [`CArrayVoidPtr`] with a
pointer to each element in the list's order.  [`CListBlock::Get`] is one read of the array.  Inserting, removing,
swapping and reversing move pointers in the array and no element, so a pointer to an element lasts until that
element is removed.

It costs a pointer an element more than an array, and a walk follows a pointer for each element.
[`CListBlock::GetIndex`] and [`CListBlock::Contains`] look for an element by its address, one pointer after another.
The list has no sort, no search by value and no Write or Read.

[`CListTemplate`]`<M>` types it.  Its [`CListTemplate::Add`], [`CListTemplate::AddGetIndex`] and
[`CListTemplate::InsertAt`] pass the new element through [`CPostMalloc::PostMalloc`], so an `M` with virtual
functions gets its table; its Push with no argument doesn't.  [`CIndexedFiles`] keeps its files in one
([`CListIndexedFile`]), since other objects hold pointers to them.

### List of elements of any size

A [`CListVariable`] is a [`CArrayTemplate`] of [`SPointerAndSize`] and a [`CDataMemory`] the elements are allocated
from.  [`CListVariable::Add`] is given a size and returns the new element; a size of 0 returns NULL and adds
nothing.  [`CListVariable::Set`] allocates the element again when its size changes.  [`CListVariable::Resize`]
changes an element's size and loses its bytes; [`CListVariable::Grow`] keeps them.

Removing an element moves the pointers after it, not the elements.  GerberLib and KicadLib keep parsed records of
different sizes in one.

### Minimal list

A [`CListTemplateMinimal`]`<M>` is a list packed into one block with no pointers out of it, so the whole list is
allocated, copied and freed as one piece.  The caller works out the block's size with
[`CListTemplateMinimal::TotalSize`], from how many elements there will be and how many bytes they take together,
and allocates it.  The block is the object, then an offset for each element, then the elements' bytes one after
another.

[`CListTemplateMinimal::Add`] copies an element in and returns NULL when the elements or the bytes are used up.
Nothing is removed.  [`CListCharsMinimal`] is one of strings: it adds each string's zero, and
[`CListCharsMinimal::IndexOf`] compares every string in turn.

## Linked lists

A linked list's elements are each their own allocation, with the links in a header before the element's bytes.
Five classes make them:

| Class | What it adds |
|---|---|
| [`CLinkedList`] | The links only: a head, a tail and [`SLLNode`], a next and a previous pointer.  It allocates nothing. |
| [`CBaseLinkedListBlock`] | A [`CLinkedList`] and a [`CMallocator`]: it allocates a node and hands back the bytes after its header. |
| [`CLinkedListBlock`] | Elements of any size: the header ([`SLLBlockNode`]) keeps each one's size. |
| [`CLinkedListTemplate`]`<M>` | Elements of one type; the header is the links alone. |
| [`CLinkedListBlockAligned`] | Elements of any size, each at an address aligned as asked. |

The caller holds pointers to elements, and the list finds a node from one by stepping back over the header
([`DataGetHeader`], in [`DataMacro.h`]; [`HeaderGetData`] steps forward).  An element stays at its address until it
is removed.

[`CLinkedList`] is also used bare, by things that keep the links inside their own structures: the index tree's data
orderers thread one through the tree's nodes (see [Index tree in memory](#index-tree-in-memory)).  When such
a structure is moved, [`CLinkedList::RemapNode`] mends the pointers of its neighbours, the head and the tail.

### What each call costs

| Call | Cost |
|---|---|
| Insert at the head or tail, or before or after an element; Remove; Detach; MoveToHead | Constant, with one allocation or free |
| GetNext, GetPrev, GetHead, GetTail | Constant |
| NumElements, Get by index, IndexOf, IsInList, SafeRemove, ByteSize | A walk of the list: no count is kept |
| InsertDetachedIntoSorted | A walk from the head to the element's place |
| BubbleSort | Of the order of n squared compares; it swaps links, so no element moves |

Detach takes an element out of the list without freeing it, and the InsertDetached calls put one back, so an
element can be moved within a list, or to another list with the same allocator, without being copied.  The bubble
sort is the only sort.  A long list that must be sorted is better as an array, or as pointers sorted in an array.

A walk is `GetHead` then `GetNext` until NULL.  Removing the element the walk is at is safe when its next element is
fetched first; inserting and removing others doesn't disturb it.

### Aligned list

A [`CLinkedListBlockAligned`] element is allocated with room to spare: its size, the header and the alignment less
one.  The element is put at the first address in it that is aligned, and the header ([`SLLAlignedNode`]) goes
straight before the element.  The header keeps the element's size, alignment and offset, and the address the
allocator returned, which is what is freed.

[`CLinkedListBlockAligned::Grow`] makes an element larger where it is when the spare room allows, and otherwise
allocates a new element after it, copies the bytes and removes the old one.  An alignment is at most 255 and an
offset from -128 to 127.  [`CGeneralMemory`] and [`CDataMemory`] keep their large allocations in one.

## Sorted maps and sets

[`CMapBlock`] is a map from a key of bytes to a value of bytes, and [`CSetBlock`] a set of elements of bytes.  Both
keep pointers to their entries in a [`CArrayBlockSorted`], ordered by key, and find a key by binary search.  The
typed maps and the string maps are thin classes over [`CMapBlock`].

### Sorted array and its holding arrays

A [`CArrayBlockSorted`] is one big sorted array and a few small ones, the holding arrays, each sorted by itself.
The maps and sets make it with four holding arrays of 256 elements.

- An add goes into the first holding array with room, at its place in that array, so it moves at most 255 elements.
- When the last holding array fills, all of them are put together, sorted and merged into the big array in one
  pass from its end.  So the big array's elements are moved once for every 1,024 adds, not once an add.
- A look-up is a binary search of the big array and then of each holding array: up to five searches, each compare a
  call through a function pointer.
- A remove from the big array moves every element after the one removed.

A walk goes through the big array and then each holding array in turn.  So it is in the keys' order only while
everything is in one array: after [`CMapBlock::Pack`] or [`CMapBlock::Sort`], which merge the holding arrays in,
after a Write, which merges first, or while a map that has never merged holds 256 keys or fewer.  A test of 600
integer keys put in a mixed order walked them out of order until Pack was called.  Code that needs the order calls
Pack before it walks.

### Entries and keys

An entry is one allocation from the map's [`CMallocator`]: an [`SMNode`] (the key's size, the value's size and the
key compare), then the key's bytes, then the value's.  A set's entry is an [`SSNode`] (the size and the compare) and
the element's bytes.  The array holds a pointer to each, so merging and sorting move pointers, and a pointer to a
value lasts until its key is put again or removed.

- A key, and a set's element, is at most [`MAX_KEY_SIZE`] bytes: 4KB on the hosts and 260 on the W65C816.  A longer
  one is refused with a logged error.  A value's size is a [`size`].
- With no compare given to Init, keys are ordered by their bytes, and a key comes before a longer key that starts
  with it ([`CompareMNodeKey`]).  With a [`DataCompare`], that function is called with pointers to two keys.
- Init's overwrite option says what a Put of a key already there does.  On, the old entry is freed and a new one
  allocated, so the value's address may change.  Off, the Put is refused with a logged error and returns NULL.
- A new value's bytes are whatever was in the memory unless the Put is given bytes to copy.
- A [`CDataFree`] given to Init is told of each entry before it is freed, so a value that owns memory can free it.

Put, Get and Remove each start with the look-up above.  The look-up copies the key into a buffer on the stack of
[`MAX_KEY_SIZE`] bytes and more to make an entry to compare with, which matters to a deep call chain on a small
stack.  A Put with overwrite on looks the key up twice, once to remove and once to add.

### Typed maps

| Class | Key | Value |
|---|---|---|
| [`CMapTemplateTemplate`]`<M, D>` | An `M`, by pointer | A `D` |
| [`CMapPrimitiveTemplate`]`<M, D>` | An `M`, by value | A `D` |
| [`CMapIntTemplate`]`<D>`, [`CMapLongTemplate`]`<D>` | An int or an [`int64`], in number order ([`CompareInt`], [`CompareLong`]) | A `D` |
| [`CMapIntInt`], [`CMapLongLong`] | The same | The same type as the key, by value |
| [`CMapIntString`] | An int | Text, copied into a [`CDataMemory`] of the map's |
| [`CMapPtrPtr`] | A pointer, by address | A pointer |
| [`CMapStringBlock`] | Text | Bytes |
| [`CMapStringTemplate`]`<D>`, [`CMapStringPrimitive`]`<D>` | Text | A `D`, by pointer or by value |
| [`CMapStringInt`], [`CMapStringString`], [`CMapStringIntAndPointer`] | Text | An [`int32`], text, an [`SIntAndPointer`] |

A [`CMapTemplateTemplate`] of a number with no compare orders its keys by their bytes, which on a little-endian
host isn't number order: the integer maps pass a compare for that reason.  [`CMapPtrPtr`] always overwrites, and
its Get returns NULL both for a key that isn't there and for one whose value is NULL.

### String keys

A string map's key is the text with its zero, so a key is at most [`MAX_KEY_SIZE`] less one characters.
[`CMapStringBlock::Init`] takes a case option: keys are compared with [`StringCompare`], or with
[`StringInsensitiveCompare`], which treats letters of either case as the same key.  A case-sensitive map orders
capitals before small letters, as their bytes are.

- An empty or NULL key is refused by Put, Remove and HasKey.
- In a map that ignores case, a Put of `HELLO` over `Hello` replaces the entry and the key kept is the new one.
- [`CMapStringPrimitive`]'s Get returns the value itself, so a missing key returns a null value, -1 unless it is
  set.  The by-pointer forms return NULL.
- A string map's Write puts the case option before the map, and its Read takes the compare from it.

[`MapHelper.h`] has [`MAX_KEY_SIZE`] and the functions that copy a key or value out to a caller's buffer
([`CopyString`], [`CopyData`], [`MinDataSize`]) and size a text as a key or as a value ([`StrKeySize`],
[`StrDataSize`]).  [`CopyData`] writes a zero after the bytes when the buffer is said to have room or no limit is
given, so the buffer needs a byte more than the data.

### Sets

A [`CSetBlock`] is the map without a value: Put, Get, Has and Remove of an element of bytes, with the same holding
arrays, the same [`MAX_KEY_SIZE`] limit, and the same order in a walk.  [`CSetTemplate`]`<M>` types it and
[`CSetString`] is a set of texts with the string maps' case option.  [Collection Choice](choosing.md) says when a
hash set serves better.

### Access classes

Two families of classes put one set of typed calls over different stores, so that code written to the family works
with any of them:

- [`CMapAccess`] returns a pointer to the value in the store.  [`CMapMapAccess`] is one over a [`CMapBlock`] and
  [`CIndexMapAccess`] one over a [`CIndexBlock`].
- [`CIndexAccess`] copies the value out to the caller's buffer and returns whether the key was there; it also has
  Flush and Evict, which only a store with a file does anything with.  [`CMapIndexAccess`] is one over a
  [`CMapBlock`], [`CIndexTreeMemoryAccess`] one over a [`CIndexTreeMemory`], and the Codabase's trees have their own.

The typed calls are named for the key and the value: `PutLongInt`, `GetStringData`, `DeleteInt`.  A string key in
either family is the text without its zero, where [`CMapStringBlock`]'s is with it, so the two don't make the same
key from the same text.

An access object makes an iterator with its CreateIterator and frees it with FreeIterator.  The iterator is a
[`CMapIterator`] or a [`CIndexTreeIterator`], an object with a virtual Iterate: [`CMapMapIterator`] walks a
[`CMapBlock`], [`CIndexMapIterator`] a [`CIndexBlock`] and [`CIndexTreeMemoryIterator`] a [`CIndexTreeMemory`].
[`CMapIndexAccess`] makes none: its CreateIterator returns NULL.

## Hash maps and sets

The hash maps are BaseLib's only unordered maps.  Every other map is ordered: [`CMapBlock`] and [`CSetBlock`] (a
sorted array, each element its own allocation), the [`CIndexTree`] trie and the red-black tree.  The hash map gives
O(1) lookups, and replaced eight hash tables written by hand across the compiler, SupportLib and StandardLib.

[`CIndexBlock`]'s iteration with an [`SIndexTreeMemoryIterator`] hands back the pointer stored at the start of each
value, as for a map of pointers: to iterate values that are structs, use the [`SIndexTreeMemoryUnsafeIterator`]
form, which hands back the value itself.

### Layout

[`CHashBlockBase`]`<SIZE>` ([`CHashBlock`], [`CHashLargeBlock`]) knows only entry sizes and offsets:

- The entries are in one array in the order they were added: each is its hash (a [`uint32`], first), its key and
  its value.  Iterating is indexing the array, and an entry's index is its own until something is removed.  The
  hash is a [`uint32`] on every target, so a map written on a PC reads on the W65C816.
- The table holds only an entry's index + 1 (0 an empty slot), found by linear probing from the hash's low bits.  It
  is at most half full and doubles when it would be fuller; growing places the entries by their kept hashes, so no
  key is hashed or read again.  A slot is a `Count`, so 2 bytes on the W65C816.
- A lookup compares the kept hash first and the key only when the hashes match.  Keys are compared by their bytes
  unless the map has a [`HashEquals`].
- Removing an entry shifts the following slots back (no tombstones) and moves the last entry into its place: O(1),
  with no holes to skip.  After a remove the order is no longer the order added, and the moved entry's index
  changes.
- A pointer to an entry, key or value lasts only until the next Put or Remove.  Something that must last keeps a
  pointer as the value.
- The entries' memory doubles as it fills, copied rather than realloced, so a failed Put leaves the map as it was.
  It is given back by ReInit and Kill, not as entries are removed.
- [`CHashBlockBase::Write`] writes the entries; [`CHashBlockBase::Read`] reads them and builds the table again.

The order added is the point of the layout: iteration is the same on every build whatever the table's size, which
matters because the compiler's output is proved byte-identical between builds.  Three of the hand-written tables it
replaced had arrived at the same layout.  [`CWeakFroms`] keeps its objects in a hash map though it doesn't need a
consistent order; [`CMapUnknownUnknown`] doesn't need one either, and is left as it is (see Not done).

### Templates

| Class | Key | Value |
|---|---|---|
| [`CHashMapTemplate`]`<K, V, HASH, SIZE>` | `K`, by pointer | `V`, zeroed when added |
| [`CHashSetTemplate`]`<K, HASH, SIZE>` | `K` | none |
| [`CHashMapPrimitiveTemplate`]`<K, V>` ([`CHashMapIntTemplate`], [`CHashMapLongTemplate`]) | an integer, enum or pointer, by value | `V` |
| [`CHashMapString`]`<V, SIZE, HASH>` | text, copied into the map | `V` |
| [`CHashSetString`]`<SIZE, HASH>` | text, copied: interning, an index for each | none |

The templates are inline: they hash the key with `HASH::Hash` and pass the hash in, so the hash is inlined and the
block makes one indirect call, to `HASH::Equals`, only when two hashes match.

[`CHashMapIntTemplate`] and [`CHashMapLongTemplate`] take the place of [`CMapIntTemplate`] and
[`CMapLongTemplate`], with the same Put, Get and Remove.  They aren't the same in everything: their Init has no
overwrite option, a new value is zeroed, a walk is by index in the order added and not in the keys' order, a pointer
to a value lasts only until the next Put or Remove, and their files are in another format.

The text maps keep their copies in a [`CMemoryStackExtended`] ([`CHashStringBase`]).  A key's text lasts until the
map is killed or initialised again, even after the key is removed.

A `HASH` says what a key hashes to and how two are compared:

- [`SHashOf`] (the default) is for a key whose bytes are all it is: up to 4 bytes mixed by [`HashMix32`], up to 8 by
  [`HashMix64`], more by [`HashBytes`] (FNV-1a with its high bits folded down).  The table takes the hash's low
  bits, and an address's low bits are always 0, so the mix matters.  A struct key with padding needs a `HASH` of its
  own: padding isn't cleared.
- [`SHashText`] is a key that is text kept somewhere else, a pointer and a length, which must outlive the map.
  [`SHashOfText`] hashes and compares it exactly, [`SHashOfTextIgnoreCase`] with ASCII letters in either case alike,
  [`SHashOfFileName`] with either slash alike too.

## Index classes

[`CIndexBlock`] is a map with the same calls as [`CMapBlock`] over a different store: a [`CIndexTreeMemory`], a
tree with a node for each byte of a key.  A look-up reads one pointer for each byte of the key and compares
nothing, and the keys are walked in the order of their bytes whatever was put when.  It costs a node a byte for keys
that share nothing, so it suits keys that share their starts: names, paths, text.

The tree holds only a small record for each key, an [`SIndexBlockNode`]: a pointer to the value and its size.  The
value is a block of its own from the tree's allocator, so it stays at its address while the tree's nodes move, and a
pointer to it lasts until its key is put again or removed.  [`CIndexBlock`] is the tree's [`CDataFree`], and frees a
value's block when the tree drops its record.

| Class | Key | Value |
|---|---|---|
| [`CIndexBlock`] | Bytes | Bytes |
| [`CIndexTemplate`]`<D>` | Bytes | A `D` |
| [`CIndexPtr`] | Bytes | A pointer |
| [`CIndexPrimitiveBlock`]`<M>`, [`CIndexPrimitiveTemplate`]`<M, D>` | An `M` by value: its bytes | Bytes, a `D` |
| [`CIndexStringBlock`], [`CIndexStringTemplate`]`<D>` | Text, without its zero | Bytes, a `D` |
| [`CIndexStringPrimitive`]`<D>`, [`CIndexStringInt`] | Text | A `D` by value, an int |
| [`CIndexTemplateTemplate`]`<M, D>` | Unfinished: see Not done | |

What differs from the sorted maps:

- A key is its bytes: there is no compare function and no case option.  An integer key is walked in the order of
  its bytes, which on a little-endian host isn't number order: a test's keys 1, 2, 256 and 65,536 came out as
  65,536, 256, 1, 2.
- A string key is the text without its zero, and a call can give the text's last character where the key is part of
  a longer text.  An empty key can't be held.
- [`CIndexBlock::GetLongestPartial`] finds the value of the longest key that the bytes given start with: with
  `ca` and `cart` in the index, `carton` finds `cart`'s value and `cab` finds `ca`'s.  The sorted maps and the hash
  maps have nothing like it.
- A Put of a key already there always replaces its value.
- A key is at most [`MAX_KEY_SIZE`] bytes, as a sorted map's is, or the maximum its tree is configured with.

There are two ways to walk one, said under [Hash maps and sets](#hash-maps-and-sets): the form given an
[`SIndexTreeMemoryUnsafeIterator`] hands back each value, and the form given an [`SIndexTreeMemoryIterator`] hands
back the pointer stored at the start of each value, which is right only for an index of pointers.

## Index tree in memory

[`CIndexTreeMemory`] is the tree under the index classes, and a store by itself for data kept inside its nodes.
StandardLib's [`CNamedIndexedObjects`] keeps its objects' names in one, and its [`CIndexUnknown`] is built on
another.  [`CIndexTree`] is its base class, which [`CIndexTreeFile`] shares:
[Codabase](codabase.md#what-a-store-is-made-with) has the tree kept in files and the eviction over it.

### Nodes

A key's bytes are a path from the root: each byte chooses a child.  A node ([`CIndexTreeNodeMemory`], a
[`CIndexTreeNode`]) is one allocation:

- a header: the tree, the parent, a magic number that marks a node, the first and the last byte value it has a
  child slot for, its own byte in its parent, and flags (which the file tree uses);
- if a key ends here, a [`CIndexTreeDataNode`], the links of the data orderer's list and the data's size, and then
  the data's bytes;
- a pointer for each byte value from the first to the last, NULL where there is no child.

The root has all 256 slots.  Any other node has slots only from its lowest child to its highest, so a node with one
child has one slot, and one whose children are `a` and `z` has 26.

A node is allocated again, and may move, whenever its data's size changes or a child outside its range is added or
its range shrinks.  The tree then mends the pointers to it: its parent's slot, its children's parent pointers, and
the data orderer's list.  So a pointer into a node, which is what [`CIndexTreeMemory::Put`] returns, is good only
until the tree is next changed.  [`CIndexTreeMemory::Get`] copies the data out instead.

### Keys and data

- A key has at least one byte, and at most the tree's maximum, [`MAX_KEY_SIZE`] unless Init is given less.
- Data is at least one byte and at most the tree's maximum, [`MAX_DATA_SIZE`] (8KB) unless Init is given less.  A
  test's Put of 8,192 bytes was held and of 8,193 refused.
- [`EIndexKeyReverse`] says which way a key is walked: [`IKR_No`] from its first byte to its last, [`IKR_Yes`] from
  its last to its first.  Reversed is for keys that share their ends and not their starts, such as integers on a
  little-endian host, whose high bytes come last: reversed, numbers near each other share nodes.  A reversed tree
  is walked in the order of the reversed keys (a test's `xa`, `b`, `ab`, `zz`), and
  [`CIndexTreeMemory::GetLongestPartial`] then matches from the keys' ends.
- A Put of a key already there replaces its data; a [`CDataFree`] is told of the old data first.
- Removing a key drops its data, then frees each node back towards the root that has no data and no children left,
  and shrinks the range of each parent.

Put, Get, HasKey and Remove cost one slot read for each byte of the key, whatever the number of keys.  Put and
Remove also allocate, and Put allocates a node for each byte of a key that shares nothing with those already
there.

### Data orderers

A tree can be given a [`CIndexTreeDataOrderer`], which keeps every data node in a [`CLinkedList`] threaded
through the nodes themselves.  The tree tells it of each Put, Get, HasKey and Remove, and the three classes differ in
what moves a node to the head of the list:

| Class | The list's order |
|---|---|
| [`CAccessDataOrderer`] | Most recently put, read or asked about first |
| [`CModificationDataOrderer`] | Most recently put first |
| [`CCreationDataOrderer`] | Newest key first: a node never moves |

Each step of a walk of the tree counts as a read, so a walk reorders an access orderer's list.  The Codabase's
eviction strategies are built over these lists ([Codabase](codabase.md#what-a-store-is-made-with)).

[`CDataOrderers`] ([`gcDataOrderers`]) keeps the classes by name, so that a tree's Write can say which it had and
Read make it again; [`DataOrderersInit`] must have been called before a tree with an orderer is read.

### Configuration

[`CIndexTreeMemory::Init`] takes its settings one by one or as a [`CIndexTreeConfig`]: the allocator, the key
direction, the two maximum sizes and the data orderer.  [`CIndexTreeMemoryConfig`] is the one for this tree, and it
writes and reads itself, which is how a tree's Write starts.  The allocator and the orderer are passed as
[`CLifeInit`], which says whether the tree is to kill and free them with itself.

### Walking the tree

A walk is depth first, a node before its children and the children in byte order.  So keys come out in the order of
their bytes, a key before the longer keys that start with it: a test's `Cat`, `ca`, `car`, `cart`, `dog`.

| Walk | Keeps | If the tree changes |
|---|---|---|
| [`SIndexTreeMemoryUnsafeIterator`] | A pointer to the node it is at | The pointer may be to freed memory: change nothing during the walk |
| [`SIndexTreeMemoryIterator`] | A copy of the key it is at | It finds the node again by the key at each step, so other keys may come and go |
| [`CIndexTreeMemoryIterator`] | The same, as an object with a virtual Iterate | The same |
| [`SDataOrderIterator`] | A pointer to a data node, in the orderer's order | As the unsafe one |

The safe walk costs a look-up of the key at every step.  If the key it is at has been removed and its node freed,
the walk ends there: a test that removed each key as it reached it saw two of four keys.  It keeps the key in an
embedded array of 16 bytes, so a walk of longer keys allocates, and a walk stopped before its end must kill the
iterator.

[`CIndexTreeRecursor`] is the walk the tree's own checks and printing use: it carries the key so far and the nodes
above the one it is at.  [`CIndexTreeNodeDebug`] makes the text that names a bad node and its key when
[`CIndexTreeMemory::ValidateIndexTree`] finds one.

## Queue, heap and union-find

[`CQueueTemplate`]`<M, BLOCK>` holds a [`CArrayTemplateBase`] and a front index: pushed at the back, taken or dropped
at the front, cut from the back ([`CQueueTemplate::RemoveBack`], [`CQueueTemplate::RemoveFrom`]).  Taking the front
moves the index on; when the dead elements before it outnumber the live ones, and are at least
[`QUEUE_TEMPLATE_MIN_COMPACT`] (8), one RemoveRange moves the live ones down, so taking the front is amortised O(1)
and the queue stays one array in order.  It isn't a ring: no code found pushes at the front, and a ring's contents
wrap past the end of its memory, which an array's growth doesn't know to move.  It has no maximum; a bounded history
drops its front at the caller, which knows what dropping an element costs (UndoStack, the IDE's navigation history
and recent edits, LogiCim's navigation history, the HCP65 debug port's events).  Those bounded histories use the
queue though they gain no speed from it: each says what it is.  A new element gets its virtual function table but
isn't zeroed.

[`BinaryHeapPush`] and [`BinaryHeapPop`] keep a min-heap in a [`CArrayTemplate`]: the array is the heap's only
state.

[`CUnionFindBase`]`<SIZE>` ([`CUnionFind`], [`CUnionFindLarge`]) is a parent array with path halving.
[`CUnionFindBase::Join`] makes the lower root the other's parent, so a set's root is its lowest element (as KiCad's
netlist and the mesh charts want); [`CUnionFindBase::JoinToFirst`] keeps the first element's root, as LogiCim's
circuit wiring needs, since which node is a root decides the net numbers and the order of the traces made.

[`CArrayBit::CountSet`], [`CArrayBit::CountClear`], [`CArrayBit::FindSet`] and [`CArrayBit::FindClear`] use the bit
scans in [`IntegerHelper.h`] ([`CountBits`], [`FindNextSetBitLarge`]) rather than a Get per bit.

## Red-black tree

[`CRedBlackTree`] is Logicim's RedBlackTree ported: fixed size elements, smallest key first, each element holding
its own key at an offset and compared by a [`DataCompare`].  Keys are unique.  [`CRedBlackTreeTemplate`]`<M>` types
it.  MicroprocessorLib's timeline keeps its events in one ([`CSimultaneousEventsTree`]).

The nodes are in a [`CFreeList`], each element's data after its [`SRedBlackNode`], and an element stays at its
address until it is removed.  Logicim removed a node with two children by copying its successor's object into it and
swapped objects while rebalancing; here the successor's node is moved into the removed node's place instead
([`CRedBlackTree::RemoveNode`]), so no element moves.  So removing an element other than the one being iterated
doesn't disturb an iteration.  Adding keeps Logicim's trinode [`CRedBlackTree::FixDoubleRed`]; removing is the
textbook (CLRS) fix-up rather than Logicim's double black bubbling.  The checker is [`CRedBlackTree::IsValid`]:
[`Validate`] is a BaseLib macro.

## Trees

[`CTreeTemplate`]`<M>` is a tree in the plain sense: a hierarchy of elements, each with any number of children in
an order.  Nothing in it is found by a key; the red-black tree and the index tree are the trees that search.  Its
header says never to use it, and only its tests and [`CTreeBlock`] do.

Each element is one allocation, an [`STNode`] and then the element.  The node has three pointers: to its first
child, to its next sibling and to its parent.  So an element's children are a singly linked list, and counting them
or finding a child by its number walks that list.

- An element is inserted as the root, as the first or last child of an element, at a child number, or at a path.
- A path is the child number to take at each level from the root ([`CTreeTemplate::GetPathTo`],
  [`CTreeTemplate::TraversePath`]).  A path is at most [`MAX_TREE_DEPTH`] (1,024) levels.
- A walk is [`CTreeTemplate::StartTraversal`] and then [`CTreeTemplate::TraverseFrom`] until NULL: depth first, an
  element before its children, the children in their order.  It keeps the depth it is at in the tree's own field,
  so a tree has one walk at a time.
- [`CTreeTemplate::Detach`] takes one element out and puts its children in its place;
  [`CTreeTemplate::DetachTree`] takes an element and everything under it into another tree.
- A Write puts each element's path before its bytes, and a Read inserts each at its path.

[`CTreeBlock`] is the tree of `#!text void` with a size before each node ([`STUNode`]), so that each element has
its own size.  It has its own forms of the calls that allocate and free, which hide the template's; none is
virtual, so a [`CTreeBlock`] must be used as one and never through a pointer to the template.

## Collections for several threads

No collection locks anything itself.  Two wrap one with a mutex that every call takes:

- A [`CSafeArrayBlock`] is a [`CArrayBlock`].  It hands out no pointers into the array: [`CSafeArrayBlock::Get`],
  [`CSafeArrayBlock::Pop`] and [`CSafeArrayBlock::Tail`] copy the element to memory of the caller's while the mutex
  is held, since another thread's Add may move the array straight after.
- A [`CSafeLinkedListBlock`] is a [`CLinkedListBlock`].  Its nodes don't move, so it returns pointers to them as
  the list does.  The mutex covers each call and not the element: two threads that use one element, or one that
  walks the list while another removes from it, must agree between themselves.

In both the lock is for one call.  Two calls that belong together, a search and then a removal, aren't one step.

## Sorting, searching and hashing

An array sorts itself: [`CArrayBlockBase::QuickSort`], [`CArrayBlockBase::TimSort`] and
[`CArrayBlockBase::BubbleSort`] take a [`DataCompare`], a function that orders two elements.  Under them are free
functions that sort any memory, given its start, the size of an element and how many there are.

| Sort | Keeps equal elements in order | Notes |
|---|---|---|
| [`QuickSort`] | no | The usual choice.  It doesn't recurse and allocates nothing: the pivot is the median of three, and runs of four or fewer are left for one insertion sort at the end. |
| [`TimSort`] | yes | A merge sort that looks for runs already in order, so nearly sorted input costs few compares.  It allocates up to half the array for its merges; fewer than 32 elements are sorted in place by a binary insertion sort. |
| [`BubbleSort`] | yes | For a handful of elements. |

The first two have a second form whose compare is given a pointer of the caller's as well
([`DataCompareContext`]).  It is for an order the two elements don't hold between them: indices sorted by another
array's values, offsets by the text they point into.  The quick sort is one source compiled twice for the two
forms.

A sorted array is searched with [`CArrayBlockBase::FindInSorted`], a binary search that also says where a value
that isn't there would go, and added to with [`CArrayBlockBase::InsertIntoSorted`].  [`CArrayBlockSorted`] is an
array that keeps itself sorted.

[`FNVHash.h`] is the hash for bytes: FNV-1a, 32 and 64 bit ([`FNVHash32`], [`FNVHash64`]).  The same bytes give the
same hash in every build, so a hash can be written to a file.  A hash can be carried on: bytes hashed in pieces, each
call given the hash so far, hash as they would all together.  The first is started from [`FNV_HASH32_START`] or
[`FNV_HASH64_START`], which a call given no hash uses.  [`FNVMix64`] mixes a whole word in at one step, for a key made
of pointers or numbers.  The hash maps' own hashing is [`SHashOf`]'s ( [Templates](#templates)).

## Iterating and saving

How each family is walked, what a change during the walk does, and whether it has a Write and a Read:

| Family | Walked by | A change during the walk | Write and Read |
|---|---|---|---|
| Arrays | An index | The index stays good and a pointer to an element doesn't.  A remove moves later elements down, so the walk steps over one unless it stays at the index. | [`CArrayBlockBase::Write`]: the elements' bytes.  [`CArrayChars`] and [`CArrayBit`] have their own.  None for the embedded, 2D, sparse and dense arrays. |
| Arrays of objects | An index | As arrays | [`WriteRecords`], [`ReadRecords`]: each element's own Write and Read. |
| Lists | An index | Elements stay; a remove shifts the indexes after it. | None |
| Linked lists | A pointer to an element | Safe, but fetch the next element before removing the one the walk is at. | [`CLinkedListBlock`], [`CLinkedListTemplate`], [`CLinkedListBlockAligned`].  None for [`CLinkedList`]. |
| Sorted maps and sets | [`SMapIterator`], [`SSetBlockIterator`]: an array and an index in it | A Put or Remove moves entries within an array, and a merge moves them between arrays, so the walk may skip or repeat entries.  Change nothing during a walk. | [`CMapBlock`], the string maps, [`CSetBlock`], [`CSetString`] |
| Hash maps and sets | An index, in the order added | A Put leaves the indexes as they were.  A Remove moves the last entry into the removed one's place. | [`CHashBlockBase::Write`] |
| Index classes and the index tree | The iterators of [Walking the tree](#walking-the-tree) | Safe with the iterator that keeps the key; not with the one that keeps a node. | [`CIndexBlock`], [`CIndexTreeMemory`] |
| Red-black tree | [`SRedBlackTreeIterator`], smallest key first | Removing an element other than the one the walk is at is safe. | None |
| [`CTreeTemplate`] | A pointer to an element | Not safe | [`CTreeTemplate::WriteTreeTemplate`], [`CTreeBlock::WriteTreeUnknown`] |
| Queue, heap, union-find | An index | As arrays | None |

The files have these things in common ([Files](files.md) has the readers and writers):

- A collection's Write starts with the name of its [`CMallocator`], and its Read makes the collection with the
  allocator of that name.  So Read is called on an object that Init hasn't been called on: it initialises it.
- Counts and sizes are written as four bytes whatever the build, and headers in a layout with four byte pointers,
  so a file written by a 64 bit build is read by a 32 bit one.
- An array's elements, a linked list template's and a typed map's keys and values are written as their bytes in
  memory.  An element that holds a pointer, or whose layout differs between builds, needs more: a [`CDataIO`]
  given to a map or an index is called to write and read each value, and [`WriteRecords`] calls each element's
  Write.
- A sorted map's Write merges its holding arrays first and writes the entries in the keys' order, and its Read
  takes them in that order without sorting.  A Read must be given the compare the map was written with: the file
  doesn't say which it was.
- An index tree's Write says its key direction, its maximum sizes and its data orderer's name, then each key and its
  data.  Its Read puts each key again, so the nodes are built as they were.

A Read that fails part of the way leaves the collection initialised with what was read so far; the caller kills it.

## Tests

TestBaseLib tests each family in files of its own, named for the class: `TestArrayBlock.cpp`, `TestMapBlock.cpp`,
`TestHashMap.cpp`, `TestIndexTreeMemory.cpp`, `TestRedBlackTree.cpp`, `TestQueue.cpp` and the rest.  Two test what
several classes share: `TestArrayGrowFails.cpp` an array that can't grow, and `TestSorting.cpp` the three sorts.
HCP65's TestBaseLib65 compiles TestBaseLib's tests for the 65C64 and the W65C816.

## Plans

The array templates' plan, [`ArrayTemplatesPlan.txt`], is finished and kept only as the record a test cites;
the hash map's, the queue's, the array grow fix's, the union-find's and the bit scans' is `HashMapPlan.txt`, in
the history up to CommonLibraries dbc0e9d8f.

## Not done

These are faults.  Those marked tested were seen in a test program, in a debug build on the host; the others are read
from the code.  Each is said in full in its class's description.

Reading a file:

- **A saved index tree with a key of more than 1,024 bytes crashes when it is read** (tested with 2,000).
  [`CIndexTreeMemory::ReadElement`] reads the key into 1,024 bytes on the stack and doesn't check the length, though
  Put takes keys up to [`MAX_KEY_SIZE`].  A file made to do harm can write what it likes past the end.
- **[`CTreeTemplate::ReadTreeTemplate`], [`CArrayBit::Read`] and [`CArrayBlockBase::Read`] trust the counts in the
  file** as well, so a damaged file, or one made to do harm, makes them read or write outside their memory.  None of
  the collections should be read from a file that isn't trusted.
- [`CIndexTreeMemory::Read`] returns true for a file whose settings can't be read, an empty one among them, and
  leaves the tree uninitialised.
- [`CMapBlock::Read`] with no compare given makes a map that can be walked and nothing else: a look-up reads the
  keys' bytes as addresses.

Changing a collection:

- **[`CArrayDenseTemplate::RemoveAt`] breaks the tree**: a node it moves up keeps its pointer to the freed parent.
  After three adds and a removal of the first element, the next add never returned (tested).  Only its test uses the
  class.
- **[`CArrayBlockBase::RemoveAt`] given several indexes and told not to keep the order never ends**, and crashed
  (tested).  Nothing calls it that way.
- [`CArrayBlockBase::InsertNumAt`] past the last element, but within the memory the array has, moves a huge number of
  bytes.
- [`CTreeTemplate`]'s removals of the root, and of an element with children, leave pointers to freed memory or free
  through a tree that was never initialised.
- [`CIndexTreeMemory::Put`] of data of no bytes returns NULL but counts a key, and leaves its nodes.
- [`CIndexTreeMemory::ReInit`] of a tree that owns its orderer or its allocator goes on using them after freeing
  them.

What isn't finished:

- [`CIndexTemplateTemplate`] is a start only.
- [`CMapIndexAccess::CreateIterator`] returns NULL: there is no iterator over a map through that class.
- [`CArrayTemplateEmbedded`]'s Write and Read are empty and return false.
- The sparse array's rebalancing goes by depths that are wrong for a node with one child, so it doesn't stay
  shallow.

And what was looked at and left:

- [`BinarySearch`] ([`BinarySearch.h`]), a binary search over elements fetched one at a time by a function, has no
  caller but one of the compiler's test programs: the arrays have their own.
- Left as they are on purpose: StandardLib's CPointerLocations (a multimap: a key with many values, iterated by
  key); MapUnknownUnknown (keys compared by content); InputLib's device copy maps; SFTWriter's map; VRMLReader and
  ImageCombiner (small, not hot); UndoLog (it removes from anywhere, which a queue doesn't); and
  ObjectsRemovalContext (an embedded array that doesn't allocate).
- Sorted maps iterated by key or ID (the Codabase's records, the profiler, PropertiesFile, ChunkFile) stay sorted:
  their order may be what their output relies on.
- No ring buffer or deque that pushes at the front, until something needs one; no Write and Read for the queue.
- No AND, OR or XOR of two bit arrays: nothing was found that needs them.
- The hash maps have no CMapAccess-style family (PutIntInt and the rest), and no multimap mode.
