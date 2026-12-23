## [`CArrayTemplatePrimitiveBase`]

An array of numbers, which it adds, finds, sorts and compares by value.  M is a type that is copied by assignment
and compared with ==, < and >: an integer, a float, an enum.  The class derives from TEMPLATE, an array of M, and
adds members that take and return an M itself where the array's own take and return a pointer to one, and that
compare elements as numbers where the block's compare bytes or need a compare function.

It is written once for both sizes of array.  [`CArrayTemplatePrimitive`]`<M>` is it over [`CArrayTemplate`]`<M>`,
counted in [`size`], and [`CArrayLargeTemplatePrimitive`]`<M>` is it over [`CArrayLargeTemplate`]`<M>`, counted in
[`lsize`]; a Count here is TEMPLATE's.  The arrays named for a type derive from those: [`CArrayInt`],
[`CArrayUint8`], [`CArraySize`], [`CArrayFloat32`] and the rest, and [`CArrayChar`] through [`CArrayCharBase`].

The order its sorted members use is [`ComparePrimitive`]`<M>`, a function template this header declares: it compares
two M with < and >, smallest first.  QuickSort and BubbleSort with no argument sort by it, and InsertIntoSorted,
RemoveFromSorted and the other "sorted" members need the array to be in that order already.

Several members here have the name of a member of the array and hide it.  Add, InsertAt, Find, AddIfUnique, Pop
and Push take or return a value; a call that passes a pointer still reaches the array's own Add and InsertAt, and
the header names QuickSort, FindInSorted, Resize and SetUsedElements with `using` so the array's forms stay
callable too.  IsSorted and BubbleSort with a compare function are hidden, and are called through the array's
class ([`CArrayBlockBase::IsSorted`]).

Members that add an element by value don't report an array that couldn't grow: Add with one value writes it
through NULL, and the others do nothing.

### [`CArrayTemplatePrimitiveBase::GetValue`]

Returns the number in element iIndex.  It doesn't check iIndex.

`#!text operator[]` returns the same number.  It returns a copy, not a reference, so it can't be assigned to
(SetValue changes an element), and it hides the array's own operator, which returns a reference.

### [`CArrayTemplatePrimitiveBase::SafeGetValue`]

Returns the number in element iIndex, or iNotFound if the array holds no such element.

### [`CArrayTemplatePrimitiveBase::SetValue`]

Sets element iIndex to iElement.  It doesn't check iIndex, and never grows the array.

### [`CArrayTemplatePrimitiveBase::Add`]

Adds numbers at the end.

Add(iElement) adds one.  It doesn't check that the array grew: if the memory can't be had, it writes iElement
through NULL.

Add(paElements, iNumElements) adds iNumElements numbers copied from paElements, growing the array once rather than
once for each.  If the array can't grow it adds nothing, and doesn't say so.

### [`CArrayTemplatePrimitiveBase::InsertAt`]

Inserts iElement before element iIndex, moving the elements from there on up by one
([`CArrayBlockBase::InsertAt`], whose guard on the index is described there).  An index equal to the element count
adds at the end.  If the array can't grow it inserts nothing, and doesn't say so.

### [`CArrayTemplatePrimitiveBase::SetArrayValues`]

Sets every element the array holds.  SetArrayValues(iValue) sets them all to iValue;
SetArrayValues(iStart, iIncrement) sets element 0 to iStart and each next one to iIncrement more than the one
before.  It doesn't change how many elements there are: the array is sized first (Resize).

### [`CArrayTemplatePrimitiveBase::QuickSort`]

Sorts the numbers smallest first with the block's quick sort, comparing them with [`ComparePrimitive`].

### [`CArrayTemplatePrimitiveBase::BubbleSort`]

Sorts the numbers smallest first with the block's bubble sort, comparing them with [`ComparePrimitive`].  Only
TestBaseLib calls it.

### [`CArrayTemplatePrimitiveBase::Find`]

Looks from element 0 for the first element equal to iValue.

- Returns: its index, or the size policy's NotFound ([`ARRAY_ELEMENT_NOT_FOUND`] for an array counted in
  [`size`]).

### [`CArrayTemplatePrimitiveBase::AddIfUnique`]

Looks for an element equal to iValue (Find) and, if there is none, adds iValue at the end.  Each call searches the
whole array.

- Returns: the index of the element found; the size policy's NotFound if iValue was added, not the new element's
  index.

### [`CArrayTemplatePrimitiveBase::Swap`]

Swaps the numbers in elements iIndex1 and iIndex2.  It checks neither index.

### [`CArrayTemplatePrimitiveBase::InsertIntoSorted`]

Inserts iElement where it belongs in an array already sorted smallest first, found by a binary search.  If an equal
number is there already, it is left as the only one when bOverwriteExisting is true; otherwise iElement is inserted
beside it, so the array holds both.

### [`CArrayTemplatePrimitiveBase::InsertInOrder`]

