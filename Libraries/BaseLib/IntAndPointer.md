## [`SIntAndPointer`]

A pointer and a number saying what it points at.  It is the element of [`CArrayIntAndPointer`], an array of
pointers to things of different types, and the value of [`CMapStringIntAndPointer`].  The struct has no functions:
the collections fill it and read it.

### [`SIntAndPointer::pvData`]

The pointer.  The struct doesn't own what it points at.  [`CArrayIntAndPointer::Remove`] finds an element by comparing
this field alone; [`CArrayIntAndPointer::AddIfUnique`] compares the type number as well.

### [`SIntAndPointer::uiType`]

What pvData points at, as a number of the holder's choosing: it needn't be a type registered anywhere (an
[`EPrimitiveType`], say), and nothing in the struct or its collections reads a meaning into it.
[`CArrayIntAndPointer::AddIfUnique`] only compares it.

## [`SNameIntAndPointer`]

An SIntAndPointer with a name.  It is the element of [`CArrayNameIntAndPointer`], which keeps each pointer with its
type number and a name to find it by.

### [`SNameIntAndPointer::szName`]

The element's name.  The struct holds only the pointer: whether the text is copied or the caller's is for the
collection that fills it to say.
