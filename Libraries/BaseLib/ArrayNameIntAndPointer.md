## [`CArrayNameIntAndPointer`]

An array of pointers, each kept with a number and a name.  It is a [`CArrayTemplate`] of [`SNameIntAndPointer`], an
[`SIntAndPointer`] with a name pointer after it, and adds functions that take and hand back the three apart and that
look an element up by its name.  It copies nothing and owns nothing but the array: the names and what the pointers
point at are the user's to allocate and free, and must outlast their elements.

Its one user is [`CMarkupTag`], which keeps a tag's attributes in one (mcAttributes): the pointer is the attribute's
value (a string, a [`CNumber`], a bool or NULL), the number says which ([`PT_char8Pointer`], [`PT_Number`],
[`PT_bool`], [`PT_void`]), and the name is the attribute's, NULL for one that has none.  CMarkupTag allocates the
names and values with its own mallocator and frees them itself in its Kill.

Its Add, Get and Set hide the base class's of those names; none is virtual.  Elements are found by name with a
compare of each in turn, so it suits a handful of elements, not a map's worth.

### [`CArrayNameIntAndPointer::Add`]

Adds an element at the end holding pvData, uiType and szName.  The name's pointer is kept, not its text.  It doesn't
check that the array grew: with no memory it writes through a NULL pointer.

### [`CArrayNameIntAndPointer::Get`]

Copies the pointer, the number and the name of the element at iElementPos into ppvData, puiType and pszName.  Any of
the three may be NULL, for a part that isn't wanted.  Past the end it leaves them as they were.

- Returns: false if iElementPos is past the end.

### [`CArrayNameIntAndPointer::GetPtr`]

Returns an element's pointer.  GetPtr(iElementPos) returns that of the element at the index, or NULL past the end;
GetPtr(szName) that of the first element with the name (GetWithName), or NULL if none has it.  An element that
holds NULL returns NULL too.  Nothing calls either.

### [`CArrayNameIntAndPointer::GetType`]

Returns the number of the element at iElementPos, or [`ARRAY_ELEMENT_NOT_FOUND`] cut to a uint (all bits set) past
the end.  Nothing calls it.

### [`CArrayNameIntAndPointer::GetName`]

Returns the name of the element at uiIndex, or NULL past the end, which is also what an element with no name
returns.  Nothing calls it.

### [`CArrayNameIntAndPointer::GetWithName`]

Returns the first element whose name is szName, comparing each in turn with [`StringCompare`], case counted.  A
NULL szName finds the first element that has no name.

- Returns: the element, in the array, so until the array next changes; NULL if no element has the name.

### [`CArrayNameIntAndPointer::Set`]

Replaces the pointer, the number and the name of the element at iElementPos.  Past the end it does nothing.
Nothing calls it.

### [`CArrayNameIntAndPointer::RemoveWithData`]

Removes the first element whose pointer has the same bytes as the pointer-sized value pv points at, moving the
elements after it down; it does nothing if there is none.  This is a trap: pv is not the pointer to remove but the
address of one, because it is passed to [`CArrayBlockBase::FindWithKey`] as an element to match the first field
of.  Given the pointer that was added, it compares the first bytes of what that points at with each element's
pointer.  Nothing calls it.
