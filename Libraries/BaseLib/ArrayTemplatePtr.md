## [`CArrayTemplatePtr`]

An array of pointers to things owned elsewhere, which killing it doesn't free.  It is [`CArrayTemplate`]`<M*>`: each
element is an M*, kept in the array's one block, and the M it points at belongs to whoever made it.  Kill frees the
block of pointers and nothing they point at; code that owns the objects kills and frees each before killing the
array.  It is the libraries' usual array of pointers: [`CIndexTreeRecursor`] keeps the nodes above the one it is at
in one, and [`CCalculator::BuildExpression`] reads its expression's objects from one.

What it adds to the array is members that take and return the pointer itself, where the array's own take and
return a pointer to the element, so an M**:

- Add, Push, SetPtr, GetPtr, SafeGetPtr, Pop and Find work with an M*.
- Get with one argument still returns the address of the element in the block, an M**, which lasts only until the
  array next grows or shrinks.
- The sorts without an argument put the pointers in the order of their addresses, lowest first
  ([`ComparePtrPtr`]).  That order means nothing by itself, but it lets RemoveArrayFromSorted find pointers by a
  binary search.  The sorts with a [`DataCompare`] are the array's own: the function is given pointers to two
  elements, so two M**, and must look through them to compare the objects.

An index and a count are a [`size`]: there is no large form.  The members it doesn't wrap (NumElements, RemoveAt,
InsertAt and the rest) are [`CArrayTemplateBase`]'s and [`CArrayBlockBase`]'s as they are.  A NULL pointer can be
an element; SafeGetPtr and Pop then can't tell it from "no such element".

[`CArrayTemplateEmbeddedPtr`] is the form that holds its first few pointers inside the object.

### [`CArrayTemplatePtr::Init`]

Initialises the array empty, with no block yet, for elements the size of a pointer.  Without pcMalloc the block
comes from [`gcSystemAllocator`].

- `iChunkSize`: how many pointers the array first grows by; 1 if not given.

### [`CArrayTemplatePtr::Kill`]

Frees the block of pointers.  It frees nothing the pointers point at.

### [`CArrayTemplatePtr::Add`]

Adds the pointer pv at the end, growing the block if it is full.  It doesn't check that the array grew: if the
memory can't be had, it writes pv through NULL.

### [`CArrayTemplatePtr::Get`]

Reads element iIndex.

Get(iIndex) returns the address of the element in the block, not the pointer kept in it.  It doesn't check iIndex.

Get(iIndex, pv) copies the pointer kept in element iIndex to *pv, if the array holds that element.

- Returns: Get(iIndex), the element's address; Get(iIndex, pv), false if the array holds no element iIndex, when
  *pv is left alone.

### [`CArrayTemplatePtr::GetPtr`]

Returns the pointer kept in element iIndex.  It doesn't check iIndex.

### [`CArrayTemplatePtr::SafeGetPtr`]

Returns the pointer kept in element iIndex, or NULL if the array holds no such element.

### [`CArrayTemplatePtr::SetPtr`]

Replaces the pointer kept in element iIndex with pv.  It doesn't check iIndex, and does nothing with the pointer
that was there.

### [`CArrayTemplatePtr::RemoveArray`]

Removes from this array each pointer that pcOtherArray holds, looking for each one from the start
([`CArrayBlockBase::RemoveArray`]).  A pointer held twice here is removed once for each time the other array holds
it.

- `bPreserveOrder`: whether the pointers left keep their order; without it each gap is filled with the last pointer.
- Returns: how many pointers it removed.

### [`CArrayTemplatePtr::RemoveArrayFromSorted`]

Removes from this array each pointer that pcOtherArray holds, finding each by a binary search of the addresses.
This array must be in address order, as the sorts without an argument leave it.  Nothing calls it.

- Returns: how many pointers it removed.

### [`CArrayTemplatePtr::Sort`]

Sorts the pointers with TimSort.  Sort() puts them in the order of their addresses; Sort(fCompare) in fCompare's
order.

### [`CArrayTemplatePtr::QuickSort`]

Sorts the pointers with the block's quick sort ([`CArrayBlockBase::QuickSort`]): by address without an argument, in
fCompare's order with one.

### [`CArrayTemplatePtr::TimSort`]

Sorts the pointers with the block's merge sort ([`CArrayBlockBase::TimSort`]): by address without an argument, in
fCompare's order with one.

### [`CArrayTemplatePtr::BubbleSort`]

Sorts the pointers with the block's bubble sort ([`CArrayBlockBase::BubbleSort`]): by address without an argument,
in fCompare's order with one.  InputLib's [`CInputVirtualDevice`] sorts its values with it.

### [`CArrayTemplatePtr::Find`]

Looks from element 0 for the first element that is the pointer pv.

- Returns: its index, or [`ARRAY_ELEMENT_NOT_FOUND`].

### [`CArrayTemplatePtr::Push`]

Adds the pointer pv at the end, as Add does.

### [`CArrayTemplatePtr::Pop`]

Removes the last element and returns the pointer that was in it.

- Returns: the pointer; NULL if the array was empty.

### [`CArrayTemplatePtr::ContainsVoidPtr`]

Whether any element is the address pv.  It is Find for a pointer whose type isn't M's, answering only whether.
Nothing calls it.
