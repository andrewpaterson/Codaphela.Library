## [`CArrayTemplateEmbeddedPtr`]

Pointers to M: up to I held inside the object, and an array past that.  It is [`CArrayTemplateEmbedded`]`<M*, I>`,
which keeps its first I elements in the object itself and allocates nothing until one more is added; then it moves
them all into a [`CArrayTemplate`] that takes the same room.  This class adds calls that take and give the pointers
themselves rather than pointers to them.  It doesn't own what the pointers point to: Kill frees only the array.

It is for lists that are usually short and are held by many objects.  [`CObject`] lists the objects embedded in it,
[`CEmbeddedObject`] the objects and collections that point to it, [`CThread`] its state notifiers, and the
processors' bus cycles ([`C65C64BusCycle`], [`CW65BusCycle`]) the operations that can skip them.  JavaParserLib's
syntax tree keeps its children's lists in them, and StandardLib names two in [`ObjectPointerArrays.h`].

Its own Add hides the base's Add with no argument and Add of an M**: from this class only a pointer can be added.

### [`CArrayTemplateEmbeddedPtr::Init`]

Initialises the array empty, its elements inside the object.

### [`CArrayTemplateEmbeddedPtr::Kill`]

Frees the array if the pointers had moved into one.  What they point to is left alone.

### [`CArrayTemplateEmbeddedPtr::Add`]

Adds pv at the end, moving the pointers into an array if the object's own room is full.  If that array can't grow,
it writes through NULL.

### [`CArrayTemplateEmbeddedPtr::GetPtr`]

Returns the pointer at iIndex.  iIndex isn't checked: past the end the base's Get gives NULL, which this reads
through.

### [`CArrayTemplateEmbeddedPtr::Get`]

Gets the pointer at iIndex.  With pv it copies the pointer there; without, it returns where the pointer is kept.

- `iIndex`: the pointer's index.
- `pv`: set to the pointer; left as it was past the end.
- Returns: whether iIndex was in the array (with pv); where the pointer is kept, or NULL past the end (without).

### [`CArrayTemplateEmbeddedPtr::HeadPtr`]

Returns the first pointer, or NULL if the array is empty.  Nothing calls it.

### [`CArrayTemplateEmbeddedPtr::TailPtr`]

Returns the last pointer, or NULL if the array is empty.  Nothing calls it.

### [`CArrayTemplateEmbeddedPtr::QuickSort`]

Sorts the pointers by their addresses ([`ComparePtrPtr`]), lowest first.

### [`CArrayTemplateEmbeddedPtr::Find`]

Finds pv among the pointers, comparing addresses.

- Returns: its first index, or [`ARRAY_ELEMENT_NOT_FOUND`].

### [`CArrayTemplateEmbeddedPtr::Push`]

Adds pv at the end, as Add does.  Nothing calls it.

### [`CArrayTemplateEmbeddedPtr::Pop`]

Removes the last pointer.

- Returns: the pointer removed, or NULL if the array was empty.
