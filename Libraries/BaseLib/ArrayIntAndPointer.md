## [`CArrayIntAndPointer`]

An array of pointers, each kept with a number of its user's choosing.  It is a [`CArrayTemplate`] of
[`SIntAndPointer`], and adds functions that take and hand back the pointer and the number apart, so its users don't
fill in the struct themselves.  It owns neither what the pointers point at nor anything the numbers name: Kill, the
base class's, frees only the array.

[`SIntAndPointer`] calls the number a type (uiType), but it is whatever the user needs beside the pointer:

- [`CCSVFileImmutable`] keeps each row it has read (mapsCSVRows) with the row's position in the file.
- [`CLogFile`] gathers the write commands that touch a range of a file, each with its index among the commands.
- InputLib gathers the source descriptions of a device ([`CInputDeviceDesc::GetSources`]) with AddIfUnique, all with
  the number -1.

Its Add, Get, Set, Remove, InsertIntoSorted, FindInSorted and BinarySearch hide the base class's of those names;
none is virtual, so through a [`CArrayTemplate`] pointer the base's are called.  The base's other functions
(NumElements, RemoveAt, Copy, QuickSort) are used as they are, on whole elements.

The sorted functions (InsertIntoSorted, FindInSorted, BinarySearch) keep the array in the order of what the
pointers point at.  Their compare function is handed the two pointers themselves, the one looked for first, not
pointers to elements as [`CArrayBlockBase::FindInSorted`]'s is.  Nothing outside the class calls them.

### [`CArrayIntAndPointer::Add`]

Adds an element at the end holding pvData and uiType.

- Returns: false if the array couldn't grow, when nothing is added.

### [`CArrayIntAndPointer::AddIfUnique`]

Adds pvData and uiType at the end unless an element already holds both: the same pointer and the same number.  It
looks at every element in turn.

- Returns: false if it had to be added and the array couldn't grow.

### [`CArrayIntAndPointer::Get`]

Copies the pointer and the number of the element at uiIndex into ppvData and puiType.  Past the end it leaves both as
they were.  Neither may be NULL.

- Returns: false if uiIndex is past the end.

### [`CArrayIntAndPointer::GetPtr`]

Returns the pointer of the element at uiIndex.  The index isn't checked: past the end it reads outside the array.

### [`CArrayIntAndPointer::SafeGetPtr`]

Returns the pointer of the element at uiIndex, or NULL past the end, which is also what an element holding NULL
returns.

### [`CArrayIntAndPointer::GetType`]

Returns the number of the element at uiIndex.  The index isn't checked: past the end it reads outside the array.

### [`CArrayIntAndPointer::Set`]

Replaces the pointer and the number of the element at uiIndex.  The index isn't checked: past the end it writes
outside the array.

### [`CArrayIntAndPointer::Remove`]

Removes the first element whose pointer is pv, moving the elements after it down; it does nothing if there is none.  It
compares the pointers only, never what they point at, and ignores the numbers.  Only TestBaseLib calls it.

### [`CArrayIntAndPointer::InsertIntoSorted`]

Inserts an element holding pvElement and uiType where FindInSorted says it belongs, so an array added to only this
way stays in order.  It never overwrites: if an element that compares equal is already there the new one is
inserted before it, and the array then holds both.  Nothing calls it.

- `fCompare`: compares two of the pointers (pvElement first), not two elements.
- `pvElement`: the pointer to insert.
- `uiType`: the number kept with it.
- Returns: the pointer of the equal element that was already there; NULL if there was none.  It doesn't say whether the
  array could grow; if it couldn't, nothing is inserted.

### [`CArrayIntAndPointer::FindInSorted`]

Looks for an element whose pointer compares equal to pvElement, by BinarySearch over the whole array.  The array
must be in fCompare's order.

- `pvElement`: the pointer looked for.
- `fCompare`: compares two of the pointers (pvElement first), not two elements.
- `piIndex`: set to the equal element's index, or to where pvElement would be inserted to keep the order (0 in an
  empty array).
- Returns: whether an equal element was found.

### [`CArrayIntAndPointer::BinarySearch`]

Searches the elements from iLeft to iRight, both included, for one whose pointer compares equal to pvData, halving
the range each time.  The elements must be in fCompare's order.  FindInSorted calls it with the whole array; the
array must not be empty, since iRight is the last index.

- `pvData`: the pointer looked for.
- `iLeft`: the first index of the range.
- `iRight`: the last index of the range.
- `fCompare`: compares two of the pointers (pvData first), not two elements.
- `piIndex`: set to the equal element's index, or to where pvData would be inserted.
- Returns: whether an equal element was found.
