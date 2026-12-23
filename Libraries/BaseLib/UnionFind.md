## [`CUnionFindBase`]

Elements in disjoint sets: Join merges two sets, Find gives a set's root.  The elements are the numbers 0 to
NumElements less one.  Each starts in a set of its own (Add, AddNum); Join and JoinToFirst put two elements' sets
together; Find gives the root of an element's set, which is the same element for every element in it, so two elements
are in one set when their roots are equal (SameSet).  Sets are only ever joined: nothing splits one or takes an
element out, and ReInit is the only way back.

All of its state is one array, macParents, holding each element's parent; a root is its own parent.  Find walks
from an element to its root and halves the path as it goes, giving each element it passes its grandparent as its
parent, so a long chain of joins is short the next time it is walked.  There are no ranks or sizes: which root
becomes the other's parent is decided by what the callers need, not by which tree is shallower.

- Join makes the lower root the other's parent, so a set's root is its lowest element.  KicadLib's netlist
  ([`CKicadSchemNetlist`]) and SupportLib's mesh charts ([`SupportLib/MeshCharts.cpp`]) join with it.
- JoinToFirst keeps the first element's root.  LogiCim's circuit wiring ([`CCircuitWiring`]) uses it, since which
  node is a root there decides the net numbers and the order the traces are made in.

It is a template over a size policy, `SIZE` ([`SArrayNaturalSize`] or [`SArrayLargeSize`]), which gives the type
elements are counted in, `Count` (a typedef of `SIZE::Count`), and the not found value.  Its code is instantiated
once for each policy in [`UnionFind.cpp`] and declared `extern template` in the header.  The two forms are named by
classes that add nothing, [`CUnionFind`] and [`CUnionFindLarge`]: classes and not typedefs, so that they can be
declared ahead.

No function checks an element's number.  One that isn't less than NumElements reads or writes past the end of the
array.

### [`CUnionFindBase::macParents`]

Each element's parent, a `Count` an element, indexed by the element: its own number for a root.  AddNum adds to it,
Join, JoinToFirst and Find's path halving change parents, and Kill frees it.

### [`CUnionFindBase::Init`]

Initialises the union-find with no elements.  Init(void) takes the array's memory from [`gcSystemAllocator`];
Init(pcMalloc) takes it from pcMalloc.

### [`CUnionFindBase::Kill`]

Frees the array of parents.

### [`CUnionFindBase::ReInit`]

Frees the array of parents and initialises it again with the same mallocator, leaving no elements.

### [`CUnionFindBase::Add`]

Adds one element, in a set of its own: AddNum(1).

- Returns: the new element's number; `SIZE::NotFound` if there is no memory for it.

### [`CUnionFindBase::AddNum`]

Adds uiNumElements elements after the last, each its own parent and so each in a set of its own.  If the array can't
grow it adds nothing.

- Returns: the first new element's number, the others following it; `SIZE::NotFound` if there is no memory for them.

### [`CUnionFindBase::Find`]

Returns the root of uiElement's set, walking from parent to parent until it reaches an element that is its own
parent.  It changes the array as it walks: each element on the way is given its grandparent as its parent, which
halves the path for the next Find.  The sets are the same after it as before.

- Returns: the root, the same for every element of the set until the set is joined to another.

### [`CUnionFindBase::Join`]

Makes uiElement1's and uiElement2's sets one, by making the higher of their two roots (each from Find) a child of
the lower.  If they are already in one set it changes nothing.

- Returns: the joined set's root, the lower of the two roots and so the set's lowest element, as long as every join
  of those sets was a Join and not a JoinToFirst.

### [`CUnionFindBase::JoinToFirst`]

Makes uiElement1's and uiElement2's sets one, by making uiElement2's root (from Find) a child of uiElement1's.  If
they are already in one set it changes nothing.  It is for a caller to whom which element is the root matters, not
only which set an element is in.

- Returns: the joined set's root, which is uiElement1's root.

### [`CUnionFindBase::SameSet`]

Whether uiElement1 and uiElement2 are in one set: their roots, from Find, are the same.  It halves both paths as
Find does.

### [`CUnionFindBase::NumElements`]

How many elements have been added.  The elements are numbered from 0 to one less than this.

### [`CUnionFindBase::GetParent`]

Returns uiElement's parent from the array.  The element isn't checked.

### [`CUnionFindBase::SetParent`]

Sets uiElement's parent in the array to uiParent.  Neither is checked.

## [`CUnionFind`]

A union-find whose elements are counted in size.  It is [`CUnionFindBase`] over [`SArrayNaturalSize`] and adds
nothing: elements are numbered in [`size`], and [`ARRAY_ELEMENT_NOT_FOUND`] is what Add and AddNum return for no
memory.  On the W65C816, where a size is 16 bits, its array of parents holds at most [`MAX_SIZE`] bytes, two an
element.

## [`CUnionFindLarge`]

A union-find whose elements are counted in lsize, for more than size counts.  It is [`CUnionFindBase`] over
[`SArrayLargeSize`] and adds nothing: elements are numbered in [`lsize`], and [`ARRAY_LARGE_ELEMENT_NOT_FOUND`] is
what Add and AddNum return for no memory.  SupportLib's mesh charts ([`SupportLib/MeshCharts.cpp`]) use it.