Inserts iElement before the first element, from iFirst on, that it goes before, or at the end if there is none.
The order is the caller's: psOrder is any object with an IsBefore(M, M) member, which is called with iElement and
each element in turn.  iElement goes after the elements it isn't before, its equals among them, so numbers inserted
one by one keep the order they were inserted in.  The search is from the start, not a binary search.  LogiCim's
trace connector and its KiCad importer order indices with it, by what each index stands for.

- `psOrder`: the order; its IsBefore(a, b) returns whether a goes before b.
- `iFirst`: the index the search starts at; the elements before it are left alone.

### [`CArrayTemplatePrimitiveBase::RemoveFromSorted`]

Removes one element equal to iElement from an array sorted smallest first, finding it by a binary search and
keeping the order.  Nothing calls it.

- Returns: whether an equal element was found and removed.

### [`CArrayTemplatePrimitiveBase::RemoveDuplicatesFromSorted`]

Removes every element that equals the one before it, so a sorted array is left with one of each number, in order.
It moves the numbers kept down in one pass and then shortens the array.  In an array that isn't sorted it removes
only repeats that are next to each other.

- Returns: whether it removed anything.

### [`CArrayTemplatePrimitiveBase::MakeUnique`]

Sorts the array smallest first (QuickSort) and removes the repeats (RemoveDuplicatesFromSorted), leaving one of each
number.  The order the numbers were in is lost.

### [`CArrayTemplatePrimitiveBase::Intersect`]

Adds to this array every number of pcArray1 that pcArray2 also holds, in pcArray1's order.  It doesn't empty this
array first, and it compares every number of the one with every number of the other.  A number pcArray1 holds twice
is added twice: both arrays are expected to hold each number once.  SupportLib's [`CImageAccessorCreator`] and
image combiner find the channels two images share with it.

### [`CArrayTemplatePrimitiveBase::IsSorted`]

Whether the numbers are in order, smallest first: no element is less than the one before it.  Equal neighbours are
in order.

### [`CArrayTemplatePrimitiveBase::FindFinalContiguousInSorted`]

Finds how far the array counts up from 0 without a gap: the last index whose element equals its own index, every
element before it doing the same.  It is for a sorted array of numbers in use, where the answer is the last one
before the first unused number.  Only TestBaseLib calls it.

- Returns: that index; the size policy's NotFound if the array is empty or element 0 isn't 0.

### [`CArrayTemplatePrimitiveBase::Pop`]

Removes the last element and returns the number that was in it.

- Returns: the number; 0 if the array was empty.

### [`CArrayTemplatePrimitiveBase::Push`]

Adds iElement at the end, as Add with one value does.

### [`CArrayTemplatePrimitiveBase::AddRemap`]

Sets element iElementPos to iRemapNum, first growing the array to reach it if it is past the end.  The elements
added between the old end and iElementPos are filled with the size policy's Max converted to M, which is every bit
set, -1 for a signed integer.  The array is then a table from an index to a number, with -1 for "no entry".
Nothing calls it.

### [`CArrayTemplatePrimitiveBase::RemoveRemap`]

Sets element iElementPos to -1, if the array holds it, and then cuts every element equal to -1 off the end of the
array: the reverse of AddRemap.  For an M that is a float, AddRemap's filler isn't -1, so the two don't agree.
Nothing calls it.

### [`CArrayTemplatePrimitiveBase::AddList`]

Adds each of its arguments after iStop at the end of the array, in order, up to the first that equals iStop, which
isn't added.

This is a trap: it reads each argument as an M, but an argument passed through `...` is widened, a type narrower
than int to an int and a float to a double.  So it is right only for an M that passes through `...` unchanged (an
int, an int64, a pointer); for a narrower type or a float32 the reads are undefined.
[`CArrayCharBase::AddList`] replaces it for char.  Only TestBaseLib calls it.

- `iStop`: the value that ends the list; it must also be passed last, or the reads go past the arguments.

## [`CArrayTemplatePrimitive`]

An array of numbers counted in size: a CArrayTemplate with members by value.  It is
[`CArrayTemplatePrimitiveBase`] over [`CArrayTemplate`]`<M>`, and adds nothing.  It is a class, not a typedef, so it
can be declared ahead.  [`CArrayInt`], [`CArrayUint8`], [`CArraySize`] and the other arrays named for a type derive
from it, and code that wants an array of some other number type declares one directly.

## [`CArrayLargeTemplatePrimitive`]

An array of numbers counted in lsize, to pass 64KB where size is 16 bits.  It is [`CArrayTemplatePrimitiveBase`]
over [`CArrayLargeTemplate`]`<M>`, and adds nothing.  [`CArrayLargeInt`], [`CArrayLargeUint8`] and
[`CArrayLargeUint32`] are typedefs of it: the indices of a mesh's faces and the bytes of decompressed data, which
pass 64KB on the W65C816.
