## [`CPostMalloc`]

Runs a class's default constructor on new memory, when it has work to do.  BaseLib's objects are made by Init, not by
constructors, but a class with virtual functions still needs its constructor run to set its virtual function table.
A collection that allocates its own elements does that with PostMalloc on each new element, and for a class with
nothing to construct, such as a number or a plain struct, the call compiles to nothing.

The class has no fields.  The collections derive from it, so the element type is fixed once: [`CArrayTemplateBase`],
[`CArrayTemplateEmbedded`], [`CListTemplate`], [`CLinkedListTemplate`], [`CTreeTemplate`] and [`CHashMapTemplate`].
[`CMarkup`] and [`CFiles`] make one as a local variable for each object they allocate.

Whether there is work to do is [`IsTriviallyDefaultConstructible`], a compiler intrinsic: false for a class with a
virtual function table or a default constructor that does anything, which includes a field with an initialiser.
PostMalloc doesn't zero the memory first, where the header's other two functions do: [`NewMalloc`] allocates an
object with `#!text malloc`, zeroes it and constructs it, and [`New`] zeroes and constructs memory it is given.

### [`CPostMalloc::PostMalloc`]

Constructs objects in memory already allocated, with placement new and the default constructor, and returns pv.  A
NULL pv is passed back and nothing is constructed.

PostMalloc(pv) constructs one Class at pv, if Class has anything to construct.  PostMalloc(pv, iNumElements, iStride)
constructs iNumElements of them, each iStride bytes after the one before; [`CArrayTemplateBase::InsertNumAt`] calls it
for the elements it inserts.

The other two forms are templates, given a pointer to a class derived from Class.  PostMalloc(pv) constructs one
object of the derived class, if that class has anything to construct; StandardLib's [`CClass`] makes each field's
own class this way.  PostMalloc(pv, iNumElements, iStride) constructs that many of the derived class, but only if
Class has anything to construct: it asks RequiresVirtualFunctionTable, which is about Class, where the one object
form asks about the derived class.  Nothing calls this form.

- `pv`: the memory, already allocated; it isn't zeroed here.
- `iStride`: the bytes from one element to the next.
- Returns: pv, as a pointer to Class.

### [`CPostMalloc::RequiresVirtualFunctionTable`]

Whether Class has anything to construct: it isn't trivially default constructible.  Despite the name that is true
for any default constructor that does something, not only for a virtual function table.
