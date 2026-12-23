## [`CArrayTemplateEmbeddedPrimitive`]

A CArrayTemplateEmbedded of numbers: added, found and sorted by value.  It is a [`CArrayTemplateEmbedded`]`<M, I>`,
which keeps up to I elements in the object itself and moves them to an allocated array past that, for an M that is a
number or anything else passed by value and compared with `==`, `<` and `>`.  Where the base takes and returns
pointers to elements and compares their bytes, this class takes and returns the values.  It adds no fields, and is
initialised and killed by the base's Init and Kill.

[`CArrayEmbeddedInt`] is one of four ints, and the only one made outside the tests: SupportLib's meshes keep a
corner's faces and edges and a polygon's faces in it, and its tiles their cel types.  Its members are those of the
allocated array of numbers, [`CArrayTemplatePrimitiveBase`], all but InsertInOrder, written again for the embedded
one.

Its Add, InsertAt, QuickSort, BubbleSort, Find, Swap, Pop and Push hide the base's functions of those names: called on
this class they take values, and the base's forms that take a pointer or a compare function must be named with the
base class.  The sorts compare with [`ComparePrimitive`], the one-parameter template in [`ArrayTemplatePrimitive.h`];
the two-parameter one this header declares is never used.

The index operator returns the value at an index as GetValue does: a copy, so it can't be assigned through.  It,
GetValue, SetValue and Swap don't check their indexes: an index past the end reads or writes through the NULL the
base's Get returns.

The class names the base's muiUsedElements with a `using` declaration, and then never uses it.

AddRemap and RemoveRemap treat the array as a table from a position to a number in which -1 means no number.  Nothing
in BaseLib or its tests calls them, AddList, SetArrayValues, SafeGetValue, AddIfUnique, Swap, Pop or Push.

### [`CArrayTemplateEmbeddedPrimitive::GetValue`]

Returns the value at iIndex.  It doesn't check the index.

### [`CArrayTemplateEmbeddedPrimitive::SafeGetValue`]

Returns the value at iIndex, or iNotFound if iIndex is the count or more.

### [`CArrayTemplateEmbeddedPrimitive::SetValue`]

Sets the element at iIndex to iElement.  It doesn't check the index.

### [`CArrayTemplateEmbeddedPrimitive::Add`]

Add(iElement) adds the value at the end.  Add(paElements, iNumElements) adds iNumElements values from paElements, in
order, one at a time.

### [`CArrayTemplateEmbeddedPrimitive::InsertAt`]

Inserts iElement at iIndex, moving the elements from there on up by one.  An iIndex past the end inserts nothing.

### [`CArrayTemplateEmbeddedPrimitive::SetArrayValues`]

SetArrayValues(iValue) sets every element to iValue.  SetArrayValues(iStart, iIncrement) sets the first to iStart and
each one after to the one before plus iIncrement.  Neither changes the count.

### [`CArrayTemplateEmbeddedPrimitive::QuickSort`]

Sorts the values into ascending order with [`CArrayTemplateEmbedded::QuickSort`].

### [`CArrayTemplateEmbeddedPrimitive::BubbleSort`]

Sorts the values into ascending order with [`CArrayTemplateEmbedded::BubbleSort`].

### [`CArrayTemplateEmbeddedPrimitive::Find`]

Looks for the first element equal to iValue, from the start.

- Returns: its index, or [`ARRAY_ELEMENT_NOT_FOUND`].

### [`CArrayTemplateEmbeddedPrimitive::AddIfUnique`]

Adds iValue at the end unless an element already equals it.

- Returns: the index of the element that already equals it; [`ARRAY_ELEMENT_NOT_FOUND`] if it was added, not the new
  element's index.

### [`CArrayTemplateEmbeddedPrimitive::Swap`]

Swaps the values at iIndex1 and iIndex2.  It doesn't check the indexes.

### [`CArrayTemplateEmbeddedPrimitive::InsertIntoSorted`]

Inserts iElement where it belongs in an array that is in ascending order, found by a binary search
([`CArrayTemplateEmbedded::FindInSorted`]).

- `bOverwriteExisting`: what to do when an element already equals iElement: true sets that element to iElement, which
  changes nothing a reader of the values can see; false inserts another beside it.

### [`CArrayTemplateEmbeddedPrimitive::RemoveFromSorted`]

Removes one element equal to iElement from an array that is in ascending order, found by a binary search.

- Returns: false if no element equals it.

### [`CArrayTemplateEmbeddedPrimitive::RemoveDuplicatesFromSorted`]

Keeps the first of each run of equal neighbours and removes the rest, moving the kept values down and then cutting the
count ([`CArrayTemplateEmbedded::Resize`], which moves them back into the object if they fit).  In a sorted array that
leaves each value once.

- Returns: whether anything was removed.

### [`CArrayTemplateEmbeddedPrimitive::MakeUnique`]

Sorts the values and removes the duplicates (QuickSort, then RemoveDuplicatesFromSorted), leaving each value once in
ascending order.

### [`CArrayTemplateEmbeddedPrimitive::Intersect`]

Adds to this array every value of pcArray1 that pcArray2 also holds, in pcArray1's order.  It doesn't empty this array
first, and it compares each value of one with each of the other.  A value pcArray1 holds twice is added twice: the
header's comment says both arrays are taken to hold each value once.

### [`CArrayTemplateEmbeddedPrimitive::IsSorted`]

Whether no element is less than the one before it.  An array of one or none is sorted.

### [`CArrayTemplateEmbeddedPrimitive::FindFinalContiguousInSorted`]

Finds where the run 0, 1, 2 and so on from the start ends: the last index whose element equals its own index, every
one before it doing so too.  In an array of ids in ascending order that is the last id before the first gap;
[`CArrayEmbeddedInt::FindUnusedInSorted`] returns the gap itself.

- Returns: that index; [`ARRAY_ELEMENT_NOT_FOUND`] if the array is empty or its first element isn't 0.

### [`CArrayTemplateEmbeddedPrimitive::Pop`]

Removes the last element and returns its value.

- Returns: the value; 0 if the array was empty.

### [`CArrayTemplateEmbeddedPrimitive::Push`]

Adds iElement at the end, as Add does.

### [`CArrayTemplateEmbeddedPrimitive::AddRemap`]

Sets position iElementPos of a table to iRemapNum.  If the array is that long it sets the element.  Otherwise it adds
elements up to that position, each [`MAX_SIZE`] converted to M (-1 for a signed M, all bits set for an unsigned one),
and then adds iRemapNum.

### [`CArrayTemplateEmbeddedPrimitive::RemoveRemap`]

Sets position iElementPos to -1, if the array is that long, and then cuts every -1 off the end of the array.

This is a bug for an M that is unsigned and narrower than an int (uint8, uint16): the -1 it stores becomes 255 or
65535, which never compares equal to -1, so nothing is ever cut off.  With a signed M, or an unsigned one as wide as
an int or wider, it works.

### [`CArrayTemplateEmbeddedPrimitive::AddList`]

Adds the values given after iStop, in order, until it meets one equal to iStop: AddList(-1, 5, 3, 9, -1) adds 5, 3 and
9.  The list must end with the stop value.

It reads each argument as an M (`#!text va_arg`).  That is only right for an M the compiler passes unchanged
through `...`: an int or wider, or a double.  For a char, a short, a bool or a float it reads the wrong bytes.

- `iStop`: the value that ends the list; it isn't added.
